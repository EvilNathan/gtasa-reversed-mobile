# Triase fail massal seragam — run 2026-12-19-58cd5be (HEAD b842614)

Slice: batch2_gameplatform, batch4world, batch3_gameplatform, wave23,
wave45/48/65/89, batch3, batch2, batch. READ-ONLY; tidak ada source
diubah. Bukti ELF dari `device-test/build/lib/arm64-v8a/libGTASA.so`
(sha256 ab39a4ce…) + `libdtrev.so` build yang sama (mtime 2026-12-19
04:22–04:23 WIB).

Koreksi hitungan tugas vs jsonl (TERAMATI): batch3 = 49 fail + 4 crash
/53, batch2 = 23 fail + 6 crash /29, batch = 14 fail + 9 crash /23.
Semua grup slice ini 0 pass. Total slice: 298 case, 460 simbol klaim.

Kesimpulan utama: **tidak ada satu pun cluster di bawah yang terbukti
bug reversed**. Semuanya gagal di setup fixture / ekspektasi adapter
sebelum atau tanpa divergensi orig-vs-rev yang sah, kecuali sisa
library crash + sebagian log-beda yang BELUM TERBUKTI (cluster F/G).

---

## Cluster A — RsGlobal ABS64 ber-addend tertangkap findGotSlots (154 case, 182 simbol)

Grup: batch2_gameplatform 68/68, batch3_gameplatform 17/17
(firstFail `GOT orig global tidak cocok`, checks=1 failures=1);
batch2 22 case/49 simbol, batch3 47 case/48 simbol
(firstFail `batch{2,3} slot GOT data global kedua DSO`, checks=4).

Akar (TERAMATI, ELF + kode):

- `findGotSlots` di `test_batch2_gameplatform.cpp:141` dan
  `test_batch3_gameplatform.cpp:147` (juga pola sama di
  `test_batch2_audioweap.cpp` / `test_batch3_audioweap.cpp` setup
  ~:1339/~:1976) memindai **semua** relokasi DT_JMPREL+DT_RELA yang
  namanya cocok, tanpa filter tipe dan tanpa membaca `r_addend`.
- Setup lalu menuntut setiap slot `== base + origAddr` persis
  (batch2_gameplatform.cpp:1446-1452).
- `RsGlobal` (entri ke-3 kGlobs kedua file gameplatform; juga ada di
  kGlobals audioweap batch2/batch3) punya 7 relokasi di libGTASA.so:
  1× `R_AARCH64_GLOB_DAT +0` (slot GOT asli) dan 6×
  `R_AARCH64_ABS64` di .data.rel.ro dengan addend
  +0x24/+0x28/+0x34/+0x38/+0x44/+0x48 — pointer ke field di dalam
  RsGlobal. Slot ABS64 berisi `base+0xC9B320+addend ≠ base+0xC9B320`,
  jadi check pertama setup selalu gagal, fungsi klaim tidak pernah
  dipanggil. checks=1 (gameplatform) dan checks=4 (audioweap: fn,
  alamat ledger, overlap, GOT) cocok persis urutan check di kode.
- Scan semua global kGlobs/kGlobals keempat file: hanya RsGlobal yang
  punya addend ≠ 0; ABS64 addend 0 (mis. MI_*) lolos kesetaraan.

Fix persis (fixture, 4 file): filter tipe relokasi di findGotSlots
hanya `R_AARCH64_JUMP_SLOT`/`R_AARCH64_GLOB_DAT` — pola yang sudah
benar di `test_batch4_world.cpp:1507-1510`, salin itu. Alternatif:
kembalikan addend dan bandingkan `*slot == orig + r_addend`, tapi
slot ABS64 .data.rel.ro tidak boleh ikut di-patch sink, jadi filter
tipe lebih aman. Sesudah fix, 182 simbol ini baru pertama kali benar-
benar teruji A/B; hasil sesudahnya belum diketahui.

## Cluster B — batch4world: revName global tidak ter-resolve (66/66 case, 66 simbol)

