# Proposal A/B — GAME/OTHER worker 7/10: CBug + CNetworkPC + CBugstarInterface + CBugstarPC + _JNIEnv

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di
perangkat). Draft adapter: `07-bug-network-jni.cpp` di direktori ini
(10 kasus `DT_TEST(gameanim, …)`, lolos `g++ -std=c++17 -fsyntax-only
-Wall -Wextra` di host; belum dikompilasi arm64/libdtrev).

Sumber: `ledger/status-overrides.csv` (52 simbol kelompok ini, semua
`reversed`); header+source `source/game/Bugstar/{Bug,BugstarInterface,
BugstarPC}.{h,cpp}`, `source/game/Network/NetworkPC.{h,cpp}`,
`source/game/Core/JniEnvFree.{h,cpp}`; pola adapter
`device-test/native/framework.h` (`dt::Ctx::pair` per nama mangled),
`native/tests/test_core_vector.cpp` (bentuk kasus),
`native/tests/test_events.cpp` (fake vtable, D0 di objek malloc),
`device-test/README.md` (fork per kasus, bukti A/B langsung).
Kelima file source sudah masuk target `gtarev` di `CMakeLists.txt`
(TERAMATI), jadi simbol `rev_` seharusnya tersedia tanpa perubahan
build selain menambah file adapter ke `native/tests/`.

## Hitungan

52 baris ledger = 52 fungsi unik (CNetworkPC C1/C2 satu alamat tapi
dua simbol, keduanya bisa dipanggil). Daftar klaim draft: 51 simbol
di 10 kasus; satu-satunya yang tidak diklaim `CBugstarInterface::D0`.

| Klasifikasi | CBug (17) | CNetworkPC (14) | CBugstarInterface (11) | CBugstarPC (3) | _JNIEnv (7) | Total |
|---|---|---|---|---|---|---|
| bisa-A/B-langsung | 17 | 13 | 9 | 1 | 7 | **47** |
| parsial | 0 | 1 | 1 | 2 | 0 | **4** |
| tidak-bisa | 0 | 0 | 1 | 0 | 0 | **1** |

Definisi sama seperti proposal platform/04: **langsung** = adapter
cukup dengan pola terbukti (objek buffer ter-prefill, fake vtable,
normalisasi pointer), tanpa data game/render/audio/jaringan nyata/JVM;
**parsial** = hanya sebagian jalur aman diisolasi atau observasinya
lemah, integrator memutuskan klaim `verified`-nya; **tidak-bisa** =
memanggilnya memang crash by design / tak terjangkau.

Temuan utama: kelompok ini jauh lebih ramah daripada dugaan awal
"network/bugstar stub, JNIEnv butuh JVM". CNetworkPC memang stub
konstanta, tetapi CBug adalah pembangun buffer murni, Bugstar
berbicara lewat vtable `CBugstarNetwork` yang bisa dipalsukan persis
seperti fake vtable test_events, dan ketujuh wrapper `_JNIEnv` hanya
meneruskan `va_list` ke slot tabel fungsi yang bisa dipalsukan —
JVM nyata tidak dibutuhkan untuk menguji seluruh badan fungsinya.

## Fakta kunci untuk adapter (TERAMATI dari source)

- **CBug** (`0x10` byte: `m_buff` @0, `m_buff_size` @8): tanpa
  global game, hanya `operator new[]/delete[]`, memset/memcpy/strlen/
  sprintf/vsprintf. Pesan = rangkaian record `{int32 id, uint32 size,
  payload}` tanpa NUL. Quirk: tiap append realokasi+salin penuh;
  string `strlen` byte saja; `SetPlatform/SetVersion/SetComponent`
  memformat unsigned dengan `"%d"` (>INT_MAX tercetak negatif);
  `SetSummary` vsprintf ke `char[2048]` tanpa batas;
  `ClearBugBuffer` tidak mereset `m_buff_size` bila `m_buff` null;
  `EndField`/`BeginCustomFieldData` kosong; `EndCustomFieldData`
  menambah 4 byte nol. Buffer tiap sisi dialokasi `operator new[]`
  sisi itu dan hanya dibebaskan `ClearBugBuffer` sisi itu — adapter
  tidak pernah free silang, alamat mentah tidak dibandingkan
  (null-ness + ukuran + isi byte saja).
