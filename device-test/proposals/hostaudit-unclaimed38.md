# Hostaudit — 38 baris ledger belum terklaim (HEAD `5fa58a9`)

Audit host read-only; ADB mati, tidak ada build/run perangkat, tidak
ada file tracked diubah. Label: TERAMATI = hitung/baca langsung;
INFERENSI = penilaian kelayakan adapter.

## Jawaban singkat

- TERAMATI: angka **38 benar, komposisi persis** seperti
  RUN-PLAN-BATCH §11 / AUDIT-BATCH §11: 27 fragmen `e843419@` +
  7 `__cxx_global_array_dtor` duplikat + 2 parsial + 2 mustahil.
- INFERENSI: klaim §11 "tidak ada adapter rutin jujur tersisa"
  **tidak sepenuhnya benar — 1 terlewat**:
  `_Z25_rwOpenGLRasterRenderFastPvS_i` @ `0x2423DC` bisa di-A/B
  langsung jujur lewat fixture sprite batch2 yang sudah ada
  (rincian §3). 37 sisanya memang tidak bisa di-adapter jujur
  dalam keadaan source sekarang (§4).

## 1. Rekonsiliasi klaim (TERAMATI)

Parse `ledger/functions-arm64.csv` × klaim `DT_TEST` di
`device-test/native/tests/*.cpp` dengan regex persis
`device-test/tools/gen_includes.py` (klaim qualified
`mangled@0xADDR` dihitung per baris ledger):

- 235 file test, 294 grup, **16.072 case** ter-match regex
  (16.076 token `DT_TEST(`; 4 case tak-terlihat regex lama,
  simbolnya sudah terklaim case lain — AUDIT-BATCH §5).
- 26.432 kemunculan klaim, **18.227 klaim unik** (49 qualified,
  semuanya unik), 0 tak ter-resolve, 0 ambigu: tiap klaim unik
  ter-resolve tepat 1 baris ledger.
- Ledger 18.265 baris = 18.227 terklaim + **38 belum terklaim**,
  semuanya status `reversed`, total **740 byte**. Terklaim:
  12.636 `verified` + 5.591 `reversed` (plafon inventaris
  18.227/18.265 = 99,79%, cocok §11 kedua dokumen).
- Batch8 terkonfirmasi masuk hitungan: `batch8_gate` 29 case/
  29 klaim + `batch8` 1/1 (qualified
  `__cxx_global_array_dtor.42@0x2324E4`); keluarga gdtor
  46 baris, 39 terklaim, 7 sisa.

Komposisi 38 (alamat ledger):

| Kelompok | Baris | Byte | Alamat |
|---|---:|---:|---|
| fragmen `e843419@…` | 27 | 216 | 0x26A2C4, 0x33546C, 0x3622E4, 0x3E9884, 0x3E988C, 0x3F7510, 0x3F7518, 0x403848, 0x423750, 0x42AB7C, 0x431374, 0x44F04C, 0x468930, 0x49C064, 0x4C0D1C, 0x4CEF10, 0x4EC508, 0x5297AC, 0x5837F0, 0x5837F8, 0x5C89A0, 0x60886C, 0x608874, 0x689748, 0x696D5C, 0x6B5F28, 0x6CF214 |
| gdtor duplikat | 7 | 152 | 0x232464 (128B), 0x2329C4, 0x232C34, 0x2332A0, 0x236B80, 0x237320, 0x238280 (6×4B) |
| parsial | 2 | 84 | `_rwOpenGLRasterRenderFast` 0x2423DC (12B), `CWaterLevel::HandleBeachToysStuff` 0x6BB94C (72B) |
| mustahil | 2 | 288 | `IdleThread` 0x4D7B84 (4B), `CPlayerSkin::RenderFrontendSkinEdit` 0x6D5A64 (284B) |

## 2. Kenapa 1 parsial sebenarnya bisa: `_rwOpenGLRasterRenderFast`

TERAMATI:

- Badan rev (`source/game/Renderer/BaSpriteGl.cpp:290`):
  `return OpenGLRasterRenderFunc((RwRaster*)out, (RwRect*)in, 0, 1);`
  — forwarding konstan `scaled=0, opaque=1`, `numIn` diabaikan,
  cFormat tidak dibaca. Simbol rev terdefinisi (eksternal, bukan
  anon-namespace; salinan helper anon-namespace yang dipakai
  wrapper sama dengan yang dipakai `_rwOpenGLRasterRender`/
  `…RenderScaled`).
