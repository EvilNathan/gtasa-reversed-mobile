# Batch47 WAVE15 — pipeline unlock terbalik, log arity, stride anim, 2 bug source

HEAD `d24b0ec`, verified 15.039/18.265 pada penugasan.
Host saja: tanpa ADB/run baru, tanpa commit/push, tanpa
klaim kenaikan verified. Label: TERAMATI / INFERENSI /
BELUM TERBUKTI.

Baseline batch46 `wave15` (TERAMATI jsonl): 443 pass /
25 fail / 34 crash / 1 timeout dari 503. Fail non-diag 15,
diag s19 x8 + s21 x2.

Kaveat bukti biner: disassembly lokal memakai
`device-test/build/lib/arm64-v8a/libGTASA.so` SHA-256
`ab39a4ce…`, bukan build terkunci `12527bfd…`; alamat
simbol yang dipakai sama dengan ledger (Unlock 0x27871C,
chase 0x27A540, dst). Rerun perangkat yang menentukan.

## 1. AKAR PIPELINE: polaritas `_rxChaseDependencies` terbalik (TERAMATI)

`P2Dep.cpp` mengembalikan kode error: 0 sukses, nonzero
gagal (P2Dep.h sudah mencatat ini). Tetapi
`P2Define.cpp` mendeklarasikannya `RwBool` dan
`RxLockedPipeUnlock` menguji `if (!_rxChaseDependencies())`
— sukses (0) diperlakukan gagal. Disasm asli Unlock
0x278B88 `bl _rxChaseDependencies`, 0x278B8C `cbnz w0`
ke jalur error. Akibatnya SETIAP unlock rev dengan
numNodes > 0 return nullptr: WorldOpen rev null (diag
s19 x8), diag s21 unlock/create-atomic/create-sector/
worldopen rev gagal (4 fail persis), skin pipeline null
(`rw15_skin_05/23` orig=45059 rev=0), dan INFERENSI
selisih ukuran stream world (`rw15_world_03` 240 vs 220,
`rw15_world_17` streamPos 252 vs 232 — slot pipeline/
rights sector+world rev null) serta sebagian crash
render/instance/getType (pipeline atomic null rev:
`rw15_skin_02`, `rw15_world_05/34/35`, mungkin
`rw15_matfx_42/43`, `rw15_skin_24/33/34`).

Fix `source/game/Renderer/P2Define.cpp`: deklarasi
`uint32` + `if (_rxChaseDependencies(pipeline)) return
nullptr;`. Ini bug reversed nyata terbukti disasm, bukan
pelonggaran oracle.

Risiko rerun: pipeline rev kini benar-benar terbentuk;
kasus render yang tadinya crash di pipeline null bisa
maju lebih jauh dan crash di tempat lain (GL/device
stub) atau membuka fail baru. Itu kemajuan jujur, bukan
regresi yang disembunyikan — baca crash baru per kasus.

## 2. Bug source lain (TERAMATI disasm/.data)

- `RpMTEffectWrite` (`rw15_multitex_37` orig=0
  rev=65536): asli 0x259750 `cbz x20` ke epilogue dengan
  x0=0 — open gagal return nullptr. Rev mengembalikan
  `effect` ("quirk" yang terbalik). Fix
  `source/game/Renderer/MultiTexEffect.cpp`.
- `RwTexDictionaryGtaStreamRead2` (`rw15_txd_30` orig=0
  rev=589824=dict): `numberTextures` asli di .data
  0x88F620 init `-1`, rev static 0. Loop asli: remaining
  -1 nonzero → baca tekstur gagal → FailDict null; rev
  remaining 0 → langsung return dict. Fix
  `source/game/Renderer/TxdLoadFree.cpp`:
  `numberTextures = -1`.

## 3. Log stub: register non-argumen (TERAMATI)

`stubFn` mencatat 4 register, tetapi ABI terbukti lebih
sempit: stdFunc slot 0..28 adalah 3-arg (out,in,n; semua
call site EngineFn di RwRaster/RwImage/RwImRaster),
fpRenderStateSet/Get 30/31 adalah 2-arg (tail-call asli
0x27D668/0x27D6B8 hanya menyetel x0/x1). Register sisanya
residu caller:

- `rw15_handy_22/23` DefinedState/2d firstFail
  orig=16 rev=0 BUKAN log size: hitungan checks
  (234/214) membuktikan log size 16/14 di KEDUA sisi
  (diag s22 juga lulus batch46); yang beda residu c.
- `rw15_matfx_20/29/36/38` bump firstFail orig=0
  rev=17847/39394/3120 (berubah tiap build) = residu d
  panggilan stdFunc selama mask-create.

Fix fixture `test_wave15_rw.cpp`: nolkan c untuk id
30/31, nolkan d untuk id <32 di snapshot log; argumen
semantik tetap dibandingkan eksak. Label cek log kini
`sym:log[i].a|b|c|d` + `sym:logSize` agar fail berikut
teratribusi dari jsonl. Ini bukan masking argumen:
register yang dinolkan bukan argumen fungsi mana pun
pada slot itu (terbukti di atas); im2d id 32..35 tidak
disentuh (arity belum terbukti, kasusnya lulus).

## 4. Fixture anim: stride keyframe salah (TERAMATI)

