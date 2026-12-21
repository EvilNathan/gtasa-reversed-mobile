// Batch61 slice PED/CORE — audit simbol belum verified yang belum
// terklaim case mana pun (HEAD cef0446, sesudah batch60).
//
// Hasil audit (rincian per simbol:
// device-test/proposals/batch61/unclaimed.md): plafon klaim
// 18.236/18.265 terkonfirmasi; 29 baris sisa semuanya status
// `reversed`, scope game, total 504 byte, dan TIDAK SATU PUN bisa
// dibuatkan case A/B jujur yang aman di-seed:
//
//   - 27 fragmen e843419@... (8B): bukan fungsi — 1 instruksi
//     load/store terdisplace + `b` kembali ke tengah fungsi induk;
//     operand register adalah state hidup di titik sisip (termasuk
//     callee-saved x20/x21/x25/s11), hasil tidak kembali di x0/s0.
//     Badan rev sengaja berakhir `ret`, jadi kontrak panggil kedua
//     sisi berbeda; memanggil fragmen asli sebagai fungsi melompat
//     ke tengah induk dengan register sampah. Diagnostik identitas
//     kata-pertama tanpa klaim sudah ada
//     (dropped_w20_e843_insn_identity, test_wave20.cpp) dengan
//     catatan eksplisit tidak boleh menaikkan verified.
//   - _Z10IdleThreadPv (0x4D7B84, 4B): satu instruksi `b .`,
//     tak pernah kembali, tanpa sink/store/return; oracle
//     PC/timeout hanya membuktikan "belum kembali", bukan isi badan.
//   - _ZN11CPlayerSkin22RenderFrontendSkinEditEv (0x6D5A64, 284B):
//     selalu deref alamat 0x8 sebelum sink apa pun (quirk clump
//     null +0x8); alamat 0x8 tidak bisa di-seed fabrikasi, oracle
//     SIGSEGV hanya membuktikan crash awal dan badan substantif
//     tak pernah terlatih di kedua sisi.
//
// Karena itu file ini SENGAJA tanpa DT_TEST dan tanpa klaim simbol:
// mengklaim dari cek identitas/crash/timeout = verified melebihi
// bukti. Registrasi: tidak perlu manual — gen_includes.py dan
// build_apk.sh sama-sama glob native/tests/*.cpp, jadi file ini
// otomatis terkompilasi (TU kosong) dan menyumbang 0 case/0 klaim;
// tidak ada file bersama yang perlu diedit koordinator. Bila
// koordinator lebih suka tidak ada TU kosong, file ini aman
// dihapus tanpa mengubah hitungan apa pun — proposalnya yang
// menjadi catatan audit.
//
// Jalan sah menaikkan 29 ini bukan adapter baru, melainkan
// keputusan kebijakan reklasifikasi baris non-fungsi/mustahil di
// ledger (di luar slice ini); lihat proposal §4.
#include "../framework.h"

namespace batch61_unclaimed {

// Penanda TU kosong yang disengaja; bukan case, tidak terdaftar,
// tidak mengklaim simbol apa pun.
[[maybe_unused]] constexpr int kClaimedSymbols = 0;

} // namespace batch61_unclaimed
