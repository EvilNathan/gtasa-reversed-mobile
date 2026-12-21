# Batch44 HUD-CRASH — triase crash hud_wave15 + mode-6 fake JNI

HEAD fada80a, verified 14.679/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch43/hud_wave15.jsonl`
(2.154 case = 784 pass / 12 fail / 1.358 crash).
Edit hanya `device-test/native/tests/test_wave15_hud.cpp`
+ catatan ini. Tidak ada source reversed yang diubah
(tidak ada bug badan yang terbukti), tidak commit/push,
tidak run perangkat. Verified tidak diklaim naik —
kenaikan hanya dari rerun A/B perangkat koordinator.

## Triase (TERAMATI dari jsonl)

- 656 simbol terdaftar: 498 pernah pass (327 pass-only,
  171 crash/fail+pass), 158 belum pernah pass
  (157 crash-only + `MobileMenu::Update` 5 crash/1 fail).
  Ke-158-nya berstatus `reversed` di ledger; 496 simbol
  pernah-pass sudah `verified`, 2 masih `reversed`.
- Crash per case: 947/1.358 adalah 6 varian generik
  (base/_v/_w/_x/_y/_z) dari 158 simbol belum-pass;
  411 crash sisanya varian lemah dari simbol yang sudah
  pass di varian kaya/stateful (klaimnya sudah ter-cover,
  batch43 sudah memensiunkan 55 simbol pola ini; sisa
  crash varian simbol verified tidak memblokir apa pun,
  jadi tidak dipensiunkan lagi di slice ini).
- 12 fail: 5 case generik + 7 case hudui stateful
  (VectorInBox edge, AddItem/AddMessageToQueue tail,
  AssignImage rectUVs, MobileMenu::Update diff @16,
  mappings entries @10) — bukan akar crash, tidak
  disentuh slice ini selain MobileMenu::Update yang
  ikut keluarga JNI di bawah.
- Kelas belum-pass terbanyak: free functions 35,
  CMenuManager 20, MobileMenu 14, CLoadingScreen 9,
  LanguageScreen 7, SelectScreen 6, CRadar 6,
  CMenuSystem 5, CTouchInterface 5.

## Akar per keluarga (disasm lib asli)

Metode: disasm tiap badan belum-pass dari lib di
`~/workspace/samptest/.../libGTASA.so` (hanya baca;
SHA-256 `ab39a4ce…`, alamat fungsi cocok ledger),
ekstrak target `bl` (PLT di-resolve lewat `.rela.plt`),
closure 3 lapis lewat simbol ledger. Tail-call (`b`)
tidak tertangkap, jadi angka keluarga adalah batas
bawah.

| Keluarga akar | Simbol belum-pass mencapai | Sifat |
|---|---|---|
| `NVThreadGetCurrentJNIEnv` (41 via `OS_ServiceAppCommand{,Value}`, + tail-call `SCSetCurrentLangauge`/`Menu_RateGame`) | **44/158** | fixture kurang seed: env/thiz/methodID null |
| `CFont::PrintString`/`RenderFontBuffer` | 34/158 | font buffer/state (akar berikut) |
| `OS_FileOpen`/`CFileMgr::OpenFile` | 26/158 | file/cloud asli |
| `LIB_Pointer*`/`LIB_Gamepad*`/`LIB_Keyboard*` | 19/158 | array input global (sebagian tumpang JNI) |
| `CAudioEngine::ReportFrontendAudioEvent` | 15/158 | audio (terbukti bisa selamat: `SelectScreen::Update` pass memanggilnya) |

Bukti akar JNI (TERAMATI):

- `OS_ServiceAppCommand` disasm 0x333150:
  `bl NVThreadGetCurrentJNIEnv; ldr x8,[x21]` tanpa cek
  null, lalu NewStringUTF (slot 167), CallBooleanMethod
  (thiz dari `s_event_globalThiz` 0x8B60C0, methodID
  cache `s_ServiceAppCommand`), DeleteLocalRef.
- Fixture mode 0..5 tidak pernah menyemai `s_vm`,
  `s_event_globalThiz`, atau cache methodID
  (`AND_MovieInit` tidak pernah dipanggil), jadi orig
  crash sah di harness — bukan bukti badan reversed
  salah. Pola yang sama menjelaskan
  `CHIDJoystick::InternalIsPressed` (fallback
  `OS_GetDeviceInfo` → CallIntMethod JNI) dan
  `MobileMenu::Load` (`OS_ServiceAppCommand(
  "resetinput", nullptr)`) sehingga seluruh
  `InitFor*`/`LoadFailed`/`SaveFailed` ikut crash.
- 44 simbol keluarga ini: AddAmazonFiles,
  OS_ApplicationPreinit, CHIDJoystick::InternalIsPressed,
  KeyboardControlsScreen::RemapKey, LanguageScreen
  English/French/German/Italian/Japenese/Russian/
  Spanish (7), Telemetry::SendTelemetry, HandleInput
  Delete/KeyboardMapping/Load/Save/Action/Setting (6),
  KeyboardControlsScreen::Update, MobileMenu::Update,
  AllowNagScreen, DownloadThread, GetDownloadFilename,
  NeedsAmazonDownload, PlayBack/Error/Nav/SelectSound
  (4), ProcessDataDownload, SetupDataDownload,
  StartDownload, DownloadScreen ctor, MobileMenu
  InitForDownload/Nag/Pause/Retry/Save/SignedOut/Title
  (7), MobileMenu::Load, LoadFailed, SaveFailed,
  SCSetCurrentLangauge, Menu_RateGame.

Akar kecil kedua (TERAMATI):
`SaveSelectScreen::SaveSelection::GetColor` return
CRGBA non-trivial = sret x8 (disasm 0x3662A8: self x0,
`ldrb [x0,#0x14]` autosave, `mov x0,x8` tail ke ctor
CRGBA). Driver generik tidak pernah menyet x8, jadi
kedua sisi menulis warna ke alamat sampah. 1 simbol.

