# Proposal adapter A/B — AUDIO-SPEECH-COLLISION-WEAPON (worker 8/10)

Status: DRAFT proposal saja. Tidak ada file bersama diubah, tidak ada
commit/push, tidak ada perangkat/ADB yang disentuh. Draft kode pendamping:
`08-audio-speech-collision-weapon.cpp` di direktori yang sama (belum
diintegrasikan ke `device-test/native/tests/`, belum dijalankan di device).

Cakupan: 125 fungsi ledger `ledger/functions-arm64.csv` subsistem Audio,
status != verified, dari 6 kelas:
`CAEPedSpeechAudioEntity` (48), `CAEPedAudioEntity` (18),
`CAEPedlessSpeechAudioEntity` (6), `CAEPoliceScannerAudioEntity` (17),
`CAECollisionAudioEntity` (18), `CAEWeaponAudioEntity` (18).
Sudah verified sebelumnya (di luar cakupan, pola generik
`test_ped_vehicle_audio.cpp`): 11 speech + 2 ped-audio + 7 pedless +
2 collision.

## Ringkasan klasifikasi

| Kelas | A bisa-langsung | B parsial | C tidak-bisa | Total |
|---|---:|---:|---:|---:|
| CAEPedSpeechAudioEntity | 33 | 15 | 0 | 48 |
| CAEPedAudioEntity | 4 | 14 | 0 | 18 |
| CAEPedlessSpeechAudioEntity | 2 | 4 | 0 | 6 |
| CAEPoliceScannerAudioEntity | 10 | 7 | 0 | 17 |
| CAECollisionAudioEntity | 8 | 10 | 0 | 18 |
| CAEWeaponAudioEntity | 1 | 17 | 0 | 18 |
| **Total** | **58** | **67** | **0** | **125** |

Definisi kelas:

- **A (bisa-A/B-langsung)** — adapter curated/generic cukup dengan objek
  ter-seed identik (ukuran kelas: speech 0x130, ped-audio 0x1A8, pedless
  0x160, scanner 0x90, collision 0x27A0, weapon 0xB8), statik same-TU
  ter-seed di kedua salinan (lihat aturan binding di bawah), dan global
  skalar bersama yang di-seed/restore (`CTimer`, byte widescreen
  `TheCamera+0x43`, pointer `m_pAudioEventVolumes`, `CStats` float,
  `srand()` ulang sebelum tiap sisi). Hasil teramati dari return +
  byte objek + statik.
- **B (parsial)** — A/B tetap layak, tetapi butuh fabrikasi state audio
  bersama dan/atau entity-graph: fake bank loader (bank loaded /
  not-loaded), snapshot+restore+banding `AESoundManager` virtual list,
  free-list referensi `CReferences::pEmptyList`, player ped / model-info /
  zona / task-manager / vtable kendaraan fabrikasi. Sebagian jalur saja
  yang teramati penuh (mis. permintaan `LoadSoundBank` sengaja dibuat
  no-op, lihat di bawah), atau pointer hasil harus dinormalisasi
  (mis. `m_pSound` -> indeks slot virtual list).
- **C (tidak-bisa)** — 0, **dengan syarat** fabrikasi B diterima
  integrator. Tanpa fake-loader + snapshot manager, ke-67 fungsi B
  jatuh ke "hanya gerbang bank-not-loaded yang bisa diuji" atau
  tidak-bisa. Aspek yang memang tidak teruji oleh desain ini (bukan
  fungsi tersendiri): keluaran audio/OpenAL nyata, pemuatan bank dari
  cache game, thread streaming, panjang/headroom suara asli.

## Aturan binding yang menentukan desain (TERAMATI dari source + build)

1. Simbol terdefinisi di `libdtrev.so` di-prefix `rev_`
   (`device-test/build_apk.sh`); referensi tak-terdefinisi dari kode
   reversed mengikat ke `libGTASA.so` original (DT_NEEDED stub).
2. **Statik yang didefinisikan di TU yang sama dengan method-nya =
   dua salinan** (original vs `rev_`): semua `s_*` speech (20 statik) +
   `gGlobalSpeechContextNextPlayTime` (didefinisikan di
   `AEPedSpeechAudioEntity.cpp`), dan semua `s_*` scanner (14 statik,
   `AEPoliceScannerAudioEntity.cpp`). Adapter wajib seed identik ke
   kedua salinan (`c.orig(mangled)` dan `c.rev(mangled)`) lalu
   membandingkan keduanya. Ini juga berlaku untuk method pedless yang
   membaca `s_bAllSpeechDisabled`/`s_PedSpeechSlots` — tapi dari TU
   pedless referensinya tak-terdefinisi sehingga mengikat salinan
   **original**, sedangkan method base speech yang dipanggilnya dari
   TU pedless (`CanWePlayGlobalSpeechContext`, `GetSoundAndBankIDs`,
   `SetNextPlayTime`, `LoadAndPlaySpeech`) juga versi original.
   Konsekuensi: untuk pedless, statik yang relevan adalah salinan
   original saja; salinan `rev_` speech tidak disentuh jalur itu.
   Adapter pedless harus seed/banding salinan original dan **jangan**
   mengira statik `rev_` ikut berubah.
