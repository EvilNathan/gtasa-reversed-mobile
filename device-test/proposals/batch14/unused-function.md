# Triase `-Wunused-function` di `source/` — HEAD `16b9313`

Tanggal: 2026-12-19 ±04:16–04:35 WIB. Host saja, ADB mati, tidak
ada file bersama/`source/` diubah, tidak ada commit/push, verified
tidak naik (tetap 12.636/18.265). Integrator yang memutuskan aksi.

## Kesimpulan utama (TERAMATI)

**Tidak ada satu pun fungsi mati.** Dari 252 baris warning, nol
berbentuk `defined but not used`; semuanya
`declared 'static' but never defined` — yaitu *deklarasi* ber-linkage
internal yang definisinya memang tidak ada di TU yang sedang
dikompilasi, walaupun deklarasi itu dipakai (call site ada) atau
definisinya ada di TU rumahnya. Menghapus deklarasi mana pun akan
mematahkan kompilasi/link atau menghilangkan signature yang sengaja
dipin. Yang bisa diperbaiki adalah *penempatan* deklarasi, bukan
isinya.

| Kelas | Arti | Deklarasi unik | Baris warning |
|---|---|---:|---:|
| (a) | Dead code aman hapus | **0** | 0 |
| (b) | Fungsi reversed belum terdaftar/terpakai (potensi bug kelengkapan) | **0** | 0 |
| (c1) | Deklarasi `static` file-static asli di header RenderWare; definisi + registrasi/pemakaian di satu TU rumah | 39 | 187 |
| (c2) | Deklarasi asm-label referensi eksternal di anonymous namespace; semua punya call site, label match ledger | 65 | 65 |
| | Total | **104** | **252** |

Angka batch10 (`wall-host.md`, HEAD `2ad80d5`) adalah 254 baris /
120 lokasi; hitung ulang di HEAD ini: 252 baris / 104 deklarasi
unik sesudah normalisasi path (`Peds/../Renderer/RwClump.h` dan
`Renderer/RwClump.h` adalah file yang sama; tanpa normalisasi 118
lokasi). Selisih −2 baris terhadap batch10 tidak ditelusuri ke
commit tertentu di triase ini.

## Metode

Sapuan `-fsyntax-only` atas seluruh TU target `gtarev` (1.321 file
dari `CMakeLists.txt` + `source/hook/TargetHost.cpp` = 1.322 TU),
paralel 4, semua exit 0:

```sh
g++ -std=gnu++17 -O1 -DNDEBUG -I source -fsyntax-only \
    -Wunused-function -Wno-invalid-offsetof <file.cpp>
# 252 baris [-Wunused-function], 0 error, 0 'defined but not used'
```

Catatan metode: batch10 memakai build penuh `-O3`; kelas warning
ini murni front-end (deklarasi vs definisi per TU), jadi `-O1
-fsyntax-only` menghasilkan kelas yang sama. `tests/` tidak disapu
(di luar cakupan tugas); deklarasi header yang sama juga memicu
warning di TU test yang meng-include-nya, jumlahnya tidak dihitung
di sini. Bukti pendukung: pencarian kemunculan nama di
`source/`+`tests/`, `ledger/functions-arm64.csv`, dan `nm` atas
`build-host/libgtarev.a` (arsip dibangun ±3 menit sebelum commit
HEAD; hanya koroborasi keberadaan simbol, bukan bukti utama).

## Kenapa warning muncul padahal dipakai

GCC (13.3.0 di VM ini) memberi `-Wunused-function` untuk deklarasi
ber-linkage internal yang tidak pernah *didefinisikan* di TU
tersebut — pemakaian (call site) tidak membungkamnya. Dua pola di
repo ini yang kena:

1. **Header `static` (c1):** fungsi file-static asli (callback
   plugin RenderWare, sync function, helper rekursi) dideklarasikan
   `static` di header "so the callback signatures are pinned"
   (komentar eksplisit di `RpSkin.h:247`, `SkinMBR.h:121`,
   `RwMatrix.h:93`), didefinisikan `static` di satu `.cpp` rumah.
   Di TU rumah tidak ada warning (terdefinisi + terpakai); setiap
   TU lain yang meng-include header kena satu warning per deklarasi.
   Itulah sebabnya 39 deklarasi menjadi 187 baris.
2. **Anonymous namespace + asm label (c2):** referensi ke fungsi
   asli/TU lain dinyatakan sebagai deklarasi berlabel
   `asm("_ZN...")` di dalam `namespace { ... }` di 3 file.
   Anonymous namespace memberi internal linkage, jadi GCC
   memperlakukannya seperti `static` tak terdefinisi — walaupun
   call site-nya ada di file yang sama dan labelnya terikat ke
   simbol asli. Pola dominan repo (makro `EXT`, ±15 ribu deklarasi
   asm-label menurut audit batch10) menyatakan deklarasi yang sama
   sebagai `extern` di namespace scope dan tidak kena warning;
   3 file ini adalah anomalinya.

Yang **tidak** membungkam warning ini (diuji di TU contoh,
GCC 13.3.0): menambah `extern` di dalam anonymous namespace,
`[[maybe_unused]]`, dan `__attribute__((used))` — ketiganya tetap
warning untuk bentuk `declared 'static' but never defined`. Yang
bekerja: deklarasi `extern` di namespace scope, deklarasi sebagai
`static` member struct pembungkus, memindahkan deklarasi header ke
TU rumah, atau `#pragma GCC diagnostic ignored
"-Wunused-function"`.

## Bukti per kelompok

### (c1) Header — 39 deklarasi, semua terdefinisi + terpakai

Setiap deklarasi: alamat di komentar match baris ledger berstatus
`reversed` (39/39), definisi `static` ada di tepat satu TU rumah,
dan di TU rumah itu namanya dipakai (registrasi callback plugin,
penugasan sync function, atau call langsung) — rincian per fungsi
di tabel bawah. Di luar TU rumah, tidak ada referensi kode ke
nama-nama ini di `source/` maupun `tests/`; satu-satunya kemunculan
lain adalah 3 komentar test (`test_rp_skin.cpp:372`,
`test_rw_matrix.cpp:215`, `test_skin_mbr.cpp:575,606`). Jadi tidak
ada fungsi reversed yang belum terdaftar (kelas b kosong): callback
sudah terdaftar di tabel plugin masing-masing, mis.
`RpSkin.cpp:226-240`, `RwClump.cpp:527-581`, `SkinMBR.cpp:288-292`.

TU peng-include yang kena warning per header (TERAMATI dari sapuan):

- `RpSkin.h` ×6: `MiscEmuFree`, `NativePipe`, `RpSkinSplit`,
  `SkinMBR`, `SkinMBRMatFx`, `X86MatBl` (semua `Renderer/`)
- `RwClump.h` ×6: `Peds/PedFightFree`, `Renderer/ClumpLoadFree`,
  `Renderer/NodeOpenGLAtomicAllInOne`, `Renderer/PipelinePluginFree`,
  `Renderer/RwAsync`, `Renderer/RwBinFrame`
- `RwFrame.h` ×3: `Peds/PedFightFree`, `Renderer/NodeNamePluginFree`,
  `Renderer/RwCamFree2`
- `RwMatrix.h` ×2: `Renderer/BaUtilGl`, `Renderer/RwBinMatrix`
- `RpLight.h` ×1: `Renderer/OpenGLLights`
- `SkinMBR.h` ×1: `Renderer/SkinMBRMatFx`
- `RwBinFrame.h` ×1: `Renderer/ClumpLoadFree`

### (c2) Anonymous namespace — 65 deklarasi, semua hidup

