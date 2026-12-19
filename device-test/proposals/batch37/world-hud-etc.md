# Batch37 — World/HUD/Audio-Vehicle-Ped/Events-etc lapis4 (HOST, ADB offline)

HEAD awal `032e613`. Verified tidak naik dari kerja host ini.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI. Data:
`2026-12-19-58cd5be` + rerun batch34; disasm lib asli
samptest (baca saja); ELF rev `device-test/build` batch36.

## Cluster nonpass slice ini (TERAMATI, run 58cd5be)

| grup | pass/fail/crash/timeout | catatan |
|---|---|---|
| batchworld | 6/10/1 | 4 model-want salah, 3 log-beda, 2 setup (sudah fix batch36), 1 crash LoadMarker |
| batch2world | 5/29/6 | mayoritas setup checks1-4 (fix batch36, belum rerun); sisa terbaca: 5 log-beda, 4 model |
| batch3world | 0/33/6 | 24 setup sink Interior (fix batch36); sisa belum terlokalisasi |
| batch5world | 2/6/1 | 4 setup CStreaming (fix batch36), 2 model, 1 crash GridRef |
| batch_audio | 7/10/12/8 | fail terbaca di bawah; crash/timeout service belum terlokalisasi |
| batch2 (audioweap) | 0/23/6 | gerbang GOT; fix batch35, belum rerun |
| batch4 (audioweap) | 0/31/3 | gerbang GOT; port batch36, belum rerun |
| batch (wepentveh+jpeg/openal) | 0/14/9 | 12 case slice ini; fix batch36 sebagian |
| hud_wave15 | 778/19/1623 | crash dominan jujur (GL/font/file/cloud); 19 fail terbaca |
| animation_wave15 | 276/281/79 | 273 fail `_v` diff sama @140 — akar ditemukan batch37 |
| events | 54/0/1 | crash events_compute_simple milik test_wave25 |
| entity | 27/2/2 | crash/fail milik wave18/25 |
| models | 17/0/2 | crash milik wave18/25 |

Norun file slice ini (TERAMATI join DT_TEST↔JSONL):
test_entity `ped_ik_bone_math`, `weapon_info_helpers`
(grup ped/weapon belum jalan di run ini);
test_models_misc `menu_screen_state`. test_events 54/54 pass.
Sisa ledger Events 57/Tasks 39/Models 47/Entity-Physics
100/Camera 2/Mobile UI 1 tidak berubah dari batch36;
case norun di atas adalah jalur rerun-nya, bukan case baru.

## Fix source rev (bug nyata, bukti disasm + diff device)

1. **ChooseTalkRadioShow rantai stat** (`AERadioTrackManager.cpp`):
   fail `ba_radio_choose_talk` stat orig=302 rev=303 @28.
   TERAMATI disasm 0x4803B0–0x480564: tiap stat ditanya
   DUA kali (tes unset show-nya + guard set show berikut),
   dan ekor bisa tidak append apa-apa bila query 0xB5
   kedua tidak setuju (`else if (stat(0x135) && b5!=4) 25;
   else if (b5==4) 26;` — jalur b5 kedua !=4 melompat
   langsung ke loop pilih tanpa append). Rev lama loop
   sekali per stat + selalu append. Ditulis persis rantai
   aslinya.
2. **CRadar::InitFrontEndMap range 2990, bukan 3000**
   (`Radar.cpp` + expect adapter): diff @1 orig=e0 rev=80;
   TERAMATI disasm 0x523D54 konstanta 0x453AE000 = 2990.0f.
3. **CHIDJoystick::AddMapping padding** (`HIDJoystick.cpp`):
   amazon+moga mappings diff @370 orig=00 rev=0f = entry 18
   byte padding +0x0A. Aggregate init rev meninggalkan
   padding tak tentu; kini memset entry dulu (header sudah
   mencatat padding dinolkan orig, TERAMATI).

Di luar slice, terbukti tapi TIDAK diedit (pemilik Objects):
**CObject::DoBurnEffect vel z 0.02, rev 0.01** —
`batch_burn` log-beda @6 orig vel=(0,0,3ca3d70a);
TERAMATI disasm 0x53DCD4 `w21=0x3CA3D70A` disimpan ke
velocity+8. Fix satu baris di `source/game/Objects/Object.cpp:962`.

## Fix fixture (pola terbukti)