3. **Global asm-bound / cross-TU = bersama (original)**: `AESoundManager`
   (0x9AE0), `AEAudioHardware` (0xD98), `AudioEngine` (0x2F50),
   `TheCamera`, `g_surfaceInfos`, `gCollisionLookup[195][4]`,
   `MI_BASKETBALL/PUNCHBAG/GRASSHOUSE/IMY_GRAY_CRATE`,
   `gfWeaponPlaneFrequencyVariations`, `tempTimeOffset`, `CTimer::*`,
   `CGameLogic::GameState`, `CWeather::UnderWaterness`,
   `CStreaming::ms_numModelsRequested`, `CTheScripts::LastMissionPassedTime`,
   `CPedGroups::ms_groups`, `CModelInfo::ms_modelInfoPtrs`,
   `CWorld::Players/PlayerInFocus`, `CStats::StatTypesFloat`,
   `CGame::currArea`, `CAEAudioEntity::m_pAudioEventVolumes` (pointer;
   awalnya null di kedua lib — wajib di-seed ke tabel int8 fabrikasi,
   kalau tidak semua `EventVolume(event)` deref null),
   `CAEVehicleAudioEntity::s_pPlayerAttachedForRadio`,
   `CReferences::pEmptyList`, `CTheZones::NavigationZoneArray[380]` +
   `TotalNumberOfNavigationZones`. Semua ini di-snapshot sebelum sisi
   original, di-restore sebelum sisi rev, dan hasil akhir kedua sisi
   dibandingkan (pola arena `test_ped_vehicle_audio.cpp`, diperluas ke
   global). Perhatian ejaan mangling: beberapa TU lain memakai panjang
   prefix salah (mis. `_ZN13CAEAudioEntity20m_pAudioEventVolumesE`)
   yang jadi stub `.comm` terpisah di `libdtrev.so` — 6 TU kelompok ini
   memakai ejaan benar (`14CAEAudioEntity`, `21CAEVehicleAudioEntity25...`,
   `6CTimer22...`, `8CWeather14...`), jadi binding bersama di atas berlaku.
4. **Tabel lookup speech** (`gSpeechContextLookup[360][8]`,
   `gGen/Emg/Ply/Gng/Gfd/Pain*Lookup`, voice/bank/name lookup) adalah
   extern tak-terdefinisi di TU speech dan dynsym di original, jadi
   kode rev membaca **tabel original yang sama**. Tidak perlu transkrip
   tabel dan tidak perlu data bank untuk fungsi lookup. Sebaliknya
   tabel scanner (`gnCrime*`, `gszCrimeAreaNameLookup[194][8]`, dst)
   ditranskrip di TU scanner, jadi A/B scanner sekaligus menguji
   transkrip itu terhadap tabel original.
5. **Callee lintas kelas = original** (referensi tak-terdefinisi):
   `CAESound::Initialise/RegisterWithPhysicalEntity/StopSound(AndForget)/
   SetPosition/SetIndividualEnvironment`, `CAESoundManager::RequestNewSound/
   AreSounds*/CancelSounds*`, `CAEAudioHardware::LoadSound(Bank)/
   IsSound(Bank)Loaded/GetSoundHeadroom`, `CAudioEngine::ReportFrontendAudioEvent/
   IsLoadingTuneActive/ReportCollision`, `CAEAudioUtility::GetRandomNumberInRange/
   ResolveProbability/FindVehicleOfPlayer/GetBankAndSoundFromScriptSlotAudioEvent`,
   `FindPlayerPed/Wanted`, `CPed::IsAlive/IsPlayer/GetPedTalking/
   CanPedHoldConversation/GetHoldingTask`, `CStreaming::IsVeryBusy`,
   `CStats::GetStatValue`, `CPedModelInfo::IncrementVoice`,
   `CTaskManager::GetTaskSecondary`, `SurfaceInfos_c::IsAudio*`,
   `CAEAudioEnvironment::GetPositionRelativeToCamera/GetDistanceAttenuation`,
   `CTheZones::FindSmallestZoneForPosition`, `CEntity::RegisterReference/
   CleanUpOldReference`, twin-loop `Play/Update/StopSoundAndForget`.
   Jadi yang dibandingkan murni badan fungsi kelompok ini; callee
   bersama berperilaku identik asal state bersama di-reset identik.
   Pengecualian: dispatch virtual — `CAEPedSpeechAudioEntity::Service`
   memanggil `slot.m_pAudioEntity->PlayLoadedSound()` lewat vptr, jadi
   objek fabrikasi wajib memakai vtable sisi masing-masing
   (`_ZTV23CAEPedSpeechAudioEntity` orig vs `rev_` rev; pedless
   `_ZTV27CAEPedlessSpeechAudioEntity`), kalau tidak sisi rev diam-diam
   menjalankan PlayLoadedSound original dan bukti jadi palsu.
6. `rand()` libc bersama: `GetRandomNumberInRange`/`ResolveProbability`
   memakai `std::rand()`; `srand(seed)` ulang sebelum tiap panggilan
   sisi (pola `test_audio_util.cpp`). Urutan panggilan rand yang beda
   antar sisi adalah temuan nyata, bukan noise.

## Resep fabrikasi B (inti draft .cpp)

### Fake bank loader (pengganti audio device + bank data cache)

`AEAudioHardware.m_pBankLoader` (+0xB78) awalnya null; semua
`LoadSound/LoadSoundBank/IsSoundLoaded/IsSoundBankLoaded/GetSoundHeadroom`
deref pointer itu tanpa cek null (kecuali gerbang
`m_bEffectsLoadingDisabled` +0x01 untuk Load*). Tanam fake
`CAEMP3BankLoader` (0x50 byte) di arena adapter:

