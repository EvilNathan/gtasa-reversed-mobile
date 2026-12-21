# Batch42 inventaris sisa — verified 14.414/18.265, sisa 3.851

HEAD `2fca194` (batch40/41). Inventaris host saja, tanpa ADB/run baru.
Sumber: `ledger/functions-arm64.csv` × `ledger/status-overrides.csv`
(konsisten penuh: 0 mismatch status per baris; overrides 18.237 baris =
14.414 verified + 3.823 reversed, selisih vs ledger semata baris nama
duplikat/qualified), parse `DT_TEST` di `device-test/native/tests/*.cpp`
(240 file, regex persis `tools/gen_includes.py`, klaim qualified
`mangled@0xADDR` di-resolve per alamat), `AUDIT-BATCH.md`,
`RUN-PLAN-BATCH.md`, `RESULTS.md` (ekor batch38–41),
`proposals/batch38/*.md`, dan arsip hasil mentah
`~/workspace/gtasa-results/**/*.jsonl` (506 file, 84.402 record case;
di luar repo — klasifikasi riwayat di §4 bergantung arsip ini).
Label: TERAMATI = hitung/parse langsung; INFERENSI = penilaian;
BELUM TERBUKTI = belum ada bukti perangkat.

Catatan kebasian dokumen: `AUDIT-BATCH.md` berhenti di HEAD `39a0939`
(batch9/10, verified 12.636, sisa belum terklaim 37) dan
`RUN-PLAN-BATCH.md` di batch25 (verified 12.636, pending 251 grup) —
keduanya sudah dieksekusi (B1–B22 + batch34–41, `RESULTS.md`) dan
**tidak** boleh dipakai sebagai antrean kini. `native/cases.inc` di tree
juga tertinggal: 16.296 case ter-gen vs 16.360 case hasil parse tree
(+64 case diag batch40/41 belum ter-gen; wajib regen saat build APK
berikutnya, klaim unik tidak berubah).

## 1. Kesimpulan utama (TERAMATI)

**Sisa bukan masalah cakupan case, tapi case yang belum pernah lulus.**
Dari 3.851 baris `reversed` (belum verified):

- **3.822 (99,2%) sudah terklaim** `DT_TEST`; hanya **29 baris/504 byte
  belum terklaim** (§5) dan untuk 29 itu tidak ada adapter jujur tersisa.
- Inventaris case: **16.360 case, 298 grup filter, 26.510 instans klaim,
  18.236 baris ledger terklaim unik** (0 klaim tak ter-resolve, 0 bare
  ambigu), 362 case diag 0-klaim. Plafon inventaris =
  **18.236/18.265 (99,84%)**; plafon itu aritmetika klaim, bukan janji.
- 4.938 case memuat ≥1 klaim reversed; 2.917 sisa diklaim tepat 1 case,
  905 diklaim 2–9 case (varian fixture), dan hanya 7 sisa diklaim >1
  grup — atribusi per grup di §3 praktis eksklusif.
- Konsentrasi: 10 grup teratas memuat 1.453 sisa (38%), 17 grup
  menutup 50% sisa terklaim, 45 grup 75%, 91 grup 90% (dari 216 grup
  yang memuat sisa). Batch berikutnya cukup menyentuh ±15 grup.

## 2. Sisa per subsystem (game) dan per library (TERAMATI)

Game: verified 12.824/16.157, sisa **3.333**. Library/CRT: verified
1.590/2.108, sisa **518**. Total sisa 3.851 baris / 2.086.452 byte.
Ukuran sisa: ≤16 byte 320, 17–64: 487, 65–256: 1.216, 257–1.024:
1.317, >1.024: 511 — sisa didominasi badan menengah/besar, bukan stub.

