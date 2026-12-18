# GAME/OTHER + ANIMATION kelompok 04 — CCutsceneMgr + CMemoryHeap/Heap*/CommonSize: proposal adapter A/B

Status: DRAFT proposal (belum diintegrasikan, belum diuji di perangkat).
Draft kode pendamping: `04-cutscene-heap.cpp` di folder ini (adapter
heap lengkap untuk jalur bisa-A/B + subset cutscene bisa-A/B; include
path disesuaikan saat integrasi ke `native/tests/`).

Sumber daftar: `ledger/functions-arm64.csv`, class
`CCutsceneMgr`/`CMemoryHeap`/`HeapFreeBlockDesc`/`HeapBlockDesc`/
`CommonSize`, semua `status=reversed`. **Catatan hitungan (TERAMATI):**
ledger memuat **62 baris / 61 alamat unik**, bukan 60 — CCutsceneMgr
33 baris (bukan 32) dan CMemoryHeap 20 baris dengan C1/C2 alias di
alamat sama `0x6F6B2C` (jadi 19 alamat unik). Klasifikasi di bawah
menghitung baris ledger (62); C1/C2 dihitung dua-duanya karena
`DT_TEST` mendaftarkan mangled per baris. Source dianalisis:
`source/game/Animation/CutsceneMgr.{h,cpp}` (259+1656 baris),
`MemoryHeap.{h,cpp}` (156+472), `AnimBlendAssocGroup.h`,
pola adapter `device-test/native/tests/test_animation.cpp` +
`test_wave5.cpp` (global orig via anchor+offset) + `test_wave6.cpp`
(fake pool/recording vtable), `framework.h`, `device-test/README.md`,
`build_apk.sh` (mekanisme prefix `rev_`).

## Ringkasan klasifikasi

| Kelas | Jumlah (baris) | Arti |
|---|---:|---|
| bisa-A/B | 37 | Jalur utama bermakna terisolasi dengan seeding fabrikasi; output/efek dibandingkan bitwise (pointer dinormalisasi ke offset) |
| parsial | 18 | Hanya gate/early-out/subset keadaan yang terisolasi; jalur utama butuh state game/file/render/audio yang tidak terinjeksi |
| tidak-bisa | 7 | Tanpa gate bermakna; butuh `.CUT`/`.IFP`/`.DAT` di `ANIM\CUTS.IMG` + streaming/player/camera/audio live |
| **Total** | **62** | 61 alamat unik (C1/C2 CMemoryHeap alias) |

Per class: heap family 29 baris = 28 bisa + 1 parsial (`ParseHeap`).
CCutsceneMgr 33 = 9 bisa + 17 parsial + 7 tidak-bisa. Heap adalah
kemenangan cepat terbesar kelompok ini: allocator murni di atas arena
fabrikasi, tanpa satu pun extern kecuali `ParseHeap`
(CFileMgr/CTimer) dan counter global `memMoved`.

## Temuan kunci state (TERAMATI dari source, kecuali ditandai)

### Heap (`MemoryHeap.h/.cpp`)

1. **Layout**: `HeapBlockDesc` 0x18 (blockSize 0x00, isAllocated 0x08,
   refId i16 0x0A, m_debugInfo 0x0C, m_pPrevBlock 0x10);
   `HeapFreeBlockDesc` 0x28 (link next 0x18/prev 0x20 di payload);
   `CommonSize` 0x60 (sentinel start 0x00/end 0x28, m_size 0x50,
   m_count 0x54, m_free 0x58); `CMemoryHeap` 0x78 (m_pHeap 0x00,
   m_pHeapEnd 0x08, sentinel free-list 0x10/0x38, m_pCommonSizes
   0x60, m_restrictMemoryMove 0x68, m_memUsed 0x6C, m_id 0x70).
   Blok fisik berikutnya = header + blockSize + 0x18; ukuran
   dibulatkan ke kelipatan 16.
