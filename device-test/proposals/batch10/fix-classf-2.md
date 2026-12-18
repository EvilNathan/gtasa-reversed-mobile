# Fix kelas F slice 2 — Vehicle/Bike/Bmx/Heli/CarCtrl

HEAD awal `ee7381b`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak
menaikkan verified. Klaim dilabeli TERAMATI / INFERENSI /
BELUM TERBUKTI.

Cakupan: simbol kelas F (lampiran `asm-label-audit2.md`) yang
undefined dari `Vehicle.cpp.o` + `Bike.cpp.o` + `Bmx.cpp.o` +
`Heli.cpp.o` + `CarCtrl.cpp.o` saja: **21 simbol unik, 23
instansi TU** (RegisterCorona + StoreShadowForVehicle muncul di
2 TU). TU slice lain tidak disentuh; catatan: selama tugas ini
worker paralel mengubah file slice lain di tree yang sama
(TheScripts/Radar/Automobile/CarAI + test-nya, TERAMATI dari
`git status`) — perubahan itu bukan bagian laporan ini.

## Per simbol (TERAMATI: mangling benar dari ledger)

### Vehicle.cpp (13)

| Salah | Benar (ledger) | Fix |
|---|---|---|
| `_Z14RwMatrixUpdatePv` | `_Z14RwMatrixUpdateP11RwMatrixTag` 0x27E218 | deklarasi `RwMatrixTag* RwMatrixUpdate(RwMatrixTag*)`, 3 call-site cast |
| `_ZN10FxSystem_c12SetConstTimeEbf` | `…Ehf` 0x43F6D8 | `bool`→`uint8` |
| `_ZN10FxSystem_c9SetVelAddE7CVector` | `…EP5RwV3d` 0x43F718 | by-value→`RwV3d*`, call-site temp + cast |
| `_ZN11CPopulation6AddPedEijRK7CVectorb` | `…E8ePedTypejRK7CVectorb` 0x5CEB40 | `int32`→`ePedType` (fwd enum lokal), cast di call |
| `_ZN16IKChainManager_c6LookAtE…iiPvhfiih` | `…iiP5RwV3dhfiih` 0x5D3884 | `void*`→`RwV3d*` |
| `_ZN18CCustomCarPlateMgr18CreatePlateTextureEPca` | `…EPch` 0x6C8B14 | `int8`→`uint8`, cast byte-preserving di call |
| `_ZN6CCrime11ReportCrimeEiP7CEntityP4CPed` | `…E10eCrimeTypeP7CEntityP4CPed` 0x4C9E00 | `int32`→`eCrimeType` (fwd enum lokal), cast di call |
| `_ZN6CRopes8FindRopeEm` | `…Ey` 0x4FA410 | `uint64`(=m)→`unsigned long long`(=y) |
| `_ZN6CStats13IncrementStatEif` | `…Etf` 0x4FAED0 | `int32`→`uint16` |
| `_ZN7CWeapon11AddGunshellEP7CEntity7CVectorff` | `…EP7CEntityRK7CVectorRK9CVector2Df` 0x70572C | signature asli; call `CVector2D{0.0f,0.1f}, 0.5f` — mapping dir/size INFERENSI, konstanta lama dipertahankan, nilai asli BELUM TERBUKTI |
| `_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_` | `…EP7CEntityP7CVectorS3_S1_S3_S3_bb` 0x701494 | 3→8 argumen; arg ekstra `nullptr,nullptr,nullptr,false,true` INFERENSI dari pola TankControl (Automobile.cpp) + Script7 hunter yang TERAMATI sama |
| `_ZN7CWeaponC1E11eWeaponTypej` | `…E11eWeaponTypei` 0x7009C0 | `uint32`→`int32` ammo |
| `_ZN8CGarages14TriggerMessageEPKcij` | `…EPcsts` 0x3D795C | `(char*,int16,uint16,int16)`; arg ke-4 `-1` INFERENSI dari pola TagManager/Pickups TERAMATI |

### Bike.cpp + Bmx.cpp + Heli.cpp (3 unik)

| Salah | Benar (ledger) | Fix |
|---|---|---|
| `_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb` (Bike+Heli) | `…Ey…` 0x6C7174 | Bike.h: `uint64`→`unsigned long long`. Heli: deklarasi berasal dari Automobile.h (slice lain, tidak disentuh) → wrapper free-function berlabel asm mangling benar di Heli.cpp (pola StoreShadowForVehicle yang sudah ada), call dialihkan |
| `_ZN8CShadows21StoreShadowForVehicleEP8CVehicle11eVehShdType` (Bike+Bmx) | `…EP8CVehicle12VEH_SHD_TYPE` 0x6DDE2C | enum di Bike.h diganti nama `eVehShdType`→`VEH_SHD_TYPE`, cast Bike/Bmx + komentar Bmx.h disesuaikan |
| `_ZN6CRopes12RegisterRopeEmj7CVectorbhbP9CPhysicali` (Heli) | `…Eyj7CVectorbhbP9CPhysicali` 0x4F96D8 | Heli.h: `uint64`→`unsigned long long` |

