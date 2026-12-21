# Batch64 DORMAN — pensiun veto wave25 (teks dihapus), chat clear-slot, fire sink 27

Basis HEAD `acce3f9` (verified 15.890/18.265), hasil batch63
`~/workspace/gtasa-results/2026-12-22-batch63/` + ekor
`device-test/RESULTS.md` (events 75/78, models 23/25).
Worker ini hanya mengedit file slice dorman/events/models:
`device-test/native/tests/test_batch61_unclaimed.cpp`,
seksi events/models `device-test/native/tests/test_wave25.cpp`
(3 case veto), `source/game/Events/EventHandler.cpp`
(1 fungsi), + proposal ini. Tidak commit/push/ADB/perangkat/
build APK/file bersama/samptest (disasm baca saja dari lib
lokal; hash beda dari target terkunci, alamat simbol sama
persis ledger, hanya struktur yang dipakai). `cases.inc`
regen integrator. Label: TERAMATI = baca/hitung langsung;
INFERENSI = penilaian akar; BELUM TERBUKTI = menunggu rerun
perangkat koordinator. Tidak ada klaim verified dari slice
ini.

## 1. Rekonsiliasi batch63 (TERAMATI)

| grup | hasil batch63 | sisa |
|---|---|---|
| events | 75 pass / 3 fail: `b63_ev_chat_partner` (checks 12, failures 2), `b63_ev_fire_nearby` (checks 5, failures 3, firstFail slot GOT orig ExtinguishFires), `events_compute_simple` "case symbol missing" | 23 simbol reversed, 21 case-nya sudah pass |
| models | 23 pass / 2 fail, keduanya "case symbol missing" (`models_max_passengers`, `models_material_atomic_cb`); 6 case `b62_models_*` pass semua (max_passengers 22 skenario diskriminator pass = mekanisme slot-posisi batch63 §4 yang benar; move_objects 46 checks pass) | 10 simbol reversed, semua case-nya sudah pass |
| tasks/core15/fx_wave5/wave15/wave23/ped_wave13 | 223/318/156/503/10/493 pass semua, 0 simbol reversed terklaim | 0 — tidak ada case dorman berikutnya |

Frontier dorman persis **33 simbol reversed** yang sama
(23 Compute*Response + 10 models), semuanya masih `reversed`
di ledger HEAD walau 31 di antaranya case-nya pass batch63 —
ter-veto §2. 29 simbol tak terklaim (audit batch61) tetap
tanpa jalan A/B jujur; plafon klaim tetap 18.236/18.265,
delta klaim slice ini +0.

## 2. Veto lama — akar & pensiun (TERAMATI)

Pensiun batch62 hanya memagari 3 case lama wave25 dengan
`#if 0`, tetapi `gen_includes.py` memindai `DT_TEST(...)`
dengan regex teks murni tanpa peduli preprocessor — jadi
ketiganya tetap terdaftar di `cases.inc`, jalan di perangkat
sebagai fail "case symbol missing" (badan case tidak
ter-compile), dan `apply_verified.py --veto` memveto seluruh
33 simbol dorman. Itu sebabnya dorman menyumbang 0 ke
kenaikan batch63 (+26 semua slice lain) walau 21 events +
6 models case pass. Pola yang sama sudah dicatat slice
animation/renderware batch63 (case dihapus teksnya, bukan
dipagari).

Fix batch64: teks 3 case dihapus outright dari
`test_wave25.cpp` — `events_compute_simple` (23 simbol),
`models_max_passengers` (1), `models_material_atomic_cb`
(9) — diganti komentar pensiun tanpa pola makro case.
Helper fixture seksinya dibiarkan (sudah tak terpakai sejak
pagar batch62, syntax tetap lolos). Klaim 33 simbol tetap
hidup lewat `b63_ev_*` (23) + `b62_models_*` (6 case,
10 simbol). Scan regex read-only sesudah edit: 3 nama veto
hilang, 23 `b63_ev_*` + 6 `b62_models_*` utuh, tanpa nama
case duplikat. (Scan total 14.611 termasuk edit slice lain
yang berjalan paralel; bukan angka final integrator.)

## 3. Chat partner fail 2 — akar source & fix (TERAMATI disasm)

