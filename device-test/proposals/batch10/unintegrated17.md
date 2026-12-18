# 17 klaim draft proposal belum terintegrasi — keputusan per simbol

HEAD `7ede7ab`, audit host read-only, ADB offline: tidak ada
perangkat/ADB/build/commit/push, tidak ada file bersama disentuh.
Satu-satunya keluaran: file ini. Lanjutan `proposals-audit.md` §2
(17 klaim unik draft yang string-nya tidak ada di
`device-test/native/tests/*.cpp`).

## Jawaban singkat

- TERAMATI: **17/17 bukan simbol yang terlewat dan bukan gate
  parsial yang sengaja dilewati integrator** (kecuali 1 placeholder
  parsial di bawah, yang simbolnya pun sudah terklaim jalur lain).
  Komposisinya artefak pencocokan string persis di audit:
  - **13 typo panjang prefix mangled di klaim DT_TEST sekaligus
    `c.pair()`** — string draft tidak ada di ledger sama sekali;
  - **2 typo hanya di klaim DT_TEST**, `c.pair()`-nya sudah benar
    (`FindSmallestFreeBlock`, `RpGeometry2dEffectCopy`);
  - **1 typo + placeholder vakum** (`RemoveRecordingFile`: case
    draft hanya `c.check(true, "partial draft placeholder")`);
  - **1 nama bare duplikat** (`start_input_pass`, 2 baris ledger
    satu mangled, diklaim bare 2× di draft).
