# Worker 3/10 — SAVELOAD-B + WEAPONS-MISC + AI-KECIL (55 fungsi)

Status: DRAFT proposal adapter A/B. Belum di-build sebagai APK, belum
dijalankan di perangkat, tidak ada klaim `verified`. Label TERAMATI =
dibaca dari ledger/source/adapter yang ada; INFERENSI/BELUM TERBUKTI
ditandai eksplisit. Wave14 tidak disentuh; hanya file proposal ini +
draft `.cpp` di folder yang sama.

## Cakupan (TERAMATI, ledger/functions-arm64.csv saat penulisan)

Verified total 9.510/18.265. Slice ini = 55 baris `status!=verified`:

- SAVELOAD-B: subsystem `SaveLoad`, class CPostEffects, CRadar,
  CRestart, CScriptResourceManager, CScripted2dEffects, CSetPieces,
  CShopping, CStats, CStreaming, CStuntJumpManager, CTagManager,
  CTask, CTheCarGenerators, CTheZones, CVehicle — tepat 2 per class
  (Save/Load; CTask = CreateTask/Serialize) = **30**.
- WEAPONS-MISC: subsystem `Weapons` selain CWeapon (50-29) = **21**
  (CProjectileInfo 7, CVehicle 3, CWeaponEffects 3, CExplosion 2,
  CBulletTrace/CBulletInfo/CShotInfo 1+1+1, fungsi bebas 3).
- AI-KECIL: subsystem `AI/Population`, class CWanted + CCarGenerator
  = 2+2 = **4** (31 CWanted lain ada di Core/Math, bukan slice ini).

## Klasifikasi ringkas

| Kelompok | Bisa-A/B | Parsial | Tidak-bisa | Total |
|---|---:|---:|---:|---:|
| SAVELOAD-B | 28 | 2 | 0 | 30 |
| WEAPONS-MISC | 1 | 15 | 5 | 21 |
| AI-KECIL | 4 | 0 | 0 | 4 |
| **Total** | **33** | **17** | **5** | **55** |

- **Bisa-A/B**: jalur utama + edge bisa dipanggil terisolasi dengan
  pola yang sudah ada (seed global kedua sisi, buffer ABI pola,
  snapshot byte). Lulus = layak `verified`.
- **Parsial**: hanya subset aman (gate/kosong/default/timer) yang
  bisa dipanggil; jalur utama butuh world/pool/RW/audio hidup atau
  badan rev-nya sendiri belum lengkap. PERINGATAN framework: case
  parsial yang lulus tetap menaikkan simbol ke `verified` — untuk
  fungsi bertanda "gate saja / rev belum lengkap" di tabel, integrator
  harus memutuskan sadar (pisah case + catatan, atau tahan status).
- **Tidak-bisa**: jangan panggil di harness isolasi.

## Temuan penting (TERAMATI dari source)

1. **CVehicle::Save/Load + DoDriveByShootings/FireFixedMachineGuns
   badan rev belum lengkap.** Save hanya menulis modelIndex +
   VehicleCreatedBy ke struct 0x130 nol (komentar source sendiri:
   layout BELUM TERBUKTI); DoDriveByShootings hanya gate
   pDriver/IsPlayer (asli 888B); FireFixedMachineGuns hanya gate
   timer + set m_LastTimeGunFired (asli 596B). Adapter Save/Load
   tetap "bisa" dan justru akan membuktikan divergensinya di byte;
   adapter weapons-nya hanya gate — jangan jadikan bukti verified.
2. **Save/Load hampir semua murni serialisasi work-buffer.** Kunci
   harness-nya satu: seed work-buffer kedua sisi
   (`CGenericGameStorage::_ms_WorkBuffer/ms_WorkBufferPos/
   ms_WorkBufferSize/ms_bFailed`, pola `WorkSide` di
   test_models_misc.cpp), `UseDataFence=0` (kecuali CTask), buffer
   70.000 byte + `ms_WorkBufferSize=65000` + pos awal kecil agar
   tidak pernah flush ke file (flush di pos+size >= 65001, TERAMATI
   GenericGameStorage.cpp). Save terbesar di slice ini CStreaming
   26.316 byte — aman. Bandingkan byte tertulis + pos akhir +
   global kelas sesudahnya; untuk Load, isi stream pola lalu
   bandingkan global kelas + pos.
