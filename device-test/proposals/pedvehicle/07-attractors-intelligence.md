# Proposal A/B — PED+VEHICLE kelompok 07: attractors + intelligence

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat).
Draft adapter pendamping: `07-attractors-intelligence.cpp` (subset bisa-A/B,
belum diintegrasikan ke `native/tests/`).

Sumber: `ledger/functions-arm64.csv` filter persis `subsystem='Ped'`,
`status!='verified'`, dan (`class` mengandung `Attractor` atau
`class in (CPedIntelligence, CPedTaskPair, CPedScriptedTaskRecord)`);
`source/game/Peds/{PedAttractor,PedAttractorManager,PedShelterAttractor,
PedPizzaAttractor,PedAtmAttractor,PedSeatAttractor,PedStopAttractor,
PedTriggerScriptAttractor,PedLookAtAttractor,PedScriptedAttractor,
PedParkAttractor,PedStepAttractor,PedAttractorPedPlacer,AttractorScanner,
PedIntelligence,PedTaskPair,PedScriptedTaskRecord}{.h,.cpp}`;
pola adapter `device-test/native/tests/test_hud_weapons.cpp` kasus
`ped_group_attractor` (attractor hand-built 0xD0, fake ped identity sama di
kedua sisi, srand-sync — 12 fungsi CPedAttractor sudah `verified` dari sana),
`test_ped_vehicle_audio.cpp` (tabel Entry generik, dtor kZeroSeed),
`test_wave13.cpp` (fixture generik ped: pool palsu, snapshot global,
attractor ms_tasks/ms_displacements — triase r13 mayoritas crash, jadi
proposal ini sengaja fixture targeted per kelas, bukan driver generik) dan
`test_wave14.cpp` (FakePool stride asli, slot khusus operator-delete,
global reset+snapshot per sisi, normalisasi lane pointer).

## Hitungan

Filter di atas menghasilkan **91 baris** (semua `reversed`, semua mangled
unik), bukan ±93. Selisihnya: `CPedIntelligence::Save/Load` dan
`CPedScriptedTaskRecord::Save/Load` ber-`subsystem='SaveLoad'`, jadi di
luar filter persis ini (4 baris; kelompok saveload). `CPedScriptedTaskRecordData`
(9 baris) sudah semua `verified`.

| Klasifikasi | Jumlah |
|---|---|
| bisa-A/B | **75** |
| parsial | **15** |
| tidak-bisa | **1** |
| total | **91** |

Per kelas: CPedAttractorManager 26 bisa + 1 parsial; CPedAttractor 11 bisa
+ 1 tidak; CPedShelterAttractor 5 bisa; CPedPizzaAttractor 2 bisa;
8 subclass kecil (Atm/Seat/Stop/TriggerScript/LookAt/Scripted/Park/Step)
masing-masing 1 bisa (D0); CPedAttractorPedPlacer 1 parsial;
CAttractorScanner 2 bisa + 5 parsial; CPedIntelligence 18 bisa + 7 parsial;
CPedTaskPair 1 bisa; CPedScriptedTaskRecord 2 bisa + 1 parsial.

Definisi:
- **bisa-A/B**: seluruh cabang bermakna bisa dijangkau dengan fixture
  targeted di §Fixture (objek hand-built, pool palsu stride asli, fake task
  vtable recording, vtable subclass asli per sisi, global per-side di-seed
  identik lalu dibandingkan, srand-sync). Tanpa game hidup/render/file.
- **parsial**: badan fungsi bisa dipanggil dan sebagian cabang terbukti,
  tetapi cabang penting hanya berjalan pada empty-state helper
  (world/col/scanner/anim kosong) atau butuh store global terisi yang
  fixture-nya belum ada. Mengklaim `verified` dari ini saja melebih-lebihkan
  bukti; integrator memutuskan per fungsi (pola README device-test:
  A/B direct boleh menaikkan, sisanya tetap `reversed` + alasan).
- **tidak-bisa**: tidak ada panggilan A/B yang bisa lulus; satu-satunya
  kasus adalah D0 base yang trap di original (lihat tabel).

## Fixture / kebutuhan entity state (inti proposal)

Satu fixture bersama `Side` per sisi (orig/rev), di-reset sebelum tiap
panggilan, dibandingkan sesudahnya dengan normalisasi pointer:

1. **Attractor fixture (0xD0)** — hand-built seperti `ped_group_attractor`:
   vptr `+0x00`, `m_pEffect +0x08`, `m_pEntity +0x10`,
   `m_attractPeds +0x18` / `m_arrivedPeds +0x28` /
   `m_pedTaskPairs +0x38` (SArray `{numAlloced, numEntries, dataPtr}`),
   `m_iMaxNoOfPeds +0x48`, spacing/achieve/shuffle/arrive/headingRange/
   deltaPos/deltaHeading `+0x4C..+0x64`, `m_vPos +0x68`,
   `m_vQueueDir +0x74`, `m_vUseDir +0x80`, `m_iMoveState +0x8C`,
   `m_scriptName +0x90[64]`. Array antre/pair dialokasikan adapter
   (buffer statis per sisi, `numAlloced` cukup besar) kecuali kasus
   pertumbuhan SArray, di mana `dataPtr` hasil malloc dibandingkan isinya
   (bukan alamatnya) lalu di-`free` adapter.
   **Vptr harus vtable subclass asli per sisi** (`_ZTV17CPedSeatAttractor`
   dsb, address point +0x10), bukan fake: `BroadcastArrival/Departure/
   DeRegisterPed` manager dan attractor memanggil virtual
   `GetType` (slot 0), `IsAtHeadOfQueue` (3), `ComputeAttractPos` (4),
   `ComputeAttractHeading` (5), `BroadcastDeparture` (6). Pakai seat/stop
   untuk jalur base, scripted (type 7) untuk Paired, shelter untuk
   override departure/pos/heading. Vptr dibandingkan ternormalisasi
   (orig vs rev beda library).
2. **Manager fixture (0xA0)** — 10 SArray attractor berurutan member:
   seats `+0x00`, atms `+0x10`, stops `+0x20`, pizzas `+0x30`,
   shelters `+0x40`, triggerScripts `+0x50`, lookAts `+0x60`,
   scripted `+0x70`, parks `+0x80`, steps `+0x90`.
   Peta subtype→array: 0 atm, 1 seat, 2 stop, 3 pizza, 4 shelter,
   5 trigger, 6 lookAt, 7 scripted, 8 park, 9 step — kecuali quirk
   `GetPedUsingEffect` menukar 8/9. Isi array = pointer ke attractor
   fixture per sisi; return pointer dibandingkan sebagai offset/index
   fixture, bukan alamat mentah.
3. **Fake task (recording vtable)** — untuk pair/task-manager: objek
   `0x40` dengan vptr ke tabel slot buatan adapter: slot 1 deleting-dtor
   (catat hitungan + snapshot field pemilik saat delete, untuk quirk
   urutan Flush), slot 3 GetSubTask (kembalikan field `+0x08`),
   slot 4 IsSimpleTask (field konfigurasi), slot 5 GetTaskType
   (field `+0x10`-ish konfigurasi adapter; hati-hati tabrakan dengan
   moveState go-to di `+0x10` dan slot wait di `+0x20` — pakai offset
   adapter di luar `+0x20`, mis. type di `+0x30`, simple di `+0x34`),
   slot 7 MakeAbortable (return konfigurasi, catat priority),
   slot 9 ProcessPed (return konfigurasi). Identity fake task sama
   (alamat sama) untuk kedua sisi bila hanya dibandingkan/dihapus
   recording; bila task dibuat oleh fungsi (GoTo/Use/Wait/Sequence/
   StandStill/Duck), task lahir di **task pool palsu**.
4. **Task pool palsu** — install per sisi ke
   `_ZN6CPools12ms_pTaskPoolE`: stride `0xA8` (Pools.cpp), 16 slot,
   flags `0x80|gen` untuk bebas, `freeIndex` di tengah. Ctor task yang
   dipanggil attractor/manager/intelligence semuanya sudah `verified`
   (GoToAttractor 0x40, UseAttractor 0x20, UsePaired 0x40,
   WaitAtAttractor 0x28, Sequence 0x70 + AddTask, StandStill 0x28,
   Duck 0x38) dan `CTask::operator new/delete` verified, jadi isi slot
   pool sesudah panggilan adalah bukti yang sah; bandingkan slot
   ternormalisasi (vptr per-side disamakan, pointer attractor/ped
   fixture jadi offset, pointer task lain jadi index slot pool).
5. **Attractor pool palsu** — install per sisi ke
   `_ZN6CPools20ms_pPedAttractorPoolE`: stride `0xEC`, layout pool
   `{objects +0x00, flags +0x08, size +0x10, firstFree +0x14}`.
   Wajib untuk `operator new/delete`, pembuatan attractor oleh manager,
   `RestoreStuffFromMem`, dan **semua D0 subclass + penghapusan attractor
   kosong oleh manager**: self harus slot pool khusus yang memang
   dialokasikan untuk dihapus (pelajaran wave13/14: D0 pada buffer
   fixture biasa menghitung index pool liar). Sesudah D0/delete,
   bandingkan flags/firstFree + byte slot, jangan pakai slot itu lagi
   dalam kasus yang sama.