- Kedua sibling itu **sudah terklaim** di case yang sama
  `renderware/brw2_sprite` (`test_batch2_renderware.cpp`), yang
  juga mengklaim callee `_ZL22OpenGLRasterRenderFunc…`
  @0x241E10. Header batch2 menyatakan kriteria (1): direct-bl/
  tail ke callee terklaim sah bila callee jalan asli di kedua
  sisi dan sink di dalam callee direkam GOT-recorder. Fixture
  sprite-nya sudah memfabrikasi raster/rect/CurrRasterTarget
  (dua storage rev di-seed), renderQueue, dan 23 sink
  (emu_gl*, RwRasterLock, RenderQueue Process/Flush, memcpy),
  lalu menjalankan jalur CPU-copy **dan** quad.
- Di jalur quad (`BaSpriteGl.cpp:180` dst.), kedua konstanta
  Fast teramati unik: `scaled=0` → `dstWidth/Height` =
  `raster->width/height`, bukan `rect->w/h` (vertex emu_glVertex2f
  membedakan); `opaque=1` → `QueueCommand(rqEnableBlend,{0})`
  dan **tanpa** `rqBlendFunc` — berbeda dari `Render` bila
  `(cFormat&0xF)!=6`. Isi antrean renderQueue ikut ter-hash
  snapshot fixture.

