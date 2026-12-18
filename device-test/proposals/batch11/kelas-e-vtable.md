# Kelas E vtable (5): sebab tak terdefinisi + draft patch

HEAD `ca90ee9`, 2026-12-19. Host saja, ADB offline, tidak ada
edit `source/`/ledger/docs, tidak ada commit/push. Hijau host
BUKAN verified; pekerjaan ini tidak menaikkan verified.
Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

Lanjutan `batch10/asm-label-audit2.md` kelas E (14; 5 vtable):
`_ZTV10SaveScreen`, `_ZTV12DeleteScreen`,
`_ZTV15CVehicleScanner`, `_ZTV11CPedScanner`,
`_ZTV23CAEPedWeaponAudioEntity`.

## Peringatan sumber lib (TERAMATI)

Lib yang ditugaskan,
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`,
SHA-256-nya `ab39a4ce…355`, **bukan** target terkunci
`12527bfd…f11` (`docs/TARGET.md`). Semua alamat/slot di bawah
dibaca dari lib `ab39a4ce` itu. Untuk kelima vtable ini alamat
dan isi slotnya cocok persis dengan yang sudah dicatat header
source dari build terkunci (mis. `_ZTV23CAEPedWeaponAudioEntity`
0x8322B8, `_ZTV15CVehicleScanner` 0x8330B8,
`_ZTV11CPedScanner` 0x8330D0) dan alamat fungsi slotnya cocok
ledger (mis. `CAEWeaponAudioEntity::UpdateParameters`
0x497534, `CEntityScanner::ScanForEntitiesInRange` 0x5B5DD4,
`SaveScreen` D0 0x366F14, `DeleteScreen` D0 0x366810), jadi
bukti slot di bawah konsisten dengan build terkunci; tetapi
secara formal ia TERAMATI di `ab39a4ce`, dan kesamaan penuh
kedua build di luar simbol-simbol ini BELUM TERBUKTI.

## Koreksi atas audit2: CObjectScanner (TERAMATI)

Audit2 menulis `_ZTV14CObjectScanner` "kini terdefinisi weak
(`w`) di arsip host". Itu keliru: `w` di sini adalah weak
**undefined**. `readelf` pada
`ObjectPotentialCollisionScanner.cpp.o` dari
`build-host/libgtarev.a`: `_ZTV14CObjectScanner` dan
`_ZTV14CEntityScanner` keduanya `WEAK … UND` (deklarasi
`__attribute__((weak))` di
`source/game/Peds/ObjectPotentialCollisionScanner.cpp:33-36`,
sengaja: vptr ditulis ke scanner stack tapi tidak pernah
dibaca balik). `nm --defined-only build-host/libgtarev.a`
tidak memuat satu pun dari 6 vtable scanner/screen/audio ini.
Jadi secara definisi kelas E vtable sebenarnya **6**, bukan 5;
`CObjectScanner` pola dan perbaikannya identik dengan dua
scanner lain (draft opsional di §Patch 6). Ia tidak muncul di
daftar tidak-match audit2 hanya karena referensinya weak,
bukan karena terdefinisi.

## Sebab bersama (TERAMATI + INFERENSI aturan Itanium)

Kelima class **tidak punya key function**: tidak ada virtual
function non-inline pertama milik sendiri yang didefinisikan
out-of-line, karena kelimanya tidak meng-override virtual apa
pun dan ctor/dtor-nya inline/implisit. Menurut aturan emisi
Itanium, vtable class tanpa key function adalah weak/COMDAT
dan hanya di-emit di TU yang **menginstansiasi** class-nya
(konstruktor dipakai). Di source kita tidak ada TU yang
menginstansiasi kelimanya dengan class aslinya:

- TU pemilik (`SaveScreen.cpp`, `DeleteScreen.cpp`,
  `VehicleScanner.cpp`, `PedScanner.cpp`,
  `AEPedWeaponAudioEntity.cpp`) hanya mendefinisikan member
  non-virtual (atau member nested selection); tidak pernah
  `new`/mendeklarasikan objek class-nya (TERAMATI grep +
  `nm` arsip: 0 definisi kelima vtable).
- TU pemakai membangun objek secara raw/opaque dan menstempel
  vptr dari extern asm berlabel vtable itu sendiri, sehingga
  referensinya `U` dan tidak ada yang meng-emit definisinya:
  `MobileMenu.cpp:129,853` (SaveScreen),
  `StartGameScreen.cpp:83,174` (DeleteScreen),
  `PedIntelligence.cpp:204-205,559,563` (kedua scanner,
  member opaque 0x98), `Ped.cpp:610,964`
  (CAEPedWeaponAudioEntity, member opaque di CPed).
  Di arsip host persis 1 `U` per vtable, dari TU pemakai itu
  (TERAMATI `nm -A`).
- Di lib asli kelima vtable ada sebagai `OBJECT WEAK`
  (TERAMATI dynsym `ab39a4ce`): SaveScreen 0x826880/184 B,
  DeleteScreen 0x8266B8/184 B, CVehicleScanner
  0x8330B8/24 B, CPedScanner 0x8330D0/24 B,
  CAEPedWeaponAudioEntity 0x8322B8/24 B (CObjectScanner
  0x832F70/24 B). Weak di asli konsisten dengan "tanpa key
  function, di-emit di TU penginstansiasi" (INFERENSI):
  di asli MobileMenu.cpp/PedIntelligence.cpp/Ped.cpp
  menginstansiasi class aslinya; di source kita TU-TU itu
  masih memakai stand-in raw, jadi emisi weak-nya hilang.
  Bukan deklarasi saja yang salah, bukan key function yang
  hilang dari ledger: memang tidak ada key function untuk
  direverse. Ctor/dtor kelimanya juga tidak punya simbol
  C1/C2/D1/D2 di lib asli (TERAMATI dynsym; hanya D0 weak
  SaveScreen/DeleteScreen), konsisten ctor/dtor inline/
  implisit di header kita.

Jadi definisi yang benar **bisa** ditulis dari bukti yang
ada, tanpa reverse baru: paksa emisi weak vtable di TU
pemilik dengan menginstansiasi class-nya di anchor
`__attribute__((used))` yang tidak pernah dipanggil. Isi
slot hasil emisi compiler dari header kita sudah saya
bandingkan slot-per-slot dengan relokasi lib asli (probe
`/tmp`, host g++ `-O2` dan arm64 clang NDK 26.2.11394342
`-O2 -fno-rtti`; TERAMATI):

| Vtable | Slot asli (relokasi) | Emisi header kita | Selisih |
|---|---|---|---|
| CVehicleScanner | [0]=0 [1]=0 [2]=`CEntityScanner::ScanForEntitiesInRange` | sama | hanya [1] RTTI (host) |
| CPedScanner | idem | sama | hanya [1] RTTI (host) |
| CAEPedWeaponAudioEntity | [2]=`CAEWeaponAudioEntity::UpdateParameters` | sama | hanya [1] RTTI (host) |
| SaveScreen | 21 slot: D1=`SelectScreen` D2, D0=`SaveScreen` D0, lalu Update/Render/GainedFocus/…/IsScrolling (daftar penuh di lampiran) | urutan+target sama persis | [1] RTTI; slot D1 = D1 implisit kita (gcc) / `SaveSelectScreen` D2 (clang), bukan `SelectScreen` D2 |
| DeleteScreen | idem SaveScreen kecuali D0=`DeleteScreen` D0 | idem | idem |

Catatan selisih:

- **RTTI**: lib asli slot [1]=0 dan tidak ada `_ZTI`/`_ZTS`
  kelima class (TERAMATI; asli `-fno-rtti`). Host build kita
  tidak memakai `-fno-rtti` (725 `_ZTI` terdefinisi di
  arsip), jadi emisi host mengisi [1]=`_ZTI…` — divergensi
  repo-wide yang sudah ada untuk 682 vtable lain, bukan
  khusus patch ini. Probe arm64 dengan `-fno-rtti` meng-emit
  `V _ZTV…` tanpa `_ZTI` (TERAMATI).
- **Slot D1 Save/Delete**: asli menunjuk `SelectScreen` D2
  langsung karena `SaveSelectScreen`/`CharSelectScreen`
  dtor-nya implisit di asli; header kita mendeklarasikan
  dtor perantara itu (`LoadScreen.h:89` dkk), jadi D1 kita
  melewati rantai perantara. Ini trade-off lama yang sudah
  didokumentasikan `SaveScreen.h`/`DeleteScreen.h`/
  `SaveScreenDtor.h`, bukan regresi patch ini; D0 kuat
  asm-labelled yang sudah ada (`SaveScreenDtor.cpp`,
  `DeleteScreen.cpp` ekor) tetap menang atas D0 weak
  implisit yang ikut ter-emit anchor. Apakah rantai
  perantara itu berperilaku identik di perangkat BELUM
  TERBUKTI (ADB offline); badan dtor perantaranya ada dan
  terdefinisi di arsip (TERAMATI `T …D1/D2`).
- Scanner/audio: anchor tidak meng-emit simbol ctor/dtor
  tambahan apa pun (TERAMATI `nm` probe host+arm64), persis
  set simbol asli.

Alternatif yang lebih bersih jangka panjang — TU pemakai
menginstansiasi class asli (dedupe stand-in MobileMenu/
StartGameScreen/PedIntelligence/Ped) — akan meng-emit vtable
ini secara alami dan menghapus extern asm-nya, tapi itu
pekerjaan integrasi file bersama yang besar; anchor di TU
pemilik adalah perbaikan minimal yang menutup link penuh
tanpa menyentuh TU pemakai. Anchor tidak boleh dipanggil
(ctor Save/Delete membaca `GameToSKip` dan mengalokasi
selection); `used` hanya menahan emisi.

## Per class

### 1. `_ZTV10SaveScreen` — SaveScreen (`source/game/HUD/SaveScreen.h`)

- Class: `SaveScreen : public SaveSelectScreen`, size 0x68,
  ctor inline di header, dtor implisit, tanpa override
  sendiri (nested `SaveScreenSelection::HandleInput` adalah
  class lain; vtable-nya terpisah dan sudah ter-emit lewat
  key function HandleInput di `SaveScreen.cpp`).
- Sebab tak terdefinisi: tanpa key function + tidak ada TU
  yang `new SaveScreen`; `MobileMenu.cpp:853` menstempel
  `vtblSaveScreen + 0x10` ke memori raw. `SaveScreen.cpp`
  hanya mendefinisikan member nested selection (TERAMATI).
- Bukti asli: vtable weak 184 B @0x826880, 21 slot (lampiran);
  D0 weak 0x366F14 satu-satunya simbol ctor/dtor (TERAMATI
  dynsym `ab39a4ce`, cocok ledger/header build terkunci).
- Perbaikan: anchor di `SaveScreen.cpp` (Patch 1). Emisi
  probe: `V _ZTV10SaveScreen` + weak D0/D1/D2 (gcc host) /
  weak D0 saja (clang arm64, D1 slot=`SaveSelectScreen` D2).

### 2. `_ZTV12DeleteScreen` — DeleteScreen (`source/game/HUD/DeleteScreen.h`)

- Class: `DeleteScreen : public SaveSelectScreen`, size
  0x60, ctor inline, dtor implisit, tanpa override sendiri.
  Header-nya sendiri sudah mencatat: "DeleteScreen has no
  out-of-line member of its own, so our TU does not emit
  its vtable" (TERAMATI teks header).
- Sebab: idem SaveScreen; `StartGameScreen.cpp:174`
  menstempel vptr raw. D0 sudah didefinisikan asm-labelled
  di ekor `DeleteScreen.cpp`, tapi itu tidak meng-emit
  vtable (bukan key function C++).
- Bukti asli: weak 184 B @0x8266B8, slot = SaveScreen
  kecuali D0 0x366810 (TERAMATI).
- Perbaikan: anchor di `DeleteScreen.cpp` (Patch 2).

### 3. `_ZTV15CVehicleScanner` — CVehicleScanner (`source/game/Peds/VehicleScanner.h`)

- Class: `CVehicleScanner : public CEntityScanner`, size
  0x98, tanpa member/override sendiri; dua member
  non-virtual di `VehicleScanner.cpp`. Satu-satunya virtual
  adalah warisan `CEntityScanner::ScanForEntitiesInRange`
  (key function-nya milik base; vtable base `V` terdefinisi
  di arsip, TERAMATI).
- Sebab: tanpa key function + tidak pernah diinstansiasi;
  hidup sebagai blok opaque 0x98 di CPedIntelligence,
  vptr distempel `PedIntelligence.cpp:559`.
- Bukti asli: weak 24 B @0x8330B8, slot tunggal warisan
  (TERAMATI relokasi). `ms_fRadius` deklarasi-saja di
  header tidak berkaitan (tidak ada simbolnya di asli).
- Perbaikan: anchor di `VehicleScanner.cpp` (Patch 3).
  Emisi persis, tanpa simbol tambahan.

### 4. `_ZTV11CPedScanner` — CPedScanner (`source/game/Peds/PedScanner.h`)

- Idem CVehicleScanner: size 0x98, tanpa override, member
  non-virtual di `PedScanner.cpp`, opaque di
  CPedIntelligence, vptr distempel
  `PedIntelligence.cpp:563`.
- Bukti asli: weak 24 B @0x8330D0, slot tunggal warisan
  (TERAMATI).
- Perbaikan: anchor di `PedScanner.cpp` (Patch 4).

### 5. `_ZTV23CAEPedWeaponAudioEntity` — CAEPedWeaponAudioEntity (`source/game/Audio/AEPedWeaponAudioEntity.h`)

- Class: `: public CAEWeaponAudioEntity`, size 0xC8, ctor
  inline, dtor `= default`, tanpa override
  `UpdateParameters` (slot warisan; vtable base
  `_ZTV20CAEWeaponAudioEntity` `V` terdefinisi, TERAMATI).
  Empat member non-virtual di `.cpp`-nya.
- Sebab: tanpa key function + tidak pernah diinstansiasi
  dengan class asli; embedded opaque di CPed, vptr
  distempel `Ped.cpp:964`.
- Bukti asli: weak 24 B @0x8322B8, slot
  `CAEWeaponAudioEntity::UpdateParameters` 0x497534
  (TERAMATI, cocok ledger verified).
- Perbaikan: anchor di `AEPedWeaponAudioEntity.cpp`
  (Patch 5). Emisi persis, tanpa simbol tambahan.

## Draft patch persis (belum diterapkan)

Tambahkan di akhir TU pemilik masing-masing. Komentar
disamakan gaya repo; anchor tidak pernah dipanggil.

### Patch 1 — `source/game/HUD/SaveScreen.cpp` (akhir file)

```cpp
// SaveScreen has no key function (no own virtual override,
// inline ctor, implicit dtor), so its vtable is weak and
// only emitted where the class is instantiated -- and no TU
// instantiates it (MobileMenu raw-builds it and stamps the
// vptr from an asm external). This never-called anchor
// forces the weak vtable emission here, in the owning TU,
// matching the original weak _ZTV10SaveScreen (0x826880,
// 184 bytes). Slot order/targets match the original
// relocations except the D1 slot (our declared intermediate
// destructors, see SaveScreen.h) and the host RTTI slot.
namespace {
__attribute__((used)) SaveScreen* EmitSaveScreenVTable() {
    return new SaveScreen;
}
} // namespace
```

### Patch 2 — `source/game/HUD/DeleteScreen.cpp` (akhir file)

```cpp
// DeleteScreen has no key function (no own virtual
// override, inline ctor, implicit dtor), so its vtable is
// weak and only emitted where the class is instantiated --
// and no TU instantiates it (StartGameScreen raw-builds it
// and stamps the vptr from an asm external). This
// never-called anchor forces the weak vtable emission here,
// in the owning TU, matching the original weak
// _ZTV12DeleteScreen (0x8266B8, 184 bytes). Slot
// order/targets match the original relocations except the
// D1 slot (declared intermediate destructors, see
// DeleteScreen.h) and the host RTTI slot; the strong
// asm-labelled D0 above still wins over the implicit weak
// D0 this emits.
namespace {
__attribute__((used)) DeleteScreen* EmitDeleteScreenVTable() {
    return new DeleteScreen;
}
} // namespace
```

### Patch 3 — `source/game/Peds/VehicleScanner.cpp` (akhir file)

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

### Patch 4 — `source/game/Peds/PedScanner.cpp` (akhir file)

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

### Patch 5 — `source/game/Audio/AEPedWeaponAudioEntity.cpp` (akhir file)

```cpp
// CAEPedWeaponAudioEntity has no key function (no
// UpdateParameters override, inline ctor, defaulted dtor),
// so its vtable is weak and only emitted where the class
// is instantiated -- and no TU instantiates it (embedded
// opaque in CPed, vptr stamped from an asm external). This
// never-called anchor forces the weak vtable emission
// here, matching the original weak
// _ZTV23CAEPedWeaponAudioEntity (0x8322B8, 24 bytes, single
// inherited CAEWeaponAudioEntity::UpdateParameters slot).
namespace {
__attribute__((used)) CAEPedWeaponAudioEntity*
EmitPedWeaponAudioVTable() {
    return new CAEPedWeaponAudioEntity;
}
} // namespace
```

### Patch 6 (opsional, di luar 5) — `source/game/Peds/ObjectScanner.cpp`

Pola sama; menutup koreksi CObjectScanner di atas.
Sesudahnya weak reference di
`ObjectPotentialCollisionScanner.cpp:33` ter-resolve ke
vtable asli alih-alih 0 (vptr ditulis, tidak pernah dibaca
balik, jadi perilaku identik — INFERENSI dari komentar TU
itu).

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

## Stub test yang harus dibersihkan integrator (TERAMATI)

Begitu vtable asli `V` masuk arsip, stub test berlabel sama
menjadi berbahaya (audit2 membuktikan segfault dari stub
weak nol yang men-shadow vtable asli `V`):

- Weak stub nol — **hapus**: `tests/test_bike.cpp:603`
  (`_ZTV11CPedScanner`), `:610` (`_ZTV15CVehicleScanner`),
  `:627` (`_ZTV23CAEPedWeaponAudioEntity`);
  `tests/collision_stubs.cpp:5718,5720,5722` (ketiganya),
  `:7507` (`_ZTV10SaveScreen`), `:7685`
  (`_ZTV12DeleteScreen`).
- Strong fake array — menang atas weak asli, test tetap
  memakai fake-nya; boleh dipertahankan tapi sadari test
  itu tidak menguji vtable asli: `tests/test_ped_intelligence.cpp:373-376`
  (kedua scanner), `tests/test_mobile_menu.cpp:68`
  (SaveScreen), `tests/test_start_game_screen.cpp:122`
  (DeleteScreen), `tests/test_ped.cpp:452` (STUBO
  CAEPedWeaponAudioEntity; cek kekuatan stub-nya saat
  integrasi).

## Verifikasi draft (TERAMATI, probe di /tmp)

- Anchor persis seperti draft (SaveScreen, kedua scanner,
  CAEPedWeaponAudioEntity) dikompilasi host g++ `-O2
  -std=gnu++17 -Isource` dan arm64
  `aarch64-linux-android26-clang++ -O2 -std=gnu++17
  -fno-rtti -Isource`: keduanya meng-emit `V _ZTV…` untuk
  tiap class; scanner/audio tanpa simbol ctor/dtor
  tambahan; SaveScreen + weak D0 (clang) / weak D0+D1+D2
  (gcc). DeleteScreen probe instansiasi setara (anchor-nya
  tidak dikompilasi terpisah; bentuknya identik SaveScreen
  — INFERENSI emisi sama, wajib dibuktikan integrator saat
  menerapkan).
- Relokasi vtable probe dibandingkan slot-per-slot dengan
  relokasi lib asli: hasil di tabel §Sebab bersama.
- Belum dilakukan (di luar cakupan/tidak boleh edit
  source): menerapkan patch, build host penuh, ctest,
  cek stub-shadow di test yang menarik TU pemilik.
  Integrator wajib: build + ctest penuh sesudah hapus weak
  stub di atas, `nm --defined-only` memastikan 5 (6 dengan
  Patch 6) `V _ZTV…` dan 0 `U` tersisa di arsip, kompilasi
  arm64 5 TU berubah.
- Perilaku perangkat BELUM TERBUKTI (ADB offline); patch
  ini tidak menaikkan verified dan tidak mengubah ledger.

## Lampiran: slot SaveScreen/DeleteScreen asli (TERAMATI relokasi)

[0]=0 (offset-to-top), [1]=0 (RTTI kosong), lalu:
`SelectScreen` D2 0x366B5C; D0 SaveScreen 0x366F14 /
DeleteScreen 0x366810; `CharSelectScreen::Update(float)`
0x35B510; `SaveSelectScreen::Render(int)` 0x366270;
`MenuScreen::GainedFocus` 0x357E0C;
`MenuScreen::SetPreviousScreen` 0x357E10;
`MenuScreen::IsFlowScreen` 0x357E14;
`MenuScreen::IsPauseScreen` 0x357E1C;
`SaveSelectScreen::IsSaveLoadDeleteScreen` 0x366274;
`MenuScreen::OnBack` 0x355AFC; `MenuScreen::DrawBack(bool)`
0x3539BC; `MenuScreen::IsFlow` 0x357E2C;
`CharSelectScreen::GetMenuLeft` 0x35B8E8;
`SelectScreen::GetMenuRight` 0x35B8F4;
`SelectScreen::LoopSelections` 0x35B94C;
`SelectScreen::GetScrollY` 0x35B954;
`SelectScreen::GetStartY` 0x35B95C;
`SelectScreen::GetYSize(int)` 0x35B968;
`SelectScreen::GetEndY` 0x35B9C8;
`SelectScreen::GetScissorRect` 0x35B9D4;
`SelectScreen::IsScrolling` 0x35B9E8.
Emisi header kita: urutan dan target sama persis kecuali
slot D1 dan [1] seperti dicatat di atas (TERAMATI probe).
