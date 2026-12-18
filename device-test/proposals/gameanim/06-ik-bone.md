# Proposal A/B — GAME/OTHER+ANIMATION kelompok 6/10: IKChain/BoneNode

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat).
Sumber: `ledger/functions-arm64.csv` filter
`class in (IKChain_c, IKChainManager_c, BoneNode_c, BoneNodeManager_c)`,
`status!='verified'`; `source/game/Peds/{IKChain,IKChainManager,BoneNode,
BoneNodeManager}.{h,cpp}`; pola adapter
`device-test/native/tests/test_animation.cpp` (setupRwEngine, buffer ABI),
`test_entity.cpp` kasus `ped_ik_bone_math` (9 fungsi BoneNode_c sudah
`verified` dari sana), `test_hud_weapons.cpp` (List_c), dan pola
dummy-entity/RefGuard dari proposal `platform/04-thescripts`.

## Hitungan

65 baris ledger belum-verified = **59 alamat unik** (C1/C2 dan D1/D2
berbagi badan di keempat kelas). BoneNode_c total 19 baris, 9 sudah
verified, tersisa 10 di sini.

| Klasifikasi | IKChain_c (24) | IKChainManager_c (21) | BoneNode_c (10) | BoneNodeManager_c (10) | Total |
|---|---|---|---|---|---|
| bisa-A/B-langsung | 19 | 15 | 10 | 10 | **54** |
| parsial | 5 | 6 | 0 | 0 | **11** |
| tidak-bisa | 0 | 0 | 0 | 0 | **0** |

Definisi sama seperti proposal kelompok lain:
- **langsung**: cukup buffer sintetis + pola terbukti (setupRwEngine,
  dummy entity type-1 + RefGuard, normalisasi pointer ke index).
  Tanpa ped/clump/render hidup.
- **parsial**: jalur utama butuh fake state baru yang belum terbukti
  (clump→skin→hierarchy palsu, kamera/model untuk GetIsOnScreen,
  alokasi task/chain), atau hanya sebagian jalur yang aman diisolasi.
  Mengklaim `verified` dari jalur parsial saja melebih-lebihkan bukti —
  integrator memutuskan per fungsi.
- **tidak-bisa**: tidak ada. Semua fungsi punya jalur yang bisa
  difabrikasi; yang berat masuk parsial, bukan mustahil.

Draft adapter untuk 54 langsung: `06-ik-bone.cpp` (7 kasus DT_TEST).

## Fakta kunci untuk adapter (TERAMATI dari source)

- **Global bersama (shared), bukan per-side.** `BoneNodeManager_c::
  ms_boneInfos[32]` (0x88C5F8), `g_boneNodeMan` (0xC92328),
  `g_ikChainMan` (0xC98340), `TheCamera`, `ClumpOffset`,
  `CWorld::ms_nCurrentScanCode` hanya *dideklarasikan* di source
  reversed, tidak didefinisikan (grep: tidak ada definisi di
  `source/`). Di libdtrev referensi tak-terdefinisi itu terikat ke
  simbol ekspor libGTASA.so (terverifikasi di dynsym lokal: keenamnya
  ada, tipe B/D), jadi **satu salinan dipakai kedua sisi** dan
  `c.rev("g_boneNodeMan")` mengembalikan nullptr (tidak ada
  `rev_g_boneNodeMan`). Konsekuensi:
  - `ms_boneInfos` adalah tabel asli yang sama untuk orig+rev,
    read-only dalam praktik: adapter membaca tag/parent dari tabel
    itu sendiri lewat `c.origFn(...)`, jangan hardcode nilai tag
    (isi tabel tidak ada di source reversed, BELUM TERBUKTI dari
    header). A/B membuktikan logika scan/lookup, bukan isi tabel.
  - Fungsi yang menulis global bersama (`IKChain_c::Exit` →
    pool `g_boneNodeMan`, `IKChainManager_c::Update` → scan code,
    `CanAccept*` membaca `TheCamera`) harus di-seed ulang sebelum
    tiap sisi dan di-snapshot di antara sisi (pola shared-buffer
    wave9/10), bukan dibandingkan per-side.
