# Proposal adapter A/B — Animation: CAnimBlendAssociation / StaticAssociation / Sequence / ClumpData

Worker 2/10, slice GAME/OTHER + ANIMATION. Draft pendamping:
`02-anim-blend-assoc.cpp` (di folder yang sama). Proposal saja — belum
diintegrasikan ke `device-test/native/tests/`, belum dijalankan di perangkat.

Sumber yang dibaca:

- `ledger/functions-arm64.csv` (filter `class` ∈ 4 class di bawah,
  `status != verified`)
- `source/game/Animation/AnimBlendAssociation.{h,cpp}`,
  `AnimBlendSequence.{h,cpp}`, `AnimBlendHierarchy.{h,cpp}` (di dalamnya
  `CAnimBlendClumpData`), `AnimManager.{h,cpp}` (sebatas
  `AddAnimBlockRef`/`RemoveAnimBlockRef`/`UncompressAnimation`),
  `RpAnimBlend.cpp` (sebatas `RpAnimBlendClumpFindBone` /
  `...FindFrameFromHashKey`), `source/game/Core/MemoryMgr.cpp`
- Pola adapter: `device-test/native/framework.h`,
  `device-test/native/tests/test_animation.cpp` (terutama
  `animblend_sequence` dan `animblend_association_helpers`),
  `device-test/native/tests/test_wave5.cpp` (ctor/dtor/D0 heap, case ≤8
  simbol), `test_wave9.cpp` (tanam `ClumpOffset=0x40`, seed
  `ms_aAnimBlocks`), `device-test/native/loader.cpp` (fork per case,
  timeout 25 dtk, `origFn` fallback base+alamat ledger, `revFn` =
  `rev_<mangled>`).

## Ringkasan klasifikasi

**44 simbol belum-verified (35 alamat unik; C1/C2 dan D1/D2 berbagi badan):**

| Kelas | Bisa A/B langsung | Parsial | Tidak bisa |
|---|---|---|---|
| CAnimBlendAssociation (19) | 7 | 12 | 0 |
| CAnimBlendStaticAssociation (9) | 5 | 4 | 0 |
| CAnimBlendSequence (8) | 8 | 0 | 0 |
| CAnimBlendClumpData (8) | 7 | 1 | 0 |
| **Total** | **27** | **17** | **0** |

Definisi:

- **Langsung** — twin fixture sintetis saja (pola `test_animation.cpp`:
  buffer sentinel identik per sisi, pointer/vptr di-mask/dinormalisasi),
  tanpa seeding global. Alokasi lewat `CMemoryMgr` tidak menghalangi:
  TERAMATI di `MemoryMgr.cpp`, `Malloc`/`Free` = tail-jump libc
  `malloc`/`free`, `MallocAlign`/`FreeAlign` = `malloc(size+align)` +
  align-up 64 dengan pointer asal di `result-8`, `MoveMemory(ptr)` =
  identitas. Jadi kedua sisi memakai allocator libc yang sama; yang
  dibandingkan adalah isi/offset/alignment, bukan nilai pointer.
- **Parsial** — bisa di-A/B, tetapi hanya pada domain input terbatas
  dan/atau dengan seeding global per sisi (`ClumpOffset`,
  `CAnimManager::ms_aAnimBlocks`), dan/atau objek harus di heap (D0),
  dan/atau sebagian output tidak teramati (isi memori tak-terinisialisasi,
  byte objek sesudah `operator delete`). Cabang di luar domain itu
  sengaja tidak dipanggil (alasan per fungsi di tabel).
- **Tidak bisa** — tidak ada. Tidak ada fungsi di slice ini yang mutlak
  butuh model/RpClump asli, file animasi, atau engine terdaftar, asalkan
  domain parsial di atas diterima. Yang *tidak* tercakup adalah cabang
  tertentu (hash-key frame lookup, uncompressed-cache), bukan fungsinya.

Catatan alias: C2/D2 yang belum-verified berbagi alamat dengan C1/D1 yang
sebagian sudah `verified` (mis. `CAnimBlendAssociation` C1 0x46196C
verified, C2-nya belum). Adapter tetap harus memanggil simbol C2/D2
secara eksplisit dan mendaftarkannya di daftar mangled `DT_TEST`, karena
`verified` naik per simbol di daftar itu (framework.h), bukan per alamat.
`origFn` akan resolve lewat fallback base+alamat ledger bila simbol tidak
di dynsym; `revFn` butuh `rev_<mangled C2/D2>` ada di libdtrev (alias
hasil `gen_aliases.py` atau definisi compiler) — TODO integrator:
cek keberadaan 9 simbol alias C2/D2 di slice ini sebelum run
(Static C2/D1/D2, Assoc C2/D1/D2, Sequence C2/D1/D2, ClumpData C1/C2/D1/D2
— sebagian mungkin sudah ada).