- `m_bInitialised` di +0x28 (= base CAEBankLoader +0x08, field +0x20),
  `bankIsLoading` +0x29, `zipFiles` OSArray +0x30, `bankSlots` OSArray
  +0x40 (`{u32 numAlloced, u32 numEntries, ptr dataPtr}`).
- `bankSlots.dataPtr` -> `LoadedBankData[64]` (0x20/entry:
  `u16 Bank` +0x00, `OSArray<SoundData> sounds` +0x08,
  `u16 singleSound` +0x18; 0xFFFF = kosong/whole-bank).
  64 slot menutup slot terbesar yang disentuh kelompok ini: 41
  (footstep/landing), 40 (chainsaw), 33..37 (scanner), 30/32/29
  (collision/footstep), 20..25 (speech), 19/5/3/2/0.
- Tiap slot `sounds.dataPtr` -> satu array bersama `SoundData[400]`
  (0x20/entry, `tSound info` +0x14, `Headroom` int16 di info+0x0A)
  terisi headroom deterministik; `numEntries=400`. Ini menutup
  `GetSoundHeadroom(soundID, slot)` dari `RequestNewSound` untuk
  soundID < 400 tanpa cek batas di original. SoundID >= 400 jangan
  dipakai di input adapter (di luar domain nyata).
- Set `AEAudioHardware.m_bEffectsLoadingDisabled = 1` selama case:
  `LoadSound/LoadSoundBank` jadi no-op aman di kedua keadaan bank,
  sedangkan `IsSoundLoaded/IsSoundBankLoaded` tetap membaca fake
  loader, jadi jalur loaded dan not-loaded sama-sama bisa di-seed
  per (bank,slot) dengan menulis `LoadedBankData.Bank/singleSound`.
  Tanpa ini, jalur not-loaded dengan loader initialised akan masuk
  `LoadRequest` -> ZIP/thread/file cache — tidak deterministik dan
  menyentuh data game. Harga: permintaan load itu sendiri tidak
  teramati; yang teramati adalah keputusan fungsi (bail / lanjut /
  fallback) dan state sesudahnya. Itu sebabnya kelasnya B, bukan A.
- Snapshot/restore seluruh `AEAudioHardware` (0xD98) + fake loader
  sebelum/sesudah tiap sisi; bandingkan hasil akhir (termasuk
  `m_VirtualChannelSettings` +0x210 yang ditulis `RequestNewSound`
  lewat `RequestVirtualChannelSoundInfo`).

### SoundManager bersama

`RequestNewSound` pada manager nol aman asal fake loader terpasang:
menyalin ScratchSound ke slot virtual bebas pertama dari
`m_VirtuallyPlayingSoundList[300]` (+0x08, CAESound 0x80), mengisi
headroom dari fake loader, detune acak bila
`0 < frequencyVariance < relativeFrequency` (rand — reseed), dan
menulis virtual-channel settings hardware. Adapter:

- Snapshot `AESoundManager` penuh (0x9AE0) sebelum sisi original,
  restore sebelum sisi rev, bandingkan sesudah kedua sisi dengan
  normalisasi pointer: `m_pAudioEntity` -> identitas objek sisi
  (A/B), `m_pPhysicalEntity` -> identitas entitas arena,
  pointer ke dalam virtual list -> indeks slot.
- Seed varian: list kosong; beberapa slot in-use dengan event/entity/
  physical/bankSlot tertentu (untuk `AreSounds*/CancelSounds*`);
  list penuh 300 in-use (jalur `RequestNewSound` return null:
  PlayLoadedSound speech/pedless, PlayOneShot/Looping collision).
- `CancelSounds*`/`StopSoundAndForget` memanggil
  `CleanUpOldReference` pada physical entity; `RegisterWithPhysicalEntity`
  memanggil `RegisterReference`, yang mengambil node dari
  `CReferences::pEmptyList` dan bila kosong men-scavenge pool
  ped/vehicle/object (pool null di harness -> crash). Wajib seed
  free-list fabrikasi (mis. 128 node `{pNext, ppReferenceAddress}`)
  ke `pEmptyList` original sebelum tiap sisi dan restore sesudahnya;
  bandingkan sisa free-list + `pReferences` (+0x38) entitas arena.
  Alternatif sempit: entitas tipe building (type 1) tanpa flag
  0x440 di +0x2A dan iplIndex 0 membuat `RegisterReference` early-return,
  tapi tipe entitas dibutuhkan bervariasi, jadi free-list fabrikasi
  adalah jalur umum.

### Entity-graph fabrikasi

Arena per sisi (identitas dinormalisasi saat banding): ped 0x988+
(field yang disentuh: posisi +0x08/matrix +0x18, modelIndex +0x32,
pReferences +0x38, surface +0xEA, intelligence +0x538, playerData
+0x540, pedState +0x54C, flags +0x584/+0x585, speech entity tertanam
+0x340 — byte disabled +0x401/+0x402, voice +0x3FC, pedType entity
+0x720, vehicle +0x708, weapon slot index +0x8DC + slot 32-byte dari
+0x730, velocity +0x68, attach +0x150, clump +0x20), vehicle
(type +0x738, velocity +0x68, matrix up +0x18->+0x20, vtable slot
+0x140 untuk Service ped-audio), physical generik, model-info
(+0x08 nameHash, +0x54 pedType, +0x6C audioPedType, +0x72 voice;
ditanam ke `ms_modelInfoPtrs[model]` original lalu restore),
task-manager (intelligence+8, secondary task slot 3; facial task
fabrikasi atau ctx 337/338 untuk menghindari `SetRequest`),
player ped ditanam ke `CWorld::Players[0].pPed` (stride CPlayerInfo
0x1D8, pPed +0x00) + `PlayerInFocus=0`, zona ditanam ke
`NavigationZoneArray[0]` (CZone 0x20: TextLabel +0x08, x1..z2 int16
+0x10..+0x1A, ZoneType +0x1E) dengan label dari tabel scanner
(mis. "ALDEA") + `TotalNumberOfNavigationZones=1` (perhatian:
`FindSmallestZoneForPosition` mengembalikan `&array[0]` walau posisi
di luar zona bila total < 2).