| Subsystem (game) | Total | Verified | Sisa | Sisa terklaim | % verified |
|---|---:|---:|---:|---:|---:|
| RenderWare | 2.341 | 1.489 | **852** | 852 | 63,6% |
| World/Streaming | 887 | 523 | **364** | 363 | 59,0% |
| Core/Math | 1.364 | 1.030 | **334** | 333 | 75,5% |
| Vehicle | 749 | 487 | **262** | 262 | 65,0% |
| Platform/Input | 991 | 744 | 247 | 247 | 75,1% |
| Ped | 896 | 671 | 225 | 225 | 74,9% |
| Audio | 820 | 601 | 219 | 219 | 73,3% |
| HUD/UI | 1.147 | 931 | 216 | 216 | 81,2% |
| Game/Other | 620 | 474 | 146 | 119 | 76,5% |
| Entity/Physics | 156 | 56 | 100 | 100 | 35,9% |
| Collision | 148 | 85 | 63 | 63 | 57,4% |
| Events | 929 | 872 | 57 | 57 | 93,9% |
| Models | 223 | 176 | 47 | 47 | 78,9% |
| Weapons | 101 | 54 | 47 | 47 | 53,5% |
| FX | 437 | 393 | 44 | 44 | 89,9% |
| Tasks | 3.852 | 3.813 | 39 | 39 | 99,0% |
| SaveLoad | 159 | 126 | 33 | 33 | 79,2% |
| Animation | 277 | 255 | 22 | 22 | 92,1% |
| AI/Population | 32 | 21 | 11 | 11 | 65,6% |
| Scripting | 12 | 10 | 2 | 2 | 83,3% |
| Camera | 9 | 7 | 2 | 2 | 77,8% |
| Mobile UI | 7 | 6 | 1 | 1 | 85,7% |

Library per bucket (klasifikasi `bucket()` di
`tools/generate_ledger.py` atas `source_file_dwarf`, sama dengan
`docs/PROGRESS.md`):

| Library | Total | Verified | Sisa | % verified |
|---|---:|---:|---:|---:|
| OpenAL Soft | 424 | 283 | **141** | 66,7% |
| jpeg | 210 | 121 | **89** | 57,6% |
| mpg123 | 272 | 197 | **75** | 72,4% |
| nv libs | 160 | 91 | **69** | 56,9% |
| war_media | 50 | 9 | 41 | 18,0% |
| OSWrapper Android | 168 | 132 | 36 | 78,6% |
| zlib | 76 | 56 | 20 | 73,7% |
| libpng | 438 | 421 | 17 | 96,1% |
| global ctors / other | 143 | 129 | 14 | 90,2% |
| game service | 88 | 80 | 8 | 90,9% |
| OSWrapper base | 76 | 70 | 6 | 92,1% |
| OSWrapper other | 3 | 1 | 2 | 33,3% |

Semua 518 sisa library terklaim. Class terbesar di sisa (397 class):
tanpa class 1.466 (RW/library/free function), lalu CCarCtrl 95,
CStreaming 76, CAEVehicleAudioEntity 59, CVehicle 57, CEventHandler
53, CPed 49, CFileLoader 48, CObject 41, CVehicleModelInfo 40,
CWaterLevel 39, CCam 37, CWorld 37, CAutomobile 34, Interior_c 32.

## 3. Kelompok sisa terbesar per grup case (TERAMATI)

`Sisa` = baris reversed unik yang diklaim grup itu; `pass*`/`fail`/
`crash`/`mix` = klasifikasi riwayat §4 atas sisa grup itu.

