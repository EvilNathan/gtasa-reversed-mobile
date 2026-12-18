# Proposal A/B device: CAnimBlendHierarchy + fungsi bebas clump/plugin Animation

Worker 3/10, slice GAME/OTHER + ANIMATION. Sumber: `ledger/functions-arm64.csv`
(subsystem=Animation, status != verified), header/body di
`source/game/Animation/{AnimBlendHierarchy,RpAnimBlend,AnimBlendUpdate,
AnimBlendSequence,AnimBlendAssociation,AnimManager}.h/.cpp`, pola adapter
`device-test/native/tests/test_animation.cpp` + `test_wave14.cpp`,
`device-test/native/framework.h`, `loader.cpp`, `build_apk.sh`.
Draft adapter pendamping: `03-anim-hierarchy-clump.cpp` (di folder ini,
belum di-build/diuji di perangkat — status semua fungsi tetap `reversed`).

## Ringkasan klasifikasi (53 baris ledger)

| Kelompok | Baris | Bisa A/B langsung | Parsial | Tidak bisa |
|---|---|---|---|---|
| `CAnimBlendHierarchy` | 18 (16 alamat unik; C1/C2 dan D1/D2 berbagi body) | 17 | 1 (`Print`) | 0 |
| Fungsi bebas clump/plugin | 35 | 27 | 8 | 0 |
| **Total** | **53** | **44** | **9** | **0** |

Tidak ada fungsi yang mustahil total dengan fake clump minimal; yang
"tidak bisa" adalah sub-jalur di dalam 9 fungsi parsial: jalur skinned
(butuh atomic/geometry/skin/hierarchy asli), jalur cache terkompresi
`CAnimManager` (butuh `Initialise` + free-list cache), dan observasi
langsung callback statis. Rincian per fungsi di tabel bawah. Catatan
kejujuran: `DT_TEST` yang lulus menaikkan fungsi yang disebut ke
`verified` (framework.h) — untuk 9 fungsi parsial, integrator harus
memutuskan apakah cakupan jalur di bawah cukup, atau fungsi itu tetap
`reversed` sampai jalur skinned/cache ikut teruji.

## Fakta harness yang menentukan desain (TERAMATI dari build_apk.sh/loader.cpp)

1. Simbol reversed di-prefix `rev_`; referensi internal antar-TU gtarev
   ikut ter-rename, jadi sisi reversed memanggil versi reversed dari
   `CMemoryMgr`, `CAnimManager`, `GetFirstAtomic`, `RpClumpRegisterPlugin`,
   `ConvertBoneTag2BoneName`, dst. Eksternal yang tidak terdefinisi di
   gtarev bind ke `libGTASA.so` asli (DT_NEEDED).
2. **`ClumpOffset` tidak pernah didefinisikan di gtarev** (hanya
   `extern int32 ClumpOffset asm("ClumpOffset")` di RpAnimBlend.cpp:92
   dkk) → kedua sisi membaca/menulis global asli yang sama
   (@0xBA962C). Adapter cukup `*(int32*)c.origFn("ClumpOffset") = 0x60`
   sekali (simpan & pulihkan nilai lama) dan fake clump kedua sisi
   memakai lane yang sama. Ini kunci seluruh slice: tidak perlu
   RpClump asli dan tidak perlu `RpAnimBlendPluginAttach` lebih dulu.
3. `CMemoryMgr::Malloc/Free` = tail-jump libc `malloc/free` di kedua
   sisi (MemoryMgr.cpp:94-103, TERAMATI) → blok keyframe dari
   `malloc` adapter aman di-`Free` kedua sisi, dan sebaliknya.
   `CMemoryMgr::MoveMemory(ptr)` mengembalikan `ptr` apa adanya
   (MemoryMgr.cpp:188) → jalur "moved=true" hierarchy/sequence tidak
   terjangkau di build ini; yang teruji adalah perilaku teramati penuh.
4. Fungsi statis `_ZL...` (`AnimBlendClumpCreate/Destroy/Copy`,
   `FrameFindByNameCBskin/nonskin`) bisa dipanggil: sisi asli lewat
   fallback alamat ledger di `OrigSym` (loader.cpp:29-33), sisi reversed
   lewat globalize simbol lokal unik di build_apk.sh.
