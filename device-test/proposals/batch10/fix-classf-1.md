# Fix kelas F slice 1 — TheScripts.cpp.o + Radar.cpp.o

HEAD awal `ee7381b`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak
menaikkan verified. Klaim dilabeli TERAMATI / INFERENSI /
BELUM TERBUKTI.

## Cakupan (TERAMATI)

31 simbol kelas F dari lampiran `asm-label-audit2.md` yang TU
undefined-nya `TheScripts.cpp.o` (27) + `Radar.cpp.o` (4;
`PlaceMarkerSet` muncul di kedua TU dengan varian berbeda, jadi
30 nama unik), **plus 1 simbol sekelas di TU yang sama**:
`_ZN8CVehicle22ChangeLawEnforcerStateEi` juga undefined dari
`TheScripts.cpp.o` (TERAMATI `nm -u` object pra-fix; lampiran
hanya mencatat `Vehicle.cpp.o`), benar
`_ZN8CVehicle22ChangeLawEnforcerStateEh` (ledger verified
0x6A9410). Deklarasinya di `TheScripts.cpp` diperbaiki di slice
ini; deklarasi di `Vehicle.cpp` milik slice lain.

Metode: signature persis dari ledger `functions-arm64.csv`
(semua 31 mangling benar ada di ledger dan terdefinisi `T` di
arsip host pra-fix, TERAMATI), diterapkan sebagai signature
C++ persis pada deklarasi stand-in pemanggil (forward-decl tipe
+ cast di call site), bukan asm label — mangling natural-nya
jadi bukti sendiri. Tidak ada TU slice lain disentuh; file yang
diubah: `source/game/Scripts/TheScripts.cpp`,
`source/game/HUD/Radar.cpp`, `tests/test_the_scripts.cpp`,
`tests/test_radar.cpp`, `tests/collision_stubs.cpp` (hanya stub
`stub_thescr_*`/`stub_radar_*` slice ini).

## Tiga kasus ABI yang bukan sekadar ganti label

1. **`Multiply3x3`** — stand-in lama
   `void Multiply3x3(CVector* out, const void*, const CVector*)`
   mengarang out-pointer; fungsi asli
   `CVector Multiply3x3(const CMatrix&, const CVector&)`
   (0x538EF0) mengembalikan CVector by value (HFA s0–s2 di
   AAPCS64), jadi relabel saja menggeser semua argumen.
   Deklarasi + call site `RenderAllSearchLights` diubah ke
   bentuk return-by-value. TERAMATI disassembly arm64: `x0`=matrix,
   `x1`=vec, tanpa out-pointer.
2. **`CPedGroupMembership::IsFollower`** — stand-in lama tanpa
   argumen; asli `IsFollower(const CPed*) const` (0x5AB598).
   Call site di `CleanUpThisPed` kini `IsFollower(ped)` (ped
   yang sama yang kemudian `RemoveMember(ped)`; pola sama
   TERAMATI di `World.cpp`/`Script4Free.cpp`). Disassembly:
   `x1`=ped.
3. **`CShadows::RenderIndicatorShadow`** — argumen terakhir
   stand-in `float` (register FP s4), asli `int16 brightness`
   (register integer). Kedua call site
   (`HighlightImportantArea`/`HighlightImportantAngledArea`)
   mengirim `0.0f` → kini `0` dengan parameter `int16` +
   `RwTexture*` (bukan `void*`). Disassembly: `mov w4, wzr`
   sebelum `bl`. Preseden benar sudah ada di `RunningScript.cpp`.

Sisanya beda pointer-vs-reference / `void*`-vs-tipe / const /
lebar integer (`int`→`uint8`/`int16`, `uint32`/`uint64`→
`unsigned long long`, `bool`→`uint8`) — register sama, nilai
call site dalam rentang (TERAMATI dari call site).

Catatan pilihan overload (INFERENSI dari call site):
`RpAnimBlendClumpGetAssociation(clump, 6/7/0x74/0x76)` →
overload `(RpClump*, uint32)` 0x46AB48, bukan `(RpClump*,
const char*)`. `CTaskComplexSequence::AddTask(task)` →
overload 1-argumen `(CTask*)` 0x5F5058, bukan `(int, CTask*)`.
`GetWanderTaskByPedType(ped)` → `(const CPed&)` 0x6366B4,
bukan `(int)`. `Multiply3x3(matrix, origin)` → overload
`(const CMatrix&, const CVector&)` 0x538EF0.
`CPed::CanBeDeleted()` non-const di TU yang sama **tidak**
diubah: ledger memang `_ZN4CPed12CanBeDeletedEv` (0x59B0D8),
berbeda dari `CVehicle::CanBeDeleted() const`.

