# Proposal adapter A/B — Animation frame callbacks + fungsi bebas sisa

Worker 5/10, slice GAME/OTHER + ANIMATION. Draft pendamping:
`05-anim-frame-callbacks.cpp` (belum masuk build; integrasi = pindah ke
`device-test/native/tests/` + regenerasi `cases.inc` oleh integrator;
syntax-check host `g++ -std=c++17 -fsyntax-only` lolos, BELUM diuji di
perangkat).

## Ringkasan

Kelompok utama **24 fungsi** (ledger `functions-arm64.csv`: subsystem
Animation, class kosong, status `reversed`): **22 bisa A/B langsung**
dengan fixture fabrikasi, **2 parsial** (RpAnimBlendFrameGetName/
SetName — cakupan cabang bergantung state plugin nama), **0 tidak
bisa**. Ditambah catatan klasifikasi **48 fungsi class-kosong Animation
lainnya** yang ragu irisannya dengan worker 3 (tabel terakhir; tidak
diklaim di draft ini).

Kunci yang membuat frame callback bisa: callback tidak butuh clump/
model nyata — hanya `AnimBlendFrameData` + `AnimBlendUpdateData`
berisi array pointer node, dan node/sequence/association fabrikasi
persis pola `NodeFix` yang sudah terbukti di `test_animation.cpp`
(animblend_node_update_advance / animblend_node_compressed). Satu-
satunya state global adalah `gpAnimBlendClump` untuk jalur velocity,
dan itu bisa dipasang per sisi lewat primer sah (di bawah).

## Daftar fungsi utama (24)

### FrameUpdateCallBack* (6) — `source/game/Animation/AnimBlendUpdate.{h,cpp}`

Signature TERAMATI header: `void (AnimBlendFrameData*, void*)`, static
di original (`_ZL...` mangling, asm label di .cpp).

| Addr | Fungsi | Kelas |
|---|---|---|
| 0x4649B0 | `FrameUpdateCallBackCompressedSkinned` | bisa |
| 0x464F10 | `FrameUpdateCallBackCompressedNonSkinned` | bisa |
| 0x465448 | `FrameUpdateCallBackSkinned` | bisa |
| 0x4659E8 | `FrameUpdateCallBackNonSkinned` | bisa |
| 0x46621C | `FrameUpdateCallBackOffscreen` | bisa |
| 0x466280 | `FrameUpdateCallBackWithVelocityExtractionSkinned` | bisa (primer velocity wajib) |

Kebutuhan data/state (semua dari body `FrameUpdateCore`,
AnimBlendUpdate.cpp:119-391):

- `AnimBlendFrameData` 0x20: `Flags` i8@0 (0x2 skip rotasi, 0x4 skip
  translasi, 0x8 velocity frame, 0x10 full-velocity), `posn`@4,
  `pFrame`/`pStdKeyFrame`@0x10, `boneTag`@0x18 (tidak dibaca).
- `AnimBlendUpdateData` 0x68: `includePartial`@0,
  `apAnimBlendNodeArrays[12]`@8 null-terminated. Tiap entri di-advance
  `node+1` sesudah diproses (termasuk node tanpa sequence), kecuali
  Offscreen non-velocity yang tidak menyentuh apa pun.
- Per association: `CAnimBlendNode` 0x20 (theta/ooSinTheta@0/4,
  current/previousFrame i16@8/0xA, timeRemaining@0xC, sequence@0x10,
  association@0x18), `CAnimBlendSequence` 0x10 (bitsFlag u16@4:
  0x1 rotasi, 0x2 translasi, 0x4 compressed; numKeyFrames i16@6;
  keyFrames@8), `CAnimBlendAssociation` 0x60 (blendAmount@0x30,
  timeStep@0x40, bitsFlag u16@0x46). Keyframe: uncompressed stride
  32/20, compressed 16/10 — encoding sama seperti `buildFrames`
  test_animation (quat float / int16×4096, delta float / int16÷60,
  translasi float / int16÷1024).