### Kebutuhan audio device / bank data cache

Tidak dibutuhkan untuk A/B state di atas, dan sebaiknya **tidak**
dipakai: menginisialisasi `AEAudioHardware`/`AESoundManager` asli
butuh OpenAL device, bank loader membaca pakfile dari cache game
(`/sdcard/GTASA`, read-only; README device-test mewajibkan copy subset
ke external files dir app dulu), thread loader/streaming membuat
`IsSoundLoaded` bergantung waktu, dan `Service` hardware mengisi
`m_nLength`/loop-time dari data asli. Semua itu menambah
nondeterminisme tanpa menambah bukti tentang badan fungsi kelompok
ini, karena callee hardware/manager adalah original bersama di kedua
sisi. Yang hilang dan harus dicatat sebagai batas bukti B:
(1) permintaan load bank/sound tidak teramati (effects-loading
dimatikan), (2) headroom/panjang suara adalah nilai fabrikasi,
(3) tidak ada bukti audibilitas/mixing/OpenAL. Bila integrator kelak
ingin bukti cache nyata, itu case terpisah di luar 125 fungsi ini.

## Catatan per kelompok fungsi

### Speech (48: 33 A / 15 B)
A murni tabel/statik: predikat konteks (pain 340..358, interrupting,
streaming, widescreen), `GetSpecificSpeechContext/GetRepeatTime/
CanPedSayGlobalContext/WillPedChatAboutTopic` (entry tabel original,
pedType 5 membaca repeat-time sebagai specific context — quirk),
`GetVoice/GetAudioPedType/GetVoiceAndTypeForSpecialPed` (strcmp tabel
original; input nama dari tabel + nama asing + pedType di luar 0..4),
`GetSoundAndBankIDs` semua pedType kecuali 2 + pain (phrase memory
150 entri di-seed kedua salinan; rand reseed; voiceID dalam domain
tabel per tipe), `GetSoundAndBankIDsForScriptedSpeech` (event
<1800, 1800..1999 -> sound -1 -> return 0, >=2000 aritmetika;
tabel script bersama), slot statik (`CanWePlay*` termasuk quirk
`s_NextSpeechSlot` maju walau cek waktu gagal, `Reserve*`,
`ReleasePlayerConversation`, `GetNumSlotsPlayingContext` hanya slot
0..4), `Reset/StaticInitialise/SetNextPlayTime/GetNextPlayTime`
(timer + rand + `gGlobalSpeechContextNextPlayTime` dua salinan),
`SetCJMood`, `SetUpConversation` (ped arena + rand),
`GetSpeechContextVolumeOffset` (seed `StatTypesFloat[21]/[23]`
original), `GetVoiceForMood` (rand).
B: `AddSayEvent/AddScriptSayEvent` (gerbang kamera/GameState/weather/
streaming/player/distance + LoadAndPlaySpeech), `LoadAndPlaySpeech`
(fake loader), `PlayLoadedSound` (manager + facial task; ctx 337/338
menghindari facial), `Service` (IsSoundLoaded fake + dispatch virtual
vptr per sisi), `StopCurrentSpeech/UpdateParameters` (sound arena +
facial + field ped), `Request/ReleasePedConversation`,
`RequestPlayerConversation` (FindPlayerPed), `Initialise/
GetVoiceAndTypeFromModel/GetSexFromModel` (model-info fabrikasi;
`IncrementVoice` original pada model-info arena),
`GetCurrentCJMood/IsCJDressedInForGangSpeech` (player + stats +
`ms_groups` original + clothes key + kota).

### Ped audio (18: 4 A / 14 B)
A: `UpdateJetPack` (tiga sound arena + volume/frequency),
`StopJetPackSound/TurnOffJetPack`, `UpdateParameters` (sound arena,
timer, volumes; event 60..76).
B: semua handler event (`AddAudioEvent` dispatch 54..76/119 — event
119 physical null punya quirk z tak-terinisialisasi di original,
masking lane z atau selalu beri physical; `HandleFootstepEvent`
surface bank slot 30/32/41 + `g_surfaceInfos` original +
FindPlayerPed; swing/hit/jacked gerbang bank 143 slot 5;
`HandlePedHit` jalur non-ped memanggil `AudioEngine.ReportCollision`
original -> collision entity di dalam AudioEngine global, ikut
ter-snapshot/terbanding), `TurnOnJetPack/PlayShirtFlap/Service`
(manager/twin-loop; Service juga vtable kendaraan + parachute
clump fabrikasi), `Terminate` (CancelSounds manager),
`StaticInitialise` (LoadSoundBank fake).

