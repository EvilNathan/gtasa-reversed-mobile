# Proposal adapter A/B — CORE/MATH grup 09 (CPlayerInfo dkk)

Status: DRAFT proposal worker slice. Bukan bukti verified, belum
terintegrasi, belum dijalankan di perangkat. Klaim layout/perilaku
di bawah TERAMATI dari `source/` repo ini (yang sendirinya hasil
disassembly target terkunci) kecuali ditandai INFERENSI/BELUM
TERBUKTI. Tidak ada file bersama, `source/`, ledger, atau perangkat
yang disentuh oleh proposal ini.

## Hitungan (di awal, sesuai permintaan)

Ekstraksi `ledger/functions-arm64.csv` dengan
`subsystem='Core/Math' AND status!='verified'` memberi 730 baris;
filter kelas grup ini memberi **73 baris**, persis rincian tugas:
CPlayerInfo 27, CEntity 23, CRopes 10, CStats 5, CReferences 3,
CObject 2, CEntryInfoList 1, CPtrListSingleLink 1,
CDecisionMakerTypesFileLoader 1. (C1/C2 CPlayerInfo adalah dua
baris ledger berbagi alamat 0x4ED54C; dihitung dua-duanya.)

| Kelas | Total | Bisa-A/B-langsung | Parsial | Tidak-bisa |
|---|---:|---:|---:|---:|
| CPlayerInfo | 27 | 11 | 13 | 3 |
| CEntity | 23 | 3 | 20 | 0 |
| CRopes | 10 | 6 | 4 | 0 |
| CStats | 5 | 0 | 2 | 3 |
| CReferences | 3 | 2 | 1 | 0 |
| CObject | 2 | 0 | 2 | 0 |
| CEntryInfoList | 1 | 1 | 0 | 0 |
| CPtrListSingleLink | 1 | 1 | 0 | 0 |
| CDecisionMakerTypesFileLoader | 1 | 0 | 0 | 1 |
| **Total** | **73** | **24** | **42** | **7** |