5. Setiap case jalan di child hasil fork → mutasi registry/global
   (PluginAttach, NodeNamePluginAttach) tidak bocor ke case lain,
   tapi di dalam satu case urutan orig→rev tetap harus dirancang.
6. `CAnimManager::UncompressAnimation` (AnimManager.cpp:309):
   run-compressed → hanya `CalcTotalTimeCompressed`; tidak terkompresi
   + `m_pLink == nullptr` → no-op; terkompresi → `ms_animCache.Insert`
   (free-list cache per-sisi yang belum di-Initialise → crash/divergensi).
   Jadi semua fixture hierarchy WAJIB `m_pLink=nullptr` dan
   (`m_bRunCompressed=true` atau `m_bIsCompressed=false`), kecuali
   fungsi konversi hierarchy sendiri yang tidak lewat cache.
   `RemoveFromUncompressedCache` dengan link null = no-op aman.
7. `GetFrameNodeName` mengembalikan `nullptr` sebelum
   `NodeNamePluginAttach` (NodeNamePluginFree.cpp:218-220;
   `gPluginOffset` .bss 0 per sisi) dan
   `FrameFindByNameCBnonskin` melakukan `strcasecmp(data, nullptr)`
   → crash. Jalur nonskin FindFrame/FindFrameFromHashKey wajib
   attach dulu per sisi, lalu tulis nama lewat pointer hasil
   `GetFrameNodeName(frame)` (offset tidak diasumsikan).
8. `CVisibilityPlugins::ms_framePluginOffset` awal 0 per sisi →
   `GetFrameHierarchyId(frame) == *(u_native*)frame`; id frame untuk
   FillFrameArray nonskin cukup ditulis di `frame+0` (jangan attach
   visibility plugin di case itu).

## Layout fixture (DWARF, dari header source/)

- `CAnimBlendHierarchy` 0x28: hashKey u32@0x00 (ctor tidak mengisi —
  sentinel 0x5A harus sama kedua sisi), pSequences@0x08,
  numSequences i16@0x10, isCompressed@0x12, runCompressed@0x13,
  animBlock i32@0x14, totalTime f32@0x18, pLink@0x20.
- `CAnimBlendSequence` 0x10: hashKey/boneTag@0x00, bitsFlag u16@0x04
  (0x2 translasi, 0x4 terkompresi, 0x8 blok eksternal/bersama,
  0x10 boneTag valid), numKeyFrames i16@0x06, pKeyFrames@0x08.
  Keyframe: tak-terkompresi stride 0x20/0x14 (quat@0, delta f32@0x10,
  trans@0x14); terkompresi stride 0x10/0x0A (int16 quat@0,
  delta int16@0x8 satuan 1/60, trans int16@0xA).
- `CAnimBlendClumpData` 0x28: list sentinel@0x00 (pNext=head assoc),
  numBones i32@0x10, velocityPtr@0x18, frameDataArray@0x20.
- `AnimBlendFrameData` 0x20: Flags i8@0x00, posn@0x04,
  pFrame/pStdKeyFrame@0x10, boneTag i32@0x18.
- `CAnimBlendAssociation` 0x60: vptr@0, m_list@0x08 (node = assoc+8,
  assoc = node-8), numNodes i16@0x18, nodes@0x20, hierarchy@0x28,
  blendAmount@0x30, blendDelta@0x34, currentTime@0x38, speed@0x3C,
  timeStep@0x40, animId i16@0x44, bitsFlag u16@0x46 (0x1 playing,
  0x2 repeat, 0x4 delete, 0x8 blend-out-on-finish, 0x10 partial,
  0x20 sync, 0x4000 anim-block-ref — JANGAN set 0x4000 di fixture
  yang di-delete), cbType@0x48, cb@0x50, cbData@0x58.
- `CAnimBlendNode` 0x20: theta@0, ooSinTheta@4, currentFrame i16@8,
  previousFrame i16@0xA, timeRemaining@0xC, sequence@0x10, assoc@0x18
  (pola test_animation.cpp NodeFix).
- `RpClump` 0x60: frame@0x08, atomicList@0x10, lightList@0x20,
  cameraList@0x30 (RwClump.h). Fake clump = buffer 0x80 nol +
  sentinel link list self-link di 0x10/0x20/0x30 (agar
  `GetFirstAtomic` → nullptr → nonskin) + lane `CAnimBlendClumpData*`
  di +0x60 (= ClumpOffset yang dipasang adapter).