2. **Quirk yang menentukan seeding** (semua TERAMATI di .cpp):
   ctor hanya men-null-kan `m_pHeap` (sisa objek tak tersentuh);
   `Init(useCommonSizes=false)` tidak menulis `m_pCommonSizes`;
   sentinel `m_endFreeBlock.hb.blockSize` hanya ditulis 32 bit
   bawah (0x7FFFFFFF), separuh atas warisan isi objek lama;
   `first->pad/refId/m_debugInfo`, link luar sentinel, dan
   `CommonSize` bin 0 `m_count` tidak disentuh; `CommonSize::Init`
   tidak menyentuh blockSize sentinel/link luar. Konsekuensi:
   **prefill objek+arena kedua sisi dengan pattern identik**
   (mis. byte 0xA5 bergradasi) sebelum tiap trial, lalu bandingkan
   penuh — quirk tak-tersentuh jadi terlihat dan tetap bitwise sama.
   Prefill `m_pCommonSizes=0` wajib untuk jalur tanpa common sizes.
3. **Normalisasi pointer wajib**: arena kembar (ukuran sama, mis.
   0x10000) + objek kembar; sesudah tiap langkah salin objek+arena,
   ganti setiap lane 8-byte yang menunjuk ke arena/objek sendiri
   menjadi `offset+1` (0 tetap 0), bandingkan `expectMem`. Return
   pointer dibandingkan sebagai offset dari basis arena. Payload
   pengguna diisi marker kecil (bukan nilai mirip pointer) agar scan
   normalisasi tidak salah tafsir.
4. **`memMoved`** hanya dideklarasikan (`MemoryHeap.h:101`), tidak
   didefinisikan di `source/` → di libdtrev undefined, bind ke
   salinan original (bersama) atau stub objek `gen_stubs.py`
   (BELUM TERBUKTI mana). Perlakukan snapshot/delta: baca sebelum,
   panggil satu sisi, delta = sesudah−sebelum, bandingkan delta
   orig vs rev; jangan asumsikan dua salinan.
5. **Jebakan input** (hindari di adapter, semua quirk TERAMATI):
   `Malloc(0)`/`Free` blok ukuran 0 dengan common sizes aktif
   mengindeks bin −1 (baca/tulis sebelum array); `IntegrityCheck`
   dengan refId ≥20 atau refId negatif ≠−1 overflow array stack
   `usedByRefId[20]`; `FindSmallestFreeBlock` tanpa sentinel
   ber-blockSize raksasa jalan terus (hang/segfault) — selalu akhiri
   list fabrikasi dengan sentinel 0x7FFFFFFF; `MoveMemory(ptr,ptr2,
   alignment)` alignment 0 / bukan pangkat dua membuat aritmetika
   `&-alignment` kacau — pakai 16/64 dan `ptr2` di dalam blok;
   `Shutdown` mem-`free(m_pHeap)` — arena untuk case ini harus
   hasil `malloc` per sisi, bukan buffer statis, dan tidak boleh
   disentuh sesudahnya (double-free bila case diulang tanpa Init
   ulang). `Realloc`/`Malloc` ukuran > arena harus return nullptr
   kedua sisi (uji, jangan dihindari).
6. `ParseHeap` satu-satunya heap yang keluar: `CFileMgr::
   OpenFileForWriting("heap.txt")` + `CTimer::Stop/Update` (keduanya
   sudah reversed → sisi rev memanggil `rev_` mereka, statik timer
   per-sisi). Path relatif terhadap cwd proses app (BELUM TERBUKTI
   writable/terbaca dari adapter); kedua sisi menulis file yang sama
   bergantian. Parsial: buktikan tidak crash + state heap tak berubah
   + (bila file terbaca) snapshot isi `heap.txt` di antara panggilan
   orig/rev dan bandingkan; jangan jadikan verified hanya dari
   tidak-crash bila isi file tidak terbukti terbaca.

### Cutscene (`CutsceneMgr.h/.cpp`)

