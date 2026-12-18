# Global-ctor tier 1 colours-only (23) — tabel pemetaan + audit spec wave26

HEAD 30e4cf4, host saja (ADB mati, tanpa perangkat/commit, source
tidak diubah). Basis: `batch14/infra-cd.md` §2 tier 1 +
`GLOBAL-CTOR.md` (ekspansi colours-only L03 13 + L04 10).

## Temuan utama: adapter sudah terintegrasi, bukan draft baru

TERAMATI: ke-23 ctor ini **sudah** punya case berklaim di
`device-test/native/tests/test_wave26.cpp` (`w26_*_colours`,
masuk wave27, commit 5eedda3; header file: "ekspansi colours-only
COLMISSION* 23"). Jadi pekerjaan batch16 bukan menulis adapter
baru — melainkan audit independen tabel pemetaannya terhadap
disasm/symtab/DWARF, supaya run perangkat nanti tidak berdiri di
atas komentar source saja. Draft `.cpp` di folder ini adalah
ekstraksi spec yang sama untuk ditinjau; **jangan didaftarkan**
(akan menduplikasi 23 klaim DT_TEST yang sudah ada).

Status ledger ke-23: `reversed`, device A/B pending (TERAMATI
`ledger/functions-arm64.csv` + `status-overrides.csv`).

## Kaveat hash (wajib dicatat)

Semua alamat di bawah dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`,
SHA-256 `ab39a4ce…073355` (terverifikasi ulang sesi ini) —
**bukan** target terkunci `docs/TARGET.md` (`12527bfd…`).
Ini konsisten dengan alamat ledger + lib yang di-bundle
`build_apk.sh`; persoalan hash ganda lama, belum diputuskan
Farhan, tidak diubah di sini. Tools: llvm-objdump/readelf/
dwarfdump NDK 26.2.11394342.

## Bukti bentuk bersama (TERAMATI, 23/23)

Disasm tiap ctor (31 instruksi, 124B) dinormalisasi
(mnemonic+operand, alamat adrp/add diabstraksi): **identik
persis** ke-23-nya, hanya target `x0` yang beda:

- `stp x29,x30` / `mov x29,sp`, lalu 4 blok:
  `adrp x0,page; add x0,x0,#imm` (objek+0/+4/+8/+12),
  argumen konstanta `w1..w4`, `bl 0x227980` (PLT) ×3 +
  `ldp x29,x30` + tail `b 0x227980`.
- PLT 0x227980 → GOT 0x844D70 → relokasi JUMP_SLOT
  `_ZN5CRGBAC1Ehhhh` @0x6C5998 (20B: 4× `strb w1..w4,[x0,#0..3]`,
  `ret` — hanya menulis 4 byte objeknya, tidak membaca apa pun).
- Urutan argumen sama semua: MARKER (255,0,0,255),
  ARROW (255,255,0,255), TUBE (255,0,0,100), TORUS (255,0,0,255).
- **Tanpa baca state mutable**: satu-satunya load di badan ctor
  adalah `ldp x29,x30,[sp]` epilog; tidak ada `ldr` dari global,
  tidak ada store langsung, tidak ada panggilan lain
  (khususnya nol `__cxa_atexit`), tidak ada cabang. Satu-satunya
  efek = 16 byte tertulis lewat CRGBA ctor yang badannya
  terbukti `strb` saja. Run-kedua asli == run-pertama pada state
  teramati (setiap byte ditimpa konstanta, tak ada yang dibaca)
  — syarat tier-1 infra-cd §2 terpenuhi per ctor, bukan per nama.
- Objek asli: 4 simbol lokal `_ZL16COLMISSIONMARKER` /
  `_ZL15COLMISSIONARROW` / `_ZL14COLMISSIONTUBE` /
  `_ZL15COLMISSIONTORUS`, masing-masing OBJECT LOCAL 4B,
  kontigu +0/+4/+8/+12, section 19 = `.bss`
  (0x88F8C0..0xD3DE90; inisial byte tak-tertulis = 0).
  Nama `_ZL*` ganda antar-TU — alamat di tabel diambil dari
  target adrp/add disasm ctor-nya dan dicocokkan ke symtab
  di alamat itu (bukan dari nama), sesuai syarat infra-cd.
- DWARF spot-check (script11 @0x2337B0): CU
  `Control\script11.cpp`, subprogram artificial
  `_GLOBAL__sub_I_script11.cpp` low 0x2337B0 high 0x23382C —
  TU + rentang cocok symtab/ledger. (Satu spot-check; 22 lain
  dari symtab+disasm, pola identik.)

## Tabel pemetaan L03 (13) — satu objek 16B di `g_globals`

Sisi rev: `rev__ZN13gtasa_lib_l039g_globalsE` + offset
`offsetof(Globals, colMission<TU>)`, ukuran 16B
(`uint8_t[4][4]`). Offset diverifikasi ulang sesi ini dengan
kompilasi host `offsetof` dari `L03GlobalCtors.h`
(sizeof Globals 139360; drunkColor 80556 + gPhoneInfo 115360
cocok case lama). Badan rev: `InitColMission` → 4× hook
`g_hooks.crgbaCtor` (direkam adapter; perekam meniru `strb`
CRGBA asli + mencatat argumen/objek, `expColMissionSeq`).

| Ctor (TU) | Ctor asli | Objek asli (MARKER, 16B) | Rev offset g_globals |
|---|---|---|---:|
| CustomBuildingDNPipeline.cpp | 0x232CE8 | 0x8EABC8 | 76952 |
| CustomCarEnvMapPipeline.cpp | 0x232D64 | 0x8EABF8 | 76968 |
| carctrl.cpp | 0x2331A8 | 0x976800 | 76984 |
| entryexits.cpp | 0x233224 | 0x981F48 | 77000 |
| pickups.cpp | 0x2335A0 | 0x991AA8 | 77016 |
| script11.cpp | 0x2337B0 | 0xA00231 | 77048 |
| script12.cpp | 0x23382C | 0xA00241 | 77064 |
| script13.cpp | 0x2338A8 | 0xA00254 | 77080 |
| script4.cpp | 0x233924 | 0xA00274 | 77096 |
| script6.cpp | 0x2339A0 | 0xA00810 | 77112 |
| script7.cpp | 0x233A1C | 0xA00820 | 77128 |
| script8.cpp | 0x233A98 | 0xA00830 | 77144 |
| script9.cpp | 0x233B14 | 0xA00840 | 77160 |

Catatan: offset 77032 (`colMissionScript`) sengaja dilewati —
ctor script.cpp bukan colours-only (MissionCleanUp + sprite +
3 registrasi). Alamat objek script11/12 tidak sejajar
(0x…231/0x…241): aman karena CRGBA ctor `strb` per byte;
sisi rev slot sejajar di g_globals — perbandingan byte efektif
tidak peduli alignment. Guard 16B sesudah objek di-poison dan
**tidak** dikecualikan dari segment-diff, jadi store OOB
tertangkap; store sebelum objek tertangkap segment-diff juga.

## Tabel pemetaan L04 (10) — 4 objek CRGBA 4B bernama TU-suffix

Sisi rev: 4 simbol terpisah
`gtasa_lib_l04::COLMISSION{MARKER,ARROW,TUBE,TORUS}_<tu>`
(ekspor `rev__ZN13gtasa_lib_l04<len>COLMISSION…_<tu>E`, nama
penuh di draft `.cpp`), masing-masing ObjSpec 4B offset 0 —
urutan link rev tidak dijamin kontigu, jadi tidak dipetakan
sebagai satu blok 16B. Badan rev: `ConstructMissionColours` →
4× `CRGBA_ctor` asm-label `_ZN5CRGBAC1Ehhhh` (rev_ langsung,
tanpa hook; efeknya tertangkap perbandingan byte + segment-diff).

| Ctor (TU) | Ctor asli | Objek asli (MARKER; +4/+8/+12) | Rev tu-suffix |
|---|---|---|---|
| trafficlights.cpp | 0x233BBC | 0xA06238 | trafficlights |
| Entity.cpp | 0x234CD4 | 0xBC0FAC | Entity |
| Game.cpp | 0x234E18 | 0xBC2400 | Game |
| Main.cpp | 0x234F04 | 0xBC2764 | Main |
| Renderer.cpp | 0x235240 | 0xBCF8C0 | Renderer |
| Timer.cpp | 0x235A2C | 0xBDC548 | Timer |
| NetMessages.cpp | 0x2365BC | 0xC31CCC | NetMessages |
| network.cpp | 0x236638 | 0xC31CDC | network |
| HandObject.cpp | 0x2366F4 | 0xC326F4 | HandObject |
| Object.cpp | 0x236770 | 0xC32704 | Object |

Semua ctor 124B; semua objek 4×4B di `.bss` (lihat bukti
bersama). Tidak ada yang menyimpang dari spec wave26 yang
sudah terdaftar — audit ini menemukan **nol koreksi** alamat/
ukuran/offset/nama rev.

## Normalisasi pointer

Tidak ada pointer yang disimpan ctor ini (tanpa vtable, tanpa
arg atexit, tanpa function-pointer): normalisasi = tidak
diperlukan untuk isi objek, dan itu terbukti dari disasm, bukan
diasumsikan. Yang dinormalisasi adapter wave26 untuk kelas ini:

- Alamat objek: asli = base libGTASA + vaddr symtab (LOAD
  pertama vaddr 0); rev = simbol `rev_…` (+offset g_globals
  untuk L03). Perbandingan pada byte efektif, bukan alamat.
- Registrasi: ekspektasi kosong kedua sisi; slot GOT
  `__cxa_atexit` kedua DSO di-patch ke perekam selama panggilan
  sehingga "nol registrasi" teramati, bukan diasumsikan
  (fail-closed bila mprotect/slot gagal).
- Panggilan CRGBA: sisi asli CRGBA asli via PLT; sisi L03 hook
  perekam (argumen+objek+urutan dicek persis, byte ditulis
  seperti `strb` asli); sisi L04 CRGBA rev_ langsung (byte +
  segment-diff yang membuktikan). Asimetri hook L03 dinyatakan
  di GLOBAL-CTOR.md — yang diuji badan chunk L03, panggilan
  eksternalnya diganti perekam setara-terbukti (CRGBA asli
  20B `strb` saja, sudah verified di ledger menurut
  GLOBAL-CTOR.md).
- Poison dua seed (0xA5/0x5A) + guard: byte final sama antar
  seed = ditulis ctor; byte mengikuti seed = tak ditulis,
  efektif = inisial BSS 0. Snapshot-diff seluruh segmen RW
  kedua DSO di luar objek/slot JMPREL/state perekam harus nol.

## Kesiapan integrasi

- **23/23 siap — dan sudah terintegrasi** sebagai klaim DT_TEST
  di `test_wave26.cpp` (L03 via `RunColMissionL03`, L04 via
  `RunColMissionL04`). Tidak ada kode baru yang perlu masuk;
  draft di folder ini hanya referensi audit, jangan didaftarkan.
- Sisa gerbang = run perangkat (ADB mati): build APK + run
  terfilter `globalctor`. BELUM TERBUKTI di perangkat: mprotect
  GOT RELRO, parse ELF in-memory, snapshot segmen RW — sama
  seperti seluruh wave26 (GLOBAL-CTOR.md §Risiko). Bila GOT
  patch gagal di perangkat, 23 case ini turun parsial (nol
  registrasi tak terbukti) dan tidak boleh diklaim dari run itu.
- Verified tidak naik dari dokumen ini; naik hanya dari run
  A/B perangkat yang lulus lewat jalur apply_verified existing.