- `RwFrame` 0xC8: privateFlags u8@0x03, parent@0x08,
  inDirtyListLink@0x10, modelling@0x20 (pos@0x50), objectList@0xA0,
  child@0xB0, next@0xB8, root@0xC0 (RwFrame.h). Buffer frame dibuat
  0xE8 agar muat slot nama plugin (0x18) sesudah attach.
  Untuk `RwFrameUpdateObjects` (UpdateAnimations): root=frame sendiri
  dan privateFlags |= 0x3 sejak awal → dirty-list engine
  (RwEngineInstance+0x168) tidak disentuh.

## Rancangan input konkret per kelompok

### A. Hierarchy murni (tanpa clump sama sekali)
Fixture kembar ala test_animation: hierarchy 0x28 sentinel 0x5A,
array sequence 0x10×N, buffer keyframe identik per sisi (pointer lane
tidak dibandingkan, offset dibandingkan).
- Ctor: bandingkan 0x28 penuh (hashKey tetap sentinel kedua sisi).
- SetName/FindSequence: nama ""/campuran case/panjang; FindSequence
  cocok/tidak/numSequences=0. JANGAN numSequences≥1 dengan
  pSequences=nullptr (deref tanpa cek, quirk).
- CalcTotalTime/Compressed: 2-3 sequence campuran stride
  translasi/tanpa, delta absolut menaik; bandingkan totalTime +
  buffer sesudah konversi delta in-place. Hindari sequence 0 keyframe
  (membaca float sebelum buffer, quirk) kecuali dengan guard byte
  sentinel yang sama kedua sisi — lebih aman dilewati.
- RemoveQuaternionFlips: quat bergantian tanda (pola runFlips yang ada).
- GetSequenceBlock: seq[0] flag 0x8 → pointer buffer; tanpa flag →
  nullptr. Jangan pSequences=nullptr (deref).
- AllocSequenceBlock(bool): bandingkan non-null + tulis byte terakhir
  pada ukuran harapan Σ GetDataSize + `Free` lewat pasangan
  CMemoryMgr::Free masing-masing sisi. Ukuran persis hanya teramati
  tidak langsung (canary) — dicatat sebagai batas.
- Uncompress/CompressKeyframes/RemoveUncompressedData: model blok
  bersama persis seperti IFP asli: satu blok `malloc` berisi keyframe
  semua sequence, seq[i].pKeyFrames menunjuk slice-nya, flag 0x8 di
  semua sequence (agar konversi per-sequence tidak Free slice),
  seq[0] flag 0x8 membuat blok lama di-Free sekali. Sesudah panggilan:
  bandingkan isi blok baru (lewat offset seq[0].pKeyFrames), flags
  sequence, isCompressed hierarchy; Free blok baru per sisi.
  Varian Uncompress totalTime=0 (memicu RemoveQuaternionFlips +
  CalcTotalTime) dan totalTime≠0. numSequences≥1 wajib
  (seq[0] di-deref walau 0, quirk RebuildBlock).
- MoveMemory: pSequences=nullptr → false; blok bersama → false
  (MoveMemory mengembalikan ptr sama); tanpa blok, sequence
  flag 0x8/null buffer → false. Jalur true tidak terjangkau.
- Dtor/RemoveAnimSequences/Shutdown: tiga varian — (i) kosong
  (nullptr,0); (ii) array sequence heap dengan cookie delete[]
  (malloc(8+N*0x10), count di base, pSequences=base+8; flag 0x8 +
  blok bersama malloc → blok di-Free, dtor sequence tidak Free slice);
  (iii) flag 0x8 mati + pKeyFrames malloc per sequence → dtor
  sequence yang Free. Bandingkan hierarchy sesudahnya (pSequences
  null, num 0, totalTime 0; Shutdown juga isCompressed=false,
  runCompressed/animBlock/hashKey tidak direset). Risiko: pairing
  operator delete[] asli vs malloc adapter — lihat Risiko.
- Print (parsial): runCompressed=true (CalcTotalTimeCompressed lalu
  seq Print kosong) dan tak-terkompresi+link null. Jalur terkompresi
  masuk cache → tidak bisa tanpa Initialise CAnimManager kedua sisi.

