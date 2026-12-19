# Triase lapis-2 — rerun batch34 (HEAD 39cf671, verified 14.098)

Sumber: `~/workspace/gtasa-results/2026-12-19-batch34/*.jsonl`.
READ-ONLY; tidak ada source diubah, tidak commit, ledger/TARGET/
samptest tidak disentuh. Bukti ELF dari
`device-test/build/lib/arm64-v8a/libGTASA.so` + `libdtrev.so`
(build 2026-12-19 07:00–07:05 WIB). Triase ini tidak menaikkan
verified apa pun; fix di bawah hanya membuka lapis berikutnya
kecuali dinyatakan sebagai divergensi rev.

| Grup | Hasil | Akar lapis-2 |
|---|---|---|
| batch2+3_gameplatform | 85/85 fail | fixture: typo nama + storage rev terbelah/guard hilang |
| batch4world | 60 fail, 5 crash, 1 pass | fixture GOT/overlap/want mustahil; 8 log-hash + 5 crash BELUM TERBUKTI |
| wave50 | 9/9 fail | fixture: 5 typo data + 6 sink direct-bl orig |
| wave34 | 10 fail, 1 pass | fixture: storage rev terpisah tak di-seed; qid uninit orig |
| wave36 | 7/7 fail | fixture: slot EGL/thiz orig static by-address + rev plain |
| wave32 | 7/7 fail | fixture: thiz orig static by-address |
| wave45 | 8/8 fail | fixture: sentinel dynamic-init nol (init_array neuter) |
| wave65 | 7 fail, 1 crash | campuran: helper inline (fixture) + 2 divergensi rev/layout; sisa BELUM TERBUKTI |
| wave89 | 8/8 fail | campuran: 3 fixture want, 2 uninit-orig dilog, 1 dynamic-init, 2 divergensi rev |
| wave23 | 7 fail, 3 crash | fixture normalisasi snapshot; 3 crash BELUM TERBUKTI |

Kesimpulan: mayoritas masih fixture/setup. Divergensi rev/layout
nyata yang terbukti: wave65 UpdateRadioVolumes, wave65 adjacency
tabel radio, wave89 BulletInfo InflictDamage, wave89 sudut fog
directional (INFERENSI kuat). Sisanya di bawah.

---

## 1. batch2/3_gameplatform — 85 case, `rev global tidak resolve`

TERAMATI: semua checks=1/failures=1; fix filter relokasi lapis-1
sudah masuk, setup kini berhenti di resolusi global rev. Tabel
`kGlobs` identik 91 entri di kedua file
(`test_batch2_gameplatform.cpp:681`,
`test_batch3_gameplatform.cpp:771`). Pemeriksaan dynsym
`libdtrev.so`: 8 nama hilang yang sama di kedua file, urutan
temu:

1. `rev__ZL13apCarsToKeep` — bentuk sebenarnya
   `rev__ZL12apCarsToKeep` (typo panjang 13→12;
   `source/game/Vehicles/CarCtrl.cpp:189`). Ini yang pertama.
2. `rev__ZL16gChannelRequestQ` — tidak ada sebagai satu simbol;
   terbelah SRA jadi `.0` (8B) + `.1/.2/.3` (4B)
   (`CdStreamOsw.cpp:60`, Queue 0x18 di `CdStreamOsw.h:97`).
3. Empat guard static lokal GenerateCarCreationCoors2
   (`StoredNearestNode`, `StoredSecondNearestNode`, varian
   `IncludingSwitchedOff`) — variabelnya ada, guard-nya tidak
   (inisialisasi trivial teroptimasi).
4. `...E11UpdateCoors` — hanya `.0`/`.1` 4B; guard-nya juga
   hilang. Adapter men-seed-nya sebagai vector 12B kontigu.

INFERENSI: fixture/storage-shape, bukan bug logika rev. Adapter
memakai global itu kontigu (seed/snapshot gChannelRequestQ offset
0/8/0xC/0x10, guard=1, UpdateCoors 12B) padahal storage rev
terbelah/tanpa guard.

Fix persis (fixture, kedua file):

- Perbaiki typo `apCarsToKeep` 13→12. Jangan berhenti di situ:
  lapis berikutnya pasti gChannelRequestQ lalu guard/UpdateCoors.
