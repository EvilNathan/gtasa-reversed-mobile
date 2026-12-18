# A2 never-pass Vehicle (224) + Ped (227) — triase fixture

Worker host, HEAD `16b9313`. ADB mati: dokumen ini hanya membaca
`proposals/AUDIT-SISA.md`, `device-test/RESULTS.md`, proposal
`proposals/pedvehicle/01..10`, dan header/kode fixture
`test_wave12/13/14/17.cpp`. Tidak ada file bersama/source/adapter
yang diubah, tidak commit, tidak perangkat. Semua patch di bawah
adalah **draft untuk integrator**, belum diterapkan dan BELUM
TERBUKTI di perangkat.

## 1. Set A2 persis (TERAMATI, dihitung ulang dari ledger + DT_TEST)

Definisi audit: adapter terdaftar dan sudah ikut run, belum pernah
lulus. Rekonstruksi persisnya cocok tiga arah:

- Pada `c9a8b13` (run wave19, verified 12.636) klaim DT_TEST atas
  baris sisa = **Vehicle 224, Ped 227** — persis A2 audit.
- Pada HEAD audit `2705d6c` klaim sisa naik ke 253/237; selisihnya
  A1 belum-run (Vehicle 29 wave20, Ped 10 wave21 pedvehicle/07).
- Pada HEAD sekarang `16b9313` klaim sisa 310/245 (gelombang host
  batch sesudah audit menambah klaim/varian), verified tetap
  12.636. Simbol A2-nya sama; yang bertambah hanya klaim baru
  belum-run. Jangan menulis adapter generik kedua untuk set ini.

Dekomposisi A2 menurut file klaim (TERAMATI):

| Set | Jumlah | Sumber klaim | Varian belum-run yang sudah tertulis |
|---|---:|---|---|
| Vehicle inti | 189 | `test_wave14.cpp` (412 simbol, 223 ever-pass) | mode-3 `_x` per simbol (189 case) |
| Vehicle air | 35 | `test_wave17.cpp` grup `pedvehicle_water_train` (CWaterLevel 29 + CTrainDoor 6, 7 case berkelompok) | tidak ada |
| Ped inti | 95 | `test_wave12.cpp` sisa terdaftar (CPed 40, CPlayerPed 17, CPopulation 12, CPedIntelligence 12, CGroupEventHandler 10, CPedGroupIntelligence 4) | `_v`/`_w` lama, sudah run |
| Ped sisa | 132 | `test_wave13.cpp` sisa terdaftar | mode-3 `_x` hanya 47 klaster berakar teramati |

Per kelas Vehicle-189: CVehicle 57, CAutomobile 30, CBike 21,
CHeli 13, CTrain 12, CTrailer 11, CBoat 10, CBmx 9,
CMonsterTruck 9, CQuadBike 9, CPlane 8.
Per kelas Ped-227 terbesar: CPed 40, CClothesBuilder 25,
CPedGeometryAnalyser 20, CPlayerPed 17, CPedAttractorManager 13,
CPedIntelligence 12, CPopulation 12, free-function 11,
CGroupEventHandler 10, CPedAttractor 8, CPedIK 6, CClothes 6.

Riwayat run (TERAMATI dari header fixture + RESULTS.md):

- Vehicle wave14 r19: 803 case, 218 pass / 62 fail / 517 crash /
  6 timeout; 189 never-pass = **169 crash-only, 18 fail-only,
  2 timeout**. Jadi masalah dominan crash fixture/state, bukan
  beda nilai. RESULTS wave19: vehicle 218/803, masih crash-heavy.
- Ped wave12 r13: 136 never-pass saat itu = 88 crash, 40 timeout,
  8 fail; gelombang berikutnya menyelamatkan sebagian sampai sisa
  95. Wave13 awal: hanya 40/351 simbol lulus varian mana pun.
  Timeout Ped jauh lebih besar porsinya daripada Vehicle —
  keluarga loader/population/process, bukan sekadar deref liar.
- D0 deleting-dtor **tidak** termasuk A2 (sengaja dikecualikan
  wave12–14: membebaskan slot fixture). Jangan hitung sebagai
  target triase ini.

## 2. Pengelompokan penyebab dugaan

Label: TERAMATI = ada diff/log/header run; INFERENSI = dibaca dari
badan reversed + fixture, belum ada bukti perangkat per simbol.

### 2.1 Seeding fixture (terbesar, terutama crash-only)