| Grup | Sisa | Case | Case ber-sisa | Verified grup | pass* | fail-only | crash-only | fail+crash |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| wave15 (RW, test_wave15_rw) | 324 | 492 | 324 | 8 | 0 | 0 | 35 | 289 |
| hud_wave15 | 214 | 2.420 | 1.286 | 442 | 55 | 0 | 158 | 1 |
| vehicle_wave14 | 182 | 992 | 728 | 230 | 35 | 10 | 135 | 2 |
| renderware (batch1–5 RW) | 181 | 51 | 45 | 14 | 0 | 126 | 55 | 0 |
| ped_wave13 | 131 | 674 | 308 | 220 | 36 | 4 | 85 | 6 |
| batch2 (audioweap+library) | 90 | 29 | 29 | 0 | 0 | 3 | 11 | 76 |
| ped_wave12 | 89 | 657 | 253 | 260 | 0 | 4 | 82 | 3 |
| platform15 | 83 | 451 | 208 | 225 | 38 | 2 | 43 | 0 |
| save_wave15 | 82 | 596 | 245 | 223 | 47 | 0 | 30 | 5 |
| batch4_coremath | 77 | 9 | 8 | 0 | 0 | 0 | 77 | 0 |
| batch (library+wepentveh) | 74 | 23 | 21 | 5 | 0 | 22 | 44 | 8 |
| wave24 (RW) | 73 | 18 | 6 | 115 | 0 | 23 | 50 | 0 |
| batch3 (audioweap+library) | 71 | 53 | 53 | 0 | 0 | 13 | 7 | 51 |
| batch2_gameplatform | 68 | 68 | 68 | 0 | 0 | 68 | 0 | 0 |
| batch4world | 65 | 66 | 65 | 1 | 0 | 60 | 0 | 5 |
| world_postfx | 60 | 19 | 14 | 28 | 0 | 41 | 19 | 0 |
| batch3_coremath | 60 | 8 | 7 | 0 | 0 | 0 | 60 | 0 |
| library | 52 | 22 | 10 | 90 | 0 | 35 | 17 | 0 |
| batch4 (audioweap+library) | 48 | 34 | 34 | 0 | 0 | 2 | 6 | 40 |
| w22pipe (RW) | 47 | 12 | 7 | 6 | 0 | 0 | 47 | 0 |
| wave29 | 41 | 11 | 6 | 32 | 0 | 15 | 26 | 0 |
| wave32 (library) | 40 | 7 | 7 | 0 | 0 | 40 | 0 | 0 |
| wave31 (FX) | 40 | 13 | 7 | 0 | 0 | 0 | 40 | 0 |
| batch_coremath | 39 | 7 | 6 | 0 | 0 | 0 | 0 | 39 |
| batch5 (library) | 38 | 10 | 9 | 2 | 0 | 25 | 13 | 0 |
| wave23 (World) | 37 | 10 | 10 | 0 | 0 | 15 | 22 | 0 |
| platform | 37 | 153 | 9 | 586 | 0 | — | — | — |
| batch3world | 37 | 39 | 37 | 2 | 0 | — | — | — |
| wave27 (RW+library) | 36 | 12 | 9 | 15 | 0 | — | — | — |
| gameother | 36 | 15 | 11 | 7 | 0 | — | — | — |
| batch2_coremath | 36 | 9 | 8 | 0 | 0 | 0 | 0 | 36 |
| batch2world | 35 | 40 | 34 | 6 | 0 | — | — | — |
| libalc (OpenAL) | 34 | 13 | 7 | 34 | 0 | — | — | — |
| gl2 (RW) | 34 | 11 | 4 | 49 | 0 | — | — | — |

Keluarga grup (sisa unik gabungan): RW inti
(wave15+renderware+wave24+w22pipe+wave27+wave28+gl2+w22rq) **753**
dari 852 sisa RW; raksasa wave14/15
(hud+vehicle+ped12/13+platform15+save) **781**; coremath batch1–5
**229**; batch2/3/4/5+batch (audioweap/library) **321**; world batch
(batchworld s.d. batch5world) **155**; gameplatform batch2–4 **93**.

## 4. Riwayat hasil: belum pernah lulus vs pernah pass tapi ter-veto

Klasifikasi tiap baris sisa dari seluruh arsip jsonl (status terbaik
yang pernah tercatat untuk simbol itu, semua HEAD):