### CarCtrl.cpp (5)

| Salah | Benar (ledger) | Fix |
|---|---|---|
| `_ZN10CCollision17ProcessLineSphereEPKvS1_PvRf` | `…ERK8CColLineRK10CColSphereR9CColPointRf` 0x39D8E8 | signature asli (fwd `CColLine`/`CColSphere`), call-site cast struct lokal + `CColPoint&` |
| `_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfPvS3_` | `…ERK7CVectorfR9CColPointP15CStoredCollPoly` 0x39F5C0 | `void*`→`CColPoint&`/`CStoredCollPoly*`, cast di call |
| `_ZN11CRoadBlocks27GenerateRoadBlockPedsForCarEP8CVehicleii` | `…EP8CVehiclei8ePedType` 0x3EEAF0 | `int32`→`ePedType`, cast di call |
| `_ZN18CVisibilityPlugins13GetClumpAlphaEPv` | `…EP7RpClump` 0x6FA290 | `void*`→`RpClump*` (fwd struct), cast di call |
| `_ZN8CVehicle11SetUpDriverEbbb` | `…Eibb` 0x6A8578 | `(bool,bool,bool)`→`CPed* (int32,bool,bool)`; komentar basi di Vehicle.h diperbarui |

## Stub/test disesuaikan

- Diganti label ke mangling benar: `test_vehicle.cpp` 13,
  `test_bike.cpp` 2, `test_bmx.cpp` 1 (stub penghitung
  `stub_shadow` dipertahankan), `test_heli.cpp` 2.
- `test_car_ctrl.cpp` 5: diganti label **dan dibuat weak** —
  stub aslinya strong; label benar bertabrakan dengan definisi
  asli strong di `libgtarev.a` (TERAMATI `nm`: kelimanya `T` di
  arsip) bila TU aslinya ter-pull, jadi weak menjaga isolasi
  test tanpa duplicate-symbol.
- `tests/collision_stubs.cpp`: 14 stub varian-salah dihapus
  karena label benarnya sudah ter-stub di file yang sama;
  7 diganti label (ProcessLineSphere, IsStoredPoly…,
  GenerateRoadBlockPedsForCar, SetUpDriver, CreatePlateTexture,
  RegisterCorona-Ey, StoreShadowForVehicle-VEH_SHD_TYPE) +
  komentar demangled diperbarui. Varian slice lain di file itu
  (mis. RegisterCorona tekstur `Em…P9RwTexture…` Entity,
  StoreShadowForVehicle `…i` Automobile) tidak disentuh.

## Verifikasi (TERAMATI)

- Compile host 5 TU (`c++ -std=gnu++17 -O2 -Isource`):
  Vehicle/Bike/Bmx/Heli/CarCtrl 5/5 exit 0 (warning offsetof
  lama saja).
- `nm -u` 5 objek host: 23/23 instansi — varian salah absen,
  mangling benar undefined (siap terikat definisi asli).
- Build target terkait `cmake --build build-host -j4 --target
  test_vehicle test_bike test_bmx test_heli test_car_ctrl`:
  exit 0. ctest kelimanya: **5/5 passed**.
- Compile arm64 (`aarch64-linux-android26-clang++`, NDK
  26.2.11394342, `-O2 -std=gnu++17 -Isource`) 5 TU: 5/5 exit 0;
  `llvm-nm -u` memuat mangling benar, 0 varian salah slice ini.
- `nm build-host/libgtarev.a` (arsip terbangun ulang saat build
  test di atas): 0 undefined untuk 21 varian salah slice ini.
- Perilaku runtime di perangkat BELUM TERBUKTI (ADB offline).
  Khusus nilai argumen baru AddGunshell/FireInstantHit/
  TriggerMessage di Vehicle.cpp berlabel INFERENSI di kode —
  perlu cek disasm call-site asli bila mau dipastikan.

## Angka sisa slice ini

- Varian salah kelas F dari 5 TU slice: **0 tersisa**
  (21 unik / 23 instansi diperbaiki).
- Di luar slice (tidak disentuh): sisa kelas F TU lain sesuai
  lampiran audit2, termasuk varian sekelas
  `_ZN8CShadows21StoreShadowForVehicleEP8CVehiclei`
  (Automobile.cpp.o).
