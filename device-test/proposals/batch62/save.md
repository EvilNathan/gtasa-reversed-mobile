# Batch62 — SAVE (save_wave15)

Basis: HEAD `67acde9`, rerun batch61
`gtasa-results/2026-12-22-batch61/save_wave15.jsonl`:
**336 pass / 47 fail / 16 crash, 399 case** (TERAMATI).
305 simbol terklaim: 292 pass-only, 13 frontier
sole-variant — crash e62/e69/e217 + cloud x5
(e232/233/239/240/241), fail e127/e129/e192/e202/e203.
Diag_y menjawab: 42 survive (fail checks=0), 8 crash
semuanya **orig-saja** (e62/e69/e217/cloud x5), rev
survive semua. Akar bersama (INFERENSI kuat): GOT fake
hanya menjangkau rev; panggilan internal orig direct
menjalankan sink asli dengan state fixture.
File diubah hanya
`device-test/native/tests/test_wave15_save.cpp`,
`source/game/Scripts/TheScripts.cpp` (fix Init), file
ini. Tanpa commit/perangkat/file bersama. Syntax-check
host `g++ -std=c++17 -fsyntax-only -Wall -Wextra`
bersih kedua file; arm64/perangkat BELUM TERBUKTI
(integrator). Klaim tetap 305 simbol persis
(terverifikasi skrip vs jsonl batch61), tanpa nama
case duplikat. 399 → **358 case** (−50 diag_y +9
diagz; frontier `_y` 13 → `_z` mode 5, `_y` pass
dipertahankan apa adanya).

## Source fix (terbukti fail + source)

- `CTheScripts::Init` (0x3F2AB0): fail e202/e203
  glob@27272 = ScriptsArray[0].ScriptName+0 orig=`6e`
  ('n') rev=`00`, sesudah tabel di-nol-kan fixture.
  Rev Init hanya me-link idle list; orig meninggalkan
  "noname" = `CRunningScript::Init` per slot
  (RunningScript.cpp TERAMATI: nama 7 byte,
  ScriptBrainType=-1, DeatharrestCheckEnabled=1).
  Fix: field Init per slot sebelum linking (byte 7
  nama untouched, quirk sama). Label INFERENSI kuat;
  diagz_e202_o melaporkan noname count/brain/death/
  active-idle index untuk konfirmasi rerun.

## Mode baru `_z` (mode 5) untuk 13 frontier

- **Cloud x5**: seed `s_vm` (orig via `origAt`
  0x8BD520, lokal tak di dynsym; rev `rev__ZL4s_vm`)
  = JavaVM palsu (AttachCurrentThread slot 4 ->
  env JNI palsu yang sama) + `s_warGameService`
  (origAt 0x8BDC90 / rev nama plain) = handle palsu,
  simpan/pulihkan sesudah case. Orig
  `NVThreadGetCurrentJNIEnv` null-env (akar crash
  orig-saja, source L30/L02) teratasi tanpa mengubah
  badan target; rev tetap GOT fake seperti `_y`.
- **e69 ComputeScriptCommandResponse**: sink
  SetTask/ClearTaskEventResponse/GetRecordAssociated-
  WithEvent **nyata dua sisi** (extraZ melewati GOT
  fake trio itu) + task fake vtable khusus slot 4
  IsSimpleTask=1. Generic vtable return 0 membuat
  SetTask orig menghapus task fixture (leaf
  non-simple, TaskManager.cpp TERAMATI) — INFERENSI
  kuat akar crash orig-saja. GetRecord nyata membaca
  ms_scriptedTasks nol -> null dua sisi.
- **e127 PostEffects**: mask semua padding struct
  (celah bool->int32 header TERAMATI: buf+0x2B,
  0x39-3B, 0x45-47, 0x4E-4F, 0x89-8B, 0xA6-A7,
  0xAE-AF, 0xC5-C7, 0xEB, 0x111-113, 0x119-11B,
  0x129-12B, 0x145-147, 0x152-153) +
  m_extraMultiplier; diff batch61 @61 = buf+0x39
  padding smokey. Sisanya dibandingkan penuh.
- **e129 Radar**: mask bit 14-15 flagBytes **semua
  250 record** (diff batch61 @78 = record 1; `_y`
  hanya record 0).
- **e62 CreateCarForScript** (taruhan berlabel): mi
  fake type 1 -> orig `new CMonsterTruck`. `_z` seed
  mi type 0 (CAutomobile); diagz probe type 9
  (CBike) orig-saja. Ctor kendaraan orig + pool
  fixture BELUM TERBUKTI survive.
- **e192 AddToList** (taruhan berlabel): `_y` tabel
  (-1,-1) arg slot pool 1/2 orig tak menulis slot0
  (glob@91568 orig=ff rev=00). `_z` tabel (-1,0)
  sentinel `_w`; diagz probe tabel (0,0), arg slot
  0/1, dan rev — label memuat t0/t1/poolCls.
- **e217 CTheScripts::Save**: tanpa perubahan seed
  `_z` (akar crash orig BELUM TERBUKTI; jalur rev
  source bersih: count aktif 0, resource type 0).
  Diagz probe orig + varian ms_bFailed=1 (label
  workPos/bFailed) membelah write-path vs traversal.

## Plafon jujur rerun

- `_z` pass per simbol = +1 verified, maks +13
  (292 -> 305 slice ini).
- Paling masuk akal hijau (INFERENSI): cloud x5
  (seed JNI orig), e69 (sink nyata + simple task),
  e127/e129 (mask quirk/padding terbukti pola diff),
  e202/e203 (fix Init).
- Taruhan: e62 (ctor Automobile orig di pool
  fixture), e192 (semantik tabel orig belum terbaca),
  e217 (akar belum terlokalisasi; probe dulu).
- Diagz 9 case sengaja fail-berlabel (probe) atau
  crash: bukan veto (tanpa klaim), firstFail-nya
  data triase batch63.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin worker).
2. Rerun grup `save_wave15` saja (358 case).
3. Baca: `_z` per simbol; diagz label untuk yang
   masih crash/fail (e62 type9, e192 t00/args01/rev,
   e202 noname count, e217 workPos/bfailed, e69 tm0,
   e240 survive).