6. **Ped + intelligence fixture** — ped buffer `0x9C8` (stride pool ped;
   field yang disentuh: transform translate `+0x08`, heading `+0x14`,
   `m_pMat +0x18`, modelIndex `+0x32` int16, clump `+0x20`,
   damage impulse/entity/normal `+0x124/+0x128/+0x130`, intelligence
   `+0x538`, playerData `+0x540`, flag byte `+0x584..+0x58E`,
   pedType `+0x720`, vehicle `+0x708`, current/desired heading
   `+0x6C4/+0x6C8`). Intelligence `0x440`: `m_pPed +0x00`,
   taskManager `+0x08` (primary `+0x08..+0x28` relatif intelligence,
   secondary `+0x30..+0x58`, `m_pPed` task-manager `+0x60`),
   eventHandler `+0x68`, eventGroup `+0xC8` (events `+0xE0..`),
   decision/range `+0x160..+0x17E`, scanner blocks
   `+0x180/+0x218/+0x2D0`, static counter `+0x414..+0x428`,
   interesting entities `+0x428[3]`, effect-in-use `+0x300`.
   Back-pointer ped↔intelligence harus konsisten dua arah
   (`ProcessStaticCounter` membaca ulang lewat `m_pPed`).
7. **Entity + effect + model fixture** — C2dEffect `0x40`:
   `m_posn +0x00`, `m_type +0x0C` (3 = attractor),
   `attr.q.m_queueDir +0x10`, `m_useDir +0x1C`, `m_forwardDir +0x28`,
   `m_type +0x34` subtype, interest/lookAt/flags `+0x35..+0x37`,
   `m_scriptName +0x38[8]` (tanpa `%`: ctor attractor memakai nama
   sebagai format string `sprintf`, quirk). CEntity `0x60`:
   transform `+0x08`, `m_pMat +0x18` (CMatrix `0x50`, translasi `+0x30`),
   flags `+0x28`, modelIndex `+0x32`, `pReferences +0x38`,
   info type `+0x5A & 7` (1 building, 3 ped, 4 object).
   `RegisterReference/CleanUpOldReference` butuh RefGuard:
   `CReferences::pEmptyList` (`_ZN11CReferences10pEmptyListE`) diganti
   rantai node palsu per sisi, dipulihkan sesudah kasus; entity building
   type-1 tanpa flag/IPL adalah jalan pintas early-return, tetapi untuk
   ctor/D2 attractor justru jalur referensi asli yang mau dibuktikan,
   jadi pakai type bukan-1 + RefGuard. Entity dengan `m_pMat=nullptr`
   memicu `AllocateMatrix` (verified) — butuh matrix pool palsu
   terinstall per sisi, atau batasi ke entity bermatrix + entity null.
   Model info untuk scanner/seeing-range: `CModelInfo::ms_modelInfoPtrs`
   (`_ZN10CModelInfo16ms_modelInfoPtrsE`, 20000 entri) entri modelIndex
   yang dipakai di-seed per sisi ke model fixture
   (`m_num2dEffects +0x27`, `m_n2dEffects +0x28`, `m_pColModel +0x30`
   → radius `+0x24`, `m_pRwObject +0x40=nullptr`, vptr fake dengan
   GetRwModelType mengembalikan bukan 1/2 agar `Get2dEffect` mengambil
   jalur store), dan store effect per sisi
   (`CModelInfo::ms_2dEffectStore`, effect di `store+8+(m_n2dEffects+i)*0x40`)
   di-seed identik. Entri modelInfoPtrs lain dipulihkan sesudah kasus.
8. **Global per-side yang wajib di-seed/reset + snapshot** (resolve via
   `c.origFn/c.revFn` pada mangled data; yang tak terdefinisi di rev
   berarti shared ke original — reseed sebelum tiap sisi):
   `CPedAttractor::ms_tasks` (`_ZN13CPedAttractor8ms_tasksE`, SArray 0x10),
   `CPedShelterAttractor::ms_displacements`
   (`_ZN20CPedShelterAttractor16ms_displacementsE`, SArray 0x10; reset
   header ke kosong atau isi dikenal sebelum tiap sisi — tabel ini
   persisten antar kasus dalam satu fork),
   `CPedAttractorManager::ms_fSearchDistance` (15.0) /
   `ms_fInfluenceDistance` (10.0) / `ms_fInfluenceCosTheta` (0.25),
   `CAttractorScanner::ms_iScanPeriod/ms_iScanLatency` (1500/3000),
   `CPedScriptedTaskRecord::ms_scriptedTasks`
   (`_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE`, 128×0x28=0x1400),
   `CScripted2dEffects::ms_effects/ms_activated/ms_userLists/ms_radii`
   (64 entri; effect scripted harus benar-benar alamat
   `&ms_effects[i]` per sisi agar `GetIndex` mengenalnya — quirk:
   GetIndex mengembalikan 0, bukan -1, untuk effect non-scripted,
   sehingga gate pertama `RegisterPedWithAttractor` praktis tak pernah
   memblokir dan `ms_radii[0]` terbaca untuk effect biasa di AddEffect
   subtype 7), `CWeather::Rain` (`_ZN8CWeather4RainE`, ambang 0.2),
   `CTimer::m_snTimeInMilliseconds`
   (`_ZN6CTimer22m_snTimeInMillisecondsE`),
   `CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod`,
   `LIGHT_AI_LEVEL_MAX/LIGHT_AI_SCALE_RANGE/LIGHT_AI_SCALE_RANGE2`
   (parsial CanSee), singleton manager dari `GetPedAttractorManager()`
   (reversed; panggil per sisi, seed 10 SArray-nya kosong/terisi,
   pulihkan sesudahnya — scanner AddEffect/GetClosest membaca manager
   ini, bukan manager fixture adapter).
