# Batch36 — Platform/CoreMath/GamePlatform (lapis sesudah batch35)

HEAD 17e5cb5, verified 14.098/18.265. ADB offline, kerja HOST
saja: audit statis ELF `device-test/build/lib/arm64-v8a/`
(libGTASA.so ab39a4ce + libdtrev.so build batch35 19 Des
08:48 WIB) — dynsym, reloc (tipe+addend), segmen/RELRO,
disasm titik tertentu — dibanding hasil
`~/workspace/gtasa-results/2026-12-19-58cd5be/` +
`.../2026-12-19-batch34/`. Tidak commit/push, tidak sentuh
file bersama/samptest/TARGET.md/test_batch{3,4}_coremath.cpp.
Verified tidak naik dari kerja ini; semua di bawah membuka
lapis berikutnya kecuali dinyatakan divergensi rev.

## Ringkasan temuan → fix

| # | Grup | Temuan (label) | Fix |
|---|---|---|---|
| 1 | batch_coremath 6 crash | file ini TIDAK tersentuh batch35 (TERAMATI git show): tanpa filter reloc, alias global salah panjang (TERAMATI dynsym) | alias 27→nullptr, filter JUMP_SLOT/GLOB_DAT, diag setup |
| 2 | batch2_coremath (misc dll) 8 crash | sesudah RO-restore+filter batch35, sink CDecisionMakerC2 tanpa slot GOT rev memblokir setup semua case (TERAMATI reloc audit: orig JUMP_SLOT 1, rev 0) | exclude simetris sink itu + diag setup |
| 3 | batch5_coremath 6 crash | audit bersih: 670 global hanya RsGlobal ABS64 (sudah terfilter) + keep RO (sudah skip); 16 sink tanpa slot rev tidak masuk subset sinkIds case mana pun (TERAMATI) | diag setup saja |
| 4 | batch_platform 31 crash | audit bersih sesudah batch35: 46 sink slot kedua sisi, global RO sudah keep | diag setup+seedAll+restore |
| 5 | batch2/3_gameplatform 85 fail | lapis berikutnya sesudah SRA split: 2 global RO (ms_fMinAvoidSpeed .rodata, _ZTV25CEventAcquaintancePedHate RELRO, kedua DSO) ikut save/restore GlobSave → crash restore pertama (TERAMATI dynsym/segmen; belum terjangkau karena setup berhenti di resolusi) | flag `keep` skip save/restore, pola cluster B |
| 6 | batch4_gameplatform 2 fail | l05: nama rev PedGroup 25→24 salah panjang (TERAMATI dynsym). l03: divergensi rev NYATA offset audio garage (TERAMATI disasm, di bawah). Sink TaskComplexD2 ABS64 vtable ikut ter-patch (TERAMATI reloc) | nama 24, fix source rev + want/hook/snap adapter, filter reloc |
| 7 | wave35 billing_submit_update crash (+4 crash lain) | storage rev kini plain saja: salinan mangled slot/thiz/window/price/billingMutex hilang di libdtrev (TERAMATI dynsym+reloc GLOB_DAT plain) → setup semua case wave35 akan fail bersih sebelum badan apa pun | mangled opsional seed-bila-ada, thiz L41_/L42_ plain, currentLoops plain, diag billing setup/submit orig/submit rev |
| 8 | wave36 gamepad/nvutil 7 fail | kbVisibleRev mangled hilang, plain rev_L41_KeyboardWasVisible ada (TERAMATI) → setup fail sesudah fix EGL batch35 | plain didahulukan |
| 9 | wave34 gs_* 10 fail | audit bersih sesudah fix per-sisi batch35: 31 slot + service/class/ctor + achievements/queries/mutex rev_ semua ada, anchor TheCamera 0xBBA8D0 persis (TERAMATI) | diag setup + ensure orig/rev terpisah |

## Detail

### 1. batch_coremath — alias + filter (fixture)

- `ms_numAnimAssocDefinitions`: adapter alias
  `_ZN12CAnimManager27ms_numAnimAssocDefinitionsE` tidak ada
  di DSO mana pun; storage rev sebenarnya
  `rev__ZN12CAnimManager26ms_numAnimAssocDefinitionsE`
  (dynsym, 4 B) + reloc GLOB_DAT rev_. Alias lama membuat
  `shared=true` lalu validasi slot rev_ gagal — setup
  seharusnya fail bersih, bukan crash; titik crash run lama
  (build 58cd5be; grup ini tidak ada di rerun batch34)
  BELUM TERBUKTI. Alias dihapus.
