# Batch45 HUD — frontier font/file, mode-7 `_ab`

HEAD 3d981ae, verified 14.952/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch44/hud_wave15.jsonl`
(2.312 case = 809 pass / 15 fail / 1.488 crash; 656 simbol,
523 pernah pass, **133 belum pernah pass**). Mode-6 `_aa`
batch44 membuka 25 simbol (158 case = 25 pass / 3 fail /
130 crash). Edit hanya
`device-test/native/tests/test_wave15_hud.cpp` + catatan ini.
Tidak ada source reversed yang diubah, tidak commit/push,
tidak run perangkat. Verified tidak diklaim naik — kenaikan
hanya dari rerun A/B perangkat koordinator.

## Triase (TERAMATI)

Call-graph disasm lib asli (`bl` + `b` di luar badan,
PLT di-resolve lewat `.rela.plt`, closure lewat simbol
ledger; lib samptest hanya baca, SHA-256 `ab39a4ce…`,
alamat cocok ledger):

| Keluarga akar (closure depth-3) | Simbol belum-pass mencapai |
|---|---|
| `CFont::PrintString` | 36/133 |
| `CFont::RenderFontBuffer` | 19/133 |
| font-union (PrintString ∪ RenderFontBuffer) | **39/133** |
| `OS_FileOpen` | 29/133 |
| `CFileMgr::OpenFile` | 25/133 |
| file-union | **34/133** |
| font ∪ file | **69/133** (irisan 4) |
| `CSprite2d::*` | 73/133 |
| `CText::Get` | 35/133 |
| `OS_ServiceAppCommand` | 21/133 |
| `CAudioEngine::ReportFrontendAudioEvent` | 23/133 |

Depth-2: font-union 33, file-union 27, gabungan 57.
Angka closure adalah batas atas jangkauan, bukan bukti
akar crash per simbol.

## Akar font (TERAMATI dari fixture + source)

Fixture mode 0–6 tidak pernah menyentuh:

- `fontBuffer`/`pFontBufferPosn` (lokal orig
  0xCE1778/0xCE1B78; rev anonymous-namespace di
  `source/game/HUD/Font.cpp`) — tidak di-reset antar
  iterasi/sisi, jadi record PrintString menumpuk sampai
  flush `RenderFontBuffer` di tengah badan berikutnya.
- `CFont::Size[2]` (420 B), `GxtErrorString` (50 B),
  `GLOBAL_FONT_SCALE`, `HudColour` (64 B),
  `CSprite2d::nextBufferVertex/nextBufferIndex` —
  tidak ada di `kGlobs`; Size/GxtErrorString kosong
  berarti lebar glyph 0 dan `CText::Get` miss
  mengembalikan string kosong (PrintString tidak
  menggambar apa pun), counter sprite menumpuk sampai
  flush `RenderVertexBuffer`/`AddToBuffer`.
- `CFont::Details` hanya disemai sebagian mode-2
  (Color/Scale/WrapEnd); `AlphaFade=0`,
  `Proportional=0`, `Centrex=0` — bukan state
  `CFont::Initialise`.

## Akar file (TERAMATI disasm)

`NvFOpen` 0x31BBE4: jalur asset di 0x31BD04
`ldr x0,[s_manager 0x8B60B0]; bl AAssetManager_open`
**tanpa cek null**. `s_manager` hanya diisi
`NvAPKInit` (JNI asset manager), yang tidak pernah
dipanggil harness. Urutan `OS_FileOpen` read:
`NvFOpen(nullptr, name)` (fopen `StorageRootBuffer+name`)
lalu, bila miss, `NvFOpen(BasePath, …)` yang masuk
jalur asset → `AAssetManager_open(nullptr, …)` crash.
Jadi **setiap read file yang miss crash di harness**,
bukan bukti badan rev salah. Ditambah
`StorageRootBuffer`/`BasePath`/`fileMutex`/
`CFileMgr::ms_dirName/ms_rootDirName/fileDataArea`
tidak pernah disemai: root kosong membuat path tulis
user-area jadi `/<nama>` (tak writable) dan
`fileMutex=null` untuk jalur async.

## Fix mode-7 (`_ab`, 133 case baru)

Varian lama tidak disentuh. Setiap simbol belum-pass
dapat `hud_w15_e<idx>_ab` = `runCase(c, idx, 1, 7)`:
fixture mode-6 (termasuk fake JNI) plus:

1. **Font per sisi**: `CFont::InitPerFrame` kedua sisi
   (reset `fontBuffer`/`pFontBufferPosn`, sprite buffer,
   `RenderState.Style=-1`), lalu Details penuh ala
   `Initialise` (AlphaFade 255, Proportional 1,
   WrapEnd/Centrex 1920, BGColor 128), RenderState
   skala/warna, `Size[2]` lebar deterministik
   (12+((i·7+font·3)%17), NonProp 16),
   `GxtErrorString="TEST"` (Get-miss mengembalikan teks
   nyata sehingga PrintString benar-benar menggambar),
   `GLOBAL_FONT_SCALE=1`, `HudColour` 16 warna,
   `NearScreenZ/RecipNearClip`, Sprite/PS2Sprite =
   tekstur palsu. Global baru di `kGlobs` seed 20
   (mode ≥7 saja, seed-only; ukuran dari dynsym).
2. **GOT-patch `AAssetManager_open` → nullptr** di
   kedua DSO (pola batch23, parse ELF in-memory +
   mprotect halaman GOT; fork-per-case, tanpa restore).
   Read-miss jadi gagal bersih dan fallback fopen
   `NvFOpen` jalan. Gagal patch = degradasi diam-diam
   ke sandbox saja (file dikenal tetap terbuka).
3. **Sandbox file per sisi**: direktori writable
   pertama dari kandidat (`$TMPDIR`, external-files
   `com.evilnathan.gtasareversed.test`, internal files,
   `/data/local/tmp`, `.`) → `hud45_o`/`hud45_r`;
   `StorageRootBuffer=<dir>/`, `BasePath=""`,
   `AND_FileInitialize` per sisi (fileMutex segar),
   `ms_dirName/ms_rootDirName/fileDataArea` nol,
   `gamepads`/`keys`/`firstAsyncFile` nol (seed 20).
4. **File fabrikasi valid** ditulis ulang tiap
   sisi/iterasi, varian nama literal-backslash **dan**
   slash (NvFOpen pertama memakai nama apa adanya dari
   `ms_dirName`, fallback user-area memakai path
   slash): `DATA\FONTS.DAT` ([PROP] 26×8=0xD0 lebar
   per font), `TEXT\*.GXT` 7 bahasa (TKEY 1 entri +
   TDAT "TEST", `CText::Load` selesai sesudah TDAT),
   `data\KeyboardMappings.cfg`, 6 cfg touch default +
   `Adjustable.cfg` (baris `PositionAndScale …;
   WIDGET_POSITION_RADAR/PAUSE`), `data\ShopUVs.dat`,
   `gta_sa.set`/`gtacloudsave.set` (4096 B pola,
   int pertama 37), `scache_small*.txt`.
5. **Pohon file dibandingkan persis** orig vs rev tiap
   iterasi (target tulis termasuk `Adjustable.cfg`,
   `KeyboardMappings.cfg`, `.set`), kecuali keluarga
   thread download (log/isi balapan, pola jni-log
   mode-6).

Kejujuran bukti: lulus mode-7 = kesetaraan terhadap
kontrak fake-JNI mode-6 + sandbox fabrikasi ini, bukan
bukti aset/file game asli; notes klaim masa depan wajib
menyebut fake-JNIEnv + sandbox. GOT-patch mprotect
halaman RELRO di perangkat BELUM TERBUKTI untuk TU ini
(preseden batch23/25); jalur sandbox kandidat pertama
juga BELUM TERBUKTI sampai rerun — bila tidak ada
kandidat writable, `sandboxOk=false` dan cek file
dilewati (font + GOT-patch tetap jalan).

## 3 fail `_aa` batch44 (diagnosis, tidak disentuh)

- `CHIDJoystick::InternalIsPressed` jni-log orig
  `[int GetDeviceInfo(1)=1;]` rev `[]` — akar TERAMATI
  di source rev: `OS_GetDeviceInfo` L41
  (`L41AndSystemInput.cpp`) `CallInt` hanya lewat host
  hook `L41Host().callInt`, tanpa hook return 0 tanpa
  JNI. Itu badan library di luar slice hud; usulan
  koordinator: CallInt/CallBool/CallObj/CallVoid L41
  jalur asli slot JNI (CallIntMethodV 50 dst.) bila
  hook kosong, seperti `Env()` yang sudah begitu.
- `Menu_RateGame` jni-log orig
  `[NewStringUTF(market://…); void OpenLink(market://…)]`
  rev `[void OpenLink(obj)]` — BELUM TERBUKTI akarnya
  (badan rev `OS_ServiceRateApp` L40 tampak setara
  disasm orig 0x32228C: snprintf + NewStringUTF slot
  167 + CallVoidMethod; log rev tanpa NewStringUTF dan
  argumen bukan fake-string). Perlu diag perangkat/
  slice library, bukan fixture hud.
- `MobileMenu::Update` diff self @16 orig=38 rev=d5 —
  belum didiagnosis slice ini (bukan font/file).

Ketiganya ikut dapat case `_ab`; fail yang sama
diperkirakan berulang sampai akar di atas dibereskan.

## Perkiraan terbuka (BELUM TERBUKTI, tanpa run perangkat)

- Font-union 39 + file-union 34 (gabungan 69/133):
  akar crash pertamanya hilang. Yang paling mungkin
  langsung pass: badan render menu/screen yang hanya
  terhalang font buffer/state, dan badan file
  Save/Load cfg/.set/GXT/FONTS yang kini punya file
  valid + root writable. Sisanya masih bisa crash di
  akar hilir (audio event 23, tekstur/TXD, input
  LIB_Pointer/Keyboard, alokasi screen, thread).
  Perkiraan kasar 20–45 simbol terbuka, bukan janji.
- 64 simbol lain di luar gabungan font/file tetap
  dapat `_ab` (fixture mode-7 tidak merugikan mereka
  secara desain); akar berikutnya audio/input/TXD.

## Bukti / verifikasi lokal

- Compile-check meniru build_apk.sh:
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -Wall -Wextra -c native/tests/test_wave15_hud.cpp`
  OK (2 warning lama hudui kPrefsLanguage/kReloadGxt,
  bukan dari edit ini).
- `kGlobs` total 0x12D28 < buffer snapshot 0x14000.
- 133 case `_ab` unik, indeks entry cocok tabel
  `kEntries` (656 entri).
- `cases.inc` tidak disentuh (file bersama) —
  integrator wajib regen agar 133 case `_ab`
  terdaftar.

## Rerun yang diminta

Grup `hud_wave15` penuh (filter `hud_wave15`) sesudah
regen `cases.inc`; klaim potensial = simbol `_ab` yang
pass pertama kali (maksimum 133, realistis lihat
perkiraan di atas), dengan veto terhadap fail/crash
varian lain seperti biasa.