## Layout yang dipakai adapter (TERAMATI, dari header source/)

Tidak ada header source yang di-include adapter (pola test_animation);
semua akses via offset:

- `CAnimBlendStaticAssociation` 0x20: vptr@0, `m_iNumAnimBlendNodes`
  i16@0x08 (ctor default TIDAK menginisialisasi — quirk), `m_animId`
  i16@0x0A, `m_animGrp` i16@0x0C, `m_bitsFlag` u16@0x0E,
  `m_pAnimBlendSequences`@0x10, `m_pAnimBlendHierarchy`@0x18.
- `CAnimBlendAssociation` 0x60: vptr@0, `m_list`@0x08 (pNext/pPrev),
  `m_iNumAnimBlendNodes` i16@0x18 (ctor default/clump tidak
  menginisialisasi), `m_animGrp` i16@0x1A, pad@0x1C,
  `m_pAnimBlendNodes`@0x20, `m_pAnimBlendHierarchy`@0x28,
  `m_fBlendAmount`@0x30, `m_fBlendDelta`@0x34, `m_fCurrentTime`@0x38,
  `m_fSpeed`@0x3C, `m_fTimeStep`@0x40, `m_animId` i16@0x44,
  `m_bitsFlag` u16@0x46, `m_cbType` i32@0x48, pad@0x4C, `m_cb`@0x50 +
  `m_pCBData`@0x58 (ctor default/clump/copy tidak menginisialisasi
  pasangan callback ini — mask saat membandingkan hasil ctor).
  Flag: 0x0001 playing, 0x0002 repeat, 0x0004 delete-di-UpdateBlend,
  0x0008 blend-out saat finish, 0x0020 sync/skala total-time,
  0x4000 anim block sudah direferensikan.
- `CAnimBlendSequence` 0x10: union `m_nameHashKey` u32 /
  `m_boneTag` i16 @0x00 (ctor hanya menulis `m_boneTag=-1`, separuh atas
  union tak terinisialisasi), `m_bitsFlag` u16@0x04 (0x01 selalu dari
  SetNumFrames, 0x02 ada translasi, 0x04 compressed, 0x08 keyframe
  milik eksternal/jangan free, 0x10 boneTag valid),
  `m_iNumKeyFrames` i16@0x06, `m_pKeyFrames`@0x08.
  Keyframe uncompressed: stride 32 (translasi) / 20; quat float[4]@0,
  delta float@0x10, translasi float[3]@0x14. Compressed: stride 16/10;
  quat int16[4]@0, delta int16@0x08, translasi int16[3]@0x0A.
  Skala: quat 1/4096, delta 1/60, translasi 1/1024.
- `CAnimBlendClumpData` 0x28: `m_list`@0x00, `m_numBones` i32@0x10,
  pad@0x14 (ctor tidak menyentuh), `m_pExtractedVelocity`@0x18,
  `m_pFrameDataArray`@0x20. `AnimBlendFrameData` 0x20: Flags@0,
  posn@0x04, pFrame@0x10, `boneTag` i32@0x18.
- `CAnimBlendHierarchy` 0x28 (fixture pendukung): `m_hashKey`@0x00,
  `m_pSequences`@0x08, `m_NumSequences` i16@0x10, `m_bIsCompressed`
  bool@0x12, `m_bRunCompressed` bool@0x13, `m_animBlock` i32@0x14,
  `m_fTotalTime` float@0x18, `m_pLink`@0x20.
- `CAnimBlendNode` 0x20 (fixture pendukung): theta@0, ooSinTheta@0x04
  (`Init` tidak menyentuh keduanya — mask di array hasil alokasi),
  currentFrame i16@0x08, previousFrame i16@0x0A, timeRemaining@0x0C,
  sequence@0x10, association@0x18.
- `CAnimBlock` 0x20 (global pendukung): name[16]@0, loaded@0x10,
  `m_numRefs` i16@0x12, animIndex@0x14, numAnims@0x18.
  `CAnimManager::ms_aAnimBlocks` = `CAnimBlock[180]`, simbol
  `_ZN12CAnimManager14ms_aAnimBlocksE` (sudah dipakai wave7–11).
- `ClumpOffset` int32 global @0xBA962C: offset byte
  `CAnimBlendClumpData*` di dalam RpClump. Pola wave9: tanam 0x40 di
  kedua sisi (reversed mungkin berbagi global original lewat nama asm
  eksternal — tanam di keduanya, simpan & pulihkan nilai lama).