- **Deviasi zero-init ctor.** Ctor asli keempat kelas hanya
  mengkonstruksi base ListItem_c (+ List_c anak/pool); member lain
  dibiarkan tak terinisialisasi. Di reversed, member `RwV3d`/
  `RwMatrixTag`/`RtQuat` (IKChain.h) zero-initialise (dicatat di
  BoneNode.h). Adapter ctor: buffer di-nol-kan dulu lalu bandingkan
  penuh, plus buffer prefill dengan perbandingan hanya slice yang
  benar-benar ditulis ctor (base 0x00..0x0F, childList/pool/list).
  Membandingkan buffer prefill penuh akan "gagal" karena deviasi
  yang sudah diketahui, bukan bug baru.
- **Layout** (DWARF, dari header): BoneNode_c 0xC0 (boneTag 0x10,
  pAnimKeyFrame 0x18, keyFrameQuat 0x20, keyFrameTrans 0x30,
  parent 0x40, childList 0x48, wldMat 0x60, minLimit 0xA0,
  maxLimit 0xAC, speed 0xB8); BoneNodeManager_c 0x6018
  (m_boneNodes[128] stride 0xC0, pool 0x6000); IKChain_c 0x78
  (pPed 0x10, numBoneNodes 0x18, ppBoneNodes 0x20, pPivotWldMat
  0x28, blend 0x30, effectorBoneTag 0x34, effectorVec 0x38,
  pivotBoneTag 0x44, pEntity 0x48, offsetBoneTag 0x50, offsetPos
  0x54, speed 0x60, targetPos 0x64, updateTarget 0x70, slotId
  0x71, priority 0x72); IKChainManager_c 0xF30 (m_ikChains[32]
  stride 0x78, list 0xF00, pool 0xF18); BoneInfo_t 0x28;
  RpHAnimBlendInterpFrame { RtQuat q 0x00; RwV3d t 0x10 } 0x1C;
  AnimBlendFrameData 0x20 (Flags 0x00, pStdKeyFrame 0x10).
- **List_c** (FxList.cpp, sudah verified): AddItem prepend,
  RemoveAll O(1) tanpa menelusuri list (aman sesudah double-Init),
  dtor kosong. Pool BoneNodeManager sesudah Init: head = node[127],
  GetBoneNode menurun 127,126,…; ReturnBoneNode LIFO.
- **RW helpers butuh engine.** CalcWldMat→RwMatrixMultiply,
  BlendKeyframe→RtQuatSetupSlerpCache, IsFacingTarget/
  MoveBonesToTarget→RwV3dTransformVector/Normalize/Length,
  RtQuatConvertFromMatrix/Rotate/TransformVectors: salin
  `setupRwEngine` dari test_animation.cpp apa adanya, kalau tidak
  kedua sisi crash di RwEngineInstance null sebelum A/B.
- **Quirk yang wajib dihindari/ditandai:**
  - Tag tak dikenal di `BoneNode_c::Init/InitLimits` mengindeks
    `ms_boneInfos[-1]` (baca OOB sebelum tabel). Karena tabelnya
    shared, hasilnya deterministik identik dua sisi, tapi tetap
    baca di luar objek — draft mengecualikannya; integrator boleh
    menambah 1 kasus sadar-risiko. `GetIdFromBoneTag` tak dikenal
    aman (-1), wajib diuji.
  - `IKChain_c::ClampLimits` tag hilang meneruskan `this=nullptr`
    ke ClampLimitsDefault/Current yang badannya `ret` polos —
    aman dan wajib diuji (quirk). Sebaliknya GetLimits/SetLimits/
    GetBoneSpeed/SetBoneSpeed tag hilang = deref null, crash dua
    sisi, bukan bukti — jangan diuji.
  - `IKChain_c::Update` dengan 0 node membaca `m_ppBoneNodes[-1]`;
    `SetupBones` tanpa cek batas array stack 32 dan loop tak
    berhenti bila parentBoneTag tak pernah mencapai pivot
    (hang). Adapter parsial harus memilih rantai parent nyata dari
    tabel yang terbukti berakhir di pivot.
  - `BoneNodeManager_c::Init` dua kali = double-add (count 256,
    link cycle). Uji hanya count/head/tail ternormalisasi, jangan
    telusuri pool sesudahnya; Reset sesudahnya aman (RemoveAll O(1)).
  - `ReturnBoneNode(nullptr)` deref di AddItem — jangan diuji.
  - `AbortLookAt/AbortPointArm` tanpa cek null manager: ped tanpa
    IK-manager task crash dua sisi — jangan diuji jalur itu.
  - `MoveBonesToTarget` dengan entity non-null tapi rwObject null
    memanggil `TestMatrix(nullptr)` tanpa syarat; perilaku
    TestMatrix(null) BELUM TERBUKTI — selalu beri rwObject+frame.
  - BlendKeyframe jalur slerp: reversed memakai aproksimasi Taylor
    SinApprox, asli sinf inlined; test_animation mengecualikan
    jalur slerp umum dari bitwise. Framework menoleransi near-miss
    float (1e-5/2e-5 relatif); pilih quat berdekatan + ortogonal,
    catat nearMiss, jangan paksa bitwise.