### B. Daftar association di fake clump (27 fungsi bisa langsung)
Satu fixture: fake clump + CAnimBlendClumpData fabrikasi (bukan hasil
AllocateData, agar identik) + frame array kecil (numBones=2, untuk
IsInitialized/GetFirstAssociation(clump)) + 0..4 association fabrikasi
tertaut manual ke sentinel (prepend order seperti AddAssociation:
head = terakhir ditambah), hierarchy fabrikasi per association
(hashKey/totalTime terisi, link null, tak-terkompresi).
Semua getter/counter/pause/set-delta murni membaca daftar ini;
bandingkan return sebagai indeks association (bukan pointer mentah)
+ memori association/clump-data (lane pointer dinormalisasi).
- AddAssociation: association heap per sisi (operator new adapter),
  hierarchy totalTime > startTime, numNodes=0 (loop FindKeyFrame di
  SetCurrentTime kosong), flag repeat mati (hindari while tak hingga
  bila totalTime=0). Start→SetCurrentTime→UncompressAnimation no-op
  sesuai fakta 6. Bandingkan daftar + blendAmount/flags/currentTime.
- RemoveAll/RemoveAssociations/GiveAssociations/Destroy: association
  WAJIB heap (delete dipanggil), nodes=nullptr, flag 0x4000 mati,
  cbType NONE. Sesudahnya hanya bandingkan sentinel/head + yang
  tersisa; jangan sentuh memori yang sudah di-delete.
- ExtractAssociations: hanya daftar tak-kosong (kosong = quirk
  menulis lewat -8 → crash; jangan diuji kecuali crash-parity).
  Bandingkan head hasil (indeks) + sentinel null + pPrev head null.
- GetAssociation(nama): hashKey hierarchy diset dari SetName asli/
  reversed per sisi atau poke nilai sama; nama tak ketemu → nullptr.
  GetAssociation(animId): termasuk animId negatif (sign-extend quirk).
  GetAssociation(bool,hierarchy): bool diabaikan — uji true/false
  hasil sama.
- GetMainAssociation: campuran partial/non-partial, blend 0/negatif/
  NaN/tie; out-param second+blend, dan varian nullptr.
- AllocateData: bandingkan isi CAnimBlendClumpData hasil (0x28)
  per sisi; bocorkan (jangan delete silang sisi).
- AnimBlendClumpCreate/Copy: trivial (null lane / return nullptr).
- CreateAnimationForHierarchy: nullptr→nullptr; hierarchy fabrikasi
  numNodes 0/1/19 → RtAnimAnimationCreate asli/reversed mengalokasi;
  bandingkan numFrames=2*numNodes + field type/flags/duration,
  bukan pointer. Bebaskan lewat RtAnimAnimationDestroy pasangan
  bila simbolnya ada; kalau tidak, bocorkan di child fork.
- FindBone: tanpa cek skin; frame array boneTag beragam, cocok
  terakhir menang (callback tidak berhenti dini), tak ketemu nullptr.
- IsInitialized: data nullptr / numBones 0 / numBones>0.

### C. Parsial: frame/init/update/plugin
- RpAnimBlendPluginAttach: panggil orig sekali, catat return +
  ClumpOffset; pulihkan ClumpOffset; panggil rev sekali; bandingkan
  return (1) + offset hasil (diharapkan sama, registri per sisi
  mulai dari keadaan sama: sizeOfStruct 0x60). Sekali per sisi per
  fork; jangan digabung case yang mengandalkan ClumpOffset=0x60
  fabrikasi sebelum attach. Risiko: registri RtAnim interpolation
  scheme per sisi juga termutasi; callback terdaftar beda alamat
  (tidak dibandingkan).
- FindFrame / FindFrameFromHashKey: nonskin saja. Attach node-name
  per sisi, fake clump atomicList kosong, frame array pFrame ke
  RwFrame fabrikasi, nama ditulis lewat GetFrameNodeName. Uji cocok
  case-insensitive, duplikat (terakhir menang), tak ketemu.
  HashKey: hash dari CKeyGen::GetUppercaseKey pasangan per sisi.
  Skinned: tidak bisa — butuh atomic+geometry+skin agar
  IsClumpSkinned true dan ConvertBoneTag2BoneName bermakna; fake
  sedalam itu meniru plugin skin offset yang belum tentu sama.