3. **Binding rev_ (TERAMATI pola adapter lama)**: externals yang
   di-asm-label di source rev terikat ke salinan `rev_` bila simbolnya
   terdefinisi di arsip rev, jadi SETIAP global yang dibaca/ditulis
   (timer, cheat, stat, pool pointer, Players, TheCamera, fence)
   harus di-seed di KEDUA sisi lewat `pairData`. Global yang tidak
   terdefinisi di rev (mis. `UseDataFence` sebelum ada definisinya,
   `IsMissionSave`, `SaveStreamedScripts`) tetap harus dicoba
   `pairData` dulu; bila sisi rev gagal resolve, perlakukan sebagai
   global bersama original: reset sebelum tiap sisi + bandingkan
   snapshot/delta (pola TotalLoadSize di test_models_misc.cpp).
   BELUM TERBUKTI per simbol sampai integrator menjalankan nm/resolve
   di build nyata.
4. **Quirk yang harus masuk kasus, bukan dihindari**: CRadar Save
   bit 14-15 record pertama uninitialised di asli (mask 1 byte itu);
   CTheCarGenerators Load index>499 tidak mengonsumsi record
   (desync) dan loop count dibandingkan sebagai uint16;
   CStuntJumpManager Save count != jumlah record occupied;
   CStats Save melipat stat 176 ke 177; CPostEffects Load
   mengabaikan size field; CTask::CreateTask fence 2 byte sebelum
   type; CCarGenerator::Setup heading NaN/Inf = loop tak berujung
   (jangan diuji), pad bits dipertahankan.
5. **Slot array TU-static** (gaExplosion 16x0x88) tidak bisa
   di-seed: observasi hanya lewat getter + Initialise/AddExplosion.
   Sebaliknya gaProjectileInfo/gaShotInfo/gaBulletInfo/gCrossHair
   adalah global bernama dan bisa di-seed pola penuh per sisi
   (sudah terbukti polanya di test_hud_weapons.cpp).
6. **DeleteProjectile adalah tembok** untuk 4 fungsi projectile
   (RemoveProjectile tidak-bisa; RemoveAll/RemoveIf/Update parsial
   hanya jalur tanpa delete): PoolHandle + ClearBlipForEntity +
   CWorld::Remove + delete D0 butuh pool/world hidup.

## Draft kode

`03-saveload-b-weapons-misc-draft.cpp` di folder ini: harness
work-buffer dua sisi + 4 case contoh yang mewakili pola slice ini
(blok sederhana SetPieces/Tag/Shopping/Scripted2dEffects;
Streaming+Stats; PostEffects+CTask::Serialize; CWanted+
CCarGenerator+CBulletTrace). Belum terdaftar di cases.inc/CMake,
belum dijalankan di perangkat. Integrator: salin ke
`device-test/native/tests/`, sesuaikan include `"../framework.h"`,
pecah case per kelompok simbol agar crash satu fungsi tidak
menenggelamkan yang lain (fork per case sudah ada, tapi satu case =
satu vonis untuk semua simbolnya).

## Tabel per fungsi

### SAVELOAD-B

