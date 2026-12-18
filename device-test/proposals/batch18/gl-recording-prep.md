# GL recording stub — inventarisasi entry point + desain perekam (batch18)

HEAD `39de363`, host saja (ADB mati). **Tidak ada case
didaftarkan, tidak ada perangkat disentuh, tidak ada commit.**
Basis: `proposals/batch14/infra-cd.md` §5 (GL recording stub,
terbuka est. 150–350 dari bucket C + sebagian F RW — **INFERENSI**
kasar audit, bukan hitungan per-alasan). Artefak batch ini:

- `gl_recorder_gen.py` — tabel klasifikasi 77 entry point +
  generator perekam; `--check-orig/--check-rev` memverifikasi
  tabel terhadap daftar import dynsym, `--emit-cpp` menulis
  draft perekam, `--md-table` mencetak tabel di bawah.
- `gl-recorder-draft.cpp` — hasil generate (886 baris), perekam
  `rec_*` untuk 74 slot GOT + 3 dinamis. Syntax-check host
  `g++ -std=c++17 -fsyntax-only -Wall -Wextra` bersih;
  smoke-test host (Gen/Bind/TexImage/Delete/eglGetProcAddress,
  flag UNREG+deleted-use+unknown-proc) lulus. **Belum pernah
  jalan di perangkat; installer GOT tidak digenerate di draft
  ini** (pakai pola GotPatch wave26/37 / GotSet batch17).

## Inventarisasi (TERAMATI di host, 2026-12-19)

Perintah: `llvm-nm -D -u` (NDK 26.2.11394342) pada
`samptest/.../arm64-v8a/libGTASA.so` (sha256 `ab39a4ce…`,
identik dengan salinan `device-test/build/lib/arm64-v8a/`) dan
`device-test/build/lib/arm64-v8a/libdtrev.so` (sha256
`cf6961ec…`, build 18 Des). Hasil:

- **74 import `gl*`/`egl*` di tiap DSO, daftarnya IDENTIK
  persis** (`diff` kosong): 71 `gl*` + 3 `egl*`
  (`eglGetDisplay`, `eglGetProcAddress`, `eglQueryString`).
  Generator memverifikasi tabelnya terhadap kedua daftar
  (`--check-*` OK; uji negatif membuang satu nama → exit 1).
- `readelf -rW`: tepat **74 relokasi GOT** `gl*`/`egl*` per
  DSO — tiap entry point punya slot sendiri di kedua sisi,
  jadi patch GOT per-DSO menutup seluruh permukaan statis.
- `DT_NEEDED`: orig link `libEGL.so`+`libGLESv2.so`; **rev
  TIDAK** — import GL rev ter-resolve transitif lewat
  `libGTASA.so`. Konsekuensi: tanpa patch, panggilan GL rev
  dan orig jatuh ke driver yang sama tanpa konteks EGL
  (keadaan §5); dengan patch GOT kedua DSO, tidak ada jalur
  GL statis yang lolos. Shim `RTLD_GLOBAL` tidak diperlukan.
- Tidak ada definisi `gl*`/`egl*` ter-eksport di kedua DSO
  (satu-satunya cocok pola adalah `globalVM`), jadi tidak ada
  interposisi internal yang harus diperhitungkan.
- **3 entry point dinamis** tanpa slot GOT, hanya lewat
  `eglGetProcAddress`: `glAlphaFuncQCOM` (source rev
  `RQES2StateFree.cpp`, cache static, nullptr ditoleransi di
  cabang Never) dan `eglGetSystemTimeNV` +
  `eglGetSystemTimeFrequencyNV` (`L29NvFileLog.cpp`). String
  ketiganya ada di kedua DSO. String `gl*` lain di binary
  (`glMatrix`, `glVendor`, …) adalah potongan identifier,
  bukan nama fungsi. **Total permukaan perekam: 77.**
- Ke-74 prototipe ada di header NDK `GLES2/gl2.h`/`EGL/egl.h`
  (dicek `grep -w`); signature tabel generator mengikuti
  header itu, tipe ditulis ulang lokal agar draft bisa
  syntax-check tanpa header GLES.
- Preseden yang sudah jalan: 173 file `native/tests/*.cpp`
  memuat salinan `struct GotPatch`, dan ke-74 nama sudah
  pernah disebut di adapter lama (wave42 dst. merekam subset
  19 sink dengan id mulai `0x1000`, pola byte ReadPixels,
  preset nullptr `eglGetProcAddress`). Jadi nilai batch ini
  bukan perekaman pertama, melainkan **unifikasi +
  jaminan kelengkapan**: satu tabel terverifikasi dynsym,
  patch 148 slot fail-closed, normalisasi/flag seragam —
  menggantikan perekam ad-hoc per-wave untuk case baru;
  adapter lama tidak disentuh.

