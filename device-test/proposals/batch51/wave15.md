# Batch51 WAVE15 — regresi batch50: residu cam, matfx_42, txd_40

HEAD `004e8bc`, verified 15.345/18.265 pada penugasan.
Host saja: tanpa ADB/run perangkat, tanpa commit/push,
tanpa klaim kenaikan verified. Label: TERAMATI /
INFERENSI / BELUM TERBUKTI.

Input batch50 `wave15` (TERAMATI jsonl): 503 kasus,
432 pass / 70 fail / 1 crash, dari baseline batch49
495 pass / 0 fail / 8 crash. Dari 8 crash lama, 7 kini
tidak crash (matfx_43 pass; txd_26/42 fail cam-saja;
world_05/34/35, txd_40 fail cam+ekstra; lihat §3/§4),
matfx_42 masih crash signal 11. Seed render-state
batch50 hanya berjalan pada 8 entry crash lama
(TERAMATI scoping `contains(sym,...)` di seedFixture,
fork-per-case), jadi regresi 64 pass-lama bukan seed
yang bocor ke jalur mereka.

## 1. Fail 70: residu viewMatrix/frustum kamera

Semua 70 fail firstFail `cam @64 orig=02 rev=00`
(txd_40 @88), termasuk diag s20 seed-only di kedelapan
famili (TERAMATI). @64 = cam+0x40 = viewMatrix[0].
`RwCameraCreate` hanya menolkan viewMatrix word 3;
sisanya + frustumPlanes adalah freelist garbage sampai
CameraSync jalan (TERAMATI RwCamera.h quirk), dan seed
fixture tidak pernah sync kamera. Nilai residu mengikuti
riwayat alokasi per sisi — pola batch45/46/48, muncul
saat layout biner bergeser, bukan regresi entry
(INFERENSI dari pola: seed sama persis untuk 432 pass
dan 70 fail; failures=2 = cam di kedua iter, failures=1
untuk entry once).

Fix (snapshot saja, jalur eksekusi 495 pass lama tidak
berubah): `maskHead` cam menolkan viewMatrix
0x40..0x80 dan jendela frustumPlanes 0xC0..0x100
sebelum normalisasi lane. Semua field cam tertulis
(object, projectionType, begin/endUpdate, frame/z
raster, viewWindow/recip/offset, near/far/fog/
zScale/zShift, renderFrame) tetap dibandingkan eksak.
Batas jujur: nilai viewMatrix/frustum hasil sync tidak
dibandingkan di fixture ini; sync kamera sendiri
tercakup kasus kamera rwcore, bukan wave15.

## 2. Crash matfx_42 AllInOneRenderCB

matfx_43 DefaultRender (fungsi langsung) pass, matfx_42
masih signal 11 (TERAMATI). Dispatch AllInOne lewat
pointer global `_rpMatFXOpenGL{Bump,Env,Dual,UVAnim}
Render` yang hanya dipasang `_rpMatFXPipelinesCreate`;
itu berjalan sekali di MatFXOpen (pluginOpen) sebelum
render queue ada — bila pembuatan pipeline gagal di
sana, pointer tetap null dan dispatch bump (enrich
flags=3) memanggil lewat null (INFERENSI, tanpa logcat;
titik fault persis BELUM TERBUKTI). Fix khusus entry
ini: sesudah seedRenderState, jalankan ulang
`_rpMatFXPipelinesCreate` per sisi (entry matfx_37
membuktikan panggilan itu sendiri aman di kedua sisi),
lalu arm ulang gate skip-blend dan reset queueBase.
Juga di seedRenderState (hanya entry crash lama):
pin `_rwOpenGLLightingEnabled=0`,
`_rwOpenGLColorMaterialEnabled=0`, dan
`_rwOpenGLOpaqueBlack={0,0,0,1}` — cabang lighting
AllInOne membaca global itu, yang sebelumnya disampel
LightsOpen dari state emu sisa pembuatan pipeline per
sisi (TERAMATI source OpenGLLights.cpp).

## 3. Ekstra world_05/34/35: probe queue

Ketiganya failures=4 vs failures=2 entry world lain
(TERAMATI): satu check ekstra per iter, tepat pada
tiga entry render/instance. Satu-satunya check khusus
entry render adalah probe byte queue eksak batch50
(INFERENSI itu yang gagal; ukuran payload command
adalah detail encoding penulis queue tiap sisi). Probe
kini membandingkan enqueued-atau-tidak (delta>0),
anti-vakum dipertahankan; byte queue sendiri memang
tidak pernah dibandingkan (batas jujur).

## 4. Ekstra txd_40 ConvertingTexturesScreen

failures=22, checks=534 (TERAMATI): ±10 check/iter di
luar residu cam. Frame men-sync kamera (BeginUpdate ->
_rwFrameSyncDirty -> CameraSync) dari LTM frame yang
tidak pernah diinisialisasi fixture (RwFrameCreate
meninggalkan ltm sebagai freelist garbage, TERAMATI
RwFrame.h), jadi head frame/cam/world membandingkan
residu. Fix khusus entry ini di seedConverting: pin
identity modelling+ltm pada fx.frame/child dan frame
kamera/light, viewMatrix identity, frustumPlanes
window nol, renderFrame=0; sync lalu menghitung dari
input identik di kedua sisi. Check ekstra persisnya
yang mana BELUM TERBUKTI tanpa rerun (jsonl hanya
firstFail); risiko sisa: log stub frame (urutan/argumen
orig vs rev) dan head lain yang ditulis frame.

## 5. File diubah + compile-check

- `device-test/native/tests/test_wave15_rw.cpp`
  (maskHead cam, pin lights di seedRenderState,
  PipelinesCreate ulang khusus AllInOne, identity
  frame di seedConverting, probe queue nonzero)
- File ini.
- Source rev dan test_wave15_hud.cpp tidak diubah;
  file bersama tidak disentuh.

Compile-check TERAMATI bersih: host
`g++ -std=c++17 -fsyntax-only` dan NDK
`aarch64-linux-android26-clang++ -std=c++17 -fPIC
-O2 -fsyntax-only` untuk TU wave15_rw.

## 6. Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus). Harapan: 503 pass
bila audit di atas lengkap; risiko sisa BELUM TERBUKTI:
titik fault matfx_42 persis, check ekstra txd_40 di
luar frame/cam (log stub), dan probe queue sebagai
penyebab ekstra world render. Verified hanya naik
dari pass A/B perangkat; tidak ada angka kenaikan
diklaim dari host.