7. **Semua member statik, class kosong (0x1)**. Statik per-sisi:
   orig di alamat tetap (header: `ms_cutsceneName` 0xC43680,
   `ms_cutsceneAssociations` 0xC43688, `ms_cutscenePlayStatus`
   0xC436A8, `ms_cutsceneTimer` 0xC436AC, `ms_cutsceneOffset`
   0xC436B0, `ms_numCutsceneObjs` 0xC436BC, `ms_pCutsceneObjects`
   0xC436C0, array nama/model/teks 0xC43850.., `ms_cutsceneLoadStatus`
   0xBA8920 + flag bool 0xBA8924..0xBA892A, `ms_pCutsceneDir`
   0xBA8930, append arrays 0xBA8938.., `ms_useCutsceneShadows`
   0x867978) — akses orig via anchor ledger (`Initialise`
   0x469AF4) + offset, pola `test_wave5.cpp`; rev via
   `revFn("_ZN12CCutsceneMgr<len><nama>E")`. **Snapshot/restore
   semua statik yang disentuh** di akhir case (fork-per-case
   memberi proses segar, tapi urutan orig→rev dalam satu case
   wajib mulai dari seed identik).
8. **Global file-local tidak bisa diseed di sisi rev**:
   `bEverythingRemoved` (orig 0xBA95BC), `gNumPlayerWeapons`/
   `gPlayerWeapons[13]`/`gPlayerAmmo[13]`, `g_bCutSceneFinishing`,
   `bCameraAvailable` (orig 0xC45B00) adalah anonymous-namespace
   static di reversed; nama simbol lokalnya tidak stabil untuk
   `revFn`. Di proses segar semuanya false/0 — itu satu-satunya
   keadaan yang bisa diuji jujur. Ini yang menahan
   `HasCutsceneFinished`/`StartCutscene`/`SkipCutscene`/
   `FinishCutscene`/`RemoveEverything…` di parsial/tidak-bisa:
   cabang `bCameraAvailable=true` hanya tercapai sesudah
   `LoadCutsceneData_postload` menemukan `.DAT` asli.
9. **Extern campuran bersama/per-sisi** (mekanisme `build_apk.sh`:
   simbol terdefinisi di reversed di-rename `rev_` termasuk
   referensinya; undefined bind ke original). Jadi panggilan ke
   fungsi yang sudah reversed (CDirectory, CPad::GetPad, CTimer,
   CAnimBlendAssocGroup::GetAnimation, CObject::operator new)
   pergi ke salinan per-sisi, sedangkan yang belum reversed
   (FindPlayerPed, CStreaming::*, CAudioEngine::*, CCamera::*,
   CWorld::Add/Remove, RwStream*, LIB_KeyboardPressed,
   CTouchInterface::IsReleased) **kedua sisi memanggil original
   yang sama dengan state bersama tak terseed**. A/B atas jalur
   seperti itu hanya membuktikan gate/argumen, bukan perilaku
   fungsi tujuan — labeli parsial, jangan verified dari efek
   samping bersama yang berurutan (panggilan kedua melihat state
   hasil panggilan pertama).
10. **`AppendToNextCutscene`** memanggil function pointer di
    `RwEngineInstance+0x230` (transform nama in-place, INFERENSI
    uppercase RW) tanpa null-check. `RwEngineInstance` undefined di
    reversed → bersama. Seed: snapshot slot, pasang blok engine
    fabrikasi dengan +0x230 = fungsi uppercase perekam milik
    adapter, panggil kedua sisi, bandingkan array append + log
    panggilan, restore. Tanpa seed ini kedua sisi crash di null —
    crash bersama bukan bukti apa-apa.
11. **Batas array tanpa bounds-check** (quirk): `LoadAnimationUncompressed`
    aman hanya count 0..6 + nama ≤31 char (count 7 menulis
    `[8][0]` di luar `ms_aUncompressedCutsceneAnims[8][32]`);
    `AppendToNextCutscene` count 0..49, nama ≤31 char;
    `ms_cutsceneName[8]` — nama cutscene ≤7 char di semua jalur
    load. Parser `.CUT` di preload tanpa bounds-check di semua
    array tetap (50 objek/64 teks/8 peffect) — file fabrikasi pun
    harus di bawah batas itu.