- Guard rev dibuat opsional/tidak diwajibkan (sisi orig tetap
  boleh di-seed; nyatakan asimetrinya).
- Untuk gChannelRequestQ/UpdateCoors pilih salah satu dan
  buktikan: (a) seed/snapshot potongan `.0/.1/.2/.3` resp.
  `.0/.1` terpisah dengan pemetaan field yang dibuktikan dari
  disasm rev, atau (b) cegah split storage di source rev agar
  simbol kontigu tersedia. Efektivitas `__attribute__((used))`
  untuk ini BELUM TERBUKTI, jangan diklaim pasti.
- Pesan setup menyebut nama global yang gagal, bukan hanya
  `rev global tidak resolve`.

## 2. batch4world — 60 fail, 5 crash, 1 pass

TERAMATI distribusi firstFail: 27× `glob=_ZN10CStreaming13ms_imageSizesE`,
16× `glob=_ZN7CClouds12ms_colourTopE`, 5×
`glob=_ZL14entityAreaCode`, 8× `dasar log beda`, 2× model hilang
`ClearScanCodes[sink]`, 2× model hilang `FindPlayerVehicle[sink]`,
5 crash signal 11 (semua CShadows cast*), 1 pass
(`b4_cshadows_renderstoredshadows`). Setup
`test_batch4_world.cpp:1593`: check1 claim/callee, check2
resolve+overlap, check3 GOT, lalu sink.

### 2a. GOT wajib untuk global adrp (43 case)

TERAMATI: case terkait checks=3/failures=1 = gagal lapis GOT.
Simbol orig+rev ada dan sama ukuran (ms_imageSizes 0x18,
ms_colourTop 4), tapi tidak punya slot GOT JUMP_SLOT/GLOB_DAT di
kedua DSO — akses langsung adrp. Adapter mewajibkan slot GOT
untuk semua `staticLocal=false`, padahal flag itu justru berarti
"adrp langsung, tanpa GOT wajib". Audit seluruh gd0–gd5 vs
relokasi, lapis GOT berikutnya: gd0/gd1 `ms_imageSizes` lalu
`ms_interiorImageOffsets`; gd2 `CIplStore::m_onlyBB`,
`ms_imageSizes`, `ms_interiorImageOffsets`; gd3/gd4 bersih;
gd5 `ms_colourTop`, `ms_colourBottom`, `ms_horizonZ`,
`ms_HorizonTilt`, `m_fFrothIntensity`, `m_FrothCoors`. Semua
hilang slot GOT di kedua DSO.

Fix persis (fixture): tandai semua nama itu `staticLocal=true`
di grup terkait, bukan hanya nama pertama di firstFail. Lapis
sink gd0/gd1/gd2/gd5 sesudahnya BELUM TERBUKTI (belum pernah
tercapai); gd3/gd4 membuktikan setup sink bisa lolos.

### 2b. Overlap gd2 (5 case CIplStore)

TERAMATI: checks=2/failures=1, nama yang dilaporkan origName
`_ZL14entityAreaCode` = overlap, bukan resolve. Satu-satunya
overlap rev: `_ZL20numEntityIndexArrays` di rev 0x3df9a84,
ukuran deklarasi adapter 0x8 padahal simbol rev 0x4
(`IplStore.cpp:111`, int32), menabrak entityAreaCode di
0x3df9a88. Tidak ada overlap orig.

Fix persis (fixture): ukuran + snapshot numEntityIndexArrays
0x8→0x4. Sesudah itu gd2 masuk lapis GOT: sekalian tangani
m_onlyBB/ms_imageSizes/ms_interiorImageOffsets (2a).

### 2c. Want sink mustahil gd3/gd4 (4 case)

TERAMATI: `model hilang` = log orig dan rev sama persis, want
tidak tercapai. `ClearScanCodes` hanya dipanggil nextScanCode()
bila scan code == 0xFFFF (`Shadows.cpp:197-204`); seed adapter
9, jadi want mustahil di skrip dasar (storestaticshadow,
generatepolysforstaticshadow). `FindPlayerVehicle` hanya extern
di Shadows.cpp, tidak ada panggilan di TU itu
(storeshadowforvehicle, storecarlightshadow). Karena mutSink
memakai nama sama, hook mutasi/reentransi case itu juga tak
pernah terpicu pada seed sekarang.