## Tabel simbol

| Varian salah | Mangling benar | Ledger |
|---|---|---|
| `_Z11Multiply3x3P7CVectorPKvPKS_` | `_Z11Multiply3x3RK7CMatrixRK7CVector` | 0x538EF0 verified |
| `_Z23RwIm2DRenderLine_BUGFIXPviii` | `_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii` | 0x6F5DD8 reversed |
| `_Z30RpAnimBlendClumpGetAssociationPvi` | `_Z30RpAnimBlendClumpGetAssociationP7RpClumpj` | 0x46AB48 verified |
| `_ZN10C3dMarkers14PlaceMarkerSetEjtRK7CVectorfhhhhtfi` | `_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs` | 0x6E82CC reversed |
| `_ZN10C3dMarkers14PlaceMarkerSetEmtR7CVectorfhhhhtfs` | `_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs` | 0x6E82CC reversed |
| `_ZN10C3dMarkers15PlaceMarkerConeEmR7CVectorfhhhhtfsh` | `_ZN10C3dMarkers15PlaceMarkerConeEyR7CVectorfhhhhtfsh` | 0x6E7978 reversed |
| `_ZN10CCollision16ProcessColModelsEPvS0_S0_S0_S0_S0_S0_b` | `_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb` | 0x39F854 reversed |
| `_ZN10CPedGroups12GetPedsGroupEP4CPed` | `_ZN10CPedGroups12GetPedsGroupEPK4CPed` | 0x5AE408 verified |
| `_ZN10CPlayerPed8IsHiddenEv` | `_ZNK10CPlayerPed8IsHiddenEv` | 0x5C40B8 verified |
| `_ZN11CEventGroup14GetEventOfTypeEi` | `_ZNK11CEventGroup14GetEventOfTypeEi` | 0x440CA4 verified |
| `_ZN11CEventGroup3AddEPvb` | `_ZN11CEventGroup3AddER6CEventb` | 0x4409A4 verified |
| `_ZN12CCheckpoints11PlaceMarkerEjtP7CVectorS1_fhhhhtfi` | `_ZN12CCheckpoints11PlaceMarkerEjtR7CVectorS1_fhhhhtfs` | 0x6E88C8 verified |
| `_ZN12CMenuManager10DrawWindowERK5CRectPci5CRGBAib` | `_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh` | 0x517E08 reversed |
| `_ZN12CMenuManager16DrawWindowedTextEfffPcS0_i` | `_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h` | 0x517F50 reversed |
| `_ZN16CSimpleTransform12UpdateMatrixEPv` | `_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix` | 0x4EBCA8 verified |
| `_ZN16CSimpleTransform14UpdateRwMatrixEPv` | `_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag` | 0x4EBC2C verified |
| `_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityi` | `_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityh` | 0x3F9718 reversed |
| `_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEP4CPed` | `_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed` | 0x6366B4 verified |
| `_ZN19CEventScriptCommandC1EiPvb` | `_ZN19CEventScriptCommandC1EiP5CTaskb` | 0x449974 verified |
| `_ZN19CPedGroupMembership10IsFollowerEv` | `_ZNK19CPedGroupMembership10IsFollowerEPK4CPed` | 0x5AB598 verified |
| `_ZN20CTaskComplexSequence7AddTaskEPv` | `_ZN20CTaskComplexSequence7AddTaskEP5CTask` | 0x5F5058 verified |
| `_ZN4CPed16SetCharCreatedByEi` | `_ZN4CPed16SetCharCreatedByEh` | 0x5958AC verified |
| `_ZN4CPed8IsPlayerEv` | `_ZNK4CPed8IsPlayerEv` | 0x595400 verified |
| `_ZN5CText4LoadEb` | `_ZN5CText4LoadEh` | 0x66D5F4 reversed |
| `_ZN6CWorld19ProcessVerticalLineERK7CVectorfPvPP7CEntitybbbbbbS3_` | `_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly` | 0x50A700 reversed |
| `_ZN7CMatrix14UpdateRwMatrixEPv` | `_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag` | 0x537688 verified |
| `_ZN8CFileMgr9ReadBytesEPvS0_i` | `_ZN8CFileMgr9ReadBytesEyPci` | 0x4D2C8C reversed |
| `_ZN8CShadows21RenderIndicatorShadowEyhPvP7CVectorfffff` | `_ZN8CShadows21RenderIndicatorShadowEyhP9RwTextureP7CVectorffffs` | 0x6E25F4 reversed |
| `_ZN8CVehicle12CanBeDeletedEv` | `_ZNK8CVehicle12CanBeDeletedEv` | 0x6A67F8 verified |
| `_ZN8CVehicle23IsLawEnforcementVehicleEv` | `_ZNK8CVehicle23IsLawEnforcementVehicleEv` | 0x6A8BB4 verified |
| `_ZN8CVehicle22ChangeLawEnforcerStateEi` | `_ZN8CVehicle22ChangeLawEnforcerStateEh` | 0x6A9410 verified |
| `_ZN9CGangWars26CanPlayerStartAGangWarHereEPv` | `_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo` | 0x3D01E8 verified |