9. **rand()** — libc bersama: `srand(seed)` sebelum tiap sisi untuk
   semua jalur jitter/generasi displacement/heading shelter/
   SortAndStagger/LookAtInterestingEntities (pola test_hud_weapons).
10. **Normalisasi & mask** — lane pointer yang menunjuk fixture/pool/
    global per-side dibandingkan sebagai offset/index; vptr orig/rev
    disamakan; float lewat `expectF32/expectMem` framework (near-miss
    1 ULP). Mask wajib: padding pair baru `+0x19..+0x1F` pada
    `SetTaskForPed` (original menyalin 7 byte stack tak terinisialisasi,
    rev menolkan — deviasi tercatat), byte sesudah NUL `m_scriptName`
    attractor bila nama pendek, dan field tak terinisialisasi yang
    memang tak ditulis ctor. Jangan mask field yang jadi inti fungsi.

## Pengelompokan kasus yang diusulkan

Per kasus ≤8 mangled (pola wave13/14, crash satu fungsi hanya memblokir
kasusnya), urutan dari murni ke ber-state:

1. `attr_compute` — 4 ComputeEffect* + Pizza wait + Shelter heading.
2. `attr_shelter_table` — GetDisplacement/ComputeAttractPos shelter
   (tabel dikenal + generasi kosong).
3. `attr_taskpair` — Flush + Get/SetTaskForPed + AbortPedTasks.
4. `attr_lifecycle` — ctor + D2 + operator new/delete.
5. `attr_subclass_d0_a/b` — 10 D0 subclass (slot pool khusus per panggilan).
6. `attr_queue_ops` — RegisterPed/BroadcastArrival/BroadcastDeparture/
   DeRegisterPed attractor (+ shelter departure).
7. `mgr_queries_a/b` — FindAssociated/IsPedRegistered(+WithEffect ×3)/
   HasEmptySlot/GetPedUsingEffect ×2/GetRelevant ×2/HasQueueTail.
8. `mgr_register` — RegisterPedWithAttractor + RegisterPed(private) +
   RestoreStuffFromMem.
9. `mgr_broadcast_a/b` — BroadcastArrival/Departure/DeRegisterPed
   publik + overload SArray + RemoveEffect ×2.
10. `scanner_pure` — Clear + GetNearestAttractorInRange.
11. `intel_task_getters_a/b` — Swim/JetPack/Climb/Hold/Duck/InAir/
    FindTaskByType/GetMoveState/IsPedGoing*/IsInACar.
12. `intel_addtask` — AddTaskPhys/Temp/NonTemp + ProcessEventHandler.
13. `intel_misc` — IsInSeeingRange(entity) + ProcessStaticCounter +
    SortAndStagger.
14. `record_queries` — GetRecordAssociatedWithEvent/Task.
15. Parsial terpisah, jangan campur ke kasus bisa: `attr_approachable`,
    `attr_place_ped`, `scanner_scan` (InRange/InPtrList/AddEffect/
    GetNearestPed/GetClosest), `intel_process` (CanSee/SetDuckSecondary/
    ClearTasks/ProcessFirst/Process/LookAt/ProcessAfterProcCol),
    `record_process`.

## Tabel klasifikasi (91)