firstFail `b4 setup <simbol>`, checks=2 failures=1 untuk semua.
Setup `test_batch4_world.cpp:1593`: check-1 fn/callee/callback lolos,
check-2 (:1660) gagal = revName tidak resolve atau overlap global.
Overlap orig gd0–gd5 bersih (TERAMATI, scan tabel); setiap grup gd
punya ≥1 revName yang tidak ada di dynsym libdtrev.so (TERAMATI):

| Grup | revName adapter | Bentuk sebenarnya |
|---|---|---|
| gd0,gd1,gd2 | `rev__ZL20gGenerateCopsOnBikes`, `rev__ZL25gTimeBeforeChangeVehicles` | source plain (`Streaming.cpp:84,86`) → `rev_gGenerateCopsOnBikes`, `rev_gTimeBeforeChangeVehicles` |
| gd1 | `rev__ZL16gStreamingStream`, `rev__ZL18pCurrentRenderLink` | plain → `rev_gStreamingStream`, `rev_pCurrentRenderLink` |
| gd3 | `rev__ZL23COLMISSIONMARKER_SHADOWS` | typo panjang → `rev__ZL24COLMISSIONMARKER_SHADOWS` |
| gd5 | `rev__ZL24gfVolumetricCloudFader` | typo panjang → `rev__ZL22gfVolumetricCloudFader` |
| gd2 | `rev__ZN12_GLOBAL__N_114entityAreaCodeE` | tidak ter-ekspor (lihat bawah) |
| gd4 | `rev__ZL15StreakIndexList` | tidak ter-ekspor (lihat bawah) |

Dua yang tidak sekadar rename (TERAMATI):

- `entityAreaCode`: dua static anon-namespace bermangled sama
  (`ColStore.cpp:112` dan `IplStore.cpp:114`, ukuran arsip 8 dan 4
  byte). Aturan globalize build_apk.sh (hanya nama berdefinisi tepat
  1×) sengaja tidak mengekspornya. Fix: beri salah satu asm label
  unik di source lalu globalize, atau keluarkan dari gd2 /
  revName=nullptr (shared orig) dengan pengungkapan eksplisit —
  jangan dlsym nama ambigu.
- `StreakIndexList`: definisi anon-namespace di `SpecialFX.cpp:194`
  (`_ZN12_GLOBAL__N_115StreakIndexListE`, tidak ter-ekspor),
  sedangkan `SpecialFxFree.cpp:121` mereferensi extern
  `_ZL15StreakIndexList` (undefined di arsip). Ini inkonsistensi
  source rev, bukan cuma adapter. Fix: definisikan sebagai
  `static uint16 StreakIndexList[12]` di luar anon-namespace
  (→ `_ZL15…`, cocok referensi SpecialFxFree, ter-globalize jadi
  `rev__ZL15StreakIndexList`).

Fix diagnostik sekalian: pesan check setup sertakan nama global yang
gagal; pesan generik `b4 setup <simbol>` menyembunyikan akar ini.

## Cluster C — wave23: 4 global tak teresolusi (10/10 case, 37 simbol)

firstFail `_ZL12gpEntityList`, checks=5 failures=5 semua case.
`Fix` (test_wave23.cpp:5028) mendaftarkan 66 global via gpair
(:129, dlsym kedua sisi + check per global). Tepat 4 yang gagal
(TERAMATI vs dynsym kedua DSO) + 1 check agregat
`wa01 globals resolve` = 5/5:

- `_ZL12gpEntityList`: orig static tidak ter-ekspor libGTASA.so
  (rev `rev__ZL12gpEntityList` ada). Fix: sisi orig pakai
  base+0xBD3E48 (alamat di komentar `Renderer.cpp:278`), bukan dlsym.
- `_ZN9CIplStore11ms_pQuadTreeE`: typo → `_ZN9CIplStore12ms_pQuadTreeE`.
- `_ZN11COcclusion16aActiveOccludersE` dan
  `_ZN11COcclusion18NumActiveOccludersE`: typo kelas →
  `_ZN10COcclusion…` (orig ter-ekspor dengan nama itu).

