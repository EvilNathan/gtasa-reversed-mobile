# Vehicle batch66 (worker slice)

Basis: HEAD `cbe3621`, verified 16.029/18.265. Hasil batch65
`vehicle_wave14.jsonl`: 571 case, 527 pass / 0 fail / 40 crash /
4 timeout. Frontier vehicle tepat dua simbol yang belum pernah
pass:

- `e354` `CHeli::GenerateHeli(CPed*, bool)` — semua varian crash.
- `e380` `CTrain::CreateMissionTrain(...)` — crash, kecuali
  varian lama `_ah`–`_ak` timeout.

Delta case: **571 → 573** (+2 varian `_ar` mode 23, tanpa
pensiun veto — e354/e380 belum pernah pass, jadi varian lama
tetap memveto sampai `_ar` pass di rerun). Plafon potensi:
+2 verified bila `_ar` e354/e380 pass dan veto lama
dipensiunkan batch berikutnya. Worker tidak mengklaim
verified.

## Akar crash generasi (TERAMATI)

Rantai disasm orig (lib lokal `ab39a4ce`, bukan target
terkunci — offset hanya untuk penelusuran, bukan bukti
ledger) + seeding fixture:

1. Kedua ekor generasi memanggil `CWorld::Add` atas objek
   hasil ctor: `GenerateHeli` 0x695D2C, `CreateMissionTrain`
   0x6A3314 (sesudah `CWorld::Remove` 0x6A330C).
2. `CWorld::Add` 0x507518: `m_pRwObject` hidup (clump fixture
   dari `CreateInstance`, frame = node 0), `UpdateRwMatrix`
   ke frame+0x20, lalu `CEntity::UpdateRwFrame` 0x4CBAEC →
   `RwFrameUpdateObjects` 0x26F7B4.
3. `RwFrameUpdateObjects`: root = frame+0xC0 = node 0.
   `privateFlags` root (byte+3) & 3 == 0 di fixture
   (aux di-memset 0; hanya lane upgrade `seedVariant18`
   yang menyetel `nodeFrame(0)[3] |= 3`), jadi root
   disisipkan ke dirty list engine: head =
   `[RwEngineInstance+0x168]`, lalu store link root ke
   `[head+8]`.
4. Blok engine fixture di-memset 0 (seed 28 +
   `seedVariant17` lane device +0x30/+0x38), jadi head
   null dan store-nya ke `null+8` → signal 11. Ini akar
   yang sama dengan yang dibuktikan batch61 untuk
   `RwFrameAddChild` entry upgrade; terlewat di generasi
   karena tidak ada entry wave14 lain yang memanggil
   `CWorld::Add` — ctor heli/train pass karena tidak
   pernah sampai `Add`.

Ini menjelaskan semua mode/varian: lane slot pool
(batch64/65) dan storage node (batch65) tidak menyentuh
dirty list, jadi `_ap`/`_aq` tetap crash di titik yang
sama, sebelum alokasi node sektor/moving-list berjalan.

## Fix (mode 23 `_ar`)

`seedVariant23` di atas mode 22, hanya e354/e380:

- `nodeFrame(s, 0)[3] |= 3` — root sudah di dirty list,
  persis lane yang terbukti untuk entry upgrade
  (`seedVariant18`). `RwFrameUpdateObjects` melewati
  penyisipan, tetap menyetel `frame privateFlags |= 0xC`,
  dan byte itu ikut snapshot aux — tetap diskriminatif,
  bukan masking fungsi yang diuji.
- Sesudah titik itu ekor tetap berjalan penuh dan
  ter-compare: alokasi node sektor/moving-list di storage
  mode-22 (aux+0x900), `SetUpDriver` return null (heli,
  createdBy 4), out-pointer + scan carriage (train,
  model 449 melewati `AddPedInCar`).

Alternatif yang ditolak: menginisialisasi head dirty list
di blok engine (`eng+0x168 = eng+0x168`, sentinel
RwLinkList kosong). Penyisipan lalu menulis pointer
blok-engine ke link root di aux; blok engine tidak ada di
daftar normalisasi `expectNorm`, jadi lane itu berisiko
fail compare palsu. Lane root-sudah-dirty adalah keadaan
sah (hierarki frame yang sudah tersentuh) dan sudah
terbukti pass di entry upgrade.

## File diubah (hanya slice vehicle)

- `device-test/native/tests/test_wave14.cpp`
  - header batch66;
  - `seedVariant23` + gate `mode >= 23` di `runEntry`;
  - 2 `DT_TEST` `_ar` mode 23 (e354/e380) di akhir file.
- `device-test/proposals/batch66/vehicle.md` (file ini).

Tidak diubah: file bersama (CMakeLists, ledger, PROGRESS,
README, RESULTS), seeding/argumen mode<23, slice lain.
`cases.inc` regen oleh integrator.

## Ekspektasi + risiko

- `_ar` e354/e380 diharapkan tidak lagi crash di
  `CWorld::Add`. Pass → +2 sesudah pensiun veto lama.
  Fail → diff pertama menunjuk field ekor generasi
  (sektor/moving-list/audio/out-pointer). Crash → akar
  kedua di ekor sesudah `UpdateRwFrame` (alokasi node
  sektor, `AddToMovingList`, atau tail train), isolasi
  per-callee jadi langkah berikutnya.
- BELUM TERBUKTI: seluruh ekor sesudah `UpdateRwFrame`
  belum pernah jalan di A/B untuk kedua simbol ini;
  akar di atas adalah titik crash pertama sisi orig,
  bukan jaminan tidak ada akar kedua.
- Risiko lane: jumlah alokasi node per pool di `Add`
  (sektor bound-rect radius 2,5 → 1–4 sektor + 1 moving)
  terhadap ukuran pool mode-22 (8 slot) — INFERENSI
  cukup, sama seperti catatan batch65.

## Verifikasi worker

- Set case terhadap jsonl batch65 (regex `DT_TEST`):
  573 case unik, yang baru persis `veh_w14_e354_ar` +
  `veh_w14_e380_ar`, tidak ada yang hilang.
- Syntax-check host `g++ -std=c++17 -fsyntax-only
  -Isource -Idevice-test/native` dan NDK 26.2.11394342
  `aarch64-linux-android26-clang++` untuk
  `test_wave14.cpp`: keduanya exit 0.
- Tidak ada build APK, install, rerun device, commit,
  atau push.