## bisa-A/B-langsung (54) — draft di 06-ik-bone.cpp

### BoneNode_c (10)
Buffer node 0xC0 per sisi; keyframe bersama (pointer sama dua sisi).
Tag valid dibaca dari `ms_boneInfos` shared saat runtime.

| Fungsi | Rancangan input konkret |
|---|---|
| C1, C2 | Buffer nol → banding penuh; buffer prefill 0xAA → banding slice 0x00..0x0F + 0x48..0x5F saja (deviasi zero-init). |
| D1, D2 | Buffer prefill penuh (termasuk childList terisi sentinel) → tak berubah sama sekali. |
| Init | Keyframe {q acak, t acak}; childList di-seed 2 item palsu (bukti RemoveAll: head/tail null, count 0), parent sentinel; tag = ms_boneInfos[i].boneTag untuk beberapa i. Banding node penuh + return 1 + keyframe tak berubah. Tag tak dikenal dikecualikan (OOB, lihat quirk). |
| InitLimits | m_boneTag valid (termasuk tag 5 bila ada di tabel), limit prefill; banding min/max = poseRots ∓ limits dari tabel shared. |
| AddChild | Parent+2 child, childList kosong lalu berisi; banding ternormalisasi (parent pointer → offset, urutan list → index child). Buffer bersama di-reset antar sisi agar pointer identik. |
| GetIdFromBoneTag | Semua 32 tag dari tabel → index-nya; nilai absen (mis. -1, 0x7FFF, tag+1000 yang tak ada) → -1. |
| CalcWldMat | Rantai sintetis root→anak→cucu (childList di-link manual: head/tail/count + prev/next), quat unit acak + trans per node, parentMat identitas/rotasi+translasi. Banding wldMat ketiga node. Edge: quat nol (lane inf/NaN, NearF), quat tak-unit. Butuh setupRwEngine. |
| BlendKeyframe | blend ∈ {-1, 0, NaN, 0.25, 0.5, 0.999, 1, 2}; keyframe q awal ≠ m_keyFrameQuat. blend≥1: q tertimpa, t tak disentuh; blend≤0/NaN: tak berubah; tengah: slerp (toleransi near-miss). Butuh setupRwEngine. |

### BoneNodeManager_c (10)
Buffer 0x6018 statis per sisi; pointer dinormalisasi ke index node
`(ptr - base) / 0xC0`.

| Fungsi | Rancangan |
|---|---|
| C1, C2 | Buffer nol → banding penuh (128 node + pool); prefill → slice pool + base/childList node pertama & terakhir. |
| D1, D2 | Sesudah Init (pool terisi) → dtor tak mengubah apa pun (link/count utuh). |
| Init | Return 1; count 128; urutan pool 127..0 (telusuri, normalisasi); head 127 tail 0. Double-Init: count 256, head 127 — tanpa menelusuri. |
| Exit | Sesudah Init → count 0 head/tail null; node tak di-reset. Exit saat kosong: no-op. |
| Reset | Sesudah ambil 5 node + Exit/double-Init → kembali 128 urutan 127..0. |
| GetBoneNode | 128× ambil → 127..0; ke-129 → nullptr. |
| ReturnBoneNode | Ambil 3, kembalikan tengah → ambil lagi dapat yang sama (LIFO); count naik. |
| GetNumBoneNodesLeft | 0/128/sebagian; sesudah double-Init 256. |

