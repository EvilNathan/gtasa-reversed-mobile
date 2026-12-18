# Fix 9 simbol asm salah/invented di Automobile (kelas B/C never-defined.md)

HEAD awal `80e9301`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak menaikkan
verified. Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

## Ringkasan

- 7 label asm kelas B di `source/game/Vehicles/Automobile.cpp`
  diperbaiki ke mangling benar; ketujuhnya kini ter-resolve ke definisi
  asli (`nm` tipe `T`, bukan weak stub) di `test_automobile` dan
  terdefinisi `T` di `build-host/libgtarev.a` (TERAMATI).
- 3 deklarasi kembar kelas B yang sama di `source/game/Vehicles/Bike.cpp`
  (PedDamageCalcCtor/Dtor/Compute, di luar 67) diperbaiki sekalian,
  sesuai rekomendasi `never-defined.md`; tanpa itu Bike tetap
  link-error/stub.
- 2 kelas C (`PedPoolGetAt`/`ObjectPoolGetAt`) diimplementasikan sebagai
  helper lokal di anonymous namespace dari layout pool, menggantikan
  deklarasi asm invented. Simbol invented hilang dari `nm -u`.
- Bug pendamping ditemukan & diperbaiki (TERAMATI): `ProcessHarvester`
  membaca `poolSize` dari offset `0x8` (pointer flags) — diperbaiki ke
  `0x10` (`m_nSize`). Tanpa ini loop harvester mengiterasi nilai pointer
  terpotong, bukan ukuran pool.
- Weak stub bersimbol salah dihapus dari `tests/test_automobile.cpp`,
  `tests/test_bike.cpp`, `tests/collision_stubs.cpp`; weak stub
  bersimbol **benar** yang menutupi definisi asli juga dihapus dari
  `collision_stubs.cpp` (5) dan `test_bike.cpp` (FatMuscleModifier),
  dengan satu pengecualian terdokumentasi di bawah.
- Warning `used but never defined` Automobile: 43 → 41 (2 GetAt kini
  terdefinisi; 7 label yang diperbaiki menjadi kelas A, warning-nya
  artefak anonymous-namespace+asm-label seperti 58 kelas A lain).

## Per simbol

### Kelas B — label diperbaiki (Automobile.cpp; +Bike.cpp untuk 3 PedDamage)

| Helper | Salah → Benar | Definisi asli (ledger) | Bukti nm |
|---|---|---|---|
| `PhysicalAddToMovingList` | `_ZN9CPhysical16AddToMovingListEv` → `_ZN9CPhysical15AddToMovingListEv` | `CPhysical::AddToMovingList()` reversed 0x4E0BBC, `Core/Physical.cpp:411` | `test_automobile`: `000000000007c400 T`; arsip `T` |
| `PedDamageCalcCtor` | `30CPedDamageResponseCalculatorC1…` → `28…C1EPK7CEntityf11eWeaponType14ePedPieceTypesb` | ctor verified 0x443B58, `Events/PedDamageResponseCalculator.cpp:142` | `00000000000a9df0 T`; arsip `T` |
| `PedDamageCalcDtor` | `30…D1Ev` → `_ZN28CPedDamageResponseCalculatorD1Ev` | dtor verified 0x443B70, ibid.:149 | `00000000000a9e10 T`; arsip `T` |
| `PedDamageCalcCompute` | `30…R19CPedDamageResponseb` → `28…21ComputeDamageResponseEP4CPedR18CPedDamageResponseb` | verified 0x443B74, ibid.:151 | `00000000000aa850 T`; arsip `T` |
| `BikeDamageKnockOffRider` | `_ZN5CBike20DamageKnockOffRider…S6_` → `_ZN5CBike19DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS5_` | `CBike::DamageKnockOffRider` verified 0x681D48, `Vehicles/Bike.cpp:474` | `0000000000127030 T`; arsip `T` |
| `TakeRemoteControlledCar` | `_ZN7CRemote32Take…Eb` → `_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb` | reversed 0x3ECAB0, `Core/Remote.cpp:184` | `00000000000a78f0 T`; arsip `T` |
| `FatMuscleModifier` | `…E16eStatModAbilities` → `_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities` | verified 0x4FF82C, `Core/Stats.cpp:1773` | `000000000007b3a0 T` (auto), `00000000000269e0 T` (bike); arsip `T` |