- Output skinned: `RpHAnimBlendInterpFrame` 0x1C (q@0, t@0x10).
  Output non-skinned: `RwFrame` 0xC8, modelling matrix 0x40@0x20;
  diakhiri `RwMatrixUpdate` selalu (body-nya hanya
  `flags &= ~0x20003`, RwMatrix.cpp:266, sudah verified) — tidak
  butuh engine.
- Jalur velocity membaca `gpAnimBlendClump->GetVelocityPtr()`
  (m_pExtractedVelocity@0x18 di CAnimBlendClumpData 0x28) **unchecked**
  bila flag frame 0x8 set, dan menulis `velocity[0..2]` bila flag 0x4
  tidak set. `WithVelocityExtractionSkinned` yang dipanggil langsung
  selalu masuk jalur partial-velocity tanpa cek 0x8 sendiri.

**Primer gpAnimBlendClump (titik kritis).** `gpAnimBlendClump` static
`_ZL16gpAnimBlendClump` @0xB8EB78. Sisi reversed ter-globalize
(`rev__ZL16gpAnimBlendClump` ada di `device-test/build/globalize.txt`)
tapi sisi original lokal: tidak di dynsym, bukan baris ledger, jadi
`c.origFn` (dlsym + fallback alamat ledger, loader.cpp) tidak bisa
me-resolve-nya; aritmetika alamat dari fungsi ledger tidak punya
preseden di test yang ada. Jalan sah: `RpAnimBlendClumpUpdateAnimations`
menulis `gpAnimBlendClump = ClumpData(clump)` **sebelum** cek list
kosong (AnimBlendUpdate.cpp:468-473), jadi satu panggilan primer per
sisi dengan clump fabrikasi ber-list kosong memasang gp per sisi tanpa
efek lain. Syaratnya `ClumpOffset` ter-resolve dan ditanam 0x40 per
sisi (pola wave9/10, resolve opsional di sana — BELUM TERBUKTI selalu
berhasil). Primer adalah fungsi irisan worker 3: di-resolve/dipanggil
tapi **tidak diklaim** di daftar DT_TEST draft ini. Bila primer gagal,
case velocity di draft **fail keras**, bukan pass diam-diam, supaya
`WithVelocityExtractionSkinned` tidak naik verified tanpa cabang
velocity benar-benar jalan. Integrator yang tidak mau primer bisa
memisah: 5 callback lain tetap bisa diverifikasi jalur normalnya saja,
tapi klaim velocity-nya harus ditahan.

Rancangan input konkret (di draft, 2 case):

- `frame_callbacks_normal` (5 callback tanpa WithVelocityExtraction):
  0/1/2 association; frameFlags 0/0x2/0x4/0x6; includePartial 0/1
  dengan association partial (flags 0x13, blend 0.3 → partialBlend
  0.7); node tanpa sequence; sequence tanpa translasi / tanpa rotasi;
  30 iterasi acak per callback (blend −0.5..1.5, timeStep, posn).
- `frame_callbacks_velocity` (keenamnya): frameFlags 0x08 (partial
  xy) dan 0x18 (full xyz); association flags 0x43 (velocity), 0xC3
  (+ekstrak x), 0x03 (tanpa ekstrak), 0x2043 (dikecualikan 0x2000),
  pendamping partial 0x413 (mask partialBlend skinned
  `(flags & 0x410) == 0x10`); timeStep 2.0 untuk `animHasLooped` →
  endTrans; 0x1C skip translasi (velocity tidak ditulis); 20 acak.
- Perbandingan: frameData tanpa lane pointer, interp/modelling penuh,
  velocity[3], indeks advance node array (bukan pointer mentah),
  node/sequence/association lane non-pointer, byte keyframe penuh
  (flip kuaternion compressed in-place ikut teramati).

Risiko crash / triage:

- Flag 0x8 tanpa primer = deref `gpAnimBlendClump` null/stale di
  kedua sisi. Draft selalu primer dulu di case velocity; case normal
  tidak pernah menyetel 0x8.