### Pedless (6: 2 A / 4 B)
A: `Initialise`, `UpdateParameters` (sound arena; statik slot
original). B: `AddSayEvent` (ctx 173..175 saja, entity register
reference, base method original), `PlayLoadedSound` (manager +
register/cleanup reference), `StopCurrentSpeech`, `Terminate`.

### Police scanner (17: 10 A / 7 B)
A: state machine statik (`StaticInitialise` hanya 6 statik,
`Enable/Disable/StopScanner` jalur non-aktif, `CanWePlayNewScannerDialogue`,
`PopulateScannerDialogueLists`, `PrepSlots`, `PlayPoliceScannerDialogue`),
dtor D1/D2 alias alamat sama (seed tidak-aktif; base dtor ScratchSound
dengan m_pPhysicalEntity null). Pointer `s_pCurrentSlots`/
`s_pPSControlling` dinormalisasi ke identitas statik/objek sisi.
B: `FinishedPlayingScannerDialogue/Reset` (ReportFrontendAudioEvent
47/48/49 -> frontend entity di AudioEngine global + manager +
bank 59 slot 0 fake), `LoadSlots` (IsSoundLoaded/LoadSound fake slot
33..37 + IsVeryBusy), `PlayLoadedDialogue` (manager + frontend),
`Service` (state 2/4/5 + frontend + PlayLoadedDialogue),
`UpdateParameters` (delegasi PlayLoadedDialogue), `AddAudioEvent`
(zona fabrikasi + FindPlayerWanted/Ped + vehicle/remap/swim/jetpack;
tabel crime rev vs original ikut teruji).

### Collision (18: 8 A / 10 B)
A: `Initialise` (list 300 + history 0x188 byte), `AddCollisionSoundToList`
(scan 301 — arena objek wajib punya guard >= 0x20 sesudah 0x27A0 dan
entry ke-301 ter-seed pSound non-null agar tidak menulis keluar),
`ChooseCollisionSoundID` (surface 0..194, history != kandidat agar
loop rand berhenti; permukaan min==max), `GetSurfaceHardnessVolumeOffset`
(log10 tabel bersama), `Service/Reset` (sound arena di list, timer),
`UpdateLoopingCollisionSound`, `UpdateParameters` (scan 301, guard sama).
B: `ReportCollision` (gerbang bank 39/2 fake + dispatch one-shot/
looping/update), `PlayOneShotCollisionSound` (bank 296/226/160 slot 29
untuk surface 192/193/194, manager, history), `PlayLoopingCollisionSound`,
`ReportBulletHit/PlayBulletHitCollisionSound` (bank 27/3),
`ReportObjectDestruction` (model-info/col-model fabrikasi + MI_*),
`ReportGlassCollisionEvent`, `ReportWaterSplash` x2 (bank 39/2,
AreSounds manager, swim task), `InitialisePostLoading`.

### Weapon (18: 1 A / 17 B)
A hanya `StopFlameThrowerIdleGasLoop`. Sisanya B karena gerbang bank
143/5 (atau 36/40 chainsaw, 138/19 flame) + RequestNewSound manager:
`WeaponFire/WeaponReload` dispatch, `PlayGunSounds` (event 149/152
plane/echo, `GetPositionRelativeToCamera` membaca TheCamera fabrikasi
— seed matrix/mode/posisi kamera + player; `gfWeaponPlaneFrequencyVariations[2]`
dibaca indeks 2 oleh quirk original, data bersama jadi aman dibanding),
loop/minigun/chainsaw/goggle/camera/stealth, `UpdateParameters`
(event 5/6/10 delegasi stop-sound), `Initialise/Terminate/Reset`
(load/cancel manager). `PlayFlameThrowerIdleGasLoop` tidak punya
gerbang bank dan deref physical — physical null jangan dipakai.

## Risiko / jebakan adapter

- Jangan pakai pola generik `test_ped_vehicle_audio.cpp` apa adanya
  untuk 125 ini: seed acak 8 varian akan menaruh pointer sampah di
  `m_pSound/m_pParentPed/m_pGameEntity/s_pSound` dan indeks slot
  sampah (`m_PedSpeechSlotID` di luar 0..5, surface > 194, voiceID di
  luar tabel) -> crash kedua sisi atau baca keluar tabel. Curated
  seeding per fungsi wajib; varian acak hanya pada field skalar aman.
- Guard sesudah objek collision (scan 301) dan sesudah
  `gScriptBanksLookup` (event >= 1830 membaca data sesudahnya di
  original — bersama, jadi konsisten, tapi jangan jadikan input utama).
- Float: pakai toleransi framework (rel 2e-5); volume log10 dan
  `SetPosition` distance-to-camera adalah sumber near-miss wajar.
- Case dipecah per fungsi (pola wave: satu crash hanya memblokir
  dirinya), terutama B dengan entity-graph.
- Restore semua global bersama sesudah case (fork-per-case memang
  mengisolasi, tapi di dalam satu case banyak sub-iterasi berbagi
  proses anak yang sama).

## Integrasi yang diusulkan (untuk integrator, bukan dikerjakan di sini)

1. Salin draft .cpp ke `device-test/native/tests/test_audio_speech_collision_weapon.cpp`,
   lengkapi tabel case per fungsi dari klasifikasi di bawah, daftarkan
   DT_TEST per fungsi (mangled verbatim ledger).
2. Jalankan filter grup baru di device, triase crash per fungsi,
   naikkan ledger hanya untuk simbol yang case-nya pass (aturan
   RESULTS.md: A/B direct pass = verified; B yang pass tetap A/B
   direct untuk jalur yang di-seed, batas bukti dicatat).

