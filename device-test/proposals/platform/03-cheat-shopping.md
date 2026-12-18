# Proposal adapter A/B — PLATFORM/INPUT 3/10: CCheat + CShopping

Scope persis ledger `subsystem='Platform/Input' AND status!='verified'
AND class IN (CCheat,CShopping)`: **55 fungsi** (CCheat 43, CShopping
12), semua `reversed`. Di luar scope: `CShopping::Save/Load`
(subsystem SaveLoad). Sumber: `source/game/Core/Cheat.cpp` (1732
baris), `Shopping.cpp` (1036), pola `device-test/native/tests/
test_platform_world.cpp` (`run_cheat_helpers`, `run_shopping_statics`,
`pwSeedPlayer`, helper `G/gpairStat/gseed/gcmp`), `framework.h`,
`device-test/README.md`. Draft kode subset langsung:
`03-cheat-shopping.cpp` di folder ini (cek sintaks host lulus;
**belum** jalan di perangkat, bukan bukti verified).

## Klasifikasi + hitungan

Definisi (mengikuti preseden adapter terverifikasi: seed state supaya
jalur berbahaya tidak diambil itu sah, asal efek utama fungsi tetap
teramati):

- **A — bisa-A/B-langsung**: badan fungsi bisa dijalankan penuh
  (efek utama teramati) dengan pola fixture yang sudah ada: statics
  di-seed byte-identik di kedua sisi, pemain palsu di
  `CWorld::Players[0]`, pool/widget palsu. Tanpa streaming/render/
  audio/script/file game hidup.
- **B — parsial**: hanya sebagian cabang/efek yang bisa di-A/B
  (guard, toggle-off, satu section, cabang tutup widget), atau
  butuh fixture baru substansial (file `shopping.dat` sintetis,
  streaming info pra-muat, widget list asli) yang belum terprobe.
  Klaim verified dari subset ini keputusan koordinator.
- **C — tidak-bisa**: efek inti = spawn/load entity hidup; di bawah
  guard tidak ada yang teramati (mis. konstanta model wrapper
  kendaraan tidak terbukti bila `VehicleCheat` return dini).

| Kelas | A langsung | B parsial | C tidak-bisa | Total |
|---|---|---|---|---|
| CCheat | 10 | 16 | 17 | 43 |
| CShopping | 3 | 9 | 0 | 12 |
| **Total** | **13** | **25** | **17** | **55** |

## Fakta pola yang menentukan (TERAMATI)

- Hampir semua callee kedua kelas sudah `reversed`/`verified`
  (FindPlayerPed/Vehicle/Wanted, CPed::GiveWeapon, CStreaming::*,
  CStats::*, CTouchInterface::*, CTimer::*, CFileMgr/CFileLoader,
  CDamageManager::*), jadi sisi rev memanggil salinan `rev_` dengan
  statics sendiri; adapter wajib seed **kedua** sisi (pelajaran r8
  di header test_platform_world). Pengecualian berbahaya bukan
  binding-nya, tapi callee yang deref state hidup (streaming CD
  image, RW clump, pool ped/kendaraan asli).
- `pwSeedPlayer` memakai buffer ped/wanted **bersama** kedua sisi —
  cukup untuk menghindari crash, tidak cukup untuk membandingkan
  efek. Draft memakai buffer per-sisi (o/r) + bandingkan
  Players[0]+0x10.. (pointer pPed/pWanted beda by design), ped
  +0x600..0x900, wanted 0x400, clothes 0x78, `m_aCheatsActive[111]`.
- Layout kunci: Players stride 0x1D8 (+0x00 pPed, +0x08 pWanted,
  +0xF0 money, +0x18B health byte, +0x18C armour byte — kuirk
  Health/MoneyArmour membaca Players[0] tanpa indeks); ped +0x538
  intelligence, +0x540 playerData, +0x54C model (0x32 = skip
  `CClothes::RebuildPlayer`), +0x6AC/+0x6B4 health/armour float,
  +0x708 `m_pMyVehicle` (Ped.h VALIDATE_OFFSET); playerData +0x00
  wanted* (+0x2C level), +0x08 clothesDesc* (0x78), +0x48 uint16
  flags; pool header {objects,flags,size}, stride ped 0x9C8 /
  kendaraan 0xC68, flag sign-bit = slot bebas.
