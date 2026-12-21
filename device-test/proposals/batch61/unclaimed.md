# Batch61 — audit 29 simbol belum terklaim (HEAD `cef0446`)

Slice PED/CORE batch61. Audit host read-only atas ledger + klaim
case; tidak ada ADB/build APK/commit. Label: TERAMATI =
hitung/baca langsung; INFERENSI = penilaian kelayakan adapter.

## 1. Rekonsiliasi (TERAMATI)

Parse `ledger/functions-arm64.csv` × klaim `DT_TEST` di
`device-test/native/tests/*.cpp` dengan regex persis
`device-test/tools/gen_includes.py` (klaim qualified
`mangled@0xADDR` dihitung per baris ledger), status efektif dari
kolom `status` CSV hasil generator (yang sudah menerapkan
`ledger/status-overrides.csv`, termasuk 24 baris qualified):

- Ledger 18.265 baris: **15.773 verified** (86,35%, cocok
  batch60) + 2.492 reversed.
- 14.826 case, 18.236 string klaim unik → **18.236 baris
  terklaim** (plafon lama terkonfirmasi persis), terdiri dari
  15.773 verified + 2.463 reversed-terklaim.
- **29 baris belum terklaim**, semuanya `reversed`, scope game,
  total 504 byte: 27 fragmen `e843419@…` (8B) + `IdleThread`
  (4B) + `CPlayerSkin::RenderFrontendSkinEdit` (284B).
- Riwayat: audit lama `proposals/hostaudit-unclaimed38.md`
  menemukan 38; 9 di antaranya sejak itu terklaim (7 gdtor
  duplikat, `_rwOpenGLRasterRenderFast`,
  `CWaterLevel::HandleBeachToysStuff`), menyisakan 29 ini —
  persis kelompok yang audit itu nilai tidak terjangkau adapter
  jujur. Audit ulang slice ini di HEAD `cef0446` tidak menemukan
  perubahan source yang membuka jalan baru (badan rev ketiga
  kelompok dibaca ulang: `NoSourceFree.h/.cpp`,
  `MainFree.cpp:124-130`, `PlayerSkin.cpp:95-133`).

**Kesimpulan: tidak ada simbol yang aman di-seed untuk case A/B
baru.** `test_batch61_unclaimed.cpp` karena itu sengaja tanpa
`DT_TEST`/klaim (TU kosong berpenanda); alasan per simbol di §2–3.

## 2. 27 fragmen `e843419@…` — bukan fungsi (TERAMATI)

Tiap baris 8B = 1 instruksi load/store terdisplace + `b`
tak-bersyarat kembali ke tengah fungsi induk (`in` = situs branch
masuk satu-satunya, `cont` = `in+4`); operand register adalah
state hidup di titik sisip, hasil tidak kembali di x0/s0. Badan
rev (`NoSourceFree.cpp`, makro `NSF_FRAG`) = instruksi sama +
`ret` — kontrak panggil kedua sisi sengaja berbeda. Memanggil
fragmen asli sebagai fungsi melompat ke tengah induk dengan
register sampah (termasuk callee-saved x20/x21/x25/s11 yang
standalone akan ter-clobber); tidak ada argumen ABI yang bisa
di-seed untuk meniru state hidup itu, dan tidak ada return/sink
yang bisa dibandingkan. Case terkuat yang jujur (identitas kata
pertama + rev `ret`) sudah ada sebagai diagnostik **tanpa klaim**
`dropped_w20_e843_insn_identity` di `test_wave20.cpp` dengan
catatan eksplisit tidak boleh menaikkan verified; mendaftarkan
ulang cek yang sama di batch61 tidak menambah bukti.
INFERENSI: mengklaim dari cek identitas itu = verified melebihi
bukti.

