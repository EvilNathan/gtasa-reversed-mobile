# Draft S7 langkah 2b — global bersama `_rxPipelineGlobalsOffset` / `_rxExecCtxGlobal` (RW)

**Status: DRAFT, BELUM DITERAPKAN.** Worker batch26, HEAD `8ca9e6d`.
Tidak ada adapter/source diubah. Sumber: `batch24/remaining-queue.md`
§S7 + `batch21/a2-hud-platform-rw.md` §2.3.3/§4 langkah 2/§5.
BELUM TERBUKTI semua; siap tempel hanya sesudah diag s19 + wave15.

## Pemicu aktivasi

1. Diag s19 membuktikan akar RpWorldCreate (WorldOpen rev gagal
   atau fabrikasi world-globals yang menyelamatkan), **dan**
2. run wave15 berikutnya menunjukkan fail/crash per-keluarga yang
   berubah menurut urutan entry atau diff di lane offset pipeline,
   yang menunjuk dua global ini — bukan sekadar entry masih crash
   di setup.

Bila s19 menunjukkan WorldOpen rev tetap gagal dan fabrikasi belum
cukup, draft ini **bukan** langkah berikutnya: 325 simbol masih di
belakang akar setup (§2.3.1 batch21), dan me-reset offset tidak
membuka apa pun.

## Keadaan di HEAD ini (TERAMATI, baca kode + header fixture)

- Header `test_wave15_rw.cpp`: setiap extern di rantai
  WorldOpen/pipeline terdefinisi rev **kecuali**
  `_rxPipelineGlobalsOffset`/`_rxExecCtxGlobal`; referensi rev
  mengikat global original yang sama untuk kedua sisi. Nilai offset
  sama kedua sisi, jadi bukan crash-nya sendiri (INFERENSI header).
- Fabrikasi world-globals + diag s19 sudah tertulis (wave20,
  belum run): `RwFreeListCreate(0x20,8,4)` + list kosong
  self-linked di `eng+kOffWorld` (`kOffWorld = 0x28C0`), crumb
  `world-globals-fabricated`.
- Batch25 menambah probe pool CTxdStore + snapshot heap create di
  file yang sama (S4) — draft ini tidak menyentuh probe itu.
- Ukuran/tipe kedua global **tidak** dikutip di draft ini: belum
  diverifikasi worker ini ke DWARF/nm. Jangan tempel tanpa itu.

## Draft patch (varian baru saja; fixture wave15 yang di-run utuh)

```cpp
// DRAFT RW (test_wave15_rw.cpp), di jalur seed per sisi yang sudah
// ada (seed -> orig -> snapshot -> seed ulang -> rev):
//
// struct SharedRxGlob { const char* sym; size_t n; };
// // n dari DWARF/nm saat tempel; offset adalah skalar, exec-ctx
// // kemungkinan pointer/offset -- verifikasi, jangan asumsikan.
// const SharedRxGlob kSharedRx[] = {
//     {"_rxPipelineGlobalsOffset", /*n*/ 0},
//     {"_rxExecCtxGlobal",         /*n*/ 0},
// };
//
// Per entry, varian baru saja:
//   saveSharedRx();            // sekali, sebelum sisi orig
//   seedSharedRx(savedValue);  // nilai awal identik kedua sisi:
//                              // nilai tersimpan, BUKAN nol, kecuali
//                              // terbukti nol adalah state sah
//                              // (offset pipeline nol hampir pasti
//                              // menunjuk globals yang salah)
//   callOrig(); snapO = snapshotSharedRx();
//   seedSharedRx(savedValue);  // seed ulang: mutasi orig tidak
//                              // boleh terlihat rev
//   callRev();  snapR = snapshotSharedRx();
//   expectEq(snapO, snapR);
//   restoreSharedRx();         // sesudah entry, nilai proses utuh
//
// Catat crumb("shared-rx") per entry. Bila snapO != snapR hanya di
// lane ini, itu kandidat deviasi nyata atau seed salah -- triase
// dari log, jangan mask lane-nya.
```

Catatan jujur: karena kedua sisi berbagi salinan yang sama,
snapshot yang dibandingkan adalah mutasi tiap sisi atas salinan
bersama sesudah seed ulang — itu mengukur perilaku badan terhadap
offset, bukan membuktikan offset rev benar (offset rev memang
tidak ada; yang dipakai offset original). Pass lewat jalur ini
wajib notes ledger eksplisit, pola yang sama dengan fabrikasi
world-globals (§3 batch21).

## Yang sengaja tidak di-draft

- Mendefinisikan salinan rev kedua global ini di source/adapter
  agar "punya sendiri": mengubah yang diukur dan bisa menutupi
  deviasi pipeline-open rev-only yang justru mau didiskriminasi
  s19.
- Mengubah fabrikasi world-globals/diag s19 sebelum hasil run-nya
  ada.
- Mask lane offset pada snapshot.

## Verifikasi wajib sebelum tempel

1. `nm` kedua .so: konfirmasi kedua simbol hanya ada di original
   dan referensi rev mengikat ke sana; ukuran + tipe dari DWARF.
2. Baca badan reversed yang membaca kedua global (pipeline
   open/exec) untuk menentukan nilai seed sah; nilai tersimpan
   proses adalah default draft, nol hanya bila terbukti sah.
3. Cek tidak ada overlap dengan offset fabrikasi modul yang sudah
   ada (`kOffWorld`/`kOffPipe` dst. + spacing rw2) — pelajaran
   §2.3.2 batch21.
4. Host build + ctest hijau; entry wave15 lama tidak berubah.

## Risiko

Seed nilai salah = crash baru yang tidak terpisahkan dari akar
RpWorldCreate; karena itu pemicu mensyaratkan s19 selesai dulu.
INFERENSI: payoff interpretabilitas per keluarga plugin sesudah
setup terbuka, bukan pembuka 325 simbol itu sendiri.