12. **Data yang dibutuhkan jalur load penuh** (tidak-bisa terisolasi):
    `ANIM\CUTS.IMG` berisi `<nama>.CUT` (parser section
    info/model/text/uncompress/attach/remove/peffect/extracol),
    `<nama>.IFP` (CAnimManager::LoadAnimFile + CreateAssociations),
    `<nama>.DAT` (CCamera::LoadPathSplines → `bCameraAvailable`),
    direktori `CDirectory` terisi (ReadDirFile), model streaming
    1 + special 300..319 + model info ptrs, player ped + clothes
    rebuild, audio track preload, pad, kamera. README device-test
    mengizinkan menyalin subset cache game ke external files dir
    app (read-only) — itu jalur integrasi terpisah, bukan adapter
    terisolasi, dan efek samping streaming/audio/camera bersama
    tetap tidak bisa dibandingkan bitwise per sisi.

## Tabel per fungsi

### Heap family — 29 baris (28 bisa, 1 parsial)

Rancangan bersama: arena kembar 0x10000 pattern-filled + objek
0x78 pattern-filled; skenario dibangun lewat `Init`+urutan
`Malloc/Free` identik di tiap sisi (atau fabrikasi raw untuk list
ops), target dipanggil, objek+arena dinormalisasi lalu
`expectMem`, return dibandingkan sebagai offset. Case dipecah
≤8 simbol.