## Cluster D — slot GOT wajib tidak ada di orig / typo panjang (wave48 8/8, wave65 4 case, wave89 4 case, batch 1 case)

Pola: adapter menuntut slot GOT sink/global di kedua DSO; di orig
panggilan/aksesnya direct-bl/adrp satu TU sehingga tidak ada slot,
di rev ada slot rev_. Simbolnya sendiri ada di dynsym orig
(TERAMATI, relokasi kosong di orig, JUMP_SLOT rev_ ada di libdtrev):

- wave48 semua 8 case: `_ZN18FurnitureManager_c4InitEv`
  (test_wave48.cpp:1121, required=true). Orig: InteriorManager_c::Init
  0x561d00 direct-bl ke FurnitureManager_c::Init 0x561edc; bandingkan
  FurnitureManager_c::Exit yang punya JUMP_SLOT orig.
- wave65: `_ZN20CAERadioTrackManager17TrackRadioStationEah`,
  `_ZN20CAERadioTrackManager23QueueUpTracksForStationEaPaaP14tRadioSettings`.
- wave89: `_ZN22WaterCreatureManager_c14TryToExitGroupEP15WaterCreature_c`.
- batch: `__assert2` (test_batch_library.cpp:3313, required kedua sisi).

Typo panjang nama (TERAMATI, nama benar ter-ekspor + punya slot):

- wave65 `…20GetCutsceneTrackStatusEv` → `…22GetCutsceneTrackStatusEv`;
  `_ZN5CFont17SetRightJustifyWrapEf` → `_ZN5CFont19SetRightJustifyWrapEf`.
- wave89 `…13m_sfRainVolumeE` → `…14m_sfRainVolumeE`;
  `…23aCachedMapReadResultsE` → `…21aCachedMapReadResultsE`.
- wave89 `_Z12gaBulletInfo`: orig tidak ter-ekspor dan tanpa slot GOT
  (rev_gaBulletInfo ada). Fix: seed sisi orig by-address dari ledger
  atau keluarkan redirect global itu sisi orig dengan pengungkapan.

Fix persis untuk direct-bl: jangan sekadar required=false — itu
membuat orig menjalankan callee asli sedangkan rev kena perekam
(asimetris, log pasti beda). Pilihan jujur per sink: (1) keluarkan
dari daftar sink, kedua sisi jalan asli, seed global callee; atau
(2) hook inline situs direct-bl orig. Opsi (1) termurah dan konsisten
dengan sudut direct-bl batch lain.

Sisa fail wave65 (4 case) dan wave89 (4 case) adalah log-beda /
model-hilang sesudah setup sebagian gagal (sink tak ter-patch →
fungsi asli jalan → state/log menyimpang). INFERENSI cascade fixture;
BELUM TERBUKTI bug rev sampai rerun sesudah fix cluster ini. Contoh
yang perlu dilihat ulang sesudah rerun: wave65 volumes urutan
`IsAmbienceRadioActive` vs `GetMusicMasterScalingFactor`, wave89
cannon `ent=BADPTR` vs `ent=null`.

## Cluster E — wave45 RwIm3D: model hilang, log kedua sisi sama (8/8 case, 8 simbol)

Semua firstFail `model hilang`, bukan `log beda` dan bukan slot GOT:
setup 21 check slot lolos, log orig == log rev persis, tetapi
substring want sink tidak ada di log. Artinya bukan divergensi rev;
ekspektasi/fixture adapter yang tidak cocok dengan perilaku bersama
kedua sisi.

- TERAMATI bug hitung adapter: skrip end (test_wave45.cpp:882-900)
  menghitung `sinks = g_out.size() - before` sesudah `out("ret1=…")`
  dan `out("ret2=…")` ikut masuk, jadi sinks minimal 2/1 sedangkan
  want `sinks=0` — mustahil lulus. Perbaiki urutan capture.