- **CNetworkPC** (`0x8`, hanya vptr): ctor hanya menulis vptr,
  D1/D2 bare ret, D0 = operator delete, semua operasi return
  konstanta tanpa menyentuh argumen (`Connect` 0, `Disconnect` 1,
  `SendBytes/RecvBytes` 0, `_CheckError` 0, `Init/ShutdownNetwork`
  true). Satu-satunya state: static `sm_network_up`
  (`_ZN10CNetworkPC13sm_network_upE`, per-side seperti global lain;
  `rev_` di libdtrev). Quirk: ctor/Init/Shutdown tidak menyentuh
  flag; `SetNetworkUp` memasker `&1`, `IsNetworkUp` membaca byte
  mentah — poke `0x02/0xFF` ke byte-nya membedakan return mentah vs
  normalisasi bool, draft membandingkan return mentah dua sisi.
- **CBugstarInterface** (`0xE8`): abstrak (`ReadConfigData` murni).
  Ctor hanya menulis vptr + `m_network` (@8); `m_port` @0x10,
  `m_socket` @0x14, `m_method[10]` @0x18, `m_user_name[64]` @0x22,
  `m_target_name[64]` @0x62, `m_target_ip[64]` @0xA2 tak
  diinisialisasi. D1/D2/Init/Term kosong. D0 asli bare `brk #1`.
  Semua lalu lintas jaringan lewat vtable `CBugstarNetwork`:
  Connect +0x10, Disconnect +0x18, SendBytes +0x20, RecvBytes +0x28
  dari address point. `SendMsg` selalu return 0; Connect gagal =
  tak ada kirim/disconnect. `CreateBug` membangun pesan CBug utuh
  (owner, platform 1, produk "SA", X/Y/Z `%f`, grid, screenshot)
  lalu `SendMsg(MSG_BUG, …)` — byte kawatnya tertangkap penuh oleh
  fake. `ParseParameterLine` `puts()` dua kali, scan `':'` dan
  `'\n'` tanpa cek NUL/batas, hanya spasi `' '` dilewati sesudah
  `':'`, key tak dikenal = tak ada member berubah.
- **CBugstarPC** (`0xE8`, tanpa member sendiri): `Init` menulis
  `m_port=3490` lalu tail-call virtual `ReadConfigData` (slot 4,
  +0x20). `ReadConfigData` fopen `"bugstar.cnf"` relatif cwd,
  membaca tepat 4 baris ke buff heap 100 byte, tiap baris
  `ParseParameterLine` virtual (slot 5, +0x28), `'\n'` dipertahankan
  di baris. Quirk: buff dialokasi sebelum fopen dan bocor bila fopen
  gagal; tanpa cek EOF/batas. D0 = D2 basis + operator delete.
- **_JNIEnv** (`0x8`, `functions` @0): ketujuh wrapper identik
  bentuknya — bangun `va_list`, panggil slot `*V`, return apa adanya,
  tanpa null check. Offset slot TERAMATI: NewObjectV 0xE8,
  CallObjectMethodV 0x118, CallBooleanMethodV 0x130, CallIntMethodV
  0x190, CallFloatMethodV 0x1C0, CallVoidMethodV 0x1F0,
  CallStaticObjectMethodV 0x398. Tabel palsu 0x3A0 byte + stub
  pencatat mengekstrak `va_list` (pola campuran int/double/void*/
  long long, dan 12 int melewati register save area ke stack)
  menguji offset dispatch + penerusan argumen + return sekaligus.
- Normalisasi: vptr objek tidak pernah dibandingkan mentah (alamat
  vtable beda per sisi); objek dibandingkan dari offset 8. Fake
  network/tabel JNI yang sama dipakai dua sisi bergantian dengan log
  direset di antaranya, jadi log dibandingkan bitwise.
- `sprintf("%f")`/`vsprintf` dua sisi memakai libc proses yang sama,
  jadi byte hasil format harus identik persis, bukan toleransi float.

## bisa-A/B-langsung (47) — draft di 07-bug-network-jni.cpp