## Tabel 44 fungsi

Kolom kelas: **L** = langsung, **P** = parsial. "Kebutuhan" = state/data
yang harus disiapkan adapter di luar objek itu sendiri.

### CAnimBlendAssociation — 19

| Addr | Simbol (demangled) | Kelas | Kebutuhan / alasan |
|---|---|---|---|
| 0x46196C | `CAnimBlendAssociation()` C2 | L | Sentinel twin; mask vptr, `m_iNumAnimBlendNodes`@0x18, pad@0x1C/0x4C, `m_cb`/`m_pCBData` (tak terinisialisasi). Sisanya deterministik (blend 1, speed 1, id/grp −1). |
| 0x4619A8 | `CAnimBlendAssociation(RpClump*, CAnimBlendHierarchy*)` C1 | P | = ctor default + `Init(clump,hier)`. Butuh fake clump + `ClumpOffset` ditanam + hierarchy sintetis (lihat Init di bawah). |
| 0x4619A8 | idem C2 | P | Alias C1. |
| 0x4619E8 | `Init(RpClump*, CAnimBlendHierarchy*)` | P | Fake clump (buffer 0x80, `CAnimBlendClumpData*` di +0x40), clumpData sintetis (`m_numBones`, array `AnimBlendFrameData` dengan `boneTag` per frame), hierarchy sintetis (array sequence). **Domain aman: semua sequence berflag 0x10 (bone-tag)** → jalur `RpAnimBlendClumpFindBone` = scan `boneTag` murni. Sequence tanpa 0x10 masuk `RpAnimBlendClumpFindFrameFromHashKey` → `IsClumpSkinned` (`GetFirstAtomic` jalan di list atomic RpClump) + `GetFrameNodeName(pFrame)` per frame (plugin nama RwFrame; nama null crash di `CKeyGen::GetUppercaseKey`, quirk TERAMATI) — cabang itu tidak diuji. Tidak ada cek null clump/clumpData/hierarchy di badan ini (beda dari versi static). |
| 0x461B48 | `CAnimBlendAssociation(CAnimBlendAssociation&)` C1 | P | `Init(other)` + `ReferenceAnimBlock()`. Parsial karena Reference menyentuh global `ms_aAnimBlocks[hier->m_animBlock].m_numRefs` kecuali flag 0x4000 sudah terpasang di other. Seed/pulihkan entri block per sisi, atau preset 0x4000 (tapi maka cabang increment tidak teruji — lakukan keduanya). Hier null + flag bersih = deref null. |
| 0x461B48 | idem C2 | P | Alias C1. |
| 0x461BB4 | `Init(CAnimBlendAssociation&)` | L | Other sintetis: hierarchy ptr (fixture, tidak dideref selain disalin), numNodes 0..6, array node fixture berisi sentinel; hasil: field tersalin + node array baru (MallocAlign) berisi salinan node dengan `association` diarahkan ke dest. Blend/time/speed/callback/list dest TIDAK ditimpa — preset sentinel untuk membuktikan. |
| 0x461CA4 | `ReferenceAnimBlock()` | P | Global `ms_aAnimBlocks` (seed numRefs, bandingkan delta + flag 0x4000 terpasang; panggilan kedua no-op; preset 0x4000 = no-op tanpa deref hierarchy). `m_animBlock` harus 0..179; −1 (default hierarchy) = tulis di luar array. |
| 0x461CE0 | `CAnimBlendAssociation(CAnimBlendStaticAssociation&)` C1 | P | Sama seperti copy-ctor dari association (ReferenceAnimBlock/global). |
| 0x461CE0 | idem C2 | P | Alias C1. |
| 0x461D4C | `Init(CAnimBlendStaticAssociation&)` | L | Static sintetis: numNodes, array pointer sequence (boleh null per slot), hierarchy fixture. Node hasil: sequence dari static, association=dest, sisanya state `CAnimBlendNode::Init` (mask theta/ooSinTheta). |
| 0x461E30 | `~CAnimBlendAssociation()` D1 | L | Node array harus hasil `MallocAlign` per sisi (atau null) karena dtor `FreeAlign`; list tetangga fixture untuk membuktikan unlink; flag 0x4000 **bersih** agar tidak menyentuh global. Cabang 0x4000 (decrement `ms_aAnimBlocks`, deref hierarchy) = varian parsial dengan seeding — sertakan sebagai sub-case. Pointer node tidak di-null-kan (quirk) — jangan panggil dtor dua kali. |
| 0x461E30 | idem D2 | L | Alias D1. |
| 0x461EAC | `FreeAnimBlendNodeArray()` | L | Array MallocAlign per sisi / null (no-op). Pointer tidak di-null-kan; sesudah free jangan sentuh array, dan reset pointer fixture sebelum sub-case berikut (double-free). |
| 0x461EBC | `~CAnimBlendAssociation()` D0 | P | Objek harus heap (`malloc` 0x60) karena D0 = D1 + `operator delete(this)`; byte objek tak bisa dibaca sesudahnya. Yang teramati: unlink tetangga list + (varian 0x4000) decrement numRefs. Pola D0 heap wave5. |
| 0x461F34 | `AllocateAnimBlendNodeArray(int)` | L | n=0,1,3,6: pointer non-null, align 64, tiap node ter-Init (mask theta/ooSinTheta yang tak terinisialisasi dari malloc). Tidak mengeset numNodes, tidak membebaskan array lama (quirk) — mulai dari pointer null/sentinel yang memang mau dibuang. n negatif/raksasa: hitungan byte wrap 32-bit → malloc gagal/align crash, jangan uji. |
| 0x461FAC | `SetCurrentTime(float)` | P | Tiga lapis: (1) aritmetika clamp/wrap butuh hierarchy fixture `m_fTotalTime`; (2) selalu memanggil `CAnimManager::UncompressAnimation(hier)` — aman hanya pada domain: `m_bRunCompressed=1` + totalTime≠0 (langsung return), atau `m_bRunCompressed=0,m_bIsCompressed=0,m_pLink=null` (return). Domain `isCompressed=1,runCompressed=0` masuk uncompressed-cache global `ms_animCache` (belum ter-Init di harness → Insert/evict deref list kosong) — tidak diuji, TODO bila cache di-seed manual (store 50 link + sentinel, layout `CLinkList` 0x68 di AnimManager.h). (3) Re-seek node: node tanpa sequence dilewati (domain termudah); node bersequence memanggil `FindKeyFrame(t)` (uncompressed) / `SetupKeyFrameCompressed()` (run-compressed) — keduanya sudah verified, boleh disertakan 1 node bersequence dengan keyframe sintetis. **Hang: flag repeat 0x2 + totalTime 0 + time≥0 = loop tak berujung** (quirk original) — jangan pernah beri kombinasi itu; timeout fork 25 dtk akan membunuh case dan memblokir semua simbol di case itu. |
| 0x462090 | `SyncAnimation(CAnimBlendAssociation*)` | P | Mewarisi semua batasan SetCurrentTime + deref hierarchy kedua association; `other totalTime=0` = bagi-nol → inf/NaN masuk SetCurrentTime (dengan repeat = risiko hang). Domain: kedua totalTime >0, domain cache aman seperti di atas. |
| 0x4620C0 | `Start(float)` | P | = set flag 0x0001 + SetCurrentTime. Batasan sama persis. |
| — | (sudah verified, bukan slice ini) GetNode/SetBlend/SetBlendTo/Set*Callback/UpdateBlend/UpdateTime/UpdateTimeStep | — | Sudah ter-cover `animblend_association_helpers`; jangan duplikasi. |

