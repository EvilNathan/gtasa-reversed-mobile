# Batch10 — inventaris 37 baris ledger belum terklaim case mana pun

HEAD `7ede7ab`, verified 12.636/18.265, ADB offline — audit host
read-only: tidak ada perangkat/ADB, tidak ada commit/push, tidak ada
file bersama (CMake/ledger/docs/README/adapter existing) disentuh.
Satu-satunya keluaran: file ini. Label: TERAMATI = hitung/baca
langsung; INFERENSI = penilaian kelayakan adapter.

## Jawaban singkat

- TERAMATI: **37 baris belum terklaim, total 728 byte**, semuanya
  status `reversed`. Komposisi: **27 fragmen `e843419@` (216B) +
  7 `__cxx_global_array_dtor` duplikat (152B) + 1 parsial (72B) +
  2 mustahil (288B) + 0 bisa diadapter**.
- INFERENSI: **tidak ada adapter jujur tersisa** untuk 37 baris ini
  dalam keadaan source sekarang, jadi **tidak ada draft `.cpp`**
  ditulis di direktori ini — draft apa pun akan vakum/parsial dan
  mengklaimnya menaikkan verified melebihi bukti. Plafon inventaris
  klaim tetap 18.228/18.265 (99,80%) sampai ada perubahan source/
  kebijakan di §4 (bukan pekerjaan adapter).
- Konteks: batch9 (`a2fd7ef`) mengklaim 1 baris terakhir yang bisa
  (`_rwOpenGLRasterRenderFast` @0x2423DC, case `batch9/b9_rasterfast`),
  menurunkan sisa 38 → 37; inventaris ini memverifikasi ulang sisa
  itu di HEAD `7ede7ab` (commit build_apk sesudahnya tidak menyentuh
  klaim).

## 1. Metode & rekonsiliasi (TERAMATI)

Parse klaim `DT_TEST` di `device-test/native/tests/*.cpp` dengan regex
persis `device-test/tools/gen_includes.py` (termasuk separator komentar
`//` dan konkatenasi string; klaim qualified `mangled@0xADDR`
di-resolve per baris ledger `(mangled, address_arm64)`, klaim polos
per `mangled` unik), lalu selisih terhadap `ledger/functions-arm64.csv`:

- 236 file test, **16.077 case** ter-match regex,
  26.446 kemunculan klaim,
  **18.228 klaim unik** (49 qualified, semuanya unik),
  0 tak ter-resolve, 0 ambigu — tiap klaim unik
  ter-resolve tepat 1 baris ledger.
- Ledger 18.265 baris = **18.228 terklaim + 37 belum
  terklaim**. Terklaim: 12.636 `verified` + 5.592 `reversed`;
  37 sisa semuanya `reversed` (tidak ada baris `verified` tanpa case).
- Subsistem 37 sisa: Game/Other 27 (semua fragmen), HUD/UI 2, Ped 2,
  Vehicle 2 (1 gdtor + HandleBeachToysStuff), Library/CRT 1,
  Platform/Input 1, Core/Math 1 (IdleThread), World/Streaming 1
  (RenderFrontendSkinEdit).
- Keluarga `__cxx_global_array_dtor*` di ledger: 46 baris, 39 terklaim
  (termasuk qualified `__cxx_global_array_dtor.42@0x2324E4` batch8),
  7 sisa di bawah — semuanya nama polos tanpa sufiks, yang di ledger
  muncul 32× sehingga klaim polos ditolak `gen_includes.py`; infra
  klaim qualified sendiri cukup, yang hilang badan rev-nya (§3.2).

## 2. Daftar 37 baris (alamat ledger, urut alamat)