- TERAMATI: dengan nama mangled yang benar, **17 klaim itu =
  18 baris ledger** (`start_input_pass` 2 baris), dan **semuanya
  sudah terklaim case tracked**: **10 `verified`** (A/B perangkat
  lulus 2026-12-18, tercatat di ledger) + **8 `reversed`**
  terklaim menunggu run perangkat. Konsisten dengan
  `unclaimed37.md`: tidak satu pun dari 17 ini ada di 37 baris
  belum terklaim. Jadi inferensi audit "integrator sengaja
  melewatkan (parsial/gate)" **gugur** — integrator sudah
  mengintegrasikan/mengklaimnya dengan ejaan yang benar; preseden
  eksplisit di `test_wave15_hud.cpp:9404-9406` ("Mangled-name
  typos in the drafts fixed").
- INFERENSI/rekomendasi: **integrasi baru: 0. Tolak 17/17 string
  klaim draft apa adanya.** Tidak ada kenaikan verified yang bisa
  diambil dari draft ini; 8 baris `reversed` naik hanya lewat run
  perangkat atas case tracked yang sudah ada. Sesudah keputusan
  ini, 14 file draft berisi 17 klaim itu tidak lagi punya isi
  unik — boleh ikut dihapus bersama draft `.cpp` slice lain
  sesuai rekomendasi `proposals-audit.md` §4 (penghapusan bukan
  bagian tugas ini).

## Metode (TERAMATI)

Parse `DT_TEST(...)` semua `proposals/**/*.cpp` vs
`native/tests/*.cpp` dengan regex persis
`device-test/tools/gen_includes.py`, selisih string klaim =
persis 17 string di tabel §1. Tiap string dicek ke
`ledger/functions-arm64.csv` (16 tidak ada barisnya; 1 duplikat),
lalu nama mangled benarnya (dari ledger) dicek klaim DT_TEST +
status + case pengklaim di tests, dan badan draft-nya dibaca
(klaim vs `c.pair()`, seeding, yang dibandingkan) bersama
klasifikasi `.md` pendampingnya. Perilaku `c.pair()` nama salah:
`framework.h:46-54` mencatat failure dan mengembalikan false,
case draft `return` dini — draft apa adanya **gagal**, bukan
lulus vakum (satu-satunya pengecualian placeholder
`RemoveRecordingFile`, yang memang lulus vakum dan karena itu
tidak jujur).

## 1. Tabel keputusan per simbol

Kolom "Jujur?": penilaian badan draft sebagai A/B langsung
**sesudah typo diperbaiki** (apa adanya: 13 gagal di `pair()`,
2 klaim tak ter-resolve ke baris ledger mana pun, 1 vakum,
1 bare-duplikat ditolak `gen_includes.py`). "Sudah terklaim":
case tracked pengklaim nama benar + status ledger.

| # | Simbol (draft) | String draft → nama benar | Kenapa belum terintegrasi | Jujur sbg A/B langsung? | Sudah terklaim (tracked) | Rekomendasi |
|---:|---|---|---|---|---|---|
| 1 | `CAnimManager::RemoveLastAnimFile` (gameanim/01 `animmanager_definitions`) | `…15RemoveLastAnimFileEv` → `…18RemoveLastAnimFileEv` | Typo klaim+pair; .md kelas "bisa" | Ya: seed blok/hierarchy kembar (numSequences=0), panggil dua sisi, bandingkan state blok+hierarchy+group count | `animation_wave15/anim_w15_manager_54` (+`_v`), 0x468710 **verified** | Tolak draft; sudah verified |
| 2 | `RpAnimBlendClumpSetBlendDeltas` (gameanim/03 `rpanimblend_clump_list`) | `_Z34RpAnim…` → `_Z30RpAnim…` | Typo klaim+pair; .md "langsung" | Ya: 4 association fabrikasi, flags 0x10 lalu 0, bandingkan memori association | `animation_wave15/anim_w15_clump_41` (+`_v`), 0x46AA14 **verified** | Tolak draft; sudah verified |
| 3 | `RpAnimBlendClumpGetFirstAssociation(clump,flags)` (gameanim/03, case sama) | `_Z36RpAnim…P7RpClumpj` → `_Z35RpAnim…P7RpClumpj` | Typo klaim+pair (overload tanpa flags di draft yang sama sudah benar `_Z35…P7RpClump` dan terintegrasi); .md "langsung" | Ya: flags 0/1/0x10/0x20, bandingkan indeks association hasil | `animation_wave15/anim_w15_clump_30` (+`_v`), 0x46AD68 **verified** | Tolak draft; sudah verified |
| 4 | `HeapFreeBlockDesc::FindSmallestFreeBlock` (gameanim/04 `heap_list_commonsize`) | klaim `…19FindSmallestFreeBlockEi` → `…21FindSmallestFreeBlockEi`; pair draft sudah `21` | Typo klaim saja; badan draft akan jalan, tapi klaim menunjuk baris ledger yang tidak ada | Ya: free-list fabrikasi {0x10,0x40,0x100,sentinel}, query 0..0x101/-1, bandingkan indeks node | `animation_wave15/anim_w15_heap_3` (+`_v`), 0x6F6ABC **verified** | Tolak string klaim draft; sudah verified |
| 5 | `HeapFreeBlockDesc::ReplaceHeapFreeBlock` (gameanim/04, case sama) | `…21ReplaceHeapFreeBlockEPS_` → `…20ReplaceHeapFreeBlockEPS_` | Typo klaim+pair; .md "bisa" | Ya: ganti node tengah list fabrikasi, bandingkan arena ternormalisasi utuh | `animation_wave15/anim_w15_heap_22` (+`_v`), 0x6F6B08 **verified** | Tolak draft; sudah verified |
| 6 | `Menu_PauseGame` (hudui/01 `perside_state_writers`) | `_Z13Menu_PauseGameb` → `_Z14Menu_PauseGameb` | Typo klaim+pair; .md kelas A. Integrator mengoreksinya eksplisit (`test_wave15_hud.cpp:9405`) dan mengintegrasikan draft ini sebagai `hudui01_perside_state_writers` | Ya: seed `CTimer::m_UserPause` berlawanan per sisi, panggil true/false/true, bandingkan byte eksak | `hud_wave15/hud_w15_37_3` (+`_v`, +draft terkoreksi), 0x3683F4 **verified** | Tolak draft; sudah verified |
| 7 | `CMenuSystem::Input` (hudui/03 `menu_input_grid_*` ×5) | `…7InputEh` → `…5InputEh` | Typo klaim+pair di 5 case; .md "Bisa". Integrator mengoreksi eksplisit (`test_wave15_hud.cpp:9406`), draft masuk sebagai `hudui03_menu_input_grid_*` | Ya, dengan catatan cakupan: draft melatih dispatch grid sesudah `InputGridMenu` tanpa input tersisa (throttle wall-clock sama dua sisi, flake batas dicatat .md); jalur standard tidak dilatih draft ini — tapi case generik tracked juga mengklaimnya | `hud_wave15/hud_w15_19_0` (+`_v`, +5 draft terkoreksi), 0x52189C **verified** | Tolak draft; sudah verified |
| 8 | `start_input_pass` (library1/jpeg-decompress `jpegd_internal_controllers`) | `_ZL16start_input_passP22jpeg_decompress_struct` diklaim **bare 2×** | Bukan typo: 2 baris ledger (JDCOEFCT 0x56BFAC + JDINPUT 0x56DC7C) satu mangled. Header draft sendiri memperingatkan rev tak ter-resolve by-name, orig by-name jatuh ke baris pertama, override bare menaikkan dua baris sekaligus. `gen_includes.py` sekarang menolak klaim bare duplikat | Tidak apa adanya: klaim bare tidak bisa membedakan dua badan TU; panggilan lewat slot vtable di badan draft tidak menyelamatkan klaimnya. Bentuk jujurnya klaim qualified `mangled@0xADDR` + `pairAt` | `wave30/w30_jpeg_jdcoefct_start_input` (`@0x56BFAC`) + `wave30/w30_jpeg_jdinput_start_input` (`@0x56DC7C`), keduanya **reversed** terklaim | Tolak bentuk klaim draft; sudah terklaim qualified, menunggu run |
| 9 | `NVEventPauseEvent` (library2/04 `nv_event_queue`) | `_ZL18NVEventPauseEventv` → `_ZL17NVEventPauseEventv` | Typo klaim+pair (tetangganya `NVEventResumeEvent` memang 18, benar); .md "Langsung" | Ya: antrean [3,6,5] lalu Pause (compact protected+insert), hasil diamati lewat dequeue dua sisi; `m_block=false` awal jadi jalur blocking tidak menunggu | `libnv/w23_nv_pause_event` (test_wave23, case khusus Pause), 0x32AF90 **reversed** terklaim | Tolak draft; menunggu run case tracked |
| 10 | `CAutomobile::BreakTowLink` (pedvehicle/02 `automobile_geometry`) | `…10BreakTowLinkEv` → `…12BreakTowLinkEv` | Typo klaim+pair; .md kelas B (bisa-A/B buffer/arena) | Ya: 200 iterasi arena towing (other menunjuk balik, pReferences kosong), bandingkan return + state mobil utuh | `vehicle_wave14/veh_w14_e2`, 0x67FAD8 **verified** | Tolak draft; sudah verified |
| 11 | `CCarCtrl::GetAIHeliToFlyInDirection` (platform/01 `car_ctrl_a_5`) | `…23GetAIHeliToFlyInDirection…` → `…25GetAIHeliToFlyInDirection…` | Typo klaim + array `syms[]` pair; .md kelas A. Case tracked memakai nama case yang sama persis dengan ejaan terkoreksi | Ya: FakeVeh kembar 30 iterasi (termasuk cabang fixed-orientation), panggil dua sisi, bandingkan field kontrol kendaraan | `platform/car_ctrl_a_5` (test_wave17), 0x3BAAE4 **reversed** terklaim | Tolak draft; menunggu run case tracked |
| 12 | `CCheat::NotWantedCheat` (platform/03 `cheat_player_state`) | `…12NotWantedCheatEv` → `…14NotWantedCheatEv` | Typo klaim+pair; .md "A langsung" | Ya: seed player/wanted, panggil dua sisi, bandingkan buffer player (CheatWantedLevel(0) + toggle `m_aCheatsActive[73]`) | `batch_platform/bp_cheat_not_wanted`, 0x3C2ACC **reversed** terklaim | Tolak draft; menunggu run case tracked |
| 13 | `CCheat::EndPause` (platform/03 `cheat_pause_widgets`) | `…11EndPauseEv` → `…8EndPauseEv` | Typo klaim+pair; .md "A langsung" | Ya untuk jalur yang dilatih: widget null, HID type 0, bandingkan `m_UserPause` 1→0 + player; cabang ClearWeaponTarget (HID type 1) tidak dilatih draft ini | `batch_platform/bp_cheat_end_pause`, 0x3C3EA0 **reversed** terklaim | Tolak draft; menunggu run case tracked |
| 14 | `CVehicleRecording::RemoveRecordingFile` (platform/06 `vehrec_partial_draft`) | `…26RemoveRecordingFileEi` → `…19RemoveRecordingFileEi` | **Satu-satunya parsial/gate sengaja**: .md "PARSIAL" (jalur loaded+NumTimesUsed=0 butuh seed streaming Free+RemoveModel) dan badan draft placeholder vakum `c.check(true, …)` mengklaim 11 simbol sekaligus. Integrator benar melewatkan case ini | **Tidak**: placeholder tidak memanggil fungsi apa pun di kedua sisi; mengklaimnya = verified melebihi bukti | `platform15/plat15_25_cvehiclerecording_4`, 0x3EC67C **verified** (jalur generik tracked, bukan draft ini) | Tolak draft mutlak; sudah verified jalur lain |
| 15 | `CPickups::DoMoneyEffects` (platform/08 `pickups`) | `…13DoMoneyEffectsEP7CEntity` → `…14DoMoneyEffectsEP7CEntity` | Typo klaim+pair; .md "L" (langsung) | Ya: entity+matrix fabrikasi, TimerMs 0/1000/500000, bandingkan matrix spin utuh | `platform15/plat15_08_cpedpath_6`, 0x3E8294 **verified** | Tolak draft; sudah verified |
| 16 | `RpGeometry2dEffectCopy` (worldaudio/01 `rw_callbacks`) | klaim `_ZL28RpGeometry2dEffectCopyPvPKvii` → `_ZL22RpGeometry2dEffectCopyPvPKvii`; pair draft sudah `22` | Typo klaim saja; .md kelas A. Case tracked nama sama persis, ejaan terkoreksi | Ya, dengan gate tercatat: slot plugin di-null-kan lewat `g2dEffectPluginOffset` ter-seed sama, bandingkan return + geometry utuh; tapi bila `gpair(offset)` gagal, sub-cek copy dilewati diam-diam (klaim tetap tercatat) — kelemahan yang ikut terbawa ke case tracked | `ws01/rw_callbacks` (test_wave17), 0x6C0E04 **reversed** terklaim | Tolak string klaim draft; menunggu run case tracked (gate offset di atas layak dicek saat run) |
| 17 | `CShadowCamera::GetRwRenderTexture` (worldaudio/04 `wa04_ctor_getters_free`) | `…21GetRwRenderTextureEv` → `…18GetRwRenderTextureEv` | Typo klaim+pair; .md getter langsung. Case tracked nama sama persis, ejaan terkoreksi, plus case wave19 kedua | Ya: getter 8 byte, `self+0x08` di-seed fakeTex, bandingkan pointer hasil dua sisi | `worldaudio/wa04_ctor_getters_free` (test_wave17) + `worldaudio/wa04_w19_shadowcamera` (test_wave19), 0x6DBEEC **reversed** terklaim | Tolak draft; menunggu run case tracked |

## 2. Kesimpulan & tindak lanjut

- TERAMATI: 17 klaim draft = 13 typo klaim+pair + 2 typo klaim
  saja + 1 placeholder parsial vakum + 1 bare-duplikat; 16 string
  draft tidak punya baris ledger. Nama benarnya: 18 baris ledger,
  18/18 sudah terklaim tracked, 10 verified + 8 reversed.
  Tidak ada yang terlewat dari daftar belum-terklaim, dan hanya
  `RemoveRecordingFile` yang memang parsial/gate — itu pun sudah
  verified lewat case generik.
- INFERENSI: badan draft (selain placeholder #14 dan bentuk
  klaim #8) pada dasarnya adapter A/B langsung yang jujur
  sesudah ejaan mangled diperbaiki — terbukti sebagian memang
  diintegrasikan integrator dengan koreksi itu (hudui eksplisit,
  `car_ctrl_a_5`/`rw_callbacks`/`wa04_ctor_getters_free` nama
  case sama), sisanya digantikan case generik/khusus tracked
  yang mengklaim simbol yang sama. Mengintegrasikan draft lagi
  hanya menduplikasi klaim yang sudah ada.
- Rekomendasi: **integrasi 0, tolak 17/17 apa adanya.** 14 file
  draft terkait (`gameanim/01,03,04`, `hudui/01,03`,
  `library1/jpeg-decompress`, `library2/04`, `pedvehicle/02`,
  `platform/01,03,06,08`, `worldaudio/01,04`) tidak lagi perlu
  dibiarkan menunggu keputusan — boleh dihapus bersama draft
  `.cpp` slice lain per `proposals-audit.md` §4. Kenaikan
  berikutnya untuk 8 baris reversed di tabel hanya dari run
  perangkat atas case tracked-nya — BELUM TERBUKTI sampai run
  itu terjadi (ADB masih offline).
