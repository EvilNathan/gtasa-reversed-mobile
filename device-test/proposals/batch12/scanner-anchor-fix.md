# Perbaikan test scanner agar anchor vtable bisa masuk

HEAD `330856e`, 2026-12-19. Host saja, tidak ada edit
`source/`/`tests/`/ledger/docs, tidak ada commit/push/ADB.
Hijau host BUKAN verified; pekerjaan ini tidak menaikkan
verified. Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

Masalah (batch11 `INTEGRATION.md`): anchor vtable
`CPedScanner`/`CVehicleScanner`/`CObjectScanner`
(`batch11/kelas-e-vtable.md` Patch 3/4/6) dicabut karena
vtable asli menarik `CEntityScanner::ScanForEntitiesInRange`
nyata dan test scanner host segfault (fake ped, weak stub
kalah). Rekomendasi dokumen ini: **stub kuat (strong
recording shadow)** untuk `ScanForEntitiesInRange` di ketiga
test scanner — pola yang memang sudah jadi konvensi repo —
ditambah penghapusan weak stub vtable nol yang men-shadow
vtable asli. Anchor sesudah itu bisa masuk apa adanya.
Semua dibuktikan probe build di `/tmp/scanner-anchor-probe`
(tanpa menyentuh tree), rincian di §Verifikasi probe.

## Sebab persis segfault (TERAMATI, probe + nm)

Bukan vtable-nya yang langsung menarik Scan. Rantai tarikannya:

1. Test scanner menarik TU pemilik dari arsip
   (`ScanForPedsInRange` dst. undefined di test object).
   Tanpa anchor, TU pemilik hanya undefined
   `ScanForEntitiesInRange` + `CPed::IsAlive`, dan weak stub
   di test object memuaskan keduanya — `EntityScanner.cpp.o`
   tidak pernah ditarik, stub menang.
2. Anchor `new CPedScanner` (dst.) menambah dua undefined
   baru di TU pemilik (TERAMATI `nm` probe ketiga TU):
   `_ZN14CEntityScannerC2Ev` (ctor base dari ctor implisit
   turunan) dan `_ZTI14CEntityScanner` (base typeinfo dari
   typeinfo turunan yang ikut ter-emit), di samping
   `V _ZTV…`/`V _ZTI…`/`V _ZTS…` turunan itu sendiri.
3. Kedua simbol itu hanya didefinisikan `EntityScanner.cpp.o`,
   jadi member arsip itu ditarik (TERAMATI map file probe:
   satu-satunya member `libgtarev.a` yang ditarik ke ketiga
   test adalah `EntityScanner.cpp.o`). Ia membawa definisi
   **kuat** `ScanForEntitiesInRange`, yang mengalahkan weak
   stub test. Scan nyata lalu membaca fake ped di luar
   batasnya: `test_ped_scanner` fake ped cuma 0x10 byte
   (Scan membaca `ped+0x538` intelligence, `+0x48` scan code,
   `+0x18`/`+0x8` posisi); vehicle/object fake ped cukup
   besar tapi `ped+0x538` null sehingga
   `intelligence+0x168/+0x16C` (hearing/seeing range)
   deref null. Ketiganya segfault exit 139 di probe
   reproduksi (anchor + test apa adanya).

## Perbaikan yang dipilih: stub kuat yang benar

CMakeLists:1357-1362 sudah menetapkan konvensinya
(TERAMATI teksnya): "Host tests define strong recording
shadows for externals; as more TUs reverse, transitive
archive pulls increasingly bring the real definitions into
the same link. First definition wins, which is the test's
own shadow (test object precedes the archives)" +
`add_link_options(-Wl,--allow-multiple-definition)`.
Urutan link tiap test (TERAMATI `link.txt` build-host):
test object, `collision_stubs.cpp.o`, `libgtarev.a`.

Jadi perbaikan yang benar adalah menjadikan stub
`ScanForEntitiesInRange` di ketiga test **kuat**: definisi
pertama (test object) menang atas definisi nyata yang
ditarik anchor dari arsip, tanpa error multiple-definition
karena flag di atas. Semua asersi wrapper yang ada tetap
berlaku persis, termasuk yang tidak bisa digantikan scan
nyata (lihat §Alternatif seed). Yang tetap weak dan tetap
menang (TERAMATI probe: `Ped.cpp.o`/`Entity.cpp.o` tidak
ikut ditarik, hanya `EntityScanner.cpp.o`):