- `CHID::GetInputType()` tanpa instance = 0 (HID.cpp) ⇒ cabang
  `ClearWeaponTarget` di CloseListWidget/EndPause tidak diambil;
  `DeleteWidget` slot null aman (`delete nullptr`).
  `CreateListTextWidget` mengalokasi widget 0x12108 via ctor
  eksternal — cabang buka menu hanya parsial (non-null + scroll +
  pause teramati, isi widget tidak).
- File shopping: `CFileMgr::OpenFile("data\\shopping.dat","r")`
  = `ms_dirName` + nama itu (backslash literal), lalu
  `CFileLoader::LoadLine` → `CFileMgr::ReadLine` → `OS_FileRead`
  (semua reversed). Fixture file sintetis masuk akal: tulis file
  bernama literal `data\shopping.dat` di external files dir app
  test, seed `CFileMgr::ms_dirName` (128) + `fileDataArea` kedua
  sisi ke folder itu. **BELUM TERBUKTI**: semantik area
  `OS_FileOpen` (apakah path absolut diteruskan apa adanya) —
  probe satu kasus kecil dulu sebelum mengklaim kelompok B file.
  Sesuai README: jangan sentuh cache `/sdcard/GTASA`; file
  sintetis milik app test saja, bukan aset game.

## CCheat — A langsung (10), draft di .cpp

| Fungsi | Fixture / yang dibandingkan |
|---|---|
| MoneyArmourHealthCheat | Players money +250000, armour byte→ped+0x6B4, lanjut HealthCheat |
| WantedLevelUpCheat | wanted level 0..6 (kuirk +2, cap 6 bila >3) via CheatWantedLevel |
| WantedLevelDownCheat / WantedCheat | CheatWantedLevel(0)/(6), buffer wanted utuh |
| NotWantedCheat | CheatWantedLevel(0) + toggle `m_aCheatsActive[73]` |
| HealthCheat | health byte→ped+0x6AC; tanpa kendaraan; kendaraan palsu type 0/9 (vtable slot +0x198 recorder, +0xB00/+0x9AC dibersihkan, +0x634=1000) dan type lain (return dini) |
| BlowUpCarsCheat | pool kendaraan palsu 8 slot campuran bebas/isi, vtable slot +0x150 recorder: urutan mundur + argumen (nullptr,false); pool kosong |
| ClearMissionSkip / ClearGameCheatsList | widget 153/154 null, `m_fLastScroll`→CPad scroll statics, `m_UserPause` 1→0 |
| EndPause | `m_UserPause` 1→0 (HID type 0, tanpa ClearWeaponTarget) |

Probe yang masih menggantung untuk A: `FindPlayerVehicle(-1,false)`
benar mengembalikan ped+0x708 tanpa syarat flag lain (cabang
kendaraan HealthCheat); `CWanted::CheatWantedLevel` tidak menyentuh
state di luar buffer wanted/statics ter-seed.

## CCheat — B parsial (16)