- Mekanisme model-hilang lain (Execute P_TRANS, RxHeapAlloc,
  slots PLAT_*, ret=INSTANCE) BELUM TERBUKTI dari jsonl: want dan
  format recorder cocok di atas kertas, layout Globals adapter ==
  RwIm3D.h, orig Transform terbukti PLT-call RxPipelineExecute dan
  membaca RwEngineInstance+globalsOffset via GOT (disasm 0x275d54).
  Fix diagnostik dulu: pesan model-hilang sertakan log aktual
  (sekarang firstFail hanya menyebut want), rerun 1 case
  (w45_transform), baru tentukan fix. Jangan ubah source rev atas
  dasar cluster ini.

## Cluster F — batch wepentveh: normalisasi pointer adapter (13 case game, 22 simbol)

firstFail `model absen dilanggar: asing` dan log-beda dengan
`type=606600976` (orig) vs `type=474656480` (rev).

- TERAMATI: `snap()` test_batch_wepentveh.cpp:499 mencetak
  `type = i32At(obj,0)` — offset 0 adalah vptr, jadi yang tercetak
  32 bit bawah alamat vtable, pasti beda antar sisi/DSO. vptr sudah
  dilog terpisah. Fix: hapus field type dari snap atau baca offset
  type entity yang benar.
- TERAMATI: `tag()` (:294) mengembalikan `asing` untuk vtable asli
  DSO hasil D0 (tidak ada di daftar fabrikasi), sehingga model-absen
  `asing` selalu dilanggar. Fix: kenali rentang vtable DSO
  base-relatif per sisi (orig base+off == rev base+off → tag sama).
- Sesudah normalisasi, rerun untuk menilai sisa log-beda yang mungkin
  nyata (BELUM TERBUKTI): laser `inScreen` orig=pos vs rev=(0,0,0),
  scan_blocks `mat=RWFRAME+32` vs `TGT6+0`, burn @6.

## Cluster G — sisa library batch/batch2/batch3: crash + log-beda (20 case, 79 simbol)

batch library 11 case (9 crash sig11, jpeg_marker fail,
openal_thread_backend assert2 = cluster D), batch2 sisa 7 case
(6 crash, trio fail), batch3 sisa 6 case (4 crash sig6/sig11,
png + mpg123 fail). jsonl tidak membawa stack/sisi crash, jadi akar
BELUM TERBUKTI: bisa fixture fabrikasi (cinfo/OpenAL state/JNIEnv)
atau bug rev library. Bukti tidak langsung ke fixture: crash seragam
lintas jpeg/OpenAL/nv/mpg123/png/alc yang tidak berbagi kode rev,
tetapi berbagi pola adapter fabrikasi+GOT-recorder.

Yang sudah terbaca sebagai divergensi nyata untuk ditindaklanjuti
sesudah crash beres (BELUM TERBUKTI bug vs ekspektasi):

- case_batch2_trio: glTexParameterf target orig 0xde1 vs rev 0x8513.
- case_batch3_png: malloc orig n=90 vs rev n=256 di log @2.
- case_batch3_mpg123: `global aa_cs` checks=35 failures=5.
- batch_jpeg_marker: `emit_message` model-absen dilanggar.

Fix persis: rerun per case dengan pemisahan sisi orig-saja/rev-saja
dan tangkap tombstone/logcat; jangan klaim verified dari grup ini
sebelum itu.

---

## Urutan fix yang diusulkan (semua fixture/adapter, kecuali 2 source)

1. Cluster A filter tipe findGotSlots (4 file) → membuka 182 simbol.
2. Cluster B rename revName gd0–gd5 + 2 keputusan source
   (entityAreaCode, StreakIndexList) → 66 simbol.
3. Cluster C 3 typo + gpEntityList by-address → 37 simbol.
4. Cluster D 4 typo panjang + kebijakan sink direct-bl + gaBulletInfo
   → wave48/65/89 (24 simbol) bisa rerun bersih.
5. Cluster F normalisasi snap/tag wepentveh → 22 simbol.
6. Cluster E fix hitung sinks + diagnostik log aktual, rerun 1 case.
7. Cluster G rerun crash per case sisi-terpisah + tombstone.

Tidak ada ledger/TARGET/samptest yang perlu disentuh untuk triase ini;
verified tidak berubah (14.039/18.265) sampai rerun perangkat
membuktikan A/B lulus.
