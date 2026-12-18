# Kebijakan global-ctor — 147 `_GLOBAL__sub_I_*` + 46 `__cxx_global_array_dtor`

Status: desain + adapter subset murni terimplementasi di
`device-test/native/tests/test_wave26.cpp` (8 klaim + 1 diagnostik
tanpa klaim). **Belum di-build APK, belum dijalankan di perangkat,
tidak ada commit.** Kompilasi host (`g++ -fsyntax-only`) dan arm64
NDK (`aarch64-linux-android26-clang++ -c`) lolos; itu bukan bukti
perangkat dan tidak menaikkan status ledger apa pun.

## Jawaban singkat

Snapshot BSS generik + panggil ctor eksplisit + bandingkan state
**tidak** jujur untuk 147 ctor secara umum, dan atexit yang tak
teramati membuat sebagian klaim vakum/parsial. Tetapi subset yang
badannya terbukti murni (store konstanta/memset/CRGBA ke objek
terpetakan dan/atau satu registrasi atexit, tanpa baca state
mutable) **bisa** di-A/B jujur dengan infra di wave26: poison dua
seed per objek, snapshot-diff seluruh segmen RW per sisi, dan
registrasi atexit yang diamati lewat patch slot GOT
`__cxa_atexit` + perekam hook L03/L05. Di luar subset itu,
blocker-nya presisi di bawah — bukan gelombang adapter rutin.

## TERAMATI (dari file/ELF di disk, HEAD 5fa4b3b)

- Ledger: 147 `_GLOBAL__sub_I_*` semua `reversed`, 0 terdaftar
  DT_TEST sebelum wave26; 46 `__cxx_global_array_dtor*` semua
  `reversed` (nama `__cxx_global_array_dtor` ×32, sisanya
  bersufiks `.N`; 19 berukuran 4B = bare `ret`).
- Chunk source: L03 45 + L04 45 + L05 45 + L06 8 = 143, plus 4
  os_base (HID, HIDKeyboard, native, OSWrapperInt) = 147.
  Klasifikasi proposals/library2/05+06: parsial 103, tidak 44,
  langsung 0 — dengan alasan asimetri yang sama seperti di sini.
- Loader: `dlopen(libGTASA.so, RTLD_NOW|RTLD_GLOBAL)` menjalankan
  init_array asli (148 relokasi RELATIVE: 147 ctor + `alc_init`
  0x2F9390; `.init_array` 0x821958, 149 entri) sebelum case
  pertama; `dlopen(libdtrev.so, RTLD_LAZY|RTLD_LOCAL)` sesudah
  `neuter_init.py` mengarahkan semua entri init/preinit libdtrev
  ke `dt_noop`. Parent tidak menjalankan case; tiap case fork
  child mewarisi keadaan pasca-dlopen itu.
- Segmen RW asli: satu PT_LOAD PF_W, vaddr 0x821958, memsz
  0x51C538 (±5,3 MB); `.bss` 0x88F8C0..0xD2DE90, `.data`
  0x852000..0x88F891, GNU_RELRO menutupi 0x821958..0x852000
  (termasuk `.got`; slot GOT `__cxa_atexit` 0x8444B8 read-only
  sesudah load). LOAD pertama vaddr 0, jadi alamat symtab =
  offset dari base.
- Storage rev tidak sebanding generik: L03 menulis blob
  `g_globals` (139.360B) lewat `g_hooks` (ctor eksternal/vtable/
  atexit dilewati diam-diam bila hook null); L04/L06 menulis
  storage extern bernama mangled persis atau salinan TU-suffix;
  L05 storage extern + registrasi lewat hook `L05RegisterAtexit`
  yang sebelum wave26 tidak didefinisikan adapter mana pun
  sehingga `gen_stubs.py` membuatnya `.comm` 64B — memanggil ctor
  L05 yang meregistrasi akan melompat ke BSS nol.
- 21 dari 147 ctor punya dua definisi di `libgtarev.a`: lokal `t`
  hasil compiler dari TU game + global `T` chunk L03–L06.
  `dlsym(rev_<nama>)` hanya melihat yang global (chunk), dan
  aturan globalize build_apk.sh tidak mengglobalkan lokal yang
  namanya ganda — jadi sisi rev yang diuji adalah badan chunk,
  bukan init compiler TU game. Ini harus disadari per klaim:
  yang diverifikasi adalah badan chunk terhadap asli.
