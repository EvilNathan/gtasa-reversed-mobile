# A2 never-pass HUD/UI (213) + Platform/Input (148) + RenderWare (400) — triase fixture

Worker host batch21, HEAD `f917381`, verified tetap 12.636/18.265.
ADB mati: dokumen ini hanya membaca `proposals/AUDIT-SISA.md`,
`device-test/RESULTS.md`, header fixture `test_wave15_hud/rw/
platform/save.cpp`, `test_wave17/18/19.cpp`, proposal
`hudui/ platform/ renderware/`, `proposals/hostaudit-renderware.md`,
dan hitung ulang ledger × klaim `DT_TEST` (regex persis
`tools/gen_includes.py`) di HEAD ini. Pola sama
`batch14/a2-vehicle-ped.md`. Tidak ada file bersama/source/adapter
diubah, tidak commit, tidak perangkat. Semua patch di §5 adalah
**draft untuk integrator**, belum diterapkan, BELUM TERBUKTI.

## 1. Set A2 persis (TERAMATI, dihitung ulang)

Definisi audit: adapter terdaftar dan sudah ikut run, belum pernah
lulus. Rekonstruksi: klaim sisa yang sudah ada di tree `c9a8b13`
(run wave19 terakhir) cocok persis angka AUDIT-SISA untuk ketiga
keluarga, sesudah pending wave19 dikeluarkan dari RW:

| Keluarga | Sisa kini | A2 never-pass | Klaim baru sesudah c9a8b13 (belum run) | Varian belum-run yang sudah tertulis |
|---|---:|---:|---:|---|
| HUD/UI | 244 | **213** | 31 | mode-5 `_z` 214 case (213 HUD + 1 Mobile UI) |
| Platform/Input | 288 | **148** | 140 | mode-2 `_w` platform 42 (+ save `_w` 59, subsistem SaveLoad) |
| RenderWare | 1.523 | **400** | 951 + 172 pending wave19 | fabrikasi world-globals + diag s19 (wave15, 325 simbol) |

Dekomposisi A2 menurut file klaim (TERAMATI):

- **HUD 213** = seluruhnya `test_wave15_hud.cpp` (656 simbol,
  442 ever-pass). Per kelas: free 38, CMenuManager 21,
  MobileMenu 15, CLoadingScreen 10, CRadar 9, LanguageScreen 8,
  Settings/Select/AudioScreen + CMenuSystem @6, CAdjustableHUD/
  MainMenu/KeyboardControls/CTouchInterface/CWidgetPlayerInfo @5.
  Nama Render 24 + Draw 20 + Load 30 + Save 16 — mayoritas jalur
  gambar/file, bukan getter.
- **Platform 148** = `test_wave15_platform.cpp` 81 +
  `test_wave15_save.cpp` 38 (kelas script yang di-ledger masuk
  Platform) + `test_wave17.cpp` 29 (CCarCtrl kelas-A
  `platform/01-ccarctrl`). Per kelas: CCarCtrl 31,
  CRunningScript 15, free 13, CTheScripts 13, CPathFind 7,
  CGameLogic/CVehicleRecording @6, CGarage/CPickups/CShopping @5.
- **RW 400** = `test_wave15_rw.cpp` 325 + `test_wave18.cpp` 75
  (rwstuff_vis 40 + rqtexdb 32 + corepipe_conv 3). Wave15 per
  keluarga plugin: hanim 48, matfx 45, txd 42, multitex 41,
  skin 39, handy 39, world 39, uvanim 32. `test_wave19.cpp` 212
  RW **bukan** A2 — grup emuimm/gl2/rwstuff_vis belum sempat run
  (ADB putus tengah wave19), jadi A1 pending.

Riwayat run (TERAMATI header fixture + RESULTS.md):

- HUD r19: 2.206 case, 712 pass / 20 fail / 1.474 crash; 214
  never-pass = **211 crash-only, 3 crash+fail** (ctor
  CWidgetList/CWidgetListShop). Sama seperti Vehicle: masalah
  dominan crash fixture/state, bukan beda nilai. Mode-4 `_y`
  menyelamatkan 46 simbol pertama-kali-lulus; mode-5 `_z` ditulis
  sesudahnya (wave20) dan belum run.
