# Batch66 — SAVE (save_wave15)

Basis: HEAD `cbe3621`, rerun batch65
`gtasa-results/2026-12-22-batch65/save_wave15.jsonl`:
**354 pass / 1 fail / 3 crash, 358 case** (TERAMATI).
e74/e75 `_ac` hijau. Sisa 2 simbol:
`CCarCtrl::CreateCarForScript` (e62 crash + diagac o/r
crash dua sisi) dan regresi `CAutomobile::Save`
(e61 `_x` fail work@72 orig=00 rev=02, 4/4 iter;
pass batch60–64 dengan nearMisses 4).
File diubah hanya
`device-test/native/tests/test_wave15_save.cpp` dan
file ini; tanpa commit/perangkat/file bersama.
Syntax-check host `g++ -std=c++17 -fsyntax-only
-Wall -Wextra` bersih; arm64/perangkat BELUM TERBUKTI
(integrator). 358 case tetap (e62/diagac `_ac`→`_ad`
mode9, e61 nama `_x` dipertahankan), tanpa nama case
duplikat (terverifikasi skrip).

## Akar + fix

- **e62 crash dua sisi, dua titik berbeda** (TERAMATI
  source + seed, bukan tebakan):
  1. Orig: seed generik mi `put<int32>(mi,0x54,5)`
     (seedGlobals) adalah dword tinggi
     `pCustomPlateMaterial` di mi+0x50
     (VehicleModelInfo.h) → pointer `0x500000000`
     non-null. `CVehicle::SetModelIndex` →
     `CustomCarPlate_TextureCreate` (Vehicle.cpp):
     teks plate null → cabang else deref material
     itu untuk texture → SIGSEGV. Fix `_ad`:
     nol-kan mi+0x50 di seed CreateCar (mode>=9),
     jalur "tak ada plate material" dua sisi.
  2. Rev crash lebih awal: `CreateRwObject` →
     `model->AddRef()` → `CTxdStore::AddRef(0)`
     (txdIndex mi = 0) deref `ms_pTxdPool`, yang di
     rev nullptr (BSS; `CTxdStore::Initialise` tak
     pernah jalan di proses tes) sedangkan orig
     live. Fix `_ad`: seed pool txd fixture 1 slot
     dua sisi di runCase (layout CTxdPool/TxdDef
     TxdStore.h: objects+0, byteMap+8, size+0x10;
     refCount TxdDef+8), simpan/pulih pointer.
     Simbol `_ZN9CTxdStore11ms_pTxdPoolE` terverifikasi
     dynsym kedua DSO lokal (nm libGTASA/libdtrev).
  3. Mask aux efek `CWorld::Add` orig-live (fake
     rev, preseden mask batch64): node moving-list
     double-link dari pool fixture aux+0x9018+0x18
     (storage aux+0x9000 stride 0x18 slot1; item
     veh/prev/next live), flag pool aux+0x8811,
     freeIndex pool double-link aux+0x8034+4.
     `g_auxMasks` 8→12.
  Rantai sesudahnya ditelusuri source dan bersih di
  fixture (INFERENSI): SetupModelNodes/FillFrameArray
  (frame roda id 5,7,2,4), plate null,
  ChooseVehicleColour (numColours 0),
  SetupSuspensionLines (colData seed cm+0x30, line
  alloc malloc, GetWheelPosn frame seed, handling
  suspension ter-seed), AudioInitialise (dummy
  all-in-use + volumes buffer batch65,
  RequestBankSlot=-1), PlaceOnRoadProperly
  (ProcessVerticalLine fake rev; orig pos 9000),
  ClearSpaceForMissionEntity (FindObjects fake rev;
  orig radius 1 di 9000), JoinCarWithRoadSystem
  (node region36 manhattan >10000 → kosong),
  CWorld::Add orig (rect 9000 ter-clamp → loop
  sektor kosong; MarkDirty root termask batch64;
  node moving-list termask di atas).
- **e61 fail work@72** (adapter): work = size4 +
  `CVehicleSaveStructure` 0x80 + Damage 0x18.
  @72 = struktur+0x44 `m_owner`+pad: tak ditulis
  Construct maupun `CMatrixSerialize::operator=`
  (hanya memcpy 0x40 + m_pRwMat=0, Maths.cpp
  TERAMATI) di kedua sisi, jadi byte sisa stack
  (rev 02 vs orig 00; batch60–64 lolos sebagai
  near-miss float). Mask 3 rentang pad work saja
  (72+4, 81+1, 85+3 = pad struktur
  0x44-47/0x4D/0x51-53, VehicleSaveStructure.h
  TERAMATI; preseden e74 batch65); semua field
  nyata tetap dibandingkan.
- **Mask bocor**: reset `g_auxMaskCount`/
  `g_workMaskCount` kini di awal tiap iterasi sisi
  runEntry (sebelumnya hanya di blok mode>=7/8,
  jadi mask e74/e62 bisa bocor ke entry berikutnya
  dalam case grup yang sama).

## Plafon jujur rerun

- e62 `_ad` pass = +1 verified (simbol terakhir
  slice ini; 304 → 305 tuntas). e61 pass =
  mempertahankan verified yang ter-veto batch65
  (vetoed 1), bukan +1 baru.
- Paling masuk akal hijau (INFERENSI): e61 (akar
  pad tunggal teramati, mask langsung, preseden
  e74 hijau batch65).
- Taruhan: e62. Dua akar crash teramati source
  sudah ditutup dan rantai pasca-ctor ditelusuri
  bersih, tapi badan ctor+turunan nyata dua sisi
  belum pernah survive sejauh ini; sisa risiko
  ProcessVerticalLine/FindObjects orig live di
  sektor clamp pos 9000, rand-sequence audio
  (RadioType 0 → RadioStation acak, srand sama
  dua sisi), dan diff aux veh yang belum termask.
  Diagad o/r melokalisasi sisi bila masih crash;
  label probe memuat retCls/vehFlag/miType bila
  survive.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin
   worker) — nama baru `save_w15_ad_e62`,
   `save_w15_diagad_e62_o/r`.
2. Rerun grup `save_wave15` saja (358 case).
3. Baca: `_ad` e62, `_x` e61; diagad e62 o/r bila
   e62 masih crash/fail.
