# Batch62 DORMAN/UNCLAIMED — split 33 simbol crash events/models, pensiun veto wave25

Basis HEAD `67acde9` (verified 15.821/18.265), hasil batch61
`~/workspace/gtasa-results/2026-12-22-batch61/`. Worker ini hanya
mengedit `device-test/native/tests/test_batch61_unclaimed.cpp`
(file eksklusif slice ini, kini berisi varian dorman batch62) +
proposal ini. Tidak commit/push/ADB; `cases.inc` regen integrator
(file generated ter-ignore). Label: TERAMATI = baca/hitung
langsung; INFERENSI = penilaian akar dari source; BELUM TERBUKTI =
menunggu rerun perangkat koordinator.

## 1. Rekonsiliasi grup dorman (TERAMATI)

| grup batch61 | hasil | simbol terklaim reversed |
|---|---|---|
| events | 54 pass / 1 crash | **23** (semua di `events_compute_simple`) |
| models | 17 pass / 2 crash | **10** (`models_max_passengers` 1 + `models_material_atomic_cb` 9) |
| tasks | 223 pass | 0 |
| core15 | 318 pass | 0 |
| wave15 | 503 pass | 0 |
| wave23 | 10 pass | 0 |
| ped_wave13 | 493 pass | 0 |

Hitung: status ledger HEAD × simbol per case di 7 file `.jsonl`
di atas. Jadi frontier dorman persis **33 simbol reversed** di 3
case crash `test_wave25.cpp` (crash sejak batch59, tidak pernah
pass di rerun yang tercatat), dan tidak ada simbol reversed lain
yang bisa di-A/B langsung di grup dorman lain. 29 simbol tak
terklaim (`proposals/batch61/unclaimed.md`: 27 fragmen
`e843419@…` + `IdleThread` + `RenderFrontendSkinEdit`) tetap
tanpa klaim — tidak ada jalan adapter jujur baru; **plafon klaim
tetap 18.236/18.265**, delta klaim slice ini **+0**.

## 2. Akar crash case lama (TERAMATI source; rerun BELUM TERBUKTI)

1. **`models_max_passengers` — signature salah (pasti).**
   `GetMaximumNumberOfPassengersFromNumberOfDoors` itu `static`
   (`source/game/ModelInfo/VehicleModelInfo.h:400`, badan
   `VehicleModelInfo.cpp:1695` membaca
   `ms_modelInfoPtrs[modelId]`), adapter lama memanggil
   `Fn(void*, i32)` dengan `this=info`: sisi asli menafsir bit
   rendah pointer info sebagai modelId dan mengindeks
   `ms_modelInfoPtrs` liar. Varian baru `Fn(i32)`.
2. **`events_compute_simple` — dummy type-0 (INFERENSI kuat).**
   Dummy bersama di-seed nol (entity type 0 di +0x5A), jadi ctor
   task yang `RegisterReference(dummy)` (SeekEntity/Partner*/
   KillPedOnFoot/SmartFlee/dll.) masuk jalur scavenge
   `CReferences::TakeReferenceNode` yang menderef pool
   ped/vehicle/object null (`source/game/Core/Entity.cpp:1890`
   dst.). `test_events.cpp` mendokumentasikan pola persis ini:
   dummy type-1 + RefGuard `pEmptyList` wajib. Fixture lama juga
   tanpa `ms_modelInfoPtrs[modelIndex]`, intel tanpa fake task,
   dan global SmartFlee hanya `ms_fSafeDistance`. Entry pertama
   saja (AreaCodes, tanpa cek taskType) sudah mengonstruksi task
   dengan target dummy itu.
3. **`models_material_atomic_cb` — link RW nol (INFERENSI).**
   `MoveObjectsCB` → `RpAtomicSetFrame` →
   `_rwObjectHasFrameSetFrame` meng-unlink/menaut `lFrame`
   (atomic+0x10) ke `objectList` frame (+0xA0, layout
   `RwClump.h:88`/`RwFrame.h`); fixture lama atomic+frame nol
   semua sehingga link null dideref. Callback lain di case itu
   murni (plugin offset/id, material color, `ms_lightsOn`)
   dan tidak punya deref tak ter-seed yang terlihat.