Status ledger di atas adalah status fungsi tujuan yang sudah ada,
bukan verified baru dari tugas ini.

### Kelas C — pool GetAt diimplementasikan lokal

Deklarasi lama invented dan juga salah ABI (method `const` tanpa
pointer `this`): `CPed* PedPoolGetAt(int32) asm("_ZNK5CPoolI4CPedE5GetAtEi")`
dan padanan `CObject`. Tidak ada entri ledger untuk `CPool::GetAt`
(TERAMATI grep ledger) — INFERENSI: ter-inline di asli, konsisten
dengan pola scan pool lain yang mengakses layout langsung
(`Core/Rope.cpp` PoolHead, `Core/Streaming.cpp` ForEachPoolEntryReverse,
`Core/Entity.cpp` CEntityPool, `Core/Pools.h` CPool<T,U>).

Implementasi baru (anonymous namespace, dekat deklarasi
`PedPool`/`ObjectPool` asm `_ZN6CPools11ms_pPedPoolE` /
`_ZN6CPools14ms_pObjectPoolE`):

- Layout (TERAMATI `Core/Pools.h:59-72`): storage +0x00, flag bytes
  +0x08 (bit 7 / signed < 0 = slot bebas), size +0x10.
- Stride = sizeof(U): ped `0x9C8` (CCopPed), object `0x220`
  (CCutsceneObject) — sama dengan `Core/Pools.cpp:188-190` dan scan
  Rope/Streaming/Entity.
- `PedPoolGetAt(i)`: flag[i] < 0 → `nullptr`, selain itu
  `storage + i*0x9C8`. `ObjectPoolGetAt(i)` analog `0x220`.
- Tanpa bounds check, seperti scan pool lain; pemanggil
  (`ProcessHarvester`) membatasi `i` oleh pool size.
- `poolSize` di kedua loop `ProcessHarvester` diperbaiki
  `At<int32>(pool, 0x8)` → `0x10`.

Bukti: `nm -u Automobile.o` (-O3 host dan arm64) tidak lagi memuat
`_ZNK5CPoolI…GetAtEi`; helper ter-inline ke `ProcessHarvester`
(disassembly -O3 TERAMATI: `mov 0x10(%rax),%r12d` size,
`cmpb $0x0,(%rdx,%r13,1)` flag, `imul $0x220`, `imul $0x9c8`).
Perilaku runtime harvester BELUM TERBUKTI: tidak ada test host yang
memanggil `ProcessHarvester` dengan pool terisi (grep test), dan ADB
offline — ini bukan bukti A/B perangkat.

## Weak stub: dihapus / disesuaikan

Bersimbol salah (9 simbol), dihapus semua — grep sesudahnya bersih
(exit 1) di `source/` + `tests/`:

- `tests/test_automobile.cpp`: stub_137/138/139 (PedDamage),
  stub_164 (BikeDamage), stub_179 (FatMuscle), stub_230 (Remote),
  stub_318 (AddToMovingList), stub_342/343 (pool GetAt) — 14 baris.
- `tests/test_bike.cpp`: stub_68/69/70 (PedDamage salah) — diganti
  stub bersimbol benar, lihat pengecualian.
- `tests/collision_stubs.cpp`: stub_auto_data_56, stub_auto_57/58
  (PedDamage), stub_auto_data_62 (BikeDamage), stub_auto_71
  (FatMuscle), stub_auto_data_73 (Remote), stub_auto_data_89
  (AddToMovingList), stub_auto_97/98 (pool GetAt) — 14 baris.