| Kasus draft | Fungsi | Rancangan input konkret |
|---|---|---|
| `bug_fields` (16) | AppendData, SetField, ClearBugBuffer, GetMessage, GetMessageSize, SetOwner, SetSeverity, SetProduct, SetPlatform, SetVersion, SetComponent, BeginField, EndField, BeginCustomFieldData, EndCustomFieldData, AddCustomFieldData | Urutan operasi sama ke objek segar `{nullptr,0}` dua sisi, bandingkan ukuran+isi pesan sesudah tiap langkah: payload biner ber-NUL, size 0, id −1/INT_MIN/17, string kosong & 4095 char, nilai unsigned {0,1,3490,INT_MAX,INT_MAX+1,UINT_MAX} untuk tiga setter `"%d"`, BeginField kosong, append 64 KiB, clear + double-clear, quirk clear `{nullptr,123}` (ukuran bertahan), GetMessage sentinel buatan. |
| `bug_summary` (1) | SetSummary | `"%s %d %.2f %x %% %c"`, teks polos, kosong, hasil 1000 char (`%01000d`, jauh di bawah 2048). Dipisah agar crash format tak menenggelamkan `bug_fields`. |
| `network_stub` (13) | C1, C2, D1, D2, SetNetworkUp, IsNetworkUp, InitNetwork, ShutdownNetwork, _CheckError, Connect, Disconnect, SendBytes, RecvBytes | Ctor di buffer pola 0xA5 (hanya qword vptr berubah), D1/D2 buffer utuh, byte `sm_network_up` di-seed {0,1,2,0xFF} + jalur Set/Is, Init/Shutdown dengan flag 0/1 (flag utuh), Connect (3490/ip, 0/nullptr, UINT_MAX), Disconnect {−1,0,7}, Send/Recv ukuran {0,32,ULONG_MAX} buffer utuh. Flag dipulihkan 0 sesudahnya. |
| `bugstar_interface` (9) | C2, D1, D2, Init, Term, ParseParameterLine, SendData, SendMsg, CreateBug | Fake `CBugstarNetwork` pencatat (Connect return terskrip 0/7). Ctor prefill + network sentinel/nullptr; D1/D2/Init/Term objek utuh; Parse 10 baris (4 key, key asing, value kosong, spasi ganda, tab tak dilewati, value method 15 char meluber deterministik ke `m_user_name`); SendData ukuran {0,13,64} = 3 SendBytes; SendMsg Connect {0,7}×msg {0,1000}; CreateBug 4 kombinasi koordinat/screenshot/Connect, byte kawat penuh dibandingkan. |
| `bugstarpc_init` (1) | CBugstarPC::Init | Fake vtable slot 4 pencatat: `m_port` jadi 3490, stub terpanggil sekali dengan `this` yang benar, sisa objek utuh. |
| `jni_dispatch` (7) | CallVoidMethod, CallBooleanMethod, CallIntMethod, CallObjectMethod, CallStaticObjectMethod, CallFloatMethod, NewObject | Tabel palsu + stub per slot; argumen campuran (42, 2.5, sentinel ptr, 0x1122334455667788, −7, 1.25) dan 12 int; return skrip termasuk jboolean mentah 0x02 dan float 6.25f; log (slot, env, obj/clazz, methodID, semua argumen terekstrak) dibandingkan bitwise. |

## parsial (4)

| Fungsi | Jalur aman di draft | Penghalang / kelemahan bukti |
|---|---|---|
| `CNetworkPC::D0` (`network_d0`) | Objek malloc 8 byte, D0, cek blok dipakai ulang malloc berikutnya (tcache LIFO). | Selain tidak-crash, reuse adalah satu-satunya observasi dan bergantung perilaku alokator; tak ada state lain yang bisa dibandingkan. |
| `CBugstarInterface::RecvData` (`bugstar_recvdata`) | Fake RecvBytes terskrip 4 skenario: size-word 0 (output utuh, 1 panggilan); n=16 trailing 0 (output tertimpa payload, urutan request 4/16/4); n=16 trailing ≠0 dengan payload[0:8]=pointer malloc pengorbanan (operator delete atasnya, output dinull-kan); n=4 trailing 0 (pointer tertimpa sebagian). Semua cabang kode terjangkau. | Kombinasi "payload normal + trailing ≠0" crash by design dua sisi (quirk: payload ditulis ke `data` sendiri, lalu `operator delete` atas 8 byte pertama payload sebagai pointer, dan delete-vs-new[] mismatch). Itu jalur yang sebenarnya dimaksudkan protokolnya, jadi klaim `verified` dari skenario terskrip adalah keputusan integrator. Alokasi `new char[n]` bocor di skenario trailing-0 (diterima, child fork sekali pakai). |
| `CBugstarPC::ReadConfigData` (`bugstarpc_readconfig`) | chdir ke temp dir di external files dir APK tes; file absen (tanpa Parse), 4 baris + baris ke-5 diabaikan, CRLF dipertahankan, baris kosong, baris 90 char; slot 5 fake pencatat baris. | <4 baris / baris terakhir tanpa `'\n'` = fgetc EOF menyimpan 0xFF tanpa henti melewati buff[100] (crash/hang by design); baris >100 char meluber heap; kebocoran buff saat fopen gagal tak teramati. Butuh cwd bisa ditulis: loader tidak chdir (TERAMATI `native/loader.cpp`), cwd proses aplikasi BELUM TERBUKTI — draft mkdtemp di `/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/` (path README) dan gagal tercatat bila tak bisa. Varian integrasi opsional: slot 5 diisi ParseParameterLine sisi masing-masing lalu bandingkan member hasil parse. |
| `CBugstarPC::D0` (`bugstarpc_d0`) | Objek malloc 0xE8 + cek malloc reuse, sama seperti `network_d0`. | Kelemahan bukti yang sama. |

