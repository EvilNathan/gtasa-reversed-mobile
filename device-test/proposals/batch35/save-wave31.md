# Triase putaran 2 batch34 — save_wave15 / wave31 / wave35 / wave48 / batch

Sumber: `~/workspace/gtasa-results/2026-12-19-batch34/*.jsonl`,
HEAD `39cf671`, verified 14.098. READ-ONLY: file ini satu-satunya
tulisan; tidak ada source/ledger/TARGET/samptest diubah.
Label: TERAMATI = dari jsonl/source/dynsym yang dibaca di triase ini;
INFERENSI = deduksi dari pola; BELUM TERBUKTI = butuh run diag.

Payload crash tetap hanya `{"crash":"signal N"}` (TERAMATI semua
case di bawah): tidak ada checkpoint/firstFail, jadi sisi crash
(orig vs rev) dan titik persisnya tidak terbukti dari hasil saja.
`elapsedMs` crash 208–318 vs pass/fail ~58 (TERAMATI) hanya
kuantisasi poll loader + tombstone, bukan lokalisasi.

| grup | pass | fail | crash | simbol unik di case crash (ledger) |
|---|---:|---:|---:|---|
| save_wave15 | 217 | 9 | 234 | 109 (89 reversed, 20 verified) |
| wave31 | 2 | 0 | 7 | 40 (semua reversed) |
| wave35 | 4 | 0 | 5 | 19 (semua reversed) |
| wave48 | 3 | 3 | 2 | 2 (reversed) |
| batch (library) | 2* | 11* | 9 | 44 (semua reversed) |

*batch.jsonl memuat juga case file lain (d0/proj/break/weapon/…);
9 crash-nya semua dari `test_batch_library.cpp` (TERAMATI nama case).

---

## 1. save_wave15 — sisa 234 crash + 9 fail, 217 pass

### Pola mode/variant (TERAMATI)

Mode: base (mode 0), `_v` (mode 1, seeding live-state seed≥100),
`_w` (mode 2, + seed≥200, workBuf heap 0x20000, poison stack/heap).

| mode | case | pass | fail | crash |
|---|---:|---:|---:|---:|
| base | 284 | 180 | 4 | 100 |
| `_v` | 117 | 37 | 5 | 75 |
| `_w` | 59 | 0 | 0 | 59 |

Per simbol unik (284): 173 lulus di semua mode yang ada;
45 crash di base+`_v`+`_w`; 29 crash base+`_v` (tanpa `_w`);
21 crash base → **pass `_v`** (seeding `_v` menyembuhkan);
7 pass base+`_v` → **crash `_w`**; 3 crash base → fail `_v` →
crash `_w` (CAutomobile::Save, CObject::Save, CVehicle::Save);
sisanya campuran fail/crash kecil. Signal: 226× signal 11,
8× signal 6 (4 simbol × base+`_v`: CGenericGameStorage::CloseFile,
CheckDataNotCorrupt, GenericLoad, CStreamedScripts::
RemoveStreamedScriptFromMemory; di `_w` keempatnya signal 11
atau tidak ada case `_w`).

Kelas base-crash terbesar (TERAMATI): CTheScripts 20,
CRunningScript 16, CPools 7, CGenericGameStorage 5,
CAEScriptAudioEntity 4 — yaitu badan yang deref live-state
(pool/script/audio) yang di base memang tidak di-seed.
Load/Save/Construct/Extract base: 13+11+7 crash vs 21+21+3 pass.

### Akar

- **Bukan regresi fixture massal lagi** (TERAMATI): perbaikan
  batch34 cluster E (ukuran Players/PlayerInFocus/ScriptParams +
  gating globActive) mengangkat 0/460 → 217 pass. Sisa crash
  terkonsentrasi per simbol dan konsisten antar-mode, bukan acak.
- **`_w` 59/59 crash termasuk 7 simbol yang pass base+`_v`**
  (CPathFind::FindNodeCoorsForScript, COnscreenTimer::Load/Save,
  CPathFind::Load/Save, CPed::Save, CPlayerInfo::Save) —
  INFERENSI kuat ada pemicu khusus mode 2 di fixture, bukan di
  59 badan itu: kandidatnya (a) seed≥200 global (memset ukuran
  kGlobs; audit dynsym triase ini: tidak ada ukuran seed≥200 yang
  melebihi OBJECT kedua DSO — TERAMATI, jadi bukan overflow
  ukuran), (b) sentinel tables seedGlobals mode 2, (c) workBuf
  heap + `expectNorm(workBuf/decisionBuf)`, (d) poisonStackHeap,
  (e) selfBuf non-entity memset 0x1000 per nama kelas.
  Titik persis BELUM TERBUKTI.