- RW wave15 r19: 484 case, 111 pass / 0 fail / 372 crash /
  1 timeout; hanya 7 PluginAttach yang lulus dari entry non-diag,
  handy 0/39. Diag s0–s15 lulus, s16–s18 crash di kedelapan
  keluarga — ter-lokalisasi ke **RpWorldCreate sisi reversed**
  (s6 rev-only ikut crash, jadi bukan korupsi seed orig).
  Perbaikan fabrikasi world-globals + diag s19 sudah tertulis
  (wave20), belum run.
- Platform: tidak ada angka run per-grup sebersih HUD/RW di
  RESULTS.md; yang TERAMATI dari header: run pertama wave15
  crash checks=0 (dynamic-init `g_glob` ter-neuter init_array —
  sudah fix `initDefs()`), lalu split per-entry + `_v` (r16) +
  `_w` mode-2 (r19, source-observed seeding, 42 case) belum run.
  Wave17 CCarCtrl 29 ikut run wave17–19 dan tidak ada yang lulus
  (masih sisa semua); tidak ada varian baru untuknya.
- D0 deleting-dtor tidak termasuk A2 ketiga keluarga (dikecualikan
  sejak wave15). Jangan hitung sebagai target.

Sisa non-A2 (konteks akar, bukan target triase ini): HUD 31 klaim
baru (wave21 16 + batch_small 7 + wave20 5 + wave30 3); Platform
140 klaim baru didominasi CCarCtrl 56 + CCheat 43
(batch2_gameplatform 60, batch_platform 31) — dua kelas yang
header wave15_platform secara eksplisit nyatakan butuh state
hidup; RW 951 klaim baru (wave22 301, wave24 `_ZL` 172, wave28 76,
batch renderware 65+53+49+24, wave27 40, wave42 24) + 172 pending
wave19. Ketiganya 100% terklaim, 0 tak terklaim. Risiko inflasi
terkonsentrasi RW: 481 sisa RW hanya terklaim case massal ≥10
simbol (HUD/Platform hanya @3), dan spot-audit hostaudit-renderware
menilai driver generik wave15 lemah 9/16 sampel (±183 pasangan
lemah, INFERENSI) — pass RW nanti harus dibaca dengan tier bukti,
bukan angka mentah.

## 2. Pengelompokan penyebab dugaan per keluarga

Label: TERAMATI = ada diff/log/header run; INFERENSI = dibaca dari
badan reversed + fixture, belum bukti perangkat per simbol.

### 2.1 HUD/UI 213 — seeding texture-DB/render-queue/file (terbesar)

1. **registered[] texture-database kosong / slot array bersama**
   (TERAMATI, ditambal `_z`): `_y` registered mulai kosong sehingga
   GetTexture langsung (ctor MenuScreen arrowTex, FlowScreen
   AddItem, MobileMenu::Load) deref nullptr; sebelumnya registered/
   loaded berbagi slot array sehingga Unregister menggeser dan
   merusak loaded[] untuk LoadTextureDB berikutnya. `_z` mendaftarkan
   4 database (mobile/txd/menu/gta3) dengan slot sendiri + nama
   hardcoded yang benar-benar diminta badan (menu_char0..7,
   menu_main1..4 dengan tekstur **berbeda** — loop CharSelect/
   FlowScreen me-re-roll sampai tekstur beda; menu_slider*, ikon
   senjata HUD, hydraulicCar, cameraCrosshair, knob, mobilesc0..6).
2. **renderQueue tidak pernah di-seed** (TERAMATI, ditambal `_z`):
   setiap push Draw/Render/SetScissor deref queue null. `_z`
   memasang producer queue fabrikasi (preseden wave18:
   multiThread=1 agar commit tidak Process, useMutex=0, queueEnd
   jauh agar Flush tidak menyala) dan membandingkan panjang stream
   + curQueueingCommand. Catatan jujur: ini membuktikan emisi
   perintah, bukan rasterisasi GL.