## 3. Varian baru (29 case, 33 simbol, semua sudah terklaim)

Di `test_batch61_unclaimed.cpp`, terdaftar otomatis
(`gen_includes.py` glob; cek host: cases 14.761, 29 case `b62_*`
masuk `cases.inc`, klaim 33 simbol persis daftar §1):

- **events: 23 case `b62_ev_*`, 1 simbol/case.** Driver bersama:
  dummy type-1 + intel/stats/playerData bersama, RefGuard
  `pEmptyList` kedua sisi, `ms_modelInfoPtrs[1234]` dummy
  bervtable ret-0, intel per sisi dengan fake task type-200 di
  `m_tasks[0]` (slot FindTaskByType/GetTaskSecondary lain null
  aman), fake task pool stride 0xA8 per sisi, timer + 4 global
  SmartFlee di-seed/restore, `srand(4242)` per sisi. Skenario:
  taskType {200, aktif per fungsi, 0x38F, 999} × varian {dasar,
  inVehicle+player, ptr event null}; field skalar per keluarga
  (Death i32+0x10, InteriorUse i32+0x20/u8+0x24, Signal
  i32+0x18/u8+0x1C, PassObject u8+0x18, CreatePartner type
  {0,3,7} di +0x10) tidak lagi menimpa slot pointer. Banding:
  slot respons sebagai offset pool, flags/freeIndex pool, isi
  pool dengan lane qword pointer-like yang beda dinormalisasi
  (vtable/string/sub-task antar-sisi), lane skalar persis, ped
  utuh kecuali lane intel.
- **models: 6 case `b62_models_*`.** `max_passengers` static
  `Fn(i32)` (14 skenario, +2 dari lama); atomic-flag CB dan
  hide/ok CB dipisah (plugin offset 0x80 di-seed/restore);
  `move_objects_cb` sendiri dengan objectList head self-linked
  per sisi + parent null, dibandingkan sebagai relasi link;
  alpha CB sendiri; render-pipeline (bare ret) + SetupLightFlags
  (sweep 256) sendiri.

## 4. Pensiun veto — tindakan koordinator (wajib sebelum apply)

3 case lama di `device-test/native/tests/test_wave25.cpp` harus
**dihapus** (file kepemilikan campuran, di luar izin edit slice
ini): `events_compute_simple`, `models_max_passengers`,
`models_material_atomic_cb` beserta fixture khusus seksinya bila
tak dipakai case lain di file itu. Selama ketiganya masih ada,
crash-nya memveto 33 simbol ini di `apply_verified.py --veto`
walau varian `b62_*` pass. Sesudah dihapus, klaim 33 simbol
tetap hidup lewat case `b62_*` (plafon tidak berubah).

## 5. Delta & ekspektasi

- Plafon klaim: **18.236/18.265 (tetap, +0)**; case +29, klaim
  duplikat +33 atas simbol yang sudah terklaim.
- Plafon verified bila semua `b62_*` pass rerun + veto §4
  dipensiunkan: **+33** (15.821 → 15.854 dari slice ini saja).
  Split berarti subset yang pass tetap bisa naik walau sebagian
  masih crash/fail — crash tersisa terisolasi per simbol.
- Syntax-check host `g++ -fsyntax-only -std=c++17` lolos;
  `gen_includes.py` lolos tanpa klaim duplikat-name/qualified
  invalid. BELUM TERBUKTI: belum build APK/rerun perangkat;
  akar §2.2–2.3 INFERENSI dari source + pola fixture terbukti,
  bukan dari log crash perangkat (hasil jsonl hanya
  `signal 11` tanpa PC/firstFail).
- Risiko sisa: ctor task tertentu mungkin membaca state game
  lain (anim/IK/keputusan) yang belum ter-seed; itu akan muncul
  sebagai crash/fail per case `b62_ev_*` pada rerun dan bisa
  ditriase per simbol tanpa memveto 22 lainnya.