## Fix (mode-6 `_aa`, 158 case baru)

Varian lama tidak disentuh (tidak ada regresi case
pass). Setiap simbol belum-pass dapat
`hud_w15_e<idx>_aa` = `runCase(c, idx, 1, 6)`:
fixture mode-5 plus:

1. Fake JavaVM/JNIEnv pencatat di TU hud (pola
   wave20/25/32, tapi mandiri di file ini):
   `NVThreadInit(fakeVm)` kedua sisi, thiz sentinel
   (orig by-address 0x8B60C0 dari anchor TheCamera
   0xBBA8D0, rev by-name `s_event_globalThiz`),
   `AND_MovieInit(fakeEnv)` kedua sisi mengisi cache
   methodID dengan token interned yang sama
   (name+sig), warmup `NVThreadGetCurrentJNIEnv`
   kedua sisi di luar log terukur. Fork-per-case
   loader membuat install global ini aman.
2. Slot env: FindClass, GetMethodID/GetStaticMethodID/
   GetFieldID/GetStaticFieldID, Call{Object,Boolean,
   Int,Long,Float,Double,Void}MethodV (+ nonvirtual/
   static), NewStringUTF (nullptr → string kosong,
   kontrak fixture untuk `MobileMenu::Load`),
   GetStringUTFChars/Length, NewGlobalRef,
   GetObjectClass/Field, NewObjectV, NewByteArray,
   GetByteArrayElements, GetJavaVM, GetVersion;
   slot lain generic return-0.
3. Skrip return deterministik per method/cmd:
   `IsAmazonBuild=0` (NeedsAmazonDownload false,
   Play*Sound lanjut ke audio event, InitForNag
   lanjut), `IsDownloaded=1`, `SetLocale/resetinput/
   Download=1`, `GetDownloadState=2` (busy-wait
   StartDownload tanpa sleep keluar; DownloadThread
   ambil jalur state-2), `GetDownloadBytes=1048576`,
   `GetNetworkState=1`, `GetDeviceInfo=1`
   (InternalIsPressed fallback berhenti),
   `IsCloudAvailable/isTV/IsAppInstalled=0`,
   network/wifi=1, string Buildinfo/DeviceID/AppId/
   ArchiveName tetap.
4. Log JNI (method + argumen ter-parse dari signature
   + return skrip) dibandingkan persis orig vs rev
   tiap iterasi — kecuali DownloadThread/StartDownload/
   ProcessDataDownload yang meluncurkan thread asli
   (log balapan; ketiganya tetap dibandingkan lewat
   return/self/aux/globals seperti mode lain).
5. Global download di-reset per sisi (kGlobs seed 19,
   seed-only, mode ≥6 saja) agar SetupDataDownload
   deterministik antar iterasi.
6. GetColor dipanggil lewat prototipe bertipe sret
   (struct return non-trivial-dtor) dengan variasi
   slotNum/autosave/UseCloudSaves per iterasi
   (cloud-slot kuning, plain putih, slot 7, autosave).

Kejujuran bukti: lulus mode-6 = kesetaraan terhadap
kontrak JNI karangan ini + fixture mode-5, bukan bukti
perilaku ART/Java asli (batch21 §4); notes klaim masa
depan wajib menyebut fake-JNIEnv. `OS_ServiceAppCommand`
sendiri tidak diklaim ulang di sini (klaim wave32).

## Perkiraan terbuka (BELUM TERBUKTI, tanpa run perangkat)

- Keluarga JNI 44 simbol: akar crash pertamanya
  hilang. Yang paling mungkin langsung pass (badan
  kecil, hilir sudah ter-fixture): LanguageScreen ×7,
  SCSetCurrentLangauge, Menu_RateGame, AllowNagScreen,
  NeedsAmazonDownload, GetDownloadFilename,
  SetupDataDownload, Play*Sound ×4,
  CHIDJoystick::InternalIsPressed, Telemetry::
  SendTelemetry, MobileMenu::Load. Sisanya
  (InitFor*/LoadFailed/SaveFailed/HandleInput/
  MobileMenu::Update/Download*) masih bisa crash di
  akar hilir (alokasi screen, audio, file, thread).
  Perkiraan kasar 15–30 simbol terbuka dari keluarga
  ini, bukan janji.
- GetColor: 1 simbol, sangat mungkin pass (badan
  trivial, sret satu-satunya akar).
- 114 simbol belum-pass lain dapat case _aa yang sama
  (fixture mode-5 + JNI tidak merugikan mereka);
  akar font (34) dan file (26) tetap jadi pekerjaan
  berikutnya — mode-6 tidak menyentuhnya agar atribusi
  akar terbesar bersih.

## Bukti / verifikasi lokal

- Syntax-check meniru build_apk.sh:
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only native/tests/test_wave15_hud.cpp` OK;
  compile `-c -Wall -Wextra` OK (2 warning lama
  hudui kPrefsLanguage/kReloadGxt, bukan dari edit ini).
- `cases.inc` tidak disentuh (file bersama) — integrator
  wajib regen agar 158 case `_aa` terdaftar.
- Tidak ada varian generik yang dipensiunkan di slice
  ini (klaim simbol ever-pass sudah ter-cover varian
  kaya/stateful; crash variannya tidak memblokir).