INFERENSI: alasan penolakan lama ("callee `_ZL` direct-bl, tanpa
slot GOT recorder", batch8_gate header) tidak konsisten dengan
preseden batch2 sendiri — recorder tidak perlu di callee, cukup
di sink hilirnya, dan fixture itu sudah membuktikan pola persis
ini untuk dua wrapper tetangga. Adapter jujur yang terlewat:
tambah klaim `_Z25_rwOpenGLRasterRenderFastPvS_i` ke
`brw2_sprite` (atau case sprite baru pola sama) dengan skrip
minimal: seed quad `currType=2, rasterType=0, cFormat=0x15`
(low-nibble ≠6), rect 8×4 vs raster 4×2, `numIn` divariasi
(0/negatif/besar) → log sink + antrean + return harus identik
orig vs rev dan cocok model `scaled=0,opaque=1`; tambah jalur
CPU-copy dan kombinasi cType no-op (return 0) untuk kelengkapan.
Seluruh badan 12B (3 instruksi forwarding) terlatih dan kedua
konstantanya dibedakan skrip — bukan parsial. Ini penilaian
host; lulusnya tetap BELUM TERBUKTI sampai run perangkat.

## 3. Kenapa 37 sisanya tidak bisa (per kelompok)

### 27 fragmen `e843419@` — bukan fungsi

TERAMATI (`source/game/Core/NoSourceFree.h/.cpp`): tiap baris 8B
= 1 instruksi load/store + `b` tak-bersyarat kembali ke tengah
fungsi induk; operand register adalah state hidup di titik
sisip (termasuk callee-saved x20/x21/x25/s11), hasil tidak
kembali di x0/s0. Badan rev = instruksi sama + `ret` — kontrak
panggil kedua sisi sengaja berbeda. Memanggil fragmen asli
sebagai fungsi melompat ke tengah induk dengan register sampah.
Case terkuat yang jujur (identitas kata pertama + rev `ret`)
sudah ada sebagai diagnostik **tanpa klaim**
`dropped_w20_e843_insn_identity` di `test_wave20.cpp` dengan
catatan eksplisit tidak boleh menaikkan verified. INFERENSI:
mengklaim dari cek identitas itu = verified melebihi bukti;
satu-satunya jalan sah adalah keputusan kebijakan reklasifikasi
baris non-fungsi di ledger, bukan adapter.

### 7 gdtor duplikat — tidak ada badan rev callable

TERAMATI: infra klaim qualified sendiri cukup (gen_includes/
apply_verified menerima `mangled@0xADDR` tepat 1 baris); yang
hilang badannya.

- `0x232464` (128B, `pointers[4]`): rev
  `gtasa_lib_l44::GlobalArrayDtor_pointers` hanya deklarasi
  (`L44LibStringUtils.h:122`, dirujuk registrasi atexit
  `.cpp:165`), tidak terdefinisi di mana pun di `source/`
  (grep: 2 kemunculan itu saja). Di libdtrev simbol undefined
  dipenuhi stub `.comm` — memanggilnya melompat ke BSS nol atau
  lulus vakum. Mendefinisikan badan di adapter = menguji kode
  adapter, bukan rev.
- 6 bare-ret 4B (`0x2329C4/0x232C34/0x2332A0/0x236B80/0x237320/
  0x238280`): representasi rev hanya enum `DtorId` L03
  (TouchInterfaceArray/WidgetListShopArray/GameLogicArray) atau
  string registrasi L05 (`atexitArray("__cxx_global_array_dtor@…")`)
  — tidak ada fungsi per baris. Salinan plain
  `__cxx_global_array_dtor` hasil compiler tidak unik per TU;
  memilih satu lalu mengklaim 6 baris = 1 badan `ret` generik
  dihitung 6×. Registrasi atexit-nya sudah teramati di case
  ctor wave26, tapi itu identitas registrasi, bukan A/B badan.

INFERENSI: naik kelas hanya sesudah source ditambah (badan
`pointers` cermin `GlobalArrayDtor_OSWrapperInt` + 6 asm-label
bersufiks TU), sesudah itu pola batch8_gdtor/wave30 langsung
berlaku (+7). Itu pekerjaan source, bukan adapter yang terlewat.

### `HandleBeachToysStuff` 0x6BB94C — tetap parsial

TERAMATI: badan rev (`WaterLevel.cpp:1161`) = static
`prevBeachBallCreatedPos` (CVector NSDMI nol) + `FindPlayerPed(-1)`
hasil dibuang; badan selebihnya teroptimasi hilang di mobile.
Yang bisa direkam GOT hanya panggilan `FindPlayerPed(-1)`;
guard/init statik tidak punya simbol/storage yang bisa
di-seed/dibandingkan per sisi dari source sekarang (static tak
terpakai, `(void)`-cast — tidak ada nama `prevBeachBall…` di
luar definisinya). INFERENSI: case yang hanya membandingkan log
`FindPlayerPed` akan lulus walau guard/init rev hilang/beda —
parsial, tidak boleh naik. Naik kelas butuh source yang memaksa
guard+storage teramati (atau bukti disasm bahwa kedua sisi
memang hanya tail-call itu), bukan adapter saja.

### 2 mustahil

- `IdleThread` 0x4D7B84: TERAMATI satu instruksi `b .`
  (`MainFree.cpp:124`, `for(;;){}`), tak pernah kembali, tanpa
  sink/store/return, param diabaikan. Oracle PC/timeout hanya
  membuktikan "belum kembali", bukan isi badan; tidak ada
  keadaan A/B yang bisa dibandingkan.
- `CPlayerSkin::RenderFrontendSkinEdit` 0x6D5A64: TERAMATI
  selalu deref alamat `0x8` sebelum sink apa pun
  (`PlayerSkin.cpp:95` dst., quirk clump null +0x8); alamat 0x8
  tidak bisa di-seed fabrikasi. Oracle SIGSEGV `si_addr=0x8`
  hanya membuktikan crash awal; badan substantif (rotasi,
  RwFrame*, render) tak pernah terlatih di kedua sisi.

## 4. Kesimpulan

TERAMATI: 38/komposisi §11 persis; tidak ada klaim ganda/hilang
yang mengubah hitungan. INFERENSI: sisa yang benar-benar tidak
terjangkau adapter jujur saat ini **37 baris** (27 fragmen +
7 gdtor + HandleBeachToysStuff + 2 mustahil); 1 baris
(`_rwOpenGLRasterRenderFast` @0x2423DC) adalah adapter yang
terlewat dan bisa dikerjakan pola batch2 sprite tanpa source
fix. Plafon inventaris sesudah adapter itu: 18.228/18.265
(99,80%) bila case-nya lulus di perangkat — BELUM TERBUKTI,
ADB masih mati dan audit ini tidak menjalankan apa pun di
perangkat.
