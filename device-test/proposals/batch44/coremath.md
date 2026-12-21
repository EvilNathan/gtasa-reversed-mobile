# Batch44 coremath — fix badan terbukti A/B batch43 + crash terlokalisasi

HEAD `fada80a`, verified 14.679/18.265. Host saja, tanpa ADB.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.
Hasil batch43: batch_coremath 1/6 fail, batch2 1/2/6crash,
batch3 1/1/6crash, batch4 1/0/8crash, batch5 6/6 fail.
Diag setup pass semua: crash/fail kini di badan klaim/script.

## Fix badan rev terbukti firstFail (source/game/Core)

1. `FileLoader.cpp LoadCullZone` mirror: input `1..9 300 10 11 12 13`
   orig `AddMirrorZone(...,300,13,10,11,12)`, rev lama
   `...,300,10,11,12,13`. Ekor dirotasi `f[12],f[9],f[10],f[11]`.
2. `LoadCarPathNode` detached: orig `...,1,1,6(f10),0,0,30(width),0,9`,
   rev lama width sebelum f10. Posisi ditukar (decl extern ikut).
   Jalur non-detached sudah sama di log sebelum diff.
3. `LoadClumpObject("123")` orig ret=-1, rev ret=123 (`return id`
   sesudah sscanf mengisi id). Jadi `return -1`; pola sama
   `LoadAnimatedClumpObject` short (fail ke-2 modeldef, INFERENSI
   dari failures=2 + kode identik).
4. `MainFree.cpp Idle`: `RenderState(1,1)` → `(1,0)`; batch5 pump
   logdiff@21 orig `RwRenderStateSet(int1,null)`, rev `(int1,int1)`.

Perkiraan: batch_coremath_path (1 fail) dan modeldef (2 fail)
berpeluang pass penuh; ipl cull + pump script-utama membaik,
sisa fail case itu belum terlihat firstFail-nya.

## Fix oracle test (5 file coremath saja)

1. **Crash-guard per setup/skrip+sisi** (semua 5 file): sigsetjmp
   SIGSEGV/SIGBUS/SIGABRT/SIGILL/SIGFPE hanya armed di
   setupCase/runScript(s), handler lama dipulihkan. Crash jadi
   fail terbaca `crash sideN sig11 last=<log/stage terakhir>`
   (stage = label sink saat patch setup; last = baris log
   terakhir saat invoke), skrip/sisi lain tetap jalan. 20 case
   crash batch43 (batch2 6 + batch3 6 + batch4 8) tidak lagi
   menelan seluruh case tanpa nama skrip. Crash tetap fail —
   bukan verified, hanya terlokalisasi. Risiko dinyatakan:
   crash di dalam malloc/lock bisa membuat skrip berikut
   deadlock/timeout; case itu memang sudah crash sebelumnya.
2. **Detail fail bernama**: want-missing/absent-hit/asing disebut
   eksplisit (batch5 entity/maininit/render2d/frontend fail
   tanpa logdiff/state-diff = model-check, dulu tak bernama);
   logdiff menyertakan ukuran log dua sisi (batch3 world
   @28821); state-diff diganti `statefields[...]` field beda
   saja maks 6 (state utuh terpotong 511 byte di firstFail
   batch1 stream/world/misc).
3. **Tag `stack`** di ptrTag (semua 5, pola batch*_world):
   temp stack badan klaim (dtor this CColModel/CMatrix, ref
   CVector/CRect) alamat beda antar sisi → dulu asing-vs-asing.
   Terbukti batch2 world @4 `CMatrix::~(asing)`.
4. **batch4/5 `rebuildPtrRanges` sesudah storage global terisi**
   (dulu sebelum loop global): case pertama proses (cam/entity)
   ranges tanpa global sama sekali → ptr global asing + hash
   state mentah; case berikut diam-diam memakai storage basi
   case sebelumnya. Ini kandidat akar fail entity batch5
   (case pertama, tanpa logdiff).
5. **batch5 callback MoveTexturesCB**: cek `dladdr` fbase ==
   revBase, bukan tebakan `revBase+0x1000000` (batch43 rev
   cb=asing, orig cb:MoveTexturesCB).
6. **batch2 exclude simetris** `CEntity::ResolveReferences` +
   `CColModel::~CColModel`: dipanggil se-TU di rev
   (direct/inline, lolos GOT recorder), orig via PLT tercatat
   lalu rev langsung sink berikut (d0 @3 ResolveReferences vs
   CPlaceable::~; world @4 CColModel::~ vs CMatrix::~). Badan
   asli jalan kedua sisi; want "ResolveReferences" dihapus.
   State referensi/member tetap dibandingkan.

## Verifikasi host (TERAMATI)

NDK `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
-fsyntax-only`: 5 TU test coremath OK; `FileLoader.cpp` +
`MainFree.cpp` (`-Isource`) OK. Tanpa run perangkat, tanpa
commit/push, file bersama tidak disentuh.

## BELUM TERBUKTI / lapis berikut

- Akar 20 crash belum diketahui; rerun koordinator kini
  menghasilkan nama skrip+sisi+log terakhir per crash, dan
  skrip lain dalam case yang sama ikut terukur. Dari situ
  triase seed-vs-badan per skrip, bukan per case.
- batch1 ipl sisa 4 fail, stream 7, world 7, misc 4: firstFail
  berikut sesudah fix cull/path/modeldef + statefields akan
  menamai field/script-nya.
- batch3 world logdiff@28821 (GetPedsGroup vs CanBeDeleted,
  log ±28,8 rb baris): divergensi loop ShutDown/ClearArea
  belum ditriase; ukuran log dua sisi kini ikut dilaporkan.
- batch5 entity/maininit/render2d/frontend: want/absent/asing
  kini bernama; ranges-fix mungkin menutup entity.
