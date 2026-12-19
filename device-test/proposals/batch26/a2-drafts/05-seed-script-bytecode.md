# Draft S7 langkah 3b — seed satu lane script: bytecode minimal CRunningScript/CTheScripts

**Status: DRAFT, BELUM DITERAPKAN.** Worker batch26, HEAD `8ca9e6d`.
Tidak ada adapter/source diubah. Sumber: `batch24/remaining-queue.md`
§S7 + `batch21/a2-hud-platform-rw.md` §2.2.2/§4 langkah 3/§5.
Target: CRunningScript 15 + CTheScripts 13 di A2 platform
(`test_wave15_save.cpp` keluarga script; subsistem ledger
Platform/SaveLoad tumpang tindih, hitung batch21 §1).

## Pemicu aktivasi

1. Run save `_w` (59 case) selesai, **dan**
2. ProcessCommands*/ProcessOneCommand atau tabel CTheScripts
   masih never-pass / hanya terlatih jalur empty-not-found.

Bytecode yang ditulis sebelum `_w` terbukti menumpuk tebakan di
atas seeding tabel yang belum run.

## Keadaan di HEAD ini (TERAMATI, baca kode + header fixture)

- `test_wave15_save.cpp` header: CRunningScript mendapat Base/PC
  menunjuk buffer bytecode kosong, `bActive=0` — opcode 0 saja;
  ProcessCommands* dispatch pada command id kecil 0/1/2.
  Preset di kode: Base +0x18, PC +0x20 → bytecode kosong,
  bActive +0x114 tetap 0.
- Tabel CTheScripts di `kGlobs` ter-nol per sisi (ScriptsArray
  96×0x130, pActiveScripts/pIdleScripts, ScriptSpace 339000
  seed-only snap=false, LocalVariablesForCurrentMission 4096,
  MissionCleanUp, StuckCars, ScriptsForBrains, StreamedScripts,
  dll.); `_w` menambah sentinel (connect-LOD handleA=-1,
  anim-group model=-1, waiting-brain/brain index=-1,
  streamed-script memory → bytecode kosong, idle list →
  ScriptsArray[0]).
- ScriptParams 0x200 seed 118 hanya di variant (lihat draft 01).
- Nilai opcode/operand sah **tidak** dikutip di draft ini:
  worker ini tidak membaca tabel opcode dari source reversed.
  Mengarang nomor opcode di draft = fixture mengukur karangan.

## Draft patch (varian baru; jalur opcode-0 lama utuh)

```cpp
// DRAFT script (test_wave15_save.cpp), varian baru g_mode >= 3
// (atau mode final integrator), per keluarga command:
// 1) Tabel bytecode minimal dibangun DARI source reversed saat
//    tempel: baca switch ProcessOneCommand/ProcessCommands*
//    keluarga target, pilih SATU opcode nyata per keluarga yang
//    badannya hanya menyentuh ScriptParams/tabel CTheScripts
//    (tanpa file/audio/render/entity hidup), catat format
//    operand-nya (tipe + ukuran) dari badan pembaca operand.
//    Opcode yang mencapai file/audio/render tetap dikecualikan
//    (batch21 §5), dicatat alasannya per opcode.
// 2) Seed per sisi identik:
//      bytecode[side] = { opcode, operand valid...,
//                         opcode terminator keluarga itu };
//      self.Base(+0x18) = bytecode; self.PC(+0x20) = bytecode;
//      self.bActive(+0x114) = 1;
//      ScriptParams di-seed pola draft 01 (seed ulang per sisi);
//      tabel CTheScripts pola kGlobs + sentinel _w yang sudah ada.
// 3) Panggil orig, snapshot: return, self head, PC offset
//    (PC-Base, BUKAN pointer mentah), ScriptParams 0x200,
//    ScriptsArray[0] head + pActive/pIdle lane.
//    Seed ulang penuh, panggil rev, snapshot sama, bandingkan.
// 4) Satu opcode per iterasi/case varian. Operand sweep hanya
//    sesudah opcode dasar lulus (satu dimensi: nilai operand).
// 5) ScriptSpace tetap seed-only; bila opcode menulis ScriptSpace,
//    snapshot jendela yang ditulis saja (offset+ukuran dari
//    badan), jangan bandingkan 339000 byte bersama antar sisi
//    tanpa seed ulang -- itu global bersama draft 01.
```

Batas jujur: satu opcode per keluarga membuktikan dispatch +
operand parsing + mutasi tabel keluarga itu, bukan interpreter
penuh/misi hidup. Pass tidak dikreditkan melebihi opcode yang
dijalankan; notes ledger menyebut opcode per simbol.

## Yang sengaja tidak di-draft

- Bytecode misi asli / LoadMissionScript (gate file hidup).
- Opcode yang spawn entity, main audio, render, atau baca file.
- Mengubah preset opcode-0/`bActive=0` yang riwayat run-nya ada.
- Nomor opcode contoh: sengaja kosong sampai dibaca dari source.

## Verifikasi wajib sebelum tempel

1. Opcode + format operand dari badan reversed
   ProcessOneCommand keluarga target, dicatat file:simbol-nya di
   komentar patch; cocokkan dengan disasm bila ragu (preseden
   CTask::CreateTask §3 batch21: cek, jangan ubah sebelum bukti).
2. Offset Base/PC/bActive (+0x18/+0x20/+0x114) cocok DWARF.
3. Terminator sah agar PC tidak jalan keluar buffer; buffer
   bytecode per sisi terpisah, ukuran tetap, poison ekor pola
   `poisonStackHeap` agar baca-lewat deterministik.
4. Host build + ctest hijau; mode lama tidak berubah.

## Risiko

Opcode terpilih ternyata mencapai state hidup tak terduga →
crash fixture, bukan vonis. Operand tidak valid → jalur error
kedua sisi sama-sama menolak (pass lemah empty-state); karena itu
operand harus valid menurut badan pembacanya dan snapshot wajib
menunjukkan mutasi yang diharapkan opcode itu, bukan hanya
return sama.
