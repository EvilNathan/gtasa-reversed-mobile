# Batch47 coremath — preset P/S tertimpa, callback nullptr, badan FileLoader/PlayerInfo

HEAD `d24b0ec`, verified 15.039/18.265. Host saja, tanpa ADB.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.
Batch46: batch_coremath 2/7, batch2 1/9 (init crash sig6),
batch3 1/8, batch4 1/9, batch5 10/12.
Format record SUDAH diterima apply: dry-run `--veto` 5 file
coremath batch46 exit 0, raised=0 (12 pass sudah verified),
init kini crash `{"crash":"signal 6"}` bukan detail kosong.

## 1. Akar besar: preset sink 'P'/'S' tertimpa (batch4/5)

Handler batch4/5 dua rantai else-if: rantai pertama
menulis retX preset pointer/string + log `ret=F15`,
rantai kedua jatuh ke else terakhir
`cap.retX = preset.i` (=0). Badan menerima null
padahal log mengaku F15/F23. Batch2/3 satu rantai,
tidak kena. TERAMATI dari kode + gejala batch46:
batch5 entity GetFirstAtomic ret=F23 di log tetapi
RpSkinGeometryGetSkin tak terpanggil (atomic null),
render2d DisplayTargettingDebug(null) walau preset
FindPlayerPed fab15 + seed Players batch46; batch4
cam/camera/player/firerope crash dua sisi dari ptr
sink null (GetPad/FindPlayerPed/dll).
Fix: else terakhir hanya bila ret bukan 'P'/'S'
(batch4+5). Risiko: jalur non-null kini benar-benar
jalan (termasuk alloc -> fab23 arena, bukan null);
script yang selama ini lulus lewat jalur null bisa
berubah log/crash — itu jalur yang memang dirancang
preset/want-nya, rerun yang membuktikan.

## 2. Callback rev nullptr men-tag kata nol (batch1)

`rev__ZN11CFileLoader19SetRelatedModelInfoCB...`
mangling salah (19, benar 21) -> revNamedFn nullptr
-> hashNorm/normWord mencocokkan kata 0 dengan
callback nullptr: semua kata nol rev jadi tag
`fab4000000000001`, orig tetap 0. Itu fabdiff
batch46 stream/world/misc (fab0+0x40/0x8/0x18...
0 vs fab4...001), bukan tulisan badan. Fix:
mangling 21 + guard `q &&` di ptrTag/hashNorm/
normWord. Audit semua nama `rev_` 5 file coremath
terhadap libdtrev: hanya ini yang hilang.

## 3. Badan reversed (disasm)

1. `LoadEntryExit` (FileLoader.cpp): empat int
   sesudah name tidak lurus. Disasm 0x556B80: sscanf
   trailing (a,b,c,d) ke sp+0x70/6c/68/64, AddOne
   membaca (a,c,d,b); default b=2,c=0,d=24, slot a
   tidak di-store orig (uninit bila trailing absen,
   rev pakai 0 — BELUM TERBUKTI default a).
   Batch46: input 24 1 2 3 orig AddOne 24,2,3,1.
2. `LoadAnimatedClumpObject`: empat flag pertama
   terbalik. Disasm 0x554DD4 csel ne memilih versi
   orr: bit model 2/4/8/0x10 SET bila bit flags
   0xC/0x8/0x40/0x80 ada. Batch46 m_flags orig
   0xfbb7 vs rev 0xfba9 (fabdiff fab0+0x28).
   Dua flag terakhir (0x200000, 0x20) sudah benar.
3. `CPlayerInfo::EvaluateCarPosition`: kondisi
   terbalik. Disasm 0x4F02D8 fcmp score,best; b.lt
   ret — GetNearestCarDoor bila score >= best.
   Batch46 playercam orig score tetap 1000, rev 0.
   Seed script bestScore 1000 -> -1 agar jalur
   pintu terpicu (skor script 0).

## 4. Spec/oracle

1. ProcessColModels batch3 spec 9 char
   `pmpmpppro` untuk 8 arg mangling: char terakhir
   membaca stack sampah sebagai bool (41 vs 128).
   Jadi `mpmpppro` (sama batch2). Audit spec-vs-
   mangling terprogram batch2-5: sesudah fix ini
   0 mismatch (1 false-positive template
   CStreaming::RenderEntity).
2. GetModelInfo#id spec `sq` -> `sp` batch3/4/5:
   &id out-param murni, q membaca slot belum
   terinisialisasi pemanggil (FindRelatedModelInfoCB
   orig 124 sisa stack vs rev sampah). Batch1 sudah
   s,p. Nilai tertulis tetap dicek hilir
   (SetModelInfoIndex).
3. Invert batch3 spec `mm` -> `mp`: arg2 out-param
   stack, m meng-hash sampah pra-tulis (entity
   Invert mat t orig sampah vs rev 0).
4. LoadLine sink (160) dicabut dari case loaders
   batch4: klaim LoadLevel/ObjectTypes/Scene/
   2dEffect se-TU dengan LoadLine di rev (direct/
   inline -> ReadLine sink), orig lewat GOT ->
   LoadLine sink; log asimetris. Tanpa patch,
   LoadLine asli dua sisi ke ReadLine sink.
5. d0 batch2 want VIRT@72 diganti
   ResolveReferences: D0 me-reset vptr ke vtable
   CEntity asli sebelum virt DeleteRwObject
   (disasm 0x4CA74C), stub tak pernah terpanggil.

## 5. Diagnostik rerun berikutnya

1. Armed=2 fase compare runScripts batch2-5
   (jmp terpisah): exit/abort di komparasi antar-
   skrip dulu unarmed -> crash case tanpa nama
   (batch46 batch2 init sig6; exit trap batch46
   bekerja, lokasinya di luar invoke/snap).
   Kini fail bernama `crash compare sigN last=...`.
   BELUM TERBUKTI exit-nya di compare vs teardown
   sesudah runScripts (destructor PatchSet/
   GlobalRestore/scripts) — rerun membedakan.
2. fabDiff batch2-5 (salin fab per sisi, kata
   ternormalisasi sama hashNorm, maks 6): state-
   fields hash saja (batch46 batch2 fileloader F3,
   physical F1) kini bernama offset+nilai.

## Verifikasi host (TERAMATI)

NDK `aarch64-linux-android26-clang++ -O2 -std=c++17
-fPIC -fsyntax-only`: 5 TU test coremath OK;
FileLoader.cpp + PlayerInfo.cpp (`-Isource`) OK.
Apply dry-run batch46 di atas exit 0. Tanpa run
perangkat, tanpa commit/push, file bersama tidak
disentuh.

## BELUM TERBUKTI / lapis berikut

- Batch5 entity/render2d + batch4 cam/camera/
  player/firerope/render: akar preset P/S tertutup,
  hasil rerun belum ada; jalur non-null bisa membuka
  crash/logdiff lapis berikut.
- Batch2 init: lokasi exit persis menunggu fail
  compare bernama atau tetap crash (teardown).
- Batch2 renderer/misc/fallen, batch3 renderer/
  world (logdiff@28821), firerope AddParticle vec
  + crash FxSystem Play, batch2 world mat hash:
  seed/jalur belum tertutup; fabDiff rerun menamai
  state yang beda.
- EntryExit noquote: default extraColour orig
  uninit; bila rerun orig bukan 0, itu quirk stack
  yang tidak bisa direplikasi badan rev.