3. **Pure virtual di vtable palsu** (TERAMATI signal 6, 6 crash
   `_y`): InternalGetHelpSprite ×2 + CWidget/CWidgetList::Visualize
   abort di FindUVsFromMapping (slot 21) / GetName (slot 2). `_z`
   menyalin vtable asli dan menambal hanya slot itu.
4. **Argumen file-handle salah jenis** (TERAMATI signal 6):
   Save/LoadMenuStats, Save/LoadUsage (fwrite ke FILE* null),
   MobileSettings Load/SaveFromFile, CText::ReadChunkHeader diberi
   objek generik/int kecil. `_z` memberi AndroidFile palsu
   (nv=null, fp=tmpfile ber-isi, subSize=-1) + reset global
   telemetri per sisi.
5. **Indeks menu / stack layar tidak koheren** (TERAMATI sebagian,
   ditambal `_z`): indeks CMenuSystem lane int-kecil memberi 2
   padahal MenuNumber 2 slot → dipin 0/1; CreateNewMenu type dipin
   0/1; layar di stack adalah buffer fixture yang di-delete()
   Pop/Exit/ProcessPending (free non-heap) → `_z` heap-allocate;
   titleTag self null (SelectScreen::Render CText::Get(nullptr));
   selected[]/ekor tekstur CharSelect/FlowScreen belum di-seed;
   CAdjustableHUD::Toggle menghapus instance iterasi sebelumnya
   (dtor = jalur file SaveToDisk) → m_pInstance di-reset per sisi;
   MessageScreen inFrame + CLoadingScreen::Init dont_reload dipin
   menyala (jalur Scene-camera/splash-file kalau tidak); EnterCar
   deref FindPlayerPed(-1)->m_pPedIntelligence (null di ped palsu)
   → lane player-ped di-null-kan untuk keluarga itu.
6. **Global salinan mati** (TERAMATI r15, sudah fix): global
   plain-name di-seed lewat nama plain rev_ yang stub/absen,
   objek reversed asli basi. Pola yang sama wajib dicek untuk
   global baru mana pun di `_z` (gMobileMenu/TheText/TheCamera/
   FrontEndMenuManager/Pads/AudioEngine sudah lewat mangled copy).
7. **Gate/empty-state** (INFERENSI dari nama + header): Render/
   Draw 44 nama di balik GL/font rasterisasi hidup, Load/Save 46
   nama di balik file/cloud/SC-download (OS_FileOpen/JNI), dtor
   pemilik-heap, badan yang mencapai audio/device asli. Header
   `_z` sendiri menyatakan ini **diharapkan tetap crash** — pass
   gate-saja di klaster ini tidak membuktikan perilaku fungsi.
8. **Akar belum terbukti** (BELUM TERBUKTI): GetColor +
   InternalIsPressed crash tanpa lane null yang ditemukan dari
   source; `_z` hanya memberi fixture bersama. Ini kandidat
   deviasi nyata atau state global yang belum teridentifikasi —
   jangan tebak fix sebelum hasil `_z`.

### 2.2 Platform/Input 148 — empty-state vs state hidup

1. **Fixture nol/empty-state** (TERAMATI header): self 0x8000
   ter-nol, pool slot-0 terisi seadanya, Players[0] ped palsu,
   TheCamera/Pads/CHID ter-nol. Update/Process yang deref global
   hidup (audio engine, script state, kamera) crash/divergen
   tercatat. `_w` mode-2 menambah seeding source-observed (entity
   head vtable+matrix+model, modelIndex 400, lane col-model
   0x5EF=0xFF, ms_modelInfoPtrs) untuk 42 simbol — belum run.
2. **Kelas state-hidup inti** (TERAMATI klasifikasi proposal
   platform/01: CCarCtrl 88 = 29 kelas-A + 51 parsial + 8 tidak):
   29 CCarCtrl wave17 adalah subset kelas-A-nya dan tetap belum
   lulus — spawning/steering-physics/loaded-node search memang di
   luar fixture; yang di dalam pun (chooser/sequence) butuh pool
   kendaraan/ped + node path ter-load yang koheren. CRunningScript
   15 + CTheScripts 13: self bytecode kosong (opcode 0 saja,
   bActive=0) — ProcessCommands* hanya terlatih command id kecil
   0/1/2; Save/Load script berjalan di tabel ter-nol (jalur
   empty/not-found). Ini parsial secara desain.