| Fungsi | Kelas | Input konkret / catatan |
|---|---|---|
| `HeapBlockDesc::InsertHeapBlock` 0x6F6AB8 | bisa | Badan kosong (ret). Panggil dengan this/arg fabrikasi dan nullptr; buffer tak berubah. |
| `HeapFreeBlockDesc::FindSmallestFreeBlock(int)` | bisa | List fabrikasi ukuran {0x10,0x40,0x100,sentinel 0x7FFFFFFF}; query 0,1,0x10,0x11,0x100,0x101,-1 (unsigned vs sign-extended). Return = offset node. |
| `::InsertHeapFreeBlock` | bisa | Sisip di tengah/ujung list fabrikasi; bandingkan semua link ternormalisasi. |
| `::InsertOrderedHeapFreeBlock` | bisa | Sisip ukuran terkecil/tengah/terbesar/sama; ingat hanya 32 bit bawah blockSize (uji blockSize >0xFFFFFFFF di node baru — list tetap fabrikasi, bukan arena fisik). |
| `::RemoveHeapFreeBlock` | bisa | Hapus node tengah/satu-satunya; link tetangga dibandingkan. |
| `::ReplaceHeapFreeBlock` | bisa | Ganti node tengah; node lama tak tersentuh selain dibaca. |
| `CommonSize::Init(int)` | bisa | Pattern-filled; ukuran 0x10..0x400; sentinel blockSize/link luar harus tetap pattern (quirk). |
| `CommonSize::Malloc()` | bisa | Bin kosong (return nullptr, m_count++), bin isi 1/3 blok (LIFO dari head, m_free--). |
| `CommonSize::Free(HeapFreeBlockDesc*)` | bisa | Free ke bin kosong/isi; urutan head + m_free. |
| `CMemoryHeap::CMemoryHeap()` C1+C2 | bisa | Pattern-filled; hanya m_pHeap jadi nullptr, sisa pattern utuh. Dua mangled, satu case. |
| `CMemoryHeap::Init(void*,size,bool)` | bisa | Arena 0x1000/0x10000 × useCommonSizes false/true; bandingkan objek+arena ternormalisasi (bin array hasil Malloc internal di offset deterministik; bin0 m_count tetap pattern). |
| `CMemoryHeap::Shutdown()` | bisa | Arena hasil malloc per sisi sesudah Init; m_pHeap=nullptr; juga Shutdown heap kosong (free(nullptr)). Jangan sentuh arena sesudahnya. |
| `CMemoryHeap::PrintMemoryLeaks()` | bisa | Badan kosong; this fabrikasi/nullptr. |
| `CMemoryHeap::RegisterMalloc(HeapBlockDesc*)` | bisa | m_id seed -1/0/7; blockSize variasi; isAllocated/refId/m_memUsed. |
| `CMemoryHeap::RegisterFree(HeapFreeBlockDesc*)` | bisa | m_memUsed berkurang blockSize+0x18, termasuk jadi negatif. |
| `CMemoryHeap::Malloc(size_t)` | bisa | Tanpa+dengan common sizes; ukuran 1,15,16,17,0x400,0x401,arena/2,>arena (nullptr); urutan alokasi campuran sampai fragmentasi; offset return + arena penuh. Hindari Malloc(0) saat common sizes aktif (bin −1); Malloc(0) tanpa common sizes boleh diuji. |
| `CMemoryHeap::Free(void*)` | bisa | Free(nullptr); free tengah (coalesce prev/next/keduanya/tidak), free ukuran bin common, free blok terbesar. |
| `CMemoryHeap::Realloc(void*,size_t)` | bisa | nullptr→Malloc; shrink (split), grow ke tetangga bebas, grow pindah (isi payload utuh), grow gagal (nullptr, blok lama utuh), ukuran sama. |
| `CMemoryHeap::FillInBlockData(block,next,size)` | bisa | Fabrikasi rantai fisik 3 blok + sentinel list; remainder >0 / =0 / negatif kecil (blok menyerap sisa); common sizes off dan on. |
| `CMemoryHeap::IntegrityCheck() const` | bisa | Heap sehat hasil skenario + bin terisi; void — bukti = tidak crash/hang + state tak berubah. refId hanya -1..19. Observasi lemah, catat di case. |
| `CMemoryHeap::GetSizeOfHoles() const` | bisa | Fragmentasi terkontrol; quirk: blok bebas terbesar di list utama tidak dihitung, isi bin dihitung semua. |
| `CMemoryHeap::ParseHeap() const` | **parsial** | Lihat temuan 6: file `heap.txt` + timer. Snapshot isi file antar sisi bila terbaca; kalau tidak, hanya no-crash + state utuh, jangan verified. |
| `CMemoryHeap::SetDebugInfo(void*,uint32)` static | bisa | Buffer fabrikasi header+payload; tulis 0/0xDEADBEEF; hanya lane +0x0C berubah. |
| `CMemoryHeap::GetDebugInfo(void*)` static | bisa | Baca kembali nilai seed termasuk pattern. |
| `CMemoryHeap::MoveHeapBlock(free,block)` | bisa | Skenario fragmentasi: blok teralokasi ber-refId seed dipindah ke lubang lebih kecil; payload, refId, m_id pulih, delta memMoved. |
| `CMemoryHeap::WhereShouldMemoryMove(void*)` | bisa | Tanpa tetangga bebas (nullptr), lubang tujuan terlalu besar (nullptr), restrict on/off × rasio 24+size*1.25 vs lubang; return offset/nullptr. m_restrictMemoryMove diseed manual sesudah Init (Init selalu true). |
| `CMemoryHeap::MoveMemory(void*)` | bisa | Seperti MoveHeapBlock tapi kandidat dipilih sendiri; kasus tidak pindah return ptr sama. |
| `CMemoryHeap::MoveMemory(void*,void**,int)` | bisa | ptr2 di dalam blok (offset 0/16/tengah), alignment 16/64; *ptr2 hasil dibandingkan sebagai offset; payload ekor tersalin. |

### CCutsceneMgr — 33 baris (9 bisa, 17 parsial, 7 tidak-bisa)

Seed statik per temuan 7; snapshot/restore wajib. Objek
CObject/CEntity fabrikasi 0x220 pattern-filled (offset TERAMATI:
clump +0x20, flags u64 +0x28, model i16 +0x32, attach union
+0x1F8, parent +0x200, posisi +0x208; RpClump frame +0x08).