1. **CrossProduct keluar recorder** (test_batch_world
   fallingglass, test_batch2_world glass_update): log-beda
   @0 orig CrossProduct[sink]…; TERAMATI badan rev
   `CFallingGlassPane::Update` tanpa satu pun `bl`
   (inline/direct), orig lewat PLT. Pola batch36 Interior:
   badan asli dua sisi, hasil spin dibandingkan hash
   fabrikasi/snapshot aGlassPanes. Script mutasi/reentransi
   yang tadinya menumpang sink CrossProduct didesain ulang
   ke sink yang dicapai dua sisi (ReportGlassCollision
   mutasi bWindScreen → AddGlass dilewati; rand reentransi
   jalur jatuh). Pelemahan jujur: panggilan CrossProduct
   sendiri tidak lagi terlog.
2. **Animasi `_v` @140** (test_wave15_anim): 273 fail
   orig=f0 rev=b4. TERAMATI rantai: globals snapshot
   ClumpOffset(4)+RwEngineInstance(8)+g_ikChainMan+0x80 =
   offset 140; +0x80 adalah next-pointer pool IK
   (q+0xF0, ternormalisasi tag 0x3000F0 → byte f0 orig).
   Rev `rev_g_ikChainMan` di +4 mod 8 sehingga q+0xF0
   gagal `ptrLike` (syarat 8-aligned) dan terbanding
   mentah. Fix `normBytes`: lane yang menunjuk ke buffer
   dikenal dinormalisasi tanpa syarat alignment.
   INFERENSI kuat ini akar 273; diff berikutnya sesudahnya
   BELUM TERBUKTI.
3. **Want model salah, log dua sisi sama** (model
   hilang/absen membuktikan log identik): indicator size
   `402ccccd`→`402ccccc` (3×0.9f, bukan 2.7f desimal);
   markersinit ChangeDir `dir="\\"`→`dir="\"` (strTag
   tidak meng-escape backslash); streaming Play script4
   absent CancelFade→want CancelFade (status dibaca
   sesudah SetOriginalFrequency, disasm 0x486158, mutasi
   -7→-5 memicu dua sisi).
4. **alListenerfv ptr tag** (test_batch_audio): orig
   asing vs rev DSO; TERAMATI disasm 0x46CA74 orig
   menyalin orientation ke stack (`x1=sp`), rev static.
   Isi vec sudah ter-log; tag ptr dinormalisasi `VEC`.

## Diagnostik lapis berikutnya (tanpa masking)

- `script()` batch_world/2/3/5 + batch_audio: log-beda
  kini mencetak konteks char pertama beda di DEPAN
  (firstFail terpotong loader sebelum `rev=` tampil —
  akar storeped/arrows/drawborder/interiorgroup/
  calcexit/renderextra/radio_stop belum terbaca), dan
  model hilang/absen mencetak kutipan log aktual
  (findwindow/usermarkers/removebuildings/shopshelf/
  renderrefl/coronas/deleteallrw/escalators/
  setrendermode/detonator asing terlokalisasi di rerun).
- batch_audio `snap()` hash per region
  this/obj/glob/alloc (oal_buffer ctor/dtor state @0
  terlokalisasi region-nya); setup global/sink mencetak
  key/found/require yang gagal (mp3 ZIP_FileCreate +
  radio mission-stats: GOT kedua DSO ADA di ELF batch36
  TERAMATI readelf, jadi gerbang itu kemungkinan sudah
  terbuka oleh filter reloc batch36 — BELUM TERBUKTI
  sampai rerun; detail baru membuktikan bila masih gagal).

## Belum terbukti / sisa

- HUD widget tail (list/shop/helptext/playerinfo 11 fail,
  orig nonzero rev=00 di offset ekor): INFERENSI padding/
  uninit orig seperti batch36; belum dibuktikan per
  struct, tidak di-mask.
- hudui01 shared_global_writers + VectorInBox: fix
  batch36, menunggu rerun.
- batch_audio 12 crash + 8 timeout service/thread,
  batchworld LoadMarker crash, batch2world 6 crash,
  batch3world 6 crash, b5 GridRef crash: titik crash
  belum terlokalisasi; jangan tebak seeding.
- wepentveh detonator asing: konteks batch36+37 akan
  menunjuk barisnya di rerun.

## Cek

- `aarch64-linux-android26-clang++ -std=c++17
  -fsyntax-only`: AERadioTrackManager, Radar,
  HIDJoystick, test_batch_world, test_batch2_world,
  test_batch3_world, test_batch5_world, test_batch_audio,
  test_wave15_anim, test_wave15_hud — bersih.
- Host: build+run test_ae_radio_track_manager, test_radar,
  test_hid_joystick, test_hid_joystick_amazon — exit 0.

## Rerun diminta

Grup batchworld, batch2world, batch3world, batch5world,
batch_audio, batch2, batch4, batch, hud_wave15 (subset
fail), animation_wave15 (subset `_v`), ped, weapon,
models_misc menu_screen_state. Verified hanya naik dari
A/B perangkat itu.
