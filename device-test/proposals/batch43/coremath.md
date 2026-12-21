# Batch43 coremath — akar crash bersama batch2/3/4/5_coremath

HEAD `78365c3`, verified 14.496/18.265. Host saja, tanpa ADB.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## Keadaan arsip (TERAMATI)

`batch2/3/4/5_coremath` terakhir jalan 2026-12-19 (batch34 +
58cd5be): semua case `crash signal 11`, termasuk
`*_diag_setup` (9/8/9/7 case). Sejak itu tidak pernah
di-rerun — batch39/40/42 hanya me-rerun `batch_coremath`
(0/7 crash → 1 pass/6 fail batch40 → 1/7 batch42 sesudah
ptrTag/hashNorm). Sisa terklaim per INVENTORY §3/§6.3:
batch2 36, batch3 60, batch4 77 (batch5 di luar tabel atas).

## Akar (TERAMATI kode + pola terbukti batch40)

Persis bug yang difix batch40 di `test_batch_coremath.cpp`,
belum pernah diport ke empat file saudaranya. Di
`test_batch{2,3,4,5}_coremath.cpp`:

```cpp
struct Global {
    const char* name; uintptr_t origAddr; size_t size;
    bool keep; /* revName di 3/4/5 */
    void* storage[2] = {nullptr, nullptr};
    bool shared = false;
    std::vector<unsigned char> saved[2] = {};   // <- biang
};
Global g_globals[] = { {"AudioEngine", 0xBB65F8, ...}, ... };
```

`saved[2]` + NSDMI membuat `Global` non-trivial, jadi tabel
`g_globals` (70/236/669/670 entri) dynamic-init di
`_GLOBAL__sub_I` TU itu dan jatuh di `.bss`.
`device-test/build_apk.sh` menjalankan `tools/neuter_init.py`
(semua `.init_array` libdtrev → `dt_noop`, ctor global game
tidak boleh jalan), jadi inisialisasi tabel tidak pernah
jalan: `name=nullptr`, `origAddr=size=0` untuk semua entri.
`setupCase` iterasi global pertama langsung
`std::string("rev_") + g.name` → `strlen(nullptr)` =
SIGSEGV deterministik sebelum save/patch/script mana pun;
diag ikut crash karena memanggil `setupCase` yang sama.
Satu akar menjelaskan crash-only penuh keempat grup —
bukan badan rev, bukan seed, bukan GOT.

Audit tabel file-scope lain di keempat file: hanya
`g_globals` + `g_sinks` yang terinisialisasi; `Sink` trivial
(semua pointer/char) sehingga const-init di `.data` aman.
Sisanya (`g_out`, `g_presets`, `g_hook`, …) zero-init `.bss`
= vector/string/function kosong valid. `Claim`/`Script`
lokal fungsi, init runtime normal.

## Fix (4 file coremath saja)

Pola persis batch40 `batch_coremath`, per file:

1. `Global` trivial/const-init: hapus `saved[2]` + semua
   NSDMI; `static_assert(is_trivially_copyable<Global>)`
   menjaga vector/string tidak masuk lagi. Buffer save
   dipisah ke `g_globalSaved[kNumGlobals][2]` (zero-init);
   `GlobalRestore` + loop save `setupCase` jadi index-based.
2. Fail-closed di loop global `setupCase`:
   `!g.name || !g.origAddr || !g.size` → fail terbaca,
   bukan crash `string + nullptr`.
3. Indeks GOT per DSO (`gotIndex`, pola batch40): setupCase
   lama memanggil `findGotSlots` ±645× (batch2: 70 global×3
   + 145 sink×±3) sampai ±2.000×+ (batch4/5), tiap kali
   dladdr + scan 26.710 reloc orig (PLTRELSZ 152.040 +
   RELASZ 489.000 byte, TERAMATI readelf lib samptest) /
   ±108 rb reloc rev + strcmp — risiko timeout 10 dtk/case
   begitu gerbang crash terbuka. Sekarang satu pass reloc
   per base DSO, lookup unordered_map; semantik slot persis
   sama (filter JUMP_SLOT/GLOB_DAT cluster C tetap). Cache
   function-local static (guard-init panggilan pertama,
   tidak kena neuter). `findGotSlotsCached` batch4/5 yang
   memo per-fnPtr (thrash antar-case) dihapus, call site
   jadi `findGotSlots`.
4. `GotPatch::apply` mprotect hanya halaman pemuat slot
   (dulu `ps+8` selalu menyentuh halaman berikut; gagal
   bila tak terpetakan) — pola batch_coremath.

Tidak menyentuh source rev: tidak ada bukti bug rev —
badan klaim belum pernah jalan sama sekali di grup ini.
ptrTag/hashNorm batch42 tidak diport: versi batch2–5 sudah
menormalisasi pointer (`hashNorm` via `ptrTag`, tag `F<i>+<off>`
konsisten dua sisi, tanpa literal model `FAB1` polos), jadi
fix `+0x0` batch_coremath tidak berlaku di sini.

## Verifikasi host (TERAMATI)

Compile TU NDK `aarch64-linux-android26-clang++ -O2
-std=c++17 -fPIC -c` keempat file: OK semua.
`llvm-readelf` atas `.o`: `g_globals` kini di `.data`
PROGBITS keempat file (batch2 3.920 B, batch3 15.104 B,
batch4 42.816 B, batch5 42.880 B) dengan `.rela.data`;
`g_globalSaved` di `.bss`. Sebelum fix tabel itu `.bss`
NOBITS (dynamic-init ter-neuter = nol). `_GLOBAL__sub_I`
masih ada untuk global zero-init lain, tidak lagi memuat
data tabel.

## Yang diharapkan terbuka (INFERENSI, BELUM TERBUKTI)

Rerun koordinator: `batch2_coremath batch3_coremath
batch4_coremath batch5_coremath` (regen `cases.inc` dulu
bila perlu). Harapan jujur meniru `batch_coremath` pasca-
batch40: crash setup hilang, diag pass, case jadi
fail-terbaca (firstFail log/state) dengan sebagian pass —
script grup ini belum pernah jalan, jadi angka pass tidak
bisa dijanjikan; pool sisa 36+60+77 (+batch5) baru bisa
ditriase dari firstFail lapis berikut. Bila masih crash,
checkpoint diag (`sebelum/sesudah setupCase`) melokalisasi
apakah crash pindah ke badan klaim/script.