| Alamat | Fungsi | Kategori | Alasan / fixture |
|---|---|---|---|
| 0x59F838 | `CPedTaskPair::Flush()` | bisa | pair 0x20 + fake task vtable slot1 recording; null/non-null, matchID/used tak disentuh |
| 0x59F878 | `CPedAttractor::CPedAttractor(C2dEffect*, CEntity*, int, int, float, float, float, float, float, float, float)` | bisa | effect 0x40 + entity null / entity bermatrix + RefGuard; scriptName tanpa % |
| 0x59F9BC | `CPedAttractorManager::ComputeEffectPos(C2dEffect const*, CMatrix const&, CVector&)` | bisa | murni CMatrix x effect.m_posn |
| 0x59F9CC | `CPedAttractorManager::ComputeEffectQueueDir(C2dEffect const*, CMatrix const&, CVector&)` | bisa | murni Multiply3x3 queueDir |
| 0x59FA18 | `CPedAttractorManager::ComputeEffectUseDir(C2dEffect const*, CMatrix const&, CVector&)` | bisa | murni Multiply3x3 useDir |
| 0x59FA7C | `CPedAttractor::GetTaskForPed(CPed*) const` | bisa | pairs SArray + ms_tasks per-side; used/unused/not-found |
| 0x59FB4C | `CPedAttractor::SetTaskForPed(CPed*, CTask*)` | bisa | pairs + ms_tasks; delete fake task bila unused; mask padding pair baru |
| 0x59FDE4 | `CPedAttractor::RegisterPed(CPed*)` | bisa | antre + task pool palsu (GoTo ctor verified) + srand-sync jitter |
| 0x5A014C | `CPedAttractor::BroadcastArrival(CPed*)` | bisa | vtable subclass asli per-side (GetType/IsAtHead) + task pool Use/Paired/Wait |
| 0x5A0480 | `CPedAttractor::BroadcastDeparture(CPed*)` | bisa | shuffle antre + Sequence/StandStill/GoTo di task pool palsu + srand-sync |
| 0x5A0728 | `CPedAttractor::DeRegisterPed(CPed*)` | bisa | jalur attract langsung + jalur arrived via virtual BroadcastDeparture asli |
| 0x5A0810 | `CPedAttractor::AbortPedTasks()` | bisa | flush semua pair, fake task recording urutan delete |
| 0x5A0884 | `CPedAttractor::operator new(unsigned long)` | bisa | pool attractor palsu stride 0xEC per-side; wrap/penuh/firstFree |
| 0x5A0908 | `CPedAttractor::operator delete(void*)` | bisa | slot pool khusus (bukan self fixture lain); flag/firstFree dibandingkan |
| 0x5A0960 | `CPedShelterAttractor::ComputeAttractPos(int, CVector&) const` | bisa | ms_displacements di-seed per-side (isi dikenal / kosong+generasi srand-sync) |
| 0x5A09B4 | `CPedShelterAttractor::GetDisplacement(int)` | bisa | tabel statis per-side di-reset tiap kasus; slot 0..4 saja |
| 0x5A0B7C | `CPedShelterAttractor::ComputeAttractHeading(int, float&) const` | bisa | rand murni, srand-sync |
| 0x5A0BC0 | `CPedShelterAttractor::BroadcastDeparture(CPed*)` | bisa | antre shelter + GoTo task pool + displacement/heading srand-sync |
| 0x5A0DA8 | `CPedAttractorManager::RestoreStuffFromMem()` | bisa | pool palsu berisi attractor vtable subclass asli; urutan scan mundur |
| 0x5A13B0 | `CPedAttractorManager::RegisterPedWithAttractor(CPed*, C2dEffect*, CEntity*, int)` | bisa | gate effect/subtype/sudah-terdaftar + buat attractor pool + RegisterPed |
| 0x5A14D0 | `CPedAttractorManager::IsPedRegisteredWithEffect(CPed*, C2dEffect const*, CEntity const*) const` | bisa | grid manager 10 SArray + attractor fixture attract/arrived |
| 0x5A1B98 | `CPedAttractorManager::RegisterPed(CPed*, C2dEffect*, CEntity*, int, SArray<CPedAttractor*>&)` | bisa | reuse vs buat subtype 0..9, type>9; pool+vtable store dibandingkan ternormalisasi |
| 0x5A24DC | `CPedAttractorManager::BroadcastArrival(CPed*, CPedAttractor*)` | bisa | gate terdaftar + GetType asli + delegasi SArray (task pool) |
| 0x5A27B8 | `CPedAttractorManager::IsPedRegisteredWithEffect(CPed*) const` | bisa | grid manager, unroll member-order |
| 0x5A2D40 | `CPedAttractorManager::BroadcastArrival(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)` | bisa | membership array + BroadcastArrival attractor |
| 0x5A2DA8 | `CPedAttractorManager::DeRegisterPed(CPed*, CPedAttractor*)` | bisa | gate + GetType asli + delegasi; kosong -> remove+delete slot pool |
| 0x5A2E88 | `CPedAttractorManager::DeRegisterPed(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)` | bisa | pair dibuang tanpa delete task; kosong -> remove+delete slot pool |
| 0x5A302C | `CPedAttractorManager::RemoveEffect(C2dEffect const*) const` | bisa | switch subtype incl >9; flush pair fake task; selalu false |
| 0x5A3564 | `CPedAttractorManager::RemoveEffect(C2dEffect const*, SArray<CPedAttractor*> const&) const` | bisa | flush pair semua attractor se-effect; selalu false |
| 0x5A3620 | `CPedAttractorManager::HasEmptySlot(C2dEffect const*, CEntity const*) const` | bisa | effect null/type!=3/subtype>9 quirk/tak ada attractor/penuh |
| 0x5A3714 | `CPedAttractorManager::FindAssociatedAttractor(C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&) const` | bisa | scan SArray effect+entity identity |
| 0x5A3758 | `CPedAttractorManager::HasQueueTailArrivedAtSlot(C2dEffect const*, CEntity const*)` | bisa | tail ped -> intel+8 task manager fixture, fake task type 0xEA/0xEB + slot +0x20 |
| 0x5A3888 | `CPedAttractorManager::BroadcastDeparture(CPed*, CPedAttractor*)` | bisa | gate + GetType asli + delegasi SArray |
| 0x5A4018 | `CPedAttractorManager::BroadcastDeparture(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)` | bisa | virtual departure asli; kosong -> remove+delete slot pool |
| 0x5A4100 | `CPedAttractorManager::IsPedRegistered(CPed*, SArray<CPedAttractor*> const&) const` | bisa | scan SArray attract/arrived |
| 0x5A4194 | `CPedAttractorManager::IsPedRegisteredWithEffect(CPed*, C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&) const` | bisa | scan SArray effect+entity+ped |
| 0x5A4248 | `CPedAttractorManager::GetPedUsingEffect(C2dEffect const*, CEntity const*)` | bisa | switch subtype incl swap 8/9 quirk |
| 0x5A4304 | `CPedAttractorManager::GetPedUsingEffect(C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&)` | bisa | match pertama; arrived kosong -> null tanpa lanjut (quirk) |
| 0x5A435C | `CPedAttractorManager::GetRelevantAttractor(CPed const*, C2dEffect const*, CEntity const*) const` | bisa | grid manager urutan subtype |
| 0x5A49D4 | `CPedAttractorManager::GetRelevantAttractor(CPed const*, C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&) const` | bisa | scan SArray effect+entity+ped, return identity ternormalisasi |
| 0x5A4A78 | `CPedAttractorManager::ComputeEffectForwardDir(C2dEffect const*, CMatrix const&, CVector&)` | bisa | murni Multiply3x3 forwardDir |
| 0x5A4AC4 | `CPedAttractorManager::IsApproachable(C2dEffect*, CMatrix const&, int, CPed*)` | parsial | gate dot murni bisa; LOS (subtype4) + IsWanderPathClear hanya empty-world, cabang terhalang butuh col-world |
| 0x5A4C44 | `CPedAttractorPedPlacer::PlacePedAtEffect(C2dEffect const&, CEntity*, CPed*, float)` | parsial | pos/heading/matrix ped bisa; FindZCoorForPed hanya empty-world (z tak berubah), cabang kena tanah butuh col-world |
| 0x5A4E64 | `CPedAttractor::~CPedAttractor()` | tidak | D0 base = brk #1 trap di original, rev malah pool-delete (deviasi tercatat); tak bisa lulus A/B tanpa keputusan source |
| 0x5A4E70 | `CPedShelterAttractor::~CPedShelterAttractor()` | bisa | D0 subclass: self = slot pool khusus + entity/array seperti D2 |
| 0x5A4F48 | `CPedAtmAttractor::~CPedAtmAttractor()` | bisa | D0 subclass: self = slot pool khusus + entity/array seperti D2 |
| 0x5A5020 | `CPedAttractor::~CPedAttractor()` | bisa | entity null / RefGuard + 3 SArray malloc/null; task pair TIDAK di-delete |
| 0x5A50A4 | `CPedSeatAttractor::~CPedSeatAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A517C | `CPedStopAttractor::~CPedStopAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A5254 | `CPedPizzaAttractor::~CPedPizzaAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A5324 | `CPedPizzaAttractor::GetHeadOfQueueWaitTime()` | bisa | konstanta 2000.0, this tak dibaca |
| 0x5A5338 | `CPedTriggerScriptAttractor::~CPedTriggerScriptAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A5410 | `CPedLookAtAttractor::~CPedLookAtAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A54E8 | `CPedScriptedAttractor::~CPedScriptedAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A55C0 | `CPedParkAttractor::~CPedParkAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5A5698 | `CPedStepAttractor::~CPedStepAttractor()` | bisa | D0 subclass: self = slot pool khusus |
| 0x5B5C4C | `CPedIntelligence::GetTaskSwim() const` | bisa | task manager fixture, rantai simplest fake task type 0x518 |
| 0x5B5C94 | `CPedIntelligence::GetTaskJetPack() const` | bisa | IsPlayer via pedType 0/1 + fake task type 0x517 |
| 0x5B5CEC | `CPedIntelligence::GetTaskClimb() const` | bisa | fake task type 0xFE |
| 0x5B6728 | `CAttractorScanner::Clear()` | bisa | scanner 0xE8 + ms_fSearchDistance per-side; activated/timer/prev bertahan |
| 0x5B6780 | `CAttractorScanner::ScanForAttractorsInRange(CPed const&)` | parsial | gate timer/vehicle/task233 bisa; scan penuh butuh sektor+model-store+scripted+rain+manager+event-group dan approachable hanya empty-world |
| 0x5B6BDC | `CAttractorScanner::ScanForAttractorsInPtrList(CPtrList&, CPed const&)` | parsial | list node/entity/model-store bisa di-seed; hilir AddEffect approachable hanya empty-world |
| 0x5B6CCC | `CAttractorScanner::AddEffect(C2dEffect*, CEntity*, CPed const&)` | parsial | gate rain/jarak/radius scripted/HasEmptySlot bisa; IsApproachable hanya empty-world |
| 0x5B6EB0 | `CAttractorScanner::GetNearestAttractorInRange(C2dEffect*&, CEntity*&) const` | bisa | murni array scanner; slot4 menang mutlak (quirk) |
| 0x5B7040 | `CAttractorScanner::GetNearestPedNotUsingAttractor(C2dEffect const&)` | parsial | ped pool palsu stride 0x9C8 + user-list scripted bisa; IsApproachable hanya empty-world |
| 0x5B7298 | `CAttractorScanner::GetClosestAttractorOfType(CVector const&, float, int, int, char const*, bool, C2dEffect const*, C2dEffect*&, CEntity*&)` | parsial | FindObjectsInRange butuh sektor world di-seed + model-store + manager; cabang approachable tak ada di sini tapi scan-code/sektor rapuh |
| 0x5B779C | `CPedIntelligence::GetMoveStateFromGoToTask() const` | bisa | fake task type 900/926 + moveState task+0x10, else 1 |
| 0x5B87DC | `CPedIntelligence::CanSeeEntityWithLights(CEntity const*, bool) const` | parsial | non-player -> LIGHT_AI_LEVEL_MAX bisa; cabang player butuh field lighting CPhysical + global LIGHT_* per-side |
| 0x5BC444 | `CPedIntelligence::FindTaskByType(int) const` | bisa | primary slot fixture urutan 4,3,1,2 + rantai fake task |
| 0x5BC978 | `CPedIntelligence::IsInSeeingRange(CEntity*) const` | bisa | modelInfoPtrs per-side -> colModel radius +0x24; forward matrix ped |
| 0x5BCA40 | `CPedIntelligence::AddTaskPhysResponse(CTask*, bool)` | bisa | SetTask slot0 fake task simple; old delete recording/same-ptr/null |
| 0x5BCA50 | `CPedIntelligence::AddTaskEventResponseTemp(CTask*, bool)` | bisa | SetTask slot1 |
| 0x5BCA60 | `CPedIntelligence::AddTaskEventResponseNonTemp(CTask*, bool)` | bisa | SetTask slot2 |
| 0x5BCC40 | `CPedIntelligence::GetTaskHold(bool) const` | bisa | secondary4 type 0x133 / simplest 0x134-0x135 / secondaryOnly |
| 0x5BCCF4 | `CPedIntelligence::GetTaskDuck(bool) const` | bisa | secondary1 type 0x19F / simplest / secondaryOnly |
| 0x5BCD8C | `CPedIntelligence::GetTaskInAir() const` | bisa | simplest type 0xF1 |
| 0x5BCE70 | `CPedIntelligence::SetTaskDuckSecondary(unsigned short)` | parsial | buat Duck asli di task pool + SetTaskSecondary bisa; ClearAnim gun + ProcessPed duck (slot9) sentuh anim/ped |
| 0x5BD0FC | `CPedIntelligence::ClearTasks(bool, bool)` | parsial | secondary (skip slot3, MakeAbortable recording) bisa; primary butuh event-group/HandleEvents/ManageTasks/scripted-record |
| 0x5BD5D0 | `CPedIntelligence::ProcessFirst()` | parsial | field ped/vehicle bisa; StuckTest+CollisionScan reversed hanya empty-state + LoadMonitor global |
| 0x5BD6E8 | `CPedIntelligence::ProcessStaticCounter()` | bisa | fake go-to task + intel back-ptr + damage entity + pos; wrap 4/5 quirk |
| 0x5BD87C | `CPedIntelligence::Process()` | parsial | delegasi scanner vehicle/ped/event + HandleEvents + ManageTasks + relationship + LookAt; hanya empty-state |
| 0x5BD914 | `CPedIntelligence::LookAtInterestingEntities()` | parsial | gate flag/interesting/IK/on-screen/rand!=50 bisa; sukses butuh FindObjectsInRange + IKLookAt chain global |
| 0x5BDB00 | `CPedIntelligence::ProcessAfterProcCol()` | parsial | fake simple task ProcessPed recording + flag clear bisa; cabang clump/RW matrix parsial |
| 0x5BDE6C | `CPedIntelligence::ProcessEventHandler()` | bisa | tail-call HandleEvents pada event-handler fixture kosong/ter-seed ringan |
| 0x5BDF6C | `CPedIntelligence::IsInACarOrEnteringOne()` | bisa | FindActiveTaskByType fake task 0x2BD/0x2BC (+0x18) / 0x2C5 (+0x10) |
| 0x5BE0B8 | `CPedIntelligence::IsPedGoingSomewhereOnFoot() const` | bisa | simplest fake task IsGoTo |
| 0x5BE6C0 | `CPedIntelligence::IsPedGoingForCarDoor()` | bisa | rantai 3 level fake task type 0x320, subtask +0x08 |
| 0x5BE748 | `CPedIntelligence::SortAndStaggerAllPedsEventScannerTimers()` | bisa | ped pool palsu + intel per ped + Timer/AcquaintancePeriod per-side + srand-sync; this tak dipakai |
| 0x5C0018 | `CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(CEventScriptCommand*)` | bisa | ms_scriptedTasks[128] per-side; return offset; nullptr quirk |
| 0x5C004C | `CPedScriptedTaskRecord::GetRecordAssociatedWithTask(CTask*)` | bisa | ms_scriptedTasks[128] per-side; return offset; nullptr quirk |
| 0x5C0080 | `CPedScriptedTaskRecord::Process()` | parsial | record/ped/task-manager/event-group bisa; status4/5 survive butuh group/brain store terisi, status lain bisa |

## Catatan parsial (15) — apa yang terbukti, apa yang tidak

- **IsApproachable + PlacePedAtEffect**: geometri murni (dot forward,
  cos-theta 0.25, pos/heading ped, matrix vs simple transform, quirk
  heading dihitung dua kali) terbukti; helper world
  (`GetIsLineOfSightClear` verified, `IsWanderPathClear` reversed,
  `FindZCoorForPed` reversed) hanya berjalan pada sektor/col kosong.
  Cabang terhalang/kena-tanah butuh col-model + sektor terisi yang
  konsisten di kedua sisi — itu fixture world, bukan attractor.
- **CAttractorScanner scan (5)**: gate dan aritmetika jarak/rain/radius/
  user-list bisa di-seed (sektor `CWorld::ms_aSectors[14400]` stride 0x10
  + `ms_aRepeatSectors[256]` stride 0x18, list node, model-store,
  scripted globals, manager singleton, event group di intel+0xC8).
  Yang tetap parsial: `IsApproachable` empty-world di hilir AddEffect,
  dan `GetClosestAttractorOfType` bergantung scan-code/sektor
  `FindObjectsInRange`. Perhatian quirk: subtype tak dicek batasnya di
  AddEffect (index array scanner), objectFlag terbawa antar entity di
  ScanForAttractorsInPtrList, slot 4 menang mutlak di GetNearest.
- **CPedIntelligence Process* (7)**: delegasi ke scanner/event-handler/
  task-manager/relationship/IK yang sebagian `reversed` dan membaca
  global hidup (LoadMonitor, g_ikChainMan, relationship recorder).
  Empty-state membuktikan urutan delegasi + gate, bukan perilaku
  scanner/anim sebenarnya. `SetTaskDuckSecondary` serupa: pembuatan
  Duck + pemasangan secondary terbukti, `ClearAnim` gun dan
  `ProcessPed` duck menyentuh anim association ped.
  `CanSeeEntityWithLights`: cabang non-player terbukti penuh; cabang
  player butuh field lighting CPhysical yang belum dipetakan fixture ini.
- **CPedScriptedTaskRecord::Process**: status 0/1/2/6 + flush bisa;
  status 4 (group) dan 5 (attractor/brain) jalur *survive* butuh
  `CPedGroups` global terisi dan `CScriptedBrainTaskStore` terisi per
  sisi; jalur flush-nya (store kosong) bisa. Quirk scan primary
  (slot1 hanya bila slot0 kosong, dst) wajib jadi kasus eksplisit.

## Tidak-bisa (1)

`CPedAttractor::~CPedAttractor` D0 (`0x5A4E64`, 4 byte) adalah
`brk #1` trap di original — menghapus lewat base memang crash di game —
sedangkan D0 hasil generate C++ di rev memanggil pool operator delete
(deviasi sudah tercatat di PedAttractor.h). Panggilan A/B akan crash sisi
original dan lulus sisi rev: tidak ada adapter yang membuatnya verified.
Keputusan integrator/source: samakan rev ke trap, atau terima tetap
`reversed` permanen dengan alasan ini. D0 kesepuluh subclass tidak
terkena masalah ini (base-dtor + pool-delete ter-inline, bisa-A/B dengan
slot pool khusus).

