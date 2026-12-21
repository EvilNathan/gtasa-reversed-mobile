# Batch63 DORMAN — events GOT-recorder, move_objects root frame, max_passengers diskriminator

Basis HEAD `88871f5` (verified 15.864/18.265), hasil batch62
`~/workspace/gtasa-results/2026-12-22-batch62/`. Worker ini hanya
mengedit `device-test/native/tests/test_batch61_unclaimed.cpp`
(file eksklusif slice dorman) + proposal ini. Tidak
commit/push/ADB/perangkat; `cases.inc` regen integrator (file
generated ter-ignore, sudah dicek host: 23 case `b63_ev_*` +
6 case `b62_models_*` masuk, klaim 33 simbol sama seperti
batch62). Label: TERAMATI = baca/hitung langsung; INFERENSI =
penilaian akar dari source; BELUM TERBUKTI = menunggu rerun
perangkat koordinator. Tidak ada klaim verified dari slice ini.

## 1. Rekonsiliasi hasil batch62 (TERAMATI)

| grup | hasil batch62 | sisa frontier |
|---|---|---|
| events | 54 pass / **23 crash** (`b62_ev_*` semua) / 1 fail `events_compute_simple` "case symbol missing" (pensiun veto jalan) | 23 simbol |
| models | 21 pass / 1 crash `b62_models_move_objects_cb` / 3 fail (`b62_models_max_passengers` checks=14 failures=2 firstFail orig=0 rev=1; 2 case lama "case symbol missing") | 2 simbol |
| tasks/core15/fx_wave5/wave23/wave15 | 223/318/156/10/503 pass semua | 0 |

4 case models b62 lain pass (atomic_flag, hide_ok, alpha,
render_pipe_light = 8 simbol). Frontier dorman persis
**25 simbol reversed**: 23 Compute*Response + MoveObjectsCB +
GetMaximumNumberOfPassengersFromNumberOfDoors. Plafon klaim
tetap 18.236/18.265, delta klaim slice ini +0.

## 2. Events crash 23 — triase & ganti pola (INFERENSI akar, BELUM TERBUKTI rerun)

Driver batch62 sudah memperbaiki dugaan akar batch61 (dummy
type-1, RefGuard `pEmptyList`, `ms_modelInfoPtrs[1234]`, intel
fake task, global SmartFlee lengkap, split 1 case/simbol) tetapi
**semua 23 tetap crash signal 11**, sama seperti case gabungan
lama sejak batch59. Badan paling sederhana ikut crash:
`ComputeInWaterResponse`/`ComputeDontJoinGroupResponse`/
`ComputeDeathResponse` hanya alokasi `NewTask` + ctor trivial
(TERAMATI source `EventHandler.cpp` + ctor masing-masing:
`CTaskComplexInWater()` kosong, `CTaskComplexGangJoinRespond`
menyimpan byte, `CTaskSimpleDead` menyimpan i32+flag), dan
fungsi ber-guard taskType-200 (FireNearby/LowHealth/dll.) juga
crash di skenario aktifnya. Jadi akar ada di jalur bersama
alokasi/ctor asli atau driver A/B nyata itu, bukan per fungsi
dan bukan dummy type-0 saja (dugaan batch62 §2.2 gugur sebagai
akar tunggal). Jsonl hanya `signal 11` tanpa PC, jadi akar
persisnya BELUM TERBUKTI; mengejarnya lewat varian driver nyata
lagi berisiko mengulang crash seragam ketiga kalinya.

Batch63 mengganti driver events ke pola GOT-recorder yang sudah
terbukti untuk keluarga Compute*Response yang sama di
`test_wave92..97`: sink (`CTask::operator new`, ctor task per
fungsi, `rand`, `CPedIntelligence::FindTaskByType`,
`CPed::IsPlayer`, `CTaskManager::GetTaskSecondary`,
`CEntity::RegisterReference`) diganti perekam preset lewat slot
GOT kedua DSO (mask per case, slot hilang = fail berlabel nama
sink, bukan crash), global SmartFlee + vtable task inline
(OnEscalator/DiveAttached/SeekEntity) dialihkan ke storage
fabrikasi per sisi, log sink + state (slot respons handler,
health/flags ped, lane arena0) dibandingkan persis, model-check
hadir+absen per skrip. 23 case `b63_ev_*`, 1 simbol/case, klaim
sama persis daftar batch62. Skenario per fungsi: guard null,
taskType {200, aktif, asing}, preset sink (rand 0/65535,
FindTaskByType ada/tidak, IsPlayer + secondary sibuk, source
entity null), CreatePartner type {0,1,3,6,7,-1}, SeenCop
kill/flee, CarUpsideDown di/tak di kendaraan + kendaraan beda.