- findGotSlots tanpa filter tipe reloc (satu-satunya file
  coremath yang belum dapat cluster C batch35): filter
  JUMP_SLOT+GLOB_DAT ditambah. 20 global semua RW
  (alamat > RELRO end orig, rev .data/.bss), tidak ada
  entri keep/RO — restore aman apa adanya (TERAMATI).
- 86 sink: 84 slot JUMP/GLOB kedua sisi; 2 alias kedua
  GetAudioPedType/GetVoice (24...) salah panjang tetapi
  alias pertama (23...) berslot, jadi bukan pemblokir.
- Diag `batch_coremath_diag_setup` (0 klaim): setupCase
  misc penuh + resetScript + restoreGlobals + destruktor
  PatchSet, checkpoint per tahap.

### 2. batch2_coremath — sink tanpa slot rev (fixture)

145 sink diaudit: hanya `_ZN14CDecisionMakerC2Ev` orig
JUMP_SLOT 1 / rev 0 (direct/inline di libdtrev; fungsi rev
ada 876 B). setupCase mewajibkan found>=1 kedua sisi untuk
semua sink non-exclude, jadi sesudah fix RO batch35 semua
8 case akan fail di `slot sink ... rev=0` sebelum script.
Tidak ada want script menyebut sink ini (TERAMATI grep).
Fix: exclude simetris di setupCase — kedua sisi menjalankan
badan ctor asli (orig PLT, rev direct), bukan perekam satu
sisi; isi ctor tidak diklaim. Risiko dinyatakan: badan
asli jalan di fabrikasi kedua sisi, state dibandingkan
apa adanya. Diag `batch2_coremath_diag_setup` ditambah.
Global batch2: audit ulang bersih (RsGlobal ABS64 terfilter,
keep RO skip, ukuran ScanSectorList sudah 592).

### 3–4. batch5_coremath + batch_platform — audit bersih, diag

batch5: 623 sink, 16 tanpa slot rev (CAudioEngine
SetEffectsFader, CStreamingInfo x3, GetCameraStickModifier
x2, cHandlingDataMgr x2, CVehicleModelInfo x4, CPad x2,
CPed CanWeRunAndFire, CZoneDef FindCenter) — tidak satu pun
masuk subset sinkIds 6 case (TERAMATI pemetaan indeks).
Global bersih seperti tabel. Sisa crash batch5 (entity,
fileplugin, maininit, render2d, pump, frontend) BELUM
TERBUKTI titiknya; diag `batch5_coremath_diag_setup`
(subset entity) membelah setup vs script.
Platform: diag `bp_diag_setup` = setup klaim HID Amazon +
SavedGlobals save + seedAll kedua sisi + restore, tanpa
invoke. Prediksi cluster B: diag lulus sesudah fix
batch35; bila 31 case tetap crash dan diag lulus, titiknya
badan klaim/script per case (HID D0 dulu).

### 5. gameplatform — RO restore lapis berikutnya (fixture)

96 global kedua file diaudit (identik): semua revName
resolve (atau revOptional), ukuran <= simbol rev, slot GOT
valid sesudah filter (ABS64 RsGlobal + 4 MI_* terfilter).
Dua entri RO kedua DSO belum keep:
`_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE`
(orig 0x75D75C .rodata, rev .rodata) dan
`_ZTV25CEventAcquaintancePedHate` (orig 0x82B758 RELRO,
rev .data.rel.ro). GlobSave save/restore semua glob dan
restore dipanggil sebelum tiap script per sisi — crash
deterministik di restore pertama begitu setup lolos.
Tidak ada seed yang menulis kedua glob itu (TERAMATI grep:
hanya entri tabel + tagOf). Fix flag `keep` di GlobDef,
skip save/restore; entri tetap di tabel untuk tagOf/validasi
slot. Ini pola cluster B yang sama, bukan mprotect.

### 6. batch4_gameplatform — nama + divergensi rev garage

- l05 firstFail persis nama rev hilang:
  `rev__ZN13gtasa_lib_l0525GlobalArrayDtor_PedGroupEv`;
  dynsym `...l0524GlobalArrayDtor_PedGroupEv`
  (GlobalArrayDtor_PedGroup = 24). Diperbaiki; semua nama
  rev_ lain di file resolve, 8 sink slot kedua sisi.