- `CPed::IsAlive` weak stub di ketiga test (`W` di binary
  probe) — kontrol alive/dead tetap di tangan test.
- `CEntity::CleanUpOldReference`/`RegisterReference` weak
  stub di `test_vehicle_scanner` (`W` di binary probe) —
  urutan event cleanup/register tetap teramati.
- `FindPlayerPed` weak stub `collision_stubs.cpp` dan
  global `CWorld::ms_aRepeatSectors`/`ms_nCurrentScanCode`
  weak di sana memuaskan referensi `EntityScanner.cpp.o`;
  badan Scan nyata masuk binary tapi tidak pernah dipanggil
  (shadow kuat yang dipanggil; ctor base nyata juga masuk
  tapi anchor tidak pernah dipanggil dan scanner test tetap
  raw storage).

Satu penghapusan wajib menyertai anchor, sudah dicatat
kelas-e-vtable tapi kini terbukti mekanismenya: weak stub
vtable nol di `tests/collision_stubs.cpp` (object library,
selalu ter-link **sebelum** arsip) men-shadow `V _ZTV…`
asli di binary mana pun yang menarik TU pemilik. Probe
vtable (TERAMATI): dengan weak stub masih ada,
`_ZTV11CPedScanner[2]`/`_ZTV15CVehicleScanner[2]` bukan
`ScanForEntitiesInRange` (isi stub function, bukan vtable);
sesudah stub dihapus, slot [0]=0, [1]=typeinfo,
[2]=`ScanForEntitiesInRange` persis. Di ketiga test scanner
sendiri vptr tidak pernah dibaca, jadi penghapusan ini
bukan syarat lolosnya mereka — tapi tanpa penghapusan,
binary lain yang menstempel vptr dari `_ZTV…` lalu
dispatch (mis. jalur `PedIntelligence.cpp:559,563`) akan
melompat ke isi stub. Hal yang sama untuk weak stub nol
di `tests/test_bike.cpp:585-586` (probe: test_bike tanpa
kedua baris itu + anchor di arsip + collision_stubs
terpatch tetap "all checks passed"; referensinya ternyata
weak sehingga anchor tidak ikut ditarik ke binary itu).

Yang **tidak** diubah:

- Weak stub `ScanForEntitiesInRange` di
  `tests/collision_stubs.cpp:7580` (`stub_restore_w_entityscanner_0`)
  tetap: weak kalah dari definisi kuat mana pun (nyata atau
  shadow test), jadi tidak berbahaya, dan test lain mungkin
  bergantung padanya.
- `tests/test_ped_intelligence.cpp`: stub Scan-nya sudah
  kuat (makro `STUB`, baris 262) dan fake vtable scanner-nya
  kuat (baris 373-376, definisi pertama menang) — tidak
  terpengaruh anchor (INFERENSI dari urutan link + kekuatan
  simbol; wajib dibuktikan integrator lewat ctest penuh).
- `tests/test_object_potential_collision_scanner.cpp` weak
  stub Scan tetap: TU-nya mereferensi `_ZTV14CObjectScanner`
  secara weak (`ObjectPotentialCollisionScanner.cpp:33`),
  dan weak undefined tidak menarik member arsip (TERAMATI
  probe: weak ref saja → vtable tetap null), jadi anchor di
  `ObjectScanner.cpp.o` tidak masuk binary itu dan Scan
  nyata tidak ikut. Konsekuensi yang sama: di binary yang
  tidak menarik `ObjectScanner.cpp.o` karena alasan lain,
  vptr object scanner tetap distempel 0 seperti sekarang —
  perilaku identik, vptr tidak pernah dibaca balik
  (INFERENSI dari komentar TU itu, sama seperti kelas-e).
  Kalau integrator kelak mau vtable object selalu
  ter-resolve, melepas `__attribute__((weak))` di
  `ObjectPotentialCollisionScanner.cpp:33-36` akan menarik
  `ObjectScanner.cpp.o` dan saat itu weak stub Scan di
  test-nya harus ikut jadi kuat — di luar patch ini,
  BELUM TERBUKTI probe.

## Alternatif seed state nyata: ditolak, alasannya

Seed agar Scan nyata jalan aman itu bisa dirinci persis
dari `EntityScanner.cpp` (dan presedennya sudah ada di
`tests/test_entity_scanner.cpp`), tapi mengorbankan
cakupan wrapper yang justru jadi tujuan ketiga test ini:

- State yang harus di-seed per test: fake ped ≥0x560 byte
  (posisi `+0x8`, matrix `+0x18` null, scan code `+0x48`,
  intelligence `+0x538` menunjuk storage ≥0x180 dengan
  hearing/seeing range `+0x168/+0x16C`), timer scanner
  `m_iCount=0, m_iPeriod=16` dan **reset `m_iCount=0`
  sebelum tiap scan** (gate timer nyata: hanya old count 0
  yang scan; raw storage nol memberi period 0 sehingga scan
  kedua dan seterusnya selalu ter-gate), sektor `CWorld`
  kosong + `ms_nCurrentScanCode` (sudah disediakan weak
  global collision_stubs), `FindPlayerPed` null (weak stub
  collision_stubs), dan `m_entities`/`m_pClosestEntity`
  null sebelum scan (kalau tidak, `Clear()` nyata memanggil
  `CleanUpOldReference` nyata — atau weak stub yang kalah
  bila `Entity.cpp.o` ikut tertarik — pada fake entity).
- Yang hilang: (a) asersi argumen scan (type
  PED/VEHICLE/OBJECT_SCAN dan pointer ped yang diteruskan)
  tidak lagi teramati langsung — hanya bisa disimpulkan
  tidak langsung dari daftar sektor per tipe; (b) kasus
  quirk vehicle "scan mengisi closest lalu ditimpa kendaraan
  sendiri" dan "kendaraan dibersihkan di tengah scan"
  (`test_vehicle_scanner` dua kasus terakhir) mustahil
  diinjeksi lewat scan nyata; (c) urutan event
  alive/scan/cleanup/register runtuh jadi hasil akhir saja.
- Cakupan Scan nyata sendiri sudah dimiliki
  `test_entity_scanner.cpp` dengan seed lengkap (sektor,
  node, range, timer, scan code). Mengubah ketiga test
  wrapper jadi seed nyata menduplikasi itu dan membuang
  isolasi wrapper-nya. Stub kuat mempertahankan keduanya.

## Draft patch persis (belum diterapkan)

Urutan aman untuk integrator: terapkan semuanya dalam satu
batch (anchor tanpa stub kuat = segfault ketiga test;
stub kuat tanpa anchor = tidak berbahaya, shadow menang
seperti sekarang).

### Patch 1 — anchor `source/game/Peds/PedScanner.cpp` (akhir file)

Persis kelas-e-vtable Patch 4:

```cpp
// CPedScanner has no key function (no virtual override,
// implicit ctor/dtor), so its vtable is weak and only
// emitted where the class is instantiated -- and no TU
// instantiates it (opaque block inside CPedIntelligence,
// vptr stamped from an asm external). This never-called
// anchor forces the weak vtable emission here, matching
// the original weak _ZTV11CPedScanner (0x8330D0, 24 bytes,
// single inherited ScanForEntitiesInRange slot).
namespace {
__attribute__((used)) CPedScanner* EmitPedScannerVTable() {
    return new CPedScanner;
}
} // namespace
```

### Patch 2 — anchor `source/game/Peds/VehicleScanner.cpp` (akhir file)

Persis kelas-e-vtable Patch 3:

```cpp
// CVehicleScanner has no key function (no virtual override,
// implicit ctor/dtor), so its vtable is weak and only
// emitted where the class is instantiated -- and no TU
// instantiates it (it lives as an opaque block inside
// CPedIntelligence, vptr stamped from an asm external).
// This never-called anchor forces the weak vtable emission
// here, matching the original weak _ZTV15CVehicleScanner
// (0x8330B8, 24 bytes, single inherited
// ScanForEntitiesInRange slot).
namespace {
__attribute__((used)) CVehicleScanner*
EmitVehicleScannerVTable() {
    return new CVehicleScanner;
}
} // namespace
```

### Patch 3 — anchor `source/game/Peds/ObjectScanner.cpp` (akhir file)

Persis kelas-e-vtable Patch 6:

```cpp
// CObjectScanner has no key function (no virtual override,
// implicit ctor/dtor), so its vtable is weak and only
// emitted where the class is instantiated -- and no TU
// instantiates it. This never-called anchor forces the
// weak vtable emission here, matching the original weak
// _ZTV14CObjectScanner (0x832F70, 24 bytes, single
// inherited ScanForEntitiesInRange slot).
namespace {
__attribute__((used)) CObjectScanner*
EmitObjectScannerVTable() {
    return new CObjectScanner;
}
} // namespace
```

### Patch 4 — `tests/test_ped_scanner.cpp`: stub Scan jadi kuat

Header komentar (baris 1-5) dan stub (baris 30-40):

