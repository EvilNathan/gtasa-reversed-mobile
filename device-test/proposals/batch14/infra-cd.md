# Desain infra bucket C parsial (1.363) + D tidak-bisa (374) — batch14

HEAD 16b9313, host saja (ADB mati). Basis angka: `AUDIT-SISA.md`
(verified 12.636/18.265, C 1.363, D 374, total C+D 1.737) +
`GLOBAL-CTOR.md` + `ZL-ALIAS.md` + kode framework/loader/tools saat
ini. Dokumen desain saja: tidak ada source/file bersama diubah,
tidak ada commit, tidak ada run perangkat. Semua angka "terbuka"
di bawah adalah **INFERENSI** dari konsentrasi subsistem audit,
bukan klasifikasi per-baris; hanya angka pola (global-ctor,
array-dtor, nama duplikat, Java_) yang TERAMATI persis.

## Ringkasan

| Infra | Terbuka (est.) | Usaha | Risiko verified > bukti | Status infra |
|---|---:|---|---|---|
| pairAt nama duplikat + klaim qualified | ≤45 (jpeg 6 + array_dtor 39) | sangat kecil | rendah bila pemetaan badan terbukti | **sudah mendarat host-side**, tinggal run |
| Kebijakan global-ctor/array-dtor | 70–100 realistis, plafon 185 | kecil–sedang (per-ctor) | tinggi bila smoke/smoke+diff saja | wave26 subset murni 8 klaim, belum run |
| Pembekuan waktu + rand deterministik | 50–150 | kecil–sedang | rendah–sedang | GOT-patch wave26 bisa dipakai ulang |
| JNIEnv hidup + Java stub | 30–90 | sedang | sedang | loader sudah entry JNI; belum ada stub Java |
| GL recording stub | 150–350 | besar | **tinggi** | belum ada; kedua sisi kini link libGLESv2 asli tanpa konteks |

Total kelimanya ±345–735 dari 1.737 C+D. Sisanya tetap tertutup:
cache/IMG/AAsset asli (di luar daftar tugas ini, disebut audit
untuk World/Streaming C 101 + OSWrapper), state-hidup/interior,
D0 trap (C 25 + D 75), fragmen `e843419@` 27 (tanpa simbol asli —
tidak ada infra yang membukanya), ctor alloc/thread/rand.

Prinsip anti-gelembung yang berlaku untuk semua infra di bawah:
case hanya boleh mengklaim bila **seluruh** efek teramati fungsi
dibandingkan (return + memori ditulis + urutan panggilan keluar
yang direkam), dan setiap pengganti lingkungan (stub GL, Java
stub, jam beku, perekam atexit) dinyatakan di notes klaim.
Lulus di lingkungan pengganti membuktikan kesetaraan orig↔rev
*diberi lingkungan itu*, bukan kesetaraan di game hidup; itu sah
sebagai A/B asal kedua sisi menerima lingkungan identik dan
lingkungannya tidak menelan perbedaan (lihat risiko per infra).

---

## 1. pairAt nama duplikat — infra selesai, tinggal run + audit pemetaan

TERAMATI di HEAD ini (lebih maju dari AUDIT-SISA/GLOBAL-CTOR yang
menulis "raise manual"):

- `Ctx::pairAt(addr, revName)` ada di `framework.h`;
  `OrigSymAt` fail-closed hanya menerima alamat baris ledger.
- Klaim address-qualified `"mangled@0xADDR"` diterima
  `gen_includes.py` (klaim bare nama duplikat ditolak) dan
  `apply_verified.py` hanya menaikkan baris override qualified
  itu. `tools/generate_ledger.py:240` **sudah** membaca kunci
  qualified lebih dulu — docstring apply_verified yang bilang
  "must learn" sudah basi.
- Sudah ada 61 klaim qualified di `native/tests/*.cpp` dan 40
  baris qualified di `ledger/status-overrides.csv` (host-side;
  verified ledger tetap 12.636, jadi belum ada yang naik dari
  run perangkat baru).

Sisa pekerjaan: (a) run perangkat case pairAt yang sudah
terdaftar; (b) audit pemetaan badan rev↔baris ledger per baris
sebelum klaim baru — jpeg 6 sudah ada tabelnya di ZL-ALIAS.md,
array_dtor 39 belum (lihat §2); (c) 4 baris duplikat di bucket F
belum terklasifikasi.