| Alamat | Simbol | Instruksi | Induk (cont) |
|---|---|---|---|
| 0x26A2C4 | `e843419@0046_00000460_24` | `ldrb w8, [x8, #0x7]` | `RQTexture::SetAniso+0x28` |
| 0x33546C | `e843419@00b4_00000ac6_6bf0` | `ldr d1, [x8]` | `OS_TimeMS+0xa4` |
| 0x3622E4 | `e843419@00cc_00000e3e_194` | `ldr x9, [x9, #0x9b0]` | `SelectScreen::SettingSelection::HandleInput+0x198` |
| 0x3E9884 | `e843419@013b_0000203f_ef0` | `ldr s1, [x10, #0xb2c]` | `CPickup::Update+0x554` |
| 0x3E988C | `e843419@013b_0000203f_1eec` | `ldr x8, [x8, #0x6e8]` | `CPickup::Update+0x1550` |
| 0x3F7510 | `e843419@0142_000020ae_6858` | `ldr w9, [x8]` | `CRunningScript::ProcessCommands100To199+0x117c` |
| 0x3F7518 | `e843419@0142_000020ae_858` | `strb wzr, [x8]` | `CMissionCleanup::Process+0x38c` |
| 0x403848 | `e843419@0144_00002132_2e00` | `ldr x10, [x10]` | `CRunningScript::ProcessCommands2100To2199+0x248` |
| 0x423750 | `e843419@014d_000021e8_2a6c` | `ldr x11, [x11, #0x138]` | `CRunningScript::ProcessCommands1500To1599+0x990` |
| 0x42AB7C | `e843419@014e_000022a9_3d18` | `ldr w9, [x8, #0x4]` | `CRunningScript::ProcessCommands1700To1799+0x87c` |
| 0x431374 | `e843419@0154_00002367_3fc` | `ldrsw x9, [x9]` | `CTagManager::ResetAlpha+0x1c` |
| 0x44F04C | `e843419@0163_000026ab_98` | `ldr x10, [x10, #0xb90]` | `CEventDanger::CloneEditable+0x9c` |
| 0x468930 | `e843419@0176_00002957_19a0` | `ldr s11, [x10, #0xb74]` | `CAnimManager::LoadAnimFile+0x8a0` |
| 0x49C064 | `e843419@01a1_00002c28_424` | `ldrsw x21, [x8]` | `CAudioZones::SwitchAudioZone+0x7c` |
| 0x4C0D1C | `e843419@01a7_00002c7d_8168` | `ldr x11, [x11, #0xe10]` | `CCam::Process_AimWeapon+0x1508` |
| 0x4CEF10 | `e843419@01af_00002d10_299c` | `ldr x9, [x9, #0xdb8]` | `CEntity::Render+0xe4` |
| 0x4EC508 | `e843419@01c1_00002e57_c94` | `ldr x20, [x21, #0x200]` | `CPlaceable::AllocateMatrix+0x30` |
| 0x5297AC | `e843419@01de_00003046_5eec` | `ldr s1, [x13, #0x148]` | `CRadar::DrawAreaOnRadar+0x144` |
| 0x5837F0 | `e843419@023d_000035ea_1464` | `ldr w8, [x9]` | `CGangWarsSaveStructure::Construct+0x1a4` |
| 0x5837F8 | `e843419@023d_000035ea_460` | `ldr w8, [x9]` | `CSimpleVariablesSaveStructure::Construct+0x2c4` |
| 0x5C89A0 | `e843419@0252_00003c34_3458` | `ldr x20, [x8]` | `CPlayerPed::ProcessGroupBehaviour+0x398` |
| 0x60886C | `e843419@0262_00004126_7860` | `ldr w8, [x8]` | `CTaskSimpleCarDrive::ProcessPed+0x234` |
| 0x608874 | `e843419@0262_00004126_8860` | `ldr s1, [x8, #0x190]` | `CTaskSimpleCarDrive::ProcessHeadBopping+0xa8` |
| 0x689748 | `e843419@027b_00004be1_6c10` | `ldr x25, [x25, #0x410]` | `CBike::DoBurstAndSoftGroundRatios+0x2e8` |
| 0x696D5C | `e843419@0286_00004d3f_18a0` | `ldr x15, [x15, #0x808]` | `CHeli::PreRender+0xa4` |
| 0x6B5F28 | `e843419@028d_00004ed8_6f78` | `ldr w20, [x8]` | `CVehicle::BladeColSectorList+0x66c` |
| 0x6CF214 | `e843419@029f_00005073_3b10` | `ldr x9, [x9, #0x2d8]` | `CFont::SetFontStyle+0x10` |

## 3. Dua mustahil (TERAMATI)

- `_Z10IdleThreadPv` @ 0x4D7B84 (Core/Math, 4B): badan rev
  `for (;;) {}` (`MainFree.cpp:126`), asli satu instruksi `b .`;
  param diabaikan, tak pernah kembali, tanpa sink/store/return.
  Tidak ada keadaan A/B yang bisa dibandingkan; oracle
  PC/timeout (fork + tunggu + cek belum kembali) hanya
  membuktikan non-return, bukan isi badan — preseden penolakan
  sama di header test_batch5/7/8 coremath/sisa/gate. Menjalankan
  spin tak berujung di case juga tidak aman di-seed.
- `_ZN11CPlayerSkin22RenderFrontendSkinEditEv` @ 0x6D5A64
  (World/Streaming, 284B): badan rev selalu deref alamat `0x8`
  sebelum sink apa pun (`PlayerSkin.cpp:95` dst., quirk
  `RpClumpGetFrame(nullptr)` ter-inline sebagai clump null +0x8,
  cocok `RpClumpRender(nullptr)` di akhir). Alamat 0x8 tidak
  bisa di-seed fabrikasi (halaman nol tak bisa dipetakan dari
  adapter), jadi badan substantif (rotasi statik, RwFrame*,
  render) tak pernah terlatih di kedua sisi; oracle SIGSEGV
  `si_addr=0x8` hanya membuktikan crash awal. Klaim dari crash
  itu = parsial, tidak boleh naik.

## 4. Registrasi & jalan keluar (untuk koordinator)

- TERAMATI: file test baru **otomatis terdaftar** —
  `gen_includes.py` glob `native/tests/*.cpp` untuk `DT_TEST`
  dan `build_apk.sh:108` glob yang sama untuk kompilasi. File
  batch61 ini menyumbang 0 case/0 klaim, jadi **tidak ada file
  bersama yang perlu diedit** dan hitungan klaim tetap
  18.236/18.265. TU kosongnya aman dihapus koordinator bila
  tidak diinginkan; proposal ini catatannya.
- INFERENSI: plafon klaim jujur saat ini memang 18.236/18.265
  (99,84%); kenaikan verified berikutnya murni dari 2.463 baris
  reversed yang sudah terklaim (triase fail/crash/veto), bukan
  dari inventaris baru. 29 sisa hanya bisa naik lewat keputusan
  kebijakan reklasifikasi baris non-fungsi/mustahil di ledger
  (mis. status khusus di luar reversed/verified) — keputusan
  koordinator/Farhan, bukan adapter, dan di luar slice ini.
  BELUM TERBUKTI: tidak ada yang dijalankan di perangkat dalam
  slice ini; tidak ada simbol yang naik status karena audit ini.
