# B22 mapping — diff source batch11–14 (81 file sejak `39a0939`)

Worker batch23 host, HEAD `d76ccd1`, ADB mati — host saja, tanpa
perangkat/commit. Menutup celah jujur RUN-PLAN-BATCH §1: "diff
source batch11–14 (81 file sejak `39a0939`) belum dipetakan
fix-only". Metode persis peta batch15–19 (batch20): file
`source/` berubah → baris ledger ber-TU di file itu (peta
`source/...` di notes; 18.263/18.265 baris terpetakan) → grup
klaim `DT_TEST` yang menyentuhnya → kurangi cakupan yang sudah
jalan (pending B1–B20, B21 utuh, B22 lama). Sisa = grup
tambahan B22. Semua angka TERAMATI dari parse HEAD `d76ccd1`
(regex `gen_includes.py`; file untracked worker lain
`test_batch23_beachtoys.cpp` + modifikasi `WaterLevel.cpp` di
tree dikecualikan — bukan bagian HEAD).

## Rentang persisnya

`39a0939..6715210` bukan hanya batch11–14: isinya ekor batch10
(`2ad80d5` hardening LoadVehicleColours, `be1fed3` fix 9 label
asm Automobile/Bike), audit label asm (`1f041e6` fix 77+3 label,
`ee7381b` 3 varian, `ca90ee9` kelas F 75 simbol), lalu batch11
`330856e` (kelas E extern/vtable + fix CarCtrl/Ped/Automobile),
batch12 `e263084` (vtable DeleteScreen/scanner, attribute-alias,
delete decl), batch13 `16b9313` (semantik alcOpenDevice
InitializeEffect), batch14 `6715210` (extern-init kosmetik 17 +
cap snprintf GenericGameStorage). Total **81 file `source/`**
(67 `.cpp`, 14 `.h`), +799/−440 baris.

Sifat diff **bukan kosmetik** seperti batch15–19: dominan fix
binding label asm/mangling (label salah = panggilan ke simbol
salah/tak ada, bug laten kelas Automobile), fix logika
CarCtrl/Ped/Automobile, vtable DeleteScreen/scanner, semantik
alcOpenDevice. Nilai regresinya karena itu lebih tinggi dari
B22 batch15–19 — grup tambahan di bawah menilai fix nyata,
bukan stub. Catatan jujur sebaliknya: baris verified di TU ini
lulus A/B wave ≤19 *sebelum* fix; pass sekarang membuktikan fix
tidak memecah jalur yang diuji adapter, fail belum tentu
regresi fix (bisa jalur yang dulu tak teruji) — triase per §9.

## Angka peta

- **2.321 baris ledger** ber-TU di 81 file itu (1.418 verified,
  903 reversed). Banding batch15–19: 61 file/1.938 baris.
- Disentuh **123 grup** klaim (di HEAD; +1 grup untracked
  `batch23` worker lain tidak dihitung).
- Dari 123: **100 sudah di pending B1–B20** (jalan utuh),
  **3 utuh di B21** (`pedvehicle_water_train`, `gameanim8`,
  `rqtexdb` — di-run per grup di B21, tidak perlu B22),
  **9 sudah di B22 lama** (`rw2 lib2 world2 ped3 hud2 vehicle
  hud3 audio2 lib`; `fx_wave5`/`rwcore`/`pipes` B22 lama tidak
  tersentuh rentang ini), dan **11 grup tambahan** di bawah.
- 14 header berubah (a.l. `Vehicle.h`, `Automobile.h`,
  `Widget.h`, `L32Alc.h`) tidak punya baris ledger sendiri;
  TU peng-include di luar peta notes tidak terpetakan — sama
  seperti batch15–19, B22 adalah lantai regresi, bukan bukti
  tak ada regresi lain.

## Grup tambahan (11)

Format `nama[case/baris-verified-tersentuh-rentang-ini]`, TU
pendorong sesudahnya. Semua klaim belum-verified grup ini sudah
ter-cover pending+B21 (satu-satunya: `CTaskSimpleGoTo::SetUpIK`
di `tasks_wave10` = case B21 `tasks_w10_e374`) — **0 klaim
baru, plafon tak berubah**, murni regresi.

Inti (densitas layak, 6 grup/143 case/205 verified tersentuh):

- `camera[9/91]` — `Camera.cpp` (label `_ZL` AvoidTheWalls/
  DrunkRotation + mangling AnimatePedColModelSkinnedWorld).
  Densitas tertinggi B22; prioritas pertama tambahan.
- `core2[25/46]` — `Stats.cpp` (label ms_numTagged/ms_numTags,
  GxtCharStrcpy/ToAscii, FilterOutTokensFromString).
- `scripting[12/34]` — `TheScripts.cpp` (tipe parameter
  CMenuManager/CFileMgr/CText, forward-decl kelas RW).
- `tasks_wave6[86/16]` — 6 TU Task (GangFollower,
  GoToCarDoor, KillPedOnFootArmed, GangHassleVehicle,
  EnterCar, SimpleGoTo).
- `saveload[3/13]` — `GenericGameStorage.cpp` (batch11 +
  cap snprintf batch14; 3 case saja, murah).
- `world[8/5]` — `FileLoader.cpp` + `WaterLevel.cpp`.

Raksasa (5 grup/4.121 case/52 verified tersentuh — opsional
terakhir, potong di batas grup; jangan korbankan B0–B21):

- `tasks_wave9[1821/18]`, `tasks_wave10[1632/11]`
  (= B21b opsional yang sudah ada di RUN-PLAN — satu run yang
  sama, jangan jalan dua kali), `tasks[223/13]`,
  `tasks_wave8[276/5]`, `tasks_wave7[169/5]` — semuanya TU
  Task yang sama dengan `tasks_wave6`; bila `tasks_wave6`
  pass, nilai marginal raksasa ini kecil (klaim verified
  tersentuh tumpang-tindih TU, bukan case-nya).

## B22 sesudah tambahan

23 grup (12 lama + 11), 4.896 case, 790 baris verified
tersentuh gabungan batch11–19 (inti 18 grup/775 case/738;
raksasa 5 grup/4.121 case/52). Angka per grup B22 lama naik
karena gabungan dua rentang (mis. `lib2` 65 → 130 verified
tersentuh, `hud3` 17 → 41, `vehicle` 24 → 31, `audio2`
15 → 27, `world2` 42 → 50, `ped3` 39 → 40, `lib` 0 → 8;
`rw2`/`fx_wave5`/`hud2`/`rwcore`/`pipes` tetap). Rincian dan
urutan eksekusi diperbarui di RUN-PLAN-BATCH §1 + §6 B22.

## Catatan drift inventaris (di luar tugas ini)

Inventaris RUN-PLAN §1 (16.078 case @ `06d105c`) sudah bergeser
di HEAD `d76ccd1`: 16.111 case ter-commit — split case batch20
`pedvehicle_water_train` 7 → 39 case (run B21 grup itu kini
39 case, bukan 7; komentar §6 diperbaiki) + perubahan kecil
lain. Angka grup tambahan B22 di atas memakai hitungan HEAD;
plafon/klaim §1 tidak dihitung ulang di sini.