### IKChain_c (19)
Chain buffer 0x78 + array `ppBoneNodes` menunjuk node sintetis
0xC0 (tag, limit, speed, wldMat di-seed); array sama dipakai dua
sisi (read-only kecuali node yang dimutasi dibuat per sisi).

| Fungsi | Rancangan |
|---|---|
| C1, C2, D1, D2 | Seperti BoneNode: nol→penuh, prefill→slice base saja. |
| SetBlend, SetOffsetBoneTag, SetOffsetPos, GetPriority, UpdateOffset, UpdateTarget | Field write/read; nilai edge (NaN blend, priority -128/127 sebagai int8, updateTarget 0/1/255). Banding chain penuh. |
| GetBoneNodeFromTag | 4 node tag berbeda: ketemu pertama (duplikat tag → yang pertama), tak ketemu → nullptr, numBoneNodes=0 → nullptr. Return dinormalisasi ke index. |
| ClampLimits | Tag ada (current 0/1, kombinasi x/y/z) → no-op; tag hilang → tetap no-op (quirk null-this ke ret polos). Banding node+chain tak berubah. |
| GetLimits, SetLimits | Tag ada, axis -1..3 (axis lain no-op, out sentinel utuh). |
| GetBoneSpeed, SetBoneSpeed | Tag ada; speed edge NaN/inf. |
| UpdateEntity | nullptr; dummy entity type-1 + RefGuard (RegisterReference early-return); ganti entity→nullptr. Banding pEntity. |
| IsAtTarget | Effector wldMat.pos + targetPos + blend {0.98, 0.99, 1}: dist tepat di batas (length == dist → 1 bila blend>0.98), outDist nullptr & non-null. setupRwEngine. |
| IsFacingTarget | EffectorVec + wldMat rotasi (identitas, rotasi 90°), target searah/tegak lurus/berlawanan (dot batas 0.95), blend batas 0.98. EffectorVec nol: 1 kasus (normalize nol deterministik di RW, catat hasil). setupRwEngine. |

### IKChainManager_c (15)
Manager buffer 0xF30 per sisi. Ped palsu: buffer ≥0x700,
`m_pPedIntelligence` di +0x538 → buffer intelligence, task manager
di intelligence+8, `m_tasksSecondary[5]` di manager+0x28+5*8;
IK-manager task buffer 0x38 slot di +0x10[4]; IK-chain task buffer
0x70 (m_pIKChain +0x18, m_pEntity +0x38, m_offsetPos +0x44,
m_time +0x10, m_isBlendingOut +0x68, m_endTime +0x5C).
BlendOut membaca `CTimer::m_snTimeInMilliseconds` per-side —
seed identik lewat pair pointer sebelum tiap sisi.

| Fungsi | Rancangan |
|---|---|
| C1, C2, D1, D2 | Nol→penuh; prefill→slice list/pool + base chain pertama/terakhir. |
| Init | Return 1; pool 32 urutan 31..0 (prepend), list kosong. |
| Exit, Reset | List aktif berisi 2 chain sintetis numBoneNodes=0/ppBoneNodes=nullptr (Exit chain = delete[] nullptr, tanpa menyentuh g_boneNodeMan) + pool sebagian: Exit → kedua list kosong; Reset → pool kembali 32. |
| RemoveIKChain | Chain di head/tengah/ekor list aktif (numNodes=0) → unlink + masuk pool head; banding urutan kedua list ternormalisasi. |
| IsLooking, IsArmPointing | Manager null → 0; manager ada slot kosong → 0; slot terisi task palsu → 1. Arm 0/1 (slot arm+1). |
| AbortLookAt, AbortPointArm | Manager ada, slot kosong → no-op; slot terisi (m_time -1 dan ≥0, m_isBlendingOut 0/1) → BlendOut: m_isBlendingOut=1, m_endTime=seed+blendTime, m_time -1→0. Jalur manager-null crash dikecualikan. |
| GetLookAtEntity, GetLookAtOffset | Manager/task null → nullptr / CVector(0,0,0); task terisi → m_pEntity / m_offsetPos apa adanya. |
| IsFacingTarget(ped,slot) | Manager/task null → 0; task dengan m_pIKChain menunjuk chain sintetis (kasus IsFacingTarget IKChain) → hasil chain. Slot 0/1/2. Chain null di task = quirk null-this → crash, dikecualikan. |