Risiko gelembung: rendah, satu-satunya jalur salah adalah
memasangkan badan rev TU-A dengan alamat orig TU-B (lulus/kalah
jadi tak bermakna, dan lulus kebetulan menaikkan baris salah).
Mitigasi: pemetaan wajib dibuktikan dari DWARF TU + komentar
alamat source + ukuran fungsi, bukan nama; case wajib gagal
bila ukuran badan tak cocok. Usaha: run saja + audit tabel.
**Rekomendasi: kerjakan pertama, bersama run A1.**

## 2. Kebijakan global-ctor / array-dtor — bertingkat, jangan borongan

Angka persis: `_GLOBAL__sub_I_*` 147 (A1 8 wave26, C 95, D 44),
`__cxx_global_array_dtor*` 46 (semua D; 19 bare-ret 4B, 27
menjalankan destruktor array). Plafon gabungan C+D = 185.

Kebijakan yang diusulkan (memperluas GLOBAL-CTOR.md, bukan
menggantinya):

- **Tier 0 — subset murni (sudah ada):** 8 klaim wave26
  (poison dua seed + segment-diff + perekam atexit via GOT
  patch). Syarat naik: run perangkat lulus. Bila GOT patch
  ditolak SELinux/mprotect, tier ini gugur ke parsial — jangan
  klaim dari run tanpa perekam.
- **Tier 1 — colours/skalar/container-nol terpetakan:** 23
  colours-only teridentifikasi (L03 13 + L04 10) + pola
  `InitContainer16`/SArray. Tiap ctor butuh tabel pemetaan
  objek (alamat+ukuran kedua sisi) + normalisasi pointer
  (vtable/arg atexit sebagai offset-dari-base) + bukti disasm
  tanpa baca state mutable. Estimasi tambahan 30–60 di luar
  tier 0. Usaha per ctor kecil tapi tidak bisa diborong:
  alamat objek `_ZL` ganda antar-TU harus dari disasm ctor-nya.
- **Tier 2 — array_dtor bare-ret 19:** panggil kedua sisi via
  pairAt + klaim qualified + segment-diff nol + disasm `ret`
  tunggal = bukti tidak vakum. Infra §1 membuat ini sekarang
  bisa diklaim tanpa raise manual. Syarat: pemetaan badan rev
  per baris terbukti (nama rev tidak seragam:
  `GlobalArrayDtor_*`, asm-label sufiks TU, 14 definisi lokal
  compiler). Ini 19 termurah di bucket D.
- **Tetap tidak-bisa:** 27 array_dtor ber-destruktor (array rev
  belum pernah ter-konstruk karena init di-neuter; destruktor
  rev jalan di atas BSS nol vs orig di atas objek hidup —
  bukan eksperimen sama) kecuali array di-seed ter-konstruk
  identik per TU atau ctor pasangannya verified dan dipakai
  fixture; 44 ctor D (alloc/thread/rand/InitGameVars/container
  hidup). Membuka yang ini butuh perubahan loader (dlopen
  salinan kedua init-di-neuter + snapshot `.data+.bss`
  pra-init) — keputusan koordinator/Farhan, risiko gelembung
  tertinggi, jangan dijanjikan.

Risiko gelembung: **tinggi** bila kebijakan dilonggarkan jadi
"panggil saja tidak crash" — ctor run-kedua di atas state hidup
orig vs run-pertama rev tidak setara, dan atexit tak teramati
membuat klaim vakum. Segment-diff + perekam adalah syarat,
bukan hiasan.

## 3. Pembekuan waktu + rand deterministik — murah, pakai ulang GOT patch

Desain: patch slot GOT kedua DSO (mekanisme wave26:
DT_JMPREL → mprotect → perekam, di fork child, COW) untuk
`clock_gettime`, `gettimeofday`, `time`, `clock`, dan
`rand`/`srand`/`random` bila ter-import. Perekam memberi
**urutan skrip** (bukan konstanta): nilai ke-n dari tabel
deterministik yang maju (mis. +16ms per panggilan, dengan
beberapa skenario: diam, maju normal, lompat besar), dan
menghitung jumlah panggilan per sisi — beda jumlah panggilan
= gagal, bukan disamakan diam-diam. `srand(seed sama)` sebelum
tiap sisi sudah bisa hari ini tanpa infra (libc sama), tapi
state rand global bersama berarti urutan orig menggeser rev
bila tidak di-seed ulang per sisi; perekam GOT menyelesaikan
itu sekaligus.