- **Base/`_v` crash 100/75** (INFERENSI): dominan kekurangan
  seeding live-state per badan (21 simbol sembuh oleh `_v`
  membuktikan mekanismenya), bukan bukti bug rev: 20/109 simbol
  crash sudah verified dari mode/run lain. Sebagian pool global
  memang tidak ter-seed karena tidak ter-resolve di kedua DSO
  (TERAMATI dynsym: `CPools::ms_pObjectPool/ms_pDummyPool/
  ms_pColModelPool/ms_pTaskPool/ms_pEventPool/ms_pPointRoutePool/
  ms_pPatrolRoutePool/ms_pNodeRoutePool/ms_pTaskAllocatorPool/
  ms_pPedIntelligencePool`, `CEntryExitManager::mp_poolEntryExits`,
  `CPedScriptedTaskRecord::ms_scriptedTasks` absen dynsym kedua
  DSO → `seedGlobals` melewatinya diam-diam; badan yang deref
  pool itu crash di sisi mana pun yang menyentuhnya dulu).
- **Signal 6 (abort)** di 4 simbol storage/streamed (INFERENSI):
  jalur assert/abort orig atau rev atas state file kosong
  (ms_FileHandle=0, work buffer fixture) — beda kelas dari
  signal 11; jangan dicampur ke seeding pool.
- **9 fail** (TERAMATI): 7 simbol, first diff hampir semua di
  offset ≥16384 = work-buffer scratch aux+0x4000 pada compare
  auxBuf (CPedIntelligence::Save @16384 orig=00 rev=02,
  CPostEffects::Save @16397 orig=30 rev=00, CRadar::Save @16422
  orig=c0 rev=00, CAutomobile::Save `_v` @16456, CObject::Save
  `_v` @16406, CVehicle::Save `_v` @16469 near-miss 3/4) +
  C_PcSave::PopulateSlotInfo @95424 (globSnap). INFERENSI:
  Save menulis byte dari global live yang ter-seed beda antar
  sisi (orig sisa state vs rev nol) atau padding tak ter-poison
  di base/`_v`; BELUM TERBUKTI bug badan — ketiganya yang
  crash-base→fail-`_v` menunjukkan seeding mengubah hasil.

### Fix/diag persis (urutan)

1. **Diag `_w` dulu (1 run membelah)**: 3 case tanpa klaim —
   (a) mode 2 install+seed+snapshot+restore saja tanpa panggil
   badan; (b) mode 2 panggil COnscreenTimer::Save orig-saja;
   (c) rev-saja. Bila (a) crash → bisect seed≥200/sentinel/
   poison/workBuf; bila hanya satu sisi → badan/global sisi itu.
   Jangan tambah seeding `_w` sebelum ini.
2. **Resolve-check eksplisit kGlobs**: case diag yang
   `c.check(po && pr)` per global seed≥100/200 agar pool yang
   tak ter-resolve (daftar di atas) gagal eksplisit, bukan
   crash diam-diam; untuk pool absen dynsym, seed lewat alamat
   ledger/symtab orig + storage rev yang benar, atau keluarkan
   simbol penggunanya dari klaim sampai pool bisa di-seed.
3. **Per simbol base/`_v` crash**: split orig-saja/rev-saja
   untuk 45 simbol crash-semua-mode dulu (daftar dari pola di
   atas); seeding tambahan hanya dari field yang terbaca di
   disasm/source badan itu, bukan tebakan generik.
4. **Signal 6**: diag 4 simbol itu orig-saja vs rev-saja dengan
   state file ter-seed valid (handle/work buffer) terpisah dari
   cluster pool.
5. **Fail Save**: jalankan 7 simbol fail di mode `_w` sesudah
   diag 1 bersih (poison membuat padding deterministik); bila
   diff work-buffer tetap, bandingkan per-field struktur Save
   vs global sumbernya sebelum menyentuh badan rev.