## tidak-bisa (1)

| Fungsi | Alasan |
|---|---|
| `CBugstarInterface::D0` | Kelas abstrak: D0 asli bare `brk #1` (trap SIGTRAP, tak pernah terjangkau karena tipe dinamis tak mungkin persis CBugstarInterface), sedangkan D0 reversed hasil compiler hampir pasti memanggil operator delete dan berhasil. Memanggilnya membuktikan divergensi by-design, bukan kesetaraan; kasusnya akan tercatat crash. Bukti struktural (simbol ada dua sisi) adalah plafonnya. Jangan masukkan ke daftar klaim DT_TEST mana pun. |

## Kebutuhan data/state & risiko crash

- Data game: **tidak ada**. State yang dibutuhkan hanya: objek buffer
  ter-prefill deterministik, fake vtable `CBugstarNetwork` (6 slot),
  fake vtable CBugstarPC (slot 4/5), tabel `JNINativeInterface_`
  palsu 0x3A0 byte, byte `sm_network_up` per-side, dan satu direktori
  temp bisa-tulis untuk `bugstar.cnf` (hanya kasus ReadConfigData).
  Jaringan nyata, JVM, render, audio: tidak ada.
- Input yang **wajib dihindari** (crash/hang by design dua sisi,
  akan tercatat crash bukan fail): string nullptr ke setter CBug /
  grid / owner CreateBug; hasil SetSummary ≥2048 char; ParseParameterLine
  tanpa `':'` atau tanpa `'\n'`+NUL, key ≥100 char, value method
  sangat panjang (lewat 0xE8); `bugstar.cnf` <4 baris, tanpa newline
  akhir, atau baris >100 char; RecvData payload normal + trailing ≠0;
  `_JNIEnv` this/functions nullptr; D0 di objek stack/pool (wajib
  malloc); ClearBugBuffer atas `m_buff` yang bukan hasil new[] sisi
  itu (sentinel di draft sengaja tidak di-clear).
- Efek samping yang diterima: `puts()` ParseParameterLine ke stdout
  (2× per baris), kebocoran kecil yang memang quirk asli (buff
  ReadConfigData saat fopen gagal, alokasi RecvData trailing-0),
  `sm_network_up` dipulihkan ke 0 di akhir `network_stub`, cwd
  dipulihkan di akhir `bugstarpc_readconfig`.
- Risiko divergensi nyata yang mungkin ditemukan A/B (bukan cacat
  adapter): return mentah `IsNetworkUp` atas byte 2/0xFF (normalisasi
  bool compiler reversed vs ldrb asli), dan perilaku operator
  delete/new[] lintas sisi bila alokator libdtrev berbeda dari
  libGTASA — draft mengasumsikan alokator proses yang sama
  (INFERENSI dari pola test_events D0; BELUM TERBUKTI untuk kelompok
  ini sampai dijalankan).

## Catatan integrasi

1. Salin draft ke `device-test/native/tests/test_gameanim_bug.cpp`,
   ubah include menjadi `../framework.h`; `tools/gen_includes.py`
   memungut 10 kasus grup `gameanim` (51 simbol klaim).
2. Keputusan integrator: empat kasus parsial (`network_d0`,
   `bugstar_recvdata`, `bugstarpc_readconfig`, `bugstarpc_d0`) —
   pertahankan simbolnya di daftar DT_TEST (klaim verified dari
   jalur aman) atau keluarkan dari daftar sampai bukti jalur sisanya
   ada. `CBugstarInterface::D0` jangan pernah diklaim.
3. Verifikasi pertama di perangkat yang paling informatif:
   `bug_fields` + `jni_dispatch` (47 fungsi langsung bertumpu pada
   dua pola itu: buffer pesan dan fake dispatch), lalu
   `bugstar_interface` (fake network), terakhir kasus parsial
   (tergantung cwd bisa-tulis untuk ReadConfigData).