| Alamat | Fungsi | Kelas | State yang dibutuhkan / alasan |
|---|---|---|---|
| 0x577A3C | `CTask::CreateTask()` (6068B) | parsial | id tak dikenal (0/99/9999/-1/1802) fence on/off -> nullptr+pos; id sederhana tanpa payload (205/207/213/216/224/228) + payload kecil (202/204/210/211) dengan fake task-pool per sisi (ms_pTaskPool, stride 0xA8), objek dibandingkan vptr di-nol-kan. Jalur entity/pool ped/anim tidak. |
| 0x5791F0 | `CVehicle::Save()` (268B) | bisa | fake CVehicle 0x758 pola; modelIndex+0x32, VehicleCreatedBy+0x610. PERINGATAN: badan rev hanya menulis model+createdBy ke struct 0x130 nol (komentar source: layout BELUM TERBUKTI) vs asli 268B — A/B kemungkinan MENEMUKAN divergensi matrix/field lain; itu hasil, bukan alasan skip. |
| 0x5792FC | `CVehicle::Load()` (240B) | bisa | stream pola 4+0x130; fake vehicle; seed counter CCarCtrl per sisi (NumRandom/LawEnforcer/Mission/Parked/Permanent) untuk SetVehicleCreatedBy->UpdateCarCount; bandingkan buffer vehicle+counter+pos. Divergensi Extract asli teramati di buffer. |
| 0x579470 | `CStreaming::Save()` (104B) | bisa | seed ms_aInfoForModel[26316] (stride 0x14, status+0x10, flags+0x06) pola+lane status 0..4; save 26316 byte, bandingkan byte+pos. |
| 0x5794D8 | `CStreaming::Load()` (112B) | bisa | stream pola 26316 byte; seed array sama; bandingkan array penuh (hanya flags lane yang berubah: status==1 && byte!=0xFF -> flags|=byte). |
| 0x57C930 | `CTheZones::Save()` (552B) | bisa | seed m_CurrLevel, 3 total (uint16), NavigationZoneArray[380]x0x20, ZoneInfoArray[380]x0x11, MapZoneArray[39]x0x20, ZonesVisited[10][10], ZonesRevealed; total kecil 0..5 dan penuh 380/380/39. |
| 0x57CB58 | `CTheZones::Load()` (328B) | bisa | Load memanggil Init() dulu (Level byte +0x1F tiap zone dipertahankan — pola seeding menutupi); stream pola sesuai total; bandingkan semua array+total+visited/revealed. |
| 0x57D4F0 | `CScriptResourceManager::Save()` (480B) | bisa | instance CTheScripts::ScriptResourceManager 0x708 (75x0x18: model+0, scriptPtr+8, type+0x10); scriptPtr=&ScriptsArray[k] per sisi (stride 0x130, streamed byte+0x117, brain+0x119); SaveStreamedScripts 0/1; type 1/2/3, model spesial 290..299 dengan ms_modelInfoPtrs[model] -> buffer nama palsu (nama di +0xC). Kecuali quirk scriptPtr null+type!=0 (crash). |
| 0x57D6D0 | `CScriptResourceManager::Load()` (384B) | parsial | hanya count=0 dan entri type 0/3 (tanpa RequestModel/RequestSpecialChar); scriptPtr hasil dinormalisasi jadi indeks (ptr-ScriptsArray)/0x130. LoadAllRequestedModels(false) tetap dipanggil di akhir — asumsi aman saat request-list kosong BELUM TERBUKTI, case sendiri (fork). Jalur request/streaming tidak. |
| 0x57F5A8 | `CRestart::Save()` (904B) | bisa | seed semua static CRestart (points/headings/whenToUse 10+10, count uint16 0..10, override/fade/extra coors-radius-heading); format count+per titik (CVector+float+int32). |
| 0x57F930 | `CRestart::Load()` (464B) | bisa | Initialise() dulu; stream pola; bandingkan semua static termasuk OverrideHeading/bOverrideRespawn* yang tidak disimpan. Count <=10 agar tidak overflow array[10]. |
| 0x57FCC8 | `CRadar::Save()` (488B) | bisa | seed ms_RadarTrace[250]x0x30 (pola test_hud_weapons), IsMissionSave 0/1, fake entry-exit pool per sisi (mp_poolEntryExits -> {base,flags,size}, stride 0x40) untuk pEntryExit valid/null; MASK bit 14-15 flagBytes record-0 saja (asli uninitialised, rev 0 — quirk terdokumentasi source). |
| 0x57FEB0 | `CRadar::Load()` (340B) | bisa | Initialise() dulu; m_currentSlotVersionNumber <4 (175 record) dan >=4 (250); pEntryExit 0/indeks valid/flag negatif; bandingkan trace dengan pEntryExit dinormalisasi ke indeks pool. |
| 0x580004 | `CTheCarGenerators::Save()` (360B) | bisa | seed CarGeneratorArray[500]x0x20 pola + lane m_level+0x1C/m_used+0x1D, ProcessCounter, GenerateEvenIfPlayerIsCloseCounter, m_SpecialPlateHandler (15x0x10 + count+0xF0). |
| 0x58016C | `CTheCarGenerators::Load()` (368B) | bisa | Init() dulu (hanya m_used+plate head dibersihkan); stream pola; kasus index>499 (record TIDAK dikonsumsi -> desync quirk) dan count besar (loop banding uint16) dibuat eksplisit; bandingkan array+handler+counter. |
| 0x580720 | `CStats::Save()` (368B) | bisa | seed StatTypesFloat 0x148, StatTypesInt 0x37C, PedsKilledOfThisType 0x80, LastMissionPassedName 8, FavoriteRadioStationList 0x38, TimesMissionAttempted 0x190, StatMessage[128]x0x10 (processed+0x2); PopulateFavoriteRadioStationList membaca AERadioTrackManager+0x18 listen[14] — seed per sisi. Bandingkan byte save + array sesudah (stat 176 dilipat ke 177 lalu dinolkan). |
| 0x580890 | `CStats::Load()` (164B) | bisa | stream pola ~1,9KB; bandingkan semua array di atas (StatMessage hanya byte processed yang berubah). |
| 0x580934 | `CSetPieces::Save()` (120B) | bisa | NumSetPieces (termasuk 0/negatif/besar) + aSetPieces[210]x0x20 pola; save selalu count+array penuh. |
| 0x5809AC | `CSetPieces::Load()` (52B) | bisa | stream pola 4+210*0x20; bandingkan NumSetPieces+array. |
| 0x580BFC | `CTagManager::Save()` (132B) | bisa | ms_numTags 0..150, ms_tagDesc[150]x0x10 pola (alpha+0x8); save count+alpha per tag. |
| 0x580C80 | `CTagManager::Load()` (108B) | bisa | count <=150 (di atas itu overflow ke ms_numTags sendiri — jangan); bandingkan desc+ms_numTags+ms_numTagged (tidak dihitung ulang, quirk). |
| 0x580E54 | `CShopping::Save()` (212B) | bisa | ms_numPriceModifiers 0..20 (ms_priceModifiers 20x8), ms_numBuyableItems 0..560 (ms_bHasBought[560]); count negatif: loop kosong + save ukuran negatif no-op. |
| 0x580F28 | `CShopping::Load()` (140B) | bisa | stream pola sesuai count dalam cap di atas; bandingkan modifier+bHasBought+count. |
| 0x581440 | `CStuntJumpManager::Save()` (184B) | bisa | fake pool per sisi: mp_poolStuntJumps -> {storage,flags,size,freeIndex} (offset 0/8/0x10/0x14), storage 256x0x44 pola, flags 256 (bit7=free), m_iNumJumps sengaja != jumlah occupied (quirk count vs record). |
| 0x5814F8 | `CStuntJumpManager::Load()` (232B) | bisa | fake pool sama (size mis. 8 dan 256, freeIndex bervariasi, slot occupied/free campuran); count 0/negatif/kecil; bandingkan storage+flags+freeIndex+m_iNumJumps. Pool penuh -> AllocSlot nullptr lalu load ke nullptr: JANGAN (crash), kecuali ms_bFailed=1. |
| 0x582958 | `CScripted2dEffects::Save()` (4B) | bisa | badan kosong 4B: panggil, pos work-buffer tidak berubah. |
| 0x58295C | `CScripted2dEffects::Load()` (4B) | bisa | badan kosong 4B: panggil, pos work-buffer tidak berubah. |
| 0x582960 | `CTask::Serialize()` (176B) | bisa | fake vtable (slot 5 GetTaskType -> stub adapter, pola test_tasks), fence on/off; seed UseDataFence/currentSaveFenceCount/DataFence per sisi; bandingkan byte (fence uint16 + type int32) + counter. |
| 0x582A10 | `CPostEffects::Save()` (124B) | bisa | seed global PostEffects lewat Load pola dulu (pola serialize_copies terverifikasi: .data asli vs rev neutered beda), lalu Save; bandingkan 4+0x15C byte. CopyValues sendiri sudah verified. |
| 0x5837A8 | `CPostEffects::Load()` (68B) | bisa | stream 4+0x15C pola, termasuk size field salah (diabaikan, quirk); hasil diamati lewat Save berikutnya + pos. |