Juga seed global waktu game (`CTimer`-family) identik kedua
sisi di fixture — itu seeding, bukan infra.

Terbuka est. 50–150: sebagian Core/Math C 223, Audio C 139,
FX C 48 yang blocker-nya waktu/rand saja. INFERENSI kasar —
audit tidak memberi hitungan per-alasan, jadi angka ini
plafon longgar; klasifikasi F/C per-alasan akan mempersempit.

Risiko gelembung: rendah–sedang. Jam konstan menyembunyikan
cabang bergantung-delta (dt=0 terus) → wajib skrip maju +
≥2 skenario. Fungsi yang membaca waktu lewat jalur tak
ter-patch (vDSO langsung, `__vdso_clock_gettime`, baca global
yang diisi thread lain) akan tetap nondeterministik dan harus
gagal/terdeteksi, bukan lulus kebetulan: cek dengan dua run
skrip berbeda, hasil harus berubah sesuai skrip.

Usaha: kecil–sedang; satu modul perekam generik di framework
(setelah run wave26 membuktikan GOT patch di perangkat —
jangan bangun di atas infra belum terbukti).

## 4. JNIEnv hidup + Java stub — kecil tapi membuka kelas yang buntu total

TERAMATI: loader adalah entry JNI (`Java_..._run` menerima
`JNIEnv*`), tapi case jalan di fork child; `JNIEnv*` warisan
fork tidak aman dipakai (thread-local VM, local ref table
milik thread induk). Sisa `Java_…` hanya 4–5 baris, tapi
kelas JNI-bergantung lebih besar: LIB game service C 17 +
D 47, OSWrapper Android C 69, war_media C 41 — sebagian
blocker-nya JNI, sebagian file/cache.

Desain:

1. Loader menyimpan `JavaVM*` (via `env->GetJavaVM`) sebelum
   fork; di child, `AttachCurrentThread` untuk `JNIEnv*`
   segar, `DetachCurrentThread` sebelum `_exit`. BELUM
   TERBUKTI: fork + ART — child mewarisi salinan heap VM;
   attach di child adalah pola yang harus dibuktikan di
   perangkat dengan case diagnostik dulu (attach → NewStringUTF
   → detach), fail-closed bila gagal.
2. Kelas Java stub di APK tes dengan nama persis yang dicari
   native (`com/wardrumstudios/...`, `com/nvidia/devtech/...`):
   method yang dipanggil native direkam (nama+argumen) ke
   buffer yang bisa dibaca adapter, return dari tabel skrip.
   `RegisterNatives` dari orig/rev ditangkap: bandingkan tabel
   (nama, signature) yang didaftarkan kedua sisi — itu sendiri
   bukti A/B untuk fungsi registrasi.
3. Objek `jobject`/`jstring`/`jbyteArray` asli dibuat lewat
   env child, identik untuk kedua sisi (buat ulang per sisi,
   jangan pakai ulang objek yang sudah dimutasi sisi pertama).

Terbuka est. 30–90. Usaha sedang (Java stub + attach +
perekam), sebagian besar di luar native.

Risiko gelembung: sedang. Yang dibuktikan: logika native
terhadap kontrak stub kita, bukan terhadap Java asli game —
sah bila kedua sisi menghadapi stub identik dan seluruh
panggilan JNI direkam/dibandingkan (termasuk exception:
`ExceptionCheck` sesudah tiap panggilan, skenario exception
dari stub). Tidak sah bila stub menelan panggilan tanpa
rekaman atau return skrip menutupi jalur error yang berbeda
di kedua sisi. Notes klaim wajib menyebut "Java stub".

## 5. GL recording stub — potensi terbesar, risiko terbesar, terakhir

Keadaan kini: kedua DSO link `libGLESv2.so`/`libEGL.so` asli
(termasuk daftar provided `gen_stubs.py`), tanpa konteks EGL
di harness → panggilan GL gagal/no-op/crash tak terkendali;
itulah sebab RenderWare C 168 + F 296, FX C 48, Models C 56
sebagian besar parsial.