## Risiko / hal yang harus dicek integrator saat menjalankan

- Wave13 generik crash mayoritas pada kelas-kelas ini; penyebab yang
  dihindari fixture ini: self bukan slot pool untuk D0/delete, SArray
  dataPtr sampah, vtable fake untuk virtual attractor, global
  ms_tasks/ms_displacements/ms_scriptedTasks tak di-reset antar sisi,
  dan argumen generik (effect/ped/task) yang tak konsisten. Tetap
  jalankan per kasus ≤8 dan triase crash per entri.
- `RegisterPed` manager dengan pool penuh meneruskan nullptr ke ctor
  (quirk) — jangan uji pool penuh pada jalur buat-attractor; uji penuh
  hanya pada `operator new` langsung.
- `GetDisplacement(slot)` di luar 0..4 dan `IsAtHeadOfQueue` antre
  kosong adalah UB quirk — jangan diuji.
- Task yang dibuat fungsi masuk `ms_tasks`/pair; sesudah kasus, adapter
  harus membersihkan slot task pool + header ms_tasks per sisi agar
  kasus berikutnya dalam fork yang sama tak melihat sisa (atau terima
  leak per kasus dengan reset header saja — fork per kasus membatasi
  dampaknya, tetapi urutan kasus dalam satu DT_TEST tetap berbagi state).
- Singleton `GetPedAttractorManager()` dan `ms_modelInfoPtrs` adalah
  state bersama proses: simpan + pulihkan, jangan tinggalkan ter-seed
  untuk kasus lain.
