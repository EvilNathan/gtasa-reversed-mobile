# 08 — COLLISION-CORE: draft adapter A/B (CCollision + CColModel)

Worker 8/10, slice SAVELOAD+ENTITY/COLLISION/WEAPONS/AI. Proposal saja:
tidak ada file bersama yang disentuh, tidak commit/push, tidak perangkat.
Draft kode: `08-collision-core.cpp` di folder ini (8 `DT_TEST`, lolos
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host melawan
`device-test/native/framework.h`; **belum** dijalankan di perangkat,
belum masuk `cases.inc`).

## Cakupan

Ledger `ledger/functions-arm64.csv`, `subsystem=Collision`,
`status!=verified`, `class ∈ {CCollision, CColModel}` = **37 baris**
(CCollision 23 + CColModel 14; ctor/dtor C1/C2/D1/D2 adalah alias
alamat sama, dihitung sebagai baris ledger masing-masing).
Primitif murni (sphere/box/line/triangle tests dll.) sudah verified
lewat `device-test/native/tests/test_collision.cpp` — draft ini
menambah level model: konstruksi `CColModel`/`CCollisionData`
sintetis (sphere/box/line/disc/triangle) + `Process*`/`Test*` di
atasnya. Di luar cakupan worker ini: `CCollisionData` (12),
`CColStore` (22), `CColAccel` (11), `CCollisionPlugin` (2),
`CTempColModels` (1), free functions (10) — total Collision
belum-verified 95, verified 53.

## Ringkasan klasifikasi

| Kelas | Jumlah | Arti |
|---|---|---|
| **bisa-A/B** | **23** | state sintetis penuh di adapter, output/side-effect terbanding (pointer dinormalisasi) |
| **parsial** | **12** | hanya sebagian jalur, atau butuh seed global/entity/sector di kedua sisi |
| **tidak-bisa** | **2** | butuh state game/streaming hidup, atau orig UB |
| Total | 37 | |

Draft .cpp mengklaim 26 baris dalam daftar `DT_TEST` (23 bisa +
`AllocateData(int)`, `SphereCastVsEntity`, `SphereCastVsCaches`
yang parsial). `Init`/`Shutdown` dipakai sebagai bracket tapi
**sengaja tidak diklaim** — lihat catatan verified di bawah.

## Temuan kunci (dari source/)

1. **Cache LRU triangle-planes adalah prasyarat tersembunyi.**
   `CCollision::CalculateTrianglePlanes(data)` (dipanggil internal
   oleh Test/ProcessLineOfSight, ProcessVerticalLine,
   ProcessColModels, SphereCastVsEntity, SphereVsEntity) berjalan
   di atas `ms_colModelCache`. Di proses test yang belum di-init,
   cache itu BSS-nol dan panggilan triangle pertama akan
   men-deref link null. Solusi draft: bracket tiap case yang bisa
   menyentuh triangle dengan `CCollision::Init()`/`Shutdown()`
   orig+rev (Init juga menjalankan `CColStore::Initialise` —
   alokasi pool+quadtree, tanpa IO file menurut `ColStore.cpp`;
   Shutdown membebaskannya; case berjalan forked jadi side-effect
   global mati bersama child). Alternatif seed manual struct
   `ms_colModelCache` (0x68) butuh simbol data yang ekspornya
   BELUM TERBUKTI.
2. **Cleanup wajib unlink dulu.** Link LRU tetap menunjuk
   `CCollisionData` twin; membebaskan twin sebelum
   `CCollision::RemoveTrianglePlanes(data)` membuat eviction/
   Shutdown menyentuh memori bebas. Draft punya helper
   `unlinkPlanes()` (resolve via `origFn`/`revFn` langsung agar
   tidak mengklaim simbol di tiap case).
3. **Alokasi aman dibandingkan isinya, bukan alamatnya.**
   `CMemoryMgr::Malloc/Free` tail-jump ke libc `malloc/free`
   (TERAMATI, `MemoryMgr.h`), jadi array hasil `malloc` adapter
   boleh dibebaskan sisi mana pun, dan twin orig/rev dibangun
   independen lalu dibandingkan ternormalisasi: counts, flag bits,
   isi array/plane, nullness pointer, offset pointer-dari-base
   untuk single-alloc. Pengecualian byte tak-terinisialisasi:
   `m_modelSec` di `AllocateData()` (memset hanya 0x50 dari 0x58),
   field shadow/`m_modelSec`/flag bit 1–2 data di
   `AllocateData(6-arg)`, seluruh isi `AllocateData(int)`, dan
   `m_sphereBound` sesudah ctor `CColModel` (preseden yang sama
   dengan A/B ctor `CBoundingBox` yang sudah verified: bandingkan
   box saja).
