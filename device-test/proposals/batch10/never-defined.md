# Inventaris 67 warning `used but never defined` (anonymous namespace)

HEAD `2ad80d5`, 2026-12-19. Lanjutan `warnings-triage.md` §`used but never defined` (67). Host saja, ADB offline, tidak ada commit/push, tidak ada file bersama disentuh. Hijau host bukan verified; inventaris ini tidak menaikkan verified.

## Koreksi atas triase (TERAMATI)

Triase menyimpulkan "link hijau ⇒ jalur panggil mati/tereliminasi" dan "definisinya memang belum direverse". Keduanya **tidak terbukti** untuk 67 helper ini:

1. Semua 67 deklarasi adalah deklarasi berlabel `asm("<mangled asli>")` di anonymous namespace. GCC memperingatkan karena deklarasi internal-linkage itu tidak punya definisi di TU yang sama; ia tidak tahu label asm mengarah ke simbol eksternal yang didefinisikan TU lain. Jadi warning ini pada dasarnya soal bentuk deklarasi, bukan soal ada/tidaknya definisi.
2. Jalur panggilnya **hidup**: kompilasi ulang 3 file dengan flag host (`-O3 -DNDEBUG -std=gnu++17 -Isource`) menghasilkan tepat 43+15+9=67 warning, dan `nm -u` pada objek `-O3` **maupun** `-O0` menunjukkan ke-67 simbol itu undefined (referensi dipertahankan, tidak tereliminasi). Link host hijau karena simbolnya ter-resolve — oleh definisi source lain (58) atau oleh weak stub test (9, lihat bawah) — bukan karena jalurnya mati.
3. **58/67 definisinya sudah ada** di source lain dengan simbol persis sama (42 `verified` + 15 `reversed` di `ledger/functions-arm64.csv`, +1 alias C1 dari ctor `verified` C2), terkonfirmasi ter-emit sebagai simbol defined di `build-host/libgtarev.a` (dibangun ±2 menit sebelum commit HEAD; dipakai hanya sebagai koroborasi, bukti utama ledger+source).
4. **9/67 (semua di `Automobile.cpp`) simbol asm-nya salah/invented** sehingga tidak match definisi mana pun: 7 di antaranya fungsi semantiknya sudah `reversed`/`verified` di bawah mangling yang benar (length-prefix meleset), 2 sisanya (`PedPoolGetAt`/`ObjectPoolGetAt`) tidak punya definisi di mana pun. Kesembilannya hanya ter-resolve di host karena `tests/test_automobile.cpp` dan `tests/collision_stubs.cpp` sama-sama menyediakan weak stub inert dengan simbol salah yang sama. Ini bug laten nyata, bukan antrean reverse.

## Metode

```sh
# per file: Automobile.cpp / Rope.cpp / AEVehicleAudioEntity.cpp
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -c <file> -o /tmp/<stem>-O3.o  # hitung warning
c++ -O0 -DNDEBUG -std=gnu++17 -Isource -c <file> -o /tmp/<stem>-O0.o
nm -u /tmp/<stem>-O3.o; nm -u /tmp/<stem>-O0.o   # referensi dipertahankan?
# label asm tiap helper -> lookup ledger/functions-arm64.csv (mangled persis)
# -> grep mangled + nama qualified di source/**, tests/**
nm --defined-only build-host/libgtarev.a          # koroborasi emisi definisi
```

Kelas: **A** = definisi ada, simbol persis (deklarasi sisa/forward-decl sah). **B** = simbol salah, definisi semantik ada di mangling benar. **C** = tidak ada definisi di mana pun. Tidak ada helper kelas "belum direverse" dalam arti fungsi aslinya belum dikerjakan, kecuali 2 kelas C (metode template pool, bukan fungsi ledger tersendiri).

