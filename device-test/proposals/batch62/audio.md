# Batch62 — AUDIO (audio15, HEAD 67acde9)

Basis TERAMATI: `~/workspace/gtasa-results/2026-12-22-batch61/audio15.jsonl`
= 301 case, 299 pass / 0 fail / 2 crash, 360 simbol
(358 pass / 2 crash). Ledger HEAD 67acde9: Audio
669/820 `verified`. Sisa audio15 tepat 2 crash, badan
sama 0x337A40:

- `wave15_audio_bank_2_0_w` — `CAEMP3BankLoader::~CAEMP3BankLoader` D1
- `wave15_audio_bank_2_1_w` — D2

Ped Service batch61 lulus (seed `m_pPed` terbukti).
Edit hanya `device-test/native/tests/test_wave15_audio.cpp`
+ berkas ini. Tanpa source/commit/perangkat. Tidak ada
bug source terbukti: disasm dtor orig 0x337A40 TERAMATI
urutan call persis rev source (kill=1, SemaphorePost,
ThreadWait, ThreadClose, SemaphoreDelete, bankIsLoading
loop, MutexDelete, CloseFile, zip/bankSlots dealloc,
tail ~CAEBankLoader), dan global plain orig resolve di
alamat header persis (loaderThread 0x8BE320,
loaderSemaphore 0x8BE328, killLoaderThread 0x8BE330,
loaderMutex 0x8BE368, soundInfoFile 0x8BE318; rev_
copies ada dan terpisah) — fallback alamat batch61
no-op, bukan akar.

## Akar crash batch61 + varian baru (mode 2 `_w`, case sama)

1. **Seed thread asli batch61 = jalur JNI.**
   Premis batch61 "wave23 WaitForExit sudah pass" SALAH:
   satu-satunya run tercatat `w23_wa09_channel_thread`
   crash (2026-12-19) dan kedua simbol WaitForExit masih
   `reversed`. TERAMATI disasm orig: `OS_ThreadLaunch`
   (0x321B78) pthread_create entry `NVThreadSpawnProc`
   (0x332040); untuk nama non-kosong ia memanggil
   `NVThreadGetCurrentJNIEnv`, lalu
   `pthread_getspecific` dan langsung deref hasilnya
   sebagai JNIEnv vtable (`ldr x8,[x22]`, 0x332080)
   tanpa cek null. Di forked child harness JNIEnv
   spesifik itu tidak valid → INFERENSI akar crash
   batch61 (thread seed mati sebelum/saat join, atau
   Launch sendiri). BELUM TERBUKTI titik persisnya;
   yang pasti jalur Launch asli belum pernah terbukti
   di harness ini.
   Varian batch62: **handle fabrikasi**, tanpa
   OS_ThreadLaunch. Dtor hanya butuh
   `OS_ThreadWait` = pthread_join(tid di +0x28) dan
   `OS_ThreadClose` = pthread_attr_destroy(attr di
   +0x30) + free(handle) (layout ANDThreadHandle
   TERAMATI `L39AndFileThread.h`, malloc 0x70, attr
   bionic 56 B pas 0x30..0x68). Seed membuat blok
   0x70 itu persis: nama "dtloader", data null (Wait/
   Close tidak menyentuhnya), attr di-init di tempat,
   tid dari pthread_create polos trivial yang langsung
   selesai. Tidak ada NV/JNI/schedparam/setname.
2. **Set handle terpisah per sisi.** Batch61 satu set
   thr/sem/mtx yang sama di global orig+rev, diandalkan
   reseed sebelum sisi rev. Sekarang set orig dan set
   rev dibuat terpisah tiap seed, jadi tidak ada handle
   yang bisa di-close/delete dua kali walau global
   alias. Harga jujur: set sisi-lawan dari seed pertama
   bocor tak terpakai (pthread selesai tak ter-join +
   blok sem/mtx; terbatas 3 tuple, forked child).
   Semaphore+mutex tetap handle asli orig-created.
3. **`killLoaderThread` ditulis 1 byte.** Seed/restore
   lama menulis void* (8 B) menimpa bool + 7 byte
   sesudahnya: di orig itu padding sebelum lastZIP
   (0x8BE338), tapi tetangga BSS rev urutan linker.
   Sekarang save/nol/restore index kill tepat 1 byte.
   Berlaku semua case `_v/_w` (lebih aman; risiko
   regresi hanya bila case lulus bergantung pada
   penol-an 7 byte tetangga itu — tidak ada pembaca
   yang diketahui).

Sisa jalur dtor tidak berubah dan sudah terhitung:
soundInfoFile 0 (`OS_FileClose` null-check TERAMATI),
bankIsLoading 0, zipFiles/bankSlots kosong,
m_bInitialised 0.

## Plafon rerun batch62

2 case crash → pass berarti audio15 **360/360** dan
Audio 669 → **671/820 verified** (2 simbol D1/D2 satu
badan). Itu plafon slice ini: audit batch61 (0 simbol
audio `reversed` belum terklaim; sisa 151 semuanya
terklaim wave lain, veto/crash di luar audio15) tidak
berubah oleh batch ini, tidak ada case duplikat/veto
baru ditambahkan, tidak ada fix source (tidak ada bug
source terbukti).

## Verifikasi host

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra
  test_wave15_audio.cpp` lolos (warning cast FnV lama).
- NDK `aarch64-linux-android26-clang++ -std=c++17
  -fsyntax-only -Wall -Wextra` lolos exit 0.
- Simulasi host primitif handle fabrikasi: 12 handle
  join(tid+0x28)+attr_destroy(+0x30)+free semua 0;
  sizeof(pthread_t)=8, sizeof(pthread_attr_t)=56.
- BELUM TERBUKTI di perangkat: pass `_w` kedua case
  menunggu rerun batch62 koordinator. Risiko sisa:
  bila crash ternyata di SemaphoreDelete/MutexDelete/
  CloseFile(0) (belum pernah terlewati di case ini —
  batch60 mati di ThreadClose(null) sebelum ketiganya,
  batch61 INFERENSI mati di thread seed), crash
  berulang dan titik itu jadi tersangka berikutnya;
  varian ini mengeliminasi kelas thread/JNI dan
  double-close, bukan ketiganya.