## parsial (11) — resep + penghalang

Penghalang bersama terbesar: **clump→skin→hierarchy palsu**.
Rantai panggilan `GetAnimHierarchyFromSkinClump` (Handy.cpp,
reversed): `RpClumpForAllAtomics` menelusuri circular RwLLLink di
clump+0x10, node→atomic = node-0x60 (inClumpLink), callback
`RpSkinAtomicGetHAnimHierarchy` (RpSkin.cpp, reversed) membaca
slot di atomic+`_rpSkinGlobals.atomicOffset`. Resep fabrikasi
(BELUM TERBUKTI, belum ada adapter yang membuktikannya):
clump buffer 0x60 dengan atomicList melingkar berisi 1 node;
atomic buffer oversized (≥0xC0); seed `_rpSkinGlobals.atomicOffset`
kedua sisi ke offset tetap mis. 0xA8 (global itu didefinisikan di
RpSkin.cpp reversed → per-side, bisa di-pair; nilai aslinya 0
karena plugin tak pernah di-attach di proses test) dan taruh
pointer hierarchy palsu di atomic+0xA8; hierarchy buffer 0x40
(numNodes +0x04, pMatrixArray +0x08 → array RwMatrixTag,
pNodeInfo +0x18 → array {nodeID,nodeIndex,flags} stride 0x10 —
stride pNodeInfo perlu dikonfirmasi dari RpAnimBlend.h sebelum
integrasi). Sekali resep ini terbukti, 5 fungsi IKChain parsial +
AddIKChain + sebagian Update manager terbuka sekaligus.

| Fungsi | Yang bisa sekarang | Penghalang jalur utama |
|---|---|---|
| IKChain_c::Init | Early-return 1-2: frameData[0].Flags & 0xA0 != 0x80, bHasBeenRendered (ped+0x58F bit5) mati — cukup ped palsu + ClumpOffset di-seed (shared, reseed antar sisi) + clumpData palsu (frameData di +0x20); m_pPed tetap tersimpan. | Sukses penuh: hierarchy palsu (index effector, keyTrans≠0) + RegisterReference dummy/RefGuard + SetupBones + pool shared. |
| IKChain_c::SetupBones | — | Hierarchy palsu + frameData array per index + rantai parent nyata dari ms_boneInfos (pilih effector yang parent-chain-nya 2-3 langkah berakhir di pivot; baca tabel saat runtime, buktikan terminasi di adapter sebelum memanggil — kalau tidak, hang) + node diambil dari pool shared g_boneNodeMan (reseed: nol+ctor+Init manager global sebelum tiap sisi, snapshot index node yang terambil) + alokasi `new BoneNode_c*[n]` (bandingkan isi ternormalisasi, bocorkan saja, fork-per-case). |
| IKChain_c::Exit | numNodes=0/pp=nullptr (sudah dipakai di kasus manager). | Loop pengembalian node ke pool shared + `delete[]` array: array harus dialokasi operator new[] sisi yang sama (pair `_Znam` per sisi) agar pasangan allocator orig/rev jujur; pool global di-reseed+snapshot antar sisi. |
| IKChain_c::Update | — | Hierarchy palsu (pivot index + matrix array) lalu CalcWldMat rantai + MoveBonesToTarget + BlendKeyframe; numNodes≥1 wajib. |
| IKChain_c::MoveBonesToTarget | Jalur tanpa entity dan entity-berframe offsetBoneTag=-1: chain sintetis 2-3 node (parent link, wldMat pos segaris, keyFrameQuat, limit lebar & sempit untuk memicu Limit, speed per node, pivotMat), updateTarget 0/1, target di depan/samping/belakang effector, dot≥0.997 (skip), dirEffector/dirTarget ~0 (skip 1e-5). Ini sebenarnya dekat ke langsung. | Jalur offsetBoneTag!=-1 → `CPed::GetBonePosition` pada entity (clump/hierarchy/anim dalam) dikecualikan; TestMatrix(null) dihindari. Integrator: nilai apakah cakupan tanpa-GetBonePosition cukup untuk verified. |
| IKChainManager_c::Update | List kosong / semua slot tak cocok: scan code shared maju 4× (seed+snapshot; hindari wrap 0xFFFF→ClearScanCodes yang menelusuri sektor dunia). | Chain aktif: ped UpdateRpHAnim (clump/anim) + IKChain::Update (hierarchy palsu). |
| IKChainManager_c::AddIKChain | Pool kosong → nullptr; Init gagal dini (Flags ped) → chain kembali ke pool, return nullptr. | Sukses = IKChain::Init penuh (hierarchy palsu). |
| IKChainManager_c::CanAccept | m_pRwObject null → 0; ped mati (m_nPedState, offset perlu konfirmasi Ped.h) → 0. | GetIsOnScreen: modelInfo→colModel radius + frustum TheCamera (shared, seed pos + PlayerWeaponMode +0x80C) — fabrikasi kamera/model multi-lapis belum terbukti; jalur dist kamera sesudahnya mudah. |
| IKChainManager_c::CanAcceptLookAt | Reject dini sama seperti CanAccept; flag bDontAcceptIKLookAts (ped+0x58E bit6) dengan manager/task palsu → BlendOut(250) + return 0; CPedIK flag bit4 (ped+0x698) → 0. | Lolos penuh butuh GetIsOnScreen + daftar asosiasi anim clump kosong (HeadLink via ClumpOffset, seedable) untuk cek anim 0x12B..0x12E. |
| IKChainManager_c::LookAt | force=1 + task lama: prioritas lama lebih tinggi (byte task+0x6D) → return; keepHeadStill mismatch (byte +0x6C) → BlendOut(250); update info ke task lama dengan chain sintetis + dummy entity/RefGuard. force=0 + ped tanpa clump → CanAcceptLookAt reject dini. | Buat task baru: CTask::operator new (pool task) + ctor LookAt + AddIKChainTask; EnsureIKManager membuat manager task bila belum ada (operator new 0x38 + SetTaskSecondary yang delete task lama). Alokasi per-side dari pool bersama belum ada polanya. |
| IKChainManager_c::PointArm | Ped tanpa clump → CanAcceptDist reject dini; task arm lama ada tapi tetap terhalang gerbang CanAccept di kepala. | Gerbang CanAccept penuh (GetIsOnScreen) + buat/update task arm. |