- `gen_includes.py` menolak klaim DT_TEST untuk nama mangled yang
  ganda di ledger (keluarga array_dtor): klaim per nama akan
  menaikkan semua baris bernama sama. Jalur existing untuk itu
  `Ctx::pairAt(alamat ledger, nama rev_ penuh)` tanpa klaim,
  override dinaikkan manual koordinator (framework.h).

## Kenapa snapshot-BSS generik tidak jujur (INFERENSI dari di atas)

1. **First-run vs re-run.** Ctor asli yang dipanggil lagi adalah
   run kedua di atas global yang sudah ter-konstruk dan mungkin
   sudah dimutasi; ctor rev adalah run pertama. Hanya ctor yang
   menimpa setiap byte yang ditulisnya dengan konstanta dan tidak
   membaca state mutable yang membuat kedua run setara pada state
   teramati. Container yang di-nol-kan, array yang di-ctor ulang,
   alokasi, `rand`, thread, InitGameVars, dan registrasi ganda
   tidak idempoten.
2. **Pristine state tidak tersedia.** Snapshot parent adalah
   pasca-semua-ctor, bukan pra-ctor per TU. Mengembalikan segmen
   ke nol bukan keadaan pra-init yang benar: `.data` punya
   inisial nonzero, dan ctor TU lain yang lebih dulu di urutan
   init_array boleh jadi dependensi yang dibaca ctor ini.
   Poison seluruh segmen lalu panggil satu ctor akan menguji
   ctor di dunia yang tidak pernah ada.
3. **Pemetaan byte tidak ada.** Alamat/layout storage asli
   (sering file-local `_ZL*`, tak ter-dlsym) vs rev (`g_globals`
   blob, storage TU-suffix, stub `.comm`) berbeda per TU. Diff
   segmen per sisi bisa membuktikan *di mana* tiap sisi menulis,
   tetapi membandingkan *isi* antar sisi butuh tabel pemetaan
   objek per ctor + normalisasi pointer (vtable, arg atexit,
   function pointer). Tanpa tabel itu, perbandingan segmen
   mentah tidak bermakna.
4. **Atexit tak teramati = klaim kurang.** Untuk ctor yang
   satu-satunya efek registrasi (mis. WeaponEffects 24B: tail
   `__cxa_atexit(bare-ret dtor, nullptr)`), membandingkan state
   saja vakum — tidak ada yang dibandingkan. Untuk ctor
   store+registrasi, mengabaikan registrasi berarti parsial.
   Child berakhir `_exit`, jadi destruktor terdaftar tidak
   pernah jalan dan tidak bisa diamati dari efeknya.

## Jalur aman yang diimplementasikan (wave26)

Kriteria subset murni (semua harus terbukti dari disassembly asli
+ source rev, per ctor, bukan dari nama/ukuran saja):

- hanya store konstanta / `memset` / panggilan CRGBA ctor ke
  objek yang alamat+ukuran-nya diketahui kedua sisi dan berada
  di `.bss` asli (inisial byte tak-tertulis = 0);
- dan/atau tepat satu registrasi `__cxa_atexit` (atau padanan
  hook L03/L05) dengan dtor+arg yang diketahui;
- tidak ada baca state mutable, alokasi, atau panggilan lain.

Metode per case (fork child existing, tanpa ubah loader):

1. Objek terpetakan di-poison dua seed (0xA5/0x5A) + guard 16B;
   ctor dipanggil eksplisit. Byte final sama di dua seed =
   ditulis ctor; byte mengikuti seed = tak ditulis, nilai
   efektif = inisial BSS 0. Byte efektif orig vs rev dibandingkan
   (`expectMem`). Ini menangkap store yang hilang/salah nilai
   tanpa menghukum beda lebar store yang finalnya sama di dunia
   BSS-nol (mis. `str wzr` vs store 8B di dalam objek).
2. Snapshot seluruh segmen RW (PT_LOAD PF_W, diparse dari ELF
   in-memory via `dladdr`) sebelum panggilan; diff sesudahnya di
   luar objek terpetakan, slot-slot DT_JMPREL (resolusi PLT malas
   + slot yang di-patch), dan state perekam adapter harus nol.
   Ini membuktikan tidak ada store lain, termasuk OOB melewati
   guard dan store ke global tak-terpetakan.
