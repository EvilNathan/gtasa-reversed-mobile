# Batch64 RENDERWARE — GOT allocator/format, extent DSO, fault guard, model

HEAD `acce3f9`, bukti batch63 (`~/workspace/gtasa-results/
2026-12-22-batch63/`): `renderware` 7 pass/22 fail/22 crash
(51 case, 17 simbol pass sudah verified, pool fail 79 +
crash 99 = 178 simbol reversed); `rwstuff_vis` 58/58 dan
`rqtexdb` 39/39 tuntas, `rw2` 77/77 — ketiganya tidak
disentuh. Veto renderware batch63 = 0 (tidak ada simbol
pass yang juga diklaim case non-pass di grup mana pun,
dihitung dari semua jsonl batch63), jadi pensiun veto
slice ini 0; tidak ada klaim DT_TEST yang dilepas.

Edit slice ini: adapter `test_batch_renderware.cpp`,
`test_batch2/3/4/5_renderware.cpp`,
`test_batch9_rasterfast.cpp`, source renderware
`source/game/Renderer/RtBmp.cpp` (§5, satu kondisi), dan
file ini. Tanpa file bersama/build APK/perangkat/commit/
samptest. Tidak ada klaim verified; verified hanya dari
pass A/B perangkat rerun batch64.

## 1. Akar GOT lanjutan: allocator/format libc inactive no-op

TERAMATI dari struktur build (relokasi libdtrev di
device-test/build): satu slot GOT bersama untuk
`_Znwm/_ZdlPv/malloc/free/snprintf/strdup` di DSO yang
memuat adapter + source rev. Batch63 memperbaiki
strcpy/memcpy/dll, tetapi recorder
malloc/free/operator-new/delete/snprintf/sscanf/printf/
rand/srand/qsort/strdup/`__cxa_guard_*` jalur inactive
masih return nullptr/0/no-op. Adapter sendiri memakai
jalur itu selama GOT ter-patch: alokasi std::string/
vector di setup/script/logSink (snap hashNorm),
`std::snprintf` di hex32/hashTag/stage, destructor
temporer string. Korelasi batch63: case `_Znwm`
(brw_misc, brw3_emu, brw3_texdb, brw4_graphics_thread)
crash 4/4; `_ZdlPv` crash 3 + fail asing opDelete 1
(brw_emushader); snprintf crash 2 + fail firstFail
kosong 1 (brw3_buildrq, pesan stage/hash snprintf
rusak); malloc/free crash/fail di hampir semua case
yang mendeklarasikannya.

Fix di keenam file adapter:

- `RealLibc`: fungsi asli ditangkap `dlsym` dari
  libc.so/libc++_shared.so di setup sebelum patch
  (fallback RTLD_DEFAULT), dipakai jalur inactive
  malloc/free/opNew/opDelete/vsnprintf/vsscanf/
  vprintf/rand/srand/qsort/guard-acquire/release;
  strdup inactive = realMalloc+realStrcpy.
- Guard di entry semua recorder (338 entry
  `bool active_ = recActive(); RecGuard guard_;`):
  konstruksi argumen log/ptrTag/num/snap di dalam
  recorder tidak lagi tercatat sebagai sink dan tidak
  memakai preset fabrikasi. Helper adapter
  out/num/ptrTag/strTag/floatsTag/hex32/hashNorm/
  hashTag/snap/dumpState memakai FlagGuard yang sama;
  logSink/maybeMutate save/restore flag (mutasi tetap
  di bawah guard, reentransi lewat invokeClaim
  membersihkan flag hanya selama claim bersarang).
- free/opDelete pointer heap asing (temporer adapter)
  = real-free tanpa log, aktif maupun inactive;
  free fabrikasi/global/stack/DSO tetap tercatat.
  Recorder khusus rec_Free/rec_GuardAcquire/
  rec_GuardRelease/rec_AllocPU/rec_RandSink mengganti
  template generik untuk sink-sink itu.
- setjmp inactive tetap return 0 (BELUM TERBUKTI ada
  pemakai adapter; real setjmp lewat function pointer
  tidak aman untuk longjmp sesudah frame recorder
  kembali).

BELUM TERBUKTI berapa crash/fail sembuh; jangan kutip
pool 178 sebagai kenaikan. Secara konstruksi alokasi/
format adapter tidak lagi nullptr/no-op selama patch.

## 2. Extent DSO + tag STACK: akar asing dan snapdiff

TERAMATI: `ptrTag`/`hashNorm` menganggap DSO hanya
`base+0xE00000` (14MB), padahal libGTASA ~50MB dan
libdtrev ~111MB. Pointer fungsi/global/vtable DSO di
luar 14MB ditag `asing` (model absen brw2_sprite
VirtCb, brw2_wrapped px, brw2_p2/brw_renderstate/
brw_baintogl out) dan kata pointer DSO di fabrikasi/
global tidak ternormalisasi di hash snap (log beda
snapdiff=f6 brw2_emu, f0 brw4_plant, f2
brw_texturedb, g0 brw_pipe_init_term). Batch4/5 juga
memakai kode hash DSO `s+1` yang beda antar sisi.

Fix: extent asli per DSO dari PT_LOAD (`dsoExtent` di
setup, fallback lama bila parse gagal), kode hash DSO
konstan, pointer stack claim ditag `STACK` (rentang
dari frame invokeClaim/invokeSignal) dan dinormalisasi
di hash. Want lama `p=asing`/`this=asing` (RwErrorSet,
CRGBACtor) diperbaiki ke `STACK`.