Fix persis (fixture): seed scan code 0xFFFF bila memang ingin
menguji ClearScanCodes, atau ganti want/mutSink ke sink yang
benar-benar tercapai; untuk vehicle/car-light ganti
want/mutSink FindPlayerVehicle ke sink jalur nyata yang
dibuktikan log/source.

### 2d. Log beda hash + crash (8 + 5 case) — BELUM TERBUKTI

TERAMATI: 8 case log beda (storeshadowforpole @0,
renderstaticshadows @9, cspecialfx_render, c3dmarkers_render,
cspecialfx_render2dfxs, c3dmarkers_placemarkercone,
placemarker, placemarkerset @0; semua checks 8/failures 4).
firstFail terpotong 511 karakter sebelum sisi rev terlihat; log
memuat hash state `g[...]` panjang sehingga indeks global/fab
yang berbeda tak bisa ditentukan dari JSONL. BELUM TERBUKTI
apakah ini bug rev, seed fixture, atau normalisasi hash. 5
crash CShadows (castrealtimeshadowsectorlist,
castplayershadowsectorlist, castshadowsectorlist,
castshadowentityxy, castshadowentityxyz) juga tanpa
stack/sisi di JSONL.

Fix diagnostik persis: pesan log-beda melaporkan indeks
global/fab pertama yang hash-nya berbeda dan/atau memotong hash
agar orig vs rev sama-sama terlihat dalam batas firstFail;
crash di-rerun per case dengan pemisahan sisi/tombstone. Jangan
ubah source rev berdasar hash tak terlokalisasi.

## 3. wave50 — 9/9 fail, setup tak pernah lolos

TERAMATI: semua case 163 checks/17 failures, firstFail sama
`w50 slot GOT orig _ZN8CAESoundD2Ev`. Setup 51 sink + 30 data
slot × 2 sisi + 1 check akhir = 163; fungsi klaim tidak
dijalankan. 17 failures terurai persis: 6 sink tanpa slot GOT
orig + 5 data slot tanpa slot bernama adapter di kedua sisi
(×2=10) + 1 check akhir.

- 6 sink direct-bl orig (rev punya JUMP_SLOT):
  `CAESound::~CAESound`, `CAETwinLoopSoundEntity::~...`,
  `CAERadioTrackManager::Initialise`,
  `CAESoundManager::Initialise`,
  `CAEPedSpeechAudioEntity::StaticInitialise`,
  `CAEAudioHardware::AllocateChannels`.
- 5 data slot typo panjang nama: `CAEAudioUtility`
  14→15 (`m_sfLogLookup`), `s_pVehicleAudioSettingsForRadio`
  32→31, `s_pPlayerAttachedForRadio` 24→25,
  `s_bScannerDisabled` 17→18, `s_nScannerPlaybackState` 21→23.
  Sesudah diperbaiki kelimanya punya relokasi GOT dua sisi.
- `findGotSlots` wave50 juga tak memfilter tipe relokasi
  (beda dari fix batch2/3): risiko ABS64 ikut ter-patch,
  walau bukan penyebab 17 failure ini.

Fix persis (fixture): perbaiki 5 typo; tambah filter
JUMP_SLOT/GLOB_DAT di findGotSlots. Untuk 6 sink direct-bl
jangan sekadar required=false — itu asimetris (orig menjalankan
callee asli, rev kena recorder). Pilih jujur: (a) keluarkan
sink dari recorder di kedua sisi, jalankan callee asli dua
sisi, seed global callee, ubah want log recorder (perhatian:
want sekarang mengharapkan log `CAESound::~CAESound(...)`, dan
`CAESoundManager::Initialise` juga fungsi klaim
w50_soundmgr_init), atau (b) hook inline situs direct-bl orig.

## 4. wave34 — 10 fail, 1 pass