firstFail: skrip "chat sudah ada task" orig `slot64=null`,
rev `slot64=sentinel` (slot64 = `m_pTaskEventResponse`
+0x40). Fail kedua tanpa label (hanya firstFail tersimpan)
adalah skrip berikutnya, "chat partner null", mekanisme
sama — terkonfirmasi disasm orig `ComputeChatPartnerResponse`
0x45605C (decode manual):

- 0x456070 `cbz x1` (event null) → epilogue 0x4560E0,
  slot **tidak** dikosongkan.
- 0x456074 `ldr x20,[x1,#0x10]` (partner); 0x456078
  `cbz x20` → 0x456094 `str xzr,[x19,#0x40]`.
- FindTaskByType PLT 0x228E20; 0x456090 `cbz x0` → jalur
  buat task 0x45609C; selain itu jatuh ke store xzr yang
  sama 0x456094.

Jadi orig mengosongkan `m_pTaskEventResponse` saat partner
null **dan** saat task chat sudah ada; rev lama return
tanpa mengosongkan di kedua cabang. Fix source
`EventHandler.cpp`: kedua cabang digabung
(`!partner || FindTaskByType(...)` → slot = nullptr,
return; short-circuit menjaga FindTaskByType tidak dipanggil
saat partner null, sesuai orig + model absen skrip).
Ekspektasi test diperbaiki `slot64=null` di kedua skrip,
plus skenario baru "chat event null" (slot tetap sentinel)
sebagai diskriminator terhadap clear-di-awal. BELUM
TERBUKTI rerun.

## 4. Fire nearby fail 3 — nama sink salah panjang (TERAMATI)

checks 5 = 2 sink × 2 sisi + 1 cek gabungan; failures 3 =
slot ExtinguishFires hilang di orig **dan** rev + cek
gabungan. Akar: tabel sink menulis
`_ZN25CTaskComplexExtinguishFiresC1Ev`, padahal nama kelas
`CTaskComplexExtinguishFires` itu 27 huruf — mangling benar
`_ZN27...C1Ev`/`C2Ev` (cocok asm label source
`EventHandler.cpp:165`, dynsym orig C1/C2 di 0x666554, dan
relokasi `.rela.plt` GOT 0x847AB8 yang dituju PLT 0x22D410
dari badan orig 0x459934). Fix: nama sink + alt 25 → 27.
Sisi rev: ctor terdefinisi di source rev
(`TaskComplexExtinguishFires.cpp:112`), jadi slot
`rev__ZN27...` memang jalur patch yang benar. Sesudah fix,
3 skrip lama jalan: taskType 200 → slot null, 0x25C →
NewTask(0x20)+ExtinguishCtor+slot arena0, asing → sentinel.
BELUM TERBUKTI rerun (badan aktif belum pernah teramati
lewat recorder).

## 5. Delta & ekspektasi

- Plafon klaim: **18.236/18.265 (tetap, +0)**; case
  events −1 veto, models −2 veto, chat +1 skenario di case
  yang sama.
- Plafon verified bila rerun pass: **+33** dari slice ini
  (31 yang case-nya sudah pass batch63 sesudah veto §2
  pensiun + chat + fire sesudah fix §3–4), menutup frontier
  dorman events/models seluruhnya. Sesudah itu grup dorman
  tuntas; sisa reversed hanya frontier slice lain + 29 tak
  terklaim.
- Verifikasi lokal: syntax-check host `g++ -fsyntax-only
  -std=c++17 -Wall -Wextra` lolos untuk
  `test_batch61_unclaimed.cpp`, `test_wave25.cpp` (2 warning
  cast lama seksi lib01, bukan seksi ini), dan
  `source/game/Events/EventHandler.cpp`; scan case read-only
  §2. BELUM TERBUKTI: belum build APK/rerun perangkat,
  `cases.inc` belum diregen (integrator).
- Risiko: (a) fire badan aktif pertama kali jalan lewat
  recorder — sink tambahan tak terduga di badan orig/rev
  akan muncul sebagai log beda berlabel, bukan crash;
  (b) fix chat menyentuh source bersama keluarga events,
  tetapi satu-satunya case yang mengklaim
  ComputeChatPartnerResponse adalah `b63_ev_chat_partner`
  (grep tests), dan perubahan persis meniru store orig;
  (c) penghapusan teks wave25 menghilangkan badan case lama
  dari repo kerja — klaim + riwayatnya tetap di git dan
  proposal batch62/63, tidak ada simbol kehilangan klaim.