Risiko umum kelas A: rendah. Jalur hidup dan ter-resolve ke definisi asli; risiko hanya bila definisi itu dihapus/di-rename tanpa memperbarui label asm di sini (link error keras, ketahuan saat build, bukan salah perilaku diam-diam), atau bila signature helper `void*`-style menyimpang dari ABI asli (di luar cakupan inventaris ini; tidak ada bukti penyimpangan). Rekomendasi kelas A: **biarkan** — jangan hapus deklarasi (pemanggilnya hidup, kompilasi langsung gagal), jangan reverse ulang. Menyenyapkan warning-nya (pindah deklarasi keluar anonymous namespace / header bersama) adalah pekerjaan kosmetik file bersama, keputusan integrator; catatan di `AEVehicleAudioEntity.cpp:99-101` menunjukkan header aslinya memang tidak bisa di-include tanpa konflik.

## `source/game/Vehicles/Automobile.cpp` — 43 helper

| Helper (deklarasi; pemanggil) | Simbol asli (demangled) | Definisi di ledger/source lain | Kelas | Risiko bila jalur hidup | Rekomendasi |
|---|---|---|---|---|---|
| `EventEditableResponseCtor` (509; panggil 518) | `CEventEditableResponse::CEventEditableResponse()` | verified 0x442208, `Events/EventEditableResponse.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventEditableResponseDtor` (511; panggil 537) | `CEventEditableResponse::~CEventEditableResponse()` | verified 0x44C380, `Events/EventEditableResponse.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PhysicalSkipPhysics` (1104; panggil 1120,5814) | `CPhysical::SkipPhysics()` | verified 0x4E25E0, `Core/Physical.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PhysicalApplyMoveSpeed` (1106; panggil 1126,1132) | `CPhysical::ApplyMoveSpeed()` | verified 0x4E1104, `Core/Physical.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PhysicalApplyTurnSpeed` (1108; panggil 1127,1133) | `CPhysical::ApplyTurnSpeed()` | verified 0x4E116C, `Core/Physical.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PhysicalCheckCollision` (1110; panggil 1128,1138) | `CPhysical::CheckCollision()` | reversed 0x4E2E30, `Core/Physical.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PhysicalRemoveFromMovingList` (1837; panggil 1864,1866,6182) | `CPhysical::RemoveFromMovingList()` | verified 0x4E0C18, `Core/Physical.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PhysicalAddToMovingList` (1839; panggil 1865,1867,6183) | `CPhysical::AddToMovingList()` | salah label; yg benar `_ZN9CPhysical15AddToMovingListEv` (16→15) — reversed 0x4E0BBC, `Core/Physical.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `CameraCamShake` (2378; panggil 2445) | `CCamera::CamShake(float, float, float, float)` | verified 0x4B96E0, `Core/Camera.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `SetClumpForAllAtomicsFlag` (2380; panggil 2418) | `CVisibilityPlugins::SetClumpForAllAtomicsFlag(RpClump*, int)` | reversed 0x6F9CE8, `Renderer/VisibilityPlugins.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventVehicleOnFireCtor` (2520; panggil 2563) | `CEventVehicleOnFire::CEventVehicleOnFire(CVehicle*)` | verified 0x44A338, `Events/EventVehicleOnFire.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventVehicleOnFireDtor` (2522; panggil 2566) | `CEventVehicleOnFire::~CEventVehicleOnFire()` | verified 0x44A374, `Events/EventVehicleOnFire.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventDangerCtor` (2527; panggil 2713) | `CEventDanger::CEventDanger(CEntity*, float)` | verified 0x44C070, `Events/EventDanger.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventDangerDtor` (2529; panggil 2716) | `CEventDanger::~CEventDanger()` | verified 0x44C0D4, `Events/EventDanger.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `ObjectOperatorNew` (2751; panggil 2815,3461) | `CObject::operator new(unsigned long)` | reversed 0x53C0C0, `Objects/Object.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `ObjectCtor` (2753; panggil 2819) | `CObject::CObject()` | reversed 0x53B828, `Objects/Object.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `ObjectCtorModel` (2754; panggil 3462) | `CObject::CObject(int, bool)` | reversed 0x53BC64, `Objects/Object.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PedDamageCalcCtor` (2756; panggil 3083) | `CPedDamageResponseCalculator::CPedDamageResponseCalculator(CEntity const*, float, eWeaponType, ePedPieceTypes, bool)` | salah label; yg benar `_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb` (30→28) — verified 0x443B58, `Events/PedDamageResponseCalculator.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `PedDamageCalcDtor` (2759; panggil 3098) | `CPedDamageResponseCalculator::~CPedDamageResponseCalculator()` | salah label; yg benar `_ZN28CPedDamageResponseCalculatorD1Ev` (30→28) — verified 0x443B70, `Events/PedDamageResponseCalculator.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `PedDamageCalcCompute` (2761; panggil 3090) | `CPedDamageResponseCalculator::ComputeDamageResponse(CPed*, CPedDamageResponse&, bool)` | salah label; yg benar `_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb` (30→28, R19→R18) — verified 0x443B74, `Events/PedDamageResponseCalculator.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `EventDamageCtor` (2764; panggil 3086) | `CEventDamage::CEventDamage(CEntity*, unsigned int, eWeaponType, ePedPieceTypes, unsigned char, bool, bool)` | verified 0x444628, `Events/EventDamage.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventDamageDtor` (2768; panggil 3097) | `CEventDamage::~CEventDamage()` | verified 0x4446C8, `Events/EventDamage.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventDamageAffectsPed` (2769; panggil 3089) | `CEventDamage::AffectsPed(CPed*) const` | verified 0x444BAC, `Events/EventDamage.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventKnockOffBikeCtor` (2771; panggil 3114) | `CEventKnockOffBike::CEventKnockOffBike(CVehicle*, CVector const&, CVector const&, float, float, eWeaponType, signed char, int, CPed*, bool, bool)` | verified 0x448640, `Events/EventKnockOffBike.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventKnockOffBikeDtor` (2777; panggil 3119) | `CEventKnockOffBike::~CEventKnockOffBike()` | verified 0x448944, `Events/EventKnockOffBike.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `EventGroupAdd` (2779; panggil 3095,3118,4927,4936) | `CEventGroup::Add(CEvent&, bool)` | verified 0x4409A4, `Events/EventGroup.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PedPoolGetAt` (2781; panggil 3405) | `CPool<CPed>::GetAt(int) const (invented)` | tidak ada: bukan entri ledger, `CPool<T,U>` di `Core/Pools.h` tidak punya `GetAt`, pool asli 2 argumen template (`CPool<CPed,CCopPed>`/`CPool<CObject,CCutsceneObject>`) | C | **tinggi-laten**: undefined di link penuh tanpa stub test; stub host return 0 ⇒ loop harvester no-op di test | **reverse/implementasikan** helper lokal dari layout pool (atau definisi `GetAt` yg benar); jangan hapus (pemanggil hidup) |
| `ObjectPoolGetAt` (2782; panggil 3417) | `CPool<CObject>::GetAt(int) const (invented)` | tidak ada: bukan entri ledger, `CPool<T,U>` di `Core/Pools.h` tidak punya `GetAt`, pool asli 2 argumen template (`CPool<CPed,CCopPed>`/`CPool<CObject,CCutsceneObject>`) | C | **tinggi-laten**: undefined di link penuh tanpa stub test; stub host return 0 ⇒ loop harvester no-op di test | **reverse/implementasikan** helper lokal dari layout pool (atau definisi `GetAt` yg benar); jangan hapus (pemanggil hidup) |
| `WeaponCtor` (2783; panggil 3494) | `CWeapon::CWeapon(eWeaponType, int)` | verified 0x7009C0, `Weapons/Weapon.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `WeaponFireInstantHit` (2785; panggil 3503) | `CWeapon::FireInstantHit(CEntity*, CVector*, CVector*, CEntity*, CVector*, CVector*, bool, bool)` | reversed 0x701494, `Weapons/Weapon.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `WeaponAddGunshell` (2789; panggil 3507) | `CWeapon::AddGunshell(CEntity*, CVector const&, CVector2D const&, float)` | reversed 0x70572C, `Weapons/Weapon.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `WeaponDoTankDoomAiming` (2792; panggil 3629) | `CWeapon::DoTankDoomAiming(CEntity*, CEntity*, CVector*, CVector*)` | reversed 0x707284, `Weapons/Weapon.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `TaskManagerFindActive` (2795; panggil 4214,4215,4218,4219,5245,5246) | `CTaskManager::FindActiveTaskByType(int) const` | verified 0x64E348, `Task/TaskManager.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `TaskManagerSimplest` (2797; panggil 4243) | `CTaskManager::GetSimplestActiveTask() const` | verified 0x64E2A4, `Task/TaskManager.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `BikeDamageKnockOffRider` (4653; panggil 4703) | `CBike::DamageKnockOffRider(CVehicle*, float, unsigned short, CEntity*, CVector&, CVector&)` | salah label; yg benar `_ZN5CBike19DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS5_` (20→19, S6_→S5_) — verified 0x681D48, `Vehicles/Bike.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `EventVehicleDamageCtor` (4657; panggil 4921,4930) | `CEventVehicleDamage::CEventVehicleDamage(CVehicle*, CEntity*, eWeaponType)` | alias C1 dari C2 verified 0x44AD3C, `Events/EventVehicleDamage.cpp` (C1 ter-emit bersama C2; ledger hanya mencatat C2) | A | rendah: ter-resolve definisi asli | biarkan |
| `EventVehicleDamageDtor` (4660; panggil 4940) | `CEventVehicleDamage::~CEventVehicleDamage()` | verified 0x44ADB4, `Events/EventVehicleDamage.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `FindPlayerSpeedRaw` (5029; panggil 5063,5065) | `FindPlayerSpeed(int)` | verified 0x4F0378, `Core/PlayerFree.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `FindPlayerCoorsRaw` (5030; panggil 5069,5224) | `FindPlayerCoors(int)` | verified 0x4EFEA8, `Core/PlayerFree.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `TakeRemoteControlledCar` (5031; panggil 5220,5227) | `CRemote::TakeRemoteControlledCarFromPlayer(bool)` | salah label; yg benar `_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb` (32→33) — reversed 0x3ECAB0, `Core/Remote.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `FindPlayerSlotRemote` (5033; panggil 5288) | `CWorld::FindPlayerSlotWithRemoteVehiclePointer(void*)` | verified 0x511D58, `Core/World.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `FatMuscleModifier` (5035; panggil 5327) | `CStats::GetFatAndMuscleModifier(eStatModAbilities)` | salah label; yg benar `_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities` (16→17) — verified 0x4FF82C, `Core/Stats.cpp` | B | **tinggi-laten**: undefined di link penuh tanpa stub test; di host stub inert menelan panggilan | **perbaiki label asm** ke simbol benar, lalu biarkan (bukan reverse, bukan hapus) |
| `CameraLookingForwardFirstPerson` (5041; panggil 6277) | `CCamera::GetLookingForwardFirstPerson()` | verified 0x4B9E18, `Core/Camera.cpp` | A | rendah: ter-resolve definisi asli | biarkan |

## `source/game/Core/Rope.cpp` — 15 helper

| Helper (deklarasi; pemanggil) | Simbol asli (demangled) | Definisi di ledger/source lain | Kelas | Risiko bila jalur hidup | Rekomendasi |
|---|---|---|---|---|---|
| `IsSphereVisible` (53; panggil 328) | `CCamera::IsSphereVisible(CVector const&, float)` | verified 0x3C0430, `Core/Camera.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `DefinedState` (56; panggil 336) | `DefinedState()` | reversed 0x6F4EC4, `Renderer/Handy.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `RwRenderStateSet` (59; panggil 341,343,345,347,349,351) | `RwRenderStateSet(RwRenderState, void*)` | verified 0x27D668, `Renderer/RwImmediate.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `RwIm3DTransform` (73; panggil 352,367) | `RwIm3DTransform(RxObjSpace3DVertex*, unsigned int, RwMatrixTag*, unsigned int)` | reversed 0x275D54, `Renderer/RwIm3D.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `RwIm3DRenderIndexedPrimitive` (77; panggil 353,368) | `RwIm3DRenderIndexedPrimitive(RwPrimitiveType, unsigned short*, int)` | reversed 0x275E70, `Renderer/RwIm3D.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `RwIm3DEnd` (80; panggil 355,370) | `RwIm3DEnd()` | reversed 0x275E20, `Renderer/RwIm3D.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `ObjectNew` (82; panggil 210) | `CObject::operator new(unsigned long)` | reversed 0x53C0C0, `Objects/Object.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `ObjectCtor` (83; panggil 211) | `CObject::CObject(int, bool)` | reversed 0x53BC64, `Objects/Object.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `FindGroundZ` (85; panggil 411) | `CWorld::FindGroundZFor3DCoord(float, float, float, bool*, CEntity**)` | verified 0x50F408, `Core/World.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `GetPad` (88; panggil 382,457,582) | `CPad::GetPad(int)` | verified 0x4DB628, `Core/Pad.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `GetCarGunUpDown` (89; panggil 457) | `CPad::GetCarGunUpDown(bool, CAutomobile*, float, bool)` | verified 0x4DC824, `Core/Pad.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `CraneReleaseJustDown` (92; panggil 582) | `CPad::CraneReleaseJustDown()` | verified 0x4DD4C0, `Core/Pad.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `IsTouched` (94; panggil 379,462,464) | `CTouchInterface::IsTouched(CTouchInterface::WidgetIDs, CVector2D*, int)` | verified 0x36FC60, `HUD/TouchInterface.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `ReportMissionAudioEvent` (96; panggil 479,488) | `CAudioEngine::ReportMissionAudioEvent(unsigned short, CPhysical*, float, float)` | reversed 0x49BABC, `Audio/AudioEngine.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PedIsPlayer` (99; panggil 623) | `CPed::IsPlayer() const` | verified 0x595400, `Peds/Ped.cpp` | A | rendah: ter-resolve definisi asli | biarkan |