1. **Lane liar dari buffer multi-view** (TERAMATI Ped, INFERENSI
   Vehicle): `ms_modelInfoPtrs[i]` semua menunjuk entBuf, sehingga
   lane col-model `modelInfo+0x30` berisi byte seed lain —
   `CPedGeometryAnalyser::ColModelOf` (20) membaca pointer liar.
   Pola sama: satu selfKind-4 melayani dua layout
   CPedAttractor/CPedAttractorManager (8+13) dan saling menimpa
   SArray dataPtr; `CEntityScanner::Clear` membaca buffer C2dEffect
   sebagai node CReference. Ketiganya sudah ditambal mode-3 wave13
   (47 `_x`), belum run.
2. **Clump/frame/hierarchy tidak koheren** (INFERENSI, proposal
   03/05/08): clump multi-view tanpa atomic/material/skin/hierarchy
   terhubung; frame ped semua menunjuk buffer yang sama tanpa
   quat/std-keyframe per frame. Menjelaskan crash ctor/dtor
   subkelas kendaraan (clone/destroy clump hidup), CPedIK (6),
   clothes builder (25), bone/head/LOS, component/upgrade atomic
   heap (AddUpgrade/CreateReplacementAtomic dkk).
3. **Self/argumen bukan slot pool asli atau kelas salah**
   (TERAMATI sebagian): argumen kendaraan generik CAutomobile
   membuat rantai tow/train berjalan ke lane pintu (2 timeout
   wave14, ditambal `_v`); self Ped bukan slot pool sehingga
   handle-arithmetic ctor/dtor/save tidak terwakili (proposal 03
   S8); member grup kosong mencapai `IsPlayer(nullptr)`/
   `RegisterReference(nullptr)` (5 membership, ditambal mode-3).
4. **Seed pemicu tidak pernah menyalakan cabang** (INFERENSI,
   proposal 01 §3–4, 02, 06): model hampir selalu 400/type 0;
   health/bomb/alarm/winch/fire/passenger/component tidak di-sweep.
   Ini bukan penyebab crash, tapi penyebab *pass semu* dan fail
   yang tidak diskriminatif: cabang plane/heli/boat/bike/train/
   siren/law tidak terlatih.
5. **Retained-seed lane** (TERAMATI, fail-only Vehicle): diff
   adalah byte seed yang dipertahankan orig vs ditulis rev —
   pitch roda `@0xA44` orig=0xCD (seed 0.1f),
   `ProcessBoatControl` lastImmersion, ctor CVehicle `@0x522`
   TargetCoors.y tidak diinisialisasi orig. Ini lane fixture,
   bukan bug source; mode-3 sudah menolkan sebagian lane-nya.

### 2.2 State global (false-fail + crash antar-sisi)

1. **Global orig-only tidak di-reset/snapshot** (INFERENSI daftar
   proposal 01 §2): CCarCtrl counts, CStats, CClock, CWeather,
   CCullZones, CRopes, g_fxMan/g_fx, g_surfaceInfos,
   CStreaming::ms_aInfoForModel, CPopulation, CGarages, MI_*
   upgrade, ms_linkedUpgrades/ms_compsUsed, MobileSettings,
   mod_HandlingManager, dsb. Mutasi sisi orig dilihat sisi rev
   (false fail) atau menutupi beda nyata. Bukti pola ini nyata:
   sector/repeat/LOD list CWorld + ThePaths harus dinolkan per sisi
   di `_w` karena mutasi ProcessControl/Add bocor antar-sisi
   (TERAMATI header r18).
2. **Global bersama satu salinan** (TERAMATI proposal 04, khusus
   air): simbol asm-label/extern tanpa definisi reversed resolve
   ke salinan original yang sama untuk kedua sisi
   (TempVertexBuffer, gpWaterTex, CWorld::Players jalur orig,
   pool Train). Seed dua-sisi untuk global bersama mengukur
   fixture, bukan fungsi; pola wajib seed→orig→snapshot→seed
   ulang→rev→banding. Ini kandidat utama 35 water/train-door
   belum lulus meski klasifikasinya "bisa" (04: 59 bisa/37
   parsial/2 tidak dari 98).
3. **Static-local persisten** (INFERENSI proposal 01 §7):
   ProcessWheel/ProcessBikeWheel bBraking/bDriving/
   bAlreadySkidding tidak di-reset antar sisi/iterasi; urutan
   orig→rev bisa mengubah hasil rev.
