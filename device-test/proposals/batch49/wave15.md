# Batch49 WAVE15 — regresi batch48: pad matriks frame, pad44 split, window knownTag

HEAD `ae536c4`, verified 15.230/18.265 pada penugasan.
Host saja: tanpa ADB/run baru, tanpa commit/push, tanpa
klaim kenaikan verified. Label: TERAMATI / INFERENSI /
BELUM TERBUKTI.

Baseline batch48 `wave15` (TERAMATI jsonl): 252 pass /
243 fail / 8 crash dari 503 (batch47: 469/4/30). Fix
batch48 sendiri bekerja: fail matfx bump x4 hilang,
crash world_06..12/21/30/31/38/39, handy_25/27,
skin_34, hanim_20/46, txd_07 berubah jadi fail
frame-saja di bawah. Regresinya satu kluster baru.

## 1. AKAR REGRESI: pad matriks frame + klasifikasi lane (TERAMATI)

~240 fail identik `frame (first diff @88: orig=03
rev=00)` di enam family (multitex/skin/hanim/handy/
txd/world; matfx+uvanim lulus, diag s20 seed-only
lulus semua family). @88 = frame+0x58, lane
modelling.pos.z + pad3 (0x5C). Byte 03 adalah byte
rendah tag heap 0xB003: residu freelist di pad3 sisi
orig jatuh di rentang high-word heapLike
(0x60..0x7F), jadi normBytes meng-collapse lane itu
ke tag heap, sedangkan lane rev (pad3 di luar
rentang) dibandingkan raw. pos.z sendiri 0 di kedua
sisi.

RwFrameCreate/_rwFrameInit asli tidak pernah menulis
pad1/pad2/pad3 matriks (TERAMATI disasm lokal
0x26F968/0x26F9E0: store hanya right/up/at/pos/flags;
pad modelling 0x3C/0x4C/0x5C dan ltm 0x7C/0x8C/0x9C
tidak disentuh), dan MatrixSetIdentity rev juga
membiarkannya. Jadi pad = residu per sisi, bukan
state semantik. Kenapa baru batch48: nilai residu
bergeser mengikuti layout biner/alokasi (preseden
terdokumentasi batch45/46 di maskHead); family
matfx/uvanim riwayat alokasinya menjaga residu di
luar rentang heapLike (INFERENSI dari pola family).

Fix fixture: maskHead("frame") menolkan keenam pad
matriks sebelum klasifikasi lane, pola yang sama
dengan pad mat/cam/world/light/sector batch45/46.
Semua word matriks tertulis tetap eksak. Ini juga
menutup skin_24/33 `frame @60 orig=f2` (pad1
modelling, failures=1).

## 2. AKAR SOURCE: _rpSkinSplitDataDestroy menolkan pad0C (TERAMATI)

skin_28/39 `aux (first diff @71: orig=3f rev=00)`,
failures=4 (aux+frame x2 iter). @71 = byte atas
aux+0x44 (SkinSplitData pad0C di skin+0x44), nilai
orig 0x3F000000 = pola float fixture 0.5f di
seedView common (v+0x40..). Destroy asli
(0x25B8A8) menolkan boneLimit/numMeshes/numRLE +
tiga pointer, tidak menulis pad0C; rev memakai
`skinSplitData = SkinSplitData{}` yang menolkan
pad juga. Create mewarisi lewat destroy inlined.

Fix source `RpSkinSplit.cpp`: nolkan field per
field seperti asli, pad0C dibiarkan (quirk
dipertahankan). Bukti host: unit kecil link
RpSkinSplit.cpp — pad44=3f000000 sesudah destroy
dan sesudah create, counts/pointer split benar,
exit 0.

## 3. AKAR FIXTURE: window knownTag 0x100 menelan heap tetangga (TERAMATI)

- txd_06 GetTxdParent return orig=1310776
  (0x140038 = tag dict2+0x38) rev=590008 (0x900B8 =
  tag dict+0xB8): parent dict hasil enrich adalah
  alokasi freelist tetangga yang jatuh di window
  0x100 dict/dict2, ter-tag interior fixture dengan
  offset berbeda per sisi.
- uvanim_14 RpUVAnimCreate return orig=262368
  (0x400E0 = tag geom+0xE0) rev=45059 (0xB003 heap):
  alokasi anim jatuh di window geom orig saja.

Entry freelist = struct + ekstensi plugin (dict
0x38 TERAMATI dari offset parent), jadi window
0x100 terlalu besar. Fix: window knownTag =
ukuran struct DWARF (mat 0x28, atomic/geom 0xA8,
clump 0x60, frame/child 0xC8, tex 0x68, dict/dict2
0x30, world 0xA8, sector 0xE8; cam 0x100/light 0x80
tetap di bawah/di ukuran snapshot). Lane ke
ekstensi plugin objek fixture sendiri kini kelas
heap di kedua sisi; null-vs-pointer tetap eksak.

## 4. Sisa yang belum terpecahkan (jujur)

- world (35 kasus failures=4) dan txd (31 kasus
  failures=4): satu buffer gagal kedua per iter di
  balik firstFail frame. Identitasnya BELUM
  TERBUKTI dari jsonl (hanya firstFail tercatat);
  sesudah mask frame, rerun akan menampilkannya
  sebagai firstFail baru bila masih ada. Kandidat:
  residu pad/ekstensi head lain (tex 0x68..0x80,
  cam frustum-plane pad) — jangan mask membabi buta
  tanpa bukti offset.
- Crash render matfx_42/43, world_05/34/35: sudah
  crash sejak batch47, gate skip-blend batch48
  belum cukup (sesuai prediksi BELUM TERBUKTI di
  proposal batch48 §4). Titik deref persis BELUM
  TERBUKTI tanpa log perangkat; tidak disentuh
  slice ini.
- txd_26/40/42 crash lama, sama seperti batch47/48.

## 5. File diubah + compile-check

- `device-test/native/tests/test_wave15_rw.cpp`
  (maskHead frame pads, window knownTag)
- `source/game/Renderer/RpSkinSplit.cpp`
  (destroy per-field, pad0C quirk)
- File ini.

Compile-check TERAMATI bersih: host g++
-fsyntax-only dan NDK aarch64-linux-android26-
clang++ -std=c++17 -fPIC -O2 -fsyntax-only untuk
kedua TU; unit host pad44 exit 0. File bersama
(CMakeLists, ledger, PROGRESS, RESULTS) tidak
disentuh.

## 6. Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus). Harapan: kluster
frame @88/@60 hilang (multitex/skin/hanim/handy
kembali pass; skin_28/39, txd_06, uvanim_14 pass),
world/txd mungkin menyisakan satu fail per kasus
yang kini terlihat firstFail-nya, crash tersisa
matfx_42/43 + txd_26/40/42 + world_05/34/35.
Verified hanya naik dari pass A/B perangkat; tidak
ada angka kenaikan diklaim dari host.