- `numKeyFrames`/currentFrame di luar array keyframe = baca liar di
  `CAnimBlendNode::Update[Compressed]`. Draft mengunci 4 keyframe,
  current 1/previous 0, timeRemaining di dalam delta — sama seperti
  fixture test_animation yang sudah jalan.
- Quirk non-skinned normal: komponen x kuaternion ternormalisasi
  memakai `lastTempTransY` (AnimBlendUpdate.cpp:170-176) — input
  sequence tanpa translasi membuat nilainya 0; kedua sisi harus sama,
  ini justru yang mau dibuktikan.
- Pad matrix modelling: `CQuaternion::Get` bisa menulis lane pad
  berbeda antar sisi (preseden maskMatPads di test_animation untuk
  RtSlerp). Draft membandingkan modelling penuh; bila diff hanya di
  pad 0x1C/0x2C/0x3C, mask lane itu saja dan catat, jangan longgarkan
  basis/pos.
- NaN: sign-flip kuaternion skinned membedakan NaN dot
  (`signFlipNaNAdd`). Draft tidak menyuntik NaN (quat unit selalu);
  cabang NaN BELUM ter-cover — tambahkan hanya bila integrator mau,
  dengan ekspektasi diff sah antar jalur.

### SwapEndianness<*> (11) — `AnimManager.{h,cpp}`, 0x467740..0x46776C

**Bisa langsung, murni.** Semua instantiansi satu `ret` 4 byte di build
little-endian ini (TERAMATI header + ukuran ledger 4): CompressedQuat,
CompressedVector, QuaternionData, CCompressedAnimBlendKeyFrame,
CCompressedAnimBlendKeyFrameNoTrans, CAnimBlendKeyFrame,
CAnimBlendKeyFrameNoTrans, CAnimManager::CIFFAnimData, CIFFRTKey,
CIFFRKey, CIFFRTSKey. Adapter: buffer pola 0x40 per simbol harus utuh
sesudah panggilan, plus panggilan nullptr (aman persis karena ret
polos; membuktikan tidak ada deref tersembunyi). Tidak ada state.

### Fungsi bebas murni lain (5) — bisa langsung

| Addr | Fungsi | Rancangan input |
|---|---|---|
| 0x460CFC | `strcmpIgnoringDigits(const char*, const char*)` bool | Pasangan tetap (kosong, case, digit di tengah/akhir, prefix, byte ≥0x80) + 500 acak alfabet `abAB019_`. Tanpa nullptr (crash kedua sisi, tak bernilai). |
| 0x46992C | `ConvertBoneTag2BoneName(int)` | Sapu tag −5..320 + INT32_MIN/MAX; bandingkan nullptr-ness + isi string, bukan pointer. Tag 5 → "Head" quirk ikut tersapu. |
| 0x469AD0 | `ConvertPedNode2BoneTag(int)` | Sapu −5..25 + ekstrem; tabel 1..18, di luar → −1. |
| 0x46ADAC | `RpAnimBlendGetNextAssociation(assoc)` | Rantai 4 association fabrikasi (m_list@8), dari tiap node; return dinormalisasi ke indeks/−1. |
| 0x46ADC0 | `RpAnimBlendGetNextAssociation(assoc, uint32 flags)` | Rantai sama, flags per node {0x1,0x10,0x11,0}; mask {0,1,0x10,0x11,0xFFFF,0x80000000}. Mask 0 selalu nullptr. |

### RpAnimBlendFrameGetName/SetName (2) — parsial

| Addr | Fungsi | Kelas |
|---|---|---|
| 0x46A154 | `RpAnimBlendFrameGetName(RwFrame*)` | parsial |
| 0x46A158 | `RpAnimBlendFrameSetName(RwFrame*, char*)` | parsial |