Setiap deklarasi punya minimal satu pemakaian nyata di file yang
sama (kemunculan nama ≥2 termasuk deklarasi; tidak ada yang hanya
muncul di komentar). Label asm: 63/65 match persis mangled ledger
(46 `verified` + 17 `reversed`); dua sisanya terjelaskan —
`EventKnockOffBikeCtor` labelnya
`_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb`
match ledger `verified` 0x448640 (ekstraksi otomatis awal
melewatkannya karena deklarasi 6 baris), dan
`EventVehicleDamageCtor` memakai alias C1
`_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType`
dari entri ledger C2 `verified` 0x44AD3C. Total efektif 48
`verified` + 17 `reversed`. Semua 65 label juga terdefinisi di
`libgtarev.a` (`nm --defined-only`) sekaligus muncul sebagai
undefined di TU pemanggilnya — referensi hidup, bukan sisa mati.
Tidak ada label salah-mangling baru di kelompok ini (bandingkan
kelas B audit asm-label batch10; kelompok ini bersih).

## Daftar per file

### C1 — Deklarasi `static` file-static asli di header (39 deklarasi, 187 baris warning)

#### `source/game/Renderer/RpLight.h` — 2 deklarasi, 2 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 151 | `LightSync` | 0x2BE26C reversed | ×1 | `RpLight.cpp:336` def; pakai baris 114 |
| 155 | `LightTidyDestroyLight` | 0x2BE2F0 reversed | ×1 | `RpLight.cpp:350` def; pakai baris 343 |

#### `source/game/Renderer/RpSkin.h` — 17 deklarasi, 102 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 249 | `SkinOpen` | 0x25D4F0 reversed | ×6 | `RpSkin.cpp:244` def; pakai baris 226 |
| 251 | `SkinClose` | 0x25D5C0 reversed | ×6 | `RpSkin.cpp:271` def; pakai baris 226 |
| 253 | `SkinAtomicConstructor` | 0x25D624 reversed | ×6 | `RpSkin.cpp:285` def; pakai baris 228 |
| 255 | `SkinAtomicDestructor` | 0x25D638 reversed | ×6 | `RpSkin.cpp:291` def; pakai baris 228 |
| 257 | `SkinAtomicCopy` | 0x25D654 reversed | ×6 | `RpSkin.cpp:299` def; pakai baris 229 |
| 259 | `SkinAtomicRead` | 0x25D66C reversed | ×6 | `RpSkin.cpp:307` def; pakai baris 230 |
| 263 | `SkinAtomicWrite` | 0x25D8A0 reversed | ×6 | `RpSkin.cpp:355` def; pakai baris 231 |
| 268 | `SkinAtomicGetSize` | 0x25D8A4 reversed | ×6 | `RpSkin.cpp:363` def; pakai baris 232 |
| 271 | `SkinAtomicAlways` | 0x25D8AC reversed | ×6 | `RpSkin.cpp:369` def; pakai baris 233 |
| 273 | `SkinAtomicRights` | 0x25D944 reversed | ×6 | `RpSkin.cpp:384` def; pakai baris 234 |
| 276 | `SkinGeometryConstructor` | 0x25D9C0 reversed | ×6 | `RpSkin.cpp:397` def; pakai baris 236 |
| 278 | `SkinGeometryDestructor` | 0x25D9D4 reversed | ×6 | `RpSkin.cpp:403` def; pakai baris 236 |
| 280 | `SkinGeometryCopy` | 0x25DA58 reversed | ×6 | `RpSkin.cpp:418` def; pakai baris 237 |
| 282 | `SkinGeometryRead` | 0x25DA5C reversed | ×6 | `RpSkin.cpp:424` def; pakai baris 238 |
| 286 | `SkinGeometryWrite` | 0x25DD1C reversed | ×6 | `RpSkin.cpp:501` def; pakai baris 239 |
| 291 | `SkinGeometrySize` | 0x25DE10 reversed | ×6 | `RpSkin.cpp:549` def; pakai baris 240 |
| 294 | `SkinCreate` | 0x25DF44 reversed | ×6 | `RpSkin.cpp:604` def; pakai baris 322, 446, 454, 600 |