---

## 2. wave31 — 7 crash (40 simbol Load), probe+ReadLine pass

TERAMATI: `w31_fx_probe_file` dan `w31_fx_readline_closefile`
(235 checks) **pass** — GOT-patch OS file layer batch34 cluster C
bekerja; jalur file bukan lagi pemblokir. Ketujuh case Load
(interp 4, info 8+8+8+7, prim/emitter/infomgr 3, systembp 2)
crash signal 11 semua.

Akar: BELUM TERBUKTI titiknya; yang TERAMATI dari struktur:
case Load pertama yang jalan adalah FxInterpInfoFloat::Load
attribs=0 (loop badan tidak jalan sama sekali) lalu attribs=1 —
jadi crash ada di salah satu dari: `g_seed.seed()` (memset
g_fxMan 0x118/g_fx 0xA8 — ukuran cocok dynsym kedua DSO,
TERAMATI; offset pool m_pMem +0x100 cocok FxManager.h),
openPair atas konten sintetis, badan Load pertama yang nyata
(ReadLine+sscanf+`g_fxMan.m_fxMemPool.GetMem`), closeHandle,
atau oracle expectInterp/expectPool. ReadLine/CloseFile atas
konten yang sama sudah terbukti pass, dan seed yang sama persis
dipakai wave21 (TERAMATI source) — INFERENSI tersangka utama
menyempit ke GetMem pool / sscanf di badan Load / oracle,
bukan fixture file. FxSystemBP LoadTextures/RwTextureRead yang
dikhawatirkan header file belum tercapai (case systembp crash
sebelum/sama seperti yang lain, tidak terisolasi).

Fix/diag persis: 4 case diag tanpa klaim, berurutan —
(a) seed()+openPair+close saja; (b) interp attribs=0 saja
kedua sisi; (c) interp attribs=1 keys=1 orig-saja;
(d) rev-saja. (a) crash = seed/open; (b) crash = oracle/close;
(c)/(d) membelah sisi badan Load. Sesudah terlokalisasi baru
split per simbol; jangan ubah konten sintetis sebelum diag.

---

## 3. wave35 — 5 crash, 4 pass

TERAMATI pass: movie_void (7), http_get_post, http_data_ensure,
warbilling_forward (5) — fake JNI, hook L41, dan jalur HTTP
bekerja. Crash: movie_play **signal 7** (satu-satunya signal 7
di slice ini), service_link, service_ad_notif,
billing_submit_update, billing_request_price (signal 11).

Pola (INFERENSI): case crash = yang menjalankan badan L40
(OS_Service*/OS_Billing* direct-env) dan movie_play (ZIP
FindFromStorage orig atas storage crafted); case pass = hook
L41 (movie_void/warbilling) + HTTP L42. Slot methodID
service/billing ter-seed di setup (TERAMATI kSlots), RateApp/
UpdateApp memakai s_OpenLink yang sama (TERAMATI source L40),
slot ad/notif diisi jni init di dalam skrip ad_notif.
Signal 7 movie_play INFERENSI dari jalur ZIP orig
(storageMutex/storageFiles crafted) atau akses tak selaras di
craft — layout ZipFileCraft cocok header L43 (TERAMATI:
vtable+0, entries OSArray+8, filename+0x18, ZipEntry 0x10),
jadi bukan offset craft yang jelas salah. Sisi/titik crash
kelimanya BELUM TERBUKTI (payload tanpa checkpoint).

Fix/diag persis: split per fungsi orig-saja/rev-saja untuk
IsAppInstalled (pertama di service_link), ShowAd sesudah jni
init, SubmitPurchaseIDs(3), PurchaseRequest sesudah submit,
dan MoviePlay found ("intro.mp4") vs not-found terpisah per
sisi; tambah diag FindFromStorage orig langsung atas craft
yang sama. Hasilnya menentukan apakah ini seeding thiz/slot
L40, storage ZIP orig, atau badan rev — jangan tebak fix
sebelum split itu.

---

## 4. wave48 — 3 pass / 3 fail / 2 crash

TERAMATI pass: exit/init/bbox. Crash: is_visible, same_group.
Fail memberi petunjuk konkret:

- `w48_visible`: log FindObjectsInRange rev
  `flags=100-1232807424450359808` vs orig `flags=10000`.
  Recorder `recFindObjects` membaca 5 argumen bool sebagai
  `int32_t` penuh (TERAMATI source adapter); rev compiler hanya
  menjamin byte rendah bool. **Ini bug recorder, bukan bukti
  bug rev** (INFERENSI kuat): fix persis mask `& 0xFF` per flag
  (dan dist2D) atau parameter `uint8_t`, lalu rerun visible.
- `w48_prune` fail 1 check: "prune allocate matrix model
  hilang" — substring AllocateMatrix absen; `w48_update` fail
  6: "update task null model hilang" GetActiveTask absen.
  INFERENSI: model-check adapter mengharapkan panggilan yang
  kedua sisi tidak lakukan pada seeding itu (early-return/
  matriks sudah ada), yaitu ekspektasi fixture, bukan divergensi
  orig/rev — perbaiki seeding/ekspektasi per skrip itu, jangan
  longgarkan model-check global.
- Crash is_visible/same_group BELUM TERBUKTI titiknya; keduanya
  menyentuh FindPlayerPed/Get2dEffect recorder + entity/model
  fabrikasi yang juga dipakai visible/update yang tidak crash,
  jadi INFERENSI bukan setup bersama — split skrip pertama
  tiap case (visible kamera effect=null; same-group cap)
  orig-saja/rev-saja.

---

## 5. batch (library) — 9 crash, 44 simbol

TERAMATI crash: jpeg_decomp_leaf/main/comp (3), openal_process/
mixdirect/release/jni_print (4), nv, mpg123. Marker fail dan
thread_backend timeout di luar slice crash ini.

Pola GOT sink (TERAMATI source): release (free/sched_yield/
memset), jni_print (snprintf/vsnprintf/fputs/fflush),
nv (malloc/free/strncpy/pthread_create), mpg123
(malloc/free/memcpy) mem-patch sink libc di kedua DSO;
rec_malloc **tanpa passthrough** — alokasi adapter sesudah
patch di libdtrev menerima arena heapAlloc/null dan rec_free
tidak pernah membebaskan (TERAMATI), persis pola cluster A
batch34 yang belum diterapkan ke file ini. INFERENSI itu akar
untuk subset malloc/free (nv/mpg123/release/jni_print).
Sebaliknya jpeg (callback cinfo, tanpa patchSink) dan
openal_process (sinf saja)/mixdirect (tanpa sink) tidak
dijelaskan cluster A — fabrikasi cinfo/state atau badan,
BELUM TERBUKTI; marker yang sekeluarga jpeg jalan sampai fail,
jadi bukan setup jpeg bersama.

Fix/diag persis:
1. Terapkan passthrough cluster A ke rec_malloc/rec_free/
   rec_memcpy/rec_memset/rec_snprintf/rec_vsnprintf/
   rec_strncpy/rec_pthread_*: di luar claim (`!recActive()`)
   panggil implementasi asli dari slot lama GotPatch.old;
   arena/log hanya di dalam claim; guard g_inRecorder sebelum
   membangun string log (pola batch34 crash-massal §A).
2. Diag jpeg/openal_process/mixdirect: split per simbol
   orig-saja/rev-saja (leaf dulu: start_output_pass), karena
   case multi-simbol mengubur lokalisasi.

---

## Urutan yang diusulkan ke integrator

1. wave48 mask bool recorder (fix kecil, akar terbukti dari
   log) + perbaiki 2 ekspektasi model prune/update.
2. batch_library passthrough allocator/libc (cluster A).
3. Diag `_w` save (3 case) — membuka/menutup 59 case sekaligus.
4. Diag wave31 (4 case) dan split orig/rev wave35/wave48-crash/
   jpeg — semua diag tanpa klaim, satu run.
5. Save base/`_v`: resolve-check kGlobs + seeding per badan
   untuk 45 simbol crash-semua-mode; signal 6 terpisah.

Tidak ada verified yang perlu dicabut dari run ini: crash
fixture/seeding bukan bukti badan rev salah, dan satu-satunya
divergensi log yang terbaca (flags wave48) adalah bug recorder.
Klaim reversed terblokir slice ini: save 89 + wave31 40 +
wave35 19 + wave48 2 + batch 44 = 194 simbol (TERAMATI ledger),
di luar 7 simbol fail save/wave48 yang juga reversed.