4. **Rope/winch registry kosong** (INFERENSI proposal 01 §1):
   tanpa rope terdaftar untuk `(uint64)this+1`, FindRope=-1
   berisiko deref `aRopes-0x340` di kedua sisi (5 fungsi RopeOf/
   winch). Mode-3 membersihkan registry kecuali keluarga winch,
   tapi belum mendaftarkan rope yang valid.
5. **Track/stasiun train belum di-seed** (TERAMATI r19): timeout
   train bertahan di `_w` meski StationDist/TotalLengthOfTrack
   di-seed; pTrackNodes/NumTrackNodes/gbModelViewer belum pernah
   di-seed. Mode-3 menambah lane gbModelViewer + TrainType=1,
   belum run.

### 2.3 Deviasi reversed nyata (kecil tapi terbukti polanya)

Sudah terbukti dan terfix dari A/B keluarga ini (TERAMATI):
CVehicle ctor TimeToGetToNextLink 0→1000, flag fisik bit 28,
CanPedStepOutCar cabang terbalik, ApplyBoatWaterResistance offset
vecMoveResistance, CPed::CanBeDeleted bit 8, SetLook mask 0x600,
DestroyCarMelee urutan atan2. Artinya sebagian fail-only memang
bug source, bukan fixture.

Kandidat belum terbukti — mode-3 `_x` memang dibangun untuk
mendiskriminasi, **jangan fix source sebelum hasil `_x`**:

- `CanPedEnterCar`: upZ=1 cepat orig=0 rev=1; dugaan kondisi
  `|upZ|<=0.1` INFERENSI satu lane. `_x` upZ {0.2,-0.2,0.1,-0.1}.
- `GetPlaneGuns/OrdnancePosition`: orig x=2.3 cocok lane
  structure m_positions[13], rev membaca dummy model-info+0x6D8.
  `_x` seed posisi structure (100+j,200+j,300+j) agar x menyebut
  indeksnya.
- `ScanAndMarkTargetForHeatSeekingMissile`: orig nullptr vs rev
  argumen — stub BELUM TERBUKTI. `_x` argumen nullptr.
- `AddSingleWheelParticles`: orig=-1 rev=1 (uint32, tidak
  dimask). `_x` col-point nullptr.
- `DoHead/TailLightEffect`: lane disabled cocok; all-zero + malam
  tetap orig=0 rev=1; kandidat gate byte lights-on 0x720=0x0F.
  Mode-3 menolkan byte itu. (Juga: return bool tapi Entry
  flags=16 void di proposal 01 §6 — cek flags saat ini sebelum
  menyimpulkan; bila masih void, return tidak dibandingkan.)
- `InitHelis`: orig tidak menolkan 0x6C yang di-memset rev;
  extent BELUM TERBUKTI, `_v` mengisi 0xA5 sebagai diagnostik.

### 2.4 Gate / empty-state (parsial & tidak-bisa — jangan dikreditkan)

Klasifikasi proposal pedvehicle atas keluarga yang sama
(TERAMATI sebagai klasifikasi, bukan hasil run): 01 CVehicle
26 langsung/81 parsial/26 tidak; 02 automobile 30/48/23;
03 ped-core 37/62/16; 05 geometry-clothes 45/41/5;
06 bikes-special 31/60/5; 08 aircraft-boat 38/50/3;
10 groups-scanners inti 62/46/4. Jadi mayoritas A2 secara desain
hanya terjangkau subset cabangnya di harness isolasi.

Klaster gate/empty-state yang pass-nya **tidak** membuktikan
perilaku fungsi (tetap `reversed` atau label parsial eksplisit):
Render/PreRender/SetupRender (Vehicle 18 nama Render/Draw),
ProcessControl/ProcessAI orkestrasi (34 nama Process* Vehicle,
13 Ped), BlowUpCar/Teleport/generation/spawn populasi,
FillVehicleWithPeds, clothes texture-DB/file (CClothesBuilder 25
+ CClothes 6; butuh PLAYER.IMG/CLOTHES.DAT + streaming),
decision/ped-type file loader (timeout Ped), CPopulation
generation (12), water render dispatch/detail (GL/RW; 14 dari 35
air bernama Render), projectile/weapon-hit, scan sector dunia
hidup. Empty-sector/empty-list lane (mis. DoBladeCollision `_w`)
hanya membuktikan dunia kosong.