3. **Global bersama / tidak di-reset** (TERAMATI header save):
   ScriptParams dan global orig-only lain di luar daftar reset
   dibagi antar-sisi — mutasi orig dilihat rev (false-fail) atau
   menutupi beda. Di platform: tabel HID/keyboard, StreamingArray
   count, harga shopping, flag OSWrapper, sign-in state adalah
   state urutan bersama (kedua sisi urutan sama, divergensi =
   fail tercatat, tapi urutan case mengubah hasil). Pola wajib
   sama seperti water batch20: seed→orig→snapshot→seed ulang→rev.
4. **Sinkronisasi/JNI di balik tanda tangan polos** (TERAMATI
   header): AND_OnSignInChange/Failed mengunci mutex game-service
   yang hanya dibuat init JNI yang dikecualikan — null = crash;
   OS_ThreadSetValue/GetValue berbagi TLS proses lewat pthread key
   terpisah; LockStorage satu iterasi (kunci kedua deadlock by
   design). Keluarga OSWrapper/HID yang butuh JNIEnv memang
   dikecualikan wave15 — jangan fabrikasi JNIEnv (mengukur
   fixture, bukan kode; gerbang infra-cd/batch19 antrean9).
5. **File hidup** (TERAMATI pengecualian header): LoadPathFindData,
   CVehicleRecording::Load, LoadPrices/LoadShop/section parser
   CShopping, LoadMissionScript, OS_File*/NvAPK* — di luar A2
   sebagian, tapi nama Load di dalam A2 (CPathFind/CShopping/
   CVehicleRecording @5–7) sebagian mencapai parser file yang
   sama lewat jalur lain (INFERENSI).
6. **Poison padding** (TERAMATI `_w` save): struktur Save
   membandingkan byte padding tak tersentuh; `_w` mem-poison
   stack/heap identik (0xA5) agar deterministik alih-alih mask.
   Bila `_w` tetap fail di lane padding, itu kandidat quirk
   uninitialised-copy asli (pola ItemData HUD §2.1/§3), bukan
   otomatis bug source.

### 2.3 RenderWare 400 — satu akar setup memblokir 325

1. **RpWorldCreate sisi reversed** (TERAMATI lokalisasi diag r19):
   s0–s15 lulus, s16 crash, kedelapan keluarga identik; s6
   rev-only crash menyingkirkan korupsi seed orig. Tersangka
   utama (INFERENSI): `_rpWorldRegisterWorld` membaca
   Module()->worldListFreeList/worldList yang tidak pernah
   diinisialisasi WorldOpen rev karena WorldOpen return nullptr
   lebih awal saat `_rpWorldPipelineOpen` gagal (atau freelist
   world-list gagal dibuat), pluginOpen mengabaikan return itu,
   lalu `_rwFreeListAllocReal(nullptr)` deref freelist. Mana dari
   dua early-return itu yang menyala rev-only dan kenapa pipeline
   open gagal rev-only: **BELUM TERBUKTI** (tidak ada logcat di
   jsonl). Fabrikasi world-globals gaya rw2/world
   (RwFreeListCreate(0x20,8,4) + list kosong self-linked di
   eng+kOffWorld) + diag s19 (return WorldOpen mentah, slot
   pipeline, world globals per sisi) sudah tertulis, belum run.
   Ini akar tunggal terbesar di seluruh A2: 325 simbol di
   belakang satu langkah setup.
2. **Offset modul/globals fabrikasi** (TERAMATI riwayat): r16
   spacing modul terkompresi memberi _rwImageOpen 0x40 byte
   padahal ukuran terdaftar 0x238 — tabel gamma menimpa globals
   kamera/raster/clump/geometry/material/mesh/light/world/sector
   termasuk pointer freelist. Sudah diperbaiki ke spacing rw2
   (+0x2000); audit statis r17 tidak menemukan overlap kedua.
   Pelajaran: setiap offset fabrikasi baru wajib dicek terhadap
   ukuran terdaftar RwDevice module table, bukan ditebak.