## `source/game/Audio/AEVehicleAudioEntity.cpp` — 9 helper

| Helper (deklarasi; pemanggil) | Simbol asli (demangled) | Definisi di ledger/source lain | Kelas | Risiko bila jalur hidup | Rekomendasi |
|---|---|---|---|---|---|
| `RequestNewSound` (60; panggil 1735,1768,1897,2014,2024,2076,2186,3036,3327,3369,4256,4571,4597) | `CAESoundManager::RequestNewSound(CAESound*)` | verified 0x484A2C, `Audio/AESoundManager.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `CancelSoundsInBankSlot` (62; panggil 539,1146) | `CAESoundManager::CancelSoundsInBankSlot(short, unsigned char)` | verified 0x484D8C, `Audio/AESoundManager.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `AreSoundsPlayingInBankSlot` (64; panggil 1145) | `CAESoundManager::AreSoundsPlayingInBankSlot(short)` | verified 0x484B2C, `Audio/AESoundManager.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `AreSoundsOfThisEventPlayingForThisEntity` (66; panggil 4660,4670,4676,4683,4690,4692,4699) | `CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(short, CAEAudioEntity*)` | verified 0x484B7C, `Audio/AESoundManager.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PedIsAlive` (102; panggil 894,1511) | `CPed::IsAlive() const` | verified 0x59AFC8, `Peds/Ped.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `PedIsPlayer` (103; panggil 915) | `CPed::IsPlayer() const` | verified 0x595400, `Peds/Ped.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `GetPadFromPlayer` (104; panggil 1515) | `CPlayerPed::GetPadFromPlayer()` | verified 0x5C1F9C, `Peds/PlayerPed.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `VehicleUsesSiren` (106; panggil 627) | `CVehicle::UsesSiren() const` | verified 0x6A8B3C, `Vehicles/Vehicle.cpp` | A | rendah: ter-resolve definisi asli | biarkan |
| `GetWheelStatus` (108; panggil 2569) | `CDamageManager::GetWheelStatus(int) const` | verified 0x6909C4, `Vehicles/DamageMgr.cpp` | A | rendah: ter-resolve definisi asli | biarkan |