## 3. Urutan perbaikan fixture termurah

Prinsip: yang sudah tertulis dan belum run dulu (nol kode), lalu
split, lalu seed satu lane, lalu global, lalu fixture baru.
Estimasi hasil BELUM TERBUKTI semua; jangan janjikan angka.

0. **Run varian yang sudah ada** (butuh ADB, nol kode): 189 `_x`
   Vehicle + 47 `_x` Ped. Ini satu-satunya langkah yang bisa
   memisahkan §2.3 (deviasi nyata) dari §2.1/2.2 tanpa menulis
   apa pun. Urutan grup: `_x` Ped dulu (akar teramati, 47),
   lalu `_x` Vehicle per kelas (CVehicle 57 dulu).
1. **Pecah 7 case water/train-door berkelompok** jadi per-simbol
   (35 simbol; pola wave12–14). Sekarang satu crash memblokir
   sampai ~16 simbol dan tidak terlihat simbol mana yang sehat.
   Murni mekanis, tanpa mengubah seed.
2. **Terapkan pola global-bersama §2.2.2 ke water** sebelum
   mengubah seed apa pun: seed→orig→snapshot→seed ulang→rev.
   Tanpa ini hasil water tidak bisa ditafsirkan.
3. **Retained-seed lane**: nolkan lane seed yang terbukti
   dipertahankan orig (pitch, lastImmersion, TargetCoors) di
   varian berikutnya, atau kecualikan lane itu dari banding
   dengan catatan per lane. Jangan mask membabi buta — lane yang
   sama bisa menyembunyikan deviasi nyata (§2.3).
4. **Reset/snapshot global daftar proposal 01 §2** yang murah
   (skalar/tabel kecil: CCarCtrl counts, CClock, CWeather,
   MI_*, MobileSettings, static-local ProcessWheel `_ZZ...`),
   per sisi, di seedGlobals. Tabel besar (streaming/population)
   belakangan.
5. **Seed satu lane yang sudah teridentifikasi**: rope valid
   untuk keluarga winch (§2.2.4), pTrackNodes/NumTrackNodes
   train (§2.2.5), weaponinfo per tipe + slot senjata dan
   task-manager berujung null untuk Ped (proposal 03 S2/S4 —
   membuka holding/hand-signal/conversation/weapon keluarga),
   hierarchy palsu ID→index + matrix tulang (S6, bone/IK/LOS).
6. **Sweep model/type/state pemicu** (proposal 01 §3–4) sebagai
   varian kaya terpisah, bukan mengganti seed dasar: ini menaikkan
   makna pass, bukan jumlah pass.
7. **Fixture clump/hierarchy/frame koheren** (mahal): atomic +
   material + skin + frame per tulang. Membuka ctor/dtor subkelas,
   clothes builder, component atomic. Kerjakan hanya bila langkah
   0–5 menunjukkan klaster ini memang sisa terbesar.
8. **File staging** (water.dat/tracks*.dat/CLOTHES.DAT dari cache
   ke files-dir app, jangan ubah cache) untuk loader; dan
   **GL/RW hidup** terakhir. Klaster §2.4 yang tetap gate-saja
   sesudah itu: catat alasan, tetap `reversed`.

## 4. Draft patch adapter per kelompok (belum diterapkan)

Jangkar kode saat ini: `test_wave14.cpp` seedGlobals:656,
seedVariant1:1615, seedVariant2:1734, seedVariant3:1833;
`test_wave13.cpp` enrichSide:1339, mode-3 di enrichSide ±1426,
case `_x` mulai ±5681; `test_wave12.cpp` enrichSide:938;
`test_wave17.cpp` namespace water_train:3330, case 3667–4421.
Nama simbol global data turunan Itanium wajib diverifikasi nm
sebelum integrasi (peringatan proposal 08/09).

### 4.1 Water/train-door: split + global bersama (langkah 1–2)

```cpp
// DRAFT: ganti 7 DT_TEST berkelompok pedvehicle_water_train
// menjadi per-simbol, pola sama seperti veh_w14_e<i>.
// Badan case tidak berubah; hanya registrasi dipecah agar
// crash satu simbol tidak memblokir simbol lain dalam grup.
// Lalu bungkus tiap panggilan dengan pola global bersama:
//   seedShared(); callOrig(); snapO = snapshotShared();
//   seedShared(); callRev();  snapR = snapshotShared();
//   expectEq(snapO, snapR);   // bukan seed dua sisi sekaligus
// seedShared = TempVertexBuffer/counter, gpWaterTex/gpSeaBedTex,
// WaterColor, AlphaMain, TextureShift*, currArea (proposal 04 §1).
```