### WEAPONS-MISC

| Alamat | Fungsi | Kelas | State yang dibutuhkan / alasan |
|---|---|---|---|
| 0x239EEC | `__cxx_global_array_dtor` (4B) | tidak-bisa | simbol lokal duplikat __cxx_global_array_dtor (bare ret 4B, banyak TU); tidak ada nama unik untuk dlsym A/B. Hanya bukti struktural. |
| 0x239F08 | `__cxx_global_array_dtor` (4B) | tidak-bisa | idem 0x239EEC (TU WeaponInfo.cpp). |
| 0x6E6700 | `CBulletTrace::Update()` (36B) | bisa | fake objek 0x2C pola (bIsUsed+0x18, TimeCreated+0x1C, LifeTime+0x20), timer per sisi; edge elapsed==LifeTime, LifeTime=0, wrap uint32, bIsUsed byte >1. |
| 0x6FC638 | `CBulletInfo::Update()` (2012B) | parsial | gaBulletInfo[8]x0x38 pola: semua inactive; aktif tapi newPos di luar +-3000 (expiry+deactivate, posisi tak berubah, tanpa ProcessLineOfSight); owner tipe-ped palsu -> IsPointerValid butuh fake ms_pPedPool per sisi (storage palsu, indeks jauh). Jalur hit/damage/FX/audio tidak. |
| 0x6FCFAC | `CExplosion::AddExplosion(CEntity*, CEntity*, eExplosionType, CVector, unsigned int, unsigned char, float, unsigned char)` (3292B) | parsial | type default (di luar enum), owner/exploding null, makeSound=0, srand sama sebelum tiap sisi (fuel rand); bandingkan return + getter type/pos/counter/sound (slot array TU-static, tak bisa di-seed langsung); isi 16 slot lalu panggilan ke-17 return false. Efek samping bersama: AddPermanentShadow/CamShake/pad shake asli. Jalur FX/audio/trigger/fire tidak. |
| 0x6FDC88 | `CExplosion::Update()` (1708B) | parsial | sesudah Initialise (semua inactive = no-op) dan slot aktif type-default dengan ActivationTime masa depan (continue). Sesudah aktivasi lewat + force 0 hanya sekali aman; update berikutnya masuk cabang SetPeds/Cars/WorldOnFire — jangan. Observasi hanya via getter. |
| 0x6FE51C | `CProjectileInfo::AddProjectile(CEntity*, eWeaponType, CVector, float, CVector*, CEntity*)` (2520B) | parsial | type default + creator null: slot bebas tapi ms_apProjectile[slot] null -> false; semua 32 slot aktif -> false. Seed gaProjectileInfo[32]x0x38 + ms_apProjectile per sisi. Pembuatan CProjectile/world/FX/blip tidak. |
| 0x6FEEF4 | `CProjectileInfo::RemoveDetonatorProjectiles()` (212B) | parsial | tidak ada satchel aktif (inactive + aktif type lain): no-op, bandingkan slot. Jalur explode satchel tidak. |
| 0x6FEFC8 | `CProjectileInfo::RemoveProjectile(CProjectileInfo*, CProjectile*)` (480B) | tidak-bisa | selalu DeleteProjectile: PoolHandle (ms_pObjectPool) + ClearBlipForEntity + CWorld::Remove + delete vtable D0; projectile null pun crash di PoolHandle. Butuh objek pool/world hidup. |
| 0x6FF1A8 | `CProjectileInfo::RemoveNotAdd(CEntity*, eWeaponType, CVector)` (112B) | parsial | type default = no-op teramati. Type grenade/molotov/rocket memanggil AddExplosion (makeSound=1: audio/FX/shadow/camshake) — hanya lewat case AddExplosion parsial, bukan di sini. |
| 0x6FF218 | `CProjectileInfo::Update()` (3288B) | parsial | semua inactive; aktif type grenade/teargas(di luar jendela choking)/satchel(tanpa damage)/default, expiry masa depan, owner null, fake projectile 0x1F8 (m_pMat+0x18 null, pos+0x08, physicalFlags+0x64, moveSpeed+0x68, elasticity+0xC0): elasticity grenade lambat -> 0.03, OldCoors refresh. Rocket/HS/molotov/flare/expiry-delete tidak (LOS/FX/delete). |
| 0x700068 | `CProjectileInfo::RemoveAllProjectiles()` (212B) | parsial | semua inactive = no-op. Slot aktif -> DestroyFx+DeleteProjectile, tidak aman (lihat RemoveProjectile). |
| 0x70013C | `CProjectileInfo::RemoveIfThisIsAProjectile(CObject*)` (208B) | parsial | object tidak ada di ms_apProjectile / cocok tapi inactive -> false. Cocok+aktif -> delete, tidak aman. |
| 0x7004A8 | `CShotInfo::Update()` (1196B) | parsial | gaShotInfo[100]x0x30 pola: semua inactive; aktif type spraycan/extinguisher dengan m_bSprayPaintDone=1 + owner null (expiry/decay 0.96^step/radius tumbuh/gerak posisi); seed aWeaponInfo (flags+0x18), timer/ms_fTimeStep/m_FrameCounter per sisi. Flamethrower (SetWorldOnFire) dan near-ped damage/fire tidak. |
| 0x707C9C | `FireOneInstantHitRound(CVector*, CVector*, int)` (664B) | tidak-bisa | tanpa early-exit: AddLight + CWorld::ProcessLineOfSight (sector/collision world) + CBulletTraces::AddTrace + water/audio/damage. State world hidup tidak terisolasi. |
| 0x70801C | `CVehicle::DoDriveByShootings()` (888B) | parsial | HANYA gate: pDriver+0x5A0 null / driver non-player (m_nPedType+0x720 bukan 0/1) -> return, buffer tak berubah. PERINGATAN: badan rev hanya gate ini vs asli 888B — jalur driver-player pasti divergen/hilang; jangan klaim verified penuh dari gate saja. |
| 0x708394 | `CVehicle::DoFixedMachineGuns()` (180B) | parsial | modelIndex+0x32 != 564 -> no-op; ==564 tapi timer gate FireFixedMachineGuns belum lewat -> no-op. Jalur menembak tidak (lihat 0x708448). |
| 0x708448 | `CVehicle::FireFixedMachineGuns()` (596B) | parsial | HANYA gate timer: now <= m_LastTimeGunFired+0x690+100 -> return tak berubah. Badan rev hanya gate+set timer vs asli 596B; jalur firing tidak ada di rev. |
| 0x708BE0 | `CWeaponEffects::Init()` (208B) | tidak-bisa | sesudah init slot gCrossHair: CTxdStore Push/SetCurrentTxd(FindTxdSlot("particle")) + RwTextureRead x3 (TXD/texture/RW hidup). Tulisan slot tak teramati bila jalur texture crash. |
| 0x708CB0 | `CWeaponEffects::Shutdown()` (76B) | parsial | gpCrossHairTex + gpCrossHairTexFlight[2] null per sisi -> RwTextureDestroy(nullptr) x3, pointer tetap null. Pointer texture hidup tidak. |
| 0x708DF0 | `CWeaponEffects::Render()` (3508B) | parsial | widescreen on (TheCamera+0x43=1 per sisi) -> return; widescreen off + Players[0..1].pPed null (CWorld::Players stride 0x1D8 per sisi) + clearTargetTimer kedaluwarsa -> m_bRender dibersihkan. Seed gCrossHair[2]x0x2C + timer. Jalur render sprite/RW tidak. |