3. **Global bersama orig** (INFERENSI header): extern tak
   terdefinisi rev (`_rxPipelineGlobalsOffset`,
   `_rxExecCtxGlobal`) bind ke global original yang sama untuk
   kedua sisi — nilai offset sama, jadi bukan crash-nya sendiri,
   tapi seed dua-sisi atas global bersama mengukur fixture.
   Pola seed→orig→snapshot→seed ulang→rev berlaku di sini juga.
4. **Plugin extension belum terhubung** (INFERENSI): MatFX/
   MultiTex/UVAnim di RpMaterial, Skin/HAnim di
   RpAtomic/RpGeometry/RwFrame butuh plugin attach **sebelum**
   objek dibuat agar extension menempel; fixture sudah melakukan
   urutan itu, tapi karena setup crash di world-create, belum ada
   bukti entry mana pun mencapai badannya. Sesudah akar §2.3.1
   terbuka, crash berikutnya kemungkinan per-keluarga (slot efek
   kosong, pipeline skin, callback stream MTEffect — sebagian
   sudah di-seed r16).
5. **wave18 75 (rwstuff_vis 40 + rqtexdb 32 + corepipe 3)**:
   tidak ada varian baru; ikut run wave18–19, belum lulus.
   VisibilityPlugins (39 dari A2 RW per kelas) + TextureDatabase
   butuh state render/texture-db hidup (INFERENSI dari proposal
   renderware/rwstuff-visibility + rq-texdb: kategori A di atas
   kertas, tapi fixture-nya fabrikasi list/pool — pass-nya
   berisiko empty-state). CTxdStore 25 + CMemoryMgr 21 di A2 RW:
   store/stream butuh dictionary/file nyata atau stream memori
   ber-isi valid; stream baca 512 byte nol membuat chunk-read
   gagal deterministik (parsial).
6. **Gate GL/device** (TERAMATI pengecualian header wave15):
   1.381 simbol RW di luar slice wave15 (VisibilityPlugins,
   emu/GL immediate, custom pipeline, RQ/ES2, plant/grass,
   render-state driver) butuh GL device/state render game.
   Sebagian kini terklaim wave19/22/24/28 (A1), tapi klaim ≠
   bukti: tanpa GL recorder terintegrasi + bukti GOT di perangkat
   (batch18/19, gerbang infra-cd), pass keluarga ini berisiko
   gate/empty-state. Jangan kreditkan melebihi buktinya.
7. **Timeout tunggal** (TERAMATI): rw15_hanim_34
   RtAnimAnimationMakeDelta timeout r19 — satu-satunya timeout
   RW. Kandidat: loop interpolator/keyframe tak berujung pada
   seed degenerat, atau deviasi nyata. BELUM TERBUKTI; jangan fix
   sebelum run ulang dengan diag.

## 3. Kandidat bug — JANGAN fix sebelum run

Sudah terbukti dan terfix dari A/B keluarga ini (TERAMATI pola
deviasi nyata memang ada): HUD FindUVsFromMapping else-branch
AndroidTV/MogaPro/PS3/Xbox360, MenuScreen DrawText sign,
WidgetList tail, WidgetHelpText QueuedMessage tail-copy,
HID FindUVs else; RW snapshot world overread 0x100 dari alokasi
0xA8 (bug adapter). Artinya sebagian fail memang source.

Kandidat belum terbukti — varian yang sudah tertulis memang
dibangun untuk mendiskriminasi:

- **HUD ItemData tail** (3 fail ctor CWidgetList/Shop): orig
  menulis tail name/price nonzero (diff @176 orig=01/90 rev=00 di
  destinasi ter-nol → tail memang ditulis, INFERENSI struct-copy
  temporary tak terinisialisasi), rev menolkan. `_z` mem-mask
  byte [8..128) hanya untuk ctor itu. Risiko: mask menyembunyikan
  deviasi nyata di lane yang sama — sesudah `_z`, cek apakah
  string head/sprite/rectUVs/colour/border yang tetap dibandingkan
  cukup, dan catat mask di notes klaim.
- **HUD AssignImage rectUVs** (diff @438/@726): akar BELUM
  TERBUKTI; m_FileEntry di luar 16 entry ter-seed adalah static
  bersama. Kandidat global-bersama, bukan source, sampai dibuktikan
  seed ulang per sisi mengubah hasil.