4. **Tabel surface nol di kedua sisi.** `g_surfaceInfos` tidak
   pernah di-load di proses test, jadi `IsSeeThrough`/
   `IsShootThrough` false untuk surface id 0..208 (array 209).
   Jalur filter see/shoot-through hanya teruji bila bit-nya
   di-seed di kedua sisi (bit 12/13 dari u32 di
   `g_surfaceInfos+0x90+id*0xC+2`, dari layout `SurfaceInfo_t`;
   ekspor simbol `g_surfaceInfos` BELUM TERBUKTI — guard null).
   Surface id ≥209 membaca keluar tabel: jangan dipakai.
5. **`SphereVsEntity` orig rusak/UB** (catatan di `Collision.cpp`:
   argumen sphere tidak pernah dibaca sesudah entry, yang diuji
   sisa register/stack). Jalur utama tidak-bisa di-A/B; A/B
   early-return saja (flag collision mati / extra-ignore) tidak
   boleh menaikkannya ke verified.
6. **Quirk yang harus dipertahankan di adapter** (semua TERAMATI
   di source): dtor tidak men-null-kan `m_pColData`;
   `operator=` tidak menyalin level/flag; `ProcessVerticalLine`
   mengabaikan `bShootThrough`; `SphereCastVsCaches` tidak
   me-reset `*numOutEntries`; cap cache `gNumColCacheEntries >
   0x62`; `ProcessColModels` cap titik di indeks 30 (siapkan
   ≥32 slot `aColPoints`, ≥16 `aColPoints2`/`aFloats`), fase
   disc menimpa `disk.m_vecCentre.z = aFloats[i]`;
   `CheckCameraCollision*` menerima "big sphere" menyamar
   sebagai `CColBox*` (centre +0x00, radius +0x0C).

## Tabel per fungsi

### CCollision (23)

| Addr | Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|---|
| 0x39C2C0 | `Init()` | parsial | Struktur cache (48 link, urutan free-list) hanya terbanding ternormalisasi bila simbol `ms_colModelCache` ter-resolve; side-effect `CColStore::Initialise` (pool/quadtree) tak terbanding. Di draft dipakai sebagai bracket, tidak diklaim. |
| 0x39C374 | `Shutdown()` | parsial | Hanya aman sebagai pasangan sesudah `Init()` (tanpa itu `CColStore::Shutdown` men-deref pool null). Terbanding: planes terlepas, `m_pStore` null. Tidak diklaim. |
| 0x39C3D8 | `Update()` | bisa | Bare `ret`; A/B trivial, bukti lemah secara inheren. |
| 0x39C3DC | `SortOutCollisionAfterLoad()` | **tidak-bisa** | Posisi `TheCamera+0x9A0` + `CColStore::LoadCollision` + `CStreaming::LoadAllRequestedModels` — memicu streaming/file game. |
| 0x39C40C | `CalculateTrianglePlanes(CColModel*)` | bisa | Model sintetis + bracket Init; model null tidak dicek orig (jangan diuji). |
| 0x39C41C | `CalculateTrianglePlanes(CCollisionData*)` | bisa | Termasuk LRU hit (planes tak realokasi) dan eviction entri ke-49, teramati tanpa membaca struct cache. |
| 0x39C564 | `RemoveTrianglePlanes(CColModel*)` | bisa | Termasuk no-data/no-planes no-op. |
| 0x39C5D8 | `RemoveTrianglePlanes(CCollisionData*)` | bisa | Jalur planes-ada-tapi-link-null crash di orig — jangan dibuat. |
| 0x39E998 | `TestLineOfSight(...)` | bisa | Model sintetis sphere/box/triangle, matriks identitas/rotasi/translasi; filter surface lihat temuan 4. |
| 0x39EC3C | `ProcessLineOfSight(...)` | bisa | + `CColPoint`/`dist` sentinel, delta `ms_iProcessLineNumCrossings` kedua sisi. |
| 0x39F24C | `ProcessVerticalLine(...)` | bisa | + `CStoredCollPoly` out dan varian nullptr; `bShootThrough` diabaikan orig. |
| 0x39F854 | `ProcessColModels(...)` | bisa | Semua fase: sphere A vs sphere/box/tri B, line/disc A, sphere B vs tri/box A, `bDoMultiplePoints`, jalur sections (`m_useColModelSections`+`m_modelSec` sintetis 1 section). Cap 128/64/600 tak wajib. |
| 0x3A14C0 | `CheckCameraCollisionBuildings(...)` | parsial | Seed sector list + entity palsu + `FindPlayerVehicle` (Players) + `pIgnoreEntity`/scan code; jalur flyer butuh vehicle pemain palsu. |
| 0x3A1660 | `SphereCastVsEntity(...)` | parsial | Entity palsu + `gpColCache`/`gNumColCacheEntries` + `ms_modelInfoPtrs[slot]` + extras kamera 0. Draft ada. |
| 0x3A1DC4 | `IsThisVehicleSittingOnMe(...)` | bisa | Murni baca offset (+0x734 type, +0x9B0/+0xB08 kontak), termasuk null. |
| 0x3A1E64 | `CheckCameraCollisionVehicles(...)` | parsial | Seperti buildings + `speed`/`relVelCamCollisionVehiclesSqr` + state statik sitting-on yang persisten antar-panggilan di tiap lib. |
| 0x3A20C8 | `CheckCameraCollisionObjects(...)` | parsial | + `CWorld::CameraToIgnoreThisObject` (garage door check, byte info entity+0x1C4, `gCurCamColVars`). |
| 0x3A2230 | `CheckCameraCollisionPeds(...)` | parsial | Jalur kosong/filter saja. Jalur hit butuh `Scene.camera`/`ActiveCam`, hit-col-model ped (12 sphere), `AnimatePedColModelSkinnedWorld`, task-hold, `RegisterReference` — tidak realistis sintetis. |
| 0x3A23D8 | `BuildCacheOfCameraCollision(...)` | parsial | Orkestrasi Check* + `FindPlayerPed/Vehicle/Speed` + scan code + `gnLeft..gnTop`; dunia kosong bisa, terisi = gabungan parsial di atas. |
| 0x3A271C | `CheckPeds(...)` | parsial | `bCamCollideWithPeds` mati + rentang `gn*` kosong bisa; jalur hit = CheckCameraCollisionPeds. |
| 0x3A2868 | `CameraConeCastVsWorldCollision(...)` | parsial | Dunia kosong → false bisa; binary-search butuh BuildCache terisi + SphereCastVsCaches. |
| 0x3A29E0 | `SphereCastVsCaches(...)` | parsial | Cache entry sintetis di atas entity palsu (draft: hasil SphereCastVsEntity diteruskan); quirk `*numOutEntries` tak di-reset. |
| 0x3A3934 | `SphereVsEntity(...)` | **tidak-bisa** | Orig UB (temuan 5). Early-return saja tidak cukup untuk verified. |