## Klasifikasi per pola argumen

Kategori = pola argumen utama; tumpang tindih (mis.
`glBindAttribLocation` handle+string, `glGetUniformLocation`
string+query) dicatat di kolom catatan. Hitungan 74 slot GOT:
SKALAR=24, HANDLE_IN=12, BUFFER_IN=10, QUERY=8, HANDLE_OUT=6,
HANDLE_DELARR=4, BUFFER_OUT=3, EGL=3, PTR_OFF=2, STRING_IN=2.
Dinamis +3 (SKALAR 1, QUERY 2).

| Entry point | Kategori | Return | Catatan normalisasi/skrip |
|---|---|---|---|
| `eglGetDisplay` | EGL | `void*` | return token display palsu tetap |
| `eglGetProcAddress` | EGL | `void*` | string masuk; return perekam dinamis/nullptr skrip |
| `eglQueryString` | EGL | `const char*` | query string skrip per name |
| `glActiveTexture` | SKALAR | `void` | — |
| `glBlendFunc` | SKALAR | `void` | — |
| `glBlendFuncSeparate` | SKALAR | `void` | — |
| `glClear` | SKALAR | `void` | — |
| `glClearColor` | SKALAR | `void` | — |
| `glClearDepthf` | SKALAR | `void` | — |
| `glClearStencil` | SKALAR | `void` | — |
| `glCullFace` | SKALAR | `void` | — |
| `glDepthFunc` | SKALAR | `void` | — |
| `glDepthMask` | SKALAR | `void` | — |
| `glDisable` | SKALAR | `void` | — |
| `glDisableVertexAttribArray` | SKALAR | `void` | — |
| `glDrawArrays` | SKALAR | `void` | — |
| `glEnable` | SKALAR | `void` | — |
| `glEnableVertexAttribArray` | SKALAR | `void` | — |
| `glFrontFace` | SKALAR | `void` | — |
| `glHint` | SKALAR | `void` | — |
| `glPolygonOffset` | SKALAR | `void` | — |
| `glRenderbufferStorage` | SKALAR | `void` | — |
| `glScissor` | SKALAR | `void` | — |
| `glTexParameterf` | SKALAR | `void` | — |
| `glTexParameteri` | SKALAR | `void` | — |
| `glUniform1i` | SKALAR | `void` | — |
| `glViewport` | SKALAR | `void` | — |
| `glAttachShader` | HANDLE_IN | `void` | — |
| `glBindBuffer` | HANDLE_IN | `void` | — |
| `glBindFramebuffer` | HANDLE_IN | `void` | — |
| `glBindRenderbuffer` | HANDLE_IN | `void` | — |
| `glBindTexture` | HANDLE_IN | `void` | — |
| `glCompileShader` | HANDLE_IN | `void` | — |
| `glDeleteProgram` | HANDLE_IN | `void` | lifecycle: tandai mati, pakai-lagi = flag |
| `glDeleteShader` | HANDLE_IN | `void` | lifecycle: tandai mati, pakai-lagi = flag |
| `glFramebufferRenderbuffer` | HANDLE_IN | `void` | — |
| `glFramebufferTexture2D` | HANDLE_IN | `void` | — |
| `glLinkProgram` | HANDLE_IN | `void` | — |
| `glUseProgram` | HANDLE_IN | `void` | — |
| `glCreateProgram` | HANDLE_OUT | `uint32_t` | return handle; 0 pada skenario gagal |
| `glCreateShader` | HANDLE_OUT | `uint32_t` | return handle; 0 pada skenario gagal |
| `glGenBuffers` | HANDLE_OUT | `void` | — |
| `glGenFramebuffers` | HANDLE_OUT | `void` | — |
| `glGenRenderbuffers` | HANDLE_OUT | `void` | — |
| `glGenTextures` | HANDLE_OUT | `void` | — |
| `glDeleteBuffers` | HANDLE_DELARR | `void` | — |
| `glDeleteFramebuffers` | HANDLE_DELARR | `void` | — |
| `glDeleteRenderbuffers` | HANDLE_DELARR | `void` | — |
| `glDeleteTextures` | HANDLE_DELARR | `void` | — |
| `glBufferData` | BUFFER_IN | `void` | data boleh nullptr (alokasi saja) — token beda dari hash kosong |
| `glCompressedTexImage2D` | BUFFER_IN | `void` | — |
| `glTexImage2D` | BUFFER_IN | `void` | pixels boleh nullptr; ukuran w*h*bpp(format,type), UNPACK_ALIGNMENT=1 diasumsikan |
| `glUniform1fv` | BUFFER_IN | `void` | — |
| `glUniform2fv` | BUFFER_IN | `void` | — |
| `glUniform3fv` | BUFFER_IN | `void` | — |
| `glUniform4fv` | BUFFER_IN | `void` | — |
| `glUniformMatrix3fv` | BUFFER_IN | `void` | — |
| `glUniformMatrix4fv` | BUFFER_IN | `void` | — |
| `glVertexAttrib4fv` | BUFFER_IN | `void` | — |
| `glBindAttribLocation` | STRING_IN | `void` | handle+string |
| `glShaderSource` | STRING_IN | `void` | array string + length opsional; hash isi gabungan |
| `glCheckFramebufferStatus` | QUERY | `uint32_t` | skrip: COMPLETE / INCOMPLETE_* |
| `glGetAttribLocation` | QUERY | `int32_t` | string masuk; lokasi sekuensial per program / -1 skrip |
| `glGetError` | QUERY | `uint32_t` | antrean skrip, default NO_ERROR |
| `glGetIntegerv` | QUERY | `void` | out 1..4 int tergantung pname (VIEWPORT=4) |
| `glGetProgramiv` | QUERY | `void` | pname: LINK_STATUS/INFO_LOG_LENGTH/... |
| `glGetShaderiv` | QUERY | `void` | pname: COMPILE_STATUS/INFO_LOG_LENGTH/... |
| `glGetString` | QUERY | `const unsigned char*` | EXTENSIONS menggerakkan cabang — varian skenario wajib |
| `glGetUniformLocation` | QUERY | `int32_t` | string masuk; lokasi sekuensial per program / -1 skrip |
| `glDrawElements` | PTR_OFF | `void` | indices offset bila ELEMENT_ARRAY_BUFFER terikat / nilai kecil |
| `glVertexAttribPointer` | PTR_OFF | `void` | pointer offset bila ARRAY_BUFFER terikat / nilai kecil |
| `glGetProgramInfoLog` | BUFFER_OUT | `void` | isi string skrip + length out |
| `glGetShaderInfoLog` | BUFFER_OUT | `void` | isi string skrip + length out |
| `glReadPixels` | BUFFER_OUT | `void` | isi pola byte deterministik; ukuran dari w*h*bpp |
| `glAlphaFuncQCOM` *(dinamis)* | SKALAR | `void` | dinamis via eglGetProcAddress, tanpa slot GOT |
| `eglGetSystemTimeNV` *(dinamis)* | QUERY | `uint64_t` | dinamis; jam skrip, ikat ke perekam waktu §3 |
| `eglGetSystemTimeFrequencyNV` *(dinamis)* | QUERY | `uint64_t` | dinamis; konstanta skrip |