Keduanya delegasi tipis ke `Get/SetFrameNodeName` (NodeNamePlugin,
`source/game/Renderer/NodeNamePluginFree.{h,cpp}`): slot nama 0x18 di
`frame + gPluginOffset`, strncpy 0x17 + terminator (truncate 23 char);
offset ≤0 (sebelum `NodeNamePluginAttach`) Get mengembalikan nullptr
dan Set no-op. Masalahnya `gPluginOffset` static lokal di kedua sisi
dan **tidak** ter-globalize di sisi reversed (tidak ada di
`build/globalize.txt`), jadi adapter tidak bisa menanam offset untuk
memaksa cabang slot; memanggil Attach per sisi butuh registry plugin
RW yang hidup (state engine, mutasi global) — di luar pola fabrikasi
aman. Draft adaptif: buffer frame 0x200 (slot di offset plugin wajar
~0xC8 tetap di dalam), Set→Get roundtrip dibandingkan isinya +
return == frame, nama termasuk >23 char. Apa pun state prosesnya
kedua sisi harus sepakat; tapi cabang yang ter-cover bergantung state
itu (BELUM TERBUKTI offset kedua sisi 0 saat case jalan di perangkat).
Risiko: state asimetris (satu sisi sudah Attach, sisi lain belum)
membuat case gagal — itu kegagalan jujur untuk triage, bukan untuk
dipaksa pass. Jangan bandingkan buffer mentah: offset kedua sisi bisa
beda. Naik ke "bisa" penuh hanya bila integrator meng-globalize
`_ZL13gPluginOffset` di build reversed **dan** menemukan jalan sah
menanam sisi original (alamat 0xC885C0 TERAMATI di header, tapi
aritmetika alamat belum berpreseden).

## Irisan ragu: 48 fungsi class-kosong Animation lainnya

Di luar 24 di atas, ledger punya 48 lagi (72 total class-kosong
Animation belum verified). Sebagian besar keluarga
`RpAnimBlendClump*` yang diduga milik worker 3; diklasifikasi singkat
di sini supaya tidak hilang, **tidak diklaim** draft ini. Fixture
bersama yang mereka butuhkan: clump fabrikasi + `ClumpOffset` ditanam
0x40 + `CAnimBlendClumpData` (list association sentinel m_list@0,
numBones@0x10, frameDataArray@0x20) + rantai association seperti
fixture GetNextAssociation di draft.

- **Bisa** (list/clump fabrikasi saja): `RpAnimBlendClumpIsInitialized`
  0x46A974, `SetBlendDeltas` 0x46AA14, `GetAssociation` ×3
  0x46AAF4/0x46AB48/0x46AB7C (yang bool+hierarchy: bool diabaikan,
  hierarchy pointer dibandingkan sebagai nilai), `GetMainAssociation`
  0x46ABB0 (+out-param runner-up), `GetMainPartialAssociation`
  0x46AC80, `GetMainAssociation_N` 0x46ACE8,
  `GetMainPartialAssociation_N` 0x46AD28, `GetFirstAssociation(flags)`
  0x46AD68, `PauseAllAnimations` 0x46ADF4, `UnPauseAllAnimations`
  0x46AE24, `GetNumAssociations` 0x46AE54,
  `GetNumPartialAssociations` 0x46AE78,
  `GetNumNonPartialAssociations` 0x46AEB4,
  `ExtractAssociations` 0x46AEF4 (detach list, return head),
  `FrameFindByBoneCB` 0x46A6D8, `FrameInitCBskin` 0x46AF78,
  `FrameInitCBnonskin` 0x46B008 (baca modelling.pos),
  `FrameForAllChildrenCountCBnonskin` 0x46AF80 dan
  `FrameForAllChildrenFillFrameArrayCBnonskin` 0x46AFC0 (pohon RwFrame
  fabrikasi + `RwFrameForAllChildren` per sisi — rekursi callback
  adalah fungsi sisi itu sendiri, jadi A/B tetap sah),
  `AnimBlendClumpCreate` 0x46A3F4 (tulis nullptr di offset),
  `AnimBlendClumpCopy` 0x46A458 (selalu nullptr),
  `FindCutsceneAudioTrackId` 0x54E688 (tabel nama, murni),
  `GetNextLine` 0x54E6D8 (murni; size diabaikan),
  `ScratchPadMemcpy` 0x6F7350 (memcpy).
