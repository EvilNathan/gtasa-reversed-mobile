# Batch45 coremath — format record crash-guard + spec arg kecil + occlusion

HEAD `3d981ae`, verified 14.952/18.265. Host saja, tanpa ADB.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.
Batch44: batch_coremath 2/5, batch2 1/8, batch3 1/7,
batch4 1/8, batch5 8/4 (pass/fail, crash 0 semua grup —
crash-guard batch44 bekerja).

## 1. Format record: akar detail kosong (TERAMATI)

Hanya `batch2_coremath.jsonl` batch44 yang ditolak apply:
`batch2_coremath_init` fail dengan `detail:{}`.
`batch3/4_coremath.jsonl` dry-run apply DITERIMA (dicek
ulang batch45); pass 1/grup itu diag_setup `symbols:[]`
sehingga memang raised=0, bukan tertahan format.

Akar: crash-guard batch44 hanya armed di
setupCase/runScripts invoke. Crash di luar armed
(snapState/komparasi/teardown, handler masih terpasang)
kena `crashHandler` unarmed = `_exit(128+sig)`: loader
melihat exit normal tanpa payload pipe, emit
`status:fail, detail:{}` — apply menolak SELURUH file
(fail tanpa integer detail.checks/failures), pass diag
ikut tak ter-apply. Init batch43 crash signal 11;
batch44 jadi fail detail kosong: crash-nya pindah ke
jendela unarmed (INFERENSI kuat: satu-satunya jalur
exit-normal-tanpa-payload di loader).

Fix (5 file coremath):
1. Handler unarmed: `signal(sig,SIG_DFL)` + unblock +
   `raise(sig)` (fallback `_exit`). Loader emit
   `status:crash, detail:{"crash":"signal N"}` yang
   diterima apply; summary crash cocok.
2. Armed diperpanjang melewati snapState
   (`crashStage("snapState")`): crash snap jadi fail
   bernama script+sisi+stage, bukan crash case.
3. Crash komparasi/teardown sesudah invoke tetap
   handler-installed → re-raise → record crash valid.

Bukti host: program uji handler sama persis — armed
tertangkap sig11, unarmed child mati WIFSIGNALED sig11
(bukan exit 139); jsonl sintetis crash+pass-diag
diterima `apply_verified.py --dry-run` exit 0.

## 2. Spec sink arg kecil (batch2/3/4/5)

Recorder batch2-5 hanya punya spec `i` (int32 penuh)
untuk arg `uint8/int8/bool/int16/uint16` (mangling
h/a/c/b/s/t): byte atas register/stack sampah ikut
dibandingkan (caller tak wajib membersihkan, AAPCS).
Bukti batch44: ReportCollision arg terakhir uint8
orig 0 vs rev 862136320; ProcessColModels bool
355686713 vs -1233815216 (sampah dua sisi);
GetModelInfo#id, ProcessLineOfSight, SetBackgroundColor
pola sama. Batch1 sudah width-aware (y/o/z/w/W).

Fix: spec baru `y` uint8, `o` bool, `z` int8,
`h` int16, `t` uint16 (mask/sign-extend selebar tipe)
di handler 4 file; audit mangling-vs-spec terprogram
(parser Itanium) menulis ulang posisi `i`→kecil:
batch2 28, batch3 62, batch4 174, batch5 174 posisi,
re-audit small-as-i = 0 di 4 file. Manual (spec salah
total, offset≠0/1): ReportCollision batch3-5 kelebihan
`p` (ppppiiVpffii→pppyyVpffyy, batch2 disamakan),
Fx_c::AddSparks, CColBox::Set, CObject::ObjectDamage,
CPhysical::ApplyTurnForce kelebihan `p`; 15 method
const tanpa arg spec `pi`→`p` (garbage x1, bukti
batch44 GetTaskSwim -1232775832); IsPassenger `pi`→`pp`;
StoreNodeInfo/Detached batch4/5 tanpa `this` dan
batch2 StoreNodeInfoCar arg terakhir hilang — semua
diselaraskan ke mangling. Batch3 specRev
CreateRoadsignAtomic (rev t vs orig h) + KnockOffBike
bb→oo. Nilai dibandingkan selebar tipe deklarasi —
bukan pelemahan: byte atas memang bukan bagian arg.

## 3. Badan: LoadOcclusionVolume interior (disasm)

Batch44 ipl firstFail: `OcclusionAddOne(...,77,0)` orig
vs `(...,77,1)` rev untuk filename `data_int`.
Disasm 0x5569E4-0x556A40: strlen lalu cek
`filename[len-7..len-5]=="int"` (pola `*_int.ipl`);
rev lama cek len-3..len-1. Fix `source/game/Core/
FileLoader.cpp` + script test ditambah panggilan
`data_int.ipl` (interior=1 dua sisi).

## 4. Oracle batch_coremath + batch5

1. batch1 `fabDiff()`: state-diff kini menyebut kata
   8-byte ternormalisasi (sama hashNorm) yang beda:
   `fabdiff[fab0+0x..:orig/rev;...]` maks 6 + sisa.
   Batch44 modeldef-animated/stream-clump_name/
   world-detonator/misc-render_list semua berhenti di
   `fab0=hash vs hash` tanpa offset.
2. batch5 want format: ptrTag menulis `F1+0`, want
   lama `(F1,401`/`(F3,ret=0)`/`(F4,null` tak pernah
   cocok (entity VIRT@56, fileplugin OS_FileClose +
   ForAllTextures, frontend CameraSize). Want
   diperbaiki `+0` (10 pola, 12 kemunculan).
3. batch5 virtStub spec `R` (CRect*, CEntity::Add
   slot3 `pR`) dulu tak dirender: want `rect(` selalu
   missing. Kini render `rect(fbits x4)`.
4. batch2-5 want-missing menyertakan baris log orig
   berlabel sama (`actual:...`) bila ada: bedakan
   want-format salah dari sink tak terpanggil.

## Verifikasi host (TERAMATI)

NDK `aarch64-linux-android26-clang++ -O2 -std=c++17
-fPIC -fsyntax-only`: 5 TU test coremath OK;
`FileLoader.cpp` (`-Isource`) OK. Uji handler +
apply dry-run di atas OK. Tanpa run perangkat, tanpa
commit/push, file bersama tidak disentuh (loader.cpp/
apply_verified.py tidak diubah — fix di slice saja).

## BELUM TERBUKTI / lapis berikut

- batch2 init: lokasi crash persis belum bernama;
  rerun kini menghasilkan fail snapState bernama atau
  record crash valid, bukan detail kosong.
- batch5 entity RpSkinGeometryGetSkin(F6 +
  RpHAnimHierarchyUpdateMatrices(F8 dan render2d
  DisplayTargettingDebug(F15: want harusnya cocok
  prefix dan disasm gate-nya lurus (UpdateRpHAnim
  0x4CBB00, Render2dStuff 0x4D8994, alamat global
  bDebugTargetting 0xC8DCE9 cocok nm) — akar belum
  ketemu; diagnostik `actual:` rerun berikutnya yang
  membedakan sink-tak-terpanggil vs format.
- batch1 ipl sisa 3 fail + modeldef/stream/world/misc:
  fabdiff rerun menamai offset kata yang beda.
- batch2/3/4 crash dua sisi sama (renderer/misc/
  fallen/cam/camera/player/firerope/loaders/render):
  seed belum memicu jalur aman; spec-sampah yang
  menutupi logdiff sudah dibersihkan, triase per
  script dari firstFail rerun.
- batch3 world logdiff@28821 dan playercam ret beda:
  belum ditriase.