TERAMATI: pola utama orig `CallVoid thiz=service
mid=s_showSignInUI`, rev `NewObject class=null ctor=null`.
Adapter mengasumsikan storage bersama dan hanya men-seed dynsym
orig (`s_warGameService`, `_class`, `_ctor`, 31 slot methodID
`s_*`); asumsi itu kini salah — rev punya storage sendiri
(`rev_s_warGameService`, `rev_s_warGameService_class/_ctor`,
`rev_s_showSignInUI`, dst. via `revstor_*` asm label,
`L02WarGameService.cpp:650-655`). Rev tak ter-seed masuk
EnsureInitialized dengan class/ctor null. Pass:
w34_gs_notify_achievements. notify_conflict (@7, orig
`CallVoid thiz=service mid=s_resolveState`, rev
`thiz=null mid=null`) INFERENSI cascade yang sama.

TERAMATI sisa: notify_leaderboard qid orig 1701602628
(0x656C6544 = ASCII "Dele", sampah heap) vs rev 0. Source rev
`L01GameService.cpp:518-520` menyetel `copy->queryId = 0`
dengan komentar hanya count/scores/names terisi di orig —
orig membiarkan queryId copy tak terinisialisasi. INFERENSI:
probe adapter membandingkan field uninit orig; bukan bug rev.

Fix persis (fixture): seed storage per sisi (orig + rev) untuk
service/class/ctor dan seluruh 31 methodID; runSide me-reset
service sisi yang berjalan; probe return membaca storage sisi
terkait; `s_event_globalThiz` diperlakukan per sisi/by-address
(adapter kini hanya seed rev nullptr); probe leaderboard
memasker qid (jangan bandingkan uninit, jangan hapus `=0` rev
demi meniru uninit).

## 5. wave32 — 7/7 fail

TERAMATI: semua `w32 global war_media tidak ter-resolve`,
checks=1. Yang hilang hanya `s_event_globalThiz` sisi orig:
orig tidak mengekspor nama plain itu (static di 0x8B60C0), rev
punya `rev_s_event_globalThiz`. Global lain ada dua sisi.
Framework menyediakan `c.origAt<T>(addr)`/`c.revNamed<T>()`.

Fix persis (fixture): ambil thiz orig
`c.origAt<void**>(0x8B60C0)`, bukan `c.orig("s_event_globalThiz")`;
pesan setup menyebut global spesifik. Bukan bukti bug rev.

## 6. wave36 — 7/7 fail, resolve berlapis

TERAMATI: semua firstFail hanya `s_initEGL`, checks=1. Empat
slot EGL orig static tak ter-ekspor: `s_initEGL` 0x8B79B0,
`s_makeCurrent` 0x8B79B8, `s_unMakeCurrent` 0x8B79C0, `s_swap`
0x8B79C8; rev plain `rev_s_initEGL` dst. ada. Lapis berikutnya:
(1) setup meminta `s_event_globalThiz` orig plain padahal
static 0x8B60C0; (2) `seedGlobal` meminta rev mangled
(`_Z15lastGamepadType` → dicari `rev__Z15lastGamepadType`,
tidak ada) padahal rev plain (`rev_lastGamepadType`); pola sama
untuk semua global seedGlobal yang diperiksa.

Fix persis (fixture): seed empat slot EGL orig by-address
0x8B79B0/0x8B79B8/0x8B79C0/0x8B79C8 + rev plain; thiz orig
by-address 0x8B60C0; seedGlobal memakai rev plain atau daftar
kandidat nama rev dan seed semua salinan relevan.

## 7. wave45 — 8/8 fail, sentinel nol

TERAMATI: semua `model hilang` (log dua sisi sama, want tak
tercapai); semua sentinel pointer adapter terbaca null dua sisi
(pipe=null, RxHeapAlloc(null,...), slot platform null, INSTANCE
null, ltm=null). Sentinel didefinisikan via fungsi non-constexpr
`sent()` (`test_wave45.cpp:266-297`), jadi `kPipeTrans`/`kLtm`/
`kGlobalsSentinel` di .bss bergantung dynamic initialization,
padahal `.init_array` libdtrev.so di-neuter neuter_init.py.
Adapter lain yang memakai reinterpret_cast langsung dapat
constant initialization. Pola `sent()` sama ada di
`test_wave46.cpp:329` dan `test_wave47.cpp:315` (di luar slice,
wajib diaudit).

INFERENSI kuat: akar wave45 sentinel dynamic-init tetap 0,
bukan bug RwIm3D rev dan bukan divergensi.