| Fungsi | Kelas | Input konkret / alasan |
|---|---|---|
| `Initialise()` | bisa | Seed flag statik pattern/true; sesudahnya flag false + loadStatus 0; `ms_pCutsceneDir` non-null, isi CDirectory 0x18 dibandingkan ternormalisasi (count +0x0C = 0x200). Alokasi operator new per sisi — offset saja. |
| `Shutdown()` | bisa | Urutan Initialise→Shutdown per sisi + Shutdown saat dir null; quirk pointer tidak di-null-kan dibuktikan. Jangan Shutdown dua kali tanpa Initialise (double-free). |
| `LoadAnimationUncompressed(const char*)` | bisa | Count seed 0/3/6, nama 0/7/31 char; array+count dibandingkan; slot berikutnya ter-zero. |
| `AppendToNextCutscene(obj,anim)` | bisa | Dengan engine fabrikasi +0x230 perekam (temuan 10); count 0/49, nama campuran case; array append + log transform. |
| `AddCutsceneHead(CObject*,int)` | bisa | Stub return nullptr untuk arg fabrikasi/nullptr/model apa pun. |
| `SetHeadAnim(const char*,CObject*)` | bisa | Stub kosong; statik+objek tak berubah. |
| `GetCutsceneTimeInMilleseconds()` | bisa | Timer seed 0, 0.0009, 1.5, -1, NaN, 1e10 (saturasi fcvtzu: negatif/NaN→0, raksasa→0xFFFFFFFF). |
| `AttachObjectToParent(CObject*,CEntity*)` | bisa | Parent fabrikasi clump→frame sentinel; tulis +0x1F8=frame, +0x200=nullptr; sisa objek pattern utuh. Murni dua store. |
| `SetCutsceneAnimToLoop(const char*)` | bisa | Seed `ms_cutsceneAssociations` per sisi: array asosiasi fabrikasi (stride CAnimBlendStaticAssociation, hierarchy ptr + hashKey di hierarchy+0x00 = CKeyGen::GetUppercaseKey(nama) dari sisi masing-masing), m_bitsFlag seed; sesudahnya bit 0x02 menyala hanya di yang cocok. Nama tak ditemukan = crash kedua sisi (tanpa null-check, quirk) — jangan diuji sebagai case lulus. |
| `Update()` | parsial | loadStatus 0 = no-op penuh (bisa). loadStatus ≠0 meneruskan ke Update_overlay (lihat barisnya). |
| `IsCutsceneSkipButtonBeingPressed()` | parsial | Jalur script terblokir: seed `CTheScripts::pActiveScripts` bersama menunjuk buffer nama+0x10 ∈ {cat3,cat4,zero1,la1fin1,bcrash1} → true kedua sisi. Jalur pad: seed pad per sisi via GetPad(0) +0x20/+0x50. Jalur keyboard/touch/mouse extern original bersama tak terseed (LIB_KeyboardPressed, widget array, mouse state) — hasil akhir bergantung state platform; restore pActiveScripts/widget slot. |
| `DeleteCutsceneData()` | parsial | loadStatus 0: Delete_overlay gate return + SetMissionDoesntRequireModel(1) original bersama + bEverythingRemoved false segar. Efek streaming bersama tidak dibandingkan; hanya statik per-sisi + tidak crash. |
| `RemoveCutscenePlayer()` | parsial | Satu panggilan extern bersama SetMissionDoesntRequireModel(1); tidak ada state per-sisi. Bukti lemah (no-crash); jangan verified hanya dari ini tanpa observasi argumen. |
| `HideRequestedObjects()` | parsial | numHidden 0 → count tetap 0 no-op. Item dengan nama model tak dikenal: GetModelInfo original bersama (model info array tak terseed) berisiko. Jalur sembunyi butuh CWorld::FindObjectsOfTypeInRange + entity live. |
| `CreateCutsceneObject(int)` | parsial | modelId di luar 300..319 menghindari col-model, tapi CObject::operator new = pool original bersama (pool tak terinisialisasi di proses segar → nullptr/crash; ctor jalan di nullptr per quirk pool) + vtable SetModelIndex + streaming memory extern bersama. Hanya layak bila pool CObject diseed fabrikasi lebih dulu (pola fake-pool test_wave6) — itu prasyarat integrasi, bukan terisolasi apa adanya. |
| `SetCutsceneAnim(const char*,CObject*)` | parsial | Nama tak ditemukan di assoc group terseed → return bersih (gate bisa). Ditemukan: CopyAnimation alokasi asosiasi + UncompressAnimation extern + insert list clump data (ClumpOffset bersama diseed) — fabrikasi hierarchy/clump-data mungkin tapi dalam; pisahkan case gate dari case penuh. |
| `AttachObjectToBone(obj,parent,bone)` | parsial | GetAnimHierarchyFromSkinClump + RpHAnimIDGetIndex extern original bersama; butuh clump skin + hierarchy fabrikasi yang diterima fungsi original. Store +0x200/+0x1F8 bisa dibandingkan bila hierarchy fabrikasi valid. |
| `AttachObjectToFrame(obj,parent,name)` | parsial | RpAnimBlendClumpFindFrame atas clump data fabrikasi (frame data array + ClumpOffset bersama); frame tak ditemukan = deref nullptr. |
| `DeleteCutsceneData_overlay()` | parsial | loadStatus 0 gate return bersih. Jalur penuh: hidden entities, fx systems, objek cutscene (vtable dtor), anim file, kamera, audio, player, pad, streaming — state game penuh. |
| `LoadCutsceneData_loading()` | parsial | Gate masih-loading: seed 1 load object model 300..319 + byte state streaming bersama +0x10 ≠1 → return tanpa efek. Jalur lanjut = postload + CreateCutsceneObject + fx + attach (file+game). Restore byte streaming bersama. |
| `StartCutscene()` | parsial | bCameraAvailable false segar: hanya ms_cutscenePlayStatus=1. Cabang kamera (.DAT) tidak terjangkau terisolasi. |
| `SetupCutsceneToStart()` | parsial | numObjs 0: offset.z+1, CTimer::Update ×2 per sisi (seed statik timer), timer 0, running true — subset ini bisa. Dengan objek: assoc/clump fabrikasi + CWorld::Add original bersama (sektor world tak terseed) + UpdateRpHAnim. |
| `Update_overlay()` | parsial | loadStatus 0/3: hanya AddIplsNeededAtPosn extern bersama + return. loadStatus 2 + playStatus 2→3→4→0 + running false: transisi statik bisa dibandingkan (nama "finale" menghindari audio di playStatus 1, tapi Setup+Hide ikut jalan). Jalur running penuh: peffect fx, teks HUD, bounding box, kamera/skip — game state. |
| `SkipCutscene()` | parsial | Tulis CHud big-message bersama + wasSkipped per-sisi, lalu FinishAndMakePlayerSafe → FindPlayerPed original bersama (player tak terseed = crash) + MakePlayerSafe. Hanya bila player fabrikasi diseed ke CWorld::Players bersama lebih dulu; tanpa itu tidak-bisa. |
| `FinishCutscene()` | parsial | Sama seperti Skip tanpa dua store awal; prasyarat player fabrikasi yang sama. |
| `HasCutsceneFinished()` | parsial | bCameraAvailable false segar → true. Cabang spline kamera tidak terjangkau (temuan 8). |
| `LoadCutsceneData(const char*)` | tidak-bisa | Player+clothes+streaming model 1+direktori CUTS.IMG+overlay penuh. |
| `BuildCutscenePlayer()` | tidak-bisa | Tanpa gate: FindPlayerPed + clothes rebuild + streaming live. |
| `LoadEverythingBecauseCutsceneDeletedAllOfIt()` | tidak-bisa | Streaming peds/weapons + weapon info + GiveWeapon ke player live; gNumPlayerWeapons file-local tak terseed rev. |
| `RemoveEverythingBecauseCutsceneDoesntFitInMemory()` | tidak-bisa | World clear, collision, streaming, radar, senjata player, DrasticTidyUpMemory; cabang bEverythingRemoved tak terseed rev. Risiko hang: loop RemoveLoadedVehicle bergantung state streaming. |
| `LoadCutsceneData_preload()` | tidak-bisa | Parser .CUT dari CUTS.IMG + audio preload + slot model 300..319 + player/pad/kamera/streaming scene. Bahkan jalur .CUT tak ditemukan jatuh ke postload. |
| `LoadCutsceneData_postload()` | tidak-bisa | .IFP LoadAnimFile + CreateAssociations + .DAT LoadPathSplines + file handle tak ditutup (quirk). |
| `LoadCutsceneData_overlay(const char*)` | tidak-bisa | Timer suspend + streaming tidy + ReadDirFile CUTS.IMG + preload penuh. |