## Detail 9 kelas B/C (`Automobile.cpp`) — risiko & pemanggil

Semua 9: referensi undefined dipertahankan di objek `-O3` dan `-O0` (TERAMATI `nm -u`), tidak terdefinisi di `libgtarev.a`, dan hanya ter-resolve oleh weak stub inert di `tests/test_automobile.cpp` + `tests/collision_stubs.cpp` (TERAMATI: kesembilan simbol salah ada di kedua file stub). Konsekuensi:

- **Build penuh/device (tanpa stub test): link error keras** begitu `Automobile.o` ikut link — ketahuan saat build, bukan crash/salah perilaku diam-diam di runtime. Tapi ini berarti jalur ini belum pernah ter-link melawan definisi asli.
- **Host test yang menjalankan pemanggilnya: perilaku diam-diam salah/tidak teruji**, karena stub inert menelan panggilan (return 0 untuk yg bernilai; untuk `FatMuscleModifier` stub `long` return 0 sedangkan pemanggil membaca `float` — nilai float-nya tidak terdefinisi oleh stub). Hijau test pada jalur-jalur ini bukan bukti perilaku asli.

### PhysicalAddToMovingList (1839; panggil 1865,1867 `SetTowLink`, 6183 trailer-link) — kelas B

- Definisi: `16AddToMovingList`→`15AddToMovingList`; `CPhysical::AddToMovingList()` reversed 0x4E0BBC `Core/Physical.cpp`.
- Risiko: Moving-list tidak pernah diperbarui di host test; di build penuh link error.
- Rekomendasi: Perbaiki label. Prioritas tertinggi di kelompok ini: pemanggilnya jalur tow/trailer biasa, bukan jalur langka.