| # | Alamat | Ukuran | Subsistem | Simbol (mangled) | DWARF | Klasifikasi + alasan |
|---:|---|---:|---|---|---|---|
| 1 | `0x232464` | 128B | Library/CRT | `__cxx_global_array_dtor` | Android/OSWrapperInt.cpp | **gdtor duplikat** — badan rev tidak ada: `gtasa_lib_l44::GlobalArrayDtor_pointers` hanya deklarasi (`L44LibStringUtils.h:122`, dirujuk registrasi `__cxa_atexit` di `.cpp:165`), tidak terdefinisi di `source/`; di libdtrev simbol undefined dipenuhi stub `.comm` |
| 2 | `0x2329C4` | 4B | HUD/UI | `__cxx_global_array_dtor` | FrontEnd/TouchInterface.cpp | **gdtor duplikat** — bare `ret` 4B; representasi rev hanya enum `DtorId::TouchInterfaceArray` (`L03GlobalCtors.h:48`), tidak ada fungsi per baris |
| 3 | `0x232C34` | 4B | HUD/UI | `__cxx_global_array_dtor` | FrontEnd/WidgetListShop.cpp | **gdtor duplikat** — bare `ret` 4B; representasi rev hanya enum `DtorId::WidgetListShopArray` (`L03GlobalCtors.h:50`), tidak ada fungsi per baris |
| 4 | `0x2332A0` | 4B | Platform/Input | `__cxx_global_array_dtor` | Control/gamelogic.cpp | **gdtor duplikat** — bare `ret` 4B; representasi rev hanya enum `DtorId::GameLogicArray` (`L03GlobalCtors.h:55`), tidak ada fungsi per baris |
| 5 | `0x236B80` | 4B | Ped | `__cxx_global_array_dtor` | Peds/Gangs.cpp | **gdtor duplikat** — bare `ret` 4B; representasi rev hanya string registrasi `atexitArray("__cxx_global_array_dtor@0x236b80")` (`L05GlobalCtors.cpp:172`), tidak ada fungsi per baris |
| 6 | `0x237320` | 4B | Ped | `__cxx_global_array_dtor` | Peds/PedTaskRecord.cpp | **gdtor duplikat** — bare `ret` 4B; representasi rev hanya string registrasi `atexitArray("__cxx_global_array_dtor@0x237320")` (`L05GlobalCtors.cpp:256`), tidak ada fungsi per baris |
| 7 | `0x238280` | 4B | Vehicle | `__cxx_global_array_dtor` | Vehicles/VehicleAnimGroupData.cpp | **gdtor duplikat** — bare `ret` 4B; representasi rev hanya string registrasi `atexitArray("__cxx_global_array_dtor@0x238280")` (`L05GlobalCtors.cpp:501`), tidak ada fungsi per baris |
| 8 | `0x26A2C4` | 8B | Game/Other | `e843419@0046_00000460_24` | — | **fragmen e843419@** — `ldrb w8, [x8, #0x7]` + `b` ke tengah induk (cont `0x269000` = `0x269004`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 9 | `0x33546C` | 8B | Game/Other | `e843419@00b4_00000ac6_6bf0` | — | **fragmen e843419@** — `ldr d1, [x8]` + `b` ke tengah induk (cont `0x322008` = `0x32200C`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 10 | `0x3622E4` | 8B | Game/Other | `e843419@00cc_00000e3e_194` | — | **fragmen e843419@** — `ldr x9, [x9, #0x9b0]` + `b` ke tengah induk (cont `0x362004` = `0x362008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 11 | `0x3E9884` | 8B | Game/Other | `e843419@013b_0000203f_ef0` | — | **fragmen e843419@** — `ldr s1, [x10, #0xb2c]` + `b` ke tengah induk (cont `0x3E5004` = `0x3E5008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 12 | `0x3E988C` | 8B | Game/Other | `e843419@013b_0000203f_1eec` | — | **fragmen e843419@** — `ldr x8, [x8, #0x6e8]` + `b` ke tengah induk (cont `0x3E6000` = `0x3E6004`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 13 | `0x3F7510` | 8B | Game/Other | `e843419@0142_000020ae_6858` | — | **fragmen e843419@** — `ldr w9, [x8]` + `b` ke tengah induk (cont `0x3F6004` = `0x3F6008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 14 | `0x3F7518` | 8B | Game/Other | `e843419@0142_000020ae_858` | — | **fragmen e843419@** — `strb wzr, [x8]` + `b` ke tengah induk (cont `0x3F0004` = `0x3F0008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 15 | `0x403848` | 8B | Game/Other | `e843419@0144_00002132_2e00` | — | **fragmen e843419@** — `ldr x10, [x10]` + `b` ke tengah induk (cont `0x402008` = `0x40200C`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 16 | `0x423750` | 8B | Game/Other | `e843419@014d_000021e8_2a6c` | — | **fragmen e843419@** — `ldr x11, [x11, #0x138]` + `b` ke tengah induk (cont `0x422004` = `0x422008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 17 | `0x42AB7C` | 8B | Game/Other | `e843419@014e_000022a9_3d18` | — | **fragmen e843419@** — `ldr w9, [x8, #0x4]` + `b` ke tengah induk (cont `0x429004` = `0x429008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 18 | `0x431374` | 8B | Game/Other | `e843419@0154_00002367_3fc` | — | **fragmen e843419@** — `ldrsw x9, [x9]` + `b` ke tengah induk (cont `0x431008` = `0x43100C`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 19 | `0x44F04C` | 8B | Game/Other | `e843419@0163_000026ab_98` | — | **fragmen e843419@** — `ldr x10, [x10, #0xb90]` + `b` ke tengah induk (cont `0x44F004` = `0x44F008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 20 | `0x468930` | 8B | Game/Other | `e843419@0176_00002957_19a0` | — | **fragmen e843419@** — `ldr s11, [x10, #0xb74]` + `b` ke tengah induk (cont `0x468008` = `0x46800C`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 21 | `0x49C064` | 8B | Game/Other | `e843419@01a1_00002c28_424` | — | **fragmen e843419@** — `ldrsw x21, [x8]` + `b` ke tengah induk (cont `0x49C000` = `0x49C004`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 22 | `0x4C0D1C` | 8B | Game/Other | `e843419@01a7_00002c7d_8168` | — | **fragmen e843419@** — `ldr x11, [x11, #0xe10]` + `b` ke tengah induk (cont `0x4A7008` = `0x4A700C`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 23 | `0x4CEF10` | 8B | Game/Other | `e843419@01af_00002d10_299c` | — | **fragmen e843419@** — `ldr x9, [x9, #0xdb8]` + `b` ke tengah induk (cont `0x4CD004` = `0x4CD008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 24 | `0x4D7B84` | 4B | Core/Math | `_Z10IdleThreadPv` | Core/Main.cpp | **mustahil** — satu instruksi `b .` (`MainFree.cpp:126` `for(;;){}`), tak pernah kembali, param diabaikan, tanpa sink/store/return; oracle timeout/PC hanya membuktikan "belum kembali", bukan isi badan |
| 25 | `0x4EC508` | 8B | Game/Other | `e843419@01c1_00002e57_c94` | — | **fragmen e843419@** — `ldr x20, [x21, #0x200]` + `b` ke tengah induk (cont `0x4EC004` = `0x4EC008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 26 | `0x5297AC` | 8B | Game/Other | `e843419@01de_00003046_5eec` | — | **fragmen e843419@** — `ldr s1, [x13, #0x148]` + `b` ke tengah induk (cont `0x529004` = `0x529008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 27 | `0x5837F0` | 8B | Game/Other | `e843419@023d_000035ea_1464` | — | **fragmen e843419@** — `ldr w8, [x9]` + `b` ke tengah induk (cont `0x577008` = `0x57700C`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 28 | `0x5837F8` | 8B | Game/Other | `e843419@023d_000035ea_460` | — | **fragmen e843419@** — `ldr w8, [x9]` + `b` ke tengah induk (cont `0x576004` = `0x576008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 29 | `0x5C89A0` | 8B | Game/Other | `e843419@0252_00003c34_3458` | — | **fragmen e843419@** — `ldr x20, [x8]` + `b` ke tengah induk (cont `0x5C4004` = `0x5C4008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 30 | `0x60886C` | 8B | Game/Other | `e843419@0262_00004126_7860` | — | **fragmen e843419@** — `ldr w8, [x8]` + `b` ke tengah induk (cont `0x605000` = `0x605004`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 31 | `0x608874` | 8B | Game/Other | `e843419@0262_00004126_8860` | — | **fragmen e843419@** — `ldr s1, [x8, #0x190]` + `b` ke tengah induk (cont `0x606000` = `0x606004`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 32 | `0x689748` | 8B | Game/Other | `e843419@027b_00004be1_6c10` | — | **fragmen e843419@** — `ldr x25, [x25, #0x410]` + `b` ke tengah induk (cont `0x688004` = `0x688008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 33 | `0x696D5C` | 8B | Game/Other | `e843419@0286_00004d3f_18a0` | — | **fragmen e843419@** — `ldr x15, [x15, #0x808]` + `b` ke tengah induk (cont `0x695004` = `0x695008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 34 | `0x6B5F28` | 8B | Game/Other | `e843419@028d_00004ed8_6f78` | — | **fragmen e843419@** — `ldr w20, [x8]` + `b` ke tengah induk (cont `0x6AC000` = `0x6AC004`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 35 | `0x6BB94C` | 72B | Vehicle | `_ZN11CWaterLevel20HandleBeachToysStuffEv` | Vehicles/WaterLevel.cpp | **parsial** — badan rev (`WaterLevel.cpp:1161`) = static `prevBeachBallCreatedPos` + `FindPlayerPed(-1)` hasil dibuang; hanya panggilan itu yang teramati GOT-recorder, guard/init statik tak punya simbol/storage yang bisa di-seed/dibandingkan per sisi — case lulus walau guard rev hilang/beda |
| 36 | `0x6CF214` | 8B | Game/Other | `e843419@029f_00005073_3b10` | — | **fragmen e843419@** — `ldr x9, [x9, #0x2d8]` + `b` ke tengah induk (cont `0x6CF004` = `0x6CF008`); operand register = state hidup di titik sisip, hasil tidak kembali di x0/s0, badan rev = instruksi sama + `ret` |
| 37 | `0x6D5A64` | 284B | World/Streaming | `_ZN11CPlayerSkin22RenderFrontendSkinEditEv` | Renderer/PlayerSkin.cpp | **mustahil** — selalu deref alamat `0x8` sebelum sink apa pun (`PlayerSkin.cpp:95` dst., frame dari clump null +0x8); alamat 0x8 tak bisa di-seed fabrikasi, oracle SIGSEGV `si_addr=0x8` hanya membuktikan crash awal, badan substantif tak pernah terlatih |

Demangled untuk 3 baris bernama: `_Z10IdleThreadPv` = `IdleThread(void*)`;
`_ZN11CWaterLevel20HandleBeachToysStuffEv` =
`CWaterLevel::HandleBeachToysStuff()`;
`_ZN11CPlayerSkin22RenderFrontendSkinEditEv` =
`CPlayerSkin::RenderFrontendSkinEdit()`. Fragmen dan gdtor demangled =
mangled-nya sendiri.

## 3. Kenapa tidak bisa diadapter jujur (per kelompok)

### 3.1 27 fragmen `e843419@` — bukan fungsi

TERAMATI (`source/game/Core/NoSourceFree.h:37-91`, tabel per fragmen di
§2): tiap baris 8B = 1 instruksi load/store + `b` tak-bersyarat kembali
ke tengah fungsi induk (cont = situs sisip+4, satu-satunya cabang masuk
dari instruksi sebelum cont); operand register adalah state hidup di
titik sisip (termasuk callee-saved x20/x21/x25/s11), hasil tidak kembali
di x0/s0. Badan rev (`NoSourceFree.cpp` `NSF_FRAG`) = instruksi sama +
`ret` — kontrak panggil kedua sisi sengaja berbeda. Memanggil fragmen
asli sebagai fungsi melompat ke tengah induk dengan register sampah.
Case terkuat yang jujur (identitas kata pertama + rev `ret`) sudah ada
sebagai diagnostik **tanpa klaim** `dropped_w20_e843_insn_identity` di
`test_wave20.cpp:7417` dengan catatan eksplisit tidak boleh menaikkan
verified. INFERENSI: mengklaim dari cek identitas itu = verified
melebihi bukti; satu-satunya jalan sah adalah keputusan kebijakan
reklasifikasi baris non-fungsi di ledger, bukan adapter.

### 3.2 7 gdtor duplikat — tidak ada badan rev callable

TERAMATI: infra klaim qualified cukup (`gen_includes.py`/`apply_verified.py`
menerima `mangled@0xADDR` tepat 1 baris, preseden batch8_gdtor/wave30);
yang hilang badannya (rincian per baris di §2):

- `0x232464` (128B, `pointers[4]`): rev `GlobalArrayDtor_pointers` hanya
  deklarasi, tidak terdefinisi di mana pun di `source/` (grep: deklarasi
  `L44LibStringUtils.h:122` + rujukan registrasi `.cpp:165` saja). Di
  libdtrev simbol undefined dipenuhi stub `.comm` — memanggilnya
  melompat ke BSS nol atau lulus vakum. Mendefinisikan badan di adapter
  = menguji kode adapter, bukan rev.
- 6 bare-ret 4B (`0x2329C4/0x232C34/0x2332A0/0x236B80/0x237320/0x238280`):
  representasi rev hanya enum `DtorId` L03 atau string registrasi L05 —
  tidak ada fungsi per baris. Salinan plain `__cxx_global_array_dtor`
  hasil compiler tidak unik per TU; memilih satu lalu mengklaim 6 baris
  = 1 badan `ret` generik dihitung 6×. Registrasi atexit-nya sudah
  teramati di case ctor existing, tapi itu identitas registrasi, bukan
  A/B badan.

INFERENSI: naik kelas hanya sesudah source ditambah (badan `pointers`
cermin `GlobalArrayDtor_OSWrapperInt` + 6 asm-label bersufiks TU),
sesudah itu pola batch8_gdtor langsung berlaku (+7). Itu pekerjaan
source, bukan adapter yang terlewat.

### 3.3 1 parsial — `CWaterLevel::HandleBeachToysStuff` @0x6BB94C (72B, Vehicle)

TERAMATI: badan rev (`WaterLevel.cpp:1161`) = static
`prevBeachBallCreatedPos` (CVector, `(void)`-cast) + `FindPlayerPed(-1)`
hasil dibuang; badan selebihnya teroptimasi hilang di mobile. Yang bisa
direkam GOT hanya panggilan `FindPlayerPed(-1)`; guard/init statik tidak
punya simbol/storage yang bisa di-seed/dibandingkan per sisi dari source
sekarang (nama static tidak muncul di luar definisinya). INFERENSI: case
yang hanya membandingkan log `FindPlayerPed` akan lulus walau guard/init
rev hilang/beda — parsial, tidak boleh naik. (Simbol ini muncul di daftar
`kRealRun` `test_batch4_audioweap.cpp:987` sebagai sink nyata case lain,
bukan klaim DT_TEST — tidak mengubah hitungan.) Naik kelas butuh source
yang memaksa guard+storage teramati, bukan adapter saja.

### 3.4 2 mustahil

- `IdleThread` @0x4D7B84 (4B, Core/Math): TERAMATI satu instruksi `b .`
  (`MainFree.cpp:126`), tak pernah kembali, tanpa sink/store/return, param
  diabaikan. Oracle PC/timeout hanya membuktikan "belum kembali", bukan
  isi badan; tidak ada keadaan A/B yang bisa dibandingkan.
- `CPlayerSkin::RenderFrontendSkinEdit` @0x6D5A64 (284B, World/Streaming):
  TERAMATI selalu deref alamat `0x8` sebelum sink apa pun
  (`PlayerSkin.cpp:95` dst., quirk clump null +0x8, dicatat juga di
  `PlayerSkin.h:22`); alamat 0x8 tidak bisa di-seed fabrikasi. Oracle
  SIGSEGV `si_addr=0x8` hanya membuktikan crash awal; badan substantif
  (rotasi, RwFrame*, render) tak pernah terlatih di kedua sisi.

## 4. Jalan naik kelas (bukan adapter; untuk integrator/keputusan)

| Kelompok | Baris | Syarat naik kelas | Sesudah itu |
|---|---:|---|---|
| fragmen `e843419@` | 27 | keputusan kebijakan reklasifikasi baris non-fungsi di ledger (denominator/status), bukan case | verified tidak naik lewat A/B; angka ledger berubah sesuai kebijakan |
| gdtor `0x232464` | 1 | definisikan badan rev `GlobalArrayDtor_pointers` di source (cermin `GlobalArrayDtor_OSWrapperInt`, elemen `pointers[4]` 0x78) | adapter pola batch8_gdtor, klaim `__cxx_global_array_dtor@0x232464` |
| gdtor bare-ret | 6 | tambah 6 badan rev per TU dengan asm-label bersufiks TU (pola `__cxx_global_array_dtor.<TU>` existing) | adapter bare-ret qualified per alamat, +6 |
| HandleBeachToysStuff | 1 | source memaksa guard+storage static teramati per sisi (atau bukti disasm kedua sisi memang hanya tail-call itu) | case GOT-recorder `FindPlayerPed(-1)` + snapshot guard/storage |
| IdleThread, RenderFrontendSkinEdit | 2 | tidak ada dalam kontrak A/B sekarang (badan tak kembali / deref 0x8); hanya kebijakan ledger yang bisa mengubah statusnya | — |

## 5. Kesimpulan

TERAMATI: 37 baris/728B belum terklaim di HEAD `7ede7ab` = 27 fragmen +
7 gdtor duplikat + 1 parsial + 2 mustahil; klaim unik 18.228/18.265,
0 tak ter-resolve/ambigu, tidak ada klaim ganda/hilang yang mengubah
hitungan. INFERENSI: **0 dari 37 bisa diadapter jujur** dalam keadaan
source sekarang, jadi tidak ada draft `.cpp` ditulis untuk tugas ini dan tidak
ada syntax-check yang perlu dijalankan. Verified tetap 12.636/18.265;
kenaikan berikutnya hanya dari run perangkat atas 5.592 baris terklaim-
`reversed`, atau dari perubahan source/kebijakan §4 — BELUM TERBUKTI
sampai salah satunya benar-benar terjadi (ADB masih offline).