## Rancangan case integrasi (urutan prioritas)

1. `heap_list_commonsize` (≤8): 5 HeapFreeBlockDesc + InsertHeapBlock
   + CommonSize Init/Malloc/Free — fabrikasi murni, tanpa arena.
2. `heap_lifecycle` : ctor C1/C2, Init (×2 mode), Malloc, Free,
   Realloc, Shutdown (arena malloc terpisah), PrintMemoryLeaks.
3. `heap_blockdata_queries`: FillInBlockData, RegisterMalloc/Free,
   GetSizeOfHoles, IntegrityCheck, Set/GetDebugInfo.
4. `heap_move`: WhereShouldMemoryMove, MoveHeapBlock, MoveMemory ×2
   (+ delta memMoved).
5. `cutscene_statics`: LoadAnimationUncompressed,
   AppendToNextCutscene (engine fabrikasi), GetCutsceneTime,
   AddCutsceneHead, SetHeadAnim.
6. `cutscene_init_attach_loop`: Initialise+Shutdown,
   AttachObjectToParent, SetCutsceneAnimToLoop.
7. Case parsial terpisah per gate (Update/Delete_overlay/loading/
   Start/HasFinished/HideRequested kosong/Setup kosong/
   Update_overlay transisi/IsSkip script-terblokir) — daftarkan
   mangled hanya bila integrator menerima gate sebagai bukti;
   rekomendasi: **jangan** naikkan parsial ke verified, catat
   alasan di ledger sesuai README (Untested/structural).