#### `source/game/Renderer/RwBinFrame.h` — 1 deklarasi, 1 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 116 | `rwFrameListMakeBreadthFirst` | 0x26B97C reversed | ×1 | `RwBinFrame.cpp:152` def; pakai baris 144, 156 |

#### `source/game/Renderer/RwClump.h` — 11 deklarasi, 66 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 170 | `ClumpTidyDestroyClump` | 0x2B9E28 reversed | ×6 | `RwClump.cpp:537` def; pakai baris 527 |
| 171 | `ClumpTidyDestroyAtomic` | 0x2B9E2C reversed | ×6 | `RwClump.cpp:540` def; pakai baris 529 |
| 181 | `ClumpInitCameraExt` | 0x2B9FC8 reversed | ×6 | `RwClump.cpp:585` def; pakai baris 576 |
| 183 | `ClumpDeInitCameraExt` | 0x2B9FE0 reversed | ×6 | `RwClump.cpp:594` def; pakai baris 576 |
| 185 | `ClumpInitLightExt` | 0x2B9FE4 reversed | ×6 | `RwClump.cpp:598` def; pakai baris 581 |
| 187 | `ClumpDeInitLightExt` | 0x2B9FFC reversed | ×6 | `RwClump.cpp:607` def; pakai baris 581 |
| 214 | `AtomicSync` | 0x2BA710 reversed | ×6 | `RwClump.cpp:782` def; pakai baris 302 |
| 223 | `ClumpCallBack` | 0x2BAC78 reversed | ×6 | `RwClump.cpp:911` def; pakai baris 335, 908, 917 |
| 236 | `GeometryListInitialize` | 0x2BAF5C reversed | ×6 | `RwClump.cpp:1005` def; pakai baris 966, 1150 |
| 240 | `ClumpAtomicStreamWrite` | 0x2BB0C4 reversed | ×6 | `RwClump.cpp:1064` def; pakai baris 1062, 1181 |
| 245 | `ClumpAtomicStreamRead` | 0x2BB6E8 reversed | ×6 | `RwClump.cpp:1264` def; pakai baris 1262, 1411 |

#### `source/game/Renderer/RwFrame.h` — 3 deklarasi, 9 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 96 | `rwFrameCloneRecurse` | 0x26F698 reversed | ×3 | `RwFrame.cpp:263` def; pakai baris 255, 289, 321 |
| 100 | `rwSetHierarchyRoot` | 0x26F85C reversed | ×3 | `RwFrame.cpp:313` def; pakai baris 203, 309, 317, 416 |
| 112 | `rwFrameDestroyRecurse` | 0x26FD80 reversed | ×3 | `RwFrame.cpp:385` def; pakai baris 291, 381, 390 |

#### `source/game/Renderer/RwMatrix.h` — 2 deklarasi, 4 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 95 | `MatrixMultiply` | 0x27DBD4 reversed | ×2 | `RwMatrix.cpp:94` def; pakai baris 89, 220 |
| 98 | `MatrixInvertGeneric` | 0x27E8FC reversed | ×2 | `RwMatrix.cpp:416` def; pakai baris 482, 652 |

#### `source/game/Renderer/SkinMBR.h` — 3 deklarasi, 3 baris

| Baris | Fungsi | Alamat asli (ledger) | TU peng-include yang warning | Definisi + pemakaian di TU rumah |
|---:|---|---|---:|---|
| 123 | `openglSkinAllInOneAtomicInstanceCB` | 0x25BFE8 reversed | ×1 | `SkinMBR.cpp:298` def; pakai baris 288 |
| 126 | `openglSkinAllInOneAtomicReinstanceCB` | 0x25C690 reversed | ×1 | `SkinMBR.cpp:447` def; pakai baris 292 |
| 130 | `SetBones` | 0x25C978 reversed | ×1 | `SkinMBR.cpp:523` def; pakai baris 442, 473 |

### C2 — Deklarasi asm-label di anonymous namespace (65 deklarasi, 65 baris warning)

#### `source/game/Audio/AEVehicleAudioEntity.cpp` — 9 deklarasi