## Desain perekam (draft .cpp)

- **Log ternormalisasi adalah satu-satunya yang dibandingkan.**
  Satu baris per panggilan: nama + argumen ternormalisasi +
  nilai kembali/out ternormalisasi. Enum hex, int desimal,
  float sebagai bit-pattern (NaN/-0.0 ikut membedakan),
  string dikutip (≤64 char) + hash FNV-1a 64 + panjang,
  buffer `buf[len]#hash`, pointer CPU mentah tidak pernah
  masuk log (token `null`/`off:N`/`ptr`/`cpu-ptr`).
- **Handle dibandingkan sebagai ordinal alokasi per kind**
  (`texture#0`, `program#1`, …), id mentah mulai `0x1000`
  berurutan (preseden wave42). Handle dari seed fixture wajib
  didaftarkan `RegisterSeed(kind,id,nama)` sebelum jendela
  sisi → tampil `texture@namaSeed`. Handle asing yang tidak
  terdaftar **tidak** disamakan sebagai "pertama terlihat"
  (itu akan menyembunyikan handle salah yang kebetulan
  pertama di kedua sisi): dicatat `texture#UNREG(0x…)` +
  flag `kFlagUnregHandle`, dan flag ≠ 0 membatalkan klaim.
- **Lifecycle dilacak**: delete menandai mati; pakai sesudah
  delete → `kFlagDeletedUse`, delete ganda →
  `kFlagDoubleDelete` (delete 0 sah, tanpa flag). Perekam
  tetap melanjutkan (tidak crash), tapi flag membuat
  perbedaan terlihat dan klaim gugur — driver asli akan
  berperilaku lain di titik itu.