- **HUD CWidgetList ctor @170**: diff adalah nama item-0 ter-seed
  yang bertahan di ItemData default orig; akar BELUM TERBUKTI.
- **HUD GetColor / InternalIsPressed**: crash tanpa lane null
  teridentifikasi (§2.1.8).
- **Platform CTask::CreateTask**: dipanggil sebagai member sesuai
  definisi reversed; bila orig static, case mencatat mismatch —
  cek disasm, jangan ubah source/adapter sebelum bukti.
- **Platform GxtCharToAsciiForSaveLoad**: return buffer statik
  tak-aligned (orig return %8==2 terklasifikasi int mentah vs
  rev -1, TERAMATI header save) — kandidat bug klasifikasi
  adapter (ptrLike), bukan source.
- **RW WorldOpen early-return rev-only** (§2.3.1): kandidat
  deviasi source di `_rpWorldPipelineOpen`/freelist **atau**
  fixture (offset globals fabrikasi). Diag s19 yang membedakan;
  fabrikasi world-globals bisa menutupi deviasi nyata bila
  WorldOpen rev memang seharusnya berhasil — catat di notes bila
  325 simbol naik lewat jalur fabrikasi.
- **RW RtAnimAnimationMakeDelta timeout** (§2.3.7).

## 4. Urutan perbaikan fixture termurah

Prinsip sama a2-vehicle-ped: yang sudah tertulis dan belum run
dulu (nol kode), lalu split, lalu seed satu lane, lalu global,
lalu fixture baru. Estimasi hasil BELUM TERBUKTI semua.

0. **Run varian yang sudah ada** (butuh ADB, nol kode): RW diag
   s19 + wave15 (akar tunggal 325 — bukti termahal per case),
   HUD `_z` 214, platform `_w` 42 + save `_w` 59. Urutan ini
   memisahkan §3 (deviasi nyata) dari §2 (seeding/global) tanpa
   menulis apa pun. Sesuai RUN-PLAN-BATCH: B10 wave15, B11
   save_wave15, B12 platform15, B20 hud_wave15 (crash-heavy,
   terakhir). Diag s19 dulu sebelum grup wave15 utuh: bila s19
   menunjukkan WorldOpen rev tetap gagal, 325 entry akan crash
   lagi dan run grup utuh membakar waktu.
1. **Pecah case massal RW yang tersisa** (481 sisa hanya di case
   ≥10; wave18/wave19/wave22): pola batch20 water — satu crash
   tidak memblokir belasan simbol, pass tidak menaikkan simbol
   yang tidak dipanggil. Mekanis, tanpa ubah seed. Prioritas
   rwstuff_vis/rqtexdb (A2) sebelum keluarga A1.
2. **Pola global-bersama** seed→orig→snapshot→seed ulang→rev
   untuk: ScriptParams + global orig-only platform/save,
   `_rxPipelineGlobalsOffset`/`_rxExecCtxGlobal` RW, m_FileEntry
   HUD. Tanpa ini hasil ketiga keluarga tidak bisa ditafsirkan
   per simbol.
3. **Seed satu lane teridentifikasi**: pool kendaraan/ped +
   node path ter-load koheren untuk CCarCtrl 29 (region 36 yang
   sudah di-seed seedPathFind diperluas ke pool), bytecode script
   minimal valid untuk CRunningScript/CTheScripts (satu opcode
   nyata per keluarga command, bukan hanya id 0/1/2), dictionary
   TXD ber-isi untuk CTxdStore/RQTexture, stream chunk valid
   untuk txd/world stream (ganti 512 byte nol).
4. **Reset/snapshot global murah per sisi**: tabel HID/keyboard,
   StreamingArray, harga shopping, flag OSWrapper/sign-in,
   telemetri HUD, renderQueue stream — skalar/tabel kecil dulu.
5. **Perkuat orakel lemah wave15 RW** (hostaudit-renderware):
   isi list dict sebelum ForAll, matriks beda untuk dua argumen
   setter, seed tekstur TXD, snapshot heap/global hasil create.
   Atau catat tier bukti di notes ledger saat apply. Jangan
   turunkan label gelombang kuat (wave22/42).