| Baris | Nama lokal | Label asm (simbol asli) | Ledger | Kemunculan di file* |
|---:|---|---|---|---:|
| 60 | `RequestNewSound` | `_ZN15CAESoundManager15RequestNewSoundEP8CAESound` | 0x484A2C verified | 14 |
| 62 | `CancelSoundsInBankSlot` | `_ZN15CAESoundManager22CancelSoundsInBankSlotEsh` | 0x484D8C verified | 3 |
| 64 | `AreSoundsPlayingInBankSlot` | `_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs` | 0x484B2C verified | 2 |
| 66 | `AreSoundsOfThisEventPlayingForThisEntity` | `_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity` | 0x484B7C verified | 8 |
| 102 | `PedIsAlive` | `_ZNK4CPed7IsAliveEv` | 0x59AFC8 verified | 3 |
| 103 | `PedIsPlayer` | `_ZNK4CPed8IsPlayerEv` | 0x595400 verified | 2 |
| 104 | `GetPadFromPlayer` | `_ZN10CPlayerPed16GetPadFromPlayerEv` | 0x5C1F9C verified | 2 |
| 106 | `VehicleUsesSiren` | `_ZNK8CVehicle9UsesSirenEv` | 0x6A8B3C verified | 2 |
| 108 | `GetWheelStatus` | `_ZNK14CDamageManager14GetWheelStatusEi` | 0x6909C4 verified | 2 |

#### `source/game/Core/Rope.cpp` — 15 deklarasi

| Baris | Nama lokal | Label asm (simbol asli) | Ledger | Kemunculan di file* |
|---:|---|---|---|---:|
| 53 | `IsSphereVisible` | `_ZN7CCamera15IsSphereVisibleERK7CVectorf` | 0x3C0430 verified | 2 |
| 56 | `DefinedState` | `_Z12DefinedStatev` | 0x6F4EC4 reversed | 2 |
| 59 | `RwRenderStateSet` | `_Z16RwRenderStateSet13RwRenderStatePv` | 0x27D668 verified | 7 |
| 73 | `RwIm3DTransform` | `_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj` | 0x275D54 reversed | 3 |
| 77 | `RwIm3DRenderIndexedPrimitive` | `_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti` | 0x275E70 reversed | 3 |
| 80 | `RwIm3DEnd` | `_Z9RwIm3DEndv` | 0x275E20 reversed | 3 |
| 82 | `ObjectNew` | `_ZN7CObjectnwEm` | 0x53C0C0 reversed | 2 |
| 83 | `ObjectCtor` | `_ZN7CObjectC1Eib` | 0x53BC64 reversed | 2 |
| 85 | `FindGroundZ` | `_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity` | 0x50F408 verified | 2 |
| 88 | `GetPad` | `_ZN4CPad6GetPadEi` | 0x4DB628 verified | 4 |
| 89 | `GetCarGunUpDown` | `_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb` | 0x4DC824 verified | 2 |
| 92 | `CraneReleaseJustDown` | `_ZN4CPad20CraneReleaseJustDownEv` | 0x4DD4C0 verified | 2 |
| 94 | `IsTouched` | `_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di` | 0x36FC60 verified | 4 |
| 96 | `ReportMissionAudioEvent` | `_ZN12CAudioEngine23ReportMissionAudioEventEtP9CPhysicalff` | 0x49BABC reversed | 3 |
| 99 | `PedIsPlayer` | `_ZNK4CPed8IsPlayerEv` | 0x595400 verified | 2 |

#### `source/game/Vehicles/Automobile.cpp` — 41 deklarasi