Fix persis (fixture): jadikan `sent` constexpr atau definisikan
sentinel langsung `reinterpret_cast<void*>(uintptr_t(0x...))`;
audit wave46/47. Hasil A/B sebenarnya sesudah fix masih BELUM
TERBUKTI (selama ini dua sisi sama-sama sentinel null).

## 8. wave65 — 7 fail, 1 crash

### 8a. Helper ter-inline (retune_pause, start4, display)

TERAMATI: `model hilang IsRadioOn(RADIO)->1` /
`IsVehicleRadioActive(RADIO)->1` = log dua sisi sama, want
recorder tak muncul. Disasm orig CheckForStationRetuneDuringPause
0x47B990: logika IsRadioOn ter-inline (active station +0xE9,
status +0x68, pending/retunes langsung), tidak ada call.
Source rev se-TU kecil, compiler rev juga meng-inline. Slot GOT
IsRadioOn ada dari TU lain tapi recorder tak terpanggil dari
claim yang meng-inline. Pola sama IsVehicleRadioActive di
Display (settings via
StaticGetPlayerVehicleAudioSettingsForRadio + RadioType).

Fix persis (fixture): jangan wajibkan log recorder helper
ter-inline; steer perilaku asli lewat field fixture (status,
pending, retunes, prevRetunes; resp. settings + RadioType);
hapus want/absent substring recorder mustahil, pertahankan
assert state/sink lain. Jangan paksa noinline hanya di rev
(asimetri).

### 8b. UpdateRadioVolumes — divergensi rev TERAMATI

TERAMATI: skrip effects-nol bass2, log @2 orig
`IsAmbienceRadioActive(ENGINE)->0`, rev
`GetMusicMasterScalingFactor(HARDWARE)->0x3F800000`. Source rev
(`AERadioTrackManager.cpp:487`) memanggil GetEffects lalu selalu
GetMusic, baru cek `effects > 0 && music > 0`. Disasm orig
0x47D280 mengonfirmasi: sesudah GetEffects (bl 0x47D308) ada
`fcmp s0,#0; b.le 0x47D38C` (0x47D30C-314) melewati GetMusic
(0x47D320) langsung ke IsAmbience; dan di jalur duck orig
memanggil ulang GetEffects+GetMusic (0x47D348/354) untuk rasio
ducking, sedangkan rev memakai ulang variabel.

Fix persis (source rev): samakan struktur evaluasi dengan
orig — panggil effects; hanya panggil music bila effects > 0;
duck hanya bila music > 0; di jalur duck panggil ulang
effects/music untuk `20*log10(effects/music)-9`. Jangan ubah
adapter menutupi perbedaan urutan ini.

### 8c. Concat station 12 — adjacency tabel radio TERAMATI

TERAMATI: orig `GetRandomNumberInRange(0,59)`, rev
`(0,1050049039)`; 1050049039 = 0x3E967A0F, bit float ±0,29.
Tabel rev berdimensi [12] (gRadioNumMusicTracksPerStation,
gRadioMusicTracks[12][31], Intros/Outros[12][31][2]); station
12 membaca di luar dimensi. Adjacency orig:
gRadioNumMusicTracksPerStation 0x8827D0 (0x30) tepat diikuti
gRadioMusicTracks 0x882800 (0x5D0), Intros 0x882DD0 (0xBA0),
Outros 0x883970 (0xBA0), lalu gnTalkRadioShowLengthsMs
0x884510 — indeks [12] membaca gRadioMusicTracks[0][0] = batas
59. Adjacency rev beda: rev_gRadioNumMusicTracksPerStation
0x3cd9870 (0x30) diikuti rev_gRadiusScalarForLengthToVehicle
0x3cd98A0, jadi [12] membaca bit float radius scalar sebagai
int; urutan tabel rev juga tak sama dengan orig.

INFERENSI: masalah layout/adjacency data rev yang teramati lewat
perilaku out-of-dimension station 12; perilaku orig sendiri
bergantung adjacency .data. Fix pilih dan nyatakan bedanya:
(a) source — definisikan tabel terkait dalam satu layout
berurutan meniru adjacency orig, termasuk simbol sesudah Outros
bila jalur station 12 membacanya; atau (b) adapter — redirect
semua tabel terkait ke storage fabrikasi kontigu berurutan +
isi row-12 adjacency orig (menguji logika, tidak membuktikan
layout rev). Jangan tutupi temuan layout ini.