- l03 log beda @20: CAESoundD1 orig aGarages+12056 vs rev
  +11972 (Δ84). Disasm orig gdtor 0x2333EC: arg awal
  base+0x2F18=12056, vptr disimpan [arg-0x10], stride
  0xF4, 50 iterasi → audio subobject elem+0x54, sound
  elem+0x64. Rev (L03GlobalCtors GlobalArrayDtor_Garages)
  menulis vptr elem+0 dan sound elem+0x10 — divergensi
  rev TERAMATI, konsisten Init garage yang sudah +0x54
  (CAEDoorAudioEntity). Fix source rev ke +0x54/+0x64
  (satu-satunya perubahan source gelombang ini, bukti
  disassembly) + adapter want 12056/100, mutasi 11812,
  hook timpa vptr 48*0xF4+0x54, snap vptr +0x54.
- findGotSlots ditambah filter reloc: sink
  CTaskComplexD2 punya ABS64 4 orig / 3 rev (entri
  vtable) yang sebelumnya ikut ter-patch ke perekam;
  semua glob/sink file ini tetap found>=1 sesudah filter
  (TERAMATI reloc audit). Vtable glob saveRestore=false
  sudah benar.

### 7. wave35 — storage rev plain (fixture) + diag billing

libdtrev sekarang: rev_windowSize, rev_currentLoops,
rev_priceBuffer, rev_billingMutex, rev_items, rev_numItems
plain dengan GLOB_DAT; salinan mangled
(rev__Z10windowSize dst) dan slot mangled
(rev__Z8s_addSku dst, 13 nama) serta thiz mangled
(rev__Z22L41/L42_s_event_globalThiz) hilang; thiz plain
rev_L41_s_event_globalThiz/rev_L42_... ada. Adapter
mewajibkan mangled di seedSlot + setup global + billingMutex
→ semua case wave35 (termasuk 4 yang pass di batch34) akan
fail setup bersih di rerun berikutnya, menutupi crash
billing/service/movie_play. Fix: plain wajib, mangled
opsional seed-bila-ada (pola wave36 seedSlot), window[2]/
priceMangled jatuh ke plain rev, currentLoops plain
didahulukan, thiz L41_/L42_ plain.
Crash billing_submit_update sendiri BELUM TERBUKTI
titiknya; diag 0 klaim: `w35_diag_billing_setup`,
`w35_diag_billing_submit_orig`, `w35_diag_billing_submit_rev`
(submit ids3 saja, checkpoint sebelum/sesudah, probe items).

### 8–9. wave36 + wave34

wave36: sesudah fix EGL/thiz/seedGlobal batch35, pemblokir
berikutnya kbVisibleRev mangled (hilang) vs plain
rev_L41_KeyboardWasVisible (ada, GLOB_DAT). Diperbaiki
plain-dulu. Slot/global lain: plain rev_ semua ada,
mangled opsional sudah ditangani seedSlot/seedGlobal.
wave34: tidak ada perubahan fixture; audit membuktikan
fix batch35 lengkap secara statis. Diag `w34_diag_setup`,
`w34_diag_ensure_orig`, `w34_diag_ensure_rev` (startNull,
checkpoint + service terisi) membelah void_noargs (checks
27/fail 26 di batch34), numeric, multiplayer: diag ensure
rev lulus + case tetap fail = jalur LIB/War forward
sesudah ensure; ensure rev gagal = storage/seed masih salah.

## Kompilasi cek

NDK aarch64-linux-android26-clang++ -std=c++17 -O1 -c,
11/11 file berubah lulus tanpa error:
test_batch_platform, test_batch_coremath,
test_batch2_coremath, test_batch5_coremath,
test_batch2_gameplatform, test_batch3_gameplatform,
test_batch4_gameplatform, test_wave34, test_wave35,
test_wave36, source/library/global_ctors/L03GlobalCtors.cpp.
APK tidak dibangun (integrator; cases.inc/ledger.inc regen
untuk 10 case diag baru: bp_diag_setup,
batch_coremath_diag_setup, batch2_coremath_diag_setup,
batch5_coremath_diag_setup, w34_diag_setup,
w34_diag_ensure_orig, w34_diag_ensure_rev,
w35_diag_billing_setup, w35_diag_billing_submit_orig,
w35_diag_billing_submit_rev — 10 case, semua 0 klaim).

## Urutan rerun yang diusulkan

1. Diag dulu dalam grup yang sama (platform, coremath,
   batch2/5_coremath, wave34, wave35): hasil diag
   melokalisasi sisa crash/fail per tahap.
2. batch4_gdtor_l03/l05: prediksi lulus penuh bila tidak
   ada lapis lain (l03 sesudah fix offset rev).
3. gameplatform: setup kini diprediksi lolos; crash
   berikutnya (bila ada) di script/sink, bukan restore.
4. wave35/36: setup diprediksi lolos; crash billing/
   service/movie_play kembali terlihat apa adanya.