### CAnimBlendStaticAssociation — 9

| Addr | Simbol (demangled) | Kelas | Kebutuhan / alasan |
|---|---|---|---|
| 0x461730 | `CAnimBlendStaticAssociation()` C2 | L | Sentinel twin; mask vptr + `m_iNumAnimBlendNodes`@0x08 (tak terinisialisasi). C1-nya sudah verified dengan cara yang sama. |
| 0x461758 | `CAnimBlendStaticAssociation(RpClump*, CAnimBlendHierarchy*)` C1 | P | Ctor + Init(clump,hier); kebutuhan sama dengan Init di bawah. Varian clump=null: hanya hierarchy disimpan, numNodes tetap tak terinisialisasi (mask). |
| 0x461758 | idem C2 | P | Alias C1. |
| 0x46177C | `Init(RpClump*, CAnimBlendHierarchy*)` | P | Fake clump + `ClumpOffset=0x40` + clumpData/frame array + hierarchy/sequence sintetis, domain bone-tag (flag 0x10) seperti versi association. Bedanya: clump null ditoleransi (hanya simpan hierarchy). Slot sequence hasil: pointer ke sequence fixture pada indeks frame yang cocok, null di slot lain; sequence `numKeyFrames<1` atau boneTag tak ketemu dilewati. Indeks frame = `(framePtr - frameArray)/0x20` tanpa cek batas — aman selama frame hasil scan memang di dalam array fixture (selalu, untuk FindBone). |
| 0x4618A0 | `~CAnimBlendStaticAssociation()` D1 | L | Array sequence hasil `CMemoryMgr::Malloc` per sisi / null; pointer tidak di-null-kan. |
| 0x4618A0 | idem D2 | L | Alias D1. |
| 0x4618C4 | `FreeSequenceArray()` | L | Seperti FreeAnimBlendNodeArray versi Malloc biasa. |
| 0x4618D4 | `~CAnimBlendStaticAssociation()` D0 | P | Heap-only (operator delete); yang teramati hanya tidak-crash + array ikut ter-free (tak teramati langsung). |
| 0x461910 | `AllocateSequenceArray(int)` | L | n=0,1,6: slot semua null, pointer non-null. Tidak mengeset numNodes / tidak membebaskan array lama (quirk). n negatif: byte wrap → jangan uji. |