- **Buffer masuk di-hash isinya**, panjang murni dari
  argumen: `glBufferData`/`glCompressedTexImage2D` dari
  argumen size eksplisit, uniform dari `count`×komponen,
  `glVertexAttrib4fv` 16 B, `glShaderSource` per string
  (length array atau `strlen`), `glTexImage2D` dari
  `width*height*bpp(format,type)`. `nullptr` adalah token
  tersendiri, beda dari buffer kosong. Format/type di luar
  tabel bpp → `kFlagNoHash`, bukan tebakan ukuran. Hash
  dibatasi cap 64 MiB → `kFlagOversize`.
- **Pointer-atau-offset tidak di-deref membabi buta.**
  `glDrawElements`: offset bila `ELEMENT_ARRAY_BUFFER`
  terikat (perekam melacak `glBindBuffer` dua target) atau
  nilai < 0x10000; selain itu hash `count`×ukuran indeks.
  `glVertexAttribPointer`: offset dengan aturan sama;
  pointer CPU hanya token `cpu-ptr` — panjang vertex tidak
  diketahui dari argumennya (lihat risiko 4).
- **Query dari tabel skrip, bukan konstanta diam-diam.**
  `glGetError` antrean (default `NO_ERROR`), `glGetIntegerv`
  antrean per pname dengan jumlah out benar per pname
  (VIEWPORT/SCISSOR_BOX=4, MAX_VIEWPORT_DIMS/ALIASED_*=2),
  `glGetShaderiv`/`glGetProgramiv` default dari skenario
  (COMPILE/LINK_STATUS, INFO_LOG_LENGTH) + override antrean,
  InfoLog menulis string skrip + length, `glGetString`/
  `eglQueryString` dari tabel string, lokasi attrib/uniform
  sekuensial per (program,nama) dengan daftar nama hilang
  → −1, `glCheckFramebufferStatus` dari skenario,
  `eglGetSystemTimeNV` jam skrip (ikat ke perekam waktu
  batch17 saat integrasi, jangan dua jam virtual).
- **Skenario gagal siap pakai** (`ApplyScenario`): `kOk`,
  `kCompileFail`, `kLinkFail`, `kFbIncomplete`, `kProcNull`,
  `kCreateFail` (Create* → 0), `kErrorOnce`. Klaim per
  fungsi wajib ≥2 skenario, satu di antaranya gagal yang
  relevan dengan cabangnya (compile untuk jalur shader,
  framebuffer-incomplete untuk jalur target, proc-null untuk
  alpha-test, dst.) — sesuai syarat §5 butir 4.
- **Kelengkapan fail-closed**: installer memasang 74 slot di
  kedua DSO; satu slot absen = Install gagal total + patch
  parsial dipulihkan. `eglGetProcAddress` perekam hanya
  mengembalikan 3 perekam dinamis dikenal; nama asing →
  `nullptr` + `kFlagUnknownProc`, **tidak pernah diteruskan
  ke EGL asli**. Panggilan di luar jendela sisi →
  `kFlagStray`. `Compare()` menuntut log sama persis +
  flags 0 kedua sisi; beda pertama dilaporkan dengan indeks.

## Risiko gelembung (eksplisit)

Klaim yang dibuka perekam ini hanya: **"urutan panggilan GL
+ argumen ternormalisasi + efek CPU setara, di bawah skrip
query yang dinyatakan"**. Notes ledger wajib menulis itu;
fungsi yang esensinya hasil GPU tetap parsial/tidak-bisa.
Jalur gelembung, termasuk tiga dari §5:

1. **Selalu-sukses menyamakan jalur** (§5a). Skenario gagal
   memitigasi, tidak menghilangkan: kombinasi gagal
   (compile gagal *dan* framebuffer incomplete *dan* error
   antrean) tidak terenumerasi; cabang yang hanya muncul di
   kombinasi itu tetap tak teruji.
2. **Baca-balik state diuji terhadap skrip kita** (§5b):
   `glReadPixels` pola byte, `glGetIntegerv` tabel,
   `glGetString(GL_EXTENSIONS)` string pilihan kita.
   Cabang yang bergantung ekstensi hanya terbukti untuk
   string yang diskripkan; varian dengan/tanpa ekstensi
   relevan wajib jadi dua skenario terpisah, dan itu pun
   bukan bukti driver perangkat mana pun berperilaku sama.