Desain yang jujur adalah **recording stub**, bukan emulasi
render:

1. Generate tabel entry point dari import GL kedua DSO
   (dynsym `gl*`/`egl*`); patch GOT kedua DSO ke perekam
   (mekanisme §3) atau shim `.so` yang di-dlopen lebih dulu
   dengan `RTLD_GLOBAL` — GOT patch lebih terkendali per
   child dan tidak mengubah resolusi simbol lain.
2. Perekam mencatat urutan (fungsi, argumen skalar, hash isi
   buffer untuk `glBufferData`/`glTexImage2D`/`glUniform*`,
   panjang dari argumen size) dan mengembalikan nilai skrip
   deterministik: handle counter (texture/buffer/program id
   berurutan), `glGet*` dari tabel skrip, status compile/link
   = sukses kecuali skenario gagal yang eksplisit.
3. Normalisasi: handle/pointer dibandingkan sebagai urutan
   alokasi, bukan nilai mentah. Jumlah panggilan beda = gagal.
4. Klaim hanya bila: seluruh panggilan GL terekam (tidak ada
   jalur GL tak ter-patch), efek non-GL (memori/return)
   dibandingkan, dan ≥2 skenario return (sukses + satu gagal
   relevan, mis. compile error) memberi urutan yang sama
   kedua sisi.

Terbuka est. 150–350 dari C (RW/FX/Models/Weapons) + sebagian
F RW 296 sesudah klasifikasi. Usaha besar: ±100+ entry point
dengan signature beragam (perlu generator dari header GLES2 +
tabel argumen buffer), normalisasi, skenario.

Risiko gelembung: **tinggi**, tiga jalur:
(a) stub selalu-sukses membuat kedua sisi mengambil jalur
sukses yang sama walau di game asli satu sisi akan gagal
lebih dulu — dimitigasi skenario gagal, tidak dihilangkan;
(b) fungsi yang membaca balik state GL (`glReadPixels`,
`glGetTexParameter`) diuji terhadap tabel skrip kita, bukan
GPU — bukti hanya sekuat skrip;
(c) urutan panggilan sama ≠ hasil render sama (state yang
tidak lewat argumen, mis. isi tekstur dari file).
Karena itu GL stub membuka klaim "urutan panggilan + efek
CPU setara", dan notes wajib menulis itu; fungsi yang
esensinya hasil GPU tetap parsial/tidak-bisa.
Emulasi GL sungguhan (konteks EGL asli + readback piksel)
adalah alternatif yang lebih kuat tapi jauh lebih berat dan
hasil piksel antar-driver tidak deterministik untuk A/B
bitwise — tidak direkomendasikan sebagai langkah pertama.

Prasyarat: GOT patch terbukti di perangkat (§2 tier 0/§3).
Tanpa itu, shim RTLD_GLOBAL adalah fallback dengan risiko
interposisi simbol lain.

---

## Rekomendasi urutan

1. **Run perangkat yang sudah terdaftar** (A1 + wave26 tier 0 +
   case pairAt qualified): nol kode baru, membuktikan GOT
   patch + pairAt + alias `_ZL` sekaligus. Semua infra di
   bawah bergantung pada bukti ini.
2. **Array_dtor bare-ret 19 + audit pemetaan duplikat** (§1+§2
   tier 2): termurah di D, infra sudah ada.
3. **Global-ctor tier 1** (colours 23 dulu): per-ctor,
   terpetakan, tanpa infra baru di luar wave26.
4. **Pembekuan waktu/rand** (§3): modul perekam GOT generik —
   modul yang sama jadi fondasi §5.
5. **JNIEnv hidup + Java stub** (§4): mulai case diagnostik
   attach-di-fork; bila fork+ART gagal, alternatifnya case
   JNI jalan tanpa fork (isolasi crash hilang — hanya untuk
   grup ini, dinyatakan eksplisit) atau proses anak exec
   ulang, bukan fork.
6. **GL recording stub** (§5): terakhir, sesudah perekam GOT
   terbukti dan klasifikasi F memberi hitungan per-alasan
   yang membenarkan usahanya.

Di luar kelimanya, plafon C+D tetap: cache/IMG asli,
state-hidup, D0 trap, fragmen tanpa simbol, ctor
alloc/thread — jangan dijanjikan naik tanpa keputusan
kebijakan terpisah.