### CAnimBlendSequence — 8 (semua langsung)

| Addr | Simbol (demangled) | Kelas | Kebutuhan / alasan |
|---|---|---|---|
| 0x463E30 | `CAnimBlendSequence()` C2 | L | Sentinel twin; separuh atas union @0x02..0x03 tak tersentuh (sentinel membuktikannya), boneTag=−1, flag/num 0, ptr null. |
| 0x463E44 | `~CAnimBlendSequence()` D1 | L | Dua domain: flag 0x08 (eksternal — buffer fixture harus utuh sesudah dtor, canary) dan tanpa 0x08 (buffer hasil Malloc per sisi, ter-free, jangan disentuh lagi); ptr null aman. |
| 0x463E44 | idem D2 | L | Alias D1. |
| 0x464014 | `Uncompress(unsigned char*)` | L | Keyframe compressed sintetis (int16 quat/delta/translasi), trans + no-trans. Buffer tujuan eksternal (flag hasil \|0x08, bit 0x04 dibersihkan) dan tujuan null = alokasi Malloc (flag 0x08/0x04 dibersihkan); buffer lama: eksternal (0x08) atau hasil Malloc per sisi karena di-Free — termasuk `Free(nullptr)` bila belum ada buffer. numFrames=0: return dini, flag/ptr tak berubah. numFrames negatif: loop dilewati tapi free/ganti/flag tetap jalan — boleh uji dengan buffer eksternal. Skala float eksak (1/4096 dst) → bitwise. |
| 0x464250 | `RemoveUncompressedData(unsigned char*)` | L | numFrames (uint16)==0: no-op total. Selain itu tail-call CompressKeyframes — uji num>0 (hasil = compress) dan num=0; num=−1: cek uint16 lolos (0xFFFF) lalu Compress jalan dengan loop kosong + free/ganti/flag. |
| 0x464260 | `CompressKeyframes(unsigned char*)` | L | Keyframe float sintetis, trans + no-trans, tujuan eksternal + null-alokasi. Trunkasi ke int16 tanpa rounding (quat/translasi), delta `fma(delta,60,0.5)` ditrunkasi. Sertakan tepi: quat ±1, 0.9999, >1 (wrap int16), NaN (→0), delta negatif (rounding ke arah nol), translasi besar (wrap). |
| 0x464428 | `MoveMemory()` | L | Tiga domain: flag 0x08 → false; ptr null → false; ptr hasil Malloc → `CMemoryMgr::MoveMemory` identitas di kedua sisi → false + ptr tak berubah. (Kalau original ternyata bukan identitas, case ini yang menangkapnya.) |
| 0x464474 | `Print()` | L | Badan kosong (single ret). Sentinel sequence harus utuh byte-per-byte. |

### CAnimBlendClumpData — 8

| Addr | Simbol (demangled) | Kelas | Kebutuhan / alasan |
|---|---|---|---|
| 0x46210C | `CAnimBlendClumpData()` C1 | L | Sentinel twin; mask pad@0x14. List/count/velocity/array ter-nol-kan. |
| 0x46210C | idem C2 | L | Alias C1. |
| 0x46211C | `~CAnimBlendClumpData()` D1 | L | Unlink tetangga list fixture; frame array hasil MallocAlign per sisi / null (FreeAlign). `m_pExtractedVelocity` tidak di-free (preset sentinel, buktikan tak disentuh). |
| 0x46211C | idem D2 | L | Alias D1. |
| 0x462154 | `SetNumberOfBones(int)` | P | Alokasi MallocAlign 64, ukuran dibulatkan ke kelipatan 64; isi array tak terinisialisasi → yang dibandingkan hanya numBones, pointer non-null + align 64, dan perilaku lanjutan (tulis sentinel frame lalu ForAllFrames menghitungnya; panggilan kedua membebaskan array lama). Array lama harus hasil MallocAlign per sisi. n=0 aman (alokasi 0→tetap pointer align); n negatif/raksasa: byte `(n<<5)` wrap 32-bit → malloc gagal lalu AlignPtr menulis di dekat null = crash kedua sisi — jangan uji. |
| 0x46219C | `ForAllFrames(callback, void*)` | L | Frame array fixture + callback pencatat (offset frame relatif array + boneTag + data ptr). numBones 0/negatif = nol panggilan. Callback yang sama dipakai kedua sisi; urutan/jumlah dibandingkan. |
| 0x462208 | `LoadFramesIntoSPR()` | L | Badan kosong. Sentinel utuh. |
| 0x46220C | `ForAllFramesInSPR(callback, void*, unsigned int)` | L | Badan kosong: callback TIDAK boleh terpanggil, sentinel utuh, untuk flags berapa pun. |