## 3. Fault guard: crash agregat jadi diag per entry

`invokeClaim` keenam file kini memasang handler
SIGSEGV/SIGBUS depth-stack (maks 4, reentransi mutasi
aman): fault claim dicatat `FAULT claim=<idx> sig=<n>
addr=<tag>` di log, entry/script berikutnya tetap
jalan. `script()` wajib fail bila ada baris FAULT,
jadi tidak ada verified dari fault dan case crash
batch63 berubah jadi fail yang menamai entry+signal
pertama, bukan crash tanpa rincian. Breadcrumb
`b64crumb` dipertahankan. Risiko: state sesudah fault
(korupsi heap/global) dapat membuat entry berikutnya
fault lagi atau log berisik; firstFail tetap baris
FAULT/log-beda pertama. Handler hanya terpasang
selama invokeClaim, bukan adapter di luar claim.

Batch5 `invokeSignal` (trap) diperbaiki depth-stack
yang sama: TERAMATI akar crash signal 5
brw5_checkerror batch63 — invokeTrap bersarang dari
mutasi OS_DebugBreak menimpa jmpbuf/`g_trapArmed`
luar, trap RQ_CheckError luar lolos handler. Sekarang
armed/depth/flag save-restore; addr trap luar tidak
ditimpa restore sesudah trap.

## 4. Model hilang batch63 (log kedua sisi sama, want salah)

| case | akar TERAMATI | fix |
|---|---|---|
| brw_im3d | preset retTag hanya indeks 0, callIdx kumulatif membuat CreateRender membaca default F20 | presets() mengisi 16 indeks |
| brw_stalac_pipe | ret tite F1+0x400-16, mite F1+0x100; offset ptrTag desimal | want F1+0x1008 / F1+0x256 |
| brw_baim2d | indices RwImVertexIndex uint16: 65537->1, 65538->2 | want (1,2) / (1,2,3) |
| brw_p2core | defaultRenderState = engine+0x108 | want p=F21+0x264 |
| brw_p2vector | kode _rwerror 0x80000016/18, self ret engine+0x108 | want -2147483626/-2147483624, ret=F21+0x264 |
| brw_lights_basic | preset engineMalloc fail hanya indeks 0, LightsOpen kedua callIdx 1 sukses | retTag[1]=-1 juga |
| brw5_buildshader link-fail | OutputShaderCode memecah per statement | want s="void main(){" + s="void v(){" |
| brw_rq_draw | memcmp/memcpy ukuran konstan di-inline compiler rev, orig PLT (log beda @42) | sink memcmp/memcpy dilepas (sd 8->6), want terkait dilepas |
| brw_lights_global_local | recorder membaca 4 float GL_SPOT_DIRECTION vec3, komponen stack tak terinisialisasi beda | floatsTag 3 untuk pname 4612 |

## 5. Source: RtBMPImageWrite bfSize terbalik

Log beda brw3_image @3: orig StreamWriteInt32 v=78,
rev v=54 (cols=4 rows=2). Disasm orig 0x289E54
TERAMATI: `csel w8, w9, wzr, eq` sesudah
`tst w8,#0x18` — rowBytes = rowBits>>3 hanya bila
(rowBits&0x18)==0. Source rev kondisinya terbalik dan
komentar "selalu 54" salah. Fix satu kondisi di
`source/game/Renderer/RtBmp.cpp` + komentar. Ini
satu-satunya edit source slice ini; simbolnya
RtBMPImageWrite di case brw3_image (3 simbol).

## 6. Urutan rerun batch64

1. **renderware** — menguji §1-§5 sekaligus. Prediksi
   INFERENSI: case model §4 dan asing/snapdiff §2
   berpeluang pass; case crash §1 sebagian sembuh,
   sisanya fail FAULT per entry untuk triase batch65.
2. rwstuff_vis/rqtexdb/rw2 tidak perlu rerun untuk
   slice ini (tuntas batch63), kecuali integrator
   menjalankan semua grup seperti biasa; adapter
   bersama keenam file berubah, jadi regresi grup
   lain yang memakai file yang sama (batch9) perlu
   diperhatikan integrator.

Yang tidak boleh: klaim verified dari dokumen ini;
mengutip pool 178 sebagai kenaikan pasti; mengembalikan
rentang DSO 0xE00000; melepas cek FAULT di script()
(fault akan bisa pass); memensiunkan case dengan #if 0.

## Verifikasi slice ini

Host + arm64: `g++ -std=c++17 -fsyntax-only` dan
`aarch64-linux-android26-clang++ -std=c++17
-fsyntax-only` lolos untuk keenam file adapter +
RtBmp.cpp. Simulasi regex gen_includes: renderware
51, rwstuff_vis 58, rqtexdb 39, rw2 77, batch9 1,
0 nama case duplikat (cases.inc tidak ditulis).
Program host mini membuktikan fault bersarang
(SIGSEGV dalam) + trap luar (SIGTRAP) tertangkap
depth-stack dan handler terpulihkan. Disasm orig
RtBMPImageWrite 0x289DDC dibaca dari lib di
device-test/build (build 21 Des, struktur GOT/alamat
saja). Tanpa perangkat, tanpa commit/push, tanpa edit
file bersama/samptest/lib/aset/docs/TARGET.md.