## Risiko crash/hang (ringkas)

- Hang: childList/pool cycle yang ditelusuri adapter (double-Init,
  link manual salah), SetupBones rantai parent tak berakhir di
  pivot, RpClumpForAllAtomics list tak melingkar benar.
  Fork-per-case + timeout loader (25 dtk) mencatatnya sebagai
  timeout kasus itu saja.
- Crash yang disengaja dikecualikan (bukan bukti): tag hilang di
  Get/SetLimits/Speed IKChain, ReturnBoneNode(nullptr),
  Abort* tanpa manager, IsFacingTarget manager dengan chain null,
  Update 0 node, Init tag tak dikenal (OOB ms_boneInfos[-1]).
- Crash tak sengaja yang paling mungkin saat integrasi: lupa
  setupRwEngine (RwV3d/RwMatrix/RtQuat), `_rpSkinGlobals.
  atomicOffset` tak di-seed (slot hierarchy terbaca dari
  atomic+0), ClumpOffset shared tertinggal nilai kasus lain
  (reseed + pulihkan), TheCamera/scan-code shared tak di-snapshot.
- Near-miss float: slerp BlendKeyframe dan rantai
  MoveBonesToTarget (acos hanya umpan perkalian mati, tapi
  RtQuatRotate/Limit/CalcWldMat berantai) — andalkan toleransi
  framework, laporkan nearMisses apa adanya.

## Catatan integrasi

- Draft .cpp mengasumsikan dipindah ke `device-test/native/tests/`
  (`#include "../framework.h"`), nama kasus grup `ik_bone`.
  Mangled name disalin verbatim dari ledger; hanya simbol yang
  dipanggil dua sisi yang didaftarkan di DT_TEST.
- `ms_boneInfos` sengaja tidak di-pair (shared, rev nullptr);
  adapter membacanya lewat origFn dan mencatatnya sebagai input
  bersama, bukan fungsi yang diuji.
- Urutan kerja yang disarankan: 54 langsung dulu (draft siap),
  lalu buktikan resep hierarchy palsu dalam satu kasus percobaan
  (SetupBones) sebelum mengklaim 5+ fungsi parsial berikutnya.