## Rancangan case (8 case, ≤8 simbol per case — pola wave5)

Satu crash/hang memblokir semua simbol di case-nya (loader: fork per
case, timeout 25 dtk), jadi fungsi berisiko-global dipisah dari yang
murni. Semua case grup `animation` agar bisa difilter bersama case
animasi yang sudah ada.

| # | Case | Simbol | Isi |
|---|---|---|---|
| 1 | `animblend_sequence_codec` | 8: Seq C2, D1, D2, Uncompress, RemoveUncompressedData, CompressKeyframes, MoveMemory, Print | Codec trans/no-trans × tujuan eksternal/alokasi, tepi trunkasi/NaN/wrap, num 0/negatif, dtor eksternal vs milik sendiri. |
| 2 | `animblend_clumpdata` | 8: ClumpData C1, C2, D1, D2, SetNumberOfBones, ForAllFrames, LoadFramesIntoSPR, ForAllFramesInSPR | Ctor/dtor unlink, callback pencatat, SetNumberOfBones 0/1/4/17 + ganti array. |
| 3 | `animblend_static_alloc` | 6: Static C2, D1, D2, FreeSequenceArray, D0, AllocateSequenceArray | Alokasi slot null, free, dtor, D0 heap. |
| 4 | `animblend_assoc_alloc_dtor` | 6: Assoc C2, D1, D2, FreeAnimBlendNodeArray, D0, AllocateAnimBlendNodeArray | Alokasi node ter-Init, unlink, D0 heap, varian dtor flag 0x4000 dengan seed block. |
| 5 | `animblend_assoc_copy` | 7: Assoc Init(Assoc&), Init(Static&), ReferenceAnimBlock, copy-ctor Assoc C1/C2, copy-ctor Static C1/C2 | Seed `ms_aAnimBlocks[3]` numRefs=5 per sisi (simpan/pulihkan), bandingkan delta numRefs + flag; preset-0x4000 no-op. |
| 6 | `animblend_static_clump_init` | 3: Static C1, C2, Init(clump,hier) | Tanam `ClumpOffset=0x40`; fake clump/clumpData 4 frame boneTag {10,20,30,40}; hierarchy 3 sequence bone-tag (cocok, miss, numKeyFrames=0); varian clump null. |
| 7 | `animblend_assoc_clump_init` | 3: Assoc C1, C2, Init(clump,hier) | Fixture sama dengan #6; node hasil: sequence ter-slot, association=dest, state Init. |
| 8 | `animblend_assoc_time` | 3: SetCurrentTime, SyncAnimation, Start | Domain cache-aman saja (runCompressed+total≠0, dan uncompressed+link null); clamp, wrap repeat, negatif, NaN; 1 node bersequence uncompressed + 1 node compressed untuk jalur re-seek. Tanpa totalTime=0+repeat. |

Total 44 simbol. Integrasi (di luar tugas proposal ini): pindahkan draft
ke `device-test/native/tests/test_animation2.cpp` (atau gabung ke
`test_animation.cpp`), ubah include `../../native/framework.h` →
`../framework.h`, jalankan `device-test/tools/gen_includes.py`, build
APK, run filter `animation`.

## Rancangan input konkret

### Sequence/keyframe sintetis (case 1, dipakai ulang 6–8)

- Compressed trans, 4 frame: quat int16 dari quat unit ×4096
  (mis. (0,0,0,4096), (2896,0,0,2896), (−4096,0,0,0), (1024,−2048,3072,−1024)),
  delta int16 {12, 6, 30, 0} (=0.2/0.1/0.5/0 dtk), translasi int16
  {(1024,0,−512), (0,2048,0), (−3072,1024,512), (32767,−32768,1)}.