6. **Fixture hidup mahal terakhir**: GL recorder + GOT (RW
   emu/pipeline/visibility), JNIEnv hidup (platform OSWrapper/
   game-service), file/cloud staging (HUD Load/Save, CShopping
   parser), font rasterisasi (HUD Draw). Klaster gate yang tetap
   gate-saja sesudah itu: catat alasan, tetap `reversed` atau
   label parsial eksplisit — pass any-variant menaikkan ledger,
   jadi bukti parsial tidak boleh dikreditkan penuh (preseden
   proposal hudui/platform/renderware tier B/C).

## 5. Draft patch adapter per kelompok (belum diterapkan)

Jangkar: `test_wave15_hud.cpp` header triage r19 (mode-5 `_z`),
`test_wave15_rw.cpp` header triage r19 (fabrikasi + diag s19),
`test_wave15_platform.cpp` seedPathFind:252 + mode `_w` :231,
`test_wave15_save.cpp` kGlobs + poisonStackHeap. Nama global
turunan Itanium wajib diverifikasi nm sebelum integrasi.

```cpp
// DRAFT RW (langkah 1): pecah case massal wave18 rwstuff_vis/
// rqtexdb jadi per-simbol, pola batch20 water. Badan case sama;
// hanya registrasi dipecah + seed langsung menggantikan
// ketergantungan antar-fungsi klaim.

// DRAFT pola global-bersama (langkah 2), ketiga keluarga:
//   seedShared(); callOrig(); snapO = snapshotShared();
//   seedShared(); callRev();  snapR = snapshotShared();
//   expectEq(snapO, snapR);
// seedShared per keluarga: ScriptParams (platform/save),
// _rxPipelineGlobalsOffset/_rxExecCtxGlobal (RW),
// m_FileEntry[16..] (HUD AssignImage).

// DRAFT CCarCtrl (langkah 3): pool kendaraan slot 0..3 terisi
// (modelIndex sweep 400/407/416/425, matrix di region path 36),
// ped pool + Players[0] koheren, node path seedPathFind yang
// sudah ada; satu dimensi sweep per iterasi agar fail menunjuk
// pemicunya. Tanpa ini 29 kelas-A tetap empty-state.

// DRAFT script (langkah 3): bytecode minimal per keluarga
// opcode (header + operand valid), bActive=1, PC menunjuk
// bytecode; bandingkan ScriptParams + tabel CTheScripts.
// Opcode yang mencapai file/audio/render tetap dikecualikan.

// DRAFT TXD/stream (langkah 3): dictionary 2 tekstur bernama
// ("test"/"test2", raster fabrikasi), stream chunk header valid
// (type+size+versi) untuk txd/world; stream nol tetap sebagai
// varian jalur-gagal terpisah, bukan satu-satunya.
```

Yang sengaja tidak di-draft: fix source kandidat §3 sebelum hasil
run `_z`/`_w`/s19; fabrikasi JNIEnv; registrasi gate-saja untuk
klaster §2.1.7/§2.3.6 demi menaikkan verified; D0 deleting-dtor.

## 6. Kesimpulan triase

A2 HUD+Platform+RW (761 simbol) bukan kekurangan adapter:
semuanya terklaim per-simbol atau per-keluarga, dan 581 di
antaranya (HUD `_z` 214 + platform/save `_w` 101 + RW fabrikasi
325, tumpang tindih subsistem save) sudah punya varian/fix
fixture tertulis belum-run. Penyebab dominan dugaan: satu akar
setup RW (RpWorldCreate rev, 325), seeding texture-DB/render-
queue/file HUD (211/214 crash-only), dan empty-state vs state
hidup Platform (CCarCtrl/script), disusul global bersama tak
di-reset di ketiga keluarga, gate GL/JNI/file yang secara desain
parsial, dan deviasi reversed nyata yang kecil tapi terbukti
polanya (fail-only HUD + kandidat §3). Langkah termurah bukan
kode baru: run diag s19 → wave15, `_z`, `_w` saat ADB kembali,
pecah case massal RW, lalu tambal seed per klaster dari hasil
run itu.