3. Registrasi diamati: slot GOT `__cxa_atexit` kedua DSO
   ditemukan via DT_JMPREL/DT_SYMTAB/DT_STRTAB, di-`mprotect`
   RW di fork child, di-patch ke perekam selama panggilan, nilai
   lama dipulihkan (halaman dibiarkan RW di child yang `_exit`;
   parent tak tersentuh karena COW). Hook L03
   (`g_hooks.crgbaCtor`@+0, `cxaAtexit`@+48) dan
   `L05RegisterAtexit` direkam perekam yang sama; definisi
   `L05RegisterAtexit` di wave26 adalah satu-satunya se-build
   dan menutup jebakan stub `.comm` di atas. Dtor/arg
   dinormalisasi: asli sebagai offset dari base, rev sebagai
   identitas simbol `rev_...`/offset objek/DtorId/nama L05.
4. Objek+guard+hook dipulihkan ke keadaan warisan fork.

Delapan klaim (semua `reversed`, nama unik ledger, belum pernah
diklaim, dipanggil kedua sisi):

| Ctor | Efek terbukti | Objek/registrasi |
|---|---|---|
| AEPedSpeechAudioEntity 0x23467C | atexit saja | dtor 0x234678 bare-ret, arg null |
| WeaponEffects 0x239EF0 | atexit saja | dtor 0x239EEC bare-ret, arg null |
| WeaponInfo 0x239F0C | atexit saja | dtor 0x239F08 bare-ret, arg null |
| phones 0x233584 | atexit saja | `CPhoneInfo::~CPhoneInfo` 0x3E3730, arg `gPhoneInfo` 0x990B00; rev hook DtorId 19 |
| ProjectileInfo 0x239DC4 | 4× CRGBA | COLMISSION* kontigu 0xD294F8, 16B |
| clothes 0x236870 | memset 0 | `gOldClothesState` 0xC3EBA0, 120B |
| PlantSurfPropMgr 0x2385D4 | memset 0 | `m_SurfPropTab` 0xCBEE60, 0x1B9C |
| mblur 0x232E68 | 1× CRGBA | `drunkColor` 0x8F2174, (128,128,128,255); rev hook CRGBA |

CRGBA ctor asli @0x6C5998 terbukti `strb` 4 byte saja dan sudah
`verified` di ledger; perekam hook L03 meniru persis itu sambil
mencatat argumen. Klaim L03 (phones/mblur) karenanya bersandar
pada kesetaraan hook yang di-bind adapter — badan ctor rev yang
diuji, panggilan eksternalnya diganti perekam setara-terbukti.
Itu dinyatakan, bukan disembunyikan.

Satu diagnostik **tanpa klaim**: VehicleModelInfo 0x23444C.
Asli `str wzr, [ms_linkedUpgrades+0x78]` (objek 0x7C di
0xB8DAB8); rev L04 `Put64` di +0x78 menulis 4B melewati objek.
Guard/segment-diff diprediksi GAGAL (INFERENSI kuat dari source +
disasm, BELUM TERBUKTI di perangkat). Perbaikan source ke
`Put32` di luar cakupan tugas ini; klaim hanya sesudah fix +
case lulus di perangkat.

## Ekspansi berikutnya (belum dikerjakan)

- Colours-only berikutnya teridentifikasi dari komentar source:
  L03 13 (CustomBuildingDN, CustomCarEnvMap, carctrl,
  entryexits, pickups, script11/12/13/4/6/7/8/9) dan L04 10
  (trafficlights, Entity, Game, Main, Renderer, Timer,
  NetMessages, network, HandObject, Object). Tiap satu butuh
  alamat COLMISSION asli dari target disassembly ctor-nya
  (nama `_ZL*` ganda antar-TU, tidak bisa dari nama saja) +
  offset/nama rev, lalu pola wave26 yang sama. BELUM diverifikasi
  per ctor di tugas ini.
- Tier berikutnya: store skalar + container-nol 16B + registrasi
  (pola L03 `InitContainer16`, L05 SArray, dsb.) dengan tabel
  pemetaan objek per ctor dan normalisasi pointer vtable
  (ptr−base). Syaratnya sama: bukti disasm tidak ada baca state
  mutable/panggilan tak-terpetakan. Ctor yang memanggil ctor
  eksternal kelas game hanya masuk bila ctor eksternal itu
  sendiri sudah verified dan objeknya terpetakan penuh —
  kalau tidak, yang diuji campuran dua fungsi.
- Tetap tidak-bisa di harness ini: ctor ber-alloc/thread/rand/
  InitGameVars/registrasi container hidup/memset destruktif
  besar atas state yang dibaca TU lain (kelas tidak 44 di
  proposals 05/06), dan ctor yang storage aslinya tak bisa
  dipetakan dari symtab/disasm. Untuk itu syarat naik kelas
  adalah perubahan loader (mis. dlopen salinan kedua dengan
  init_array di-neuter di sisi asli + snapshot-restore
  `.data+.bss` pra-init dari file) — keputusan koordinator/
  Farhan, bukan adapter.