- Compressed no-trans, 3 frame, stride 10.
- Uncompressed trans untuk Compress: quat float {(0,0,0,1),
  (0.9999,−1,1.5,NaN)}, delta {0.025, −0.025, 0.5}, translasi
  {(1.5,−2.25,100), (0,0,0), (−0.0009, 31.999, −32)} — menguji trunkasi,
  wrap int16, NaN→0, delta fma+0.5.
- Round-trip tidak diasumsikan identitas (trunkasi); yang dibandingkan
  selalu orig vs rev pada byte awal yang sama, bukan terhadap nilai
  harapan hitungan tangan.

### Association/static/hierarchy sintetis (case 3–5)

- Hierarchy fixture 0x28 sentinel, poke: `m_pSequences`=array sequence
  fixture, `m_NumSequences`, `m_bIsCompressed`/`m_bRunCompressed`,
  `m_animBlock=3`, `m_fTotalTime=2.0`, `m_pLink=null`.
- Other-association: numNodes=3, node fixture 3×0x20 berisi sentinel
  berbeda per node (theta/currentFrame/timeRemaining/sequence ptr ke
  sequence fixture bersama), flags {0x0003, 0x4003}, animId=7,
  animGrp=2. Dest preset blend=0.25/time=0.75 untuk membuktikan Init
  tidak menimpanya; copy-ctor dest harus blend=1/time=0/speed=1.
- Other-static: numNodes=3, array sequence {seqA, null, seqB}.
- Seed block: simpan `ms_aAnimBlocks[3]` kedua sisi, set numRefs=5,
  sesudah sub-case bandingkan numRefs orig vs rev lalu pulihkan.
  (Fork per case membuat kebocoran antar-case mustahil, tapi di dalam
  case nilai harus deterministik.)

### Fake clump (case 6–7)

- `ClumpOffset` orig+rev ditanam 0x40 (simpan/pulihkan).
- Clump buffer 0x80 sentinel; `*(void**)(clump+0x40)` = clumpData
  fixture per sisi. Sisa byte clump tidak dibaca pada domain bone-tag
  (FindBone hanya membaca clumpData lewat ClumpOffset) — TERAMATI dari
  badan `RpAnimBlendClumpFindBone` + `FindFrameIndex`.
- ClumpData: numBones=4, frameArray fixture 4×0x20, boneTag
  {10,20,30,40} di +0x18 tiap frame, pFrame sentinel (tidak dideref
  pada jalur bone-tag).
- Hierarchy: 3 sequence flag 0x13 (rotation+translasi+boneTag),
  boneTag {20, 99, 10}, numKeyFrames {2, 2, 0} → slot hasil yang
  diharapkan sama di kedua sisi: indeks1=seq0, sisanya null
  (99 miss, tag10 dilewati karena numKeyFrames<1).
- Efek samping global yang tidak dibandingkan: `pFrameDataFound`
  (static di RpAnimBlend, di-reset tiap panggilan Find*).

### Waktu (case 8)

- Assoc numNodes=2: node0 sequence null, node1 sequence uncompressed
  4 frame delta {0.2,0.3,0.1,0.4} (total 1.0) — atau varian compressed
  runCompressed=1. Hierarchy totalTime=2.0.
- SetCurrentTime: t ∈ {0, 0.5, 2.0, 2.5 (clamp), −1, NaN} × flag
  {0, 0x0002}; repeat: t=4.5→0.5, t=2.0→0.0. Bandingkan
  `m_fCurrentTime` bitwise + state node1 (mask theta/ooSinTheta bila
  perlu — FindKeyFrame sudah verified, perbedaan theta acos approx
  pernah muncul di test_animation untuk frame tunggal; pakai ≥2 frame
  dan quat tidak identik).
- SyncAnimation: this total 2.0, other total 4.0 current 1.0 → 0.5;
  other current 0 → 0.
- Start(0.25): flag 0x0001 terpasang + currentTime 0.25.

## Risiko crash/hang di original (dan mitigasi adapter)

1. **Hang SetCurrentTime/Sync/Start**: repeat (0x2) + totalTime 0 +
   time ≥ 0 → `while (cur >= total) cur -= total` tak berujung.
   Mitigasi: totalTime selalu >0 pada flag repeat; jangan uji
   totalTime=0 sama sekali di case 8 (clamp totalTime=0 tanpa repeat
   sebenarnya aman, tapi tidak sebanding risikonya bila flag bocor
   antar sub-case).