### PedDamageCalcCtor/Dtor/Compute (2756/2759/2761; panggil 3083/3098/3090, drowning-damage di `ProcessBuoyancy`) — kelas B

- Definisi: Prefix kelas `30`→`28` (dan `R19`→`R18` di Compute); ketiganya verified (`Events/PedDamageResponseCalculator.cpp`, ctor 0x443B58, dtor 0x443B70, compute 0x443B74).
- Risiko: Kalkulator damage tidak pernah jalan di host; buffer `calc` tak terinisialisasi lalu diabaikan stub.
- Rekomendasi: Perbaiki 3 label. **Catatan di luar 67:** deklarasi salah yg sama ada di `source/game/Vehicles/Bike.cpp:116-121` (external linkage, jadi tidak memancarkan warning ini) — perbaiki sekalian atau Bike tetap link-error.

### PedPoolGetAt/ObjectPoolGetAt (2781/2782; panggil 3405/3417 `ProcessHarvester`) — kelas C

- Definisi: Tidak ada definisi: bukan entri ledger, stand-in `CPool<T,U>` (`Core/Pools.h:59-72`) tidak mendeklarasikan `GetAt`, dan simbolnya mengarang pool 1-argumen padahal pool asli `CPool<CPed,CCopPed>`/`CPool<CObject,CCutsceneObject>`. Semantik yg dituntut pemanggil: slot→pointer atau `nullptr` bila kosong (INFERENSI dari cek `!ped`/`!object` + flag pool bit-7=free di `Pools.h`/komentar `Rope.cpp`).
- Risiko: Stub return 0 ⇒ kedua loop harvester selalu no-op di host; perilaku asli (tandai ped `0x66|=0x80`, damage objek tanaman) tidak teruji sama sekali.
- Rekomendasi: Reverse/implementasikan: definisikan helper lokal di anonymous namespace dari layout pool (storage 0x00, flags 0x08, stride ped 0x9C8/objek 0x220 per `Core/Pools.cpp:188-190`) — ini satu-satunya pekerjaan reverse sungguhan di daftar 67. Jangan sekadar ganti label ke mangling 2-argumen tanpa definisi.