| Fungsi | Yang bisa | Yang tidak / kebutuhan |
|---|---|---|
| WeaponCheat1/2/3 | Tabel model/senjata/ammo bila streaming info pra-muat (status=1, RequestModel/LoadAll jadi no-op) + CWeaponInfo ter-seed + slot senjata ped palsu; bandingkan slot/ammo + flag deletable | LoadAllRequestedModels asli = CD image/streaming hidup; GiveWeapon cabang ganti senjata (RemoveWeaponModel dll) |
| WeaponCheat4 | Sama + seed static `bNVGoggles` (`_ZZN6CCheat12WeaponCheat4EvE10bNVGoggles` di defined.txt) kedua nilai | Sama seperti di atas; model tidak pernah deletable (kuirk) harus teramati |
| ParachuteCheat | RequestModel pra-muat + GiveWeapon/SetCurrentWeapon ped palsu | Streaming asli |
| FatCheat / MuscleCheat / SkinnyCheat | `CStats::SetStatValue` (seed StatTypesFloat/Int) dengan ped+0x54C=0x32 (skip rebuild) | `CClothes::RebuildPlayer` asli (RW clump/tekstur) |
| SuicideCheat | Ctor CEventDamage/CPedDamageResponseCalculator (verified) + CEventGroup::Add ke intelligence palsu (+0x538→+0xC8 ter-seed list) | ComputeDamageResponse/AffectsPed pada ped hidup; isi event di antrean hanya sebagian teramati |
| JetpackCheat | Cabang sudah-punya-jetpack (GetTaskJetPack non-null → return) dan Add event script-command ke intelligence palsu | CTaskSimpleJetPack hidup (fisika/efek); kepemilikan task sesudah Add |
| AdrenalineCheat | Toggle-off: clear bit1 playerData+0x48 | Toggle-on: `CPickups::GivePlayerGoodiesWithPickUpMI` (sistem pickup hidup, MI_PICKUP_ADRENALINE) |
| DrivebyCheat | Toggle-on (flag saja), toggle-off+ped+0x7B0≠0 (return), toggle-off+0 (GiveDelayedWeapon+SetCurrentWeapon; pedType<2 menghindari task hold) | RequestDelayedWeapon di dalam GiveDelayedWeapon menyentuh streaming |
| WeaponSlotCheat | Widget 154 palsu untuk GetSelectedEntry (reversed; layout CWidgetList perlu probe), nWeaponSlot (`_ZN12_GLOBAL__N_111nWeaponSlotE`), DeleteWidget, pause; daftar per slot 0..9 + out-of-range | Isi CreateListTextWidget (ctor eksternal) tidak dibandingkan |
| VehicleCheat(int) | Guard ped+0x4B≠0 → nullptr; hitung pool terpakai >0x32 → nullptr (pool palsu) | Spawn asli: RequestModel/LoadAll, ctor CAutomobile/CBike/dll, CWorld::Add, ClearSpaceForMissionEntity, PlaceOnRoadProperly, modelInfo/col radius |
| HandleGameCheats / HandleCarCheat | Cabang tutup (widget 154/152 non-null sentinel → CloseListWidget; hati-hati DeleteWidget akan `delete` sentinel — pakai widget asli hasil Create atau probe) dan HandleCarCheat daftar dari ms_modelInfoPtrs palsu 400..611 | Cabang buka: isi widget list tidak teramati; HandleGameCheats daftar CheatLabel hanya lewat widget |

Catatan Handle*: sentinel non-null berbahaya karena DeleteWidget
meng-`delete` pointer itu. Cabang tutup yang aman butuh widget
asli (dibuat CreateListTextWidget di sisi masing-masing) atau
dilewati; itu alasan B, bukan A.

## CCheat — C tidak-bisa (17)

Wrapper kendaraan 16: TankCheat, StockCarCheat, StockCar2Cheat,
StockCar3Cheat, StockCar4Cheat, HearseCheat, LovefistCheat,
TrashmasterCheat, GolfcartCheat, FlyboyCheat, VortexCheat,
ApacheCheat, QuadCheat, DozerCheat, StuntPlaneCheat,
MonsterTruckCheat — badan 8 byte tail-call `VehicleCheat(model)`;
di bawah guard konstanta model tidak teramati, di atas guard =
spawn kendaraan hidup penuh (streaming, ctor per tipe, world add,
place-on-road). Plus TankerCheat: VehicleCheat(0x202) + spawn
trailer 0x248 + virtual attach slot +0x1F0; guard-nya milik
VehicleCheat, inti trailer/attach tidak teramati terpisah.
Jalur verifikasi realistis: tes perangkat manual di game hidup
(Farhan) atau harness spawn terpisah — bukan adapter isolasi ini.

## CShopping — A langsung (3), draft di .cpp

| Fungsi | Fixture / yang dibandingkan |
|---|---|
| StoreClothesState | memcpy clothesDesc palsu 0x78 → file-static `gStoredClothesState`, flag `gClothesHaveBeenStored`=1 |
| RestoreClothesState | kebalikannya + flag=0 |
| StoreVehicleMods | upgrades int16[15] @vehicle+0x57A → `gStoredVehicleMods`; damage state 25 byte via CDamageManager getter (verified) @+0x758 hanya bila vehicle+0x734==0; cabang ≠0 juga diuji |

Kebutuhan: nama simbol file-static di original (plain vs `_ZL..`;
rev ada di defined.txt: `_ZL19gStoredClothesState`,
`_ZL22gClothesHaveBeenStored`, `_ZL18gStoredVehicleMods`,
`_ZL21gComponentDamageState`) — draft mencoba keduanya; probe
`FindPlayerVehicle` sama seperti HealthCheat.

