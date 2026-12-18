# Kelas E non-vtable (9 simbol): definisi benar + draft patch

HEAD `ca90ee9`, 2026-12-19. Host saja, ADB mati, tidak ada
edit source/file bersama/ledger/docs, tidak ada commit/push.
Hijau host BUKAN verified; pekerjaan ini tidak menaikkan
verified. Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

Basis: `device-test/proposals/batch10/asm-label-audit2.md`
(Kelas E 14 = 5 vtable + 9 non-vtable di bawah) dan
`never-defined.md` (tidak memuat kesembilan simbol ini;
isinya 67 warning anonymous-namespace Automobile/Rope/
AEVehicleAudioEntity — TERAMATI, jadi tidak ada temuan
tambahan dari file itu untuk tugas ini).

Binary yang dicek (baca saja):

- `~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
  SHA-256 `ab39a4ce…3355`, 49.783.136 byte, not stripped +
  DWARF (TERAMATI `sha256sum`/`file`). Catatan: ini file yang
  ditunjuk tugas; hash-nya beda dari target terkunci
  `12527bfd…` di docs — alamat di bawah adalah alamat file ini.
- Penyedia import-nya, `libSCAnd.so` di direktori yang sama,
  SHA-256 `523e9326…d880` (TERAMATI). `libGTASA.so`
  mencantumkan `libSCAnd.so` sebagai `DT_NEEDED` pertama
  (TERAMATI `readelf -dW`).

## Ringkasan putusan (TERAMATI kecuali ditandai)

| # | Simbol (label sekarang) | Di libGTASA asli | Putusan |
|---|---|---|---|
| 1 | `AvoidTheWallsFraction` | `_ZL21AvoidTheWallsFraction` LOCAL OBJECT 4 B `.bss` 0xBBB8EC | **Label polos salah.** File-static Camera.cpp asli; definisikan di `Camera.cpp` berlabel `_ZL…` |
| 2 | `AvoidTheWallsFractionSpeed` | `_ZL26AvoidTheWallsFractionSpeed` LOCAL OBJECT 4 B `.bss` 0xBBB8F0 | idem |
| 3 | `DrunkRotation` | `_ZL13DrunkRotation` LOCAL OBJECT 4 B `.bss` 0xBBB950 | idem |
| 4 | `_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE` | GLOBAL OBJECT 4 B `.rodata` 0x760848, nilai 8.0f | **Definisi nyata belum ada.** `static const float` kelasnya; definisikan di `TaskComplexGangFollower.cpp` (+5 saudara sekelas) |
| 5 | `GetCloudUploadResult` | `UND` FUNC GLOBAL | **Import `libSCAnd.so`** (terdefinisi di sana 0x1F0898, 16 B). Jangan definisikan |
| 6 | `GetRockstarID` | `UND` FUNC GLOBAL | **Import `libSCAnd.so`** (0x1EEC08, 12 B). Jangan definisikan |
| 7 | `SigningOutfromApp` | `UND` OBJECT GLOBAL | **Import `libSCAnd.so`** (0x3BD559, OBJECT 1 B `.bss`). Jangan definisikan |
| 8 | `_Z15EnterSocialCLubv` | `UND` FUNC GLOBAL | **Import `libSCAnd.so`** (0x1ACB60, 56 B). Ejaan `CLub` BENAR. Jangan definisikan |
| 9 | `rand` | `UND rand@LIBC` / `rand@@LIBC` | **libc.** Deklarasi sudah benar; jangan definisikan |

Jadi dari 9: 4 butuh definisi di source (3 Camera + 1 gang,
plus 5 konstanta saudara yang ikut didefinisikan), 5 adalah
import sah yang memang harus tetap undefined di arsip kita
dan terikat saat link/load ke penyedianya. Tidak ada satu pun
yang merupakan stub asli di libGTASA, alias, atau fungsi
nyata libGTASA yang belum direverse (TERAMATI: keempat import
SCAnd tidak punya badan di libGTASA sama sekali, hanya `UND`;
ketiga global Camera dan konstanta gang adalah data, bukan
fungsi; tidak satu pun dari 9 ada di `ledger/functions-arm64.csv`,
TERAMATI `grep -c` = 0).

## Bukti per simbol

### 1–3. Global Camera: file-static asli, label polos kita salah

Deklarasi + pemanggil (TERAMATI grep `source/`):

- `source/game/Core/Camera.cpp:298`
  `extern float AvoidTheWallsFraction asm("AvoidTheWallsFraction");`
  dipakai 2503, 2515, 2519 (`AvoidTheGeometry`).
- `Camera.cpp:332-333` `extern float AvoidTheWallsFractionSpeed
  asm("AvoidTheWallsFractionSpeed");` dipakai 2505–2517.
- `Camera.cpp:299` `extern float DrunkRotation asm("DrunkRotation");`
  dipakai 3963, 3978 (blok `CMBlur_Drunkness > 0`).
- Tidak ada deklarasi/pemanggil lain di `source/`; tidak ada
  di `InitOverlay.cpp` (TERAMATI grep).

Di binary asli (TERAMATI `readelf -sW` + `llvm-dwarfdump
--name=…`): ketiganya `LOCAL OBJECT` 4 byte di `.bss`
(section 19), DWARF `DW_TAG_variable`, tipe `float`,
`DW_AT_decl_file …/Core/Camera.cpp`, baris asli 376
(`AvoidTheWallsFraction`, 0xBBB8EC), 377
(`AvoidTheWallsFractionSpeed`, 0xBBB8F0), 272
(`DrunkRotation`, 0xBBB950), linkage `_ZL21…`/`_ZL26…`/
`_ZL13…`. Artinya di aslinya mereka `static` file-scope di
Camera.cpp, zero-init `.bss` — bukan extern global polos.
Label polos kita tidak akan pernah terikat ke apa pun:
undefined selamanya di link mandiri, dan di adapter
dua-sisi nama polos itu bukan nama aslinya.

Definisi yang benar mengikuti konvensi repo untuk file-static
asli: definisi (bukan `static` keyword) dengan asm label
`_ZL…` persis, binding global — pola `Cam.cpp:118-130`
(file-static Camera.cpp lain) dan `Streaming.cpp:80-96`
(komentar di sana: label `_ZL` asli supaya adapter dua-sisi
bisa mengacu `rev__ZL…`). Nilai awal: tanpa initializer
(`.bss` nol), sama seperti aslinya.

Uji emisi (TERAMATI, snippet `/tmp`, bukan source): definisi
`float AvoidTheWallsFraction asm("_ZL21AvoidTheWallsFraction");`
dkk. meng-emit `B _ZL21AvoidTheWallsFraction`,
`B _ZL26AvoidTheWallsFractionSpeed`, `B _ZL13DrunkRotation`
di g++ host maupun clang `--target=aarch64-linux-android21`.

Dampak test (TERAMATI grep `tests/`): stub weak berlabel
polos `AvoidTheWallsFraction`/`…Speed`/`DrunkRotation` ada di
`tests/test_camera.cpp:41,42,44` dan
`tests/collision_stubs.cpp:1582,1583,1589`. Sesudah patch,
stub itu jadi simbol polos mati (weak, tidak konflik, tidak
lagi dirujuk Camera) — tidak ada test yang men-seed/membaca
stub itu (hanya storage, TERAMATI grep nama stub-nya).
Pembersihannya opsional, diff terpisah di bawah.

### 4. `ms_fDistFromLeaderCanStop`: konstanta nyata, definisi belum ada

- Deklarasi kelas: `source/game/Task/TaskComplexGangFollower.h:46`
  `static const float ms_fDistFromLeaderCanStop; // 8`, bersama
  5 saudara di baris 47–51 (64, 5, 25, 9, `ms_iMaxStaticCounter`
  8) dan `ms_nUseClimbing` baris 52. Komentar header baris
  36–40 menyatakan definisi sengaja tidak dibuat ("definitions
  live with the original data… defining them here would add
  symbols beyond the 13 ledger rows").
- Satu-satunya referensi label di source:
  `source/game/Events/EventHandler.cpp:68`
  `extern float g_GangFollowerStopDist asm("_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE");`
  dan deklarasi itu mati (nama `g_GangFollowerStopDist` muncul
  1× di file itu, TERAMATI) — pola yang sama dengan beberapa
  `g_…` mati lain di file yang sama. `TaskComplexGangFollower.cpp`
  sendiri memakai literal (`64.0f` baris 557, `8.0f` baris 211),
  tidak membaca konstantanya.
- Di binary asli (TERAMATI `readelf -sW`): GLOBAL OBJECT 4 B
  `.rodata` (section 10) 0x760848; byte di sana `00000041`
  = 8.0f persis (TERAMATI baca file). DWARF: member
  `const float`, `Task/TaskGangs.h:138`, external+declaration
  di deklarasi kelas, definisi di 0x760848. Kelima saudaranya
  berurutan sesudahnya: 0x76084C=64.0f, 0x760850=5.0f,
  0x760854=25.0f, 0x760858=9.0f, 0x76085C=`int32` 8
  (TERAMATI byte `.rodata`). `ms_nUseClimbing` beda: D 4 B
  0x88CDD8 dan storage-nya sudah disediakan
  `InitOverlay.cpp:1036-1038` (`revstor_131_…`), jadi tidak
  ikut didefinisikan di patch ini (akan dobel).

Putusan: definisikan keenam `static const` di
`TaskComplexGangFollower.cpp` — pola yang sama dengan kelas
saudara (`TaskComplexFollowNodeRoute.cpp:203-205`,
`TaskCarUtils.cpp:234-238`, dll., TERAMATI). Alasan header
("simbol di luar 13 baris ledger") tidak berlaku untuk data:
ledger adalah daftar fungsi, dan `ms_nUseClimbing` pun sudah
disediakan sebagai data di InitOverlay. Mendefinisikan hanya
satu dari enam akan menyisakan lima deklarasi kelas yang sama
statusnya; keenamnya satu definisi blok di aslinya
(0x760848–0x76085F berurutan). Deklarasi mati di
`EventHandler.cpp:68` dibiarkan: sesudah patch labelnya
terikat ke definisi nyata (keluar dari daftar tidak-match
audit), dan menghapusnya adalah urusan pembersihan terpisah
yang juga menyentuh `g_…` mati lain.

Uji emisi (TERAMATI snippet `/tmp`): definisi
`const float CTaskComplexGangFollower::ms_fDistFromLeaderCanStop = 8.0f;`
meng-emit `R _ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE`
di -O0/-O2/-O3 walau tidak dirujuk TU-nya.

### 5–8. Import libSCAnd.so: jangan definisikan di source kita

Keempatnya `UND` di libGTASA (TERAMATI `readelf -sW`: FUNC
GLOBAL UND untuk tiga fungsi, OBJECT GLOBAL UND untuk
`SigningOutfromApp`) dan terdefinisi sebagai ekspor GLOBAL
di `libSCAnd.so` (TERAMATI `readelf -sW --dyn-syms`):

| Simbol | libSCAnd | Ukuran/tipe |
|---|---|---|
| `_Z15EnterSocialCLubv` | 0x1ACB60 | FUNC 56 B `.text` |
| `GetRockstarID` | 0x1EEC08 | FUNC 12 B `.text` |
| `GetCloudUploadResult` | 0x1F0898 | FUNC 16 B `.text` |
| `SigningOutfromApp` | 0x3BD559 | OBJECT 1 B `.bss` |

Ini menutup status BELUM TERBUKTI audit untuk
`_Z15EnterSocialCLubv`: ejaan `CLub` adalah ejaan asli
(TERAMATI di dynsym kedua library), bukan salah ketik dan
bukan fungsi libGTASA yang belum direverse. Mendefinisikan
keempatnya di source kita akan meng-interpose definisi
libSCAnd yang sebenarnya — salah. Yang benar: deklarasi
extern dipertahankan apa adanya; undefined di arsip host
adalah keadaan yang diharapkan untuk import, sama seperti
di libGTASA asli.

Deklarasi/pemanggil kita sudah cocok dengan ABI penyedianya
(TERAMATI):

- `EnterSocialCLub`: deklarasi
  `source/game/HUD/SelectScreen.cpp:50`
  `void EnterSocialCLub() asm("_Z15EnterSocialCLubv");`,
  dipanggil `SelectScreen::OnSocialClub` baris 174.
  Badan di libSCAnd (TERAMATI disassembly 56 B): lazy-init
  singleton `GTASA` (alokasi 0x1D0, `_ZN5GTASAC2Ev`) lalu
  tail-call PLT dengan `this` itu — fungsi nyata, bukan stub
  kosong; semantik PLT tujuannya BELUM TERBUKTI dari tugas ini
  dan tidak perlu untuk putusan import.
- `SigningOutfromApp`: deklarasi `SelectScreen.cpp:105`
  `extern bool SigningOutfromApp asm("SigningOutfromApp"); // undefined`,
  ditulis `= true` baris 172. Ukuran 1 B di libSCAnd cocok
  dengan `bool` kita.
- `GetCloudUploadResult`: deklarasi
  `source/game/HUD/CloudWaitScreen.cpp:43`
  `int32 GetCloudUploadResult() asm("GetCloudUploadResult");`
  (di dalam `extern "C"` + anonymous namespace), dipanggil
  `Render` baris 119; komentar file baris 40–42 sudah
  mencatat undefined import. Badan libSCAnd (TERAMATI
  disassembly 16 B): `return *global_int_ptr;` — cocok
  `int32` tanpa argumen.
- `GetRockstarID`: deklarasi
  `source/game/Core/GenericGameStorage.cpp:63`
  `EXT(char*, GetRockstarID, (), "GetRockstarID");` dan
  `source/game/Core/PcSave.cpp:67`
  `extern "C" char* GetRockstarID();`. Pemanggil:
  `GenericGameStorage.cpp:385,730`, `PcSave.cpp:139,204`,
  semuanya sebagai `%s` sprintf nama file save cloud.
  Badan libSCAnd (TERAMATI disassembly 12 B):
  `return global_char_ptr;` — cocok `char*` tanpa argumen.
  Apakah pointer itu bisa null sebelum login SC adalah
  BELUM TERBUKTI (di luar tugas ini; pemanggil kita
  meneruskannya ke `%s` tanpa cek, sama seperti aslinya
  INFERENSI dari bentuk pemanggilan yang sama).

Satu-satunya perubahan yang diusulkan untuk kelompok ini
adalah komentar: `// undefined` di `SelectScreen.cpp:105`
menyesatkan (seolah belum diketahui), dan tiga deklarasi
lain belum menyebut penyedianya. Diff komentar saja di bawah;
tanpa diff itu pun kode sudah benar.

Stub test yang sudah ada untuk keempatnya
(`tests/test_select_screen.cpp:61,111`,
`tests/test_generic_game_storage.cpp:105-106`,
`tests/test_pc_save.cpp:189-190`,
`tests/test_cloud_wait_screen.cpp:226`, weak di
`collision_stubs.cpp`) adalah test double yang benar untuk
import dan dipertahankan (TERAMATI grep).

### 9. `rand`: libc, sudah benar

Deklarasi `source/game/Task/TaskComplexObserveTrafficLights.cpp:26`
`int ExtRand() asm("rand");` (dalam `extern "C"` + anonymous
namespace), dipanggil baris 87 (`ExtRand() & 0xFFFF`).
Di libGTASA asli: `UND rand@LIBC` (TERAMATI), jadi memang
import libc, bukan fungsi game. Tidak ada definisi yang
perlu dibuat; host maupun Android mengikatnya ke libc.
Tidak ada patch.

## Draft patch persis (untuk integrator; belum diterapkan)

Ketiga blok diff di bawah lulus `git apply --check` terhadap
HEAD `ca90ee9` (TERAMATI, dijalankan terpisah per blok;
patch tidak diterapkan ke working tree).

### Patch utama — definisi Camera + konstanta gang

```diff
diff --git a/source/game/Core/Camera.cpp b/source/game/Core/Camera.cpp
--- a/source/game/Core/Camera.cpp
+++ b/source/game/Core/Camera.cpp
@@ -295,8 +295,13 @@
 // thread/atomics semantics BELUM TERBUKTI.
 extern void* renderQueue asm("renderQueue");
 extern uint8 AEAudioHardware[] asm("AEAudioHardware");
-extern float AvoidTheWallsFraction asm("AvoidTheWallsFraction");
-extern float DrunkRotation asm("DrunkRotation");
+// File-static in the original Camera.cpp (LOCAL OBJECT 4 B
+// .bss, DWARF decl lines 376/377/272); asm labels keep the
+// _ZL mangling with global binding (Cam.cpp pattern) so the
+// two-sided adapter can reach rev__ZL... .
+float AvoidTheWallsFraction
+    asm("_ZL21AvoidTheWallsFraction"); // 0xBBB8EC
+float DrunkRotation asm("_ZL13DrunkRotation"); // 0xBBB950
 void CCam_KeepTrackOfTheSpeed(void* cam, const CVector& source,
                               const CVector& target, const CVector& up,
                               const float& alpha, const float& beta,
@@ -329,8 +334,8 @@
 extern bool gPlayerPedVisible asm("gPlayerPedVisible");
 void CCam_Get_TwoPlayer_AimVector(void* cam, CVector& out)
     asm("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector");
-extern float AvoidTheWallsFractionSpeed
-    asm("AvoidTheWallsFractionSpeed");
+float AvoidTheWallsFractionSpeed
+    asm("_ZL26AvoidTheWallsFractionSpeed"); // 0xBBB8F0
 extern CColPoint gaTempSphereColPoints[] asm("gaTempSphereColPoints");
 bool CPedIntelligence_GetUsingParachuteBool(const void* intel)
     asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
diff --git a/source/game/Task/TaskComplexGangFollower.cpp b/source/game/Task/TaskComplexGangFollower.cpp
--- a/source/game/Task/TaskComplexGangFollower.cpp
+++ b/source/game/Task/TaskComplexGangFollower.cpp
@@ -4,6 +4,23 @@
 #include <cstddef>
 #include <cstdlib>
 
+// Static const data (TERAMATI .rodata 0x760848..0x76085F,
+// in this order). ms_nUseClimbing storage lives in
+// InitOverlay.cpp (revstor), not here.
+const float CTaskComplexGangFollower::ms_fDistFromLeaderCanStop =
+    8.0f;
+const float
+    CTaskComplexGangFollower::ms_fDistFromLeaderCanStopSqr =
+    64.0f;
+const float CTaskComplexGangFollower::ms_fTargetSlowDownDist =
+    5.0f;
+const float
+    CTaskComplexGangFollower::ms_fTargetSlowDownDistSqr = 25.0f;
+const float
+    CTaskComplexGangFollower::ms_fLeaderIsMovingDeltaDistSqr =
+    9.0f;
+const int32 CTaskComplexGangFollower::ms_iMaxStaticCounter = 8;
+
 // See header. All offsets/addresses TERAMATI from the arm64
 // disassembly unless marked otherwise. Ped/entity field
 // offsets: +0x08 position (when no matrix), +0x18 matrix ptr
diff --git a/source/game/Task/TaskComplexGangFollower.h b/source/game/Task/TaskComplexGangFollower.h
--- a/source/game/Task/TaskComplexGangFollower.h
+++ b/source/game/Task/TaskComplexGangFollower.h
@@ -32,11 +32,10 @@
 //   object event) get their vtable pointers from weak extern
 //   references to the original vtable symbols, so host tests
 //   link without stubbing them.
-// - The static data members below are declared only (values
-//   TERAMATI in .rodata: 8, 64, 5, 25, 9, 8); their
-//   definitions live with the original data, not in the
-//   ledger function set, so defining them here would add
-//   symbols beyond the 13 ledger rows.
+// - The static const data members below are defined in
+//   TaskComplexGangFollower.cpp (values TERAMATI in .rodata
+//   0x760848..0x76085F: 8, 64, 5, 25, 9, 8). ms_nUseClimbing
+//   storage is provided by InitOverlay.cpp (revstor).
 
 class CPed;
 class CPedGroup;
```

### Patch komentar saja — import libSCAnd (opsional, kode sudah benar)

```diff
diff --git a/source/game/HUD/SelectScreen.cpp b/source/game/HUD/SelectScreen.cpp
--- a/source/game/HUD/SelectScreen.cpp
+++ b/source/game/HUD/SelectScreen.cpp
@@ -47,6 +47,8 @@
 void AddMenuStat(int32 stat, int32 value)
     asm("_Z11AddMenuStat8MenuStati");
 void SetAndroidPaused(int32 paused) asm("_Z16SetAndroidPausedi");
+// Import from libSCAnd.so (UND in libGTASA; spelling CLub
+// is the original dynsym name in both libraries).
 void EnterSocialCLub() asm("_Z15EnterSocialCLubv");
 void MenuApplyAudioSettings() asm("_Z23Menu_ApplyAudioSettingsv");
 int32 OSScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
@@ -102,7 +104,7 @@
 extern uint8 TheText[] asm("TheText");              // 0xCA0888
 extern RwOpenGLVertex maVertices[8] asm("maVertices"); // 0x8BE868
 extern bool bInputDialogActive asm("_ZL18bInputDialogActive");
-extern bool SigningOutfromApp asm("SigningOutfromApp"); // undefined
+extern bool SigningOutfromApp asm("SigningOutfromApp"); // import libSCAnd.so (1 B)
 
 namespace {
 
diff --git a/source/game/Core/GenericGameStorage.cpp b/source/game/Core/GenericGameStorage.cpp
--- a/source/game/Core/GenericGameStorage.cpp
+++ b/source/game/Core/GenericGameStorage.cpp
@@ -60,7 +60,7 @@
 EXTV(bool, bTrainingMission, "_ZN9CGangWars16bTrainingMissionE");
 
 EXT(bool, IsCloudSlot, (int32), "_Z11IsCloudSloti");
-EXT(char*, GetRockstarID, (), "GetRockstarID"); // imported (U in locked lib)
+EXT(char*, GetRockstarID, (), "GetRockstarID"); // import libSCAnd.so (UND in libGTASA)
 EXT(void, ResetFenceCount, (), "_Z15ResetFenceCountv");
 EXT(void, AddDataFence, (), "_Z12AddDataFencev");
 EXT(void, ReadDataFence, (), "_Z13ReadDataFencev");
diff --git a/source/game/Core/PcSave.cpp b/source/game/Core/PcSave.cpp
--- a/source/game/Core/PcSave.cpp
+++ b/source/game/Core/PcSave.cpp
@@ -64,7 +64,7 @@
 int32 OS_FileDelete(OSFileDataArea area,
                     const char* name); // _Z13OS_FileDelete14OSFileDataAreaPKc @ 0x31C590
 bool IsCloudSlot(int32 slot);          // _Z11IsCloudSloti @ 0x355B4C
-extern "C" char* GetRockstarID();      // imported (U, C linkage)
+extern "C" char* GetRockstarID();      // import libSCAnd.so (UND, C linkage)
 bool IsSCCloudAvailable();             // _Z18IsSCCloudAvailablev @ 0x341C1C
 void SaveGameToSCCloud(int32 slot, const char* data,
                        int32 size); // _Z17SaveGameToSCCloudiPKci @ 0x341FDC
diff --git a/source/game/HUD/CloudWaitScreen.cpp b/source/game/HUD/CloudWaitScreen.cpp
--- a/source/game/HUD/CloudWaitScreen.cpp
+++ b/source/game/HUD/CloudWaitScreen.cpp
@@ -37,7 +37,7 @@
 extern "C" {
 GxtChar* CTextGet(void* self, const char* tag)
     asm("_ZN5CText3GetEPKc");
-// Undefined import in the locked build (TERAMATI, nm U);
+// Import from libSCAnd.so (UND in libGTASA, TERAMATI);
 // return semantics beyond ==0 / ==1 / other are BELUM
 // TERBUKTI.
 int32 GetCloudUploadResult() asm("GetCloudUploadResult");
```

### Pembersihan test opsional (sesudah patch utama)

Stub weak berlabel polos untuk tiga global Camera menjadi
mati; boleh dihapus, boleh dibiarkan (weak, tanpa konflik):

```diff
diff --git a/tests/test_camera.cpp b/tests/test_camera.cpp
--- a/tests/test_camera.cpp
+++ b/tests/test_camera.cpp
@@ -38,10 +38,7 @@
 
 WEAK alignas(16) char stub_data_1[8192] asm("AEAudioHardware");
 WEAK alignas(16) char stub_data_2[8192] asm("AudioEngine");
-WEAK alignas(16) char stub_data_3[8192] asm("AvoidTheWallsFraction");
-WEAK alignas(16) char stub_data_4[8192] asm("AvoidTheWallsFractionSpeed");
 WEAK alignas(16) char stub_data_5[8192] asm("CINCAM");
-WEAK alignas(16) char stub_data_6[8192] asm("DrunkRotation");
 WEAK alignas(16) char stub_data_7[8192] asm("RsGlobal");
 WEAK alignas(16) char stub_data_8[8192] asm("Scene");
 WEAK alignas(16) char stub_data_9[8192] asm("SequenceOfBoatCams");
diff --git a/tests/collision_stubs.cpp b/tests/collision_stubs.cpp
--- a/tests/collision_stubs.cpp
+++ b/tests/collision_stubs.cpp
@@ -1579,14 +1579,11 @@
 WEAK alignas(16) char stub_gdata_1[0x1000] asm("AllValidWinJoys");
 WEAK alignas(16) char stub_gdata_2[0x1000] asm("AllowMissionReplay");
 WEAK alignas(16) char stub_gdata_3[0x1000] asm("AmbientLightColourForFrame");
-WEAK alignas(16) char stub_gdata_4[0x1000] asm("AvoidTheWallsFraction");
-WEAK alignas(16) char stub_gdata_5[0x1000] asm("AvoidTheWallsFractionSpeed");
 WEAK alignas(16) char stub_gdata_6[0x1000] asm("BannerWindTabel");
 WEAK alignas(16) char stub_gdata_7[0x1000] asm("CINCAM");
 WEAK alignas(16) char stub_gdata_8[0x1000] asm("DAMPING_LIMIT_IN_FRAME");
 WEAK alignas(16) char stub_gdata_9[0x1000] asm("DAMPING_LIMIT_OF_SPRING_FORCE");
 WEAK alignas(16) char stub_gdata_10[0x1000] asm("DoMissionCleanup");
-WEAK alignas(16) char stub_gdata_11[0x1000] asm("DrunkRotation");
 WEAK alignas(16) char stub_gdata_12[0x1000] asm("FadeDistMult");
 WEAK alignas(16) char stub_gdata_13[0x1000] asm("FilledColPointIndex");
 WEAK alignas(16) char stub_gdata_14[0x1000] asm("HIGHSPEED_ELASTICITY_MULT_COPCAR");
```

## Verifikasi yang disarankan sesudah integrator menerapkan

1. Bangun ulang arsip host; `nm` harus menunjukkan
   `B _ZL21AvoidTheWallsFraction`,
   `B _ZL26AvoidTheWallsFractionSpeed`, `B _ZL13DrunkRotation`,
   `R _ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE`
   (+5 saudara `R`), dan `U` polos
   `AvoidTheWallsFraction`/`…Speed`/`DrunkRotation` hilang.
2. Sapuan label audit2 diulang: Kelas E turun 14 → 10
   (5 vtable + 4 import SCAnd + `rand` tetap, dan itu memang
   keadaan akhir yang benar untuk kesembilan non-vtable ini:
   4 terdefinisi, 5 import sah).
3. Test host terkait tetap hijau: test_camera,
   test_select_screen, test_cloud_wait_screen,
   test_generic_game_storage, test_pc_save, dan test
   TaskComplexGangFollower/EventHandler bila ada.
4. Tidak ada perubahan ledger/verified dari patch ini:
   keempat definisi adalah data, bukan fungsi ledger.

## Batas

- Alamat/ukuran dari file `ab39a4ce…` yang ditunjuk tugas,
  bukan dari target terkunci `12527bfd…`; bila integrator
  membandingkan ke target terkunci, alamat `.bss`/`.rodata`
  bisa bergeser, tetapi nama/linkage/tipe adalah sifat
  simbolnya (INFERENSI bahwa keduanya sama di kedua build;
  BELUM TERBUKTI untuk file terkunci karena tidak dicek di
  tugas ini).
- Semantik dalam libSCAnd (singleton GTASA, pointer global
  RockstarID/cloud-result) hanya dibaca sejauh badan ekspor
  kecilnya; perilaku login/cloud-nya BELUM TERBUKTI dan di
  luar scope.
- Perilaku di perangkat tidak diuji (ADB mati); tidak ada
  klaim verified baru.