## Klasifikasi per fungsi (125)

### CAEPedSpeechAudioEntity

| Addr | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x4757C0 | `CAEPedSpeechAudioEntity::AddSayEvent(int, short, unsigned int, float, unsigned char, unsigned char, unsigned char)` | B |  |
| 0x476AF8 | `CAEPedSpeechAudioEntity::AddScriptSayEvent(int, int, unsigned char, unsigned char, unsigned char)` | B |  |
| 0x478984 | `CAEPedSpeechAudioEntity::CanPedHoldConversation()` | A |  |
| 0x47898C | `CAEPedSpeechAudioEntity::CanPedSayGlobalContext(short)` | A |  |
| 0x475FC8 | `CAEPedSpeechAudioEntity::CanWePlayGlobalSpeechContext(short)` | A |  |
| 0x476DD8 | `CAEPedSpeechAudioEntity::CanWePlayScriptedSpeech()` | A |  |
| 0x4780B0 | `CAEPedSpeechAudioEntity::DisableAllPedSpeech()` | A |  |
| 0x478924 | `CAEPedSpeechAudioEntity::DisablePedSpeech(short)` | A | A*; stopCurrent+playing = jalur B |
| 0x478954 | `CAEPedSpeechAudioEntity::DisablePedSpeechForScriptSpeech(short)` | A | A*; stopCurrent+playing = jalur B |
| 0x4780C4 | `CAEPedSpeechAudioEntity::EnableAllPedSpeech()` | A |  |
| 0x477C10 | `CAEPedSpeechAudioEntity::GetAudioPedType(char*)` | A |  |
| 0x4780D4 | `CAEPedSpeechAudioEntity::GetCurrentCJMood()` | B |  |
| 0x475F7C | `CAEPedSpeechAudioEntity::GetNextPlayTime(short)` | A |  |
| 0x479004 | `CAEPedSpeechAudioEntity::GetNumSlotsPlayingContext(short)` | A |  |
| 0x478DC4 | `CAEPedSpeechAudioEntity::GetRepeatTime(short)` | A |  |
| 0x47886C | `CAEPedSpeechAudioEntity::GetSexFromModel(int)` | B |  |
| 0x476284 | `CAEPedSpeechAudioEntity::GetSoundAndBankIDs(short, short*)` | A | A*; jalur m_PedType=2 memanggil GetCurrentCJMood (B) |
| 0x476F1C | `CAEPedSpeechAudioEntity::GetSoundAndBankIDsForScriptedSpeech(int)` | A |  |
| 0x478B08 | `CAEPedSpeechAudioEntity::GetSpecificSpeechContext(short, short)` | A |  |
| 0x47680C | `CAEPedSpeechAudioEntity::GetSpeechContextVolumeOffset(short)` | A |  |
| 0x477CB8 | `CAEPedSpeechAudioEntity::GetVoice(char*, short)` | A |  |
| 0x478C20 | `CAEPedSpeechAudioEntity::GetVoiceAndTypeForSpecialPed(unsigned int)` | A |  |
| 0x478774 | `CAEPedSpeechAudioEntity::GetVoiceAndTypeFromModel(int)` | B |  |
| 0x478CE8 | `CAEPedSpeechAudioEntity::GetVoiceForMood(short)` | A |  |
| 0x4785F8 | `CAEPedSpeechAudioEntity::Initialise(CEntity*)` | B |  |
| 0x4783DC | `CAEPedSpeechAudioEntity::IsCJDressedInForGangSpeech()` | B |  |
| 0x475D9C | `CAEPedSpeechAudioEntity::IsGlobalContextImportantForInterupting(short)` | A |  |
| 0x475F30 | `CAEPedSpeechAudioEntity::IsGlobalContextImportantForStreaming(short)` | A |  |
| 0x475D44 | `CAEPedSpeechAudioEntity::IsGlobalContextImportantForWidescreen(short)` | A |  |
| 0x475D88 | `CAEPedSpeechAudioEntity::IsGlobalContextPain(short)` | A |  |
| 0x4769EC | `CAEPedSpeechAudioEntity::LoadAndPlaySpeech(unsigned int)` | B |  |
| 0x478E2C | `CAEPedSpeechAudioEntity::PlayLoadedSound()` | B |  |
| 0x477AB0 | `CAEPedSpeechAudioEntity::ReleasePedConversation()` | B |  |
| 0x477574 | `CAEPedSpeechAudioEntity::ReleasePlayerConversation()` | A |  |
| 0x477614 | `CAEPedSpeechAudioEntity::RequestPedConversation(CPed*, CPed*)` | B |  |
| 0x47744C | `CAEPedSpeechAudioEntity::RequestPlayerConversation(CPed*)` | B |  |
| 0x4772F0 | `CAEPedSpeechAudioEntity::ReservePedConversationSpeechSlots()` | A |  |
| 0x4773CC | `CAEPedSpeechAudioEntity::ReservePlayerConversationSpeechSlot()` | A |  |
| 0x47728C | `CAEPedSpeechAudioEntity::Reset()` | A |  |
| 0x477198 | `CAEPedSpeechAudioEntity::Service()` | B |  |
| 0x478580 | `CAEPedSpeechAudioEntity::SetCJMood(short, unsigned int, short, short, short)` | A |  |
| 0x47673C | `CAEPedSpeechAudioEntity::SetNextPlayTime(short)` | A |  |
| 0x477898 | `CAEPedSpeechAudioEntity::SetUpConversation()` | A |  |
| 0x559264 | `CAEPedSpeechAudioEntity::StaticInitialise()` | A |  |
| 0x475DC8 | `CAEPedSpeechAudioEntity::StopCurrentSpeech()` | B |  |
| 0x4788BC | `CAEPedSpeechAudioEntity::Terminate()` | A | A*; seed tidak-playing (StopCurrentSpeech=B terpisah) |
| 0x476F88 | `CAEPedSpeechAudioEntity::UpdateParameters(CAESound*, short)` | B |  |
| 0x478B7C | `CAEPedSpeechAudioEntity::WillPedChatAboutTopic(short)` | A |  |

