# Batch50 WAVE15 — 8 crash tersisa: render-state/queue, platform txd

HEAD `1e15657`, verified 15.271/18.265 pada penugasan.
Host saja: tanpa ADB/run perangkat, tanpa commit/push,
tanpa klaim kenaikan verified. Label: TERAMATI /
INFERENSI / BELUM TERBUKTI.

Baseline batch49 `wave15` (TERAMATI jsonl): 495 pass /
0 fail / 8 crash dari 503. Crash: matfx_42/43,
txd_26/40/42, world_05/34/35, semua signal 11.
Tidak ada varian veto eksplisit di
`test_wave15_rw.cpp` (TERAMATI grep); satu-satunya
gate adalah skip-blend batch48, yang dipertahankan
dan kini di-arm ulang sesudah seed render-state.
Semua seed baru hanya untuk 8 entry crash; mask/
snapshot global tidak diubah kecuali log slot 32
(§5). 495 pass tidak disentuh jalurnya (INFERENSI
dari scoping per-simbol; bukti = rerun).

## 1. Kluster render matfx_42/43 + world_05/34/35

Akar (TERAMATI source): fixture tidak pernah
menginisialisasi OpenGL render state.
`RenderState` file-static (RwRenderState.cpp) masih
nol, jadi `texRaster` array null dan
`SetTextureRaster` pertama membaca
`texRaster[activeTexUnit]` = deref null — bahkan
untuk `SetTextureRaster(nullptr)` (matfx_43 flags
tidak textured, world render CB flags 0x10).
`renderQueue` global juga null, jadi setiap
`QueueCommand` (blend/zwrite bump, buffer-create
instance world lewat SharedGPUResource) menulis
lewat pointer null. Gate DrawStored batch48 sendiri
benar (TERAMATI dynsym + disasm DrawStored: return
bila skipBlendRender && emu_InternalBlendEnabled),
crash-nya sebelum DrawStored. Titik fault persis
per entry BELUM TERBUKTI tanpa logcat; urutan
deref di atas TERAMATI dari source rev.

Fix fixture `seedRenderState` (hanya 5 entry ini +
txd_40): antrean producer fabrikasi pola wave18
(0x430, multiThread=1 agar commit tidak Process,
useMutex=0, stream 0x10000 agar Flush tidak jalan,
curQueueingCommand=-1) dipasang ke global
`renderQueue` per sisi; `dgGGlobals.curCamera/
memFuncs` diisi (malloc/free/realloc/calloc host);
`_rwOpenGLSetInitialRenderState()` asli dipanggil
per sisi; raster aux di `fx.aux+0x3000` (di luar
snapshot aux 0x2000) dengan `RasterExtOffset=0x80`
dan ekstensi berisi RQTexture asli
(`RQTexture::Create` TF_RGBA_8888 4x4 hasMips=0,
jadi jalur TEXTUREFILTER return sesudah baca
hasMips; Select/SetWrap virtual asli mengantre).
`fx.tex/tex2` diarahkan ke raster aux itu
(cFormat=5 has-alpha). Gate skip-blend di-arm
terakhir. Anti-vakum: probe snapshot = byte yang
di-enqueue entry sendiri (stream length sesudah
seed dikurangkan), dibandingkan orig/rev.
matfx_43 kinds `aTI` -> `aT4`: flags rotating tidak
pernah memasang bit textured 0x84, jadi
SetBaseRaster selalu jalur null; flags=4 membuat
dispatch raster/filter nyata.

Batas jujur: antrean adalah sink producer
(multiThread, tidak pernah di-Process), DrawStored
tetap ter-gate skip-blend — yang A/B diuji adalah
dispatch material/instance/render-state + enqueue,
bukan gambar GL. Itu sama seperti batas batch48,
kini tanpa crash sebelum gate.

## 2. txd_26 ReadVideoCardCapsFile

Akar (INFERENSI kuat dari disasm+source, belum ada
logcat): OpenFile("DATA\\CAPS.DAT","rb") ->
OS_FileOpen -> NvFOpen(BasePath, "DATA/CAPS.DAT",
false, true) masuk cabang asset
(`!ReadApkAsZip && a4 && !a3`) dan memanggil
`AAssetManager_open(s_manager=nullptr, ...)` —
platform/JNI tidak pernah diinisialisasi fixture.