Batas jujur: perilaku di seberang sink (isi ctor task asli,
alokasi pool asli) tidak diklaim case ini — itu wilayah case
tasks/events lain. Cabang `ComputeVehicleDiedResponse` ->
`ComputeKnockOffBikeResponse` (panggilan internal TU sama,
bukan sink GOT) sengaja tidak dimasuki (vehicle fabrikasi type
bukan 9/2, jalur Die tetap teruji); cabang itu BELUM TERBUKTI
lewat case ini.

## 3. Models move_objects crash — akar & fix (TERAMATI source)

`MoveObjectsCB` -> `RpAtomicSetFrame` ->
`_rwObjectHasFrameSetFrame` (`RwTypeHf.cpp:41-55`) menaut
lFrame ke objectList frame lalu tail-call
`RwFrameUpdateObjects(frame)` = MarkDirty (`RwFrame.cpp`):
`root = frame->root (+0xC0)`, lalu deref `PrivateFlags(root)`.
Fixture batch62 frame nol kecuali objectList self-linked, jadi
root null dideref — crash sebelum perbandingan apa pun, dan
seed objectList saja tidak cukup. Fix fixture: root = frame
sendiri, privateFlags byte +0x03 = 0x03 (sudah di dirty list,
sehingga MarkDirty melewati engine dirty list yang tak
terinisialisasi di harness, lalu OR 0x03 root + 0x0C frame).
Varian baru: parent null -> frame baru; pindah antar-frame
(list lama kosong lagi); pindah ke null (parent null, list lama
kosong, tanpa MarkDirty). Relasi link + privateFlags 0x0F
dibandingkan per sisi. BELUM TERBUKTI rerun.

## 4. Models max_passengers fail — diskriminator, source tak diubah

Batch62: 14 skenario, 2 fail, firstFail orig=0 rev=1 (tanpa
label skenario). Enumerasi logika rev per skenario (TERAMATI
source `VehicleModelInfo.cpp:1695-1735`) menyisakan dua
mekanisme yang sama-sama cocok dengan tepat 2 fail orig0/rev1:

1. **Satu mekanisme cek posisi**: orig hanya memeriksa
   komponen x posisi FRONTSEAT (atau membaca slot posisi lain),
   sehingga skenario posY-saja (handling) dan posZ-saja
   (564 mask) orig=0 rev=1, sedangkan fallback posX dan
   508-doors lolos.
2. **Dua divergensi**: doors khusus 508 orig=1 (bukan 2) dan
   fallback doors0 orig=0 (bukan 1), sedangkan cek posisi
   y/z lolos.

Batch63 tidak menebak source: tiap skenario kini berlabel
(`508-doors`, `fallback-posX`, `handling-posY`,
`564-mask-posZ`, dst. — firstFail rerun langsung menunjuk
mekanisme), vektor posisi di-seed ke semua slot
`m_positions[15]` (cabang posisi-nol vs nonzero tetap teruji,
indeks slot persis tidak jadi variabel), dan 8 skenario
diskriminator ditambah (`407-doors`, `mask-posX/Y/Z`,
`fallback-pos0`, `441-posX`, `564-posX`, `508-mask-posX`;
total 22 skenario). Hasil rerun membedakan: fail hanya di
label posY/posZ = mekanisme 1 (fix source cek posisi);
fail hanya di `508-doors`+`fallback-*` = mekanisme 2 (fix
source doors/fallback); pass semua = mekanisme slot posisi
dan simbol siap verified. BELUM TERBUKTI sampai rerun.

## 5. Delta & ekspektasi

- Plafon klaim: **18.236/18.265 (tetap, +0)**; case events
  23 (nama `b63_ev_*` menggantikan `b62_ev_*` di file yang
  sama, tidak ada veto case lama tersisa di file ini), models
  6 case sama.
- Plafon verified bila semua pass rerun: **+25** dari slice
  ini (23 events + move_objects + max_passengers; max_passengers
  hanya bila mekanisme slot-posisi yang benar, lihat §4).
- Syntax-check host `g++ -fsyntax-only -std=c++17 -Wall
  -Wextra` lolos tanpa warning; `gen_includes.py` lolos
  (23 `b63_ev_*` + 6 `b62_models_*` terdaftar, klaim 33 simbol,
  tanpa duplikat). BELUM TERBUKTI: belum build APK/rerun
  perangkat.
- Risiko sisa events: slot GOT sink tertentu bisa tak ditemukan
  di satu DSO (ctor ter-inline/tail-branch) — itu muncul
  sebagai fail berlabel `b63 slot GOT ...` per case, bukan
  crash, dan bisa ditriase per simbol. Log recorder bisa beda
  bila badan orig memanggil sink tambahan yang tak ada di
  source rev (atau sebaliknya); firstFail menunjuk baris log
  pertama yang beda.