- FrameFindByNameCBskin/nonskin: hasil hanya tertulis ke static
  pFrameDataFound per sisi, tidak ada getter, dan FindFrame
  me-reset-nya — observasi langsung tidak mungkin dari adapter.
  Teruji tidak langsung lewat FindFrame (nonskin) ; CBskin bahkan
  tidak terjangkau tanpa skin. Klasifikasi parsial/indirect;
  mencantumkan mangled-nya di DT_TEST FindFrame adalah keputusan
  integrator (klaim verified-nya lemah untuk CBskin).
- FillFrameArray: nonskin saja; id frame di frame+0 (fakta 8),
  array hasil diisi sentinel, bandingkan indeks frame per slot.
  Skinned (18 node ped, RpHAnimIDGetIndex, hierarchy skin): tidak bisa.
- ClumpInit: nonskin saja; root frame + 2-3 child tertaut
  child/next, modelling.pos terisi. Hasil: AllocateData +
  SetNumberOfBones(jumlah descendant) + frame array
  (Flags 0 lalu frame[0]|=8, posn=modelling.pos, boneTag=-1,
  pFrame=child). Bandingkan isi frame array (lane pFrame sebagai
  indeks child). 0 child → frame[0] crash quirk, lewati.
  Skinned: tidak bisa (skin/hierarchy/interp frame asli).
  Catatan: frame array hasil MallocAlign — bandingkan isi, bukan
  alamat; jangan FreeAlign silang sisi.
- UpdateAnimations: tiga tingkat.
  (1) Tanpa association → return dini (frame[0] Flags tidak berubah,
  RwFrameUpdateObjects tidak dipanggil). Bisa langsung.
  (2) Association tanpa sequence (pSequences=nullptr): UpdateBlend,
  timeStep, frame[0]|=0x80, ForAllFrames callback nonskin dengan
  array node kosong, currentTime maju/wrap/clamp, finish callback.
  Butuh frame array + pFrame valid (callback menulis modelling +
  RwMatrixUpdate; pasang setupRwEngine ala test_animation) dan
  root/privateFlags sesuai layout di atas.
  (3) Penuh nonskin tak-terkompresi: 1-2 association, node array
  = numBones, sequence keyframe delta (hasil CalcTotalTime),
  hierarchy tak-terkompresi link null, velocityPtr=nullptr,
  Flags frame 0 (0x40/0x20/0x8 mati), blend>0 tanpa flag delete,
  cbType NONE atau finish callback hitung. Bandingkan modelling
  matrix tiap frame, posn, association (currentTime/blend/flags),
  frame Flags. Di luar draft: terkompresi (0x40), skinned,
  velocity extraction, offscreen/resync (0x20), sync blend (0x20
  association) — masing-masing butuh fixture tambahan; fungsi
  diklasifikasikan parsial karenanya.

## Tabel per fungsi

Alamat dari ledger; "langsung" = fake fixture di atas cukup.

### CAnimBlendHierarchy (18 baris)
| Alamat | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x462210 | ctor C1+C2 | langsung | hashKey tak terisi: sentinel sama |
| 0x462228 | dtor D1+D2 | langsung | fixture cookie delete[]; link null |
| 0x4622D4 | RemoveAnimSequences | langsung | idem dtor |
| 0x462380 | Shutdown | langsung | + isCompressed=false |
| 0x462420 | FindSequence(char*) | langsung | jangan num≥1 + seq null |
| 0x46247C | SetName | langsung | GetUppercaseKey per sisi |
| 0x4624A4 | CalcTotalTime | langsung | hindari 0 keyframe |
| 0x46259C | CalcTotalTimeCompressed | langsung | delta int16 1/60 |
| 0x4626A8 | RemoveQuaternionFlips | langsung | |
| 0x462700 | AllocSequenceBlock(bool) | langsung | ukuran via canary saja |
| 0x46277C | GetSequenceBlock | langsung | seq[0] wajib ada |
| 0x462798 | Uncompress | langsung | blok bersama malloc, flag 0x8 |
| 0x4629E8 | CompressKeyframes | langsung | isCompressed tidak diset (quirk) |
| 0x462B0C | RemoveUncompressedData | langsung | |
| 0x462C28 | MoveMemory | langsung | hanya jalur false terjangkau |
| 0x462D10 | Print | parsial | cache terkompresi tidak bisa |