### AI-KECIL

| Alamat | Fungsi | Kelas | State yang dibutuhkan / alasan |
|---|---|---|---|
| 0x505D2C | `CWanted::SetWantedLevel(int)` (132B) | bisa | fake CWanted 0x3A0 pola (CrimesBeingQd+0x38 stride 0x28, m_WantedLevel+0x2C, flags+0x1E); seed MaximumWantedLevel/nMaximumWantedLevel, CCheat::m_aCheatsActive[0x49], timer, StatTypesInt[11]/[12] (stat 131/132 dari UpdateWantedLevel) per sisi; level -2..10 x max 0..6 x cheat on/off x PoliceBackOff bits; bandingkan objek+stat+global max. |
| 0x5060D0 | `CWanted::NumOfHelisRequired()` (52B) | bisa | m_WantedLevel -2..10 x bit PoliceBackOff/Garage/EverybodyBackOff; return saja + objek tak berubah. |
| 0x68F54C | `CCarGenerator::CalcNextGen()` (20B) | bisa | timer per sisi termasuk wrap 0xFFFFFFFD..; this tidak dibaca (tetap fake objek 0x20). |
| 0x690458 | `CCarGenerator::Setup(float, float, float, float, int, short, short, unsigned char, unsigned char, unsigned char, unsigned short, unsigned short, unsigned char, unsigned char)` (264B) | bisa | fake objek 0x20 pola (pad bit 5..7 byte+0x0D dan m_pad12/m_pad1E dipertahankan); heading 0/90/359.9/360/-90/720.5/besar hingga (NaN/Inf heading = loop tak berujung di asli — jangan); koordinat edge Fixed8 saturasi; timer per sisi untuk NextGen=timer+1. |