### 8d. Sisa BELUM TERBUKTI

start_set (32 checks/13 failures, log beda @0 state) dan reset
(26/5, @2 state): firstFail state terpotong, sisi rev tak
terlihat; belum ditentukan cascade adjacency/helper atau
divergensi lain. retune crash signal 11 tanpa stack/sisi.
Fix diagnostik: log state per field / sebut field pertama yang
beda; rerun retune terisolasi dengan tombstone.

## 9. wave89 — 8/8 fail

### 9a. Want substring/model salah (3 case, log dua sisi sama)

TERAMATI: bmp_span want `span img=4 src=1 ret=nonzero` padahal
log sebenarnya `span img=4 src=1 bRGB=0 ret=...` — substring
kehilangan `bRGB=0`. native_read want `state ret=null` padahal
dumpNative memakai tagSmall yang memetakan nullptr ke `imm0`
(`test_wave89.cpp:483-486`), jadi log `state ret=imm0`.
ambience want `freq=0.750000` padahal source
(`AEAmbienceTrackManager.cpp:447-474`) menyetel freq underwater
start langsung 0,0625 lalu ramp ke target 0,0625 — want model
salah (mengira ramp turun 0,25 dari 1).

Fix persis (fixture): perbaiki tiga want (`bRGB=0` di
substring, `ret=imm0` atau tagSmall nullptr→"null",
`freq=0.062500`). Log dua sisi sudah sama; ini bukan divergensi.

### 9b. ent=BADPTR orig vs null rev (water_cannon, creature)

TERAMATI: log beda ProcessLineOfSight miss, orig `ent=BADPTR`,
rev `ent=null`. Recorder (`test_wave89.cpp:543-566`) sengaja
tidak membersihkan entity saat miss dan melog `*entity`. Rev
menginisialisasi `hitEntity = nullptr`
(`WaterCannon.cpp:348`, `WaterCreature.cpp:348`); orig
membiarkannya tak terinisialisasi di stack. INFERENSI: perekam
mengekspos uninit orig, bukan perilaku yang sah dibandingkan.

Fix persis (fixture): jangan log ent saat miss (log hanya saat
hit), atau masker ent miss. Jangan hapus `= nullptr` rev demi
meniru uninit.

### 9c. Weather posisi nol rev — dynamic-init lagi

TERAMATI: weather_svc @2 orig posisi (-0,906, 0,423, 0), rev
(0,0,0). Posisi itu `kLeftPos`/`kRightPos` const CVector
namespace anonim (`AEWeatherAudioEntity.cpp:71-74`) — dynamic
initialization via ctor, init_array neuter → nol. Akar sama
dengan wave45 tapi di source rev, bukan adapter.

Fix persis (source rev): jadikan konstanta itu constexpr/
constant-initialized (mis. struct POD constexpr atau literal di
situs pakai), dan audit const CVector sejenis di TU lain yang
bergantung dynamic init. INFERENSI: sesudah itu A/B weather
baru benar-benar teruji.

### 9d. BulletInfo InflictDamage — divergensi rev TERAMATI

TERAMATI: bullet_upd @3 orig
`InflictDamage(HIT,511697008,25.0,(5,0,0))`, rev
`InflictDamage(HIT,37,25.0,...)`. Deklarasi EXT rev
(`BulletInfo.cpp:54-56`) kekurangan argumen damager:
`(CEntity*, eWeaponType, float, CVector)` padahal mangled
`InflictDamage(CEntity*, eWeaponType, float, CVector)` sebagai
member berarti (this, damager, weapon, intensity, coords).
Panggilan `ext_VehicleInflictDamage(entity,
bullet.m_eBulletType, damage, pos)` menggeser register integer:
damager=37 (tipe senjata), weapon=bit damage; float/vector
kebetulan tetap sejajar sehingga damage/pos tampak benar.
511697008 = low32 pointer owner orig yang dibaca recorder
sebagai int. Weapon.cpp:332-334 deklarasinya benar
`(CVehicle*, CEntity*, eWeaponType, float, CVector)`.