### CAEPedAudioEntity

| Addr | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x473428 | `CAEPedAudioEntity::AddAudioEvent(int, float, float, CPhysical*, unsigned char, int, unsigned int)` | B |  |
| 0x4736DC | `CAEPedAudioEntity::HandleFootstepEvent(int, float, float, unsigned char)` | B |  |
| 0x473D78 | `CAEPedAudioEntity::HandleLandingEvent(int)` | B |  |
| 0x474114 | `CAEPedAudioEntity::HandlePedHit(int, CPhysical*, unsigned char, float, unsigned int)` | B |  |
| 0x47477C | `CAEPedAudioEntity::HandlePedJacked(int)` | B |  |
| 0x473EF4 | `CAEPedAudioEntity::HandlePedSwing(int, int, unsigned int)` | B |  |
| 0x473C34 | `CAEPedAudioEntity::HandleSkateEvent(int, float, float)` | B |  |
| 0x474AC0 | `CAEPedAudioEntity::HandleSwimSplash(int)` | B |  |
| 0x474BC8 | `CAEPedAudioEntity::HandleSwimWake(int)` | B |  |
| 0x475294 | `CAEPedAudioEntity::PlayShirtFlap(float, float)` | B |  |
| 0x474FC0 | `CAEPedAudioEntity::Service()` | B |  |
| 0x559228 | `CAEPedAudioEntity::StaticInitialise()` | B |  |
| 0x474F74 | `CAEPedAudioEntity::StopJetPackSound()` | A |  |
| 0x474EF4 | `CAEPedAudioEntity::Terminate()` | B |  |
| 0x47554C | `CAEPedAudioEntity::TurnOffJetPack()` | A |  |
| 0x47537C | `CAEPedAudioEntity::TurnOnJetPack()` | B |  |
| 0x47559C | `CAEPedAudioEntity::UpdateJetPack(float, float)` | A |  |
| 0x474D0C | `CAEPedAudioEntity::UpdateParameters(CAESound*, short)` | A |  |

### CAEPedlessSpeechAudioEntity

| Addr | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x4790C4 | `CAEPedlessSpeechAudioEntity::AddSayEvent(int, short, CEntity*, unsigned int, float, unsigned char, unsigned char, unsigned char)` | B |  |
| 0x4794A0 | `CAEPedlessSpeechAudioEntity::Initialise()` | A |  |
| 0x47967C | `CAEPedlessSpeechAudioEntity::PlayLoadedSound()` | B |  |
| 0x4795E4 | `CAEPedlessSpeechAudioEntity::StopCurrentSpeech()` | B |  |
| 0x479504 | `CAEPedlessSpeechAudioEntity::Terminate()` | B |  |
| 0x4793C4 | `CAEPedlessSpeechAudioEntity::UpdateParameters(CAESound*, short)` | A |  |

### CAEPoliceScannerAudioEntity

| Addr | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x479E68 | `CAEPoliceScannerAudioEntity::AddAudioEvent(int, eCrimeType, CVector const&)` | B |  |
| 0x47AE34 | `CAEPoliceScannerAudioEntity::CanWePlayNewScannerDialogue()` | A |  |
| 0x47AFB8 | `CAEPoliceScannerAudioEntity::DisableScanner(unsigned char, unsigned char)` | A | A*; aktif+b=1 -> Finished (B) |
| 0x47B0DC | `CAEPoliceScannerAudioEntity::EnableScanner()` | A |  |
| 0x479DA4 | `CAEPoliceScannerAudioEntity::FinishedPlayingScannerDialogue()` | B |  |
| 0x47AD0C | `CAEPoliceScannerAudioEntity::LoadSlots()` | B |  |
| 0x47A618 | `CAEPoliceScannerAudioEntity::PlayLoadedDialogue()` | B |  |
| 0x47A31C | `CAEPoliceScannerAudioEntity::PlayPoliceScannerDialogue(tScannerSlot*, tScannerSlot*)` | A |  |
| 0x47AE98 | `CAEPoliceScannerAudioEntity::PopulateScannerDialogueLists(tScannerSlot*, tScannerSlot*)` | A |  |
| 0x47AF10 | `CAEPoliceScannerAudioEntity::PrepSlots()` | A |  |
| 0x479C00 | `CAEPoliceScannerAudioEntity::Reset()` | B |  |
| 0x47A974 | `CAEPoliceScannerAudioEntity::Service()` | B |  |
| 0x559548 | `CAEPoliceScannerAudioEntity::StaticInitialise()` | A |  |
| 0x479AFC | `CAEPoliceScannerAudioEntity::StopScanner(unsigned char)` | A | A*; a=1+aktif -> Finished (B) |
| 0x47A490 | `CAEPoliceScannerAudioEntity::UpdateParameters(CAESound*, short)` | B |  |
| 0x4799C8 | `CAEPoliceScannerAudioEntity::~CAEPoliceScannerAudioEntity()` | A | A*; D1/D2 alias alamat sama; seed s_pPSControlling!=this/state=0; aktif=B |
| 0x4799C8 | `CAEPoliceScannerAudioEntity::~CAEPoliceScannerAudioEntity()` | A | A*; D1/D2 alias alamat sama; seed s_pPSControlling!=this/state=0; aktif=B |