Seed anim memakai stride 0x20 untuk kedua keluarga;
ukuran nyata hanim 0x30, uvanim 0x28 (stride stream-
write asli 0x256EC8 `add x21,#0x30`, 0x25FD28
`add x21,#0x28`). Frame[1] terbaca di prev-pointer
frame[2], membocorkan byte rendah alamat heap per sisi
ke stream bytes (`rw15_hanim_33` @44 orig=40 rev=60,
`rw15_uvanim_19` @92 orig=60 rev=80). Fix seedView:
kfSize per keluarga untuk info interp/anim size, stride
frame, ukuran/stride interp, hierarchy interp 0x30;
numFrames 2→4 (2 node x 2 waktu, prev loop t0→t1);
customData digeser ke +0x620 (refCount +0x660) agar
tidak tertimpa 4 frame berstride nyata.

Callback stream interpInfo tadinya null (hanya
apply..mulRecip genericCb) sehingga
`RtAnimAnimationStreamGetSize/Write` crash memanggil
info+0x48/+0x40 (`rw15_hanim_08/37`). Seed kini memasang
callback stream asli per sisi/keluarga
(RpHAnim/RpUVAnim KeyFrameStreamRead/Write/GetSize);
apply/blend/interpolate/add/mulRecip tetap genericCb
seperti sebelumnya.

`rw15_uvanim_26` ParamKeyFrameApply aux @44 orig=01
rev=00: aux view0 adalah RwMatrixTag keluaran;
pad1/pad2/pad3 (0x1C/0x2C/0x3C) tidak ditulis —
Rotate asli memcpy hasil stack berpad residu, rev
zero-init. Mask hanya ketiga pad itu untuk entry ini;
right/up/at/pos/flags tetap eksak.

`rw15_handy_00` Get2DEffectAtomic crash: attachPrereqs
handy kini juga `C2dEffect::PluginAttach` (setup
unclaimed, pola skin/hanim) agar offset plugin geometri
rev terisi seperti di game; tanpa itu callback membaca
geometry+0 sebagai blok plugin.

## 5. Yang tidak diubah / sisa crash

- Diag s0–s18 (152 kasus, 0 klaim, semua lulus) adalah
  varian lokalisasi yang tersalip s19/s20/s21/s22, tetapi
  TIDAK dipensiunkan slice ini: nol klaim berarti tidak
  ikut veto, dan lokalisasi seed masih berguna bila fix
  pipeline mengubah perilaku seed. Pensiun = keputusan
  integrator (regen cases.inc) bila waktu rerun jadi isu.
- Crash sisa yang belum teratribusi tuntas (BELUM
  TERBUKTI, jangan longgarkan oracle untuknya): skin
  split create/destroy (`rw15_skin_28/39`, aux split
  data), hanim SetCurrentAnim/MakeDelta timeout/
  HierarchyDestroy aux (`rw15_hanim_20/34/46` — destroy
  membebaskan pointer interior aux), handy convert TS
  (`rw15_handy_25/27`), txd FindCB/video-caps/converting
  screen (`rw15_txd_07/26/40/42`, butuh TextureDatabase/
  font state), world tristrip/optimise/write-rights/tie
  destroy (`rw15_world_06..12/21/30/31/38/39`).
  Sebagian bisa berubah sesudah pipeline hidup; triase
  ulang dari jsonl rerun, bukan dari angka lama.
- Veto wave15: simbol yang lulus di wave15 tetapi
  crash/fail di grup lain berada di luar file slice ini;
  fix pipeline adalah kandidat pengurang veto terbesar
  karena pipeline RW dipakai lintas grup. Tidak ada
  registrasi baru, tidak ada klaim baru, tidak ada
  varian yang dipensiunkan slice ini — jadi tidak ada
  baris registrasi untuk integrator selain regen biasa
  bila diperlukan (tidak ada DT_TEST baru/diubah nama).

## 6. File diubah + compile-check

- `source/game/Renderer/P2Define.cpp` (polaritas chase)
- `source/game/Renderer/MultiTexEffect.cpp` (return null)
- `source/game/Renderer/TxdLoadFree.cpp` (init -1)
- `device-test/native/tests/test_wave15_rw.cpp` (log
  arity+label, stride/callback anim, pad matriks apply,
  attach 2d-effect)
- File ini.

Compile-check TERAMATI bersih: host g++ -fsyntax-only
dan NDK aarch64-linux-android26-clang++ -std=c++17 -fPIC
-O2 -fsyntax-only untuk keempat TU (test dengan
-Idevice-test/native, source dengan -Isource). File
bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md) tidak disentuh; dirty file lain di tree
milik slice paralel.

## 7. Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus; diag s19/s21/s22 adalah
bukti pipeline langsung). Perhatian khusus: s19 x8 +
s21 x2 harus hijau bila akar §1 benar; handy_22/23,
matfx bump x4, multitex_37, txd_30, hanim_33, uvanim_19/26,
skin_05/23, world_03/17 adalah pool fail yang ditarget;
crash render/skin/world bisa berpindah titik crash
sesudah pipeline hidup — catat sebagai crash baru, bukan
regresi pass. Verified hanya naik dari pass A/B
perangkat; tidak ada angka kenaikan diklaim dari host.