### 4.2 Vehicle global reset + rope + train track (langkah 4–5)

```cpp
// DRAFT di seedGlobals (test_wave14.cpp:656), per sisi:
// reset skalar murah dari daftar proposal 01 §2; globPtr
// opsional seperti pola yang ada (missing = snapshot nol).
for (const char* g : {"_ZN8CCarCtrl16NumParkedCarsE", /* ... */
                      "_ZN6CClock12ms_nGameClockE"})
    if (unsigned char* p = globPtr(origSide, g))
        std::memset(p, 0, 8); // ukuran per simbol, verifikasi nm

// DRAFT di seedVariant3 (test_wave14.cpp:1833), keluarga winch:
// daftarkan rope valid alih-alih hanya membersihkan registry.
if (has("Winch") || has("Rope"))
    if (unsigned char* p = globPtr(origSide, "_ZN6CRopes6aRopesE")) {
        // stride 0x340; height +0x2E8, picked +0x2F0 (proposal 01)
        put<uint64_t>(p, 0x300, (uint64_t)self + 1); // registry key
        put<float>(p, 0x2E8, 5.0f);
        put<uint32_t>(p, 0x2F0, 0);
    }

// DRAFT train: seed pTrackNodes/NumTrackNodes sintetis
// (rantai node lurus, StationDist konsisten) di seedVariant3
// untuk has("Train"); tanpa ini timeout §2.2.5 tidak teruji.
```

### 4.3 Ped weapon/task/hierarchy (langkah 5)

```cpp
// DRAFT di enrichSide mode>=3 (test_wave12.cpp:938 /
// test_wave13.cpp:1339), hanya klaster terkait:
// S2: task-manager primary/secondary berujung null (bukan
//     self-chain), event-group kosong.
// S4: tabel CWeaponInfo per tipe yang dipakai (slot +0x14,
//     model +0xC/+0x10) + 13 weapon slot + current/delayed.
// S6: RpHAnimHierarchy palsu: peta ID->index + array matrix
//     tulang deterministik; frame per tulang, bukan satu
//     buffer bersama aux+0x800 untuk semua frame.
// Offset persis dari header source/ (proposal 03 kode S);
// jangan salin offset dari dokumen ini tanpa cek header.
```

### 4.4 Sweep pemicu (langkah 6, varian baru, bukan ubah seed dasar)

```cpp
// DRAFT varian _y di atas mode-3, iterasi = indeks sweep:
// modelIndex {400,407,416,425,441,447,457,464,476,487,497,
//             520,523,548,564,576,596}
// vehicleType {0,3,4,5,6,9,11}; health {0,100,249,250,300,
// 649,650,1000}; BombOnBoard {0..4}; WinchType {0,1,3}.
// Satu dimensi per iterasi agar fail menunjuk pemicunya.
// (Daftar proposal 01 §3-4.)
```

### 4.5 Yang sengaja tidak di-draft

- Fix source untuk kandidat §2.3 sebelum hasil `_x` — semua
  INFERENSI satu lane.
- Registrasi gate-saja untuk klaster §2.4 (render/process/
  generation/clothes-file/water-render) demi menaikkan verified:
  pass any-variant menaikkan ledger, jadi bukti parsial harus
  dilabeli parsial atau tidak didaftarkan (preseden proposal
  02/06/08).
- D0 deleting-dtor: tetap dikecualikan.

## 5. Kesimpulan triase

A2 Vehicle+Ped bukan kekurangan adapter: 451 simbol sudah
terdaftar, 236 di antaranya sudah punya varian mode-3 belum-run.
Penyebab dominan dugaan adalah seeding fixture (crash-only
169/189 Vehicle) dan state global bersama/tidak di-reset
(water 35, daftar proposal 01), disusul gate/empty-state yang
secara desain parsial (mayoritas klasifikasi proposal), dan
deviasi reversed nyata yang kecil tapi terbukti ada polanya
(fail-only + kandidat diskriminasi `_x`). Langkah termurah
berikutnya bukan kode baru: run 236 varian `_x` saat ADB kembali,
pecah case water, lalu tambal seed per klaster dari hasil run itu.