Fix seed khusus entry: `ReadApkAsZip=1` per sisi
(rev lewat nama anon-namespace; orig static lokal
di 0x8B8280 TERAMATI symtab/source, dijangkau dari
alamat ledger entry 0x6F84E4 dengan cek
page-alignment, fail-closed tanpa tulis bila base
tidak cocok). Cabang asset dilewati, fopen file
yang tidak ada gagal, ZIPFile::FindFromStorage
miss di daftar storage kosong, OpenFile return 0,
empat out tetap 0xFFFFFFFF dan dibandingkan di
snapshot `fx.out`. Jalur file-ada tidak teruji
(batas jujur).

## 3. txd_40 ConvertingTexturesScreen

Akar (INFERENSI kuat): frame penuh
DoRWStuffStartOfFrame -> RenderSplash -> DrawRect
-> CFont -> DoRWStuffEndOfFrame berjalan melawan
Scene/RsGlobal/splash yang tidak pernah di-seed;
`Scene.camera` null, jadi
RsCameraBeginUpdate -> RwCameraBeginUpdate
deref `camera->beginUpdate`. Di belakangnya:
CameraSize membaca RwVideoMode lewat fpSystem yang
selalu gagal (mode stack tak terinisialisasi),
frameBuffer/zBuffer kamera null, splash slot
kosong memicu LoadSplashes.

Fix seed khusus entry (`seedConverting` sesudah
seedRenderState): Scene.world/camera = fixture,
frame/z raster aux 640x448 di aux+0x3800/0x3900,
RsGlobal 640x448 quit=0, m_currDisplayedSplash=1
+ m_aSplashes[1].mpTexture=fx.tex (nama "test",
sscanf mobilesc gagal aman) + m_bReadyToDelete=0,
fpSystem khusus entry (`txdSysStub`: request 10 ->
mode 0, request 6 -> 640x448x32 flags=0, log sama
seperti sysStub). Draw mendarat di recording stub
(fpRenderStateSet/fpIm2DRenderPrimitive/device
slot kamera), CText::Get("test") return
GxtErrorString nol sehingga PrintString return
awal dan RenderFontBuffer kosong. Log stub
dibandingkan penuh; probe queue delta kemungkinan
0 di entry ini (frame tidak mengantre), anti-vakum
utama adalah log + snapshot kamera.

## 4. txd_42 DealWithTxdWriteError

Akar (TERAMATI source): quit awal 0, body loop
ConvertingTexturesScreen + CPad::UpdatePads sampai
escape/quit; state pad/platform tidak ada.
Fix seed khusus entry: RsGlobal.quit=1, body ambil
jalur quit asli (quit=0, LoadingScreen(nullptr..)
no-op selama m_bActive=0, quit=1, return). Probe
membaca quit kembali, harus berakhir 1 di kedua
sisi. Batas jujur: loop converting/pad/escape
tidak teruji di entry ini; converting teruji di
txd_40, pad tidak teruji sama sekali.

## 5. Log slot 32

`dArg` kini dinolkan juga untuk id 32
(fpIm2DRenderPrimitive eng+0x50, 3-arg:
primType/vertices/count), pola batch47 untuk slot
30/31. DrawRect txd_40 mengekspos residu register
d yang sama. Argumen semantik a/b/c tetap eksak.
Entry pass yang memanggil slot 32 (bila ada) hanya
kehilangan perbandingan residu non-argumen.

## 6. File diubah + compile-check

- `device-test/native/tests/test_wave15_rw.cpp`
  (txdSysStub, seedRenderState, seedConverting,
  seed txd_26/42, probe queue/quit, log slot 32,
  matfx_43 kinds aT4)
- File ini.
- Source rev tidak diubah: akar semua di fixture.

Compile-check TERAMATI bersih: host
`g++ -std=c++17 -fsyntax-only` dan NDK
`aarch64-linux-android26-clang++ -std=c++17 -fPIC
-O2 -fsyntax-only` untuk TU wave15_rw. File bersama
dan test_wave15_hud.cpp tidak disentuh.

## 7. Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus). Harapan: 8 crash
tertutup (503 pass) bila audit callee lengkap;
risiko sisa BELUM TERBUKTI: callee emu/instance di
luar audit (ArrayState/SharedGPUResource antrean,
lighting CB), log txd_40 (urutan stub orig vs rev),
dan alamat static orig txd_26 di build terkunci.
Verified hanya naik dari pass A/B perangkat; tidak
ada angka kenaikan diklaim dari host.