3. **Urutan sama ≠ render sama** (§5c): isi tekstur dari
   file, state yang tidak lewat argumen (unpack alignment,
   state terikat dari seed), dan semantik shader tidak
   teramati. `glTexImage2D` mengasumsikan
   `UNPACK_ALIGNMENT=1`; bila kode mengubahnya lewat jalur
   di luar 74 import (tidak ada `glPixelStorei` di daftar —
   TERAMATI), asumsi itu aman untuk kedua DSO ini, tapi
   baris pitch ber-padding tetap akan ter-hash sebagai isi
   mentah apa adanya, bukan piksel terdekode.
4. **`glVertexAttribPointer` pointer CPU tidak di-hash**
   (panjang tak diketahui sampai draw berikutnya, stride
   bisa 0=packed). Dua sisi bisa memberi data vertex beda
   lewat pointer CPU dan log tetap sama. Mitigasi masa
   depan: hash tertunda saat `glDrawArrays/Elements`
   berikutnya dari (pointer,stride,count) — belum di draft;
   sampai itu ada, fungsi yang esensinya mengisi array
   vertex CPU tidak boleh naik hanya dari perekam ini.
5. **Perekam menerima yang driver tolak**: enum di luar
   rentang, bind handle mati, uniform lokasi −1, dsb.
   diteruskan tanpa `glGetError` kecuali diskripkan. Flag
   lifecycle menutup sebagian; validasi enum per fungsi
   belum ada. Kedua sisi bisa sama-sama "berhasil" di
   perekam padahal di game asli sisi pertama sudah error
   dan berhenti memanggil.
6. **Hash buffer membaca memori CPU atas kepercayaan
   argumen size.** Size bohong/raksasa dari bug asli =
   perekam membaca keluar batas (crash di fork child,
   tercatat jujur sebagai crash, bukan lulus diam-diam) atau
   cap 64 MiB memotong bukti (`kFlagOversize` menggugurkan
   klaim). Sebaliknya pointer GPU-offset yang kebetulan
   ≥0x10000 dan tak terikat buffer akan di-deref sebagai
   CPU — aturan offset bertumpu pada pelacakan bind;
   bind lewat seed di luar jendela harus didaftarkan
   adapter, kalau tidak interpretasi bisa salah.
7. **Lokasi sekuensial menyamakan urutan, bukan nilai.**
   Bila kode bergantung nilai lokasi absolut (mis. menulis
   lokasi ke file/bertahan antar program), perekam tidak
   membuktikannya; yang terbukti hanya konsistensi
   pemakaian lokasi hasil query yang sama.
8. **Thread render**: perekam draft tidak thread-safe dan
   tidak mencatat thread. Panggilan GL dari dua thread akan
   mengacak urutan log (nondeterministik, bukan gelembung
   lulus — tapi bisa menggagalkan case sah atau, lebih
   buruk, kebetulan sama). Integrasi wajib mutex + flag
   multi-thread, atau bukti target hanya dipanggil dari
   thread case.
9. **Seed state bersama**: handle seed yang sama dipakai
   kedua sisi membuktikan kesetaraan relatif terhadap seed
   itu saja; isi/state di balik handle seed (tekstur
   ter-upload sebelumnya) tidak dibandingkan.

## Langkah integrasi yang disarankan (belum dikerjakan)

1. Pindahkan tabel+generator ke `device-test/tools/` dan
   perekam hasil generate ke `device-test/native/` sebagai
   modul bersama (bukan salinan per-wave ke-174), sesudah
   GOT patch generik batch17 terbukti di perangkat.
2. Installer fail-closed 148 slot + mutex/flag thread +
   hash tertunda vertex-attrib (risiko 4) sebelum case
   pertama mengklaim apa pun.
3. Case pertama: pilih fungsi bucket C RW/FX/Models yang
   cabangnya murni urutan panggilan (handler RQ_Command_*
   sisa adalah kandidat alami, preseden wave42), ≥2
   skenario, notes menulis batas klaim di atas.
4. Estimasi terbuka 150–350 (§5) tetap INFERENSI sampai
   klasifikasi per-alasan bucket F/C memberi hitungan;
   jangan dijanjikan naik dari batch ini.

**BELUM TERBUKTI**: perekam di perangkat, installer 148 slot,
perilaku fork child dengan halaman GOT RW untuk 74 slot,
thread-safety, dan seluruh angka payoff.