2. **Cache uncompress global**: `isCompressed=1, runCompressed=0`
   menyentuh `ms_animCache` yang belum ter-Init (sentinel list nol) →
   crash/evict hierarchy asing. Mitigasi: domain cache-aman saja
   (lihat tabel); cabang cache = TODO terpisah dengan seeding manual.
3. **Anim block di luar jangkauan**: `ReferenceAnimBlock`/dtor-0x4000/
   copy-ctor dengan `m_animBlock` −1 atau ≥180 menulis
   `ms_aAnimBlocks[-1].m_numRefs` (korupsi global, mungkin tidak crash
   tapi mengotori sisi original untuk case berikutnya di proses yang
   sama — fork per case membatasi, tetap jangan). Mitigasi: animBlock=3
   + seed/pulihkan.
4. **Hash-key frame lookup**: sequence tanpa flag 0x10 pada Init clump
   → `GetFirstAtomic` + `GetFrameNodeName` (nama frame null crash).
   Mitigasi: semua sequence fixture berflag 0x10.
5. **Alokasi wrap**: numNodes/numSequences/numBones negatif atau
   raksasa → ukuran byte wrap 32-bit, malloc kecil/gagal, lalu loop
   menulis jauh / AlignPtr menulis di dekat null. Mitigasi: n ∈
   {0,1,3,4,6,17} saja. (numKeyFrames negatif pada sequence aman
   karena loop-nya `i < num` dengan num i16 — sudah termasuk desain.)
6. **Double-free / use-after-free oleh quirk pointer-tidak-di-null-kan**:
   dtor/Free* tidak men-null-kan pointer array. Mitigasi: sesudah
   free/dtor, fixture di-reset total sebelum sub-case berikut; array
   hasil alokasi fungsi yang diuji dibebaskan tepat sekali lewat
   Free*/dtor pasangannya atau `CMemoryMgr::Free/FreeAlign` sisi yang
   sama.
7. **FreeAlign atas pointer bukan-MallocAlign**: dtor association/
   clumpData dan FreeAnimBlendNodeArray mengasumsikan pointer asal di
   `ptr-8`. Mitigasi: array yang akan di-free fungsi itu selalu dibuat
   oleh Allocate*/SetNumberOfBones/MallocAlign sisi yang sama, bukan
   buffer fixture statis.
8. **D0 atas buffer bukan heap**: `operator delete` atas buffer
   fixture = korupsi allocator. Mitigasi: D0 hanya atas `malloc`.
9. **Indeks frame di luar array pada Init clump**: tidak terjadi pada
   domain bone-tag (frame hasil scan ada di dalam array), tapi akan
   terjadi bila frameArray fixture dan numBones tidak konsisten
   (numBones lebih besar dari array sebenarnya → scan membaca keluar).
   Mitigasi: numBones = ukuran array fixture persis.
10. **ForAllFrames numBones > array**: callback dipanggil atas memori
    di luar fixture. Mitigasi sama: numBones konsisten; negatif/0 aman.
11. **SyncAnimation bagi nol**: other totalTime 0 → inf/NaN; dengan
    repeat di this = risiko hang #1. Mitigasi: totalTime other >0.
12. **Callback**: tidak ada fungsi slice ini yang memanggil callback
    association; satu-satunya callback adalah ForAllFrames (adapter
    sendiri) — aman. ForAllFramesInSPR harus membuktikan callback
    tidak terpanggil.

## Kebutuhan utama (ringkasan untuk integrator)

1. Tidak perlu model, file .ifp, RpClump asli, atau registrasi engine.
   Semua state bisa difabrikasi: association/static/sequence/clumpData/
   hierarchy/node/keyframe adalah buffer datar dengan layout TERAMATI.
2. Dua seeding global saja: `ClumpOffset=0x40` (case 6–7) dan
   `ms_aAnimBlocks[3].m_numRefs` (case 4–5), keduanya simpan/pulihkan,
   pola wave9.
3. Domain yang sengaja ditinggalkan (parsial, bukan tidak-bisa):
   hash-key frame lookup pada Init clump, uncompressed-cache pada
   SetCurrentTime, isi memori tak-terinisialisasi (theta node, array
   SetNumberOfBones, field ctor yang quirk-tak-terinisialisasi), byte
   objek sesudah D0.
4. Cek simbol alias `rev_*C2Ev/D2Ev` di libdtrev sebelum run; orig
   resolve via fallback alamat ledger.
5. Draft `.cpp` pendamping mengimplementasikan 8 case di atas sebatas
   domain aman; yang ditandai TODO di dalamnya: cabang cache
   SetCurrentTime, hash-key Init, dan penyesuaian include saat
   dipindah ke `native/tests/`.