### Fungsi bebas (35)
| Alamat | Fungsi | Kelas | Catatan |
|---|---|---|---|
| 0x464624 | RpAnimBlendClumpUpdateAnimations | parsial | nonskin tak-terkompresi; lihat C |
| 0x46623C | RpAnimBlendClumpGetFirstAssociation(clump) | langsung | numBones≠0 syarat |
| 0x46A17C | RpAnimBlendAllocateData | langsung | ClumpOffset fabrikasi |
| 0x46A30C | RpAnimBlendPluginAttach | parsial | sekali/sisi/fork, snapshot offset |
| 0x46A3F4 | AnimBlendClumpCreate | langsung | statis _ZL |
| 0x46A3FC | AnimBlendClumpDestroy | langsung | assoc heap, flag 0x4000 mati |
| 0x46A458 | AnimBlendClumpCopy | langsung | selalu nullptr |
| 0x46A460 | RpAnimBlendCreateAnimationForHierarchy | langsung | bandingkan field, bukan ptr |
| 0x46A4A4 | RpAnimBlendClumpFindFrame | parsial | nonskin + NodeName attach |
| 0x46A518 | FrameFindByNameCBskin | parsial | indirect saja; skinned tak terjangkau |
| 0x46A560 | FrameFindByNameCBnonskin | parsial | indirect via FindFrame |
| 0x46A5A0 | RpAnimBlendClumpFindFrameFromHashKey | parsial | nonskin + attach |
| 0x46A694 | RpAnimBlendClumpFindBone | langsung | tanpa cek skin |
| 0x46A6F0 | RpAnimBlendClumpFillFrameArray | parsial | nonskin; id di frame+0 |
| 0x46A7D4 | RpAnimBlendClumpInit | parsial | nonskin; ≥1 child wajib |
| 0x46A974 | RpAnimBlendClumpIsInitialized | langsung | |
| 0x46A9A0 | RpAnimBlendClumpAddAssociation | langsung | Start aman: fakta 6, numNodes 0 |
| 0x46AA14 | RpAnimBlendClumpSetBlendDeltas | langsung | flags 0 = semua |
| 0x46AA50 | RpAnimBlendClumpRemoveAllAssociations | langsung | assoc heap |
| 0x46AA98 | RpAnimBlendClumpRemoveAssociations | langsung | assoc heap |
| 0x46AAF4 | RpAnimBlendClumpGetAssociation(nama) | langsung | |
| 0x46AB48 | RpAnimBlendClumpGetAssociation(animId) | langsung | sign-extend quirk |
| 0x46AB7C | RpAnimBlendClumpGetAssociation(bool,hier) | langsung | bool diabaikan |
| 0x46ABB0 | RpAnimBlendClumpGetMainAssociation | langsung | tie/NaN/out-param |
| 0x46AC80 | RpAnimBlendClumpGetMainPartialAssociation | langsung | |
| 0x46ACE8 | RpAnimBlendClumpGetMainAssociation_N | langsung | |
| 0x46AD28 | RpAnimBlendClumpGetMainPartialAssociation_N | langsung | |
| 0x46AD68 | RpAnimBlendClumpGetFirstAssociation(flags) | langsung | flags 0 = tak ada yang cocok |
| 0x46ADF4 | RpAnimBlendClumpPauseAllAnimations | langsung | |
| 0x46AE24 | RpAnimBlendClumpUnPauseAllAnimations | langsung | |
| 0x46AE54 | RpAnimBlendClumpGetNumAssociations | langsung | |
| 0x46AE78 | RpAnimBlendClumpGetNumPartialAssociations | langsung | |
| 0x46AEB4 | RpAnimBlendClumpGetNumNonPartialAssociations | langsung | |
| 0x46AEF4 | RpAnimBlendClumpExtractAssociations | langsung | kosong = crash quirk, lewati |
| 0x46AF18 | RpAnimBlendClumpGiveAssociations | langsung | assoc heap |

## Kebutuhan anim data/state (ringkas)

- Tidak perlu IFP/model/clump asli: keyframe fabrikasi dengan delta
  waktu konsisten (absolut untuk CalcTotalTime, delta untuk node
  update) cukup; quat satuan dari pola unitQuat test_animation.
- State global yang disentuh: `ClumpOffset` (bersama, dipasang
  adapter), registri plugin clump/frame + RtAnim scheme (per sisi,
  hanya case PluginAttach/FindFrame), `pFrameDataFound` dan
  `gpAnimBlendClump` (static per sisi, internal), cache
  `CAnimManager` (dihindari), RwEngineInstance (hanya tingkat
  UpdateAnimations 2-3, pola setupRwEngine yang sudah ada).