### BikeDamageKnockOffRider (4653; panggil 4703 `VehicleDamage`) — kelas B

- Definisi: `20DamageKnockOffRider`→`19…`, `S6_`→`S5_`; `CBike::DamageKnockOffRider(...)` verified 0x681D48 `Vehicles/Bike.cpp`.
- Risiko: Rider tidak pernah di-knock-off lewat jalur ini di host.
- Rekomendasi: Perbaiki label.

### TakeRemoteControlledCar (5031; panggil 5220,5227 `ProcessAI`) — kelas B

- Definisi: `32Take…`→`33Take…`; `CRemote::TakeRemoteControlledCarFromPlayer(bool)` reversed 0x3ECAB0 `Core/Remote.cpp`.
- Risiko: Pelepasan remote-control car tidak pernah jalan di host.
- Rekomendasi: Perbaiki label.

### FatMuscleModifier (5035; panggil 5327 `ProcessAI`, `weightMult *= …`) — kelas B

- Definisi: `16eStatModAbilities`→`17…`; `CStats::GetFatAndMuscleModifier(eStatModAbilities)` verified 0x4FF82C `Core/Stats.cpp`.
- Risiko: Paling buruk di host: stub return `long` 0, pemanggil mengalikan `weightMult` dengan `float` yg tidak ditulis stub.
- Rekomendasi: Perbaiki label.