| Baris | Nama lokal | Label asm (simbol asli) | Ledger | Kemunculan di file* |
|---:|---|---|---|---:|
| 509 | `EventEditableResponseCtor` | `_ZN22CEventEditableResponseC2Ev` | 0x442208 verified | 2 |
| 511 | `EventEditableResponseDtor` | `_ZN22CEventEditableResponseD2Ev` | 0x44C380 verified | 2 |
| 1104 | `PhysicalSkipPhysics` | `_ZN9CPhysical11SkipPhysicsEv` | 0x4E25E0 verified | 3 |
| 1106 | `PhysicalApplyMoveSpeed` | `_ZN9CPhysical14ApplyMoveSpeedEv` | 0x4E1104 verified | 3 |
| 1108 | `PhysicalApplyTurnSpeed` | `_ZN9CPhysical14ApplyTurnSpeedEv` | 0x4E116C verified | 3 |
| 1110 | `PhysicalCheckCollision` | `_ZN9CPhysical14CheckCollisionEv` | 0x4E2E30 reversed | 3 |
| 1837 | `PhysicalRemoveFromMovingList` | `_ZN9CPhysical20RemoveFromMovingListEv` | 0x4E0C18 verified | 4 |
| 1839 | `PhysicalAddToMovingList` | `_ZN9CPhysical15AddToMovingListEv` | 0x4E0BBC reversed | 4 |
| 2378 | `CameraCamShake` | `_ZN7CCamera8CamShakeEffff` | 0x4B96E0 verified | 2 |
| 2380 | `SetClumpForAllAtomicsFlag` | `_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi` | 0x6F9CE8 reversed | 2 |
| 2520 | `EventVehicleOnFireCtor` | `_ZN19CEventVehicleOnFireC1EP8CVehicle` | 0x44A338 verified | 2 |
| 2522 | `EventVehicleOnFireDtor` | `_ZN19CEventVehicleOnFireD1Ev` | 0x44A374 verified | 2 |
| 2527 | `EventDangerCtor` | `_ZN12CEventDangerC1EP7CEntityf` | 0x44C070 verified | 2 |
| 2529 | `EventDangerDtor` | `_ZN12CEventDangerD1Ev` | 0x44C0D4 verified | 2 |
| 2751 | `ObjectOperatorNew` | `_ZN7CObjectnwEm` | 0x53C0C0 reversed | 3 |
| 2753 | `ObjectCtor` | `_ZN7CObjectC1Ev` | 0x53B828 reversed | 2 |
| 2754 | `ObjectCtorModel` | `_ZN7CObjectC1Eib` | 0x53BC64 reversed | 2 |
| 2756 | `PedDamageCalcCtor` | `_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb` | 0x443B58 verified | 2 |
| 2759 | `PedDamageCalcDtor` | `_ZN28CPedDamageResponseCalculatorD1Ev` | 0x443B70 verified | 2 |
| 2761 | `PedDamageCalcCompute` | `_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb` | 0x443B74 verified | 2 |
| 2764 | `EventDamageCtor` | `_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb` | 0x444628 verified | 2 |
| 2768 | `EventDamageDtor` | `_ZN12CEventDamageD1Ev` | 0x4446C8 verified | 2 |
| 2769 | `EventDamageAffectsPed` | `_ZNK12CEventDamage10AffectsPedEP4CPed` | 0x444BAC verified | 2 |
| 2771 | `EventKnockOffBikeCtor` | `_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb` | 0x448640 verified | 2 |
| 2777 | `EventKnockOffBikeDtor` | `_ZN18CEventKnockOffBikeD1Ev` | 0x448944 verified | 2 |
| 2779 | `EventGroupAdd` | `_ZN11CEventGroup3AddER6CEventb` | 0x4409A4 verified | 5 |
| 2803 | `WeaponCtor` | `_ZN7CWeaponC1E11eWeaponTypei` | 0x7009C0 verified | 2 |
| 2805 | `WeaponFireInstantHit` | `_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb` | 0x701494 reversed | 2 |
| 2809 | `WeaponAddGunshell` | `_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df` | 0x70572C reversed | 2 |
| 2812 | `WeaponDoTankDoomAiming` | `_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_` | 0x707284 reversed | 2 |
| 2815 | `TaskManagerFindActive` | `_ZNK12CTaskManager20FindActiveTaskByTypeEi` | 0x64E348 verified | 7 |
| 2817 | `TaskManagerSimplest` | `_ZNK12CTaskManager21GetSimplestActiveTaskEv` | 0x64E2A4 verified | 2 |
| 4673 | `BikeDamageKnockOffRider` | `_ZN5CBike19DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS5_` | 0x681D48 verified | 2 |
| 4677 | `EventVehicleDamageCtor` | `_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType` | 0x44AD3C verified (alias C1 dari C2 di ledger) | 3 |
| 4680 | `EventVehicleDamageDtor` | `_ZN19CEventVehicleDamageD1Ev` | 0x44ADB4 verified | 2 |
| 5049 | `FindPlayerSpeedRaw` | `_Z15FindPlayerSpeedi` | 0x4F0378 verified | 3 |
| 5050 | `FindPlayerCoorsRaw` | `_Z15FindPlayerCoorsi` | 0x4EFEA8 verified | 3 |
| 5051 | `TakeRemoteControlledCar` | `_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb` | 0x3ECAB0 reversed | 3 |
| 5053 | `FindPlayerSlotRemote` | `_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv` | 0x511D58 verified | 2 |
| 5055 | `FatMuscleModifier` | `_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities` | 0x4FF82C verified | 2 |
| 5061 | `CameraLookingForwardFirstPerson` | `_ZN7CCamera28GetLookingForwardFirstPersonEv` | 0x4B9E18 verified | 2 |