### CColModel (14)

| Addr | Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|---|
| 0x3A45A4 | `CColModel()` C1 | bisa | Sentinel-fill; bandingkan box+level+flag byte+data null (sphereBound tak terinisialisasi). |
| 0x3A45A4 | `CColModel()` C2 | bisa | Alias C1. |
| 0x3A45D4 | `~CColModel()` D1 | bisa | Twin multiple/single-alloc + `m_deleteUncompressed`; sesudahnya hanya shell yang dibandingkan (data sudah bebas, pointer tak di-null-kan). |
| 0x3A45D4 | `~CColModel()` D2 | bisa | Alias D1. |
| 0x3A468C | `MakeMultipleAlloc()` | bisa | Blok single-alloc buatan tangan layout sama + no-op non-single. Integrator disarankan tambah sekuens `AllocateData(6)`→isi→`MakeMultipleAlloc` per sisi. |
| 0x3A4748 | `operator new` | bisa | Fake pool kedua sisi via slot `_ZN6CPools16ms_pColModelPoolE` (preseden `ms_pEventPool` di test_events); slot index/flags/firstFree/full-null terbanding. |
| 0x3A47CC | `operator delete` | bisa | Idem. |
| 0x3A481C | `operator=` | bisa | Dst terisi spec lain (jalur realloc+reuse `CCollisionData::Copy`); level/flag dst dipertahankan. |
| 0x3A4864 | `AllocateData()` | bisa | Header 0x50 terbanding; `m_modelSec` dikecualikan. Asumsi `operator new` malloc-backed untuk `free` cleanup. |
| 0x3A48AC | `AllocateData(6-arg)` | bisa | Counts/flag + offset tiap array dari base (termasuk quirk sphere array selalu menunjuk blok, yang lain null saat count 0); field tak terinisialisasi dikecualikan. |
| 0x3A4A44 | `AllocateData(int)` | parsial | Isi tak terinisialisasi by design; hanya flag + non-null + bisa ditulis yang teramati. |
| 0x3A4A80 | `RemoveCollisionVolumes()` | bisa | Seperti dtor + `m_pColData` di-null-kan. |
| 0x3A4B30 | `CalculateTrianglePlanes()` | bisa | Langsung ke `CCollisionData`, tanpa cache LRU — tanpa bracket Init pun jalan. |
| 0x3A4BC8 | `RemoveTrianglePlanes()` | bisa | Idem. |

## Kebutuhan state (seed kedua sisi, restore sesudahnya)

Semua global orig dan rev adalah salinan terpisah (prefix `rev_`),
jadi setiap seed ditulis ke **kedua** sisi. Ekspor simbol data dari
`libGTASA.so` BELUM TERBUKTI untuk nama-nama ini kecuali yang sudah
dipakai test lain (`ms_modelInfoPtrs`, `Players`, `PlayerInFocus`,
pola `CPools::ms_p*Pool`); draft mengecek nullptr dan menggagalkan
case dengan jelas, bukan crash.