Fix persis (source rev): perbaiki deklarasi EXT BulletInfo
menambah `CEntity*` damager dan panggilan menyisipkan
`bullet.m_pEntBulletOwner`; sesuaikan recorder adapter
(self, damager, type, damage, pos) dan want
`InflictDamage(HIT,OWNER,37,25.000000`.

### 9e. Sudut fog directional — INFERENSI kuat divergensi rev

TERAMATI: fog_effect @10 sudut orig 1,386016, rev 0,346504,
rasio tepat 4. Seed timerMs=10000. Rev directional
(`PointLights.cpp:466-468`): `(time & 0x1FFF) * 0.00019165039`
= 1808 × konstanta = 0,3465. Konstanta itu 2π/32768, cocok
untuk grid point (mask 0x7FFF, :378-382); directional mask
0x1FFF butuh 2π/8192 = 0,0007666 agar rentang penuh 2π.
INFERENSI kuat: rev memakai ulang konstanta grid point untuk
directional. Fix persis (source rev, verifikasi konstanta
disasm orig dulu): konstanta sudut directional ×4
(0,0007666015625).

## 10. wave23 — 7 fail, 3 crash

TERAMATI: 6 case (sector_request, loaded_vehicles, big_cop,
initial, zone_peds, renderer_target) first diff sama
`@951727: orig=00 rev=20`; render_links `@8712: orig=78
rev=48`; crash ipl, instance_delete, occluder signal 11.

Pemetaan offset capture (`test_wave23.cpp:5596-5660`): arena
16×0x100 + 32×0x90 + linkStore 0x180 + poolStoreBuf 0x600 +
entList 0x200 + indeks 0x200 = 11648, lalu pgs berurutan.
951727 tepat batas sesudah PC_Scratch (0x100) = byte pertama
pointer `CPools::ms_pBuildingPool`. Normalisasi capture memetakan
range g_poolHdr utuh ke id 0xA00000 + offset, tapi seed memakai
`g_poolHdr[pool][side]` — orig offset 0 (byte 0x00), rev offset
0x20 (byte 0x20). INFERENSI: satu byte bersama ini artefak
normalisasi per-sisi, bukan enam akar bebas dan bukan bug rev.
8712 = linkStore+8: arena mentah di-append tanpa normalisasi,
pointer link ke ms_aSectors orig vs rev beda byte rendah
(0x78 vs 0x48) — celah normalisasi yang sama.

Fix persis (fixture): normalisasi range per-sisi ke id yang sama
(g_poolHdr[side] dan g_iplPoolHdr[side] dipetakan dari base
sisi masing-masing, bukan base bersama), dan normalisasi
pointer arena (linkStore/entList) ke range global orig/rev
seperti chunk pgs. 3 crash BELUM TERBUKTI: JSONL tanpa
stack/sisi, rerun terisolasi per case sebelum menyimpulkan.

---

## Urutan fix yang diusulkan

1. Fixture murah membuka banyak case: wave32/wave36 by-address +
   rev plain, wave45 constexpr sentinel (+audit 46/47), wave89
   tiga want + masker ent miss, wave23 normalisasi per-sisi,
   batch4world staticLocal + ukuran numEntityIndexArrays +
   want sink, wave50 typo data + filter relokasi, wave34 seed
   per sisi + masker qid.
2. Fixture yang butuh keputusan desain: batch2/3 storage
   terbelah/guard, wave50 sink direct-bl (callee asli dua sisi
   vs hook inline).
3. Source rev terbukti: BulletInfo InflictDamage, weather
   kLeftPos/kRightPos constant-init, UpdateRadioVolumes
   short-circuit + panggilan ulang duck, fog directional ×4
   (verifikasi disasm), adjacency tabel radio (keputusan
   layout vs redirect adapter).
4. Diagnostik sebelum kesimpulan: batch4world log hash + crash
   CShadows, wave65 start_set/reset/retune, wave23 tiga crash.

Tidak ada verified yang naik dari triase ini. Setiap fix di
atas baru membuktikan A/B sesudah rerun perangkat; label
TERAMATI/INFERENSI/BELUM TERBUKTI per klaim seperti tertulis.