## Kebutuhan state bersama (ringkas untuk integrator)

- Work-buffer per sisi: `_ZN19CGenericGameStorage14_ms_WorkBufferE`,
  `...16ms_WorkBufferPosE`, `...17ms_WorkBufferSizeE`,
  `...10ms_bFailedE` + `UseDataFence`/`currentSaveFenceCount`/
  `DataFence` (CTask). Buffer adapter 70.000B, size 65.000, pos 0,
  failed 0, fence 0 kecuali case CTask.
- Timer per sisi: `_ZN6CTimer22m_snTimeInMillisecondsE` (+
  `12ms_fTimeStepE`, `14m_FrameCounterE` untuk ShotInfo).
- Seed ulang pola identik sebelum TIAP operasi; bandingkan sesudah
  tiap operasi; reseed sesudah divergensi agar tidak menular
  (pola test_hud_weapons.cpp).
- Pointer antar-sisi (scriptPtr, pEntryExit, pool storage) tidak
  pernah dibandingkan mentah: normalisasi ke indeks/offset, atau
  pasang sentinel bernilai sama di kedua sisi.
- `srand(seed)` sebelum tiap sisi di mana callee mengonsumsi
  `rand()` (AddExplosion fuel, ShotInfo tidak di jalur parsial ini).
- Ukuran buffer global terbesar: ms_aInfoForModel 26.316x0x14
  (~526KB per sisi, pola via vector), ms_RadarTrace 250x0x30,
  CarGeneratorArray 500x0x20, aSetPieces 210x0x20, gaShotInfo
  100x0x30 — semua muat sebagai static/vector di adapter.