## Stub/test disesuaikan

- `tests/test_the_scripts.cpp` + `tests/test_radar.cpp`: semua
  deklarasi/definisi mirror diubah ke signature persis yang
  sama (termasuk fake `Multiply3x3` kini return-by-value
  identitas, `IsFollower(const CPed*) const`,
  `RenderIndicatorShadow(..., int16)`).
- `tests/collision_stubs.cpp`: 21 weak stub label-salah
  (`stub_thescr_*`/`stub_radar_*`) yang label benarnya sudah
  ter-stub di file yang sama **dihapus**; 11 yang label
  benarnya belum ada **diganti label** ke mangling benar
  (`Multiply3x3` — sekalian signature stub jadi
  `Vec3(const void*, const Vec3&)` return identitas agar
  register return benar, `RpAnimBlendClumpGetAssociation`,
  `ProcessColModels`, `CCheckpoints::PlaceMarker`,
  `DrawWindowedText`, `CSimpleTransform::UpdateMatrix`,
  `CSimpleTransform::UpdateRwMatrix`,
  `StartNewStreamedScriptBrain`, `CMatrix::UpdateRwMatrix`,
  `CPlayerPed::IsHidden`, `CanPlayerStartAGangWarHere`).
  Sesudahnya semua 31 mangling benar slice ini punya weak stub
  di file itu dan 0 definisi varian salah (TERAMATI `nm`).
- TERAMATI `nm -A -u libgtarev.a` (arsip sesudah rebuild
  slice-slice paralel): 0 TU mereferensi 21 varian salah yang
  stub-nya dihapus, jadi penghapusan tidak memutus link test
  lain.

## Verifikasi (TERAMATI)

- Compile host `g++ -O2 -std=gnu++17 -Isource` kedua TU +
  kedua test + `collision_stubs.cpp`: OK (warning lama
  `offsetof`/`extern` saja).
- Compile arm64 (`aarch64-linux-android26-clang++`, NDK
  26.2.11394342, `-O2 -std=gnu++17 -Isource`) TheScripts +
  Radar: OK. `llvm-nm -u` kedua object: 32/32 mangling benar
  hadir sebagai undefined, 0 varian salah. Sama untuk object
  host (`nm -u`).
- Disassembly arm64 tiga kasus ABI di atas: register benar.
- Test terkait: `cmake --build build-host -j2 --target
  test_the_scripts test_radar` exit 0; ctest keduanya
  **2/2 passed**. (Link manual setara juga hijau sebelum
  build-host bebas dari slice paralel.)
- Perilaku runtime di perangkat BELUM TERBUKTI (ADB offline).

## Sisa

- Kelas F slice ini: **0 tersisa** (31 lampiran + 1 sekelas
  `ChangeLawEnforcerState` di TU yang sama).
- `CSimpleTransform::UpdateRwMatrix` di `TheScripts.cpp`
  menerima pointer yang dinamai `rwObject` (entity+0x20) —
  kini di-cast ke `RwMatrixTag*` sesuai signature ledger;
  apakah pointer itu memang RwMatrix di binary asli BELUM
  TERBUKTI di tugas ini (semantik tidak diubah, hanya tipe).
