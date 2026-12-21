# Batch61 — AUDIO (audio15, HEAD cef0446)

Basis TERAMATI: `~/workspace/gtasa-results/2026-12-22-batch60/audio15.jsonl`
= 301 case, 298 pass / 0 fail / 3 crash, 360 simbol.
Ledger sudah menerapkan batch60: 357/360 simbol audio15
`verified`; sisa tepat 3 crash:

- `wave15_audio_bank_2_0_w` — `CAEMP3BankLoader::~CAEMP3BankLoader` D1
- `wave15_audio_bank_2_1_w` — D2 (alias badan sama 0x337A40)
- `wave15_audio_ped_2_1_w` — `CAEPedAudioEntity::Service`

Edit hanya `device-test/native/tests/test_wave15_audio.cpp`
+ berkas ini. Tanpa source/commit/perangkat. Tidak ada
bug source terbukti; ketiga crash adalah celah fixture.

## Akar crash + seed baru (mode 2 `_w`, case sama)

1. **Bank-loader dtor: `OS_ThreadClose(nullptr)` deref.**
   Batch60 men-seed semaphore+mutex asli segar tapi
   `loaderThread` dibiarkan null dengan asumsi aman.
   TERAMATI source library (`L39AndFileThread.cpp`):
   `OS_ThreadWait(nullptr)` null-safe (return 0), tetapi
   `OS_ThreadClose` langsung
   `pthread_attr_destroy(&h->attr); free(h)` tanpa cek —
   null = segfault. Sisa jalur dtor aman di state kosong
   `_w`: `bankIsLoading=0`, `zipFiles`/`bankSlots` kosong,
   base `m_bInitialised=0` (tidak free apa pun),
   `CFileMgr::CloseFile(0)` → `OS_FileClose` null-check
   TERAMATI, `OS_MutexDelete`/`OS_SemaphoreDelete` pada
   handle asli segar.
   Seed: sebelum tiap sisi, `loaderThread` diisi thread
   asli trivial yang langsung selesai via
   `OS_ThreadLaunch` orig (mangled
   `_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority`,
   argumen pola wave23 WaitForExit yang sudah pass:
   stack 0, a 0, prioritas 0). Dtor men-join + menutupnya;
   seed diulang sebelum sisi rev, jadi penutupan orig
   tidak mengganggu rev. 3 tuple × 2 sisi = 6 thread
   trivial per case.
2. **Loader globals orig: fallback alamat.**
   Nama polos (`loaderThread` dkk) di-`dlsym`; bila salah
   satu gagal resolve di orig, dtor akan jalan melawan
   loader HIDUP (kill/wait/close/delete/CloseFile global
   asli) sementara copy rev tetap null — jalur crash
   kedua yang mungkin (BELUM TERBUKTI mana yang terjadi
   di batch60). Sekarang: bila ada yang null, alamat
   dihitung dari ptr D1 orig − 0x337A40 (alamat ledger)
   + alamat global TERAMATI (`AEMP3BankLoader.h`, cocok
   `test_batch_audio` GlobalDef): thread 0x8BE320,
   semaphore 0x8BE328, mutex 0x8BE368, soundInfoFile
   0x8BE318, killLoaderThread 0x8BE330. No-op bila nama
   polos resolve; nilai orig tetap disimpan/dipulihkan
   sesudah case seperti sebelumnya.
3. **Ped Service: `intelligence->m_pPed` null.**
   Asumsi batch60 "vtable rekaman `IsPlayer()` = 0" salah:
   `CPed::IsPlayer` non-virtual, membaca
   `m_nPedType+0x720` (TERAMATI `Ped.h`/`Ped.cpp`); arena
   ped type 0 = player, jadi Service masuk jalur player
   penuh. Di sana `GetUsingParachute()` membaca
   `m_pPed+0x00` dari intelligence di ped+0x538 (arena
   +0x1800, zeroed) → deref null = crash batch60.
   Seed khusus case ini (mode 2): intelligence `m_pPed`
   (+0x1800) menunjuk balik arena ped (+0x1000). Weapon
   slot 0 type 0 ≠ 46 → bukan parasut. Sisa jalur
   terhitung dari source: attached null, ped+0x585=0
   (active), ped+0x54C=0 ≠ 50, velocity 0 → volume
   −16 + 20·AudioLog10(0)=−116 target, current 0 → −2,
   `PlayShirtFlap(−2, 0.8)` — rantai twin-loop yang sama
   dengan `ped_1_5_w` PlayShirtFlap yang sudah pass
   batch60 (tuple volume 0/1/−1). Jadi domain `_w`
   sekarang jalur player diam (speed 0), bukan return
   awal; jalur parasut/kendaraan (ped+0x54C=50) tidak
   terlatih.

## Audit simbol audio belum terklaim

TERAMATI ledger HEAD cef0446: subsystem Audio 820 simbol,
667 `verified`, 153 `reversed`. Parse semua `DT_TEST(...)`
di `device-test/native/tests/*.cpp`: **0 simbol audio
`reversed` yang belum terklaim** — 153 semuanya sudah
punya case di wave lain (batch_audio/wave20/wave23/dll)
dan tetap `reversed` karena veto/crash di sana, di luar
slice audio15. 3 crash di atas hanya terklaim di berkas
ini. Tidak ada case duplikat yang ditambahkan.

Plafon rerun batch61: 3 case crash → pass berarti
audio15 **360/360** dan Audio 667 → **670/820 verified**
(3 simbol; D1/D2 dua simbol satu badan). Case lain tidak
berubah: seed baru hanya aktif untuk 3 simbol ini
(thread launch + intelligence `m_pPed`), kecuali
fallback alamat loader-global yang no-op bila nama polos
resolve dan selain itu hanya men-seed orig simetris
dengan rev yang sudah di-null-kan sejak batch59 `_v`.

## Verifikasi host

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra
  test_wave15_audio.cpp` lolos (warning cast FnV lama,
  bukan dari edit ini).
- NDK `aarch64-linux-android26-clang++ -std=c++17
  -fsyntax-only -Wall -Wextra` juga lolos (exit 0).
- BELUM TERBUKTI di perangkat: pass `_w` ketiga case
  menunggu rerun batch61 oleh koordinator. Risiko sisa:
  `OS_ThreadLaunch` argumen pola wave23 diasumsikan sama
  di konteks ini; bila `g_threadLaunch` gagal resolve,
  thread tetap null dan crash lama berulang (terlihat
  sebagai crash, bukan fail diam).