| Simbol | Dipakai untuk | Status |
|---|---|---|
| `_ZN10CCollision16ms_colModelCacheE` | inspeksi cache Init/Shutdown (opsional; draft memakai bracket Init) | BELUM TERBUKTI |
| `_ZN10CCollision27ms_iProcessLineNumCrossingsE` | delta crossings ProcessLineOfSight | BELUM TERBUKTI |
| `_ZN6CPools16ms_pColModelPoolE` | fake pool operator new/delete | pola terbukti (ms_pEventPool) |
| `_Z10gpColCache`, `_Z11gpColCache2`, `_Z19gNumColCacheEntries` | SphereCastVsEntity/Caches, kamera | BELUM TERBUKTI |
| `_ZN10CModelInfo16ms_modelInfoPtrsE` | entity palsu → col model di info+0x30 | terbukti (test_events) |
| `TheCamera` (+0xC74 extras count, +0xC78 array) | IsExtraEntityToIgnore = false | nama terbukti di source |
| `g_surfaceInfos` | seed bit see/shoot-through (opsional) | nama terbukti di source |
| `_ZN6CWorld11ms_aSectorsE`, `_ZN6CWorld17ms_aRepeatSectorsE` | CheckCameraCollision* | nama terbukti di source |
| `_ZN6CWorld13pIgnoreEntityE`, `_ZN6CWorld19ms_nCurrentScanCodeE` | Check*/BuildCache | BELUM TERBUKTI |
| `_ZN6CWorld7PlayersE`, `_ZN6CWorld13PlayerInFocusE` | FindPlayerPed/Vehicle/Speed → null | terbukti (test_events) |
| `_ZN10CCollision24bCamCollideWithBuildingsE` dkk., `_ZN10CCollision29relVelCamCollisionVehiclesSqrE` | BuildCache/CheckPeds/Vehicles | nama terbukti di source |
| `_Z6gnLeft`/`_Z8gnBottom`/`_Z7gnRight`/`_Z5gnTop`, `_Z25gbTryDoubleSidedCollision`, `_Z17gPedCylinderWidth` | kamera/ped | BELUM TERBUKTI |
| `_Z23gpMadeInvisibleEntities`, `_Z24gNumEntitiesSetInvisible` + RefGuard `CReferences::pEmptyList` | jalur hit ped (parsial) | pola RefGuard terbukti (test_events) |
| `_Z29gLimitPrecisionOfBinarySearch`, `_Z44gLastRadiusUsedInCollisionPreventionOfCamera` | CameraConeCast | BELUM TERBUKTI |
| `_Z14gCurCamColVars` | CameraToIgnoreThisObject | BELUM TERBUKTI |

Entity palsu (layout dari `Entity.h`/`Collision.cpp`): buffer
≥0x100 nol, `m_pMat` +0x18 → matriks adapter, flag collision
+0x28 bit0 (visible bit7 untuk ped), `m_nModelIndex` +0x32,
scan code +0x48, type +0x5A low-3 = 1 building (menghindari jalur
special-col-model vehicle di `GetColModel`), move speed +0x68
untuk vehicles, info objek +0x1C4 untuk objects, intelligence
+0x538 untuk ped. Twin entity per sisi karena scan code/flag
dimutasi; `pEnt` di cache entry dinormalisasi ke identitas twin,
bukan alamat.

## Rekomendasi verified & langkah integrasi

1. Pindahkan draft ke `device-test/native/tests/test_collision_core.cpp`,
   regenerasi `cases.inc` dengan cara yang sama seperti case lain,
   build + jalankan di perangkat (di luar mandat worker ini).
2. Naikkan ke verified hanya 23 yang bisa-A/B bila case-nya lulus.
   `AllocateData(int)`, `SphereCastVsEntity`, `SphereCastVsCaches`
   ada di draft tapi parsial — putuskan eksplisit apakah cakupan
   draft cukup, atau tahan di reversed dengan alasan tercatat.
3. `Init`/`Shutdown` jangan dinaikkan hanya karena bracket-nya
   jalan di case lain; butuh case langsung yang membandingkan
   struktur cache + side-effect ColStore, atau tetap reversed.
4. `SortOutCollisionAfterLoad` dan `SphereVsEntity` tetap
   reversed dengan alasan di tabel ini (evidence level "Untested"
   menurut `device-test/README.md`).
5. Risiko pertama saat run: ekspor simbol data (guard akan
   menggagalkan case dengan pesan, bukan crash), `CColStore`
   Initialise/Shutdown berulang antar-case (fork memisahkan),
   dan asumsi `operator new` malloc-backed di cleanup
   `AllocateData()`.