- Hierarki IFP asli hanya akan dibutuhkan untuk jalur skinned dan
  cache terkompresi — di luar jangkauan fake minimal.

## Risiko crash / divergensi

1. **Pairing operator delete[]/delete**: dtor hierarchy, RemoveAll,
   Destroy memanggil delete versi sisi masing-masing atas memori
   malloc/operator-new adapter. Aman bila operator delete kedua sisi
   bermuara ke free libc++ yang sama (BELUM TERBUKTI untuk sisi
   asli). Mitigasi: alokasi association/array lewat operator new[]
   yang di-resolve per sisi (`_Znam` orig vs rev) bila tersedia,
   atau uji dulu varian kosong; crash di sini adalah risiko fixture,
   bukan bukti bug reversed (pola wave14 soal D0).
2. **Quirk deref tanpa cek**: FindSequence/GetSequenceBlock/
   RebuildBlock (seq[0]), ExtractAssociations kosong, ClumpInit
   0 frame, CalcTotalTime 0 keyframe — semua dihindari di input;
   mengujinya hanya memberi crash-parity.
3. **ClumpOffset bersama**: lupa memulihkan nilai lama mencemari
   case berikutnya dalam child yang sama (fork per case membatasi,
   tapi satu case bisa berisi banyak sub-uji). PluginAttach
   menimpanya dengan offset registri asli — urutan sub-uji penting.
4. **Attach dua kali** (PluginAttach/NodeName) dalam satu fork:
   registri per sisi menolak/menggeser offset → hasil divergen
   bukan karena bug. Sekali per sisi, case terpisah.
5. **MallocAlign/FreeAlign**: frame array ClumpInit/SetNumberOfBones
   memakai skema align per sisi; jangan FreeAlign silang, bandingkan
   isi saja. FreeAlign(nullptr) fault (quirk) — dtor ClumpData
   mengecek null, aman.
6. **Start/SetCurrentTime**: totalTime=0 + flag repeat = while tak
   hingga; totalTime harus > startTime atau repeat mati.
7. **UpdateAnimations**: association flag 0x4 + blend habis =
   delete-this di tengah iterasi (fixture heap wajib, dan daftar
   berubah); finish callback mengganti cb ke DefaultAnimCB per sisi
   (bandingkan non-null saja, pola test_animation); >11 association
   terpotong dari array node (quirk, bisa diuji tapi fixture besar).
8. **Float**: CalcTotalTimeCompressed dan konversi keyframe memakai
   skala 1/60, 1/4096, 1/1024 — expectMem framework menoleransi
   near-miss float; truncasi int16 harus persis.

## Usulan pembagian case DT_TEST (integrator)

1. `animblend_hierarchy_core` — ctor, SetName, FindSequence,
   CalcTotalTime, CalcTotalTimeCompressed, RemoveQuaternionFlips,
   GetSequenceBlock, AllocSequenceBlock (8 mangled; C2 ikut ctor).
2. `animblend_hierarchy_convert` — Uncompress, CompressKeyframes,
   RemoveUncompressedData, MoveMemory, Print (parsial).
3. `animblend_hierarchy_teardown` — dtor D1/D2, RemoveAnimSequences,
   Shutdown.
4. `rpanimblend_clump_list` — Add/SetBlendDeltas/GetAssociation×3/
   GetMain*/GetFirst(flags+clump)/Pause/UnPause/GetNum×3 (≤8 per
   case menurut pola wave: pecah dua).
5. `rpanimblend_clump_teardown` — RemoveAll, RemoveAssociations,
   Extract, Give, Destroy, Create, Copy, AllocateData, IsInitialized.
6. `rpanimblend_clump_frames` — FindBone, FindFrame, FindFrameFromHashKey,
   FillFrameArray, ClumpInit (+ CB nonskin indirect bila disetujui).
7. `rpanimblend_plugin` — PluginAttach, CreateAnimationForHierarchy
   (case sendiri karena mutasi registri).
8. `rpanimblend_clump_update` — UpdateAnimations tingkat 1-3.

Draft `03-anim-hierarchy-clump.cpp` mengimplementasikan fixture
bersama + case 1, 4 (sebagian), 6 (nonskin) dan kerangka 8 tingkat
1-2 sebagai titik mulai; sisanya mengikuti pola yang sama.