### CAECollisionAudioEntity

| Addr | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x46FCC8 | `CAECollisionAudioEntity::AddCollisionSoundToList(CEntity*, CEntity*, unsigned char, unsigned char, CAESound*, int)` | A |  |
| 0x46FC3C | `CAECollisionAudioEntity::ChooseCollisionSoundID(unsigned char)` | A |  |
| 0x46FBFC | `CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(unsigned char)` | A |  |
| 0x559604 | `CAECollisionAudioEntity::Initialise()` | A |  |
| 0x46DEF8 | `CAECollisionAudioEntity::InitialisePostLoading()` | B |  |
| 0x46EE5C | `CAECollisionAudioEntity::PlayBulletHitCollisionSound(unsigned char, CVector&, float)` | B |  |
| 0x46E9E4 | `CAECollisionAudioEntity::PlayLoopingCollisionSound(CEntity*, CEntity*, unsigned char, unsigned char, float, CVector&, unsigned char)` | B |  |
| 0x46E370 | `CAECollisionAudioEntity::PlayOneShotCollisionSound(CEntity*, CEntity*, unsigned char, unsigned char, float, CVector&)` | B |  |
| 0x46EDB8 | `CAECollisionAudioEntity::ReportBulletHit(CEntity*, unsigned char, CVector&, float)` | B |  |
| 0x46DF34 | `CAECollisionAudioEntity::ReportCollision(CEntity*, CEntity*, unsigned char, unsigned char, CVector&, CVector*, float, float, unsigned char, unsigned char)` | B |  |
| 0x46F3A4 | `CAECollisionAudioEntity::ReportGlassCollisionEvent(int, CVector&, unsigned int)` | B |  |
| 0x46F0FC | `CAECollisionAudioEntity::ReportObjectDestruction(CEntity*)` | B |  |
| 0x46F4E0 | `CAECollisionAudioEntity::ReportWaterSplash(CPhysical*, float, unsigned char)` | B |  |
| 0x46F818 | `CAECollisionAudioEntity::ReportWaterSplash(CVector, float)` | B |  |
| 0x46FA5C | `CAECollisionAudioEntity::Reset()` | A |  |
| 0x46F9C8 | `CAECollisionAudioEntity::Service()` | A |  |
| 0x46E764 | `CAECollisionAudioEntity::UpdateLoopingCollisionSound(CAESound*, CEntity*, CEntity*, unsigned char, unsigned char, float, CVector&, unsigned char)` | A |  |
| 0x46FAD8 | `CAECollisionAudioEntity::UpdateParameters(CAESound*, short)` | A |  |

### CAEWeaponAudioEntity

| Addr | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x497B00 | `CAEWeaponAudioEntity::Initialise()` | B |  |
| 0x498908 | `CAEWeaponAudioEntity::PlayCameraSound(CPhysical*, int, float)` | B |  |
| 0x497A10 | `CAEWeaponAudioEntity::PlayChainsawStopSound(CPhysical*)` | B |  |
| 0x498F38 | `CAEWeaponAudioEntity::PlayFlameThrowerIdleGasLoop(CPhysical*)` | B |  |
| 0x4985B0 | `CAEWeaponAudioEntity::PlayFlameThrowerSounds(CPhysical*, short, short, int, float, float)` | B |  |
| 0x498BF0 | `CAEWeaponAudioEntity::PlayGoggleSound(short, int)` | B |  |
| 0x497E98 | `CAEWeaponAudioEntity::PlayGunSounds(CPhysical*, short, short, short, short, short, int, float, float, float)` | B |  |
| 0x498A2C | `CAEWeaponAudioEntity::PlayMiniGunFireSounds(CPhysical*, int)` | B |  |
| 0x4978B0 | `CAEWeaponAudioEntity::PlayMiniGunStopSound(CPhysical*)` | B |  |
| 0x4987C8 | `CAEWeaponAudioEntity::PlayWeaponLoopSound(CPhysical*, short, int, float, float, int)` | B |  |
| 0x49901C | `CAEWeaponAudioEntity::ReportChainsawEvent(CPhysical*, int)` | B |  |
| 0x49928C | `CAEWeaponAudioEntity::ReportStealthKill(eWeaponType, CPhysical*, int)` | B |  |
| 0x497B60 | `CAEWeaponAudioEntity::Reset()` | B |  |
| 0x498FF0 | `CAEWeaponAudioEntity::StopFlameThrowerIdleGasLoop()` | A |  |
| 0x497B44 | `CAEWeaponAudioEntity::Terminate()` | B |  |
| 0x497534 | `CAEWeaponAudioEntity::UpdateParameters(CAESound*, short)` | B | B; event 5/6/10 delegasi PlayMiniGun/ChainsawStopSound (bank+manager) |
| 0x497BA4 | `CAEWeaponAudioEntity::WeaponFire(eWeaponType, CPhysical*, int)` | B |  |
| 0x498D90 | `CAEWeaponAudioEntity::WeaponReload(eWeaponType, CPhysical*, int)` | B |  |