```diff
 // Host tests for CPedScanner (reversed, NOT verified on
-// device). Stubs for already-reversed symbols
-// (CEntityScanner::ScanForEntitiesInRange, CPed::IsAlive)
-// are weak (front, out-of-line) so the real definitions
-// win when linked. The scanner is raw zeroed storage, not
+// device). The CEntityScanner::ScanForEntitiesInRange stub
+// is a strong recording shadow (front, out-of-line): the
+// vtable anchor in PedScanner.cpp pulls EntityScanner.cpp.o
+// (base ctor/typeinfo) into this link, and the shadow must
+// win over the real body, which would deref the fake ped
+// (first definition wins, see CMakeLists). CPed::IsAlive
+// stays weak so the real definition wins when linked. The
+// scanner is raw zeroed storage, not
 // a constructed object: both methods are non-virtual and
```

```diff
-extern "C" __attribute__((weak)) void
+extern "C" void
 stub_ScanForEntitiesInRange(void*, int32, const void*)
     asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
-extern "C" __attribute__((weak)) void
+extern "C" void
 stub_ScanForEntitiesInRange(void* self, int32 type,
                            const void* ped) {
```

Juga sesuaikan label seksi baris 19
(`// ---- weak stubs: already-reversed symbols ----` →
`// ---- stubs: already-reversed symbols ----`).

### Patch 5 — `tests/test_vehicle_scanner.cpp`: stub Scan jadi kuat

Header komentar (baris 1-8) dan stub (baris 37-53):

```diff
 // Host tests for CVehicleScanner (reversed, NOT verified on
-// device). Stubs for already-reversed symbols (CPed::IsAlive,
-// CEntityScanner::ScanForEntitiesInRange, CEntity reference
-// methods) are weak, at the front and out-of-line, so the real
-// definitions win when linked into the full test suite. No
+// device). The CEntityScanner::ScanForEntitiesInRange stub is
+// a strong recording shadow, at the front and out-of-line:
+// the vtable anchor in VehicleScanner.cpp pulls
+// EntityScanner.cpp.o (base ctor/typeinfo) into this link,
+// and the shadow must win over the real body, which would
+// deref the fake ped's null intelligence (first definition
+// wins, see CMakeLists). CPed::IsAlive and the CEntity
+// reference methods stay weak so the real definitions win
+// when linked into the full test suite. No
 // libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
 // vptr is never asserted (the scanner is raw storage; neither
 // body reads the vptr in the original).
```

```diff
-extern "C" __attribute__((weak)) void
+extern "C" void
 stub_ScanForEntities(void*, int32, const void*)
     asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
-extern "C" __attribute__((weak)) void
+extern "C" void
 stub_ScanForEntities(void* self, int32 scanType, const void* ped) {
```

Label seksi baris 28 sama seperti Patch 4.

### Patch 6 — `tests/test_object_scanner.cpp`: stub Scan jadi kuat

Header komentar (baris 1-5) dan stub (baris 33-42):

```diff
 // Host tests for CObjectScanner (reversed, NOT verified on
-// device). Stubs for already-reversed symbols
-// (CEntityScanner::ScanForEntitiesInRange, CPed::IsAlive) are
-// weak (front, out-of-line) so real definitions win when
-// linked. The scanner is raw zeroed storage, not a
+// device). The CEntityScanner::ScanForEntitiesInRange stub
+// is a strong recording shadow (front, out-of-line): the
+// vtable anchor in ObjectScanner.cpp pulls
+// EntityScanner.cpp.o (base ctor/typeinfo) into this link,
+// and the shadow must win over the real body, which would
+// deref the fake ped's null intelligence (first definition
+// wins, see CMakeLists). CPed::IsAlive stays weak so the
+// real definition wins when linked. The scanner is raw
+// zeroed storage, not a
 // constructed object: both methods are non-virtual and never
```

```diff
-extern "C" __attribute__((weak)) void
+extern "C" void
 stub_ScanForEntitiesInRange(void*, int32, const void*)
     asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
-extern "C" __attribute__((weak)) void
+extern "C" void
 stub_ScanForEntitiesInRange(void* self, int32 scanType,
                             const void* ped) {
```

Label seksi baris 32 sama seperti Patch 4.

### Patch 7 — `tests/collision_stubs.cpp`: hapus weak stub vtable scanner

Baris 5521-5528 saat ini:

```diff
 // Weak externals for stub_pchat2_ batch (transitive archive pulls via
 // CTaskComplexPartnerChat test; not yet reversed).
-// Ped/Vehicle scanner vtable anchors reverted (batch11): the real
-// vtable pulls CEntityScanner::ScanForEntitiesInRange, which
-// crashes the scanner host tests' fake ped; weak stubs stay.
-extern "C" __attribute__((weak)) void* stub_pchat2__117(void*,void*,void*,void*,void*,void*) asm("_ZTV11CPedScanner");
-extern "C" __attribute__((weak)) void* stub_pchat2__117(void*,void*,void*,void*,void*,void*) { return nullptr; }
-extern "C" __attribute__((weak)) void* stub_pchat2__153(void*,void*,void*,void*,void*,void*) asm("_ZTV15CVehicleScanner");
-extern "C" __attribute__((weak)) void* stub_pchat2__153(void*,void*,void*,void*,void*,void*) { return nullptr; }
+// Ped/Vehicle scanner vtables are defined by the anchors in
+// PedScanner.cpp/VehicleScanner.cpp; no weak stub here, it
+// would shadow the real vtable (this object links before
+// the archive).
```

### Patch 8 — `tests/test_bike.cpp`: hapus weak stub vtable scanner

Baris 585-586:

```diff
-WEAK alignas(16) char vtable_stub_x13[4096] asm("_ZTV11CPedScanner");
-WEAK alignas(16) char vtable_stub_x21[4096] asm("_ZTV15CVehicleScanner");
```

## Verifikasi probe (TERAMATI, `/tmp/scanner-anchor-probe`)

Metode: salinan TU pemilik + anchor persis Patch 1-3
dikompilasi flag repo (`-O3 -DNDEBUG -std=gnu++17 -Wall
-Wno-invalid-offsetof -Isource`, g++ 13.3 host), di-link
urutan CMake (test object, collision_stubs object, TU
ber-anchor, `build-host/libgtarev.a`,
`-Wl,--allow-multiple-definition`). Tree tidak disentuh.

- Reproduksi: anchor + ketiga test apa adanya → ketiganya
  segfault exit 139. `nm` binary reproduksi: Scan nyata
  `T` dari `EntityScanner.cpp.o` yang menang atas weak stub.
- Perbaikan: anchor + stub Scan kuat (Patch 4-6 tanpa
  perubahan komentar) → `test_ped_scanner`,
  `test_vehicle_scanner`, `test_object_scanner` semuanya
  "all checks passed" exit 0, baik dengan collision_stubs
  terpatch (Patch 7) maupun apa adanya. Map file: satu-
  satunya member arsip yang ditarik `EntityScanner.cpp.o`;
  `IsAlive`/`CleanUpOldReference`/`RegisterReference`
  tetap `W` (stub test), Scan `T` di alamat test object
  (shadow), `V _ZTV11CPedScanner`/`_ZTV15CVehicleScanner`/
  `_ZTV14CObjectScanner` hadir di binary masing-masing.
- Shadow vtable: probe vtable dengan weak stub
  collision_stubs masih ada → slot [2] kedua vtable bukan
  Scan (men-shadow); sesudah Patch 7 → [0]=0,
  [1]=typeinfo, [2]=`ScanForEntitiesInRange`. Referensi
  kuat `_ZTV…` saja menarik TU ber-anchor dari arsip dan
  slot-nya benar; referensi weak saja (pola
  ObjectPotentialCollisionScanner) tidak menarik apa pun,
  vtable tetap null.
- `test_bike` tanpa baris 585-586 + collision_stubs
  terpatch + anchor di arsip → "all checks passed" exit 0.

Belum dilakukan (wajib integrator): menerapkan patch,
build host penuh + ctest penuh (1313 test; terutama
`test_ped_intelligence`, `test_object_potential_collision_scanner`,
`test_entity_scanner`, `test_bike` dan test lain yang
menarik TU scanner/PedIntelligence secara transitif —
probe hanya membuktikan 4 binary di atas),
`nm --defined-only build-host/libgtarev.a` memastikan
`V _ZTV11CPedScanner`/`_ZTV15CVehicleScanner`/
`_ZTV14CObjectScanner` dan 0 `U` tersisa untuk ketiganya
di arsip, kompilasi arm64 ketiga TU berubah (kelas-e sudah
memprobe emisi anchor arm64 `-fno-rtti`; ulangi pada file
hasil patch). Perilaku perangkat BELUM TERBUKTI (ADB
offline); patch ini tidak menaikkan verified dan tidak
mengubah ledger.