## Ringkasan rekomendasi

| Kelompok | Jumlah | Rekomendasi |
|---|---:|---|
| A: definisi ada, simbol persis (Automobile 34, Rope 15, AEVehicleAudioEntity 9) | 58 | **Biarkan.** Bukan antrean reverse, jangan hapus deklarasi. Warning = artefak anonymous-namespace+asm-label. |
| B: label asm salah, definisi semantik sudah reversed/verified | 7 | **Perbaiki label asm** (1 baris per helper; +3 deklarasi kembar di `Bike.cpp` di luar 67), lalu biarkan. Sesudahnya stub test bersimbol salah jadi tak terpakai dan bisa dibersihkan integrator. |
| C: `PedPoolGetAt`/`ObjectPoolGetAt`, tanpa definisi di mana pun | 2 | **Reverse/implementasikan** helper pool lokal; satu-satunya reverse sungguhan. |
| Hapus deklarasi | 0 | Tidak ada: ke-67 pemanggilnya hidup (undefined dipertahankan di `-O3`/`-O0`). |

Urutan kerja yg disarankan untuk integrator: 7 perbaikan label B (murah, membuka link penuh) → implementasi 2 kelas C → verifikasi ulang: warning turun 67→58 dan 9 simbol salah hilang dari `nm -u Automobile.o`, digantikan simbol benar yg terdefinisi di `libgtarev.a`. Sisa 58 warning kelas A hanya layak disenyapkan bila integrator memang mengerjakan header bersama; jangan disenyapkan dengan menghapus deklarasi.

Batas: inventaris ini memeriksa keberadaan definisi (ledger + grep source/tests + emisi simbol di arsip host), bukan kesetiaan ABI signature `void*`-style helper terhadap definisi aslinya, dan bukan perilaku di perangkat. Status `verified` di atas adalah status ledger fungsi tujuan, bukan verified baru dari tugas ini.