Bersimbol benar tapi menutupi definisi asli, dihapus:

- `tests/collision_stubs.cpp`: stub_obj_49 (AddToMovingList),
  stub_world_46/47/48 (PedDamage ×3), stub_restore_ad_remote_0
  (Remote) — 10 baris. Sebelum penghapusan ini Remote masih `W` di
  test_automobile; sesudahnya `T` (TERAMATI).
- `tests/test_bike.cpp`: stub_87 (FatMuscleModifier) — sesudahnya
  `T` di test_bike dan hijau (TERAMATI).

Pengecualian (disesuaikan, bukan dihapus): stub PedDamage
bersimbol benar di `tests/test_bike.cpp` saja (stub_68/69/70, kini
`_ZN28…`, dengan komentar alasan di file). Menarik TU asli
PedDamageResponseCalculator + rantai dependensinya ke fixture
test_bike membuat proses segfault di exit handler **sesudah** main
mencetak "all checks passed" (TERAMATI, exit 139; bisect: mengembalikan
stub FatMuscle tidak menyembuhkan, mengembalikan stub PedDamage
menyembuhkan). TU dependensi mana yang crash BELUM TERBUKTI — di luar
cakupan 9 simbol. test_automobile menarik definisi asli yang sama
(`T`) dan exit bersih, jadi resolusi ke definisi asli terbukti di sana;
test_bike sengaja tetap men-stub secara lokal.

## Verifikasi (TERAMATI)

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -c source/game/Vehicles/Automobile.cpp
# exit 0; 'used but never defined' 41 (dari 43)
nm -u Automobile-O3.o   # 7 undefined = mangling benar; 0 simbol invented/salah
nm build-host/libgtarev.a  # 7 simbol benar terdefinisi T
cmake --build build-host --target test_automobile test_bike \
  test_automobile_free2 test_foundation test_world test_object \
  test_player_info test_ped test_cheat -j4   # semua Built, tanpa undefined ref
./build-host/test_automobile        # all checks passed, exit 0
./build-host/test_bike              # all checks passed, exit 0
./build-host/test_automobile_free2  # all checks passed, exit 0
./build-host/test_foundation        # all foundation tests passed, exit 0
./build-host/test_world / test_object / test_player_info / test_ped / test_cheat
                                    # semua exit 0
nm build-host/test_automobile       # 7/7 simbol benar tipe T (alamat di tabel)
aarch64-linux-android26-clang++ (NDK 26.2.11394342) -O2 -std=gnu++17 -Isource \
  -c Automobile.cpp / Bike.cpp      # keduanya exit 0; nm -u arm64 = 7 mangling benar
```

Baseline sebelum perubahan: test_automobile + test_bike hijau (exit 0)
dengan stub inert; sesudah perubahan tetap hijau dengan definisi asli.

## Batas / sisa untuk integrator

- Suite penuh 1.313 target TIDAK dijalankan ulang: perubahan
  `collision_stubs.cpp` menyentuh link semua test (build inkremental
  penuh ±12 menit per host-suite.md). Yang diverifikasi: target
  automobile + 8 test terkait di atas. Integrator sebaiknya menjalankan
  `cmake --build build-host && ctest --test-dir build-host` sebelum
  commit; test lain yang menarik TU PedDamage/Remote/AddToMovingList
  tanpa stub lokal kini mendapat definisi asli dan bisa saja menabrak
  crash exit-handler seperti test_bike (BELUM TERBUKTI ada/tidaknya).
- Perilaku runtime jalur-jalur ini (tow link, drowning damage,
  harvester, knock-off rider, remote release, fat/muscle weight)
  belum teruji di perangkat; hijau host ≠ verified.
- File berubah: `source/game/Vehicles/Automobile.cpp`,
  `source/game/Vehicles/Bike.cpp`, `tests/test_automobile.cpp`,
  `tests/test_bike.cpp`, `tests/collision_stubs.cpp`, laporan ini.
  Tidak ada commit/push.