- **Parsial**: `RpAnimBlendClumpUpdateAnimations` 0x464624 (list kosong
  bisa — itu primer di atas; jalur penuh butuh association+hierarchy
  terdaftar, `GetFirstAtomic`/`RpSkinGeometryGetSkin`,
  `RwFrameUpdateObjects`, callback finish — fabrikasi mungkin tapi
  besar), `RpAnimBlendClumpGetFirstAssociation(clump)` 0x46623C
  (butuh IsInitialized + list; sebenarnya bisa dengan fixture clump,
  ditandai parsial hanya karena irisan), `RpAnimBlendAllocateData`
  0x46A17C (new per sisi, bandingkan isi 0x28, jangan free lintas
  sisi), `AnimBlendClumpDestroy` 0x46A3FC (delete data + remove all;
  list kosong bisa, list berisi butuh association hasil operator new
  per sisi), `RpAnimBlendCreateAnimationForHierarchy` 0x46A460
  (nullptr bisa langsung; non-null butuh `RtAnimAnimationCreate`
  alokasi RW), `RpAnimBlendClumpFindFrame` 0x46A4A4 /
  `FindFrameFromHashKey` 0x46A5A0 / `FindBone` 0x46A694 +
  `FrameFindByNameCBskin` 0x46A518 / `CBnonskin` 0x46A560 /
  `FrameFindByHashKeyCBskin` 0x46A618 / `CBnonskin` 0x46A658
  (jalur non-skinned bisa dengan frameDataArray fabrikasi; jalur
  skinned butuh atomic+skin supaya `IsClumpSkinned` benar; CBnonskin
  crash bila nama frame nullptr — quirk TERAMATI; `pFrameDataFound`
  static hanya teramati lewat return Find*),
  `RpAnimBlendClumpFillFrameArray` 0x46A6F0 + `FillFrameArrayCBnonskin`
  0x46A7A4 (non-skinned butuh `GetFrameHierarchyId`; skinned butuh
  hierarchy+`RpHAnimIDGetIndex`, indeks −1 tidak dicek — quirk),
  `RpAnimBlendClumpAddAssociation` 0x46A9A0 (prepend list + `Start()`
  → `SetCurrentTime` menyentuh hierarchy/node; bisa bila hierarchy
  fabrikasi cukup, BELUM TERBUKTI), `RemoveAllAssociations` 0x46AA50 /
  `RemoveAssociations` 0x46AA98 / `GiveAssociations` 0x46AF18
  (delete association: fixture harus dialokasi operator new per sisi,
  bukan stack), `CalculateBoundingSphereRadiusCB` 0x5500D8 (atomic
  fabrikasi + rantai frame + `RwV3dTransformPoints`; cabang resync
  bit 0x2 dihindari/difabrikasi).
- **Tidak bisa terisolasi**: `RpAnimBlendPluginAttach` 0x46A30C
  (registrasi plugin + skema interpolasi ke registry RW hidup,
  mutasi `ClumpOffset` global), `RpAnimBlendClumpInit` 0x46A7D4
  (skin/hierarchy/pohon frame nyata; crash bila 0 frame),
  `UpdateCutsceneObjectBoundingBox` 0x550190 (col model global per
  modelId unchecked + `RpClumpForAllAtomics`).

Hitungan irisan: 26 bisa + 19 parsial + 3 tidak bisa = 48 (klasifikasi
cepat dari body, bukan dari percobaan perangkat).

## Catatan integrasi

- Urutan case: `anim_free_pure` + `swap_endianness_anim` dulu (murni,
  nol risiko), lalu `frame_callbacks_normal`, `frame_callbacks_velocity`
  (bergantung primer), terakhir `frame_name` (state-dependent).
- Semua case fork-per-case framework; mutasi global primer
  (`ClumpOffset`, `gpAnimBlendClump`) tidak bocor antar case.
- Klaim verified hanya untuk simbol di daftar DT_TEST tiap case;
  primer `RpAnimBlendClumpUpdateAnimations` sengaja tidak diklaim di
  sini (milik worker 3 / irisan).