8. `ParseHeap` case sendiri, hanya verified bila isi `heap.txt`
   terbukti terbaca dan sama.

## Risiko crash/hang (ringkas)

- Heap: list tanpa sentinel raksasa (hang), bin −1 pada ukuran 0
  dengan common sizes, refId di luar -1..19 di IntegrityCheck,
  Shutdown atas arena statis/double Shutdown (free liar),
  MoveMemory alignment bukan pangkat dua. Semua dihindari oleh
  input di tabel; fork-per-case + timeout loader menampung sisanya.
- Cutscene: RwEngineInstance null di Append; count di batas array
  (tulis luar statik, bisa merusak statik tetangga dan membuat
  sisi berikutnya ikut rusak — snapshot/restore + batas tabel);
  SetCutsceneAnimToLoop nama tak ditemukan (deref null);
  extern bersama dengan state tak terseed (FindPlayerPed,
  CWorld::Add, pool CObject, streaming) crash di kedua sisi —
  crash bersama tidak boleh dihitung lulus; loop
  RemoveLoadedVehicle dan parser .CUT tanpa bounds-check adalah
  risiko hang/overflow pada jalur tidak-bisa.
- State bersama yang diseed (pActiveScripts, byte streaming,
  ClumpOffset, RwEngineInstance, CHud big-message, memMoved)
  wajib restore di akhir case agar case berikutnya dalam proses
  yang sama tidak tercemar; fork-per-case membatasi antar-case,
  bukan antar-sisi dalam case.