Draft adapter untuk 24 fungsi langsung ada di
`g09-playerinfo.cpp` di direktori yang sama (5 case:
`playerinfo_direct`, `ropes_direct`, `ropes_create_swat`,
`references_and_list_flush`, `entity_math_direct`). Draft itu
lolos `g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host;
itu hanya cek sintaks, BUKAN bukti A/B dan bukan cek arm64.

## Definisi klasifikasi

- **Bisa-A/B-langsung**: jalur utama terjangkau dengan pola yang
  sudah terbukti di adapter lama — raw ABI buffer
  (`test_entity.cpp`: `Buf<N>`, `put/get`, header source tidak
  di-include, mangled disalin verbatim dari ledger) plus seed
  global ter-export kedua sisi (`test_core_util.cpp`: resolve
  pointer global orig+rev, seed identik sebelum op, snapshot
  sesudahnya; global orig dan rev adalah salinan terpisah).
  Side effect teramati dan bisa dinormalisasi (offset/indeks,
  bukan pointer mentah).
- **Parsial**: hanya subset cabang yang aman/teramati (guard,
  early-return, no-op, tabel kosong/nonaktif), atau jalur utama
  butuh fixture graph yang belum ada di pola dasar (fake
  vtable/model/store 2d-effect, sektor dunia, pool referensi,
  RW object). **Peringatan integrasi**: di `framework.h`, case
  yang lulus menaikkan persis simbol di daftar `DT_TEST`-nya ke
  verified. Fungsi parsial karena itu tidak boleh didaftarkan
  hanya bermodal cabang guard, kecuali koordinator memang
  menerima cakupan itu sebagai bukti — draft .cpp sengaja tidak
  mendaftarkan satu pun fungsi parsial/tidak-bisa.
- **Tidak-bisa** (di harness terisolasi ini): selalu menyentuh
  file data game, texture/RW live, alokasi task + vtable turunan
  nyata, atau singleton global yang tidak bisa di-seed/di-reset
  per sisi, tanpa cabang aman yang berarti.

Catatan framework yang menentukan desain di bawah:
`dt::Ctx::pair` me-resolve orig dari `libGTASA.so` dan rev dari
`libdtrev.so` (simbol `rev_`-prefixed, tidak menginterposisi
panggilan internal orig); tiap case jalan di child hasil fork,
jadi crash satu case tercatat dan run lanjut — tetapi crash tetap
menghabiskan case itu, dan state global yang dikotori satu op di
dalam case yang sama menular ke op berikutnya kecuali di-seed
ulang (pola `test_core_util.cpp`). `expectMem` memberi toleransi
lane float32 (rel 2e-5, near-miss tercatat) dan `NearF`
menganggap NaN==NaN; lane integer yang ikut tertoleransi adalah
risiko yang sudah pernah menggigit (komentar di
`util_clock_state`), jadi snapshot integer murni harus
dibandingkan eksak, bukan lewat `expectMem`.

## Risiko lintas fungsi

### State global (seed wajib, per sisi)

Global yang harus di-resolve + di-seed identik sebelum op, atau
hasil A/B membandingkan sisa state game-load orig melawan nol rev:

- CPlayerInfo: `CWorld::Players[2]` (stride 0x1D8) +
  `PlayerInFocus`, `CTimer::m_snTimeInMilliseconds/ms_fTimeStep/
  m_FrameCounter`, `CStats::StatTypesFloat[82]/StatTypesInt[223]`,
  `CStreaming::ms_aInfoForModel` (stride 0x14, state +0x10),
  `CWorld::ms_aRepeatSectors/ms_nCurrentScanCode`,
  `CCheat::m_aCheatsActive`, `CClock::ms_nGameClockHours`,
  `TheCamera`, `CHID::currentInstanceIndex`.
- CEntity: `CModelInfo::ms_modelInfoPtrs[20000]`, MI_* (uint16
  model index), `TheCamera` (frustum +0x968/+0xB80/+0xBB0/
  +0xBE0/+0xBF0), `CWorld::ms_aSectors[120*120]/
  ms_aRepeatSectors[16*16]/ms_aLodPtrLists[30*30]/
  ms_listMovingEntityPtrs`, `CWeather::Wind/WindDir`,
  `WindTabel/BannerWindTabel` (rodata), `CTimer` pause/time,
  `gBuildings`, `numBBfailed`, `gpCoronaTexture/gpShadow*Tex`,
  pool node sektor.
- CRopes: `CRopes::aRopes[8]` (stride 0x340) +
  `PlayerControlsCrane`; counter statik `RopeNum` di
  CreateRopeForSwatPed tidak ter-export dan tidak bisa di-seed.
- CStats: seluruh array stat + `StatMessage[128]` +
  `TotalNumStatMessages`, `gString/gString2/gGxtString/
  gGxtString2`, `TheText`, `AudioEngine`, `CWorld::Players`.
- CReferences/list: `pEmptyList`, `aRefs[3000]`,
  `CPools::ms_pEntryInfoNodePool/ms_pPtrNodeSingleLinkPool`
  (pointer pool bisa diganti pool palsu adapter, lalu dipulihkan).
- Function-local static yang tidak bisa di-reset:
  `WorkOutEnergyFromHunger` (lastGameClockHours diinisialisasi
  dari jam saat panggilan pertama, messageDisplayed,
  timeStartMuscleDec), `CPlayerInfo::Process` (oldCoors dkk),
  `CreateRopeForSwatPed` (RopeNum). Untuk yang terakhir draft
  menjaga panggilan orig/rev selalu berpasangan; dua yang lain
  membuat urutan panggilan menentukan hasil — alasan parsial/
  tidak-bisa.

### Vtable / entity graph

- Buffer entity palsu tidak punya vtable sah: fungsi yang
  dispatch virtual (slot 0x150 BlowUpRCBuggy, 0x1B0
  FindClosestCarSectorList, deleting destructor slot 1 di
  CRopes::Shutdown, `CBaseModelInfo::AsAtomicModelInfoPtr/
  CreateInstance/GetRwModelType`) akan crash atau memanggil
  sampah kecuali diberi fake vtable per sisi — pola yang sudah
  ada di `test_entity.cpp` (automobile_helpers: `oVt/rVt`
  menunjuk fungsi eDoors masing-masing sisi, vptr dilewati saat
  memcmp). Fake vtable yang menunjuk stub adapter yang sama
  untuk kedua sisi hanya membuktikan argumen panggilan, bukan
  perilaku callee.
- `CEntity` 0x60, `CPhysical` 0x198, `CObject` 0x1F8,
  `CPlayerInfo` 0x1D8, `CRope` 0x340: banyak fungsi membaca
  field turunan jauh di luar ukuran base (ped +0x585/+0x6AC/
  +0x708, vehicle +0x734/+0x738, object +0x1A4/+0x1A5).
  Buffer adapter harus sebesar kelas turunan yang disimulasikan,
  bukan sebesar base.
- Pointer hasil alokasi (node sektor, node referensi, hook
  object, matrix pool) berbeda alamat antar sisi: bandingkan
  bentuk list (jumlah, urutan, item == entity sendiri, indeks
  slot pool, flag/hint pool), jangan memcmp pointer mentah.
  Sebaliknya pointer yang di-null-kan fungsi (Clear, Flush head)
  aman di-memcmp.
- D0 (deleting destructor) membebaskan memori: buffer harus
  heap-allocated terpisah per sisi dan tidak boleh disentuh
  sesudah panggilan; jangan pernah di stack.

### Float / NaN

- `AddHealth`: fmin/fmax NaN-semantics terdefinisi (health NaN
  menjadi MaxHealth, +Inf tetap +Inf, -Inf tetap -Inf) — aman
  diuji, ada di draft.
- `FindCoorsAlongRope`: fraksi NaN menjadi 0 (quirk fmaxnm),
  clamp [0, 0.999], speed dari node i+1 — aman, ada di draft.
- Cast float->int atas NaN/overflow adalah UB di rev C++ tetapi
  saturasi fcvtzs di orig: hindari di `ModifyMatrixForBannerInWind`
  (posisi), `FindObjectToSteal`/`Add`/`Remove` (sektor dari
  floor), `EvaluateCarPosition` (selisih sudut Inf -> loop
  while tidak berhenti? diff Inf: `while (diff > pi) diff -= 2pi`
  tidak pernah selesai — jangan uji sudut Inf/NaN di sana;
  NaN lolos kedua while dan score NaN tidak pernah < bestScore).
- `CVector::Normalise` vektor nol: hanya x=1, y/z dibiarkan
  (quirk) — relevan di BuildWindSock/CalculateBBProjection/
  banner; draft mencakup kasus degeneratnya.
- `expectMem` menoleransi lane float; untuk output yang murni
  integer (flags, hint pool, ID) pakai perbandingan eksak.

### Quirk yang harus dipertahankan/dibuktikan, bukan diperbaiki

- Ctor CPlayerInfo init parsial: pPed/Score/most field dibiarkan
  sampah, mask flag PlayerPedData mempertahankan bit sampah.
  Draft membuktikan dengan buffer sampah identik.
- `Clear` membersihkan TimeLastEaten pemain in-focus, bukan
  necessarily this; hasil IsCoopGameGoingOn diabaikan di cabang
  parachute.
- `FindObjectToSteal`: threshold skor 1000 tidak pernah
  diperbarui (objek cocok terakhir menang), scan code
  dibandingkan tapi tidak ditulis, matrix ped di-deref walau null.
- `EvaluateCarPosition`: pembagi -2pi (skor mengecil dengan
  |diff|), float args FindClosestCarSectorList tidak dipakai.
- `RegisterRope`: return 1/0 bukan indeks slot, FixedAtNode
  tidak di-clamp ke 31 (uji >31 pada rope existing = tulis OOB
  ke slot berikutnya — jangan), RopeType terpotong uint8,
  node 1..31 type 4..7 speed-nya dibiarkan.
- `CreateRopeForSwatPed`: tabel penuh tetap return ID would-be
  dan counter maju; -1 praktis tidak pernah.
- `CRopes::Shutdown`: slot RopeType==0 dilewati total (hook
  bocor), hook di-deref tanpa cek bila ada carried object.
- `CStats`: stat 82..119 membaca sebelum StatTypesInt (jangan
  uji), Load* tanpa bounds check (index file, count >128),
  ConstructStatLine/BuildStatLine menulis global string.
- Flush list: byte basi node tidak dibersihkan, item tidak
  dihapus, list kosong tidak menyentuh pool, list siklik
  berputar selamanya dan me-re-free slot.
- `CEntity::Add/Remove`: tipe di luar 1..5 men-deref head null
  (crash quirk), GetBoundRect hanya 4 sudut.
- `GetRandom2dEffect`: count dibatasi 32, pick dari
  `rand() & 0xFFFF`; reseed libc rand sebelum tiap sisi bila
  jalur cocok diuji (orig dan rev sama-sama PLT rand — INFERENSI
  dari source rev yang memakai std::rand).

### Crash yang disengaja dihindari

pPed/pRemoteVehicle/matrix/model/col null pada fungsi tanpa cek
null (GetPos/GetSpeed/AddHealth/FindObjectToSteal/
UpdateRpHAnim/FindTriggerPointCoors/CalculateBBProjection/
MakePlayerSafe pad null bila ped type bukan 0/1), model index
negatif/besar ke ms_modelInfoPtrs, index stat/decision di luar
array, node list bukan slot pool (indeks flag hasil aritmetika
pointer liar), double-free D0/Flush, dan file yang tidak ada di
app test (CStats Load*, decision maker) yang perilakunya BELUM
TERBUKTI di harness ini.

## Rincian per fungsi

Kolom "Desain adapter / alasan": untuk langsung = desain di
draft .cpp; parsial = cabang aman + yang belum terbukti;
tidak-bisa = penghalang.

### CPlayerInfo (27) — source/game/Core/PlayerInfo.cpp, size 0x1D8

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| CPlayerInfo() C1 | 0x4ED54C | langsung | Buffer sampah identik 0x1D8, seed StatTypesFloat[22]+StatTypesInt[105] (GetFatAndMuscleModifier 7/8), memcmp penuh membuktikan init parsial + mask flag |
| CPlayerInfo() C2 | 0x4ED54C | langsung | Sama seperti C1 (satu body, dua simbol ledger) |
| Clear() | 0x4ED634 | langsung | Seed Players/PlayerInFocus/TimeMs; specCar palsu (flag +0x64 bit26); parachuteReferenced=false. Cabang parachute (streaming) tidak dicakup — lihat risiko |
| StreamParachuteWeapon(bool) | 0x4ED738 | parsial | Aman: arg=false+tidak ter-reference (no-op), timer decrement. Belum: RequestModel/SetModelIsDeletable (antrean streaming global), vehicle type 3/4 + CalculateGroundHeight kamera |
| SetLastTargetVehicle(CVehicle*) | 0x4ED860 | parsial | Butuh fixture referensi: pEmptyList palsu per sisi, vehicle palsu, normalisasi node (ppReferenceAddress == &pLastTargetVehicle). Register/CleanUpOldReference sendiri di luar grup |
| Process(int) | 0x4ED8B0 | tidak-bisa | 7420 byte: pad, kamera, alokasi task + vtable task/vehicle, sektor dunia, streaming, touch, statik lokal chase. pPed di-deref tanpa cek |
| WorkOutEnergyFromHunger() | 0x4EF5AC | parsial | Guard aman: cheat 0x4C, pad, menu/kamera/cutscene, coop, remote, pPed null, attach. Jalur jam berubah: Say/shake/HUD/stat + statik lokal tak bisa di-reset |
| GivePlayerParachute() | 0x4EF840 | parsial | Early: timer 0, model 0x173 belum loaded (seed ms_aInfoForModel). Loaded: GiveWeapon di ped palsu (array weapon/model) belum teramati penuh |
| FindObjectToSteal(CPed*) | 0x4EF89C | parsial | Fixture sektor: seed ms_aRepeatSectors list objek per sisi + scan code, ped+matrix palsu, return dinormalisasi ke indeks objek. Quirk threshold; posisi NaN jangan |
| FindClosestCarSectorList(...) | 0x4EFB2C | parsial | Aman: list kosong/terfilter (scan code, flag, tipe), penandaan scan code. Utama: AllocateMatrix, vtable 0x1B0, GetBoundCentre model/col, GetNearestCarDoor, geometry, cranes |
| IsPlayerInRemoteMode() | 0x4F01D4 | langsung | pRemoteVehicle null/non-null x bAfterRemoteVehicleExplosion |
| EvaluateCarPosition(...) | 0x4F01F4 | parsial | Cabang skor >= bestScore (no-op) aman dengan ped/entity+matrix palsu. Cabang menang butuh GetNearestCarDoor; sudut Inf = loop tak berhenti |
| GetSpeed() | 0x4F031C | langsung | Ped palsu 0x800: di kendaraan/tidak, moveSpeed +0x68 entity terpilih |
| GetPos() | 0x4F0340 | langsung | Matrix vs transform (+0x30 vs +0x08), kendaraan vs ped |
| IsRestartingAfterDeath() | 0x4F0770 | langsung | PlayerState 0..4 |
| IsRestartingAfterArrest() | 0x4F0780 | langsung | PlayerState 0..4 |
| IsRestartingAfterMissionFailed() | 0x4F0790 | langsung | PlayerState 0..4 |
| KillPlayer() | 0x4F07A0 | parsial | PlayerState!=0 no-op aman. Utama: Darkel, AddBigMessage/TheText, IncrementStat 0x87 (seed stat bisa), GangWars — efek HUD tak teramati |
| ArrestPlayer() | 0x4F07F8 | parsial | Sama: no-op aman; utama Darkel/stat 0x85/GangWars |
| PlayerFailedCriticalMission() | 0x4F0834 | parsial | No-op aman; utama GameState/TimeOfLastEvent bisa di-seed+snapshot, Darkel tidak |
| CancelPlayerEnteringCars(CVehicle*) | 0x4F0870 | langsung | Body kosong (ret tunggal); arg null/non-null, buffer utuh |
| MakePlayerSafe(bool,float) | 0x4F0874 | parsial | Cabang false mungkin: wanted/pad/playerData palsu + pool vehicle kosong untuk SetAllCarsCanBeDamaged. True: law enforcers, fire/explosion/projectile, ClearTasks, fokus ped |
| BlowUpRCBuggy(bool) | 0x4F0B50 | parsial | Early: remote null, flag +0x29 bit3. Utama: CRemote global + vtable slot 0x150 (fake vtable hanya membuktikan argumen) |
| SetPlayerSkin(const char*) | 0x4F0BE8 | tidak-bisa | Selalu DeletePlayerSkin + GetSkinTexture (file/RW texture); strncpy 0x20 saja tidak cukup dan tidak bisa dipisah |
| LoadPlayerSkin() | 0x4F0C30 | tidak-bisa | Sama: selalu load texture dari m_skinName |
| DeletePlayerSkin() | 0x4F0C68 | parsial | Texture null no-op aman. Non-null butuh RwTexture asli untuk RwTextureDestroy; palsu = crash |
| AddHealth(int) | 0x4F0C94 | langsung | Ped palsu health +0x6AC, MaxHealth uint8, termasuk NaN/±Inf dan amount ekstrem |

### CEntity (23) — source/game/Core/Entity.cpp, size 0x60

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| ~CEntity() D0 | 0x4CA72C | parsial | Heap buffer per sisi, m_pLod/m_pRwObject/pReferences null (+varian referensi palsu+pEmptyList, efek teramati lewat owner slot). Jalur DeleteRwObject RW dan LOD belum; jangan sentuh sesudah free |
| SetModelIndex(uint) | 0x4CA790 | parsial | Seed ms_modelInfoPtrs model palsu (flags/num2dEffects) + MI_*; bIsVisible=0 membuat CreateRwObject early-return. Visible = CreateInstance virtual RW |
| CreateEffects() | 0x4CAAF0 | parsial | Model 0 effect (hanya clear roadsign flag) dan type 0 (light flag) aman dengan fake vtable GetRwModelType + store 2d-effect. Type 1/3/6/7/8+: FX, script brain, entry-exit (+srand quirk), roadsign atomic, escalator |
| DestroyEffects() | 0x4CB0D0 | parsial | 0 effect / type default no-op aman. Type 1/3/6/7: FX, brain, entry-exit pool, RpAtomicDestroy |
| CreateRwObject() | 0x4CB298 | parsial | bIsVisible=0 early-return. Visible: CreateInstance, moving list, streaming AddEntity, CreateEffects, pipeline query |
| AttachToRwObject(RwObject*,bool) | 0x4CB494 | parsial | Tidak visible early; visible+object null (m_pRwObject=null) teramati. Non-null: matrix pool, AddRef, streaming, effects |
| UpdateRpHAnim() | 0x4CBB00 | parsial | Tanpa cek null: hanya clump palsu kosong (GetFirstAtomic null) yang aman. Skin hierarchy update RW belum |
| PreRender() | 0x4CBDC0 | parsial | Model 0 effect + bHasPreRenderEffects=0: flag hasBeenPreRendered + IncreaseAlpha teramati. Cabang tipe/model: lights, pickup, flare rand, shadow/corona, glass, traffic light |
| ModifyMatrixForTreeInWind() | 0x4CC980 | parsial | Pause (seed CTimer) / RwObject null early. Utama: frame RW palsu, WindTabel, FindWindModifier global, RwFrameUpdateObjects |
| ModifyMatrixForCrane() | 0x4CCB44 | parsial | Pause / RwObject null early. Utama: modelling frame palsu + SetRotateZOnly + RwFrameUpdateObjects |
| PreRenderForGlassWindow() | 0x4CCBF0 | parsial | Model type 0x2800 no-op aman (seed model palsu). Selain itu CGlass::AskForObjectToBeRenderedInGlass global + bIsVisible=0 |
| BuildWindSockMatrix() | 0x4CCC44 | langsung | Seed WindDir, matrix disediakan, RwObject null; termasuk WindDir degenerat |
| RenderEffects() | 0x4CCE98 | parsial | bHasRoadsignText=0 early. Roadsign: RenderRoadsignAtomic + posisi kamera |
| Render() | 0x4CCF24 | parsial | RwObject null early. Utama: callback render atomic +0x70 / RpClumpRender, streaming, render state jellyfish |
| GetIsBoundingBoxOnScreen() | 0x4CD360 | parsial | Fixture kamera+model+col: seed TheCamera frustum kedua sisi, numBBfailed snapshot, matrix/transform. Dot NaN masuk jalur gagal; signbit memilih sudut |
| Add() | 0x4CD574 | parsial | GetBoundRect (model/col) + Add(rect): seed array sektor kosong, bandingkan bentuk list + flag/hint pool node. Array sektor besar rawan polusi antar op; tipe di luar 1..5 crash |
| Add(CRect const&) | 0x4CD5C0 | parsial | Sama, termasuk BIG building ke ms_aLodPtrLists; clamp rect/sektor, NaN rect jangan (cast sektor) |
| Remove() | 0x4CD888 | parsial | Sektor kosong no-op; terisi butuh node pra-insersi per sisi + normalisasi. Bound rect sama seperti Add |
| ModifyMatrixForBannerInWind() | 0x4CDD60 | langsung | Seed Wind/timer/pause, matrix disediakan, RwObject null; posisi finite kecil saja (cast int) |
| SetRwObjectAlpha(int) | 0x4CE054 | parsial | RwObject null early; type byte bukan 1/2 no-op. Type 1/2: geometry/material callback RW, alpha terpotong uint8 |
| FindTriggerPointCoors(int) | 0x4CE134 | parsial | Butuh store 2d-effect per sisi (Get2dEffect: fake vtable GetRwModelType=0, m_n2dEffects offset) + matrix; tidak ketemu = (0,0,0) |
| CalculateBBProjection(...) | 0x4CE1FC | langsung | Model/col palsu di ms_modelInfoPtrs[1234] (dipulihkan), matrix basis bervariasi, 4 output Vec; sumbu dominan x/y/z, extent/matrix nol |
| GetRandom2dEffect(int,uchar) | 0x4CEDF8 | parsial | 0 effect/tidak cocok = null aman (fixture store sama seperti FindTrigger). Cocok: reseed rand per sisi; checkEmpty = ped attractor manager global |

### CRopes (10) — source/game/Core/Ropes.cpp, aRopes[8] stride 0x340

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| Init() | 0x4F7C0C | langsung | aRopes sampah identik; hanya RopeType[8]+PlayerControlsCrane berubah, memcmp penuh sah |
| Update() | 0x4F7C54 | parsial | Semua slot nonaktif no-op. Aktif = CRope::Update (fisika node, kamera, pickup, hook) di luar grup |
| Render() | 0x4F92F0 | parsial | Nonaktif no-op. Aktif = CRope::Render RW |
| Shutdown() | 0x4F9564 | parsial | Nonaktif + aktif tanpa hook/carried (RopeType dibersihkan) aman. Hook/carried: flag physical, CWorld::Remove, delete vtable slot 1; quirk slot type 0 dilewati |
| RegisterRope(...) | 0x4F96D8 | parsial | Layout node/return/tabel penuh/existing bisa diuji untuk type non-hook (mis. 8/9/255) atau hook sudah ada; connected palsu + pEmptyList + seed timer. Type 1..7 membuat hook object (pool CObject+model) belum; FixedAtNode>31 jangan |
| SetSpeedOfTopNode(uint,CVector) | 0x4F9FC4 | langsung | Tabel seed; cocok/tidak; ID tabel >=2^32 tak terjangkau |
| FindCoorsAlongRope(uint,float,...) | 0x4FA0D4 | langsung | Clamp/NaN/Inf fraksi, outSpeed null, miss tidak menyentuh output |
| IsCarriedByRope(CPhysical*) | 0x4FA270 | langsung | Null, hit, miss, slot nonaktif diabaikan |
| FindRope(u64) | 0x4FA410 | langsung | Duplikat ID (slot aktif pertama), nonaktif dilewati, ID penuh 64-bit |
| CreateRopeForSwatPed(CVector const&) | 0x4FA678 | langsung | Panggilan berpasangan saja (counter statik tak bisa di-seed); type 8 tanpa hook; tabel penuh quirk. Nilai absolut pertama tidak di-assert |

### CStats (5) — source/game/Core/Stats.cpp, semua static

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| Init() | 0x4FA6E4 | tidak-bisa | Selalu: AudioEngine listen times + LoadActionReactionStats + LoadStatUpdateConditions (file DATA\). Reset array/counter saja tidak bisa dipisah; perilaku file hilang BELUM TERBUKTI |
| LoadActionReactionStats() | 0x4FAB1C | tidak-bisa | File DATA\AR_STATS.DAT, sscanf, index tanpa bounds check ke StatReactionValue[59] |
| LoadStatUpdateConditions() | 0x4FABF0 | tidak-bisa | File DATA\STATDISP.DAT, count tanpa cap 128, strcpy label; TotalNumStatMessages direset sebelum loop |
| ConstructStatLine(int,uchar) | 0x4FBFD0 | parsial | Line di luar jangkauan/kategori kosong mengembalikan count; seed array stat+global. Jalur teks: TheText/gString/gGxt, audio radio, FindPlayerPed, gang/tag/stunt global |
| BuildStatLine(char*,void*,int,void*,int) | 0x4FDB7C | parsial | Label null early-return. Cabang sprintf menulis gString2 (teramati per sisi) tetapi selalu diakhiri FinishLine: TextGet/FilterOutTokens/AsciiToGxt atas TheText yang belum terinisialisasi di harness |

### CReferences (3) — source/game/Core/References.cpp

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| Init() | 0x4F3B04 | langsung | Bandingkan rantai 3000 node sebagai offset dari aRefs per sisi (agregat mismatch), ppReferenceAddress null |
| ListSize(CReference*) | 0x4F3B3C | langsung | Null + rantai palsu read-only; siklik jangan |
| RemoveReferencesToPlayer() | 0x4F3ED0 | parsial | Tanpa vehicle/ped aman bila Players/PlayerInFocus/HID di-seed (FindPlayer* membaca global itu). Utama: resolve referensi ped/vehicle palsu + playerData group index tanpa bounds check + ms_groups SetLeader/Process |

### CObject (2) — source/game/Objects/Object.cpp, size 0x1F8

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| SetupLighting() | 0x4F59D4 | parsial | bRenderScorched=0 (phys flags +0x64 bit29) dan bLightObject=0 (entity flags +0x28 bit28) -> false aman. Scorched/utama: SceneWorld replace, ActivateDirectional, point lights, lighting from collision |
| RemoveLighting(bool) | 0x4F5ADC | parsial | reset=false no-op aman. reset=true: RemoveLights (kecuali scorched) + SetAmbientColours + DeActivateDirectional, semua state RW global |

### Sisanya (3)

| Fungsi | Alamat | Kelas | Desain adapter / alasan |
|---|---|---|---|
| CEntryInfoList::Flush() | 0x4CFFD8 | langsung | Pool palsu per sisi dipasang ke ms_pEntryInfoNodePool lalu dipulihkan; urutan list acak indeks, flag generasi dipertahankan, hint, byte basi, list kosong dengan pool null |
| CPtrListSingleLink::Flush() | 0x4F2978 | langsung | Pola pool palsu yang sama; item utuh, next basi, list kosong pool null |
| CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker() | 0x560780 | tidak-bisa | Singleton decision types (alokasi 0xF1C0), unload 20 slot, parse 15 file data\decision\allowed\ dengan sscanf + index event tanpa cek; tidak ada cabang aman |

## Urutan integrasi yang disarankan

1. Integrasikan draft .cpp apa adanya (5 case, 24 simbol
   langsung) sebagai file test baru; jangan gabung ke
   `test_entity.cpp`/`test_core_util.cpp` agar kegagalan grup ini
   tidak menyeret case lama. Perhatian: case mengotori global
   (aRopes, Players, stat, timer, WindDir) — aman selama fork
   per case dan seed ulang di dalam case, seperti draft.
2. Parsial gelombang berikutnya yang fixture-nya paling murah:
   SetLastTargetVehicle + RemoveReferencesToPlayer (pEmptyList
   palsu), FindObjectToSteal (sektor repeat), GetIsBoundingBoxOnScreen
   (kamera+model+col), RegisterRope type non-hook, D0 heap,
   Add/Add(rect)/Remove (sektor+pool node). Masing-masing butuh
   keputusan koordinator soal cakupan sebelum didaftarkan.
3. Sisanya (render/RW/file/task) tetap reversed dengan alasan
   di tabel ini, sesuai level bukti di `device-test/README.md`:
   struktural saja tidak menaikkan status.

## Yang tidak dilakukan proposal ini

Tidak ada commit/push, tidak ada perubahan `source/`, ledger,
file bersama (`framework.h`, `cases.inc`, test lama), dan tidak
ada akses perangkat/ADB. Satu-satunya file yang ditulis adalah
proposal ini dan draft `.cpp` pasangannya.