| Kelas riwayat | Baris | Arti |
|---|---:|---|
| Pernah pass, tetap reversed | **251** | Ter-veto (233 juga pernah non-pass) atau pass di file tak ter-apply (18 pass-only) |
| Fail-only | 1.387 | Badan/setup jalan, log/state beda |
| Crash/timeout-only | 1.533 | Tak pernah selesai satu case pun |
| Fail + crash/timeout | 651 | Campuran antar varian/run |
| Tak pernah terlihat di arsip | 29 | Persis 29 baris belum terklaim §5 |

Jadi **setiap sisa terklaim sudah pernah jalan di perangkat** dan
belum pernah lulus bersih — tidak ada antrean "belum pernah di-run"
yang tersisa di inventaris ini (dengan catatan arsip tak lengkap untuk
era awal: 3.140 baris verified juga tak terlihat di arsip, jadi
"tak terlihat" ≠ "tak pernah jalan" secara umum; untuk sisa, 29 itu
cocok persis dengan yang belum terklaim).

Pola per subsystem (pass* / fail-only / crash-only / mix):
RenderWare 5/299/222/326; Library 4/242/204/68; World 11/255/49/48;
Core/Math 2/71/221/39; Vehicle 36/62/148/16; Platform 64/119/62/2;
Ped 38/11/167/9; Audio 5/59/83/72; HUD 58/0/157/1; Entity 0/44/24/32;
Collision 0/46/16/1; Events 0/20/37/0; Weapons 2/18/0/27;
FX 0/2/42/0; Tasks 7/5/23/4; SaveLoad 18/0/11/4; Animation 0/2/20/0.

251 ever-pass terkonsentrasi: save_wave15 47 + platform15 38
(keduanya pass **di run batch40 terakhir** tapi ter-veto non-pass
varian lain dalam agregat yang sama — TERAMATI jsonl batch40),
hud_wave15 55, ped_wave13 36, vehicle_wave14 35, tasks_wave11 ±7,
sisanya tersebar. Ini kelanjutan persis "Cluster 1 veto varian usang"
`proposals/batch38/world-hud.md` (150 baris saat itu, estimasi
+110–140) yang belum dieksekusi; batch39/40 justru menambah veto
save/platform di atasnya.

## 5. Belum punya case: 29 baris (TERAMATI, plafon keras)

- 27 fragmen `e843419@…` 8 byte (Game/Other, 216 byte) — bukan badan
  callable; hanya jalur reklasifikasi kebijakan.
- `IdleThread(void*)` 4 byte (Core/Math, 0x4D7B84).
- `CPlayerSkin::RenderFrontendSkinEdit()` 284 byte (World/Streaming,
  0x6D5A64) — crash sebelum sink (AUDIT-BATCH §12/RUN-PLAN §1).

Tidak ada adapter jujur untuk ketiganya dalam keadaan source sekarang
(INFERENSI, konsisten audit batch10–24). Estimasi kenaikan dari
kelompok ini: **0** tanpa keputusan kebijakan reklasifikasi.
Menulis adapter baru untuk sisa lain = duplikasi klaim (99,2% sudah
terklaim), bukan kenaikan — pekerjaan batch42 adalah triase
fixture/rev + keputusan veto + rerun, bukan adapter baru.

## 6. Prioritas batch42 + estimasi kenaikan realistis (INFERENSI)

Kalibrasi jujur: batch38–41 (4 lapis fix+rerun) menaikkan verified
14.307→14.414 (+107; dari basis Windows 14.345: +69) — rerun cluster
yang gate-nya terbuka menghasilkan puluhan, bukan ratusan, per lapis.
Estimasi di bawah per lapis kerja setara, BELUM TERBUKTI sampai rerun.

1. **Keputusan veto varian usang + pensiun varian superseded —
   pool 251, estimasi +120–180.** Termurah dan terbesar per satuan
   kerja. Varian kaya lulus, varian generik lama crash/fail,
   `--veto` memblokir semua (hud `_z` 55, ped13 base 36, vehicle
   `_x` 35, save 47, platform15 38, tasks ±7). Butuh keputusan
   koordinator: hapus klaim varian superseded atau turunkan jadi
   diag 0-klaim, lalu rerun subset 6 grup + apply multi-file
   `--veto`. Tanpa keputusan itu pool ini tetap 0.