\* Termasuk baris deklarasi itu sendiri; jadi ≥2 berarti ada minimal satu pemakaian nyata (call site / ambil alamat) di file yang sama. Terverifikasi manual untuk pola ini: pemakaian adalah call langsung, bukan komentar — pengecualian komentar hanya ditemukan di `tests/` untuk kelompok C1.

## Rekomendasi aksi konkret (untuk integrator)

Target realistis: **252 → 0 baris** tanpa mengubah perilaku,
simbol, atau status ledger. Tiga langkah independen, urut dampak:

### R1 — Pindahkan 39 deklarasi header ke TU rumahnya (−187 baris)

Untuk tiap header, hapus blok deklarasi `static` dari header
(sisakan komentar penjelas + alamat, mis. "file-static di asli,
deklarasi + definisi di `RpSkin.cpp`") dan letakkan deklarasi yang
sama persis di `.cpp` rumah sesudah `#include`, sebelum pemakaian
pertama. Pemetaan:

| Header | Deklarasi | TU rumah |
|---|---:|---|
| `Renderer/RpSkin.h:249-298` | 17 | `Renderer/RpSkin.cpp` |
| `Renderer/RwClump.h:170-247` | 11 | `Renderer/RwClump.cpp` |
| `Renderer/RwFrame.h:96-112` | 3 | `Renderer/RwFrame.cpp` |
| `Renderer/SkinMBR.h:123-131` | 3 | `Renderer/SkinMBR.cpp` |
| `Renderer/RpLight.h:151-156` | 2 | `Renderer/RpLight.cpp` |
| `Renderer/RwMatrix.h:95-100` | 2 | `Renderer/RwMatrix.cpp` |
| `Renderer/RwBinFrame.h:116-117` | 1 | `Renderer/RwBinFrame.cpp` |

Aman karena (TERAMATI): tidak ada TU/test lain yang mereferensikan
nama-nama ini sebagai kode. **Jangan** hanya menghapus dari header
tanpa menambahkannya ke `.cpp`: pemakaian mendahului definisi di TU
rumah (mis. registrasi `RpSkin.cpp:226` vs definisi
`RpSkin.cpp:244`), jadi forward declaration tetap dibutuhkan —
hanya tempatnya yang pindah. Ini juga lebih setia ke asli:
file-static memang tidak terlihat dari TU lain.

Bukti uji (salinan di `/tmp`, repo tidak disentuh): pola ini
diterapkan untuk `RpSkin.h`→`RpSkin.cpp`; kompilasi
`-Wunused-function` atas TU rumah + 2 TU peng-include
(`SkinMBR.cpp`, `NativePipe.cpp`) semuanya exit 0, warning
17→0 per TU peng-include. Enam header lain BELUM TERBUKTI dengan
uji salinan yang sama, tetapi polanya identik (definisi+pakai
hanya di TU rumah).

Alternatif bila signature ingin tetap terpampang di header:
bungkus blok deklarasi dengan
`#pragma GCC diagnostic push` / `ignored "-Wunused-function"` /
`pop` di header. Bekerja di GCC dan Clang (NDK), tetapi
menyembunyikan kelas warning ini untuk blok tersebut selamanya;
R1 lebih bersih.

### R2 — Keluarkan 50 deklarasi asm-label dari anonymous namespace (−50 baris)

`Vehicles/Automobile.cpp` (41) dan `Audio/AEVehicleAudioEntity.cpp`
(9): pindahkan deklarasi berlabel asm keluar dari
`namespace { ... }` menjadi deklarasi `extern` biasa di namespace
scope — persis pola makro `EXT` yang sudah dipakai ±15 ribu
deklarasi lain di repo. Nama lokal generik (`ObjectCtor`,
`GetPadFromPlayer`, dst.) tidak bertabrakan di kedua TU ini
(TERAMATI: uji salinan `/tmp` dengan transformasi persis ini,
kedua file exit 0, warning 41→0 dan 9→0, tanpa error). Simbol yang
direferensikan tidak berubah karena label asm tetap sama.

### R3 — `Core/Rope.cpp` (15): pragma, atau pindahkan tipe sekalian (−15 baris)

Deklarasi di `Rope.cpp:53-99` bergantung pada tipe lokal anonymous
namespace di blok yang sama (`enum RwRenderState`,
`enum RwPrimitiveType`, `struct RxObjSpace3DVertex` di
`Rope.cpp:57-72`), jadi R2 apa adanya mematahkan kompilasi
(TERAMATI di uji salinan: 19 error tipe tak dikenal). Dua pilihan:

- **(disarankan, terkecil)** bungkus blok deklarasi dengan
  `#pragma GCC diagnostic push/ignored "-Wunused-function"/pop`.
  Uji salinan `Rope.cpp` dengan pragma ini: exit 0, warning 15→0.
- Pindahkan ketiga tipe + 15 deklarasi keluar anonymous namespace
  bersama-sama. Lebih konsisten dengan R2, tetapi mengubah scope
  `RxObjSpace3DVertex` (dipakai juga `TempVertexBuffer` dan kode
  lokal); BELUM TERBUKTI kompilasi, perlu uji integrator.

### Yang jangan dilakukan

- Jangan hapus deklarasi mana pun sebagai "dead code" — kelas (a)
  kosong; penghapusan mematahkan call site (c2) atau TU rumah (c1).
- Jangan tambah `[[maybe_unused]]` / `__attribute__((used))` /
  `extern` di dalam anonymous namespace mengharap warning hilang —
  teruji tidak bekerja untuk bentuk warning ini (GCC 13.3.0).
- Jangan matikan `-Wunused-function` global di `CMakeLists.txt`:
  kelas ini sekarang bersih dari temuan substansi, justru berguna
  sebagai penjaga regresi (fungsi `static` yang benar-benar mati
  di masa depan akan terlihat sebagai `defined but not used`).

### Verifikasi sesudah R1–R3 (integrator)

```sh
cmake --build build-host -j4 --target gtarev   # grep -c Wunused-function → 0
ctest --test-dir build-host                    # tetap hijau
# + kompilasi arm64 NDK untuk file yang diubah (aturan AGENTS.md),
#   terutama bila memilih jalur pragma (R3/alternatif R1)
```

Perubahan ini murni penempatan deklarasi: tidak ada badan fungsi,
simbol, atau status ledger yang berubah, dan tidak menaikkan
verified. Prioritas rendah-kosmetik, tetapi R1+R2+R3 menghapus
seluruh 252 baris (47% dari 539 baris warning `gtarev` di
batch10) sehingga warning yang tersisa lebih mudah ditriase.