## Kebijakan `__cxx_global_array_dtor` (46)

- Klaim per nama dilarang oleh `gen_includes.py` (nama ganda);
  jangan akali dengan mengganti nama klaim. Jalur sah:
  `pairAt(alamat ledger, rev_ penuh)` tanpa klaim DT_TEST,
  lalu koordinator menaikkan tepat satu baris override manual
  sesudah run lulus — atau ubah skema override jadi kunci
  alamat lebih dulu (keputusan koordinator).
- Pemetaan rev tidak seragam: sebagian badan rev bernama
  `GlobalArrayDtor_*` di chunk L04/L06, sebagian asm-label
  bersufiks TU (`__cxx_global_array_dtor.<...>`), dan 14
  definisi lokal compiler-generated bernama persis
  `__cxx_global_array_dtor` di TU game. Baris ledger ↔ badan rev
  harus dibuktikan per baris (alamat + TU DWARF + source),
  tidak bisa dari nama.
- 19 bare-ret (4B): memanggil kedua sisi + segment-diff nol
  (infra wave26) adalah bukti efek teramati kosong; digabung
  disasm `ret` tunggal, itu A/B yang tidak vakum. Tetap lewat
  pairAt + override manual.
- 27 sisanya menjalankan destruktor array atas global hidup:
  memanggilnya di fork child menghancurkan state warisan
  (aman untuk parent, tetapi state awal array di sisi rev
  belum pernah ter-konstruk karena init di-neuter, jadi
  destruktor rev berjalan di atas BSS nol sedangkan asli di
  atas objek ter-konstruk — bukan eksperimen yang sama).
  Hanya bisa jujur sesudah array-nya di-seed ter-konstruk
  identik kedua sisi per TU, atau sesudah ctor pasangannya
  verified dan dipakai sebagai fixture seeding. Jangan klaim
  dari smoke panggil-saja.

## Risiko / BELUM TERBUKTI

- `mprotect` halaman RELRO di perangkat (SELinux, ukuran halaman
  4K/16K) belum terbukti; kegagalan dibuat fail-closed
  (`check(false)`), bukan lulus diam-diam. Slot GOT yang
  melintasi batas halaman ditangani len = pagesize+8.
- Parse ELF in-memory mengasumsikan phdr/dynamic terpetakan dari
  base (LOAD pertama vaddr 0 di asli; libdtrev hasil lld pola
  sama). Gagal parse = check gagal, bukan klaim.
- Snapshot segmen RW rev ukurannya belum terukur (whole-archive);
  dua seed × dua sisi per case dalam timeout 25 dtk loader.
  Bila terlalu lambat di perangkat, kurangi ke satu seed +
  poison hanya objek (kehilangan deteksi byte tak-tertulis).
- Alamat objek asli wave26 adalah alamat symtab build
  ab39a4ce (build yang benar-benar di-bundle build_apk.sh dari
  samptest), konsisten dengan alamat ledger yang dipakai loader;
  hash terkunci docs/TARGET.md (12527bfd) berbeda — persoalan
  lama yang belum diputuskan Farhan, tidak diubah di sini.
- Definisi `L05RegisterAtexit` mengubah perilaku link untuk
  semua ctor L05 (stub `.comm` hilang). Itu perbaikan, tetapi
  integrator harus memastikan tidak ada definisi kedua dan
  bahwa case lain tidak bergantung pada stub lama (tidak ada
  yang memanggil ctor L05 sebelum wave26, TERAMATI dari grep
  DT_TEST existing).

## Langkah integrator

1. Build APK seperti biasa (gen_includes akan memasukkan 9 case
   `globalctor/w26_*`; 8 klaim unik, 1 tanpa klaim).
2. Run terfilter `globalctor` di perangkat. Lulus = 8 ctor naik
   verified lewat jalur apply_verified existing; diagnostik
   VehicleModelInfo diprediksi gagal guard-diff — catat sebagai
   divergensi source, jangan klaim.
3. Bila GOT patch gagal di perangkat (mprotect ditolak), 4 case
   atexit-saja + phones tidak boleh diklaim dari run itu;
   case store-saja (ProjectileInfo/clothes/PlantSurf/mblur)
   tetap butuh patch untuk membuktikan nol registrasi — tanpa
   patch mereka turun kelas parsial.