2. **World gate rerun yang tertunda sejak batch35–37 — pool ±252
   (world batch 155 + world_postfx 60 + wave23 37), estimasi
   +40–70.** Fix gate/setup sudah di tree; batch39/40 tidak
   menyentuh grup world. Mayoritas fail-only checks kecil (badan
   belum jalan): batch4world 60/65 fail-only, world_postfx 41/60.
   Rerun dulu tanpa kode baru, triase lapis berikut dari firstFail.
3. **Coremath batch1–5 lapis berikut — pool 229, estimasi +30–70.**
   batch_coremath baru terbuka di batch40 (0/7 crash → 1 pass/6
   fail); batch2/3/4_coremath masih crash-only penuh (36+60+77).
   Satu akar fixture bersama (seed-name/GOT cache) berpotensi
   membuka empat grup sekaligus; Core/Math sisa 334 adalah
   subsystem terbesar ketiga.
4. **Audioweap/library batch2/3/4 + batch/batch5 — pool 321,
   estimasi +40–80.** Akar timeout sudah difix batch39 (memcpy-sink
   PLT), kini fail/crash terbaca (batch_audio 16/37 pass batch40).
   Menyentuh Audio 219 + Library 518 sekaligus; di dalamnya
   libalc/OpenAL (sisa grup 34, OpenAL total 141) dan jpeg/mpg123/
   nv/war_media (89/75/69/41) menunggu triase per keluarga.
5. **RW wave15 + renderware — pool 505 dari 753 keluarga RW,
   estimasi +30–60.** Terbesar absolut tapi terberat: 0 ever-pass,
   wave15 289/324 fail+crash campuran, renderware 126 fail-only.
   State queue/GL-emu, bukan resolusi simbol (batch38 slice B).
   Kerjakan per sub-keluarga (emu-imm/gl2toes2 bersih _ZL dulu),
   jangan adapter baru.
6. **Crash-only raksasa sesudah veto — pool ±460 (hud 158, vehicle
   135, ped12/13 167), estimasi +20–50.** Wajib lokalisasi sisi
   crash dulu (diag orig-saja/rev-saja per class: CPed,
   CClothesBuilder, CVehicle/CBike/CAutomobile, CMenuManager/
   MobileMenu) sebelum seeding massal; sebagian jujur butuh infra
   live (GL/font/file/clump) dan mungkin tak ter-A/B.
7. **Ekor subsystem kecil — pool ±350 (Entity 100, Collision 63,
   Events 57, Models 47, Weapons 47, FX 44, Tasks 39, Animation
   22, SaveLoad di luar veto ±15), estimasi +20–40.** Fail-only
   dominan di Entity/Collision/Models (44/46/22) = triase log
   terbaca; FX wave31 40 crash-only satu grup; Weapons 27 mix.

Total realistis satu lapis batch42 (prioritas 1–4 + sebagian 5–7):
**+250–450 → ±14.660–14.860 (80,3–81,4%)**, dengan syarat keputusan
veto diambil; tanpa veto, **+130–270**. Plafon inventaris tetap
18.236 (99,84%); sisa sesudah batch42 tetap didominasi RW (852),
crash-only raksasa, dan library non-OpenAL — ketiganya pekerjaan
multi-lapis, bukan satu batch.

Urutan eksekusi yang disarankan: (a) keputusan veto + pensiun varian,
rerun subset veto; (b) rerun world batch/postfx/wave23 apa adanya;
(c) triase coremath dari marker batch40; (d) triase audioweap/library
dari firstFail batch39/40; (e) baru RW/crash-only per sub-keluarga.
Setiap rerun: regen `cases.inc` dulu (tree 16.360 vs ter-gen 16.296),
apply satu invokasi multi-file `--veto` per checkpoint, verified
hanya naik dari pass perangkat.