## CShopping — B parsial (9)

| Fungsi | Yang bisa | Yang tidak / kebutuhan |
|---|---|---|
| Init | Reset statics (kuirk: priceSection/shopLoaded/numItems/shopType tidak direset) + LoadStats dari file sintetis | Bergantung fixture file (probe OS_FileOpen) |
| LoadStats | Parse file sintetis semua section 1..10: ms_keys (GetUppercaseKey/FindWeaponType/GetModelInfo→-1 untuk nama tak dikenal; kuirk section 2 tidak menulis key), ms_statModifiers, ms_bHasBought, ms_numBuyableItems | Token kurang dari format = strtok nullptr deref di asli; file harus well-formed persis format shopping.dat |
| FindSection / GetNextSection / FindSectionInSection | File sintetis bersarang: depth counting, komentar/#, end/EOF, token nama section | Handle file harus dari OpenFile masing-masing sisi (probe area/path) |
| LoadPrices | File sintetis per section (clothes/tattoo/weapon/general), price modifier override, Suspend/Resume; anim block dibuat -1 (tabel CAnimManager kosong) supaya RequestModel tidak jalan | Cabang anim block ≠-1 = streaming; section tak dikenal (-1) mengindeks ms_sectionNames[-1] — jangan diuji |
| LoadShop | Cabang "bought" tanpa file (seed ms_prices/ms_keys/ms_bHasBought; kuirk tanpa Resume teramati via CTimer), cabang file type/item section non-1 | Section 1 CarMods: IsValidModForVehicle butuh kendaraan pemain + modelInfo upgrade; isi shopContents section 2 = pointer terpotong (kuirk, tidak stabil dibandingkan) |
| Buy | Prolog penuh (FindItem/GetItemIndex/GetPrice+CurrLevel, money, UpdateStats stat aman, ModifyStat, bHasBought) + section 2/8/default, 4/5/6 (SetTextureAndModel verified di desc palsu, wanted clear palsu, GetTextureDependency), 9 key=48 (armour) | Section 1 CarMods (AddVehicleUpgrade/Fix* kendaraan hidup), 7/9 GiveWeapon penuh; kuirk key tak dikenal = ms_prices[-1]/bHasBought[-1] jangan diuji |
| RestoreVehicleMods | Semua mods -1: loop tulis -1, SetupUpgradesAfterLoad no-op, damage restore (setter verified + SetPanel/DoorDamage) bila type==0 | Mods ≠-1: RemoveVehicleUpgrade/RequestVehicleUpgrade/LoadAll/SetModelIsDeletable = streaming + komponen kendaraan hidup |

State/input/file yang dibutuhkan kelompok B shopping: statics
CShopping lengkap (pola run_shopping_statics: 13 member + ukuran),
`CTheZones::m_CurrLevel`, CStats arrays, Players/ped/clothes/wanted
palsu, `CFileMgr::ms_dirName`+`fileDataArea`, file sintetis
`data\shopping.dat` (isi: section prices {section Clothes/Weapons/
CarPaintJobs/Food…}, section shops {shop … type/item}), tabel
CAnimManager kosong, ms_modelInfoPtrs kosong (GetModelInfo → -1)
atau entri palsu bernama untuk jalur model.

## Urutan integrasi yang disarankan

1. Probe kecil di perangkat: FindPlayerVehicle dari ped+0x708;
   nama file-static CShopping di original; OS_FileOpen dengan
   ms_dirName ke external files dir + file `data\shopping.dat`.
2. Integrasikan draft A (4 kasus, 13 fungsi) ke
   `native/tests/test_cheat_shopping.cpp`, regenerasi cases.inc;
   pecah per fungsi bila satu kasus crash (pola slice r5/r8).
3. Tambah fixture file sintetis → B shopping (Init/LoadStats/
   FindSection/GetNextSection/FindSectionInSection/LoadPrices/
   LoadShop-bought+file) dan Buy section aman; nilai klaim per
   fungsi oleh koordinator.
4. B cheat (stat-skip-rebuild, toggle-off, guard VehicleCheat,
   event intelligence) menyusul; C (17) tetap `reversed` dengan
   alasan spawn hidup, sesuai level bukti README.
