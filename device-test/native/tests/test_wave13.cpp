// Batch59 ped frontier (HEAD 65497dc): batch58
// ped_wave13 487 pass / 6 fail / 0 crash (493 case);
// verified 15610/18265. The 6 fails are the ctor
// C1/C2 pairs (16, 17, 21, 22, 52, 53), all with
// firstFail [self][head@1456] diff @8 orig=00
// rev=6f, failures 62, nearMisses 13. Root
// TERAMATI by disasm: head@1456 = m_aPedFrames[3]
// (0x598 + 3*8 = 0x5B0). SetModelIndex ->
// RpAnimBlendClumpFillFrameArray (orig 0x46A6F0)
// stores frames[RpHAnimIDGetIndex(hier,
// ConvertPedNode2BoneTag(i))] for i 1..18 with the
// index unchecked (sxtw, frames + index<<5 at
// 0x46A75C..64); RpHAnimIDGetIndex (0x255BE8)
// returns -1 when no pNodeInfo nodeID matches, and
// the tag table (0x469AD0, table 0x746500) is
// {3,5,32,22,34,24,41,51,43,53,52,42,33,23,31,21,
// 4,8}. The mode-8/14 fixture hierarchy ids are
// 0..18 and skin numBones is 8, so 14 of the 18
// entries land on frames[-1] (the heap chunk header
// before the MallocAlign frame array, whose bytes
// differ between the orig/rev allocators: @+8
// orig=00 rev=6f) and node 18 on frames[8], one
// past the 8-bone array. INFERENSI: 14+1 head
// diffs x 4 iters account for ~60 of the 62
// failures. No source bug: orig and rev share the
// unchecked quirk; the fixture hierarchy/skin shape
// is not a real ped clump. Mode 16 (variant _e,
// superset of mode 15, ctor cases only; passing _d
// cases stay put) seeds a real ped shape: hierarchy
// nodeIDs {0} + the 18 bone tags (node i resolves
// to index i), skin numBones 19 so the frame array
// holds all 19, and 19 identity skin-to-bone
// matrices at objBuf+0x11800 (the old aux+0x1B00
// array held only 8; SkinGetBonePositionsToTable
// 0x6F58AC loops i < RpSkinGetNumBones reading
// matrices[i] and pNodeInfo[i].flags, which stay 0,
// so bone positions come out zero on both sides).
// numUsedBones stays 8 (no ctor-path consumer
// expands it). Mode 16 also normalises the head
// +0x18 lane by its full 8 bytes (the 0x1C head
// truncates it; clumpData extracted-velocity points
// at &self.m_extractedVelocity on both sides, a
// scalar boneTag there is not ptrLike and still
// compares raw). Old _d ctor cases retired (veto);
// cases.inc regen by integrator. No verified
// claim; BELUM TERBUKTI until integrator rebuild +
// device A/B.
//
// Batch58 ped frontier (HEAD 6a89b52): batch57
// ped_wave13 482 pass / 11 crash / 0 timeout (493
// case); verified 15566/18265. Mode 15 (_d) is a
// superset of mode 14 for the 11 remaining _c
// crashes (16, 17, 21, 22, 52, 53, 271, 272, 301,
// 312, 325); passing _b cases, _w344 mode 11 and
// passing _u mode 10 stay put. Roots TERAMATI by
// local qemu-aarch64 manual-loader reproduction of
// the exact DT_TEST cases against the batch57
// build libs (control _w344 passes there; crash
// PCs/stacks resolved per side), iterated until
// 9/11 pass there and ProcessControl x2 complete
// with only the aux diff explained by (3):
// (1) ctor x6: RwMatrixMultiply branches through
// *(engine + matrixModule.globalsOffset + 0x10);
// only vectorModule's offset (orig+0x89A970) was
// seeded mode 10, the matrix one (orig+0x89A870)
// stayed 0, so multFn read eng+0x10 = 0, blr 0.
// Mode 15 seeds matrixModule offset 0x340 with a
// real matrix-multiply fake at eng+0x350. Cop
// ctor downstream: weapon types 28/31 had
// modelId 0 (mode 14 seeded only 0/3/22), so
// AddWeaponModel(0) aliased the fixture ped clump
// as the weapon clump and RemoveWeaponModel
// RemoveRef'd a pattern lane; mode 15 sets every
// aWeaponInfo model/model2 -1. Frame visibility
// slot (+0xF0) now holds the model fixture and
// the frame dirty link (+0x10/+0x18) is
// self-linked (GetClumpModelInfo / frame destroy).
// (2) ProcessControl x2: PlayFootSteps derefs
// GetFirstAssociation(clump)+0x44 unchecked;
// IsInitialized needs clumpData+0x10 numBones
// (fixture 0), so mode 15 sets 19. ManageTasks
// then called recording-task vtable slot 9 as
// ProcessPed; the shared fake slot is
// fakeSetSubTask, which wrote the ped into the
// subtask lane. Mode 15 plants a task vtable
// copy with slot 9 = fakeGeneric (returns false).
// (3) Real source bug (Ped.cpp SetMoveAnim):
// orig 0x596CD4 compares (pedState & ~1) with
// 0x36 = PED_DIE; rev compared PED_DEAD (55),
// unreachable after masking bit 0, so with
// pedState 55 orig returns early and rev changed
// association m_fBlendDelta (aux diff @4790).
// Fixed to PED_DIE. Qemu still shows the diff
// because libdtrev there is the batch57 build;
// BELUM TERBUKTI until integrator rebuild + A/B.
// (4) PreInstanceClump: RpClumpDestroy frees
// atomic repEntry (+0x28), which the old fixture
// left as atomic+0x20; mode 15 sets repEntry
// null, lFrame self-linked, sync identity, for
// the fixture and cutscene fat/ripped atomics.
// (5) ConstructTextures: registered/loaded list
// data (aux+0x12C0/0x1240) and "player" string
// (aux+0x12E0) alias the mode-10 association
// fixture (aux+0x1280) and are memset away in
// enrich, so GetDatabase/Register/GetTexture
// scanned a null db. Mode 15 moves list data +
// name to objBuf tail (0x11400/0x11440/0x11480).
// (6) RebuildCutscenePlayer: CdStream state was
// null (gpReadInfo orig+0x8EAA18, queue,
// gNumChannels, cdSemaphore); mode 15 seeds 2
// channels + queue + semaphores/mutexes via each
// side's OS layer, and GOT-patches
// OS_SemaphorePost (both plain and rev_ PLT
// names) so posting cdSemaphore completes the
// channels instantly instead of CdStreamSync
// blocking with no worker thread. Downstream:
// txd pool seed wrote pool fields into the
// ms_pTxdPool pointer slot (pool aliased the
// TxdDef); mode 15 seeds a real pool object
// (objBuf+0x11680, storage aux+0x11A0, flags
// objBuf+0x11600). textureModule globalsOffset
// (orig+0x89A760) seeded 0x380 with
// RwTextureGlobals at eng+0x380 (unseeded, dict
// create clobbered eng+0). gCdImageNames seeded
// "texdb\\player.img" (ConvertBufferToObject
// strchr(name,'\\')+1 unchecked). Orig
// RequestGeometry leaves posn/size uninitialised
// on a FindItem miss (disasm 0x541B50; rev zeroes
// them), so the empty PLAYER.IMG directory made
// RequestFile take stack residue as cdPosn/
// cdSize; mode 15 writes real directory entries
// for torso/head/hands/legs/feet.dff (posn 0,
// size 1), shares the streaming buffer with
// channel 1, and seeds chunk headers (clump
// 0x10 + struct 1 with bad version) so
// RpClumpStreamRead returns null and
// ConvertBufferToObject takes its clean fail
// path. Engine uppercase dispatch eng+0x230
// seeded (orig single-deref, rev double-deref
// via eng[0] table objBuf+0x8000+0x230).
// gPlayerImageDir/directoryBuffer orig TU
// statics (0xC3EC50/0xC3F170) seeded/snapshotted
// directly mode 15 (po aliased rev storage).
// Freelist ring enlarged 256 -> 1024 blocks.
// cases.inc regen by integrator. No verified
// claim; qemu is local evidence only.
//
// Batch57 ped frontier (HEAD 6863ee5): batch56
// ped_wave13 482 pass / 9 crash / 2 timeout (493
// case); verified 15546/18265. Mode 14 (_c) is a
// superset of mode 13 for the 11 remaining _b
// non-pass cases (16, 17, 21, 22, 52, 53, 271, 272,
// 301, 312, 325); passing _b cases, _w344 mode 11
// and passing _u mode 10 stay put. Claims:
// TERAMATI: batch56 result above, and the mode-13
// recording task was seeded with a self subtask
// (subBuf+0x10 = subBuf) while CTaskManager::
// GetSimplestTask walks GetSubTask until null, so
// ProcessControl paths reaching GetSimplestActive-
// Task/ManageTasks cannot terminate. Mode 14 makes
// the simple recording task terminal (subtask and
// parent null); ManageTasks then deletes the fake
// task through its recording D0 (no free) and clears
// the slot. INFERENSI: ctor downstream still had
// unseeded/stale lanes -- CCheat::m_aCheatsActive
// (ctor cheat branch), aWeaponInfo model lanes 0
// (GiveWeapon/AddWeaponModel model 0 instead of
// -1), streaming entries for the small/cop models,
// and model-info speech/stats lanes. Mode 14 zeroes
// cheats (seed 88), seeds weapon entries 0/3/22
// with model/model2 -1 and slots 0/1/2, marks
// models 0,1,2,283..287 loaded, and writes explicit
// model/skin/hierarchy lanes (audio type/voices,
// stats, skin numBones at +0x00 not +0x30,
// keyframe sizes). INFERENSI RW: PreInstanceClump
// streamed into aux+0x2000 with size 4096, aliasing
// palette/verts and the aux fixture tail; mode 14
// uses a dedicated 128 KiB static streaming buffer
// (same address both sides) and size 0x20. The
// HAnim frame plugin offset and visibility atomic/
// frame offsets were unseeded (-1/0), so frame/
// atomic plugin writes landed on object headers;
// mode 14 seeds RpHAnimAtomicGlobals offset 0xE0
// (seed 89) and visibility offsets 0xB0/0xF0
// (seed 90), plus explicit geometry/material-list/
// mesh/skin/dict/texture-DB lanes for the stream,
// cutscene force-construct and ConstructTextures
// paths. Exact plugin offsets are fixture choices,
// BELUM TERBUKTI as binary values. No source ped
// bug is proven, so no source change. cases.inc
// regen by integrator. No verified claim.
//
// Batch56 ped frontier (HEAD 312c448): batch55
// ped_wave13 473 pass / 20 crash / 0 timeout (493
// case); mode 12 moved nothing. Mode 13 (_b) is a
// superset of mode 12 for the 20 remaining _a
// crashes; _w344 stays mode 11 and passing _u cases
// stay mode 10. Roots INFERENSI kuat from rev source
// + fixture, BELUM TERBUKTI on device (no verified
// claim): (1) gMatrixList was never seeded (BSS
// zero, InitMatrixArray never runs in the harness):
// ctor CPhysical::AllocateStaticMatrix -> AddOrSteal
// derefs the empty free/list1 sentinels, and dtor
// CPlaceable::~CPlaceable unlinks fixture matBuf
// whose m_pPrev/m_pNext lanes (+0x58/+0x60) are
// zero. Mode 13 seeds gMatrixList Init-shaped
// (sentinels, 8 free store links in objBuf tail,
// matBuf linked into list2 so the dtor unlink is
// valid). (2) Cop ctor iter 0 (COPTYPE_NORMAL):
// GetDefaultCopModel returns -1 when no cop model
// is loaded, then SetModelIndex((uint32)-1) reads
// ms_modelInfoPtrs[4294967295]; mode 13 marks
// streaming entry 283 loaded. (3) Frame fixture
// lanes were shifted: RwFrameLayout (DWARF) is
// objectList +0xA0, child +0xB0, next +0xB8, root
// +0xC0, node-name plugin after the 0xC8 struct;
// fixture seeded object list +0x90, root +0xB0 and
// name +0xB0, so CloneAtomic SetFrame derefed the
// zero head+0xA8 and clump-destroy recursed into
// the "test" bytes as a child frame. Mode 13 seeds
// the real lanes, name at +0xC8 (plugin offset
// 0xC8), clump light/camera lists empty for the
// dtor/PreInstance destroy, and the clump
// visibility plugin offset (0x58; alpha lane
// +0x5C) so ProcessControl alpha does not read
// clump+3. (4) ProcessControl: ped type cop/medic,
// standing+looking, zero move/extracted velocity,
// move state still, no ground physical/player data
// (idle SkipPhysics path, buoyancy early return),
// event scanner not due, recording task simple
// with a self subtask so ManageTasks does not
// delete subBuf (not a task-pool slot). Rebuild/
// clothes, CloneAtomic, PreInstanceClump and
// ConstructTextures downstream (stream write/
// destroy/read, plugin registry, texture DB/raster
// lanes) remain discriminator BELUM TERBUKTI beyond
// these shared roots. cases.inc regen by
// integrator. No verified claim.
//
// Batch55 ped frontier (HEAD 1c126f6): batch54 ped_wave13
// 473 pass / 20 crash / 0 timeout (493 case); mode 11
// gained SetRenderStates. Mode 12 (_a) is a superset of
// mode 11 for the 20 remaining _w crashes; _w344 stays
// mode 11 and passing _u cases stay mode 10. Roots are
// INFERENSI kuat from rev source + fixture, BELUM
// TERBUKTI on device (no verified claim):
// (1) Rebuild/ctor SetModelIndex -> UpdateRpHAnim ->
// RpHAnimHierarchyUpdateMatrices calls currentAnim+0x60;
// fixture lane aux+0x1FE0 was zero. Mode 12 seeds a fake
// identity keyframe-apply callback and moves hierarchy
// matrices to objBuf+0x10000 (19 nodes no longer overrun
// aux currentAnim/fdata). (2) Ctor weapon-audio initialise
// can reach AEAudioHardware::LoadSoundBank with rev
// m_pBankLoader null (neutered global ctor); mode 12 seeds
// AEAudioHardware+1 effects-loading-disabled. (3)
// ProcessControl: CAEPedAudioEntity::Service derefs
// m_pParentPed at ped+0x240, fixture zero; mode 12 seeds
// audio parent lanes +0x240/+0x348/+0x530 and shirt-flap
// volume -100. (4) Dtor: TaskManager::Flush deletes the
// recording task lane copied into intelligence pool slot;
// subBuf is not a task-pool slot. Mode 12 nulls task lanes
// only in the dtor intelligence copy. CloneAtomic,
// PreInstanceClump, RebuildCutscenePlayer and
// ConstructTextures downstream (plugin registry/module
// globals, stream write/destroy/read, skin/hierarchy/
// geometry/texture creates) remain discriminator BELUM
// TERBUKTI beyond these shared roots. cases.inc regen by
// integrator. No verified claim.
//
// Batch54 ped frontier (HEAD 65cd788): batch53 ped_wave13
// 472 pass / 20 crash / 1 timeout (493 case); mode 10
// gained IK x4, BlendGeometry x2,
// ConstructGeometryAndSkinArrays, RequestGeometry.
// Roots TERAMATI (jsonl + source + local-lib disasm;
// local lib sha256 ab39a4ce..., not locked target):
// (1) RebuildPlayer cluster + ped ctor/SetModelIndex:
// CreateRwObject -> CStreaming::AddEntity reads
// ms_rwObjectInstances (never seeded, BSS zero):
// GetFirstFreeLink returns null (m_firstFreeLink.
// m_pNext 0 != &m_lastFreeLink), the evict loop then
// derefs m_lastLink.m_pPrev == null. Mode 11 (_w)
// seeds the Init2 shape (sentinels + 8 free store
// links in objBuf tail), pCurrentRenderLink null
// (orig TU static base+0x972E98, rev _ZL18...),
// ms_listMovingEntityPtrs null and the repeat-sector
// ped-list heads around the fixture position zeroed
// (stale heap nodes from earlier cases/iters), and
// ms_numAnimBlocks 0 (RequestMotionGroupAnims then
// SetModelIsDeletable(25574); that streaming entry
// is Init-seeded too). Dress/SetModelIndex/AddAnim-
// ation downstream stay discriminator BELUM TERBUKTI
// beyond the AddEntity root. (2) ConstructTextures
// (+ cutscene materials): dict arg clump+0x300 had a
// zero texturesInDict list head at +0x10;
// RwTexDictionaryAddTexture derefs [dict+0x10]+8
// (disasm 0x274120). Mode 11 seeds the empty
// self-linked list for those two cases only.
// (3) RebuildCutscenePlayer timeout + CloneAtomic:
// fakeFreeListAlloc returned ONE static block for
// every allocation, so frame/atomic/clump/texture
// creates in CreateSkinnedClump all aliased one
// address (RwFrameAddChild self-loop shape). Mode
// 11 uses a 256-block ring of distinct 0x400 blocks,
// counter reset per side/iter so both sides see the
// same addresses in the same order; modes <=10 keep
// the single block. Stream write/destroy/read
// (PreInstanceClump), plugin-registry copy
// (CloneAtomic), ctor/dtor/ProcessControl downstream
// (audio, intelligence, physics, clump destroy) stay
// discriminator BELUM TERBUKTI. (4) SetRenderStates
// was a real rev bug, fixed in source/game/Peds/
// PedDebugVisualiser.cpp: CRGBA is passed by
// invisible reference (orig SetRenderStates passes
// sp+8/sp, SetColor/SetDropColor read [x0], disasm
// 0x5A5C98/0x6CF0F0), rev declared uint32 by value
// and passed the colour word as a pointer.
// Veto retirement: 21 non-pass _u -> _w mode 11, the
// 8 passing _u stay mode 10, total stays 493.
// cases.inc regen by integrator. No verified claim.
//
// Batch53 ped frontier (HEAD 5dafaf5): batch52 ped_wave13
// 464 pass / 28 crash / 1 timeout (493 case); mode 9
// gained the 10 loader/CreateSkinnedClump cases. Roots
// TERAMATI (jsonl + source + local-lib disasm; local lib
// not locked target): (1) RebuildPlayer cluster
// (SetFat/Muscle/TryClothes/RebuildPlayer): the clump
// association list was empty, and
// RpAnimBlendClumpExtractAssociations has no empty
// check (returns -8, writes through it); SetFat/Muscle
// also set the stat before RefreshFatAndMuscle, so desc
// fat/strength differed from the zeroed oldDesc and
// CreateSkinnedClump took the full construct path, and
// CStats::StatTypesFloat was never seeded (stale stats
// from earlier cases). Mode 10 (_u) seeds one
// association, zeroes StatTypesFloat/TotalNumStat-
// Messages/bShowUpdateStats, and seeds oldDesc
// fat/strength with the SetFat/SetMuscle argument.
// (2) IK + BlendGeometry: RwV3dNormalize (via
// RtQuatRotate) reads sqrt/invSqrt tables through
// RwEngineInstance+vectorModule.globalsOffset; the
// fake engine word at +0 was 1 (render-state gate), so
// sqrtTable derefed address 1. Mode 10 points
// globalsOffset at eng+0x300 with zeroed 1024-entry
// tables and real mult point/vector fns, eng+0 = table
// pointer (gate still nonzero). Hierarchy pMatrixArray
// (+0x08) was also null (mode 5/9 seeded only the
// unaligned lane +0x10); mode 10 seeds both.
// (3) ConstructTextures: mode 9 seeded registered but
// GetDatabase searches loaded, so it returned null and
// GetTexture derefed the null db. Mode 10 seeds loaded
// with the same fake "player" DB, now with entries
// (name/hash via orig HashString + clothesIDs lookup,
// instance = fixture texture, numHashes 1) for the
// torso/legs/face/feet names ConstructTextures asks
// for, and passes the fixture dict (clump+0x300).
// (4) RequestGeometry / RebuildCutscenePlayer timeout:
// streaming list heads (ms_pStartRequestedList etc),
// ms_pArrayBase, channels were unseeded; RequestModel
// AddToList derefed the null head, LoadAllRequested-
// Models walked stale channel/list state. Mode 10
// seeds Init2-shaped sentinels/channels per side/iter.
// Cutscene force-construct also needs normal/fat/ripped
// atomics (single "test" atomic -> GetAtomicWithName
// null) and hierarchy currentAnim; both seeded for
// that case only. Downstream RpSkinCreate/hierarchy
// create/stream write stay discriminator BELUM
// TERBUKTI. (5) PreInstanceClump: FlushChannels derefs
// renderQueue (null, unseeded) before the camera;
// mode 10 seeds a multiThread queue with empty buffer.
// Stream write/destroy/read of the fixture clump stays
// discriminator. (6) Ped ctor/SetModelIndex (also
// Dress): model fixture vtable was generic, so
// CreateInstance returned null and
// RpAnimBlendClumpInit(null) followed; assoc group 0
// had no association array (CopyAnimation(3) derefed
// null hierarchy). Mode 10: model vtable with
// CreateInstance -> fixture clump, GetAnimFileIndex
// -1, assoc groups seeded with static associations +
// zero hierarchy, hit-col lane non-null. Ctor/dtor/
// ProcessControl downstream (audio, intelligence,
// physics) and CloneAtomic plugin copy and
// SetRenderStates (font language globals zeroed; no
// root proven) stay discriminator BELUM TERBUKTI.
// Veto retirement: 29 non-pass _t -> _u mode 10, the
// 10 passing _t stay mode 9, total stays 493.
// cases.inc regen by integrator. No verified claim.
//
//// Batch52 ped frontier (HEAD ded8bd3): batch51 ped_wave13
// 454 pass / 1 fail / 38 crash (493 case); mode 8 gained
// only SitInLeaderCar + RebuildPlayerIfNeeded. Roots
// TERAMATI (jsonl + source + local-lib disasm; local lib
// sha256 ab39a4ce..., offsets match ledger, not locked
// target): (1) Mode-8 file layer was incomplete vs the
// proven hud45 pattern: no GOT patch of
// AAssetManager_open (NvFOpen 0x31BD10 derefs the null
// s_manager on every fopen miss), no AND_FileInitialize
// (fileMutex), StorageRootBuffer zeroed instead of the
// sandbox, ms_dirName=sandbox instead of zero, and only
// slash file variants (first NvFOpen uses the literal
// backslash name). CreateSkinnedClump calls
// LoadCdDirectory FIRST (ClothesBuilder.cpp), so the
// desc early-return seeded in mode 8 was never reached:
// SetFat/Muscle, TryClothes, ConstructPedModel,
// RebuildPlayer/Cutscene, CreateSkinnedClump,
// LoadCdDirectory all crash in the file layer, as do
// PedType/Clothes/decision loaders. Mode 9 (_t) installs
// the full hud45 layer: GOT-patch both DSOs,
// AND_FileInitialize per side, StorageRootBuffer=
// sandbox/, BasePath="", ms_dirName/root zero, real
// files rewritten per side/iter in literal-backslash
// AND slash variants (PED.DAT/CLOTHES.DAT/PedEvent.txt/
// allowed/test empty = EOF parse; PLAYER.IMG 8-byte
// header version+count 0, ReadDirFile 0x4CA174).
// (2) Mode-8 IK matrices at aux+0x2000 clobbered the
// mode-6 verts/normals/texcoords/bone-indices/weights
// and raster pixels there. Mode 9 points the hierarchy
// matrix array back at aux+0x1B00 (8 identity matrices;
// PointGun index 4 / matrices[2] inside them, 19
// node ids kept) and re-seeds 8 verts/normals/texcoords/
// bones/weights; geometry numVertices 8 so
// ConstructGeometryAndSkinArrays' indices allocation
// (32 B) covers the 0x1C heap-head compare -- s323 fail
// was [aux][head@2512] diff @16 past the 4-byte
// allocation, heap residue, not body output.
// (3) PreInstanceClump: RwCameraBegin/EndUpdate branch
// to [camera+0x30]/[+0x38] (disasm 0x26CF50/0x26CF48);
// mode-8 camera was zeroed = br 0. Mode 9 seeds identity
// callbacks. SetRenderStates: CFont Details/RenderState/
// Sprite/PS2Sprite seeded (hud45 values) + InitPerFrame
// per side; mode 8 zeroed Details only.
// (4) Ped dtor: intelligence fixture (intelBuf) is not
// a ped-intelligence pool slot, so its operator delete
// computed a wild pool index (mode 8 fixed only the ped
// pool). Mode 9: shared intelligence-pool storage =
// objBuf+0x2000, dtor self m_pPedIntelligence points at
// slot 0 there (intelBuf contents copied). Ctor
// intelligence/task allocations land in the same pool
// storage instead of overwriting entBuf.
// (5) ConstructTextures: GetDatabase("player") returns
// null (registered list empty, disasm 0x287AF4) and
// Register(null) then db->m_numEntries derefs it. Mode 9
// registers a fake empty "player" DB (0 entries) so
// GetClothesTexture returns null cleanly; CopyTexture
// (null) downstream stays discriminator BELUM TERBUKTI,
// as do CClothes::Init/RequestGeometry streaming,
// RebuildCutscenePlayer full construct, ped ctor/
// ProcessControl downstream (CPed ctor/ProcessControl),
// CloneAtomic plugin-registry copy. No fake texture/
// streaming state invented beyond the empty DB.
// Veto retirement: 39 non-pass _s -> _t mode 9, s175/
// s314 pass kept, total stays 493. cases.inc regen by
// integrator. No verified claim; verified only rerun A/B.
//
// Batch51 ped frontier (HEAD 004e8bc): batch50 ped_wave13
// 452 pass / 1 fail / 40 crash (493 case), 41 no-pass
// symbols, veto pass+non-pass in-file = 0 (TERAMATI jsonl).
// Mode-8 variant _s replaces the 40 crash _r + fail z175
// (pensiun veto: old non-pass variants deleted, total stays
// 493). Roots/fixes (source + local-lib disasm; offsets
// match ledger, not the locked target):
// (1) File loaders (PedType Initialise/LoadPedData,
// LoadEventIndices, LoadDecisionMaker x2, CClothes
// Init/LoadClothesFile, LoadCdDirectory and every
// Rebuild/SetFat/SetMuscle/TryClothes/CreateSkinnedClump
// path through LoadCdDirectory): OpenFile on a missing
// file returns 0 and ReadLine/ReadBytes(0) derefs it
// (TERAMATI source); LoadDecisionMaker's !file guard
// still crashed, consistent with OS_FileOpen's
// AAssetManager_open(null manager) asset branch for
// relative names (disasm 0x31B7CC/0x31BBE4, INFERENSI).
// Mode 8 seeds ms_rootDirName/ms_dirName to a writable
// sandbox (hud45 candidate pattern) holding real empty
// DATA/PED.DAT, DATA/CLOTHES.DAT, TEXDB/PLAYER.IMG,
// data/decision/PedEvent.txt, data/decision/allowed/test
// so OpenFile takes the absolute-path fopen branch and
// loaders parse EOF; StorageRoot/BasePath zeroed.
// (2) ConstructPedModel derefs CTxdStore::ms_pTxdPool
// (null, never seeded) before CreateSkinnedClump
// (TERAMATI Clothes.cpp). Mode 8 seeds the pool over
// aux with pTxd = fixture dict, and seeds desc +
// gOldClothesState (orig TU static base+0xC3EBA0,
// rev _ZL16gOldClothesState) with the default
// torso/head/hands/legs/feet model keys (computed via
// orig GetUppercaseKey on the DffName globals) and
// fat/strength 0, so CreateSkinnedClump takes its
// unchanged early-return (nullptr) instead of the
// texture-DB/streaming construct path. Same for
// RebuildPlayer/SetFat/SetMuscle/TryClothes (TryClothes
// zeroes torso keys, SetModel defaults restore them).
// RebuildPlayerIfNeeded: desc fat/strength 0 = stats.
// RebuildCutscenePlayer (oldDesc null, force) and
// ConstructTextures/RequestGeometry/CClothes::Init
// streaming+texture-DB paths stay discriminator,
// BELUM TERBUKTI.
// (3) Ped dtor pool index: self (objBuf) is not in the
// ped pool (storage entBuf), so ~CPed computed a wild
// poolFlags index (TERAMATI Ped.cpp). Mode 8 points
// shared ped-pool storage at objBuf (index 0) and
// nulls vehicle/fire/cover lanes. Ctor/ProcessControl:
// aWeaponInfo + aim offsets zero-seeded (GiveWeapon /
// PointGun read slot/aim lanes from unseeded BSS);
// Cop/Emergency ProcessControl wanted-level lane zero,
// ped state dead. Downstream CPed ctor/ProcessControl
// roots BELUM TERBUKTI, _s is the discriminator.
// (4) IK PointGun: hierarchy had 8 nodes, ped frame 16
// boneTag 16 -> RpHAnimIDGetIndex -1 -> matrix[-1]
// (TERAMATI disasm 0x5B473C). Mode 8: 19 nodes/ids and
// 19 identity matrices. RotateTorso/ForArm share it.
// (5) SitInLeaderCar fail z175 [head@528] @10
// orig=40 rev=00 is inside a task-ctor pointee
// (sequence/enter/drive, outside ped slice); mode 8
// nulls leader vehicle for the early-return guard and
// labels the task diff BELUM TERBUKTI, not fixed here.
// (6) SetRenderStates: CFont::Details zero-seeded;
// PreInstanceClump: Scene.camera + streaming buffer
// seeded; BlendGeometry numVertices 1;
// ConstructTextures texture keys zeroed;
// ConstructGeometryAndSkinArrays/CloneAtomic keep
// mode-7 seeds + above, roots BELUM TERBUKTI.
// No verified claim; verified only from rerun A/B.
//
// Batch50 ped frontier (HEAD 1e15657): batch49 ped_wave13
// 390 pass / 73 fail / 47 crash (510 case), 103 no-pass
// symbols. Roots TERAMATI (jsonl + source + local-lib
// disasm; offsets match ledger, not the locked target):
// (1) ALL 120 fail/crash at mode>=4, none at mode<=3;
// 72/73 fails are exactly [aux][head@13312] diff @8
// orig=52 rev=80, 4 failures = 1/iter, incl. no-op guards
// (placer/PedGroups::Process/GetGrpDMName). head@13312 =
// aux+0x3400 vd lane 0. Mode-4 enrich did vd[3] |= 3
// ("privateFlags") on the vd[0] pointer lane (aux+0x700),
// corrupting it by +0x03000000; classify() then missed
// the fixture range and the heap-head compare read
// whatever mapped at aux+48MB ('R' vs 'P'). Batch48 it
// was unmapped and same-arena-masked (446 pass); layout
// shift in batch49 exposed it. INFERENSI on the layout
// shift, TERAMATI on the lane corruption. Fix: vd[0]
// stays the name pointer; only RecurseFrameChildrenTo-
// CloneCB (data is a frame) gets a frame header there.
// This also un-corrupts FindAtomicFromNameCB's name.
// (2) CPedTaskPair::Flush literal was STILL
// "_ZN11CPedTaskPair5FlushEv" (batch49 header claimed
// the fix, code never changed); pair-shaped self never
// seeded, q229 crash. Literal fixed to _ZN12.
// (3) CPedType::Shutdown sig6 is a real rev bug:
// orig Initialise new[] 0x288 = cookie(32)+32*0x14 and
// Shutdown frees ptr-8 (disasm 0x5C0294/0x5C077C); rev
// CAcquaintance was trivially destructible, so rev
// allocated 0x280 with no cookie and freed ptr. Fixture
// heap+8 satisfied orig, aborted rev. Fix in source:
// user-declared inline ~CAcquaintance (PedType.h), so
// rev new[]/delete[] carry the cookie like orig.
// Fixture also splits the heap: ms_apPedTypes +8 with
// cookie 32, ms_apPedStats +0 (trivial both sides,
// PedStats::Initialise 0x8BC no cookie TERAMATI).
// (4) CPedAttractor::BroadcastArrival sig6: GetType is
// pure virtual (slot 0, PedAttractor.h); the real base
// vtable aborts in __cxa_pure_virtual. Manager arrival
// on the generic-vtable fixture worked (z251, padding
// fail only). Mode 7 uses the generic vtable for the
// attractor self, and seeds the manager fixture pair
// entries=1 so SetTaskForPed replaces in place instead
// of copying a stack pair with uninitialised padding
// (z251 head diff @26 orig=89 rev=00).
// (5) CPedGroup::Process: intelligence ProcessIgnore-
// PlayerGroup derefs FindPlayerWanted(-1) at +0x1E;
// Players[0] wanted lane (+0x08) was zero. Mode 7 seeds
// it (aux+0x1000 player-data view, flags byte clear).
// (6) GetFrameNodeName node-name offset: rev storage is
// a TU static (not exported; seed61 wrote the orig
// storage on the rev side via the glob fallback), so
// rev returned null and strcasecmp crashed in
// Blend/CopyGeometry/StoreBoneArray/GetAtomicWithName.
// Mode>=6 now decodes the rev GetFrameNodeName adrp/ldr
// pair to locate its offset word and seeds 0xB0 there.
// (7) RpGeometryUnlock rebuilds the mesh when the mesh
// header is null (Lock destroys the zeroed header);
// mode 7 zeroes numTriangles so the rebuild is empty.
// Remaining crash clusters (file/texture-DB/streaming:
// CClothes Init/Load/Rebuild, TryClothes/SetFat/Muscle,
// PedType Initialise/LoadPedData, decision loaders,
// LoadCdDirectory, RequestGeometry, ConstructTextures,
// CreateSkinnedClump, ConstructPedModel; ped ctor/dtor/
// ProcessControl; IK PointGun/RotateTorso; CloneAtomic/
// PreInstanceClump; SetRenderStates) get mode-7 variant
// _r as discriminator with the seeds above plus real
// ConstructGeometryAndSkinArrays arguments; no fake
// file/DB state invented, roots there BELUM TERBUKTI.
// Veto retirement: 17 mode-4 _y cases deleted (each
// symbol keeps its stronger mode-5 _z; _z passed in
// batch48). 47 crash _q -> _r mode 7, z251 -> r251.
// 510-17 = 493 cases. cases.inc regen by integrator.
// No verified claim; verified only from rerun A/B.
//
// Batch49 ped frontier (HEAD ae536c4): batch48 ped_wave13
// 446 pass / 2 fail / 63 crash (511 case). Roots TERAMATI
// (source + local-lib disasm; local lib sha256 98726dd7...,
// symbol offsets match the ledger, not the locked target):
// (1) CPedTaskPair::Flush pair-shaped self never seeded:
// strcmp literal "_ZN12CPedTaskPair5FlushEv" (11) vs the
// real mangling _ZN12... (12), so generic self m_pTask was
// a small int and Flush delete-derefed it (disasm 0x59F848
// ldr x0,[x19,#8] / vtable slot 1). Literal fixed.
// (2) BroadcastDeparture fail [self][head@64] diff @26
// orig=60 rev=00 is pair padding +0x1A: SetTaskForPed's
// new-pair stack copy carries 7 uninitialised bytes
// (already noted in PedAttractor.cpp). Mode 6 seeds a
// second identical pair so the re-task updates in place.
// (3) CPedType::Shutdown sig6: orig disasm 0x5C077C
// sub x0,x8,#8 / b operator delete[] -- the mode-5 heap
// array was calloc'd with no new[] cookie, so delete[]
// freed ptr-8. Mode 6 allocates with the cookie slot.
// (4) IK/clothes-geometry crash: GetAnimHierarchyFrom-
// SkinClump walks the clump atomic list (head clump+0x10,
// node atomic+0x60, disasm 0x2BA020) which was empty, so
// hierarchy was null into RpHAnimIDGetIndex (ldr [x0,#4],
// 0x255BE8); Blend/CopyGeometry/StoreBoneArray likewise
// got a null atomic from GetAtomicWithName, and
// GetFrameNodeName returns null while the node-name
// plugin offset (orig .bss 0xC885C0) is 0, crashing
// strcasecmp. Mode 6 seeds the atomic list, skin/hanim
// plugin offsets (_rpSkinGlobals +4/+8, disasm
// RpSkinAtomicGetHAnimHierarchy 0x25DE8C), ClumpOffset,
// the node-name offset, frame name, geometry/skin lanes.
// (5) RwRenderStateSet dispatch: engine[0] was 0 and
// slot +0x30 empty (disasm 0x27D668), taking the _rwerror
// path; engine malloc/free slots +0x248/+0x250 held
// fakeRasterOk (returns 1 as a pointer). Mode 6 fills
// engine[0], +0x30, and real malloc/free stubs.
// (6) Shallow-path guards: CivilianPed::ProcessControl
// CharCreatedBy==3 early return; placer AddGroup fails
// with all ms_activeGroups set; PedGroups::Process with
// none active + OnAMissionFlag 0; empty group Process;
// Remove/UnloadDecisionMaker inactive slot; GetGrpDMName
// index 0 (array has 1 entry, small-int arg overran it);
// GetClothesTexture key 0; ConstructGeometryArray all
// model keys 0; scanner pool ped gets intelligence +
// scripted user-list[-1] byte zeroed (GetIndex returns
// -1 for a non-scripted effect, disasm 0x6C0C18);
// CFileMgr dir globals zeroed for the decision loaders
// (missing file then returns false cleanly).
// (7) CPopCycle::PickPedMIToStreamInForCurrentZone only
// had base/_v cases (crash); the mode-5 perc-row fix was
// never exercised for it. It gets a mode-6 case too.
// Mode-6 variant _q for the 64 crash/fail symbols,
// superseding their 65 base/_v/_z cases (0 pass in
// batch48): 511-65+64 = 510 cases. File/texture-DB/
// streaming clusters (CClothes Init/Load/Rebuild,
// TryClothes/SetFat/SetMuscle, PedType Initialise/
// LoadPedData, LoadEventIndices, LoadCdDirectory,
// CreateSkinnedClump, ConstructPedModel/Textures,
// RequestGeometry, WriteRaster, PreInstanceClump) and
// ped ctor/dtor/ProcessControl still reach unseeded
// file/DB/audio/weapon state downstream; _q is their
// discriminator, no fake state invented for them.
// cases.inc regen by integrator. No verified claim.
//
//// Batch48 ped frontier (HEAD ada8068): batch47 ped_wave13
// 390 pass / 34 fail / 184 crash / 0 timeout (608 case),
// 103 never-pass symbols (94 ledger reversed + 9 verified
// elsewhere, 8 of them the ped_w13_21 allocator group),
// veto 0 in-group. Roots TERAMATI this round:
// (1) Real reversed bug: CPedAttractor::SetTaskForPed new
// pair matchID was -1; orig disasm 0x59FC18 mov w9,-1 /
// str x9,[pair+0x10] = slot -1, matchID 0. Fixed in
// source/game/Peds/PedAttractor.cpp; explains the three
// attractor fail-diffs (aux pair+0x14 orig=00 rev=ff:
// BroadcastDeparture, manager BroadcastArrival/RegisterPed).
// (2) All 17 _y cases still fail exactly [aux] @8
// orig=a3 rev=29, 4 failures = 1/iter, everything else
// equal -- including DestroySkinArrays (delete[] only) and
// COctTree::operator new, so the diff is setup/compare, not
// body. Batch47 head-lane normalisation did not fire: the
// lane low bytes a3/29 are not 8-aligned, so ptrLike()
// rejected it before the near-lib/fixture rules. That is
// the signature of an unaligned pointer lane (rodata string
// / name pointer inside a heap head, or at aux+8), not a
// scalar the fixture seeded. expectNorm now also masks a
// lane pair when both values lie near their own library's
// function address regardless of alignment (a scalar pair
// would have to land in both lib ranges to be masked), and
// the heap-head compare gets its own tag + lane offset so
// the next rerun distinguishes head+8 from aux+8 if it
// still fails. BELUM TERBUKTI which lane/object it is.
// (3) Geometry x-variants fail return-only (HitSide orig=2
// rev=0, Route orig=2 rev=0, LOS orig=false rev=true):
// fixture is degenerate -- vec/ped pos == entity centre
// (shared matBuf), col-data sphere/box at the local origin,
// so cross products are 0 and the LOS line starts inside
// the volumes; orig LOS body matches rev source (disasm
// 0x5A9AE0), the diff is downstream CCollision::
// TestLineOfSight or the degenerate volumes. Mode 5
// offsets vec/ped from a distinct entity matrix and empties
// the col-data volumes.
// (4) CPopCycle::PickARandomGroupOfOtherPeds return
// 8657 vs 8655: PickGroup loop overruns the percent-pattern
// table (cumulative perc never reaches r within 18 entries
// at the seeded time/zone index) into adjacent globals
// whose layout differs per lib. Mode 5 seeds a proper
// 25/25/25/25 perc row at time/week/zone 0.
// (5) Crash clusters get mode-5 variant _z (superset of
// mode 4): heap SArray data for attractor/manager (dtor
// free() of fixture data, Add realloc), heap
// ms_apPedTypes/ms_apPedStats (Shutdown delete[] of
// fixture), pair-shaped Flush self (generic self had
// m_pTask = small int -> delete wild), IK frame/keyframe
// lanes + parentless frame for GetWorldMatrix, distinct
// entity matrix, engine dispatch slots filled, allocator
// ms_offsets seeded (orig BSS vs rev storage; snapshot
// excluded below mode 5), ReducePaletteSize colors arg
// raised past the ReduceBranches target. _z cases added
// for every never-pass reversed entry plus the allocator
// group split per entry (ped_w13_21 group case retired:
// 8 symbols verified from its 2026-12-18 pass, now failing
// as a group @378 task-storage; per-entry _z with seeded
// ms_offsets is the discriminator). cases.inc regen by
// integrator. No verified claim.
//
// Batch45 ped clothes/RW frontier (HEAD 3d981ae): mode-4
// variant _y for 18 clothes/RW entries (palette oct-tree 6
// + COctTree::operator new, BlendTextures x3,
// PlaceTextureOnTopOfTexture, PutOnClothes, CopyTexture,
// RemoveTexturesCB, InstanceAtomicCB, RecurseFrameChildren
// Visibility/ToCloneCB, DestroySkinArrays,
// BuildBoneIndexConversionTable). Roots TERAMATI (batch43
// jsonl + source + disasm, proposals/batch45/ped.md): the
// TU-static palette globals (_ZL8gOctTree 0xC3EC18,
// _ZL13gOctTreePool 0xC43638, _ZL9octNumber 0xC43658,
// _ZL12octReducible 0xC43660 in the original symtab) do
// not resolve by name on the original side, so the seed
// aliased the reversed storage and the original bodies ran
// on unseeded internal state (leaf=false, pool storage
// null) and crashed; seed27 also named a nonexistent
// vtable (_ZTV11COctTreeBase for _ZTV12COctTreeBase), so
// the reversed tree carried the generic vtable. Mode 4
// seeds the real original statics at dladdr base + symtab
// offset and the reversed storage with the real
// COctTreeBase vtable, installs a fake RwEngineInstance
// dispatch block (raster lock/unlock/create/destroy,
// freelist alloc/free stubs; RwRasterLock et al. dispatch
// through engine+0xF8/0x100/0x138/0x140 and crash on the
// null engine), seeds the frame object-list/render-
// callback lanes, gives DestroySkinArrays heap arguments
// (delete[] on fixture buffers crashed) and a hierarchy
// view + gBoneIndices rows for the bone table. Base/_v
// behaviour is untouched. cases.inc regen by integrator
// before rerun (18 _y cases). No verified claim.
//
// Batch43 veto retirement (HEAD 78365c3): 72 generic cases
// (base mode-1 + _v mode-2, crash/timeout in run
// 2026-12-19-58cd5be) deleted for 36 symbols whose mode-3
// _x variant passed in the same run; the _x claim is the
// sole remaining claim per symbol. See
// proposals/batch43/veto-ped-vehicle.md. cases.inc regen
// by integrator before rerun.
//
// Differential A/B wave 13: Ped remainder -- every uncovered
// Ped-subsystem symbol left after wave 12 (geometry analyser
// 39, clothes builder 28, attractor manager 27, free
// functions 24, pop cycle 18, group membership 13, ped
// groups 12, oct tree 11+5, attractor 11, ped group 10,
// clothes 9, cop ped 9, decision-maker types 9, interesting
// events 9, scanners/decision/IK/allocators/misc):
// 351 symbols in 44 cases of <=8. Triage r13: 39/44 cases
// bad (37 crash, 1 fail, 1 timeout), only 40/351 symbols
// passed any variant; bad groups split per entry +
// mode-2 variant _v (627 cases), 5 pass groups kept.
// Triage r19 (never-pass Ped 227 = 245 reversed - 18
// excluded D0/global; ped/tasks groups were filtered out
// of the r19 run, so roots below are TERAMATI from the
// fixture code + reversed bodies, BELUM TERBUKTI on
// device): mode-3 variant _x for the clusters whose
// fixture root is observed -- CPedGeometryAnalyser (20:
// ColModelOf reads ms_modelInfoPtrs[idx]+0x30, fixture
// model-info was entBuf so the lane was 0x10000, a wild
// col-model pointer), CPedAttractor/CPedAttractorManager
// (7+13: one selfKind-4 seeding served two layouts and
// corrupted both -- manager SArray dataPtrs overwritten
// by effect/entity/maxPeds lanes, attractor
// m_attractPeds.dataPtr == 8), CPedGroupMembership
// copy/From/RemoveMember/SetLeader (5: empty member
// slots reach IsPlayer(nullptr) / RegisterReference
// (nullptr), TERAMATI quirks in PedGroupMembership.cpp)
// and CEntityScanner::Clear (entities[0]/closest were
// the C2dEffect buffer, whose +0x38 "test" bytes became
// a wild CReference node). Mode 3 also fixes the mode-2
// parent-chain break being overwritten in runEntry
// (subBuf+0x08 was replanted as a self-loop after
// enrichSide nulled it; same fix in test_wave12.cpp).
// Clothes/RW/file, CPed/CPlayerPed ProcessControl/
// render/weapon, Population, IK, decision/ped-type file
// loaders and group-placer clusters have no observed
// fixture root of this shape and get no new variant.
//
// Why this group: at HEAD 0c5342e (verified 9,075/18,265)
// 9,034 ledger symbols have no DT_TEST coverage. Ped (369)
// is the remainder wave 12 explicitly left for a later wave
// and shares the ped/entity/group/pool fixture proven in
// waves 6-12; RenderWare (1,713) / Library-CRT (1,957) /
// Core-Math (729) / HUD-UI (686) / Audio (631) still have no
// coherent isolated slice with one fixture family, and
// Vehicle (538) needs its own vehicle-pool fixture first.
//
// NOT covered here (18 symbols, stay `reversed`): the 16 D0
// deleting dtors (CPed, CPlayerPed, CCivilianPed, CCopPed,
// CDummyPed and CPedAttractor + its 10 subclasses -- self is
// a fixture buffer, not a ped/attractor pool slot, so
// operator delete(this) would compute a wild pool index;
// same exclusion as waves 11-12) and the 2 duplicate
// __cxx_global_array_dtor TU statics (same mangled name,
// not addressable by name). D1/D2 dtors and all C1/C2 ctors
// ARE called.
//
// Strategy: wave 12 fixture generalised. Self is seeded
// per class kind (Entry.selfKind): ped-like (cop/civilian/
// emergency, real vtable), group, attractor/manager (SArray
// grid + effect/entity/task-pair lanes), scanner (entity/
// effect arrays, timers), membership, decision-maker types
// (0xF1C0 object, seeded decisions/event indices),
// interesting events, oct tree (leaf, nextIndex -1), loaded
// car group, decision, IK (m_pPed), scripted-task record
// data, generic small object, or none for the 168 statics/
// free functions (static-ness and float/void returns from
// the source/game/Peds headers, matched by parameter
// count). Argument kinds from the ledger demangled
// signatures; new kinds: T attractor fixture, S SArray,
// M membership, U C2dEffect*&, Y palette/big buffer,
// K RW double-pointer lane, h clothes desc, D decision/
// array, Q decision maker, f anim frame, v void* data,
// O oct-tree pool slot. The clump buffer is seeded as a
// multi-view RW object (clump/atomic/texture/raster/
// geometry with self-linked empty lists, 4x4 raster).
// Globals these bodies read are reset per side before every
// call and snapshot-compared after it: wave 12 list plus
// ped-groups/gangs/decision-types/scripted-tasks/ped-type/
// ped-stats pointers, oct-tree pool + palette tree (real
// COctTreeBase vtable per side), clothes rules/builder
// state, pop-cycle tables (percent pattern) + zone pointers,
// attractor ms_tasks/ms_displacements, interesting-events
// global, IK limb limits/axes, debug-visualiser flags;
// resolution is optional per global (missing = zero
// snapshot both sides). Generic ABI driver widened to
// 12 x-args / 12 s-lanes (widest here: MakeDecision 11
// x-args, GetTouchDistance 9 s-lanes; AAPCS64 assigns the
// classes independently, stack x-args keep order).
// Scalars small (0..2 / bool alternating), floats
// position-like, rand() reseeded per side. The 107
// render/clothes/world-scan/process/population entries are
// ordered last so a GL/world-state crash there blocks only
// their own cases. Return, recording-subtask calls, self
// (class-size window), ped, entity, intelligence, group,
// event, aux, matrix, clump, assoc groups, pool storage/
// flags/freeIndex, reference nodes and the global snapshots
// are compared with pointer lanes normalised; ctor/void
// returns are not compared (wave 11 triage).
//
// Honest scope: null-pointer branches are not exercised;
// state beyond the seeded offsets is zero, so streaming/
// world/render helpers run their empty-state gates, not
// live game state; the attractor-fixture and generic
// vtables are recording fakes (virtuals return 0 both
// sides); globals defined only in the original and not in
// the reset list are shared between sides, so a body
// mutating one can make the second side see mutated state
// -- recorded as a failure for triage, not hidden.
#include "../framework.h"

#include <cstdlib>
#include <dlfcn.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <cstdio>
#include <unistd.h>
#include <initializer_list>
#include <cstring>
#include <elf.h>

namespace {

void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}
// Android heap pointers may carry an MTE tag in the top
// byte (triage r12: GiveCPR/TreatAccident CreateTask
// m_pAccident lane differed only in the low byte and was
// never normalised -- ptrLike rejected the tagged lane,
// INFERENSI). Classify lanes by their untagged address.
uint64_t untag(uint64_t v) {
    return v & 0x00FFFFFFFFFFFFFFULL;
}
bool ptrLike(uint64_t v) {
    v = untag(v);
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}

// Recording fake subtask (vtable slots: see header).
struct Rec {
    int d0 = 0, clone = 0, type = 0, sub = 0, simple = 0;
    int stop = 0, abort = 0, ser = 0, setsub = 0;
    int createNext = 0, createFirst = 0, control = 0;
    void* d0Seq[8] = {};
    void* stopSeq[8] = {};
    int abortPrio = 0;
    bool abortPedNull = true, abortEventNull = true;
    void reset() { *this = Rec{}; }
};
Rec g_rec;

void fakeD1(void*) {}
void fakeD0(void* self) {
    if (g_rec.d0 < 8) g_rec.d0Seq[g_rec.d0] = self;
    ++g_rec.d0;
}
void* fakeClone(void* self) {
    ++g_rec.clone;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeGetSubTask(void* self) {
    ++g_rec.sub;
    return get<void*>(static_cast<unsigned char*>(self), 0x10);
}
int fakeIsSimple(void* self) {
    ++g_rec.simple;
    return get<int>(static_cast<unsigned char*>(self), 0x1C);
}
int fakeGetTaskType(void* self) {
    ++g_rec.type;
    return get<int>(static_cast<unsigned char*>(self), 0x18);
}
void fakeStopTimer(void* self, const void*) {
    if (g_rec.stop < 8) g_rec.stopSeq[g_rec.stop] = self;
    ++g_rec.stop;
}
int fakeMakeAbortable(void* self, void* ped, int prio,
                      const void* event) {
    ++g_rec.abort;
    g_rec.abortPrio = prio;
    g_rec.abortPedNull = ped == nullptr;
    g_rec.abortEventNull = event == nullptr;
    return get<int>(static_cast<unsigned char*>(self), 0x28);
}
void fakeSerialize(void*) { ++g_rec.ser; }
int fakeSetSubTask(void* self, void* sub) {
    ++g_rec.setsub;
    put<void*>(static_cast<unsigned char*>(self), 0x10, sub);
    return 1; // also ProcessPed's bool on slot 9
}
void* fakeCreateNext(void* self, void*) {
    ++g_rec.createNext;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeCreateFirst(void* self, void*) {
    ++g_rec.createFirst;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeControl(void* self, void*) {
    ++g_rec.control;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&fakeD1),           // 0 D1
    reinterpret_cast<void*>(&fakeD0),           // 1 D0
    reinterpret_cast<void*>(&fakeClone),        // 2 Clone
    reinterpret_cast<void*>(&fakeGetSubTask),   // 3 GetSubTask
    reinterpret_cast<void*>(&fakeIsSimple),     // 4 IsSimpleTask
    reinterpret_cast<void*>(&fakeGetTaskType),  // 5 GetTaskType
    reinterpret_cast<void*>(&fakeStopTimer),    // 6 StopTimer
    reinterpret_cast<void*>(&fakeMakeAbortable),// 7 MakeAbortable
    reinterpret_cast<void*>(&fakeSerialize),    // 8 Serialize
    reinterpret_cast<void*>(&fakeSetSubTask),   // 9 SetSubTask
    reinterpret_cast<void*>(&fakeCreateNext),   // 10 CreateNext
    reinterpret_cast<void*>(&fakeCreateFirst),  // 11 CreateFirst
    reinterpret_cast<void*>(&fakeControl),      // 12 Control
    reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1),
};
// Generic ped/entity vtable: every virtual returns 0.
long fakeGeneric(void*) { return 0; }
void* g_genericVtable[128] = {
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
    reinterpret_cast<void*>(&fakeGeneric), reinterpret_cast<void*>(&fakeGeneric),
};

// Batch45 mode-4 fake RwEngineInstance dispatch stubs.
// Signatures TERAMATI from RwRaster.cpp EngineFn offsets:
// lock 0xF8 / unlock 0x100 / raster-create 0xA0 /
// raster-destroy 0xA8 / lock-palette 0x138 /
// unlock-palette 0x140 are RwBool (*)(void* out,
// RwRaster* raster, int32 arg); freelist alloc 0x268 /
// free 0x270. Lock returns the raster cpPixels lane
// (+0x08), lock-palette the palette lane (+0x10).
int fakeRasterLock(void* out, unsigned char* raster, int) {
    *static_cast<void**>(out) = get<void*>(raster, 0x08);
    return 1;
}
int fakeRasterLockPalette(void* out, unsigned char* raster,
                          int) {
    *static_cast<void**>(out) = get<void*>(raster, 0x10);
    return 1;
}
int fakeRasterOk(void*, unsigned char*, int) { return 1; }
unsigned char g_fakePixels[0x1000];
// Batch57 mode 14: dedicated PreInstanceClump
// streaming buffer (see header); static so both
// sides seed the identical address.
alignas(16) unsigned char g_streamBuffer[0x20000];
int fakeRasterCreate(void*, unsigned char* raster, int flags) {
    const int w = get<int>(raster, 0x18);
    const int depth = get<int>(raster, 0x20);
    put<int>(raster, 0x24, w * ((depth + 7) / 8)); // stride
    raster[0x2C] = static_cast<unsigned char>(flags & 0xFF);
    put<void*>(raster, 0x08, g_fakePixels); // cpPixels
    put<void*>(raster, 0x10, g_fakePixels); // palette
    return 1;
}
bool g_freelistRing = false;
int g_freelistRingNext = 0;
void* fakeFreeListAlloc(void*) {
    // One static block, re-zeroed per alloc: both sides
    // see the same address, so fixture lanes holding the
    // result compare equal instead of heap-pointee diffs
    // (parent/engine pointers inside a cloned frame).
    // The mode-4 bodies never need two live allocs with
    // distinct contents (CopyTexture's raster is dead
    // once its texture exists).
    // Batch54 mode 11: bodies that keep several freelist
    // objects live at once (CreateSkinnedClump frame/
    // atomic/clump, CloneAtomic) aliased that one block
    // and self-looped; a ring of distinct blocks with
    // the counter reset per side/iter keeps the same
    // addresses on both sides in the same order. Block
    // 0x400 covers the clump plugin lane at +0x300.
    if (g_freelistRing) {
        // Batch58: 1024 blocks; the cutscene force-
        // construct path keeps >256 freelist objects
        // live (dict + copied textures/rasters +
        // geometry), so the 256 ring wrapped and
        // memset the live tex dictionary.
        alignas(16) static unsigned char ring[1024][0x400];
        unsigned char* block =
            ring[g_freelistRingNext++ & 1023];
        std::memset(block, 0, 0x400);
        return block;
    }
    alignas(16) static unsigned char block[0x200];
    std::memset(block, 0, sizeof block);
    return block;
}
void fakeFreeListFree(void*, void*) {}
int fakeRenderCb(void*) { return 1; }
// Batch55 mode 12: deterministic identity matrix for
// RpHAnimHierarchyUpdateMatrices applyCB (see header).
void fakeKeyFrameApply(void* matrix, const void*) {
    float* m = static_cast<float*>(matrix);
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    m[0] = m[5] = m[10] = 1.0f;
}
// Batch49 mode-6 engine malloc/free dispatch stubs
// (slots +0x248/+0x250): mode 5 filled them with
// fakeRasterOk, whose return 1 became a wild pointer for
// _rpBuildMeshCreate/RpGeometryUnlock downstream.
// Batch58 mode 15: engine string-uppercase dispatch
// (eng+0x230, GetModelCDName in ConvertBufferToObject).
void fakeUppercase(char* s) {
    for (; s && *s; ++s)
        if (*s >= 'a' && *s <= 'z') *s = *s - 'a' + 'A';
}
void* fakeEngineMalloc(size_t n) { return std::calloc(1, n); }
void fakeEngineFree(void* p) { std::free(p); }

// Batch51 mode-8 file sandbox: first writable candidate
// (hud45 pattern) holding real empty loader files, so
// CFileMgr::OpenFile with ms_dirName = sandbox + "/"
// takes the absolute-path fopen branch and the ped
// loaders parse EOF instead of ReadLine(0).
char g_sandbox[512] = {};
bool ensureSandbox() {
    if (g_sandbox[0]) return true;
    const char* candidates[6] = {
        std::getenv("TMPDIR"),
        "/storage/emulated/0/Android/data/"
        "com.evilnathan.gtasareversed.test/files",
        "/data/user/0/com.evilnathan.gtasareversed."
        "test/files",
        "/data/data/com.evilnathan.gtasareversed."
        "test/files",
        "/data/local/tmp",
        ".",
    };
    static const char* const kDirs[] = {
        "ped52", "ped52/DATA", "ped52/TEXDB",
        "ped52/data", "ped52/data/decision",
        "ped52/data/decision/allowed",
    };
    static const char* const kFiles[] = {
        "ped52/DATA/PED.DAT", "ped52/DATA/CLOTHES.DAT",
        "ped52/TEXDB/PLAYER.IMG",
        "ped52/data/decision/PedEvent.txt",
        "ped52/data/decision/allowed/test",
    };
    for (const char* cand : candidates) {
        if (!cand || !cand[0]) continue;
        char path[1024];
        for (const char* d : kDirs) {
            std::snprintf(path, sizeof path, "%s/%s", cand, d);
            mkdir(path, 0777);
        }
        bool ok = true;
        for (const char* f : kFiles) {
            std::snprintf(path, sizeof path, "%s/%s", cand, f);
            if (std::FILE* fh = std::fopen(path, "wb"))
                std::fclose(fh);
            else
                ok = false;
        }
        if (!ok) continue;
        std::snprintf(g_sandbox, sizeof g_sandbox,
                      "%s/ped52", cand);
        return true;
    }
    return false;
}

// Batch52 mode-9 file layer (hud45 pattern): GOT-patch
// AAssetManager_open -> nullptr in both DSOs so NvFOpen
// falls back to fopen, and rewrite the sandbox files
// per side/iter (literal-backslash + slash variants;
// PLAYER.IMG carries the 8-byte version+count header).
void* fakeAssetManagerOpen(void*, const char*, int) {
    return nullptr;
}
bool patchGot(void* fnInDso, const char* name, void* value) {
    Dl_info info{};
    if (!fnInDso || !dladdr(fnInDso, &info) || !info.dli_fbase)
        return false;
    const uintptr_t base =
        reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return false;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(
                base + ph->p_vaddr);
    }
    if (!dyn) return false;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    auto norm = [&](uintptr_t p) {
        return p >= base ? p : base + p;
    };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!jmprel || !symtab || !strtab) return false;
    bool patched = false;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel = reinterpret_cast<const Elf64_Rela*>(
            jmprel + off);
        const unsigned sym = ELF64_R_SYM(rel->r_info);
        if (!sym) continue;
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        if (std::strcmp(reinterpret_cast<const char*>(
                            strtab + s->st_name),
                        name) != 0)
            continue;
        void** slot =
            reinterpret_cast<void**>(norm(rel->r_offset));
        const long ps = sysconf(_SC_PAGESIZE);
        if (ps <= 0) return patched;
        const uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) &
            ~static_cast<uintptr_t>(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     static_cast<size_t>(ps) + sizeof(void*),
                     PROT_READ | PROT_WRITE) != 0)
            return patched;
        *slot = value;
        patched = true;
    }
    return patched;
}
void rewriteSandboxFiles(int mode = 0) {
    if (!ensureSandbox()) return;
    static const char* const kEmpty[] = {
        "DATA\\PED.DAT", "DATA/PED.DAT",
        "DATA\\CLOTHES.DAT", "DATA/CLOTHES.DAT",
        "data\\decision\\PedEvent.txt",
        "data/decision/PedEvent.txt",
        "data\\decision\\allowed\\test",
        "data/decision/allowed/test",
    };
    char path[1024];
    for (const char* f : kEmpty) {
        std::snprintf(path, sizeof path, "%s/%s", g_sandbox, f);
        if (std::FILE* fh = std::fopen(path, "wb"))
            std::fclose(fh);
    }
    static const char* const kImg[] = {
        "TEXDB\\PLAYER.IMG", "TEXDB/PLAYER.IMG",
    };
    // Batch58 mode 15: orig RequestGeometry leaves
    // posn/size uninitialised on a FindItem miss
    // (disasm 0x541B50: stack slots at x29-4/sp+8
    // never zeroed; rev zeroes them), so the empty
    // directory made RequestFile take stack residue
    // (-1/-1 in qemu) as cdPosn/cdSize and the
    // streaming convert parsed a 0xFFFFF800-byte
    // zero buffer. Give the directory real entries
    // for the five default DFF names (posn 0,
    // size 1 sector) so the request is
    // deterministic on both sides.
    static const char* const kDff[5] = {
        "torso.dff", "head.dff", "hands.dff",
        "legs.dff", "feet.dff",
    };
    for (const char* f : kImg) {
        std::snprintf(path, sizeof path, "%s/%s", g_sandbox, f);
        if (std::FILE* fh = std::fopen(path, "wb")) {
            if (mode >= 15) {
                const unsigned char ident[4] = {'V', 'E', 'R', '2'};
                const int32_t count = 5;
                std::fwrite(ident, 1, 4, fh);
                std::fwrite(&count, 4, 1, fh);
                for (const char* name : kDff) {
                    unsigned char entry[0x20] = {};
                    const uint32_t posn = 0;
                    const uint16_t size = 1;
                    std::memcpy(entry, &posn, 4);
                    std::memcpy(entry + 4, &size, 2);
                    std::memcpy(entry + 6, &size, 2);
                    std::memcpy(entry + 8, name,
                                std::strlen(name) + 1);
                    std::fwrite(entry, 1, sizeof entry, fh);
                }
            } else {
                const unsigned char hdr[8] = {};
                std::fwrite(hdr, 1, sizeof hdr, fh);
            }
            std::fclose(fh);
        }
    }
}
void* fakeIdentity(void* p) { return p; }
// Batch53 mode-10 helpers: model-info vtable whose
// CreateInstance returns the fixture clump lane
// (model+0x98) and GetAnimFileIndex returns -1 (slot
// order TERAMATI BaseModelInfo.h), vector mult fns for
// the RwVector module globals, texture-DB entry names
// computed in Guards::installMode10.
void* fakeCreateInstance(unsigned char* self) {
    return get<void*>(self, 0x98);
}
long fakeMinus1(void*) { return -1; }
void* modelVtable() {
    static void* vt[128];
    static bool init = false;
    if (!init) {
        init = true;
        for (int i = 0; i < 128; ++i) vt[i] = g_genericVtable[i];
        vt[11] = reinterpret_cast<void*>(&fakeCreateInstance);
        vt[12] = reinterpret_cast<void*>(&fakeCreateInstance);
        vt[15] = reinterpret_cast<void*>(&fakeMinus1);
    }
    return vt;
}
struct Vec3 { float x, y, z; };
void fakeMultVec(Vec3* out, const Vec3* in,
                 const unsigned char* m, bool translate) {
    const float x = in->x, y = in->y, z = in->z;
    out->x = x * get<float>(m, 0x00) + y * get<float>(m, 0x10) +
             z * get<float>(m, 0x20) +
             (translate ? get<float>(m, 0x30) : 0.0f);
    out->y = x * get<float>(m, 0x04) + y * get<float>(m, 0x14) +
             z * get<float>(m, 0x24) +
             (translate ? get<float>(m, 0x34) : 0.0f);
    out->z = x * get<float>(m, 0x08) + y * get<float>(m, 0x18) +
             z * get<float>(m, 0x28) +
             (translate ? get<float>(m, 0x38) : 0.0f);
}
void fakeMultPoint(Vec3* out, const Vec3* in,
                   const unsigned char* m) {
    fakeMultVec(out, in, m, true);
}
void fakeMultPoints(Vec3* out, const Vec3* in, int n,
                    const unsigned char* m) {
    for (int i = 0; i < n; ++i) fakeMultVec(out + i, in + i, m, true);
}
void fakeMultVector(Vec3* out, const Vec3* in,
                    const unsigned char* m) {
    fakeMultVec(out, in, m, false);
}
void fakeMultVectors(Vec3* out, const Vec3* in, int n,
                     const unsigned char* m) {
    for (int i = 0; i < n; ++i) fakeMultVec(out + i, in + i, m, false);
}
// RwMatrixMultiply dispatch target (MatrixGlobals
// multFn at engine+matrixModule.globalsOffset+0x10):
// dst = src1 * src2, RwMatrixTag lanes right/up/at/
// pos at 0x00/0x10/0x20/0x30 (formula TERAMATI from
// rev RwMatrix.cpp MatrixMultiply).
void fakeMatrixMultiply(unsigned char* dst,
                        const unsigned char* a,
                        const unsigned char* b) {
    float r[3][3], pos[3];
    for (int i = 0; i < 3; ++i) {
        const float ax = get<float>(a, i * 0x10);
        const float ay = get<float>(a, i * 0x10 + 4);
        const float az = get<float>(a, i * 0x10 + 8);
        for (int j = 0; j < 3; ++j)
            r[i][j] = ay * get<float>(b, 0x10 + j * 4) +
                      ax * get<float>(b, j * 4) +
                      az * get<float>(b, 0x20 + j * 4);
    }
    const float px = get<float>(a, 0x30);
    const float py = get<float>(a, 0x34);
    const float pz = get<float>(a, 0x38);
    for (int j = 0; j < 3; ++j)
        pos[j] = py * get<float>(b, 0x10 + j * 4) +
                 px * get<float>(b, j * 4) +
                 pz * get<float>(b, 0x20 + j * 4) +
                 get<float>(b, 0x30 + j * 4);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            put<float>(dst, i * 0x10 + j * 4, r[i][j]);
    for (int j = 0; j < 3; ++j)
        put<float>(dst, 0x30 + j * 4, pos[j]);
}
char g_texNames[16][160];
uint32_t g_texHash[16];
int g_texCount = 0;

// Fake CPool (storage +0x00, flags +0x08, size +0x10,
// freeIndex +0x14), same layout as test_wave6/7/8.cpp.
struct Pool {
    void* storage;
    unsigned char* flags;
    int size;
    int freeIndex;
    unsigned char owns;
    unsigned char deal;
    unsigned char pad[6];
};
static_assert(sizeof(Pool) == 0x20, "pool layout");
template <int kStride>
struct FakePool {
    static constexpr int kSlots = 16;
    alignas(16) unsigned char storage[kSlots * kStride];
    unsigned char flags[64];
    Pool pool{};
    void** globalSlot = nullptr;
    void* saved = nullptr;
    void reset(unsigned seed) {
        fillPat(storage, sizeof storage, seed);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
        pool.storage = storage;
        pool.flags = flags;
        pool.size = kSlots;
        pool.freeIndex = 1;
        pool.owns = 0x5A;
        pool.deal = 0xA5;
        std::memset(pool.pad, 0x3C, sizeof pool.pad);
    }
    bool install(dt::Ctx& c, const char* globalMangled, bool origSide) {
        globalSlot = origSide ? c.orig<void**>(globalMangled)
                              : c.rev<void**>(globalMangled);
        if (!globalSlot) {
            c.check(false, globalMangled);
            return false;
        }
        saved = *globalSlot;
        *globalSlot = &pool;
        return true;
    }
    void restore() {
        if (globalSlot) *globalSlot = saved;
        globalSlot = nullptr;
    }
    long offsetOf(uint64_t p) const {
        const uint64_t base = reinterpret_cast<uint64_t>(storage);
        if (p >= base && p < base + sizeof storage)
            return static_cast<long>(p - base);
        return -1;
    }
};

// Shared-storage pools (see header): slot 0 is the fake entity.
const char* const kSharedPools[12] = {
    "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE",
    "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE",
    "_ZN6CPools21ms_pEntryInfoNodePoolE",
    "_ZN6CPools11ms_pPedPoolE",
    "_ZN6CPools15ms_pVehiclePoolE",
    "_ZN6CPools16ms_pBuildingPoolE",
    "_ZN6CPools14ms_pObjectPoolE",
    "_ZN6CPools13ms_pDummyPoolE",
    "_ZN6CPools16ms_pColModelPoolE",
    "_ZN6CPools13ms_pEventPoolE",
    "_ZN6CPools23ms_pPedIntelligencePoolE",
    "_ZN6CPools20ms_pPedAttractorPoolE",
};

struct Side {
    FakePool<0xA8> task;
    FakePool<0x30> alloc;
    FakePool<0x64> point;
    FakePool<0x24> node;
    FakePool<0x1A4> patrol;
    alignas(1024) unsigned char entBuf[0x4000];
    alignas(1024) unsigned char pedBuf[0x1000];
    alignas(1024) unsigned char objBuf[0x12000]; // self, seeded per class kind
    alignas(1024) unsigned char eventBuf[0x400];
    alignas(1024) unsigned char subBuf[0xA8];
    alignas(1024) unsigned char intelBuf[0x500];
    alignas(1024) unsigned char auxBuf[0x4000];
    alignas(1024) unsigned char groupBuf[0x600];
    unsigned char globSnap[0x14000];
    alignas(1024) unsigned char matBuf[0x80];
    alignas(1024) unsigned char clumpBuf[0x400];
    alignas(16) unsigned char assocGroups[256 * 0x20];
    Pool shared[12]{};
    unsigned char sharedFlags[12][64];
    struct RefNode { void* next; void* ref; };
    RefNode nodes[64];
    unsigned char workBuf[0x1000];
    alignas(1024) unsigned char engBuf[0x400]; // batch45 fake engine
};

struct GlobDef { const char* sym; int size; int seed; };
const GlobDef kGlobs[] = {
    {"TheCamera", 0xDB0, 10},
    {"AudioEngine", 0x2F50, 0},
    {"Pads", 0x2B0, 0},
    {"_ZN10CPedGroups9ms_groupsE", 0x2500, 11},
    {"_ZN11CPopulation20PedDensityMultiplierE", 0x4, 1},
    {"_ZN11CPopulation23m_AllRandomPedsThisTypeE", 0x4, 2},
    {"_ZN11CPopulation20MaxNumberOfPedsInUseE", 0x4, 3},
    {"_ZN11CPopulation25NumberOfPedsInUseInteriorE", 0x4, 4},
    {"_ZN11CPopulation18m_TranslationArrayE", 0x18C, 0},
    {"_ZN11CPopulation14ms_nNumCivMaleE", 0x4, 0},
    {"_ZN11CPopulation16ms_nNumCivFemaleE", 0x4, 0},
    {"_ZN11CPopulation10ms_nNumCopE", 0x4, 0},
    {"_ZN11CPopulation16ms_nNumEmergencyE", 0x4, 0},
    {"_ZN11CPopulation11ms_nNumGangE", 0x28, 0},
    {"_ZN11CPopulation14ms_nNumDealersE", 0x4, 0},
    {"_ZN11CPopulation25ms_nTotalCarPassengerPedsE", 0x4, 0},
    {"_ZN11CPopulation16ms_nTotalCivPedsE", 0x4, 0},
    {"_ZN11CPopulation17ms_nTotalGangPedsE", 0x4, 0},
    {"_ZN11CPopulation13ms_nTotalPedsE", 0x4, 0},
    {"_ZN11CPopulation20ms_nTotalMissionPedsE", 0x4, 0},
    {"_ZN11CPopulation24m_CountDownToPedsAtStartE", 0x1, 0},
    {"_ZN11CPopulation13m_bIsHospitalE", 0x1, 0},
    {"_ZN11CPopulation30m_bDontCreateRandomGangMembersE", 0x1, 0},
    {"_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE", 0x1, 0},
    {"_ZN11CPopulation23m_bDontCreateRandomCopsE", 0x1, 0},
    {"_ZN11CPopulation23m_bMoreCarsAndFewerPedsE", 0x1, 0},
    {"_ZN11CPopulation19RegenerationPoint_aE", 0xC, 12},
    {"_ZN11CPopulation19RegenerationPoint_bE", 0xC, 12},
    {"_ZN11CPopulation17RegenerationFrontE", 0xC, 12},
    {"_ZN11CPopulation22bZoneChangeHasHappenedE", 0x1, 0},
    {"_ZN11CPopulation16bInPoliceStationE", 0x1, 0},
    {"_ZN11CPopulation16NumMiamiViceCopsE", 0x4, 0},
    {"_ZN11CPopulation16CurrentWorldZoneE", 0x4, 0},
    {"_ZN11CPopulation11m_PedGroupsE", 0x95A, 0},
    {"_ZN11CPopulation11m_CarGroupsE", 0x61C, 0},
    {"_ZN11CPopulation17m_nNumPedsInGroupE", 0x72, 0},
    {"_ZN11CPopulation17m_nNumCarsInGroupE", 0x44, 0},
    {"_ZN11CPopulation16m_LoadedGangCarsE", 0x1FA, 14},
    {"_ZN11CPopulation23m_AppropriateLoadedCarsE", 0x2E, 14},
    {"_ZN11CPopulation25m_InAppropriateLoadedCarsE", 0x2E, 14},
    {"_ZN11CPopulation13m_LoadedBoatsE", 0x2E, 14},
    {"_ZN4CPed21m_sGunFlashBlendStartE", 0x2, 6},
    {"_ZN4CPed23m_sGunFlashBlendOutRateE", 0x2, 7},
    {"_ZN4CPed24nCloseBlockedLosWaitTimeE", 0x4, 8},
    {"_ZN4CPed22nFarBlockedLosWaitTimeE", 0x4, 9},
    {"_ZN16CPedIntelligence20ms_iDesiredMoveStateE", 0x4, 5},
    {"_ZN10CGameLogic9GameStateE", 0x1, 0},
    {"LIGHT_AI_LEVEL_MAX", 0x4, 52},
    {"LIGHT_AI_SCALE_RANGE", 0x4, 53},
    {"LIGHT_AI_SCALE_RANGE2", 0x4, 54},
    {"_ZN10CPedGroups15ms_activeGroupsE", 0x8, 31},
    {"_ZN10CPedGroups20ScriptReferenceIndexE", 0x10, 0},
    {"_ZN10CPedGroups19ms_iNoOfPlayerKillsE", 0x4, 0},
    {"_ZN10CPedGroups22ms_bIsPlayerOnAMissionE", 0x1, 0},
    {"_ZN6CGangs4GangE", 0xA0, 32},
    {"_ZN6CGangs18GangAttackWithCopsE", 0xA, 0},
    {"_ZN19CDecisionMakerTypes11m_bIsActiveE", 0x14, 31},
    {"_ZN19CDecisionMakerTypes20ScriptReferenceIndexE", 0x28, 0},
    {"_ZN19CDecisionMakerTypes7m_typesE", 0x14, 20},
    {"_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE", 0x8, 23},
    {"_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE", 0x1400, 33},
    {"_ZN8CPedType13ms_apPedTypesE", 0x8, 34},
    {"_ZN9CPedStats13ms_apPedStatsE", 0x8, 34},
    {"_ZN8COctTree8ms_levelE", 0x4, 0},
    {"_ZN8COctTree10ms_bFailedE", 0x1, 0},
    {"_ZL13gOctTreePool", 0x20, 26},
    {"_ZL9octNumber", 0x4, 0},
    {"_ZL12octReducible", 0x8, 35},
    {"_ZL8gOctTree", 0x38, 27},
    {"_ZL15gPlayerImageDir", 0x18, 0},
    {"_ZL15directoryBuffer", 0x4520, 0},
    {"_ZN8CClothes15ms_clothesRulesE", 0x960, 0},
    {"_ZN8CClothes14ms_numRuleTagsE", 0x4, 0},
    {"_ZN8CClothes17ms_clothesImageIdE", 0x4, 0},
    {"_ZN15CClothesBuilder19ms_pOldClothesStateE", 0x8, 37},
    {"_ZN15CClothesBuilder20ms_ratiosHaveChangedE", 0x1, 31},
    {"_ZN15CClothesBuilder21ms_geometryHasChangedE", 0x1, 31},
    {"_ZN15CClothesBuilder20ms_textureHasChangedE", 0x1, 31},
    {"_ZN9CPopCycle13m_nMaxNumPedsE", 0x1E0, 20},
    {"_ZN9CPopCycle13m_nMaxNumCarsE", 0x1E0, 20},
    {"_ZN9CPopCycle14m_nPercDealersE", 0x1E0, 20},
    {"_ZN9CPopCycle11m_nPercGangE", 0x1E0, 20},
    {"_ZN9CPopCycle11m_nPercCopsE", 0x1E0, 20},
    {"_ZN9CPopCycle12m_nPercOtherE", 0x1E0, 20},
    {"_ZN9CPopCycle16m_nPercTypeGroupE", 0x21C0, 20},
    {"_ZN9CPopCycle19m_nCurrentTimeIndexE", 0x4, 38},
    {"_ZN9CPopCycle20m_nCurrentTimeOfWeekE", 0x4, 39},
    {"_ZN9CPopCycle18m_nCurrentZoneTypeE", 0x4, 0},
    {"_ZN9CPopCycle15m_pCurrZoneInfoE", 0x8, 40},
    {"_ZN9CPopCycle11m_pCurrZoneE", 0x8, 40},
    {"_ZN9CPopCycle23m_fCurrentZoneDodgynessE", 0x4, 41},
    {"_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE", 0x1, 0},
    {"_ZN9CPopCycle14m_fPercDealersE", 0x4, 21},
    {"_ZN9CPopCycle12m_fPercGangsE", 0x4, 21},
    {"_ZN9CPopCycle11m_fPercCopsE", 0x4, 21},
    {"_ZN9CPopCycle12m_fPercOtherE", 0x4, 21},
    {"_ZN9CPopCycle17m_NumDealers_PedsE", 0x4, 42},
    {"_ZN9CPopCycle15m_NumGangs_PedsE", 0x4, 42},
    {"_ZN9CPopCycle14m_NumCops_PedsE", 0x4, 42},
    {"_ZN9CPopCycle15m_NumOther_PedsE", 0x4, 42},
    {"_ZN9CPopCycle17m_NumDealers_CarsE", 0x4, 42},
    {"_ZN9CPopCycle15m_NumGangs_CarsE", 0x4, 42},
    {"_ZN9CPopCycle14m_NumCops_CarsE", 0x4, 42},
    {"_ZN9CPopCycle15m_NumOther_CarsE", 0x4, 42},
    {"_ZN13CPedAttractor8ms_tasksE", 0x10, 43},
    {"_ZN20CPedShelterAttractor16ms_displacementsE", 0x10, 44},
    {"_ZN13CEventScanner22m_sDeadPedWalkingTimerE", 0x4, 0},
    {"_ZN19CPedDebugVisualiser18m_textDisplayFlagsE", 0x4, 45},
    {"_ZN19CPedDebugVisualiser17nDisplayDebugInfoE", 0x1, 31},
    {"_Z19g_InterestingEvents", 0x178, 46},
    {"_ZN6CPedIK11ms_headInfoE", 0x18, 47},
    {"_ZN6CPedIK18ms_headRestoreInfoE", 0x18, 47},
    {"_ZN6CPedIK12ms_torsoInfoE", 0x18, 47},
    {"_ZN6CPedIK15ms_upperArmInfoE", 0x18, 47},
    {"_ZN6CPedIK15ms_lowerArmInfoE", 0x18, 47},
    {"_ZN6CPedIK7XaxisIKE", 0xC, 48},
    {"_ZN6CPedIK7YaxisIKE", 0xC, 49},
    {"_ZN6CPedIK7ZaxisIKE", 0xC, 50},
    {"_ZN6CPedIK20ms_fPedNominalRadiusE", 0x4, 51},
    {"gBoneIndices", 0x500, 55}, // batch45: bone rows (mode 4)
    // Batch48 mode 5 only (seed/snapshot skipped below
    // mode 5): allocator follow offsets, orig BSS storage
    // vs rev storage with unrelated contents.
    {"_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE",
     0x84, 56},
    // Batch49 mode 6 only (seed/snapshot skipped below
    // mode 6): skin/hanim + clump + node-name plugin
    // offsets, scripted-effect user lists, CFileMgr dirs,
    // pNastyClump, mission flag. Sizes nm-verified.
    {"_rpSkinGlobals", 0x70, 57},
    {"ClumpOffset", 0x4, 58},
    {"_ZN18CScripted2dEffects12ms_userListsE", 0x900, 59},
    {"_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE",
     0x100, 59},
    {"_ZN8CFileMgr10ms_dirNameE", 0x80, 60},
    {"_ZN8CFileMgr14ms_rootDirNameE", 0x80, 60},
    {"_ZN8CFileMgr12fileDataAreaE", 0x4, 60},
    {"_ZL13gPluginOffset", 0x4, 61},
    {"pNastyClump", 0x8, 62},
    {"_ZN11CTheScripts14OnAMissionFlagE", 0x4, 60},
    // Batch51 mode 8 only (seed/snapshot skipped below
    // mode 8): file-open roots, txd pool, weapon info,
    // font details, Scene/streaming, old clothes state.
    // Sizes nm-verified (aWeaponInfo seeded/snapshotted
    // first 0x1000 only, glob snapshot budget).
    {"StorageRootBuffer", 0x200, 63},
    {"StorageBaseRootBuffer", 0x200, 63},
    {"BasePath", 0x8, 63},
    {"_ZN9CTxdStore11ms_pTxdPoolE", 0x8, 64},
    {"aWeaponInfo", 0x1000, 65},
    {"_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE", 0x1F8, 66},
    {"_ZN5CFont7DetailsE", 0x40, 67},
    {"Scene", 0x10, 68},
    {"_ZN10CStreaming19ms_pStreamingBufferE", 0x10, 69},
    {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x4, 70},
    {"_ZL16gOldClothesState", 0x78, 71},
    // Batch52 mode 9 only: font state + texture-DB list.
    {"_ZN5CFont11RenderStateE", 0x30, 72},
    {"_ZN5CFont6SpriteE", 0x18, 73},
    {"_ZN5CFont9PS2SpriteE", 0x78, 73},
    {"_ZN22TextureDatabaseRuntime10registeredE", 0x10, 74},
    // Batch53 mode 10 only: stats, texture-DB loaded
    // list, render queue, font language flags.
    {"_ZN6CStats14StatTypesFloatE", 0x148, 75},
    {"_ZN6CStats20TotalNumStatMessagesE", 0x4, 76},
    {"_ZN6CStats16bShowUpdateStatsE", 0x1, 77},
    {"_ZN22TextureDatabaseRuntime6loadedE", 0x10, 78},
    {"renderQueue", 0x8, 79},
    {"_ZN5CFont21UsingJapaneseLanguageE", 0x1, 80},
    {"_ZN5CFont20UsingRussianLanguageE", 0x1, 80},
    {"_ZN5CFont19UsingKoreanLanguageE", 0x1, 80},
    {"_ZN5CFont18UsingEFIGSLanguageE", 0x1, 80},
    {"_ZN5CFont7NewLineE", 0x1, 80},
    {"_ZN5CFont9PS2SymbolE", 0x1, 80},
    // Batch54 mode 11 only: streaming rw-object link
    // list, world moving list, anim block count.
    {"_ZN10CStreaming20ms_rwObjectInstancesE", 0x68, 81},
    {"_ZN6CWorld23ms_listMovingEntityPtrsE", 0x8, 83},
    {"_ZN12CAnimManager16ms_numAnimBlocksE", 0x4, 84},
    // Batch55 mode 12 only: effects-loading-disabled byte.
    {"AEAudioHardware", 0x10, 85},
    // Batch56 mode 13 only: matrix link list (Init
    // shape seeded in seedGlobals) + clump visibility
    // plugin offset.
    {"gMatrixList", 0x278, 86},
    {"_ZN18CVisibilityPlugins20ms_clumpPluginOffsetE",
     0x4, 87},
    // Batch57 mode 14 only: cheat flags (ctor branch),
    // HAnim frame plugin offset, visibility atomic/
    // frame plugin offsets. Sizes nm-verified.
    {"_ZN6CCheat15m_aCheatsActiveE", 0x6F, 88},
    {"RpHAnimAtomicGlobals", 0x10, 89},
    {"_ZN18CVisibilityPlugins20ms_atomicPluginOffsetE",
     0x4, 90},
    {"_ZN18CVisibilityPlugins19ms_framePluginOffsetE",
     0x4, 90},
};

// Batch58 mode 15: CdStream has no worker thread in
// the harness, so a queued CdStreamRead would leave
// channel size != 0 forever and CdStreamSync would
// block on the channel semaphore (qemu futex wait
// TERAMATI). GOT-patch OS_SemaphorePost in both
// DSOs: posting the cd semaphore completes every
// channel of that side instantly (size/loading/
// error cleared, queue drained), then forwards to
// the real post. Other semaphores forward only.
void* g_cdMainSem[2] = {nullptr, nullptr};
unsigned char* g_cdChans[2] = {nullptr, nullptr};
int* g_cdQFirst[2] = {nullptr, nullptr};
int* g_cdQLast[2] = {nullptr, nullptr};
void (*g_cdRealPost[2])(void*) = {nullptr, nullptr};
void fakeCdSemaphorePost(void* sem) {
    for (int side = 0; side < 2; ++side) {
        if (!sem || sem != g_cdMainSem[side]) continue;
        if (g_cdChans[side])
            for (int j = 0; j < 2; ++j) {
                unsigned char* ch =
                    g_cdChans[side] + j * 0x30;
                put<int>(ch, 0x04, 0); // size
                ch[0x12] = 0;          // loading
                put<int>(ch, 0x14, 0); // error
            }
        if (g_cdQFirst[side]) *g_cdQFirst[side] = 0;
        if (g_cdQLast[side]) *g_cdQLast[side] = 0;
        if (g_cdRealPost[side]) g_cdRealPost[side](sem);
        return;
    }
    // Unknown semaphore: forward through whichever
    // real post is installed (same OS layer shape).
    if (g_cdRealPost[0]) g_cdRealPost[0](sem);
    else if (g_cdRealPost[1]) g_cdRealPost[1](sem);
}

struct Guards {
    Side o, r;
    struct Slot { void** slot = nullptr; void* saved = nullptr; };
    Slot slots[40];
    int nslots = 0;
    void** refSlotO = nullptr;
    void** refSlotR = nullptr;
    unsigned char* playersO = nullptr;
    unsigned char* playersR = nullptr;
    unsigned char savedPlayersO[0x400];
    unsigned char savedPlayersR[0x400];
    unsigned char* focusO = nullptr; // uint8 in original
    unsigned char* focusR = nullptr;
    unsigned char savedFocusO = 0, savedFocusR = 0;
    uint32_t* timeO = nullptr; uint32_t* timeR = nullptr;
    uint32_t* frameO = nullptr; uint32_t* frameR = nullptr;
    float* stepO = nullptr; float* stepR = nullptr;
    unsigned char** workPtrO = nullptr; unsigned char** workPtrR = nullptr;
    uint32_t* workPosO = nullptr; uint32_t* workPosR = nullptr;
    uint32_t* workSizeO = nullptr; uint32_t* workSizeR = nullptr;
    unsigned char* fenceO = nullptr; unsigned char* fenceR = nullptr;
    uint32_t sTimeO = 0, sTimeR = 0, sFrameO = 0, sFrameR = 0;
    float sStepO = 0, sStepR = 0;
    unsigned char* sWorkPtrO = nullptr; unsigned char* sWorkPtrR = nullptr;
    uint32_t sWorkPosO = 0, sWorkPosR = 0, sWorkSizeO = 0, sWorkSizeR = 0;
    unsigned char sFenceO = 0, sFenceR = 0;
    void** assocO = nullptr; void** assocR = nullptr;
    void* assocSavedO = nullptr; void* assocSavedR = nullptr;
    static constexpr int kModelInfos = 4096;
    void** modelO = nullptr; void** modelR = nullptr;
    void* modelSavedO[kModelInfos];
    void* modelSavedR[kModelInfos];
    // Reset-and-snapshot globals (see header). A global the
    // reversed side does not define falls back to the
    // original's storage (shared); reset before each side
    // keeps the snapshot comparison valid either way.
    struct GlobSlot { unsigned char* po = nullptr;
                      unsigned char* pr = nullptr; int off = 0; };
    GlobSlot globs[192];
    int globBytes = 0;
    unsigned char globSavedO[0x14000];
    unsigned char globSavedR[0x14000];
    void* octVtO = nullptr;
    void* octVtR = nullptr;
    // Batch45 mode 4: real COctTreeBase vtable (seed27's
    // _ZTV11 name never resolves; left as-is so base/_v
    // seeding is unchanged), original TU-static palette
    // globals at dladdr base + symtab offset, fake engine.
    void* octVt2O = nullptr;
    void* octVt2R = nullptr;
    uintptr_t origBase = 0;
    // Batch50: rev node-name plugin offset word, located
    // by decoding rev GetFrameNodeName (adrp x8,page /
    // ldr w8,[x8,#off]); the TU static is not exported,
    // so the glob fallback seeded orig storage instead.
    unsigned char* revPluginOffset = nullptr;
    // Batch51: gOldClothesState TU statics (orig at
    // base+0xC3EBA0, rev exported _ZL16...).
    unsigned char* oldDescO = nullptr;
    unsigned char* oldDescR = nullptr;
    void** engSlotO = nullptr;
    void** engSlotR = nullptr;
    void* engSavedO = nullptr;
    void* engSavedR = nullptr;
    int curMode = 0;
    const char* curSym = "";
    // Batch52 mode 9: file/font init entry points.
    bool mode9Installed = false;
    void (*fileInitFn[2])() = {nullptr, nullptr};
    void (*fontInitFn[2])() = {nullptr, nullptr};
    void installMode9(dt::Ctx& c) {
        if (mode9Installed) return;
        mode9Installed = true;
        fileInitFn[0] =
            c.orig<void (*)()>("_Z18AND_FileInitializev");
        fileInitFn[1] =
            c.rev<void (*)()>("_Z18AND_FileInitializev");
        fontInitFn[0] =
            c.orig<void (*)()>("_ZN5CFont12InitPerFrameEv");
        fontInitFn[1] =
            c.rev<void (*)()>("_ZN5CFont12InitPerFrameEv");
        patchGot(reinterpret_cast<void*>(fileInitFn[0]),
                 "AAssetManager_open",
                 reinterpret_cast<void*>(
                     &fakeAssetManagerOpen));
        patchGot(reinterpret_cast<void*>(fileInitFn[1]),
                 "AAssetManager_open",
                 reinterpret_cast<void*>(
                     &fakeAssetManagerOpen));
        ensureSandbox();
    }
    // Batch53 mode 10: vector-module globals offset,
    // streaming list/channel state, texture-DB names.
    bool mode10Installed = false;
    int32_t* vecOff[2] = {nullptr, nullptr};
    int32_t vecOffSaved[2] = {0, 0};
    struct StreamPtrs {
        unsigned char* info = nullptr;
        void** base = nullptr;
        void** startL = nullptr;
        void** endL = nullptr;
        void** startR = nullptr;
        void** endR = nullptr;
        int* numReq = nullptr;
        int* numPrio = nullptr;
        int* memUsed = nullptr;
        int* chanErr = nullptr;
        unsigned char* channel = nullptr;
        unsigned char* bigModel = nullptr;
        void* saved[6] = {};
    };
    StreamPtrs stream[2];
    void installMode10(dt::Ctx& c) {
        installMode9(c);
        if (mode10Installed) return;
        mode10Installed = true;
        if (origBase)
            vecOff[0] = reinterpret_cast<int32_t*>(origBase +
                                                   0x89A970);
        vecOff[1] = c.rev<int32_t*>("_ZL12vectorModule.0");
        if (!vecOff[1])
            vecOff[1] = c.rev<int32_t*>("_ZL12vectorModule");
        for (int i = 0; i < 2; ++i)
            if (vecOff[i]) vecOffSaved[i] = *vecOff[i];
        for (int side = 0; side < 2; ++side) {
            StreamPtrs& st = stream[side];
            auto res = [&](const char* sym) {
                return side == 0 ? c.orig<unsigned char*>(sym)
                                 : c.rev<unsigned char*>(sym);
            };
            st.info = res("_ZN10CStreaming16ms_aInfoForModelE");
            st.base = reinterpret_cast<void**>(
                res("_ZN14CStreamingInfo13ms_pArrayBaseE"));
            st.startL = reinterpret_cast<void**>(
                res("_ZN10CStreaming19ms_pStartLoadedListE"));
            st.endL = reinterpret_cast<void**>(
                res("_ZN10CStreaming17ms_pEndLoadedListE"));
            st.startR = reinterpret_cast<void**>(
                res("_ZN10CStreaming22ms_pStartRequestedListE"));
            st.endR = reinterpret_cast<void**>(
                res("_ZN10CStreaming20ms_pEndRequestedListE"));
            st.numReq = reinterpret_cast<int*>(
                res("_ZN10CStreaming21ms_numModelsRequestedE"));
            st.numPrio = reinterpret_cast<int*>(
                res("_ZN10CStreaming22ms_numPriorityRequestsE"));
            st.memUsed = reinterpret_cast<int*>(
                res("_ZN10CStreaming13ms_memoryUsedE"));
            st.chanErr = reinterpret_cast<int*>(
                res("_ZN10CStreaming15ms_channelErrorE"));
            st.channel = res("_ZN10CStreaming10ms_channelE");
            st.bigModel =
                res("_ZN10CStreaming19ms_bLoadingBigModelE");
            void** slots[6] = {st.base, st.startL, st.endL,
                               st.startR, st.endR, nullptr};
            for (int i = 0; i < 5; ++i)
                if (slots[i]) st.saved[i] = *slots[i];
        }
        // Texture names ConstructTextures asks for:
        // "<clothesID>_<tex>" (GetClothesTexture), plus a
        // feet prefix entry for its null-name scan.
        using KeyFn = uint32_t (*)(const char*);
        using HashFn = uint32_t (*)(const char*);
        KeyFn keyFn = reinterpret_cast<KeyFn>(
            c.origFn("_ZN7CKeyGen15GetUppercaseKeyEPKc"));
        HashFn hashFn =
            reinterpret_cast<HashFn>(c.origFn("_Z10HashStringPKc"));
        struct ClothesId {
            const char* name;
            uint32_t hash;
            uint32_t pad;
        };
        const ClothesId* ids = c.orig<const ClothesId*>(
            "clothesIDs");
        static const char* const kPairs[][2] = {
            {"torsoTxdName", "torsoTex"},
            {"torsoTxdName", "fatTorsoTex"},
            {"torsoTxdName", "rippedTorsoTex"},
            {"legsTxdName", "legsTex"},
            {"legsTxdName", "fatLegsTex"},
            {"legsTxdName", "rippedLegsTex"},
            {"faceTxdName", "faceTex"},
            {"faceTxdName", "fatFaceTex"},
        };
        g_texCount = 0;
        if (keyFn && hashFn && ids) {
            auto idNameFor = [&](const char* txdGlobal) {
                const char* const* txd =
                    c.orig<const char* const*>(txdGlobal);
                if (!txd || !*txd) return static_cast<const char*>(nullptr);
                const uint32_t key = keyFn(*txd);
                for (int i = 0; i < 512 && ids[i].name; ++i)
                    if (keyFn(ids[i].name) == key)
                        return ids[i].name;
                return *txd;
            };
            for (const auto& pr : kPairs) {
                const char* idName = idNameFor(pr[0]);
                const char* const* tex =
                    c.orig<const char* const*>(pr[1]);
                if (!idName || !tex || !*tex) continue;
                std::snprintf(g_texNames[g_texCount],
                              sizeof g_texNames[0], "%s_%s",
                              idName, *tex);
                g_texHash[g_texCount] =
                    hashFn(g_texNames[g_texCount]);
                ++g_texCount;
            }
            if (const char* idName = idNameFor("feetTxdName")) {
                std::snprintf(g_texNames[g_texCount],
                              sizeof g_texNames[0], "%s_feet",
                              idName);
                g_texHash[g_texCount] =
                    hashFn(g_texNames[g_texCount]);
                ++g_texCount;
            }
        }
    }
    // Per side/iter: vector globals offset -> eng+0x300,
    // streaming Init2-shaped sentinels/channels.
    void seedMode10Side(int side) {
        if (vecOff[side]) *vecOff[side] = 0x300;
        StreamPtrs& st = stream[side];
        if (!st.info) return;
        auto entry = [&](int idx) {
            return st.info + idx * 0x14;
        };
        auto initEntry = [&](int idx) {
            unsigned char* e = entry(idx);
            std::memset(e, 0, 0x14);
            put<int16_t>(e, 0, -1);
            put<int16_t>(e, 2, -1);
            put<int16_t>(e, 4, -1);
        };
        for (int idx : {0, 1, 2, 285, 286, 287, 25575})
            initEntry(idx);
        for (int i = 0; i < 16; ++i) initEntry(0x180 + i);
        for (int i = 0; i < 4; ++i) initEntry(26312 + i);
        put<int16_t>(entry(26312), 0, 26313);
        put<int16_t>(entry(26313), 2, 26312);
        put<int16_t>(entry(26314), 0, 26315);
        put<int16_t>(entry(26315), 2, 26314);
        if (st.base) *st.base = st.info;
        if (st.startL) *st.startL = entry(26312);
        if (st.endL) *st.endL = entry(26313);
        if (st.startR) *st.startR = entry(26314);
        if (st.endR) *st.endR = entry(26315);
        if (st.numReq) *st.numReq = 0;
        if (st.numPrio) *st.numPrio = 0;
        if (st.memUsed) *st.memUsed = 0;
        if (st.chanErr) *st.chanErr = -1;
        if (st.bigModel) *st.bigModel = 0;
        if (st.channel) {
            std::memset(st.channel, 0, 0x130);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 16; ++i)
                    put<int>(st.channel + ch * 0x98, i * 4, -1);
        }
    }
    // Batch54 mode 11: repeat-sector ped heads +
    // pCurrentRenderLink (TU statics, see header).
    bool mode11Installed = false;
    unsigned char* repeatSectors[2] = {nullptr, nullptr};
    void** curRenderLink[2] = {nullptr, nullptr};
    void* curRenderSaved[2] = {nullptr, nullptr};
    void installMode11(dt::Ctx& c) {
        installMode10(c);
        if (mode11Installed) return;
        mode11Installed = true;
        repeatSectors[0] = c.orig<unsigned char*>(
            "_ZN6CWorld17ms_aRepeatSectorsE");
        repeatSectors[1] = c.rev<unsigned char*>(
            "_ZN6CWorld17ms_aRepeatSectorsE");
        if (origBase)
            curRenderLink[0] = reinterpret_cast<void**>(
                origBase + 0x972E98);
        curRenderLink[1] =
            c.rev<void**>("_ZL18pCurrentRenderLink");
        for (int i = 0; i < 2; ++i)
            if (curRenderLink[i])
                curRenderSaved[i] = *curRenderLink[i];
    }
    void seedMode11Side(int side) {
        seedMode10Side(side);
        StreamPtrs& st = stream[side];
        if (st.info) { // SetModelIsDeletable(25574)
            unsigned char* e = st.info + 25574 * 0x14;
            std::memset(e, 0, 0x14);
            put<int16_t>(e, 0, -1);
            put<int16_t>(e, 2, -1);
            put<int16_t>(e, 4, -1);
        }
        if (curRenderLink[side])
            *curRenderLink[side] = nullptr;
        if (repeatSectors[side]) {
            // Ped-list heads (list 1 at +8) of the repeat
            // sectors covering the fixture positions
            // (sector 59..60 on both axes).
            for (int idx : {0x3B, 0x3C, 0xBB, 0xBC})
                put<void*>(repeatSectors[side],
                           idx * 0x18 + 8, nullptr);
        }
    }
    // Batch56 mode 13: cop model 283 loaded so
    // GetDefaultCopModel does not return -1.
    void seedMode13Side(int side) {
        seedMode11Side(side);
        StreamPtrs& st = stream[side];
        if (!st.info) return;
        unsigned char* e = st.info + 283 * 0x14;
        std::memset(e, 0, 0x14);
        put<int16_t>(e, 0, -1);
        put<int16_t>(e, 2, -1);
        put<int16_t>(e, 4, -1);
        e[0x10] = 1; // STREAMING_STATUS_LOADED
    }
    // Batch57 mode 14: every model the remaining
    // ctor iterations can name is loaded (small
    // civilian/emergency/cop-default models and the
    // cop family), not just 283.
    void seedMode14Side(int side) {
        seedMode13Side(side);
        StreamPtrs& st = stream[side];
        if (!st.info) return;
        for (int idx : {0, 1, 2, 283, 284, 285, 286, 287}) {
            unsigned char* e = st.info + idx * 0x14;
            std::memset(e, 0, 0x14);
            put<int16_t>(e, 0, -1);
            put<int16_t>(e, 2, -1);
            put<int16_t>(e, 4, -1);
            e[0x10] = 1; // STREAMING_STATUS_LOADED
        }
    }
    // Batch58 mode 15: matrixModule globalsOffset
    // (orig+0x89A870; vectorModule at +0x89A970 was
    // seeded mode 10, matrix never was) and the
    // CdStream channel/queue state (gpReadInfo
    // orig+0x8EAA18, gNumChannels +0x8EAA10,
    // gChannelRequestQ +0x8EAA20, cdSemaphore
    // +0x8EAA08; rev statics split .0-.3 for the
    // queue). Semaphores/mutexes are created once
    // per side through that side's own OS layer.
    bool mode15Installed = false;
    int32_t* matOff[2] = {nullptr, nullptr};
    int32_t* texOff[2] = {nullptr, nullptr};
    unsigned char* cdImageNames[2] = {nullptr, nullptr};
    struct CdPtrs {
        void** gpReadInfo = nullptr;
        int* numChannels = nullptr;
        void** qMem = nullptr;
        int* qFirst = nullptr;
        int* qLast = nullptr;
        int* qSize = nullptr;
        void** cdSem = nullptr;
        void* sem[2] = {nullptr, nullptr};
        void* mutex[2] = {nullptr, nullptr};
        void* mainSem = nullptr;
    } cd[2];
    void installMode15(dt::Ctx& c) {
        installMode11(c);
        if (mode15Installed) return;
        mode15Installed = true;
        if (origBase)
            matOff[0] = reinterpret_cast<int32_t*>(
                origBase + 0x89A870);
        matOff[1] = c.rev<int32_t*>("_ZL12matrixModule.0");
        if (!matOff[1])
            matOff[1] = c.rev<int32_t*>("_ZL12matrixModule");
        if (origBase)
            texOff[0] = reinterpret_cast<int32_t*>(
                origBase + 0x89A760);
        texOff[1] = c.rev<int32_t*>("_ZL13textureModule.0");
        if (!texOff[1])
            texOff[1] = c.rev<int32_t*>("_ZL13textureModule");
        if (origBase)
            cdImageNames[0] = reinterpret_cast<
                unsigned char*>(origBase + 0x8EA208);
        cdImageNames[1] =
            c.rev<unsigned char*>("gCdImageNames");
        using SemFn = void* (*)();
        using MutexFn = void* (*)(const char*);
        for (int side = 0; side < 2; ++side) {
            CdPtrs& d = cd[side];
            if (side == 0 && origBase) {
                d.gpReadInfo = reinterpret_cast<void**>(
                    origBase + 0x8EAA18);
                d.numChannels = reinterpret_cast<int*>(
                    origBase + 0x8EAA10);
                unsigned char* q = reinterpret_cast<
                    unsigned char*>(origBase + 0x8EAA20);
                d.qMem = reinterpret_cast<void**>(q);
                d.qFirst = reinterpret_cast<int*>(q + 8);
                d.qLast = reinterpret_cast<int*>(q + 0xC);
                d.qSize = reinterpret_cast<int*>(q + 0x10);
                d.cdSem = reinterpret_cast<void**>(
                    origBase + 0x8EAA08);
            } else if (side == 1) {
                d.gpReadInfo =
                    c.rev<void**>("_ZL10gpReadInfo");
                d.numChannels =
                    c.rev<int*>("_ZL12gNumChannels");
                d.qMem = c.rev<void**>(
                    "_ZL16gChannelRequestQ.0");
                d.qFirst = c.rev<int*>(
                    "_ZL16gChannelRequestQ.1");
                d.qLast = c.rev<int*>(
                    "_ZL16gChannelRequestQ.2");
                d.qSize = c.rev<int*>(
                    "_ZL16gChannelRequestQ.3");
                d.cdSem = c.rev<void**>("cdSemaphore");
            }
            SemFn semFn = reinterpret_cast<SemFn>(
                side == 0
                    ? c.origFn("_Z18OS_SemaphoreCreatev")
                    : c.revFn("_Z18OS_SemaphoreCreatev"));
            MutexFn mutexFn = reinterpret_cast<MutexFn>(
                side == 0
                    ? c.origFn("_Z14OS_MutexCreatePKc")
                    : c.revFn("_Z14OS_MutexCreatePKc"));
            if (semFn) {
                d.mainSem = semFn();
                d.sem[0] = semFn();
                d.sem[1] = semFn();
            }
            if (mutexFn) {
                d.mutex[0] = mutexFn(nullptr);
                d.mutex[1] = mutexFn(nullptr);
            }
            using PostFn = void (*)(void*);
            PostFn postFn = reinterpret_cast<PostFn>(
                side == 0
                    ? c.origFn("_Z16OS_SemaphorePostPv")
                    : c.revFn("_Z16OS_SemaphorePostPv"));
            g_cdRealPost[side] = postFn;
            g_cdMainSem[side] = d.mainSem;
            g_cdQFirst[side] = d.qFirst;
            g_cdQLast[side] = d.qLast;
            if (postFn) {
                patchGot(reinterpret_cast<void*>(postFn),
                         "_Z16OS_SemaphorePostPv",
                         reinterpret_cast<void*>(
                             &fakeCdSemaphorePost));
                // Rev PLT relocations carry the rev_
                // prefix; without this the rev
                // CdStreamRead post never completes
                // the channels and CdStreamSync
                // blocks forever (qemu futex wait).
                patchGot(reinterpret_cast<void*>(postFn),
                         "rev__Z16OS_SemaphorePostPv",
                         reinterpret_cast<void*>(
                             &fakeCdSemaphorePost));
            }
        }
    }
    void seedMode15Side(int side) {
        seedMode14Side(side);
        if (matOff[side]) *matOff[side] = 0x340;
        if (texOff[side]) *texOff[side] = 0x380;
        // Cd image names: ConvertBufferToObject
        // strcpy's gCdImageNames[imageId], strips the
        // extension and passes strchr(name,'\\')+1
        // to SetCurrentTxd with no null check; the
        // empty BSS name made that pointer 1.
        if (cdImageNames[side])
            for (int j = 0; j < 32; ++j)
                std::memcpy(cdImageNames[side] + j * 64,
                            "texdb\\player.img", 17);
        Side& s = side == 0 ? o : r;
        CdPtrs& d = cd[side];
        unsigned char* chans = s.objBuf + 0x11500;
        g_cdChans[side] = chans;
        std::memset(chans, 0, 2 * 0x30);
        for (int j = 0; j < 2; ++j) {
            put<void*>(chans + j * 0x30, 0x18, d.sem[j]);
            put<void*>(chans + j * 0x30, 0x20, d.mutex[j]);
        }
        if (d.gpReadInfo) *d.gpReadInfo = chans;
        if (d.numChannels) *d.numChannels = 2;
        unsigned char* qmem = s.objBuf + 0x11580;
        std::memset(qmem, 0, 3 * 4);
        if (d.qMem) *d.qMem = qmem;
        if (d.qFirst) *d.qFirst = 0;
        if (d.qLast) *d.qLast = 0;
        if (d.qSize) *d.qSize = 3;
        if (d.cdSem) *d.cdSem = d.mainSem;
    }
    void installGlobals(dt::Ctx& c) {
        octVtO = c.origFn("_ZTV11COctTreeBase");
        octVtR = c.revFn("_ZTV11COctTreeBase");
        octVt2O = c.origFn("_ZTV12COctTreeBase");
        octVt2R = c.revFn("_ZTV12COctTreeBase");
        engSlotO = c.orig<void**>("RwEngineInstance");
        engSlotR = c.rev<void**>("RwEngineInstance");
        if (engSlotO) engSavedO = *engSlotO;
        if (engSlotR) engSavedR = *engSlotR;
        if (void* gn = c.revFn("_Z16GetFrameNodeNameP7RwFrame")) {
            const uint32_t* ins =
                static_cast<const uint32_t*>(gn);
            // adrp x8, immhi:immlo (page), ldr w8,[x8,#imm12]
            if ((ins[0] & 0x9F00001Fu) == 0x90000008u &&
                (ins[1] & 0xFFC003FFu) == 0xB9400108u) {
                const int64_t page =
                    static_cast<int64_t>(
                        ((ins[0] >> 3) & 0x1FFFFC) |
                        ((ins[0] >> 29) & 3))
                    << 43 >> 31; // sign-extended page offset
                revPluginOffset = reinterpret_cast<unsigned char*>(
                    (reinterpret_cast<uintptr_t>(gn) &
                     ~static_cast<uintptr_t>(0xFFF)) +
                    static_cast<uintptr_t>(page) +
                    ((ins[1] >> 10) & 0xFFF) * 4);
            }
        }
        oldDescR = c.rev<unsigned char*>(
            "_ZL16gOldClothesState");
        void* anchor =
            c.origFn("_ZN15CClothesBuilder9AddColourEP6RwRGBA");
        Dl_info info{};
        if (anchor && dladdr(anchor, &info) && info.dli_fbase)
            origBase =
                reinterpret_cast<uintptr_t>(info.dli_fbase);
        if (origBase)
            oldDescO = reinterpret_cast<unsigned char*>(
                origBase + 0xC3EBA0);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            GlobSlot& g = globs[i];
            g.po = c.orig<unsigned char*>(kGlobs[i].sym);
            g.pr = c.rev<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = g.pr;
            if (!g.pr) g.pr = g.po;
            g.off = globBytes;
            globBytes += (kGlobs[i].size + 7) & ~7;
            if (g.po) std::memcpy(globSavedO + g.off, g.po, kGlobs[i].size);
            if (g.pr) std::memcpy(globSavedR + g.off, g.pr, kGlobs[i].size);
        }
    }
    void seedGlobals(bool origSide, int iter, Side& s) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (kGlobs[i].seed == 56 && curMode < 5)
                continue; // batch48: mode-5-only glob
            if (kGlobs[i].seed >= 57 && curMode < 6)
                continue; // batch49: mode-6-only glob
            if (kGlobs[i].seed >= 63 && curMode < 8)
                continue; // batch51: mode-8-only glob
            if (kGlobs[i].seed >= 72 && curMode < 9)
                continue; // batch52: mode-9-only glob
            if (kGlobs[i].seed >= 75 && curMode < 10)
                continue; // batch53: mode-10-only glob
            if (kGlobs[i].seed >= 81 && curMode < 11)
                continue; // batch54: mode-11-only glob
            if (kGlobs[i].seed >= 85 && curMode < 12)
                continue; // batch55: mode-12-only glob
            if (kGlobs[i].seed >= 86 && curMode < 13)
                continue; // batch56: mode-13-only glob
            if (kGlobs[i].seed >= 88 && curMode < 14)
                continue; // batch57: mode-14-only glob
            if (curMode >= 14 && kGlobs[i].seed >= 88) {
                if (!p) continue;
                if (kGlobs[i].seed == 88) {
                    // No cheat active: the CPed ctor
                    // acquaintance/event branch stays off
                    // instead of reading stale BSS.
                    std::memset(p, 0, kGlobs[i].size);
                } else if (kGlobs[i].seed == 89) {
                    // RpHAnimAtomicGlobals: frame plugin
                    // slot after RwFrame (0xC8) + node
                    // name (0x18); dummy free-list storage
                    // in the objBuf tail (fake alloc
                    // ignores it).
                    std::memset(p, 0, kGlobs[i].size);
                    put<int>(p, 0, 0xE0);
                    put<void*>(p, 8, s.objBuf + 0x10C00);
                } else if (!std::strcmp(
                               kGlobs[i].sym,
                               "_ZN18CVisibilityPlugins20ms_"
                               "atomicPluginOffsetE")) {
                    put<int>(p, 0, 0xB0); // after skin slot
                } else {
                    put<int>(p, 0, 0xF0); // after HAnim slot
                }
                continue;
            }
            if (curMode >= 13 && kGlobs[i].seed == 86) {
                // gMatrixList Init shape: sentinel pairs
                // + 8 free store links (objBuf tail,
                // past the mode-12 hierarchy matrices);
                // fixture matBuf linked into list2 so
                // ~CPlaceable can unlink it.
                if (!p) continue;
                std::memset(p, 0, 0x278);
                unsigned char* store = s.objBuf + 0x10800;
                std::memset(store, 0, 8 * 0x68);
                auto link = [&](unsigned char* at, int off,
                                void* v) { put<void*>(at, off, v); };
                link(p, 0x60, p + 0x68);   // first1.next
                link(p, 0x68 + 0x58, p);   // last1.prev
                link(p, 0xD0 + 0x60, s.matBuf); // first2.next
                link(p, 0x138 + 0x58, s.matBuf); // last2.prev
                link(s.matBuf, 0x50, s.objBuf); // pPlaceable
                link(s.matBuf, 0x58, p + 0xD0);
                link(s.matBuf, 0x60, p + 0x138);
                link(p, 0x1A0 + 0x60, store); // freeFirst.next
                link(p, 0x208 + 0x58, store + 7 * 0x68);
                link(p, 0x270, store);     // m_pStore
                for (int j = 0; j < 8; ++j) {
                    unsigned char* l = store + j * 0x68;
                    link(l, 0x58,
                         j == 0 ? static_cast<void*>(p + 0x1A0)
                                : static_cast<void*>(l - 0x68));
                    link(l, 0x60,
                         j == 7 ? static_cast<void*>(p + 0x208)
                                : static_cast<void*>(l + 0x68));
                }
                continue;
            }
            if (curMode >= 13 && kGlobs[i].seed == 87) {
                // Clump visibility info after the 0x58
                // clump struct; alpha at +0x5C.
                if (p) put<int>(p, 0, 0x58);
                continue;
            }
            if (curMode >= 12 && kGlobs[i].seed == 85) {
                if (p) {
                    std::memset(p, 0, kGlobs[i].size);
                    p[1] = 1; // effects loading disabled
                }
                continue;
            }
            if (curMode >= 11 && kGlobs[i].seed >= 81 &&
                kGlobs[i].seed < 85) {
                // Batch54 mode 11 (variant _w): see header.
                if (!p) continue;
                if (kGlobs[i].seed == 81) {
                    // ms_rwObjectInstances Init2 shape:
                    // sentinels + 8 free store links.
                    std::memset(p, 0, 0x68);
                    unsigned char* store = s.objBuf + 0xF000;
                    std::memset(store, 0, 8 * 0x18);
                    put<void*>(p, 0x10, p + 0x18); // first.next
                    put<void*>(p, 0x20, p);        // last.prev
                    put<void*>(p, 0x40, store);    // freeFirst.next
                    put<void*>(p, 0x50, store + 7 * 0x18);
                    put<void*>(p, 0x60, store);    // m_pStore
                    for (int j = 0; j < 8; ++j) {
                        unsigned char* link = store + j * 0x18;
                        put<void*>(link, 8,
                                   j == 0 ? static_cast<void*>(p + 0x30)
                                          : static_cast<void*>(link - 0x18));
                        put<void*>(link, 0x10,
                                   j == 7 ? static_cast<void*>(p + 0x48)
                                          : static_cast<void*>(link + 0x18));
                    }
                } else {
                    std::memset(p, 0, kGlobs[i].size);
                }
                continue;
            }
            if (curMode >= 10) {
                // Batch53 mode 10 (variant _u): see header.
                if (kGlobs[i].seed == 74 ||
                    kGlobs[i].seed == 78) {
                    if (!p) continue;
                    // Batch58 mode 15: list data + name
                    // move out of the association
                    // fixture alias (aux+0x1280).
                    unsigned char* data =
                        curMode >= 15
                            ? s.objBuf +
                                  (kGlobs[i].seed == 74
                                       ? 0x11400
                                       : 0x11440)
                            : kGlobs[i].seed == 74
                                  ? s.auxBuf + 0x12C0
                                  : s.auxBuf + 0x1240;
                    std::memset(data, 0, 0x40);
                    std::memcpy(s.auxBuf + 0x12E0, "player", 7);
                    if (curMode >= 15)
                        std::memcpy(s.objBuf + 0x11480,
                                    "player", 7);
                    put<void*>(data, 0, s.objBuf + 0xA000);
                    put<int>(p, 0, 8);  // capacity
                    put<int>(p, 4, 1);  // count
                    put<void*>(p, 8, data);
                    continue;
                }
                if (kGlobs[i].seed == 79) { // renderQueue
                    if (p) put<void*>(p, 0, s.objBuf + 0xB000);
                    continue;
                }
                if (kGlobs[i].seed >= 75) {
                    if (p) std::memset(p, 0, kGlobs[i].size);
                    continue;
                }
            }
            if (curMode >= 9) {
                // Batch52 mode 9 (variant _t): see header.
                const char* sym9 = kGlobs[i].sym;
                if (kGlobs[i].seed == 60) {
                    if (p) std::memset(p, 0, kGlobs[i].size);
                    continue;
                }
                if (kGlobs[i].seed == 63) {
                    if (!p) continue;
                    if (!std::strcmp(sym9, "BasePath"))
                        put<void*>(p, 0, s.auxBuf + 0x1200);
                    else if (!std::strcmp(
                                 sym9, "StorageRootBuffer") &&
                             ensureSandbox())
                        std::snprintf(
                            reinterpret_cast<char*>(p), 0x200,
                            "%s/", g_sandbox);
                    else
                        std::memset(p, 0, kGlobs[i].size);
                    continue;
                }
                if (kGlobs[i].seed == 67) { // CFont::Details
                    if (!p) continue;
                    std::memset(p, 0, kGlobs[i].size);
                    p[0] = p[1] = p[2] = p[3] = 255;
                    put<float>(p, 0x04, 0.54f);
                    put<float>(p, 0x08, 1.0f);
                    put<float>(p, 0x10, 1920.0f);
                    p[0x1D] = 1;
                    put<float>(p, 0x20, 255.0f);
                    p[0x24] = p[0x25] = p[0x26] = p[0x27] = 128;
                    put<float>(p, 0x28, 1920.0f);
                    put<float>(p, 0x2C, 1920.0f);
                    p[0x3A] = 255;
                    continue;
                }
                if (kGlobs[i].seed == 72) { // RenderState
                    if (!p) continue;
                    std::memset(p, 0, kGlobs[i].size);
                    put<float>(p, 0x08, 0.54f);
                    put<float>(p, 0x0C, 1.0f);
                    p[0x14] = p[0x15] = p[0x16] = p[0x17] = 255;
                    put<float>(p, 0x18, 1920.0f);
                    put<float>(p, 0x1C, 1920.0f);
                    p[0x24] = 1;
                    put<int16_t>(p, 0x2C, -1);
                    continue;
                }
                if (kGlobs[i].seed == 73) { // Sprite/PS2Sprite
                    if (!p) continue;
                    for (int j = 0;
                         j * 8 < kGlobs[i].size; ++j)
                        put<void*>(p, j * 8,
                                   s.auxBuf + 0x2000);
                    continue;
                }
                if (kGlobs[i].seed == 74) { // registered DBs
                    if (!p) continue;
                    std::memset(s.auxBuf + 0x12C0, 0, 0xC0);
                    std::memcpy(s.auxBuf + 0x12E0, "player", 7);
                    put<void*>(s.auxBuf + 0x1300, 0x08,
                               s.auxBuf + 0x12E0); // db name
                    put<void*>(s.auxBuf + 0x12C0, 0,
                               s.auxBuf + 0x1300); // data[0]
                    put<int>(p, 0, 8);  // capacity
                    put<int>(p, 4, 1);  // count
                    put<void*>(p, 8, s.auxBuf + 0x12C0);
                    continue;
                }
            }
            if (curMode >= 8) {
                // Batch51 mode 8 (variant _s): see header.
                const char* sym = kGlobs[i].sym;
                if (kGlobs[i].seed == 60) {
                    if (!p) continue;
                    if (!std::strcmp(
                            sym,
                            "_ZN8CFileMgr12fileDataAreaE")) {
                        put<int>(p, 0, 0);
                    } else if (ensureSandbox()) {
                        std::snprintf(
                            reinterpret_cast<char*>(p), 0x80,
                            "%s/", g_sandbox);
                    } else {
                        std::memset(p, 0, kGlobs[i].size);
                    }
                    continue;
                }
                if (kGlobs[i].seed == 63) {
                    if (!p) continue;
                    if (!std::strcmp(sym, "BasePath"))
                        put<void*>(p, 0, s.auxBuf + 0x1180);
                    else
                        std::memset(p, 0, kGlobs[i].size);
                    continue;
                }
                if (kGlobs[i].seed == 64) { // txd pool
                    if (p && curMode >= 15) {
                        // Real pool shape: storage is the
                        // TxdDef array (slot 0 = the
                        // fixture txdDef at aux+0x11A0,
                        // stride 0x40), flags array
                        // non-null (SetCurrentTxd reads
                        // flags[txdId] sign; it was null
                        // and faulted in ConvertBuffer-
                        // ToObject on the cutscene path).
                        std::memset(s.objBuf + 0x11600, 0,
                                    0x100);
                        unsigned char* pool =
                            s.objBuf + 0x11680;
                        std::memset(pool, 0, 0x20);
                        put<void*>(pool, 0,
                                   s.auxBuf + 0x11A0);
                        put<void*>(pool, 8,
                                   s.objBuf + 0x11600);
                        put<int>(pool, 0x10, 16); // size
                        put<int>(pool, 0x14, 1);  // freeIndex
                        put<void*>(p, 0, pool);
                    } else if (p) {
                        put<void*>(p, 0, s.auxBuf + 0x1190);
                    }
                    continue;
                }
                if (kGlobs[i].seed >= 65 &&
                    kGlobs[i].seed <= 67) {
                    if (p) std::memset(p, 0, kGlobs[i].size);
                    if (curMode >= 14 && p &&
                        kGlobs[i].seed == 65) {
                        // aWeaponInfo entries the ctor
                        // path touches (unarmed/nightstick/
                        // pistol, stride 0x70): no weapon
                        // model (-1, not model 0) and real
                        // slots, so GiveWeapon does not
                        // AddWeaponModel(0).
                        static const int kSlot[3] = {0, 1, 2};
                        static const int kType[3] = {0, 3, 22};
                        for (int j = 0; j < 3; ++j) {
                            unsigned char* w =
                                p + kType[j] * 0x70;
                            put<float>(w, 0x04, 1.0f);
                            put<float>(w, 0x08, 1.0f);
                            put<int>(w, 0x0C, -1); // modelId
                            put<int>(w, 0x10, -1); // modelId2
                            put<int>(w, 0x14, kSlot[j]);
                        }
                        if (curMode >= 15) {
                            // Cop ctor iterations also
                            // give MP5/AK-class weapons
                            // (types 28/31); their model
                            // lanes were 0, so AddWeapon-
                            // Model(0) aliased the ped
                            // clump as the weapon clump
                            // and RemoveWeaponModel
                            // RemoveRef'd a pattern lane
                            // through GetClumpModelInfo.
                            // No weapon model exists in
                            // the fixture: every entry
                            // gets model/model2 -1.
                            for (int j = 0;
                                 j * 0x70 + 0x70 <=
                                 kGlobs[i].size;
                                 ++j) {
                                unsigned char* w =
                                    p + j * 0x70;
                                put<int>(w, 0x0C, -1);
                                put<int>(w, 0x10, -1);
                            }
                        }
                    }
                    continue;
                }
                if (kGlobs[i].seed == 68) { // Scene
                    if (!p) continue;
                    std::memset(p, 0, kGlobs[i].size);
                    put<void*>(p, 8, s.auxBuf + 0x11C0);
                    continue;
                }
                if (kGlobs[i].seed == 69) {
                    if (!p) continue;
                    if (curMode >= 14) {
                        // Dedicated buffer: the aux+0x2000
                        // view aliases palette/verts and
                        // the stream write overran the aux
                        // fixture tail.
                        std::memset(g_streamBuffer, 0,
                                    sizeof g_streamBuffer);
                        put<void*>(p, 0, g_streamBuffer);
                        if (curMode >= 15) {
                            // Both channels share the
                            // buffer (fake CdStream
                            // completion is sequential;
                            // channel 1 takes the first
                            // request and its buffer was
                            // null). Chunk headers: a
                            // clump chunk (0x10) whose
                            // struct chunk (1) carries a
                            // bad version, so
                            // RpClumpStreamRead returns
                            // null and LoadClumpFile /
                            // ConvertBufferToObject take
                            // their clean fail path
                            // (RemoveModel + re-request,
                            // bounded by LoadAll
                            // attempts) instead of
                            // FindChunk walking a zero
                            // buffer past its end.
                            uint32_t* w =
                                reinterpret_cast<uint32_t*>(
                                    g_streamBuffer);
                            w[0] = 0x10;     // clump
                            w[1] = 12;       // length
                            w[2] = 0x34000;  // version
                            w[3] = 1;        // struct
                            w[4] = 0;        // length
                            w[5] = 0;        // bad version
                            put<void*>(p, 8, g_streamBuffer);
                            continue;
                        }
                    } else {
                        put<void*>(p, 0, s.auxBuf + 0x2000);
                    }
                    put<void*>(p, 8, nullptr);
                    continue;
                }
                if (kGlobs[i].seed == 70) {
                    if (p)
                        put<int>(p, 0, curMode >= 14 ? 0x20 : 1);
                    continue;
                }
                if (kGlobs[i].seed == 71) {
                    unsigned char* t =
                        origSide ? oldDescO : oldDescR;
                    if (t) std::memset(t, 0, 0x78);
                    continue;
                }
            }
            if (curMode >= 6 && origSide && origBase &&
                kGlobs[i].seed == 61)
                p = reinterpret_cast<unsigned char*>(origBase +
                                                     0xC885C0);
            if (kGlobs[i].seed >= 57 && curMode < 6)
                continue; // batch49: mode-6-only glob
            if (curMode >= 6) {
                // Batch49 mode 6 (variant _q): see header.
                const char* sym = kGlobs[i].sym;
                if (kGlobs[i].seed == 57) {
                    // _rpSkinGlobals: atomic hierarchy /
                    // geometry skin plugin offsets.
                    if (!p) continue;
                    std::memset(p, 0, kGlobs[i].size);
                    put<int>(p, 4, 0xA8);
                    put<int>(p, 8, 0xA8);
                    continue;
                }
                if (kGlobs[i].seed == 58) { // ClumpOffset
                    if (p) put<int>(p, 0, 0x300);
                    continue;
                }
                if (kGlobs[i].seed == 59 ||
                    kGlobs[i].seed == 60) {
                    if (p) std::memset(p, 0, kGlobs[i].size);
                    continue;
                }
                if (kGlobs[i].seed == 61) {
                    // Node-name plugin offset: original
                    // storage is a TU static at .bss
                    // 0xC885C0 (disasm GetFrameNodeName);
                    // reversed resolves by name.
                    unsigned char* t = origSide
                        ? (origBase ? reinterpret_cast<unsigned char*>(
                                          origBase + 0xC885C0)
                                    : nullptr)
                        : revPluginOffset;
                    if (t)
                        put<int>(t, 0,
                                 curMode >= 13 ? 0xC8 : 0xB0);
                    continue;
                }
                if (kGlobs[i].seed == 62) { // pNastyClump
                    if (p) put<void*>(p, 0, s.clumpBuf);
                    continue;
                }
                if (!std::strcmp(sym,
                                 "_ZN10CPedGroups15ms_activeGroupsE")) {
                    // Placer: all groups claimed, AddGroup
                    // fails. PedGroups::Process: none.
                    if (!p) continue;
                    std::memset(p, 0, kGlobs[i].size);
                    if (std::strstr(curSym, "CPedGroupPlacer"))
                        std::memset(p, 1, 8);
                    continue;
                }
                if (!std::strcmp(
                        sym, "_ZN19CDecisionMakerTypes11m_bIsActiveE") &&
                    (std::strstr(curSym, "RemoveDecisionMaker") ||
                     std::strstr(curSym, "UnloadDecisionMaker"))) {
                    if (p) std::memset(p, 0, kGlobs[i].size);
                    continue;
                }
            }
            if (curMode >= 5) {
                // Batch48 mode 5 (variant _z): see header.
                const char* sym = kGlobs[i].sym;
                if (!p) continue;
                if (!std::strcmp(sym,
                                 "_ZN9CPopCycle16m_nPercTypeGroupE")) {
                    // Proper perc row: PickGroup cumulative
                    // loop terminates inside the table.
                    std::memset(p, 0, kGlobs[i].size);
                    p[0] = p[1] = p[2] = p[3] = 25;
                    continue;
                }
                if (!std::strcmp(
                        sym,
                        "_ZN9CPopCycle19m_nCurrentTimeIndexE") ||
                    !std::strcmp(
                        sym,
                        "_ZN9CPopCycle20m_nCurrentTimeOfWeekE") ||
                    !std::strcmp(
                        sym, "_ZN9CPopCycle18m_nCurrentZoneTypeE")) {
                    put<int>(p, 0, 0);
                    continue;
                }
                if (!std::strcmp(sym,
                                 "_ZN8CPedType13ms_apPedTypesE") ||
                    !std::strcmp(sym,
                                 "_ZN9CPedStats13ms_apPedStatsE")) {
                    // Heap array: Shutdown delete[] must not
                    // free fixture storage. Snapshot lane
                    // excluded in mode>=5 (dangling after
                    // delete[]).
                    // Batch49 mode 6: leave the new[]
                    // cookie slot at heap-8 (Shutdown
                    // delete[] frees ptr-8, disasm
                    // 0x5C077C; plain calloc aborted).
                    // Batch50: only ms_apPedTypes carries
                    // the new[] cookie (see header (3));
                    // ms_apPedStats is trivial both sides.
                    const bool cookie =
                        curMode >= 6 &&
                        !std::strcmp(
                            sym, "_ZN8CPedType13ms_apPedTypesE");
                    unsigned char* heap =
                        static_cast<unsigned char*>(
                            std::calloc(1, 0x1008)) +
                        (cookie ? 8 : 0);
                    if (cookie) put<int>(heap, -8, 32);
                    for (int j = 0; j < 64; ++j) {
                        put<int>(heap, j * 4, j % 5);
                        put<float>(heap, 0x100 + j * 4,
                                   1.0f + j);
                    }
                    put<void*>(p, 0, heap);
                    continue;
                }
                if (kGlobs[i].seed == 56) {
                    std::memset(p, 0, kGlobs[i].size);
                    for (int j = 0; j < 8; ++j) {
                        put<float>(p, j * 8, 0.5f * j);
                        put<float>(p, j * 8 + 4, -0.5f * j);
                        put<float>(p, 0x40 + j * 8, 0.25f * j);
                        put<float>(p, 0x40 + j * 8 + 4,
                                   -0.25f * j);
                    }
                    put<float>(p, 0x80, 1.0f); // m_fScale
                    continue;
                }
            }
            if (curMode >= 4) {
                // Batch45: original TU statics do not resolve
                // by name (po aliased the reversed storage);
                // seed the real storage at base + symtab
                // offset. The pool is seeded by calling each
                // side's COctTree::InitPool in runEntry (the
                // reversed pool symbol is split, unresolvable).
                const char* sym = kGlobs[i].sym;
                if (!std::strcmp(sym, "_ZL8gOctTree")) {
                    unsigned char* t = origSide
                        ? (origBase ? reinterpret_cast<unsigned char*>(
                                          origBase + 0xC3EC18)
                                    : nullptr)
                        : globs[i].pr;
                    if (!t) continue;
                    std::memset(t, 0, 0x38);
                    void* vt = origSide ? octVt2O : octVt2R;
                    put<void*>(t, 0,
                               vt ? static_cast<unsigned char*>(vt) +
                                        0x10
                                  : static_cast<void*>(
                                        g_genericVtable));
                    put<int>(t, 8, 1); // cc
                    t[0xC] = 1;        // leaf
                    for (int j = 0; j < 8; ++j)
                        put<int16_t>(t, 0xE + j * 2, -1);
                    put<int>(t, 0x20, 128);
                    put<int>(t, 0x24, 64);
                    put<int>(t, 0x28, 32);
                    put<int>(t, 0x2C, 256); // noOfColsLeft
                    continue;
                }
                if (!std::strcmp(sym, "_ZL13gOctTreePool"))
                    continue; // InitPool-seeded; not snapshotted
                if (curMode >= 15 && origSide && origBase &&
                    (!std::strcmp(sym,
                                  "_ZL15gPlayerImageDir") ||
                     !std::strcmp(sym,
                                  "_ZL15directoryBuffer"))) {
                    // Batch58: orig TU statics (symtab
                    // 0xC3EC50 / 0xC3F170) do not resolve
                    // by name; po aliased rev storage, so
                    // orig LoadCdDirectory wrote its own
                    // directory while seed/snapshot read
                    // the rev one (glob diff @gPlayer-
                    // ImageDir once both sides complete).
                    unsigned char* t =
                        reinterpret_cast<unsigned char*>(
                            origBase +
                            (!std::strcmp(
                                 sym, "_ZL15gPlayerImageDir")
                                 ? 0xC3EC50
                                 : 0xC3F170));
                    std::memset(t, 0,
                                !std::strcmp(
                                    sym,
                                    "_ZL15gPlayerImageDir")
                                    ? 0x18
                                    : 0x44C0);
                    continue;
                }
                if (!std::strcmp(sym, "_ZL15directoryBuffer")) {
                    // Batch46 TERAMATI: kGlobs size 0x4520
                    // overruns the real symbol (0x44c0 in
                    // both libs); reversed storage ends
                    // exactly where rev gOctTree begins, so
                    // the generic memset re-zeroed the tree
                    // seeded above (vtable/cc/leaf/children/
                    // noOfColsLeft all lost -> oct-tree _y
                    // crash/fail). Mode>=4 only: base/_v
                    // seeding and snapshot offsets unchanged.
                    if (p) std::memset(p, 0, 0x44c0);
                    continue;
                }
                if (!std::strcmp(sym, "_ZL12octReducible") ||
                    !std::strcmp(sym, "_ZL9octNumber")) {
                    unsigned char* t = origSide
                        ? (origBase ? reinterpret_cast<unsigned char*>(
                                          origBase +
                                          (!std::strcmp(
                                               sym,
                                               "_ZL12octReducible")
                                               ? 0xC43660
                                               : 0xC43658))
                                    : nullptr)
                        : globs[i].pr;
                    if (t) std::memset(t, 0, kGlobs[i].size);
                    continue;
                }
            }
            if (!p) continue;
            std::memset(p, 0, kGlobs[i].size);
            switch (kGlobs[i].seed) {
            case 1: put<float>(p, 0, 1.0f); break;
            case 2: put<int>(p, 0, -1); break;
            case 3: put<int>(p, 0, 25); break;
            case 4: put<int>(p, 0, 40); break;
            case 5: put<int>(p, 0, 6); break;
            case 6: put<uint16_t>(p, 0, 10000); break;
            case 7: put<uint16_t>(p, 0, 10); break;
            case 8: put<int>(p, 0, 1500); break;
            case 9: put<int>(p, 0, 3000); break;
            case 10: // TheCamera: identity matrix + pos at +0x970
                put<float>(p, 0x970, 1.0f);
                put<float>(p, 0x984, 1.0f);
                put<float>(p, 0x998, 1.0f);
                put<float>(p, 0x9A0, 10.0f + iter);
                put<float>(p, 0x9A4, 21.0f);
                put<float>(p, 0x9A8, 3.0f);
                break;
            case 11: { // CPedGroups::ms_groups[0]: leader = fixture ped
                put<void*>(p, 0, s.pedBuf);
                p[8] = static_cast<unsigned char>(iter & 1);
                put<void*>(p, 0x10, p);        // membership m_pPedGroup
                if (iter & 1) put<void*>(p, 0x18, s.pedBuf); // follower
                put<void*>(p, 0x18 + 7 * 8, s.pedBuf);       // leader
                put<float>(p, 0x58, 60.0f);    // m_fMaxSeparation
                put<void*>(p, 0x60, p);        // intelligence m_pPedGroup
                break;
            }
            case 12:
                put<float>(p, 0, 10.0f + iter);
                put<float>(p, 4, 20.0f);
                put<float>(p, 8, 3.0f);
                break;
            case 14: std::memset(p, 0xFF, kGlobs[i].size); break;
            case 20: // byte table, percent-like pattern
                for (int i = 0; i < kGlobs[i].size; ++i)
                    p[i] = static_cast<unsigned char>((i * 7 + iter) % 50);
                break;
            case 21: put<float>(p, 0, 25.0f); break;
            case 23: put<void*>(p, 0, s.objBuf); break;
            case 26: // oct-tree pool over aux storage
                put<void*>(p, 0, s.auxBuf + 0x3800);
                put<void*>(p, 8, s.auxBuf + 0x3B00);
                put<int>(p, 0x10, 16);
                put<int>(p, 0x14, 1);
                break;
            case 27: { // palette oct tree (real vtable per side)
                void* vt = origSide ? octVtO : octVtR;
                put<void*>(p, 0, vt ? static_cast<unsigned char*>(vt) + 0x10
                                    : static_cast<void*>(g_genericVtable));
                put<int>(p, 8, 1);      // cc
                p[0xC] = 1;             // leaf
                for (int j = 0; j < 8; ++j)
                    put<int16_t>(p, 0xE + j * 2, -1);
                put<int>(p, 0x20, 128); // red sum
                put<int>(p, 0x24, 64);
                put<int>(p, 0x28, 32);
                put<int>(p, 0x2C, 256); // noOfColsLeft
                break;
            }
            case 31: p[0] = 1; break;
            case 32: // gang info: model override -1, weapons small
                for (int j = 0; j < 10; ++j) {
                    p[j * 0x10] = 0xFF;
                    put<int>(p, j * 0x10 + 4, 1 + j);
                    put<int>(p, j * 0x10 + 8, 2 + j);
                }
                break;
            case 33: // scripted task records: vacant, first has ped
                for (int j = 0; j < 128; ++j)
                    put<int>(p, j * 0x28, -1);
                put<int>(p, 0, iter);
                put<void*>(p, 0x18, s.pedBuf);
                break;
            case 34: put<void*>(p, 0, s.auxBuf + 0x3600); break;
            case 35: put<void*>(p, 0, s.auxBuf + 0x3800); break;
            case 37: put<void*>(p, 0, s.auxBuf + 0xC80); break;
            case 38: put<int>(p, 0, iter % 12); break;
            case 39: put<int>(p, 0, iter & 1); break;
            case 40: put<void*>(p, 0, s.auxBuf + 0x3C00); break;
            case 41: put<float>(p, 0, 0.5f); break;
            case 42: put<float>(p, 0, 10.0f); break;
            case 43: // SArray<CTask*> over aux task lanes
                put<int>(p, 0, 8);
                put<int>(p, 4, 1);
                put<void*>(p, 8, s.auxBuf + 0x3080);
                break;
            case 44: // SArray<CVector> displacements
                put<int>(p, 0, 8);
                put<int>(p, 4, 4);
                put<void*>(p, 8, s.auxBuf + 0x3080);
                break;
            case 45: put<uint32_t>(p, 0, 0xFF); break;
            case 46: // interesting events global
                for (int j = 0; j < 8; ++j) {
                    put<int>(p, j * 0x10, j + 1);
                    put<void*>(p, j * 0x10 + 8, s.entBuf);
                }
                for (int j = 0; j < 29; ++j) {
                    p[0x80 + j] = static_cast<unsigned char>(j);
                    put<uint16_t>(p, 0x9E + j * 2, 1000);
                }
                p[0x14C] = 1;
                put<float>(p, 0x158, 50.0f);
                put<float>(p, 0x15C, 10.0f + iter);
                put<float>(p, 0x160, 20.0f);
                put<float>(p, 0x164, 3.0f);
                p[0x174] = 0xFF;
                break;
            case 47: // limb movement info limits
                for (int j = 0; j < 6; ++j)
                    put<float>(p, j * 4, 0.25f * (j + 1));
                break;
            case 48: put<float>(p, 0, 1.0f); break;
            case 49: put<float>(p, 4, 1.0f); break;
            case 50: put<float>(p, 8, 1.0f); break;
            case 51: put<float>(p, 0, 0.35f); break;
            case 52: put<float>(p, 0, 0.3f); break;
            case 53: put<float>(p, 0, 30.0f); break;
            case 54: put<float>(p, 0, 50.0f); break;
            case 55: // gBoneIndices rows (batch45 mode 4 only)
                if (curMode >= 4) {
                    put<int16_t>(p, 0, 5);
                    put<int16_t>(p, 2, 7);
                    put<int16_t>(p, 4, -1);
                    put<int16_t>(p, 0x80, 6);
                    put<int16_t>(p, 0x82, -1);
                    put<int16_t>(p, 0x100, 9);
                    put<int16_t>(p, 0x102, -1);
                }
                break;
            default: break;
            }
        }
    }
    void snapshotGlobals(bool origSide) {
        unsigned char* snap = origSide ? o.globSnap : r.globSnap;
        std::memset(snap, 0, sizeof o.globSnap);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (kGlobs[i].seed == 56 && curMode < 5)
                continue; // batch48: mode-5-only glob
            if (kGlobs[i].seed >= 57 && curMode < 6)
                continue; // batch49: mode-6-only glob
            if (kGlobs[i].seed >= 63 && curMode < 8)
                continue; // batch51: mode-8-only glob
            if (kGlobs[i].seed >= 72 && curMode < 9)
                continue; // batch52: mode-9-only glob
            if (kGlobs[i].seed >= 75 && curMode < 10)
                continue; // batch53: mode-10-only glob
            if (kGlobs[i].seed >= 85 && curMode < 12)
                continue; // batch55: mode-12-only glob
            if (kGlobs[i].seed >= 86 && curMode < 13)
                continue; // batch56: mode-13-only glob
            if (kGlobs[i].seed >= 88 && curMode < 14)
                continue; // batch57: mode-14-only glob
            if (curMode >= 8 && kGlobs[i].seed == 71)
                p = origSide ? oldDescO : oldDescR;
            if (curMode >= 5 &&
                (!std::strcmp(kGlobs[i].sym,
                              "_ZN8CPedType13ms_apPedTypesE") ||
                 !std::strcmp(kGlobs[i].sym,
                              "_ZN9CPedStats13ms_apPedStatsE")))
                continue; // heap lane, dangling after delete[]
            if (curMode >= 4) {
                // Batch45: read the real original statics;
                // the pool snapshot is excluded (reversed
                // pool storage is unresolvable; its effects
                // land in aux flags / return / gOctTree).
                const char* sym = kGlobs[i].sym;
                if (!std::strcmp(sym, "_ZL13gOctTreePool"))
                    continue;
                if (origSide && origBase &&
                    (!std::strcmp(sym, "_ZL8gOctTree") ||
                     !std::strcmp(sym, "_ZL12octReducible") ||
                     !std::strcmp(sym, "_ZL9octNumber") ||
                     (curMode >= 15 &&
                      (!std::strcmp(sym,
                                    "_ZL15gPlayerImageDir") ||
                       !std::strcmp(
                           sym, "_ZL15directoryBuffer"))))) {
                    const uintptr_t off =
                        !std::strcmp(sym, "_ZL8gOctTree")
                            ? 0xC3EC18
                            : !std::strcmp(sym, "_ZL12octReducible")
                                  ? 0xC43660
                                  : !std::strcmp(sym,
                                                 "_ZL9octNumber")
                                        ? 0xC43658
                                        : !std::strcmp(
                                              sym,
                                              "_ZL15gPlayer"
                                              "ImageDir")
                                              ? 0xC3EC50
                                              : 0xC3F170;
                    p = reinterpret_cast<unsigned char*>(origBase +
                                                        off);
                }
            }
            // Batch46: directoryBuffer tail past the real
            // 0x44c0 symbol is rev gOctTree storage, not
            // directory data; leave the snapshot tail zero
            // on both sides in mode>=4 (see seedGlobals).
            const int snapSize =
                (curMode >= 4 &&
                 !std::strcmp(kGlobs[i].sym,
                              "_ZL15directoryBuffer"))
                    ? 0x44c0
                    : kGlobs[i].size;
            if (p) std::memcpy(snap + globs[i].off, p, snapSize);
        }
    }
    void restoreGlobals() {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (kGlobs[i].seed == 71) {
                if (oldDescO)
                    std::memcpy(oldDescO,
                                globSavedO + globs[i].off, 0x78);
                if (oldDescR)
                    std::memcpy(oldDescR,
                                globSavedR + globs[i].off, 0x78);
                continue;
            }
            if (globs[i].po)
                std::memcpy(globs[i].po, globSavedO + globs[i].off,
                            kGlobs[i].size);
            if (globs[i].pr && globs[i].pr != globs[i].po)
                std::memcpy(globs[i].pr, globSavedR + globs[i].off,
                            kGlobs[i].size);
        }
    }

    bool installPool(dt::Ctx& c, const char* sym, Pool* po, Pool* pr) {
        void** so = c.orig<void**>(sym);
        void** sr = c.rev<void**>(sym);
        if (!so || !sr) { c.check(false, sym); return false; }
        slots[nslots++] = {so, *so}; *so = po;
        slots[nslots++] = {sr, *sr}; *sr = pr;
        return true;
    }
    template <typename T>
    bool resolve(dt::Ctx& c, const char* sym, T*& po, T*& pr,
                 bool required) {
        po = c.orig<T*>(sym);
        pr = c.rev<T*>(sym);
        if (required && (!po || !pr)) { c.check(false, sym); return false; }
        return true;
    }
    bool install(dt::Ctx& c) {
        bool ok = true;
        ok = o.task.install(c, "_ZN6CPools12ms_pTaskPoolE", true) && ok;
        ok = r.task.install(c, "_ZN6CPools12ms_pTaskPoolE", false) && ok;
        ok = o.alloc.install(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", true) && ok;
        ok = r.alloc.install(c, "_ZN6CPools21ms_pTaskAllocatorPoolE", false) && ok;
        ok = o.point.install(c, "_ZN6CPools18ms_pPointRoutePoolE", true) && ok;
        ok = r.point.install(c, "_ZN6CPools18ms_pPointRoutePoolE", false) && ok;
        ok = o.node.install(c, "_ZN6CPools17ms_pNodeRoutePoolE", true) && ok;
        ok = r.node.install(c, "_ZN6CPools17ms_pNodeRoutePoolE", false) && ok;
        ok = o.patrol.install(c, "_ZN6CPools19ms_pPatrolRoutePoolE", true) && ok;
        ok = r.patrol.install(c, "_ZN6CPools19ms_pPatrolRoutePoolE", false) && ok;
        for (int i = 0; i < 12; ++i)
            ok = installPool(c, kSharedPools[i], &o.shared[i],
                             &r.shared[i]) && ok;
        {
            void** so = c.orig<void**>("_ZN11CReferences10pEmptyListE");
            void** sr = c.rev<void**>("_ZN11CReferences10pEmptyListE");
            if (!so || !sr) { c.check(false, "pEmptyList"); ok = false; }
            else {
                slots[nslots++] = {so, *so};
                slots[nslots++] = {sr, *sr};
                refSlotO = so; refSlotR = sr;
            }
        }
        ok = resolve(c, "_ZN6CWorld7PlayersE", playersO, playersR, true) && ok;
        ok = resolve(c, "_ZN6CWorld13PlayerInFocusE", focusO, focusR, true) && ok;
        ok = resolve(c, "_ZN6CTimer22m_snTimeInMillisecondsE", timeO, timeR, true) && ok;
        ok = resolve(c, "_ZN6CTimer14m_FrameCounterE", frameO, frameR, true) && ok;
        ok = resolve(c, "_ZN6CTimer12ms_fTimeStepE", stepO, stepR, true) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage14_ms_WorkBufferE", workPtrO, workPtrR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage16ms_WorkBufferPosE", workPosO, workPosR, false) && ok;
        ok = resolve(c, "_ZN19CGenericGameStorage17ms_WorkBufferSizeE", workSizeO, workSizeR, false) && ok;
        ok = resolve(c, "UseDataFence", fenceO, fenceR, false) && ok;
        ok = resolve(c, "_ZN12CAnimManager19ms_aAnimAssocGroupsE",
                     assocO, assocR, false) && ok;
        ok = resolve(c, "_ZN10CModelInfo16ms_modelInfoPtrsE",
                     modelO, modelR, false) && ok;
        if (playersO) std::memcpy(savedPlayersO, playersO, sizeof savedPlayersO);
        if (playersR) std::memcpy(savedPlayersR, playersR, sizeof savedPlayersR);
        if (focusO) savedFocusO = *focusO;
        if (focusR) savedFocusR = *focusR;
        if (timeO) { sTimeO = *timeO; sTimeR = *timeR; }
        if (frameO) { sFrameO = *frameO; sFrameR = *frameR; }
        if (stepO) { sStepO = *stepO; sStepR = *stepR; }
        if (workPtrO) sWorkPtrO = *workPtrO;
        if (workPtrR) sWorkPtrR = *workPtrR;
        if (workPosO) sWorkPosO = *workPosO;
        if (workPosR) sWorkPosR = *workPosR;
        if (workSizeO) sWorkSizeO = *workSizeO;
        if (workSizeR) sWorkSizeR = *workSizeR;
        if (fenceO) sFenceO = *fenceO;
        if (fenceR) sFenceR = *fenceR;
        if (assocO) assocSavedO = *assocO;
        if (assocR) assocSavedR = *assocR;
        if (modelO) std::memcpy(modelSavedO, modelO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelSavedR, modelR, sizeof modelSavedR);
        installGlobals(c);
        return ok;
    }

    static void seedSide(Side& s, int iter, int selfKind) {
        static const int kSubType[4] = {203, 704, 903, 1302};
        static const int kEntType[4] = {3, 2, 3, 4};
        s.task.reset(0x33 + iter);
        s.alloc.reset(0x41 + iter);
        s.point.reset(0x31);
        s.node.reset(0x47);
        s.patrol.reset(0x59);
        // Entity / vehicle / target (shared-pool slot 0).
        std::memset(s.entBuf, 0, sizeof s.entBuf);
        put<void*>(s.entBuf, 0, g_genericVtable);
        const float p = 10.0f + iter;
        put<float>(s.entBuf, 0x08, p);       // m_transform translate
        put<float>(s.entBuf, 0x0C, p + 10.0f);
        put<float>(s.entBuf, 0x10, 3.0f);
        put<float>(s.entBuf, 0x14, 0.5f);    // heading
        put<void*>(s.entBuf, 0x18, s.matBuf); // m_pMat
        std::memset(s.clumpBuf, 0, sizeof s.clumpBuf);
        std::memset(s.assocGroups, 0, sizeof s.assocGroups);
        put<void*>(s.entBuf, 0x20, s.clumpBuf); // m_pRwObject
        put<int16_t>(s.entBuf, 0x32, 1);     // m_nModelIndex
        s.entBuf[0x5A] = static_cast<unsigned char>(kEntType[iter]);
        put<float>(s.entBuf, 0x68, 3.0f + iter); // m_vecMoveSpeed
        put<float>(s.entBuf, 0x6C, 4.0f);
        put<float>(s.entBuf, 0xB0, 1000.0f); // m_fMass
        // Identity matrix + position.
        std::memset(s.matBuf, 0, sizeof s.matBuf);
        put<float>(s.matBuf, 0x00, 1.0f);
        put<float>(s.matBuf, 0x14, 1.0f);
        put<float>(s.matBuf, 0x28, 1.0f);
        put<float>(s.matBuf, 0x30, p);
        put<float>(s.matBuf, 0x34, p + 10.0f);
        put<float>(s.matBuf, 0x38, 3.0f);
        // Intelligence: zeroed task manager / event handler /
        // event group, m_pPed back-pointer, sense ranges.
        std::memset(s.intelBuf, 0, sizeof s.intelBuf);
        put<void*>(s.intelBuf, 0, s.pedBuf);
        put<float>(s.intelBuf, 0x168, 15.0f);
        put<float>(s.intelBuf, 0x16C, 30.0f);
        put<float>(s.intelBuf, 0x174, 30.0f);
        put<void*>(s.intelBuf, 0x20, s.subBuf); // task mgr primary
        put<void*>(s.intelBuf, 0x60, s.pedBuf); // task mgr m_pPed
        put<int>(s.intelBuf, 0x160, iter);      // decision maker type
        put<int>(s.intelBuf, 0x170, 3);         // max friends to inform
        put<float>(s.intelBuf, 0x178, 30.0f);   // follow threshold
        put<void*>(s.intelBuf, 0x428, s.entBuf); // interesting entity
        // Aux (player data / ped stats).
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        put<void*>(s.auxBuf, 0, g_genericVtable);
        put<void*>(s.auxBuf, 0x400, g_genericVtable);
        // Wave 11 aux seeds: out-arg slots, col sphere, node
        // address, string, ped/entity pointer lanes, empty
        // lists/group (zeroed above).
        for (int j = 0; j < 8; ++j) {
            unsigned char* slot = s.auxBuf + 0x200 + j * 0x40;
            put<float>(slot, 0, 10.0f + iter + j);
            put<float>(slot, 4, 20.0f + j);
            put<float>(slot, 8, 3.0f);
            put<int>(slot, 0x10, 1 + j);
            put<float>(slot, 0x18, 0.5f + 0.25f * j);
        }
        put<float>(s.auxBuf, 0x100, 10.0f + iter); // col sphere centre
        put<float>(s.auxBuf, 0x104, 20.0f);
        put<float>(s.auxBuf, 0x108, 3.0f);
        put<float>(s.auxBuf, 0x10C, 2.0f);         // radius
        for (int j = 0; j < 8; ++j) {
            put<void*>(s.auxBuf, 0x600 + j * 8, s.pedBuf);
            put<void*>(s.auxBuf, 0x640 + j * 8, s.entBuf);
            put<short>(s.auxBuf, 0x180 + j * 2, static_cast<short>(j));
        }
        std::memcpy(s.auxBuf + 0x700, "test", 5);
        // Wave 12 aux seeds: frame data (identity), cover/
        // wanted/clothes/pad/weapon object, task pairs,
        // player data (sprint/breath/group/wanted/clothes).
        put<void*>(s.auxBuf, 0x800, g_genericVtable);
        put<float>(s.auxBuf, 0x800, 1.0f);
        put<float>(s.auxBuf, 0x814, 1.0f);
        put<float>(s.auxBuf, 0x828, 1.0f);
        put<float>(s.auxBuf, 0x830, 10.0f + iter);
        put<float>(s.auxBuf, 0x834, 20.0f);
        put<float>(s.auxBuf, 0x838, 3.0f);
        put<void*>(s.auxBuf, 0xC00, g_genericVtable);
        put<void*>(s.auxBuf, 0xC80, g_genericVtable);
        for (int j = 0; j < 8; ++j) {
            unsigned char* pair = s.auxBuf + 0xD00 + j * 0x20;
            put<void*>(pair, 0, s.pedBuf);
            put<void*>(pair, 8, s.subBuf);
            put<int>(pair, 0x10, j);
            put<int>(pair, 0x14, j);
            pair[0x18] = static_cast<unsigned char>(iter & 1);
        }
        put<void*>(s.auxBuf, 0x1000, s.auxBuf + 0xC00); // m_Wanted
        put<void*>(s.auxBuf, 0x1008, s.auxBuf + 0xC80); // m_pClothes
        put<void*>(s.auxBuf, 0x1010, s.pedBuf);         // arresting officer
        put<float>(s.auxBuf, 0x1024, 50.0f);            // sprint energy
        put<void*>(s.auxBuf, 0x1040, s.entBuf);         // danger car
        put<float>(s.auxBuf, 0x1058, 100.0f);           // breath
        put<void*>(s.auxBuf, 0x1078, s.clumpBuf);       // special atomic
        // Wave 13 aux seeds: effect, clothes desc, palette,
        // SArray + attractor fixture, membership, decision,
        // RW lanes, ped-type/stats array, oct-tree pool
        // storage, void* data, route, multi-view RW clump.
        {
            unsigned char* fx = s.auxBuf + 0xC00; // C2dEffect
            std::memset(fx, 0, 0x40);
            put<float>(fx, 0, p); put<float>(fx, 4, p + 10.0f);
            put<float>(fx, 8, 3.0f);
            fx[0xC] = 3; // ped attractor type
            put<float>(fx, 0x10, 1.0f);  // queue dir
            put<float>(fx, 0x1C, 1.0f);  // use dir (y)
            put<float>(fx, 0x28, 1.0f);  // forward dir (z lane)
            fx[0x34] = static_cast<unsigned char>(iter % 10);
            std::memcpy(fx + 0x38, "test", 5);
            unsigned char* desc = s.auxBuf + 0xC80; // clothes desc
            std::memset(desc, 0, 0x78);
            put<float>(desc, 0x70, 10.0f);
            put<float>(desc, 0x74, 20.0f);
            for (int i = 0; i < 0x1000; ++i)
                s.auxBuf[0x2000 + i] =
                    static_cast<unsigned char>(i * 37 + iter);
            unsigned char* vd = s.auxBuf + 0x3400; // void* data
            std::memset(vd, 0, 0x80);
            put<void*>(vd, 0, s.auxBuf + 0x700);
            put<void*>(vd, 8, s.clumpBuf);
            put<void*>(vd, 0x10, s.pedBuf);
            put<void*>(vd, 0x18, s.entBuf);
            put<void*>(vd, 0x20, s.auxBuf + 0x800);
            put<void*>(s.auxBuf, 0x600, fx); // C2dEffect*& lane
            put<int>(vd, 0x28, 1);
            put<float>(vd, 0x2C, 0.5f);
            unsigned char* at = s.auxBuf + 0x3100; // attractor
            std::memset(at, 0, 0xD0);
            put<void*>(at, 0, g_genericVtable);
            put<void*>(at, 8, fx);
            put<void*>(at, 0x10, s.entBuf);
            for (int j = 0; j < 3; ++j) {
                unsigned char* sa = at + 0x18 + j * 0x10;
                put<int>(sa, 0, 8);
                put<int>(sa, 4, j == 0 ? 1 : 0);
                put<void*>(sa, 8, s.auxBuf + 0x3080);
            }
            put<int>(at, 0x48, 4);
            put<float>(at, 0x4C, 1.0f);
            put<float>(at, 0x50, 30000.0f);
            put<float>(at, 0x58, 0.5f);
            put<float>(at, 0x68, p);
            put<float>(at, 0x6C, p + 10.0f);
            put<float>(at, 0x70, 3.0f);
            put<float>(at, 0x74, 1.0f);
            std::memcpy(at + 0x90, "test", 5);
            unsigned char* sarr = s.auxBuf + 0x3000; // SArray arg
            put<int>(sarr, 0, 8);
            put<int>(sarr, 4, 1);
            put<void*>(sarr, 8, s.auxBuf + 0x3080);
            for (int j = 0; j < 8; ++j) {
                put<void*>(s.auxBuf, 0x3080 + j * 8,
                           j == 0 ? static_cast<void*>(at)
                                  : static_cast<void*>(s.pedBuf));
                put<float>(s.auxBuf, 0x3080 + 0x40 + j * 4, 1.0f + j);
            }
            unsigned char* mem = s.auxBuf + 0x3200; // membership
            std::memset(mem, 0, 0x50);
            put<void*>(mem, 0, s.groupBuf);
            if (iter & 1) put<void*>(mem, 8, s.pedBuf);
            put<void*>(mem, 8 + 7 * 8, s.pedBuf);
            put<float>(mem, 0x48, 60.0f);
            unsigned char* dec = s.auxBuf + 0x3300; // decision
            std::memset(dec, 0, 0x80);
            static const int kTasks[6] = {203, 704, 903, 1302, 0, -1};
            for (int j = 0; j < 6; ++j) {
                put<int>(dec, j * 4, kTasks[j]);
                for (int q = 0; q < 4; ++q)
                    dec[0x18 + j * 4 + q] =
                        static_cast<unsigned char>(25 * (q + 1));
                dec[0x30 + j * 2] = 1;
                put<float>(dec, 0x40 + j * 4, 0.25f * (j + 1));
            }
            put<int>(dec, 0x58, 6);
            for (int j = 0; j < 8; ++j) // RW double-ptr lanes
                put<void*>(s.auxBuf, 0x3500 + j * 8, s.clumpBuf);
            put<void*>(s.auxBuf, 0x3508, s.clumpBuf + 0x100);
            put<void*>(s.auxBuf, 0x3510, s.auxBuf + 0x2000);
            for (int j = 0; j < 64; ++j) { // ped types / stats
                put<int>(s.auxBuf, 0x3600 + j * 4, j % 5);
                put<float>(s.auxBuf, 0x3700 + j * 4, 1.0f + j);
            }
            for (int j = 0; j < 16; ++j) { // oct-tree pool slots
                unsigned char* oc = s.auxBuf + 0x3800 + j * 0x30;
                std::memset(oc, 0, 0x30);
                put<void*>(oc, 0, g_genericVtable);
                put<int>(oc, 8, 1);
                oc[0xC] = 1;
                for (int q = 0; q < 8; ++q)
                    put<int16_t>(oc, 0xE + q * 2, -1);
                put<int>(oc, 0x20, 128);
                put<int>(oc, 0x24, 64);
                put<int>(oc, 0x28, 32);
                s.auxBuf[0x3B00 + j] = 0x80;
            }
            unsigned char* rt = s.auxBuf + 0x480; // point route
            put<int>(rt, 0, 2);
            for (int j = 0; j < 8; ++j) {
                put<float>(rt, 4 + j * 0xC, p + j);
                put<float>(rt, 8 + j * 0xC, p + 10.0f + j);
                put<float>(rt, 0xC + j * 0xC, 3.0f);
            }
            // Multi-view RW object in clumpBuf.
            unsigned char* cl = s.clumpBuf;
            cl[0] = 2; // clump type
            put<void*>(cl, 8, s.auxBuf + 0x800); // frame parent
            for (int j = 0; j < 3; ++j) { // empty link lists
                put<void*>(cl, 0x10 + j * 0x10, cl + 0x10 + j * 0x10);
                put<void*>(cl, 0x18 + j * 0x10, cl + 0x10 + j * 0x10);
            }
            std::memcpy(cl + 0x20, "test", 5); // texture name view
            put<void*>(cl, 0x30, cl + 0x180);  // atomic geometry
            put<int>(cl, 0x64, 1);             // texture refCount
            unsigned char* ra = cl + 0x100;    // raster
            put<void*>(ra, 8, s.auxBuf + 0x2000);
            put<void*>(ra, 0x10, s.auxBuf + 0x2000);
            put<int>(ra, 0x18, 4); put<int>(ra, 0x1C, 4);
            put<int>(ra, 0x20, 32); put<int>(ra, 0x24, 16);
            ra[0x2C] = 4;
            unsigned char* ge = cl + 0x180;    // geometry
            put<int>(ge, 0x18, 1); put<int>(ge, 0x1C, 3);
            put<int>(ge, 0x20, 1); put<int>(ge, 0x24, 1);
            put<void*>(ge, 0x28, s.auxBuf + 0x3500);
            put<int>(ge, 0x30, 1); put<int>(ge, 0x34, 1);
            put<void*>(ge, 0x38, s.auxBuf + 0x2000);
            put<void*>(ge, 0x48, s.auxBuf + 0x2000);
            put<void*>(ge, 0xA0, cl + 0x280);  // morph target
            unsigned char* mo = cl + 0x280;
            put<void*>(mo, 0, ge);
            put<float>(mo, 0x14, 2.0f);        // bounding radius
            put<void*>(mo, 0x18, s.auxBuf + 0x2000);
            put<void*>(mo, 0x20, s.auxBuf + 0x2000);
            // Model-info view of entBuf (loaded-car / clothes).
            put<int16_t>(s.entBuf, 0x22, 1);   // m_numRefs
            s.entBuf[0x7D] = 1;                // m_inList
            put<int16_t>(s.entBuf, 0x80, 1);   // m_NumTimesUsed
            put<int16_t>(s.entBuf, 0x82, 10);  // m_freq
        }
        // Ped state seeder (arg ped and ped-like self).
        auto seedPed = [&](unsigned char* buf, float dx) {
            std::memset(buf, 0, 0x1000);
            put<void*>(buf, 0, g_genericVtable);
            put<float>(buf, 0x08, p + dx);
            put<float>(buf, 0x0C, p + 10.0f + dx);
            put<float>(buf, 0x10, 3.0f);
            put<float>(buf, 0x14, 0.5f);
            put<void*>(buf, 0x18, s.matBuf);
            put<void*>(buf, 0x20, s.clumpBuf); // m_pRwObject
            put<int16_t>(buf, 0x32, 1);        // model index
            buf[0x5A] = 3;                     // entity type: ped
            put<float>(buf, 0xB0, 70.0f);      // mass
            // Embedded audio entities + IK: generic vtable lanes.
            put<void*>(buf, 0x198, g_genericVtable);
            put<void*>(buf, 0x340, g_genericVtable);
            put<void*>(buf, 0x470, g_genericVtable);
            put<void*>(buf, 0x678, g_genericVtable);
            put<void*>(buf, 0x538, s.intelBuf);       // intelligence
            put<void*>(buf, 0x540, s.auxBuf + 0x1000); // player data
            buf[0x548] = static_cast<unsigned char>(iter == 1 ? 2 : 1);
            if (iter == 1 || iter == 3)
                buf[0x585] = 1; // in-vehicle flag byte
            for (int j = 0; j < 19; ++j)
                put<void*>(buf, 0x598 + j * 8, s.auxBuf + 0x800);
            put<void*>(buf, 0x650, s.clumpBuf);       // weapon clump
            put<void*>(buf, 0x658, s.auxBuf + 0x800); // flash frame
            put<void*>(buf, 0x660, s.clumpBuf);       // goggles clump
            put<void*>(buf, 0x668, s.auxBuf + 0xC40); // goggles effect
            put<float>(buf, 0x6AC, 100.0f); // health
            put<float>(buf, 0x6B0, 100.0f); // max health
            put<float>(buf, 0x6C4, 0.5f);   // current heading
            put<float>(buf, 0x6C8, 0.5f);   // desired heading
            put<void*>(buf, 0x6D8, s.entBuf); // ground physical
            put<void*>(buf, 0x6F8, s.entBuf); // standing on
            put<void*>(buf, 0x708, s.entBuf); // my vehicle
            put<int>(buf, 0x720, iter == 2 ? 5 : 0); // ped type
            put<void*>(buf, 0x728, s.auxBuf + 0x400); // ped stats
            for (int j = 0; j < 13; ++j) { // weapon slots: fist + ammo
                put<int>(buf, 0x730 + j * 0x20 + 8, 100);
                put<int>(buf, 0x730 + j * 0x20 + 12, 100);
            }
            put<void*>(buf, 0x8E0, s.entBuf); // lock-on target
            put<void*>(buf, 0x8E8, s.entBuf); // magnetize target
            put<void*>(buf, 0x910, s.entBuf); // look entity
            put<float>(buf, 0x918, 0.5f);     // look heading
            put<void*>(buf, 0x940, s.entBuf); // last damage entity
            put<void*>(buf, 0x968, s.auxBuf + 0xC00); // cover point
            put<float>(buf, 0x978, 1.0f);     // remove range mult
        };
        seedPed(s.pedBuf, 1.0f);
        // Group fixture: leader membership[7], follower on
        // odd iters, embedded intelligence with seeded pairs.
        auto seedPairs = [&](unsigned char* base, size_t off) {
            for (int j = 0; j < 8; ++j) {
                unsigned char* pair = base + off + j * 0x20;
                if (j == 0) {
                    put<void*>(pair, 0, s.pedBuf);
                    put<void*>(pair, 8, s.subBuf);
                    pair[0x18] = 1;
                }
                put<int>(pair, 0x10, j);
                put<int>(pair, 0x14, j);
            }
        };
        std::memset(s.groupBuf, 0, sizeof s.groupBuf);
        put<void*>(s.groupBuf, 0, s.pedBuf); // last responded to
        s.groupBuf[8] = static_cast<unsigned char>(iter & 1);
        put<void*>(s.groupBuf, 0x10, s.groupBuf); // membership group
        if (iter & 1) put<void*>(s.groupBuf, 0x18, s.pedBuf);
        put<void*>(s.groupBuf, 0x18 + 7 * 8, s.pedBuf); // leader
        put<float>(s.groupBuf, 0x58, 60.0f);
        put<void*>(s.groupBuf, 0x60, s.groupBuf); // intelligence group
        seedPairs(s.groupBuf, 0x60 + 0x18);
        seedPairs(s.groupBuf, 0x60 + 0x118);
        seedPairs(s.groupBuf, 0x60 + 0x218);
        seedPairs(s.groupBuf, 0x60 + 0x318);
        // Self object per class kind (see header).
        std::memset(s.objBuf, 0, sizeof s.objBuf);
        if (selfKind == 0) {
            seedPed(s.objBuf, 3.0f);
            // Cop-ped tail: partner + criminals.
            put<void*>(s.objBuf, 0x990, s.pedBuf);
            put<void*>(s.objBuf, 0x998, s.pedBuf);
        } else if (selfKind == 2) { // CPedGroup
            std::memcpy(s.objBuf, s.groupBuf, sizeof s.groupBuf);
            seedPairs(s.objBuf, 0x60 + 0x18);
            seedPairs(s.objBuf, 0x60 + 0x118);
            seedPairs(s.objBuf, 0x60 + 0x218);
            seedPairs(s.objBuf, 0x60 + 0x318);
        } else if (selfKind == 4) { // attractor / manager
            for (int j = 0; j < 10; ++j) { // SArray grid
                unsigned char* sa = s.objBuf + j * 0x10;
                put<int>(sa, 0, 8);
                put<int>(sa, 4, j == 0 ? 1 : 0);
                put<void*>(sa, 8, s.auxBuf + 0x3080);
            }
            put<void*>(s.objBuf, 8, s.auxBuf + 0xC00); // effect
            put<void*>(s.objBuf, 0x10, s.entBuf);      // entity
            put<int>(s.objBuf, 0x48, 4);               // max peds
            put<float>(s.objBuf, 0x4C, 1.0f);
            put<float>(s.objBuf, 0x50, 30000.0f);
            put<float>(s.objBuf, 0x58, 0.5f);
            put<float>(s.objBuf, 0x68, p);
            put<float>(s.objBuf, 0x6C, p + 10.0f);
            put<float>(s.objBuf, 0x70, 3.0f);
            put<float>(s.objBuf, 0x74, 1.0f);
            std::memcpy(s.objBuf + 0x90, "test", 5);
        } else if (selfKind == 5) { // scanner family
            s.objBuf[0] = 1; // activated / timer lane
            put<void*>(s.objBuf, 0x10, s.auxBuf + 0xC00);
            put<void*>(s.objBuf, 0x18, s.entBuf);
            for (int j = 0; j < 16; ++j) {
                put<void*>(s.objBuf, 0x20 + j * 8,
                           j == 0 ? static_cast<void*>(s.entBuf)
                                  : nullptr);
                put<void*>(s.objBuf, 0x70 + j * 8,
                           j == 0 ? static_cast<void*>(s.auxBuf + 0xC00)
                                  : nullptr);
                put<float>(s.objBuf, 0xC0 + j * 4, 25.0f + j);
            }
            // Event-scanner sub-scanner view at +0x20.
            put<void*>(s.objBuf, 0x30, s.auxBuf + 0xC00);
            put<void*>(s.objBuf, 0x38, s.entBuf);
        } else if (selfKind == 6) { // group membership
            std::memcpy(s.objBuf, s.auxBuf + 0x3200, 0x50);
        } else if (selfKind == 7) { // decision-maker types
            put<int>(s.objBuf, 0, 2); // m_iNoOfDecisionMakers
            for (int j = 0; j < 96; ++j)
                put<int>(s.objBuf, 0xC034 + j * 4, j % 41);
            for (size_t off = 4; off < 0xF1C0; off += 0x3C) {
                static const int kTasks[6] = {203, 704, 903,
                                              1302, 0, -1};
                for (int j = 0; j < 6; ++j) {
                    put<int>(s.objBuf, off + j * 4, kTasks[j]);
                    for (int q = 0; q < 4; ++q)
                        s.objBuf[off + 0x18 + j * 4 + q] =
                            static_cast<unsigned char>(25 * (q + 1));
                    s.objBuf[off + 0x30 + j * 2] = 1;
                }
            }
        } else if (selfKind == 8) { // interesting events
            for (int j = 0; j < 8; ++j) {
                put<int>(s.objBuf, j * 0x10, j + 1);
                put<void*>(s.objBuf, j * 0x10 + 8, s.entBuf);
            }
            for (int j = 0; j < 29; ++j) {
                s.objBuf[0x80 + j] = static_cast<unsigned char>(j);
                put<uint16_t>(s.objBuf, 0x9E + j * 2, 1000);
            }
            s.objBuf[0x14C] = 1;
            put<float>(s.objBuf, 0x158, 50.0f);
            put<float>(s.objBuf, 0x15C, p);
            put<float>(s.objBuf, 0x160, p + 10.0f);
            put<float>(s.objBuf, 0x164, 3.0f);
            s.objBuf[0x174] = 0xFF;
        } else if (selfKind == 10) { // oct tree
            put<int>(s.objBuf, 8, 1);
            s.objBuf[0xC] = 1;
            for (int j = 0; j < 8; ++j)
                put<int16_t>(s.objBuf, 0xE + j * 2, -1);
            put<int>(s.objBuf, 0x20, 128);
            put<int>(s.objBuf, 0x24, 64);
            put<int>(s.objBuf, 0x28, 32);
            put<int>(s.objBuf, 0x2C, 256);
        } else if (selfKind == 11) { // loaded car group
            put<int16_t>(s.objBuf, 0, 400);
            put<int16_t>(s.objBuf, 2, 401);
            put<int16_t>(s.objBuf, 4, 402);
            for (int j = 3; j < 23; ++j)
                put<int16_t>(s.objBuf, j * 2, -1);
        } else if (selfKind == 12) { // decision / simple
            std::memcpy(s.objBuf, s.auxBuf + 0x3300, 0x40);
            for (int j = 0; j < 6; ++j)
                put<float>(s.objBuf, 0x18 + j * 4, 0.25f * (j + 1));
            put<int>(s.objBuf, 0x30, 6);
        } else if (selfKind == 14) { // ped IK
            put<void*>(s.objBuf, 0, s.pedBuf);
            put<float>(s.objBuf, 0x10, 0.1f);
            put<float>(s.objBuf, 0x14, 1.0f);
        } else if (selfKind == 15) { // scripted task record data
            put<int>(s.objBuf, 0, iter);
            put<void*>(s.objBuf, 8, s.eventBuf);
            put<void*>(s.objBuf, 0x10, s.subBuf);
            put<void*>(s.objBuf, 0x18, s.pedBuf);
        } else if (selfKind == 1) { // generic small object
            for (int j = 0; j < 16; ++j) {
                put<int>(s.objBuf, j * 4, j % 3);
                put<float>(s.objBuf, 0x40 + j * 4, 0.5f + 0.25f * j);
            }
            put<void*>(s.objBuf, 0x80, s.pedBuf);
            put<void*>(s.objBuf, 0x88, s.entBuf);
        }
        // Recording subtask: small-int pattern, entity lanes.
        {
            if (iter == 1 || iter == 2) {
                const unsigned char v = iter == 1 ? 1 : 2;
                for (size_t i = 0; i < 0xA8; ++i)
                    s.subBuf[i] = (i % 4 == 0) ? v : 0;
            } else {
                std::memset(s.subBuf, 0, 0xA8);
            }
            for (size_t off = 0; off < 0xA8; off += 8)
                put<void*>(s.subBuf, off, s.entBuf);
        }
        put<void*>(s.subBuf, 0, g_fakeVtable);
        put<void*>(s.subBuf, 0x10, s.subBuf); // GetSubTask chain
        put<int>(s.subBuf, 0x18, kSubType[iter]);
        put<int>(s.subBuf, 0x1C, iter & 1);   // IsSimpleTask
        put<void*>(s.subBuf, 0x20, s.subBuf); // Clone/Create* return
        put<int>(s.subBuf, 0x28, iter == 1 ? 0 : 1); // MakeAbortable
        // Fake CEvent for MakeAbortable: generic vtable, small-int
        // pattern, entity lanes (event type/id fields stay small).
        {
            const unsigned char v = static_cast<unsigned char>(iter);
            for (size_t i = 0; i < sizeof s.eventBuf; ++i)
                s.eventBuf[i] = (i % 4 == 0) ? v : 0;
            for (size_t off = 8; off < sizeof s.eventBuf; off += 8)
                put<void*>(s.eventBuf, off, s.entBuf);
            put<void*>(s.eventBuf, 0, g_genericVtable);
            put<int>(s.eventBuf, 0x08, 1 + iter); // accumulated time
            put<void*>(s.eventBuf, 0x18, s.eventBuf); // group inner event
            put<void*>(s.eventBuf, 0x20, s.pedBuf);
            put<void*>(s.eventBuf, 0x28, s.entBuf);
        }
        // Shared pools over entBuf storage.
        for (int i = 0; i < 12; ++i) {
            for (int j = 0; j < 64; ++j)
                s.sharedFlags[i][j] =
                    static_cast<unsigned char>(0x80 | (j * 11 & 0x7F));
            s.sharedFlags[i][0] = 1; // slot 0 occupied, ref == 1
            s.shared[i].storage = s.entBuf;
            s.shared[i].flags = s.sharedFlags[i];
            s.shared[i].size = 16;
            s.shared[i].freeIndex = 1;
            s.shared[i].owns = 0x5A;
            s.shared[i].deal = 0xA5;
            std::memset(s.shared[i].pad, 0x3C, sizeof s.shared[i].pad);
        }
        for (int i = 0; i < 64; ++i) {
            s.nodes[i].next = i + 1 < 64
                                  ? static_cast<void*>(&s.nodes[i + 1])
                                  : nullptr;
            s.nodes[i].ref = nullptr;
        }
        fillPat(s.workBuf, sizeof s.workBuf, 0x91);
    }
    void resetSide(bool origSide, int iter, int selfKind) {
        Side& s = origSide ? o : r;
        seedSide(s, iter, selfKind);
        if (origSide) {
            if (refSlotO) *refSlotO = &o.nodes[0];
            if (playersO) {
                std::memset(playersO, 0, 0x400);
                put<void*>(playersO, 0, o.pedBuf);
                // Batch50 mode 7: CPlayerPedData m_Wanted
                // lane; ProcessIgnorePlayerGroup derefs
                // FindPlayerWanted(-1)+0x1E unchecked.
                if (curMode >= 7)
                    put<void*>(playersO, 8, o.auxBuf + 0x1000);
            }
            if (focusO) *focusO = 0;
            if (workPtrO) *workPtrO = o.workBuf;
        } else {
            if (refSlotR) *refSlotR = &r.nodes[0];
            if (playersR) {
                std::memset(playersR, 0, 0x400);
                put<void*>(playersR, 0, r.pedBuf);
                if (curMode >= 7)
                    put<void*>(playersR, 8, r.auxBuf + 0x1000);
            }
            if (focusR) *focusR = 0;
            if (workPtrR) *workPtrR = r.workBuf;
        }
        if (timeO) *timeO = 100000u + iter * 1111u;
        if (timeR) *timeR = 100000u + iter * 1111u;
        if (frameO) *frameO = 777u + iter;
        if (frameR) *frameR = 777u + iter;
        if (stepO) *stepO = 0.5f;
        if (stepR) *stepR = 0.5f;
        if (workPosO) *workPosO = 0;
        if (workPosR) *workPosR = 0;
        if (workSizeO) *workSizeO = 0x800;
        if (workSizeR) *workSizeR = 0x800;
        if (fenceO) *fenceO = 0;
        if (fenceR) *fenceR = 0;
        if (assocO) *assocO = o.assocGroups;
        if (assocR) *assocR = r.assocGroups;
        if (modelO)
            for (int i = 0; i < kModelInfos; ++i) modelO[i] = o.entBuf;
        if (modelR)
            for (int i = 0; i < kModelInfos; ++i) modelR[i] = r.entBuf;
        seedGlobals(origSide, iter, s);
        std::srand(4242 + iter);
    }
    ~Guards() {
        for (int i = 0; i < 2; ++i)
            if (curRenderLink[i])
                *curRenderLink[i] = curRenderSaved[i];
        for (int i = 0; i < 2; ++i) {
            if (vecOff[i]) *vecOff[i] = vecOffSaved[i];
            StreamPtrs& st = stream[i];
            void** slots[5] = {st.base, st.startL, st.endL,
                               st.startR, st.endR};
            for (int j = 0; j < 5; ++j)
                if (slots[j]) *slots[j] = st.saved[j];
        }
        if (engSlotO) *engSlotO = engSavedO;
        if (engSlotR) *engSlotR = engSavedR;
        restoreGlobals();
        o.task.restore(); r.task.restore();
        o.alloc.restore(); r.alloc.restore();
        o.point.restore(); r.point.restore();
        o.node.restore(); r.node.restore();
        o.patrol.restore(); r.patrol.restore();
        for (int i = nslots - 1; i >= 0; --i)
            *slots[i].slot = slots[i].saved;
        if (playersO) std::memcpy(playersO, savedPlayersO, sizeof savedPlayersO);
        if (playersR) std::memcpy(playersR, savedPlayersR, sizeof savedPlayersR);
        if (focusO) *focusO = savedFocusO;
        if (focusR) *focusR = savedFocusR;
        if (timeO) *timeO = sTimeO;
        if (timeR) *timeR = sTimeR;
        if (frameO) *frameO = sFrameO;
        if (frameR) *frameR = sFrameR;
        if (stepO) *stepO = sStepO;
        if (stepR) *stepR = sStepR;
        if (workPtrO) *workPtrO = sWorkPtrO;
        if (workPtrR) *workPtrR = sWorkPtrR;
        if (workPosO) *workPosO = sWorkPosO;
        if (workPosR) *workPosR = sWorkPosR;
        if (workSizeO) *workSizeO = sWorkSizeO;
        if (workSizeR) *workSizeR = sWorkSizeR;
        if (fenceO) *fenceO = sFenceO;
        if (fenceR) *fenceR = sFenceR;
        if (assocO) *assocO = assocSavedO;
        if (assocR) *assocR = assocSavedR;
        if (modelO) std::memcpy(modelO, modelSavedO, sizeof modelSavedO);
        if (modelR) std::memcpy(modelR, modelSavedR, sizeof modelSavedR);
    }
};


// Triage r12 enriched fixture (variant _v for crash-case
// entries): vehicle handling/driver/passengers/model
// structure and anim-association hierarchy/nodes were null
// in the base fixture (same clusters as wave 11). Aux
// enrich region is aux+0x1400.. (base seeds end at 0x1100).
void enrichSide(Side& s, int iter, int mode = 1,
                int selfKind = 0, int win = 0,
                const char* sym = "") {
    unsigned char* aux = s.auxBuf;
    unsigned char* handling = aux + 0x1400;
    std::memset(handling, 0, 0x100);
    put<float>(handling, 0xD4, 0.5f);
    put<void*>(s.entBuf, 0x4A8, handling);
    put<void*>(s.entBuf, 0x5A0, s.pedBuf);
    for (int j = 0; j < 4; ++j)
        put<void*>(s.entBuf, 0x5A8 + j * 8, s.pedBuf);
    s.entBuf[0x5EC] = 3;
    put<float>(s.entBuf, 0x634, 1000.0f);
    unsigned char* structure = aux + 0x1500;
    std::memset(structure, 0, 0x100);
    for (int j = 0; j < 8; ++j) {
        put<float>(structure, j * 0xC, 1.0f + j);
        put<float>(structure, j * 0xC + 4, 2.0f);
        put<float>(structure, j * 0xC + 8, 0.5f);
    }
    put<void*>(s.entBuf, 0x90, structure);
    // Anim association arg (auxBuf): nodes + hierarchy.
    unsigned char* nodes = aux + 0x1600;
    unsigned char* hierarchy = aux + 0x1680;
    std::memset(nodes, 0, 0x80);
    std::memset(hierarchy, 0, 0x80);
    put<void*>(nodes, 0, aux + 0x800);
    put<void*>(nodes, 8, aux + 0x800);
    put<float>(hierarchy, 0x10, 1.0f);
    put<int>(hierarchy, 0x18, 1);
    put<void*>(aux, 0x08, aux);
    put<void*>(aux, 0x10, aux);
    put<int16_t>(aux, 0x18, 1);
    put<void*>(aux, 0x20, nodes);
    put<void*>(aux, 0x28, hierarchy);
    put<float>(aux, 0x30, 1.0f);
    put<float>(aux, 0x38, 0.5f);
    put<float>(aux, 0x3C, 1.0f);
    put<float>(aux, 0x40, 0.5f);
    put<void*>(aux, 0x58, s.pedBuf);
    if (mode >= 2) {
        // Triage r13 mode 2 (variant _w wave12 / _v wave13):
        // break fixture self-chains that loop forever
        // (TERAMATI: subBuf GetSubTask lane +0x10 pointed at
        // itself, so FindActiveTaskByType walks in
        // GetTaskSwim/GetHoldingTask/... never terminate
        // when the seeded type never matches -- the wave12
        // CPedIntelligence/CPed timeout cluster), clear the
        // in-vehicle byte, empty group followers, and give
        // the clump buffer a coherent RwTexture view
        // (raster/dict/list lanes; base view had raster=2,
        // a wild pointer for texture entries -- INFERENSI
        // crash cause for BlendTextures/CopyTexture/...).
        put<void*>(s.subBuf, 0x10, nullptr); // GetSubTask end
        put<void*>(s.subBuf, 0x08, nullptr); // parent chain
        for (size_t off = 0x28; off < 0x60; off += 8)
            put<void*>(s.intelBuf, off, nullptr);
        s.pedBuf[0x585] = 0;
        if (selfKind == 0) s.objBuf[0x585] = 0;
        s.entBuf[0x5A] = 3; // entity type ped
        s.groupBuf[8] = 1;
        for (int j = 0; j < 7; ++j)
            put<void*>(s.groupBuf, 0x18 + j * 8, nullptr);
        unsigned char* desc = aux + 0xC80; // clothes desc
        for (int j = 0; j < 10; ++j) {
            put<int>(desc, 0x08 + j * 4, 1 + j);
            put<int>(desc, 0x30 + j * 4, 1 + j);
        }
        unsigned char* cl = s.clumpBuf;
        unsigned char* dict = cl + 0x300;
        std::memset(dict, 0, 0x30);
        put<void*>(dict, 0x10, cl + 0x10); // texturesInDict
        put<void*>(dict, 0x18, cl + 0x10);
        put<void*>(dict, 0x20, dict + 0x20);
        put<void*>(dict, 0x28, dict + 0x20);
        put<void*>(cl, 0, cl + 0x100); // texture raster
        put<void*>(cl, 8, dict);       // texture dict
        put<void*>(cl, 0x10, dict + 0x10); // lInDictionary
        put<void*>(cl, 0x18, dict + 0x10);
        put<int>(cl, 0x64, 1); // texture refCount
        if (selfKind == 5) { // scanner: timer gate + 1 entity
            put<int>(s.objBuf, 8, 1);
            for (int j = 1; j < 16; ++j)
                put<void*>(s.objBuf, 0x10 + j * 8, nullptr);
            put<void*>(s.objBuf, 0x90, s.entBuf);
        }
    }
    if (mode >= 3) {
        // Triage r19 mode 3 (variant _x): see header note.
        // Dedicated model-info / col-model stand-ins in
        // the aux tail (0x3C80..; oct-tree slots end at
        // 0x3B10, seedGlobals lane at 0x3C00). runEntry
        // points every ms_modelInfoPtrs entry here.
        unsigned char* model = aux + 0x3C80;
        std::memset(model, 0, 0xC0);
        put<void*>(model, 0, g_genericVtable);
        std::memcpy(model + 0x0C, "w13model", 9);
        put<int16_t>(model, 0x22, 1); // m_numRefs view
        model[0x7D] = 1;
        unsigned char* col = aux + 0x3D40; // CColModel
        std::memset(col, 0, 0x40);
        put<float>(col, 0x00, -2.0f); // box min
        put<float>(col, 0x04, -1.0f);
        put<float>(col, 0x08, 0.0f);
        put<float>(col, 0x0C, 2.0f); // box max
        put<float>(col, 0x10, 1.0f);
        put<float>(col, 0x14, 2.0f);
        put<float>(col, 0x24, 2.5f); // sphere radius
        unsigned char* colData = aux + 0x3D80;
        std::memset(colData, 0, 0x60);
        put<int16_t>(colData, 0, 1); // spheres
        put<int16_t>(colData, 2, 1); // boxes
        put<void*>(colData, 8, aux + 0x3DE0);
        put<void*>(colData, 0x10, aux + 0x3E00);
        std::memset(aux + 0x3DE0, 0, 0x40);
        put<float>(aux + 0x3DE0, 0x0C, 0.5f); // sphere r
        put<float>(aux + 0x3E00, 0x0C, 1.0f); // box max x
        put<float>(aux + 0x3E00, 0x10, 1.0f);
        put<float>(aux + 0x3E00, 0x14, 2.0f);
        put<void*>(col, 0x30, colData);
        put<void*>(model, 0x30, col);
        put<void*>(model, 0x40, s.clumpBuf);
        put<void*>(model, 0x90, aux + 0x1500); // structure
        if (selfKind == 4 && win == 0xa0) {
            // CPedAttractorManager: 10 SArrays, nothing
            // else. Entry 0 of each array is the aux
            // attractor fixture (effect/entity match the
            // 'a'/'e' args); rest of the array is peds,
            // only entry 0 is counted.
            std::memset(s.objBuf, 0, 0xa0);
            for (int j = 0; j < 10; ++j) {
                unsigned char* sa = s.objBuf + j * 0x10;
                put<int>(sa, 0, 8);
                put<int>(sa, 4, 1);
                put<void*>(sa, 8, aux + 0x3080);
            }
        } else if (selfKind == 4) {
            // CPedAttractor (win 0xd0): effect/entity +
            // attract/arrived/pair SArrays at their real
            // offsets, dedicated data arrays in aux tail.
            unsigned char* peds = aux + 0x3E20;
            for (int j = 0; j < 8; ++j)
                put<void*>(peds, j * 8, s.pedBuf);
            unsigned char* pairs = aux + 0x3E60;
            std::memset(pairs, 0, 0x80);
            put<void*>(pairs, 0, s.pedBuf);
            put<void*>(pairs, 8, s.subBuf); // pair task
            pairs[0x18] = 1;                // used
            std::memset(s.objBuf, 0, 0xd0);
            put<void*>(s.objBuf, 8, aux + 0xC00);  // effect
            put<void*>(s.objBuf, 0x10, s.entBuf);  // entity
            for (int j = 0; j < 3; ++j) {
                unsigned char* sa = s.objBuf + 0x18 + j * 0x10;
                put<int>(sa, 0, 8);
                put<int>(sa, 4, 1);
                put<void*>(sa, 8, j == 2 ? pairs : peds);
            }
            put<int>(s.objBuf, 0x48, 4); // max peds
            put<float>(s.objBuf, 0x4C, 1.0f);
            put<float>(s.objBuf, 0x50, 30000.0f);
            put<float>(s.objBuf, 0x58, 0.5f);
            put<float>(s.objBuf, 0x68, 10.0f + iter);
            put<float>(s.objBuf, 0x6C, 20.0f + iter);
            put<float>(s.objBuf, 0x70, 3.0f);
            put<float>(s.objBuf, 0x74, 1.0f);
            std::memcpy(s.objBuf + 0x90, "test", 5);
        } else if (selfKind == 6) {
            // Membership: every slot occupied (empty slots
            // reach IsPlayer(nullptr)); group flag set so
            // SetLeader skips the gang-object handout.
            for (int j = 0; j < 8; ++j) {
                put<void*>(s.objBuf, 8 + j * 8, s.pedBuf);
                put<void*>(aux + 0x3200, 8 + j * 8, s.pedBuf);
            }
            s.groupBuf[0x498] = 1;
        } else if (selfKind == 5) {
            // Scanner: entities are the entity fixture
            // (pReferences lane +0x38 is null there) or
            // empty; never the C2dEffect buffer.
            put<void*>(s.objBuf, 0x10, s.entBuf);
            for (int j = 1; j < 16; ++j)
                put<void*>(s.objBuf, 0x10 + j * 8, nullptr);
            put<void*>(s.objBuf, 0x90, s.entBuf);
        }
    }
    if (mode >= 4) {
        // Batch45 mode 4 (variant _y): fake RwEngineInstance
        // dispatch block (installed by runEntry), frame
        // object-list / render-callback lanes on the clump
        // buffer, parent-frame root for the clone recurse,
        // and a hierarchy view for the bone table.
        unsigned char* eng = s.engBuf;
        std::memset(eng, 0, sizeof s.engBuf);
        put<void*>(eng, 0xA0,
                   reinterpret_cast<void*>(&fakeRasterCreate));
        put<void*>(eng, 0xA8,
                   reinterpret_cast<void*>(&fakeRasterOk));
        put<void*>(eng, 0xF8,
                   reinterpret_cast<void*>(&fakeRasterLock));
        put<void*>(eng, 0x100,
                   reinterpret_cast<void*>(&fakeRasterOk));
        put<void*>(eng, 0x138, reinterpret_cast<void*>(
                                   &fakeRasterLockPalette));
        put<void*>(eng, 0x140,
                   reinterpret_cast<void*>(&fakeRasterOk));
        put<void*>(eng, 0x168, eng + 0x168); // dirtyFrameList
        put<void*>(eng, 0x170, eng + 0x168);
        put<void*>(eng, 0x268,
                   reinterpret_cast<void*>(&fakeFreeListAlloc));
        put<void*>(eng, 0x270,
                   reinterpret_cast<void*>(&fakeFreeListFree));
        unsigned char* cl = s.clumpBuf;
        put<void*>(cl, 0x70,
                   reinterpret_cast<void*>(&fakeRenderCb));
        put<void*>(cl, 0xA0, cl + 0xA0); // frame object list
        put<void*>(cl, 0xA8, cl + 0xA0);
        put<void*>(cl, 0xB0, nullptr); // frame child
        unsigned char* vd = aux + 0x3400; // void* data / frame
        // Batch50: vd[0] is the name-pointer lane for the
        // other 'v' callbacks (FindAtomicFromNameCB reads
        // it as find->name); vd[3] |= 3 here corrupted
        // that pointer by +0x03000000 and failed every
        // mode>=4 case at [aux][head@13312]. Only the
        // clone recurse treats data as a frame, so only
        // it gets a frame header (type/privateFlags).
        if (!std::strcmp(sym, "_Z29RecurseFrameChildren"
                              "ToCloneCBP7RwFramePv")) {
            std::memset(vd, 0, 8);
            vd[0] = 2; // RwObject type frame
            vd[3] |= 3; // privateFlags: dirty (no link)
        }
        put<void*>(vd, 0xC0, vd); // hierarchy root = itself
        if (!std::strcmp(sym,
                         "_ZN15CClothesBuilder29BuildBoneIndex"
                         "ConversionTableEPhP16RpHAnimHierarchyi")) {
            // Hierarchy view over clumpBuf: numNodes +0x04,
            // pNodeInfo +0x18 (stride 0x18, nodeID first).
            put<int>(cl, 0x04, 4);
            unsigned char* nodes = aux + 0x3F00;
            std::memset(nodes, 0, 4 * 0x18);
            for (int j = 0; j < 4; ++j)
                put<int>(nodes, j * 0x18, 5 + j);
            put<void*>(cl, 0x18, nodes);
        }
    }
    if (mode >= 5) {
        // Batch48 mode 5 (variant _z): see header note.
        // Aux tail layout: entMat 0x1700, outMat 0x1750,
        // frame 0x1800, atomic 0x1900, hierarchy 0x1A00,
        // matrix array 0x1B00, frameData[19] 0x1D00,
        // keyframe 0x1F80 (palette starts 0x2000).
        unsigned char* eng = s.engBuf;
        for (size_t off = 0x80; off < 0x380; off += 8)
            if (!get<void*>(eng, off))
                put<void*>(eng, off,
                           reinterpret_cast<void*>(
                               &fakeRasterOk));
        // Distinct entity matrix + offset vec slots +
        // empty col-data volumes (geometry degeneracy).
        unsigned char* entMat = aux + 0x1700;
        std::memset(entMat, 0, 0x50);
        put<float>(entMat, 0x00, 1.0f);
        put<float>(entMat, 0x14, 1.0f);
        put<float>(entMat, 0x28, 1.0f);
        put<float>(entMat, 0x30, 30.0f);
        put<float>(entMat, 0x34, 40.0f);
        put<float>(entMat, 0x38, 3.0f);
        put<void*>(s.entBuf, 0x18, entMat);
        for (int j = 0; j < 8; ++j) {
            unsigned char* slot = aux + 0x200 + j * 0x40;
            put<float>(slot, 0, 5.0f + j);
            put<float>(slot, 4, 6.0f + j);
            put<float>(slot, 8, 3.0f);
        }
        unsigned char* colData = aux + 0x3D80;
        put<int16_t>(colData, 0, 0); // spheres
        put<int16_t>(colData, 2, 0); // boxes
        std::memset(aux + 0x3C00, 0, 0x40); // zone info
        // Parentless frame with identity modelling.
        unsigned char* frame = aux + 0x1800;
        std::memset(frame, 0, 0xC0);
        frame[0] = 2; // RwObject type frame
        put<float>(frame, 0x10, 1.0f); // modelling right.x
        put<float>(frame, 0x24, 1.0f); // modelling up.y
        put<float>(frame, 0x38, 1.0f); // modelling at.z
        put<float>(frame, 0x40, 30.0f); // modelling pos
        put<float>(frame, 0x44, 40.0f);
        put<float>(frame, 0x48, 3.0f);
        put<void*>(frame, 0x90, frame + 0x90); // object list
        put<void*>(frame, 0x98, frame + 0x90);
        put<void*>(frame, 0xB0, frame); // root = itself
        frame[3] |= 3; // privateFlags dirty
        put<void*>(s.clumpBuf, 8, frame); // clump frame
        // Atomic view + hierarchy view.
        unsigned char* atomic = aux + 0x1900;
        std::memset(atomic, 0, 0x100);
        atomic[0] = 1; // RpAtomic type
        put<void*>(atomic, 8, frame);
        put<void*>(atomic, 0x20, atomic + 0x20);
        put<void*>(atomic, 0x28, atomic + 0x20);
        put<void*>(atomic, 0x30, s.clumpBuf + 0x180); // geometry
        put<void*>(atomic, 0x38, frame);
        put<void*>(atomic, 0x40, aux + 0x700); // name "test"
        put<void*>(atomic, 0x70,
                   reinterpret_cast<void*>(&fakeRenderCb));
        unsigned char* hier = aux + 0x1A00;
        std::memset(hier, 0, 0x80);
        put<int>(hier, 0x04, 8); // numNodes
        unsigned char* hnodes = aux + 0x1A80;
        std::memset(hnodes, 0, 8 * 0x18);
        for (int j = 0; j < 8; ++j)
            put<int>(hnodes, j * 0x18, j);
        put<void*>(hier, 0x18, hnodes); // pNodeInfo
        unsigned char* mats = aux + 0x1B00;
        std::memset(mats, 0, 8 * 0x40);
        for (int j = 0; j < 8; ++j) {
            put<float>(mats, j * 0x40 + 0x00, 1.0f);
            put<float>(mats, j * 0x40 + 0x14, 1.0f);
            put<float>(mats, j * 0x40 + 0x28, 1.0f);
        }
        put<void*>(hier, 0x10, mats); // matrix array view
        // Keyframe (identity quat) + ped frame data.
        unsigned char* key = aux + 0x1F80;
        std::memset(key, 0, 0x40);
        put<float>(key, 0x0C, 1.0f); // quat w
        unsigned char* fdata = aux + 0x1D00;
        std::memset(fdata, 0, 19 * 0x20);
        for (int j = 0; j < 19; ++j) {
            put<void*>(fdata, j * 0x20 + 0x10, key);
            put<int>(fdata, j * 0x20 + 0x18, j); // boneTag
        }
        for (int j = 0; j < 19; ++j) {
            put<void*>(s.pedBuf, 0x598 + j * 8,
                       fdata + j * 0x20);
            if (selfKind == 0)
                put<void*>(s.objBuf, 0x598 + j * 8,
                           fdata + j * 0x20);
        }
        // AnimBlendFrameData arg view at aux+0x800.
        put<void*>(aux, 0x810, key);
        put<int>(aux, 0x818, 1);
        s.pedBuf[0x548] = 1; // CharCreatedBy
        if (selfKind == 0) s.objBuf[0x548] = 1;
        if (!std::strcmp(sym, "_ZN12CPedTaskPair5FlushEv")) {
            // Pair-shaped self: recording task, not the
            // generic small-int pattern (delete wild).
            std::memset(s.objBuf, 0, 0x20);
            put<void*>(s.objBuf, 0, s.pedBuf);
            put<void*>(s.objBuf, 8, s.subBuf);
            put<int>(s.objBuf, 0x10, -1); // slot
            put<int>(s.objBuf, 0x14, 0);  // matchID
            s.objBuf[0x18] = 1;           // used
        }
        if (selfKind == 1 &&
            std::strstr(sym, "CPedDebugVisualiser")) {
            std::memset(s.objBuf, 0, 0x10);
        }
        if (selfKind == 4) {
            // Heap SArray data: dtor free() / Add realloc
            // must not touch fixture storage. Contents
            // seeded identically per side.
            auto heapPeds = [&]() {
                void** blk = static_cast<void**>(
                    std::calloc(8, sizeof(void*)));
                for (int j = 0; j < 8; ++j)
                    blk[j] = s.pedBuf;
                return blk;
            };
            auto heapPairs = [&]() {
                unsigned char* blk =
                    static_cast<unsigned char*>(
                        std::calloc(8, 0x20));
                put<void*>(blk, 0, s.pedBuf);
                put<void*>(blk, 8, s.subBuf);
                put<int>(blk, 0x10, -1);
                put<int>(blk, 0x14, 0);
                blk[0x18] = 1;
                return blk;
            };
            if (win == 0xa0) { // manager: 10 arrays
                for (int j = 0; j < 10; ++j) {
                    void** blk = heapPeds();
                    blk[0] = aux + 0x3100; // attractor
                    put<void*>(s.objBuf, j * 0x10 + 8, blk);
                }
            } else { // attractor: attract/arrived/pairs
                put<void*>(s.objBuf, 0x20, heapPeds());
                put<void*>(s.objBuf, 0x30, heapPeds());
                put<void*>(s.objBuf, 0x40, heapPairs());
            }
            unsigned char* at = aux + 0x3100;
            put<void*>(at, 0x20, heapPeds());
            put<void*>(at, 0x30, heapPeds());
            put<void*>(at, 0x40, heapPairs());
        }
    }
    if (mode >= 6) {
        // Batch49 mode 6 (variant _q): see header note.
        // Engine dispatch: RwRenderStateSet gate + slot,
        // real malloc/free.
        unsigned char* eng = s.engBuf;
        put<int>(eng, 0, 1);
        put<void*>(eng, 0x30,
                   reinterpret_cast<void*>(&fakeRasterOk));
        put<void*>(eng, 0x248,
                   reinterpret_cast<void*>(&fakeEngineMalloc));
        put<void*>(eng, 0x250,
                   reinterpret_cast<void*>(&fakeEngineFree));
        // Clump atomic list with the mode-5 atomic, its
        // hierarchy/skin plugin lanes, frame node name.
        unsigned char* cl = s.clumpBuf;
        unsigned char* atomic = aux + 0x1900;
        unsigned char* frame = aux + 0x1800;
        put<void*>(cl, 0x10, atomic + 0x60);
        put<void*>(cl, 0x18, atomic + 0x60);
        put<void*>(atomic, 0x60, cl + 0x10);
        put<void*>(atomic, 0x68, cl + 0x10);
        put<void*>(atomic, 0xA8, aux + 0x1A00); // hierarchy
        std::memset(frame + 0xB0, 0, 0x18);
        std::memcpy(frame + 0xB0,
                    std::strstr(sym, "StoreBoneArray")
                        ? "normal"
                        : "test",
                    7);
        // Geometry skin + mesh header + triangle/material
        // lanes; verts/normals/texcoords/bones in the
        // palette region, seeded identically per side.
        unsigned char* ge = cl + 0x180;
        unsigned char* skin = aux + 0x1C00;
        std::memset(skin, 0, 0x40);
        put<void*>(skin, 0x10, aux + 0x1B00); // skin-to-bone
        put<void*>(skin, 0x20, aux + 0x2300); // bone indices
        put<void*>(skin, 0x28, aux + 0x2400); // bone weights
        put<int>(skin, 0x30, 8);              // num bones view
        put<void*>(ge, 0xA8, skin);
        std::memset(aux + 0x1C40, 0, 0x40); // mesh header
        put<void*>(ge, 0x90, aux + 0x1C40);
        std::memset(aux + 0x1C80, 0, 0x80);
        put<void*>(aux + 0x1C80, 0x20, aux + 0x1D00);
        put<void*>(cl, 0x300, aux + 0x1C80); // clump data
        put<void*>(ge, 0x38, aux + 0x1CC0);  // triangles
        put<int16_t>(aux + 0x1CC0, 6, -1);   // no material
        put<void*>(ge, 0x28, aux + 0x1CE0);  // material list
        put<int>(ge, 0x30, 0);               // num materials
        unsigned char* mo = cl + 0x280;
        put<void*>(mo, 0x18, aux + 0x2000); // verts
        put<void*>(mo, 0x20, aux + 0x2100); // normals
        put<void*>(ge, 0x48, aux + 0x2200); // texCoords[0]
        for (int j = 0; j < 3; ++j) {
            put<float>(aux + 0x2000, j * 0xC, 1.0f + j);
            put<float>(aux + 0x2000, j * 0xC + 4, 2.0f);
            put<float>(aux + 0x2000, j * 0xC + 8, 3.0f);
            put<float>(aux + 0x2100, j * 0xC + 8, 1.0f);
            put<float>(aux + 0x2200, j * 8, 0.25f * j);
            put<float>(aux + 0x2200, j * 8 + 4, 0.5f);
            std::memset(aux + 0x2300 + j * 4, 0, 4);
            put<float>(aux + 0x2400, j * 0x10, 1.0f);
        }
        // IK self: slope/roll inside the no-op band (the
        // crash was the null hierarchy/clump-data read at
        // PitchForSlope entry, before the guards).
        if (selfKind == 14) {
            std::memset(s.objBuf + 8, 0, 0x20);
            put<float>(s.objBuf, 0x10, 0.005f); // slope pitch
        }
        // RotateTorso limb arg: real yaw/pitch floats
        // (generic 'D' handed it task-type ints).
        put<float>(aux + 0x3300, 0, 0.3f);
        put<float>(aux + 0x3300, 4, -0.2f);
        // Attractor: second identical pair so departure
        // re-task updates in place (no stack-pair copy
        // with uninitialised padding).
        if (selfKind == 4 && win == 0xd0) {
            unsigned char* pairs = get<unsigned char*>(
                s.objBuf, 0x40);
            if (pairs) {
                put<void*>(pairs, 0x20, s.pedBuf);
                put<void*>(pairs, 0x28, s.subBuf);
                put<int>(pairs, 0x30, -1);
                put<int>(pairs, 0x34, 0);
                pairs[0x38] = 1;
                put<int>(s.objBuf, 0x3C, 2); // pair entries
            }
        }
        // CivilianPed::ProcessControl early return.
        if (std::strstr(sym, "CCivilianPed14ProcessControl"))
            s.objBuf[0x548] = 3; // CharCreatedBy
        // Empty group: membership/intelligence Process
        // take their no-member paths.
        if (selfKind == 2) {
            std::memset(s.objBuf, 0, 0x4A0);
            put<void*>(s.objBuf, 0x10, s.objBuf);
            put<void*>(s.objBuf, 0x60, s.objBuf);
            std::memset(s.groupBuf, 0, sizeof s.groupBuf);
            put<void*>(s.groupBuf, 0x10, s.groupBuf);
            put<void*>(s.groupBuf, 0x60, s.groupBuf);
        }
        // Scanner pool ped (shared-pool slot 0 = entBuf):
        // intelligence + ped type lanes.
        put<void*>(s.entBuf, 0x538, s.intelBuf);
        put<int>(s.entBuf, 0x720, 0);
    }
    if (mode >= 7) {
        // Batch50 mode 7 (variant _r): see header note.
        // Geometry: empty triangle list so RpGeometryUnlock
        // rebuilds an empty mesh; refCount lane sane.
        unsigned char* ge = s.clumpBuf + 0x180;
        put<int>(ge, 0x18, 0); // numTriangles
        put<int16_t>(ge, 0x16, 2); // refCount
        // Attractor/manager pairs: replace in place.
        if (selfKind == 4 && win == 0xd0)
            put<int>(s.objBuf, 0x3C, 1); // pair entries
        put<int>(aux + 0x3100, 0x3C, 1); // at pair entries
        // Clothes desc: all model/texture keys 0 (mode 2
        // seeded 1+j, which sends CreateSkinnedClump /
        // ConstructPedModel into the texture DB).
        unsigned char* desc = aux + 0xC80;
        for (int j = 0; j < 10; ++j) {
            put<int>(desc, 0x08 + j * 4, 0);
            put<int>(desc, 0x30 + j * 4, 0);
        }
        // TryClothes string lanes: "-"/"-"/"torso".
        std::memcpy(aux + 0x720, "-", 2);
        std::memcpy(aux + 0x728, "torso", 6);
        // IK: torso orientation inside MoveLimb limits.
        if (selfKind == 14) {
            put<float>(s.objBuf, 0x08, 0.1f);  // torso yaw
            put<float>(s.objBuf, 0x0C, 0.05f); // torso pitch
        }
        // ConstructGeometryAndSkinArrays lanes (arg
        // override in runEntry): geometries[0] is the
        // fixture geometry, materials all null, out lanes
        // distinct and zeroed.
        std::memset(aux + 0x900, 0, 0x100);
        put<void*>(aux + 0x900, 0, ge);
    }
    if (mode >= 8) {
        // Batch51 mode 8 (variant _s): see header note.
        // Clothes desc fully zero (fat/strength 0); model
        // keys seeded in runEntry for the early-return.
        std::memset(aux + 0xC80, 0, 0x78);
        // Txd pool view: objects[0].pTxd = fixture dict.
        std::memset(aux + 0x1180, 0, 0x80);
        put<void*>(aux + 0x1190, 0, aux + 0x11A0);
        put<void*>(aux + 0x11A0, 0, s.clumpBuf + 0x300);
        // Scene camera view (zeroed lanes).
        std::memset(aux + 0x11C0, 0, 0x40);
        // IK hierarchy: 19 nodes/ids + 19 identity
        // matrices (frame 16 boneTag 16 must resolve).
        unsigned char* hier = aux + 0x1A00;
        unsigned char* hnodes = aux + 0xA00;
        std::memset(hnodes, 0, 19 * 0x18);
        for (int j = 0; j < 19; ++j)
            put<int>(hnodes, j * 0x18, j);
        put<int>(hier, 0x04, 19); // numNodes
        put<void*>(hier, 0x18, hnodes);
        unsigned char* mats = aux + 0x2000;
        std::memset(mats, 0, 19 * 0x40);
        for (int j = 0; j < 19; ++j) {
            put<float>(mats, j * 0x40 + 0x00, 1.0f);
            put<float>(mats, j * 0x40 + 0x14, 1.0f);
            put<float>(mats, j * 0x40 + 0x28, 1.0f);
        }
        put<void*>(hier, 0x10, mats);
        // BlendGeometry: single vertex.
        put<int>(s.clumpBuf + 0x180, 0x1C, 1);
        // Ped dtor: self is ped-pool slot 0; null the
        // vehicle/fire/cover cleanup lanes.
        if (std::strstr(sym, "PedD1Ev") ||
            std::strstr(sym, "PedD2Ev")) {
            s.shared[3].storage = s.objBuf;
            put<void*>(s.objBuf, 0x708, nullptr);
            put<void*>(s.objBuf, 0x900, nullptr);
            put<void*>(s.objBuf, 0x968, nullptr);
        }
        // Cop/Emergency ProcessControl: wanted level 0,
        // ped state dead (weapon update skipped).
        if (std::strstr(sym, "14ProcessControl")) {
            put<int>(aux + 0x1000, 0x2C, 0);
            put<int>(s.objBuf, 0x54C, 55); // PED_DEAD
        }
        // SitInLeaderCar: leader vehicle null guard.
        if (std::strstr(sym, "SitInLeaderCar"))
            put<void*>(s.pedBuf, 0x708, nullptr);
    }
    if (mode >= 9) {
        // Batch52 mode 9 (variant _t): see header.
        // Un-clobber aux+0x2000: hierarchy matrices back
        // at aux+0x1B00, 8 verts/normals/tex/bones.
        unsigned char* hier = aux + 0x1A00;
        put<void*>(hier, 0x10, aux + 0x1B00);
        for (int j = 0; j < 8; ++j) {
            put<float>(aux + 0x2000, j * 0xC, 1.0f + j);
            put<float>(aux + 0x2000, j * 0xC + 4, 2.0f);
            put<float>(aux + 0x2000, j * 0xC + 8, 3.0f);
            put<float>(aux + 0x2100, j * 0xC, 0.0f);
            put<float>(aux + 0x2100, j * 0xC + 4, 0.0f);
            put<float>(aux + 0x2100, j * 0xC + 8, 1.0f);
            put<float>(aux + 0x2200, j * 8, 0.25f * j);
            put<float>(aux + 0x2200, j * 8 + 4, 0.5f);
            std::memset(aux + 0x2300 + j * 4, 0, 4);
            std::memset(aux + 0x2400 + j * 0x10, 0, 0x10);
            put<float>(aux + 0x2400, j * 0x10, 1.0f);
        }
        put<int>(s.clumpBuf + 0x180, 0x1C, 8); // numVertices
        // Camera begin/end identity callbacks.
        put<void*>(aux + 0x11C0, 0x30,
                   reinterpret_cast<void*>(&fakeIdentity));
        put<void*>(aux + 0x11C0, 0x38,
                   reinterpret_cast<void*>(&fakeIdentity));
        // Empty BasePath string lane.
        aux[0x1200] = 0;
        // Intelligence pool storage in objBuf tail; dtor
        // self intelligence = pool slot 0 there.
        s.shared[10].storage = s.objBuf + 0x2000;
        if (std::strstr(sym, "PedD1Ev") ||
            std::strstr(sym, "PedD2Ev")) {
            std::memcpy(s.objBuf + 0x2000, s.intelBuf, 0x500);
            put<void*>(s.objBuf, 0x538, s.objBuf + 0x2000);
            put<void*>(s.objBuf + 0x2000, 0, s.objBuf);
        }
    }
    if (mode >= 10) {
        // Batch53 mode 10 (variant _u): see header.
        unsigned char* eng = s.engBuf;
        unsigned char* table = s.objBuf + 0x8000;
        std::memset(table, 0, 0x1000); // sqrt/invSqrt tables
        put<void*>(eng, 0, table); // render-state gate
        put<void*>(eng, 0x300, table);
        put<void*>(eng, 0x308, table);
        put<void*>(eng, 0x310,
                   reinterpret_cast<void*>(&fakeMultPoint));
        put<void*>(eng, 0x318,
                   reinterpret_cast<void*>(&fakeMultPoints));
        put<void*>(eng, 0x320,
                   reinterpret_cast<void*>(&fakeMultVector));
        put<void*>(eng, 0x328,
                   reinterpret_cast<void*>(&fakeMultVectors));
        // Hierarchy matrix array both lanes + currentAnim.
        unsigned char* hier = aux + 0x1A00;
        put<void*>(hier, 0x08, aux + 0x1B00);
        put<void*>(hier, 0x38, aux + 0x1F80);
        std::memset(aux + 0x1F80 + 0x40, 0, 8);
        // One association in the clump list (extract/
        // give round-trip in RebuildPlayer).
        unsigned char* sentinel = aux + 0x1C80;
        unsigned char* assoc = aux + 0x1280;
        std::memset(assoc, 0, 0x80);
        put<void*>(assoc, 0, g_genericVtable);
        put<void*>(sentinel, 0, assoc + 8);
        put<void*>(sentinel, 8, sentinel);
        put<void*>(assoc, 8, nullptr);
        put<void*>(assoc, 0x10, sentinel);
        // Model fixture: CreateInstance -> fixture clump.
        unsigned char* model = aux + 0x3C80;
        put<void*>(model, 0, modelVtable());
        put<void*>(model, 0x40, s.clumpBuf);
        put<void*>(model, 0x60, aux + 0x3D40); // hit col
        put<void*>(model, 0x98, s.clumpBuf);
        // Assoc groups: static associations + zero
        // hierarchy, anim block loaded.
        unsigned char* statics = s.objBuf + 0xD000;
        std::memset(statics, 0, 8 * 0x20);
        for (int j = 0; j < 8; ++j) {
            unsigned char* a = statics + j * 0x20;
            put<void*>(a, 0, g_genericVtable);
            put<int16_t>(a, 0x0A, static_cast<int16_t>(j));
            put<void*>(a, 0x18, s.objBuf + 0xD200);
        }
        std::memset(s.objBuf + 0xD200, 0, 0x80); // hierarchy
        std::memset(s.objBuf + 0xD300, 0, 0x40); // anim block
        s.objBuf[0xD300 + 0x10] = 1;             // loaded
        for (int grp = 0; grp < 64; ++grp) {
            unsigned char* g = s.assocGroups + grp * 0x20;
            put<void*>(g, 0, s.objBuf + 0xD300);
            put<void*>(g, 8, statics);
            put<int>(g, 0x10, 8);
            put<int>(g, 0x14, 0);
            put<int>(g, 0x18, grp);
        }
        // Texture DB with instance entries.
        unsigned char* db = s.objBuf + 0xA000;
        std::memset(db, 0, 0x118);
        put<void*>(db, 8, aux + 0x12E0); // name "player"
        unsigned char* entries = s.objBuf + 0xA200;
        std::memset(entries, 0, 16 * 0x1F);
        for (int i = 0; i < g_texCount; ++i) {
            unsigned char* e = entries + i * 0x1F;
            unsigned char* name = s.objBuf + 0xA500 + i * 0xA0;
            std::memcpy(name, g_texNames[i],
                        std::strlen(g_texNames[i]) + 1);
            put<void*>(e, 0, name);
            put<uint32_t>(e, 8, g_texHash[i]);
            put<uint16_t>(e, 0x13, 4); // width
            put<uint16_t>(e, 0x15, 4); // height
            put<void*>(e, 0x17, s.clumpBuf); // instance
        }
        put<int>(db, 0x20, 16);
        put<int>(db, 0x24, g_texCount);
        put<void*>(db, 0x28, entries);
        unsigned char* hashOff = s.objBuf + 0xA400;
        put<int>(hashOff, 0, 0);
        put<int>(hashOff, 4, g_texCount);
        put<int>(db, 0x100, 2);
        put<int>(db, 0x104, 2);
        put<void*>(db, 0x108, hashOff);
        put<int>(db, 0x110, 1); // numHashes
        // Render queue: multiThread, empty buffer.
        unsigned char* queue = s.objBuf + 0xB000;
        std::memset(queue, 0, 0x500);
        queue[0x3E8] = 1; // multiThread
        unsigned char* qbuf = s.objBuf + 0xB800;
        put<void*>(queue, 0x3F8, qbuf);          // queueStart
        put<void*>(queue, 0x400, qbuf + 0x4000); // queueEnd
        put<void*>(queue, 0x408, qbuf);          // renderPtr
        put<void*>(queue, 0x418, qbuf);          // mainPtr
        put<void*>(queue, 0x420, qbuf);          // mainWorkPtr
        // Dtor/ProcessControl: no weapon/goggles clump
        // to destroy out of the fixture.
        if (selfKind == 0) {
            put<void*>(s.objBuf, 0x650, nullptr);
            put<void*>(s.objBuf, 0x660, nullptr);
        }
        // Cutscene force-construct: normal/fat/ripped
        // atomics sharing the fixture geometry.
        if (std::strstr(sym, "RebuildCutscenePlayer")) {
            unsigned char* frame = aux + 0x1800;
            std::memset(frame + 0xB0, 0, 0x18);
            std::memcpy(frame + 0xB0, "normal", 7);
            static const char* const kNames[2] = {"fat",
                                                  "ripped"};
            unsigned char* prev = aux + 0x1900;
            for (int j = 0; j < 2; ++j) {
                unsigned char* atomic =
                    s.objBuf + 0xE000 + j * 0x200;
                unsigned char* aframe =
                    s.objBuf + 0xE400 + j * 0x200;
                std::memset(atomic, 0, 0x100);
                std::memset(aframe, 0, 0xC0);
                atomic[0] = 1;
                aframe[0] = 2;
                put<float>(aframe, 0x10, 1.0f);
                put<float>(aframe, 0x24, 1.0f);
                put<float>(aframe, 0x38, 1.0f);
                put<void*>(aframe, 0x90, aframe + 0x90);
                put<void*>(aframe, 0x98, aframe + 0x90);
                std::memcpy(aframe + 0xB0, kNames[j],
                            std::strlen(kNames[j]) + 1);
                put<void*>(atomic, 8, aframe);
                put<void*>(atomic, 0x20, atomic + 0x20);
                put<void*>(atomic, 0x28, atomic + 0x20);
                put<void*>(atomic, 0x30, s.clumpBuf + 0x180);
                put<void*>(atomic, 0x38, aframe);
                put<void*>(atomic, 0x70,
                           reinterpret_cast<void*>(
                               &fakeRenderCb));
                put<void*>(atomic, 0xA8, aux + 0x1A00);
                put<void*>(prev, 0x60, atomic + 0x60);
                put<void*>(atomic, 0x68, prev + 0x60);
                prev = atomic;
            }
            put<void*>(prev, 0x60, s.clumpBuf + 0x10);
            put<void*>(s.clumpBuf, 0x18, prev + 0x60);
        }
    }
    if (mode >= 11) {
        // Batch54 mode 11 (variant _w): see header.
        // Empty self-linked texturesInDict list in the
        // dict view at clump+0x300 (ConstructTextures
        // arg / cutscene txd-pool dict).
        if (std::strstr(sym, "ConstructTextures") ||
            std::strstr(sym, "RebuildCutscenePlayer")) {
            unsigned char* dict = s.clumpBuf + 0x300;
            put<void*>(dict, 0x10, dict + 0x10);
            put<void*>(dict, 0x18, dict + 0x10);
        }
    }
    if (mode >= 12) {
        // Batch55 mode 12 (variant _a): see header.
        unsigned char* hier = aux + 0x1A00;
        unsigned char* mats = s.objBuf + 0x10000;
        std::memset(mats, 0, 19 * 0x40);
        for (int j = 0; j < 19; ++j) {
            float* m = reinterpret_cast<float*>(mats + j * 0x40);
            m[0] = m[5] = m[10] = 1.0f;
        }
        put<void*>(hier, 0x08, mats);
        put<void*>(hier, 0x10, mats);
        put<void*>(aux + 0x1F80, 0x60,
                   reinterpret_cast<void*>(&fakeKeyFrameApply));
        for (unsigned char* buf : {s.pedBuf, s.objBuf}) {
            put<void*>(buf, 0x240, buf);
            put<void*>(buf, 0x348, buf);
            put<void*>(buf, 0x530, buf);
            put<float>(buf, 0x33C, -100.0f);
        }
        if (std::strstr(sym, "PedD1Ev") ||
            std::strstr(sym, "PedD2Ev")) {
            unsigned char* intel = s.objBuf + 0x2000;
            for (int off = 0x08; off < 0x60; off += 8)
                put<void*>(intel, off, nullptr);
            put<void*>(intel, 0x60, s.objBuf);
        }
    }
    if (mode >= 13) {
        // Batch56 mode 13 (variant _b): see header.
        // Real RwFrame lanes (objectList +0xA0, child
        // +0xB0, next +0xB8, root +0xC0); node name
        // moves to the plugin slot at +0xC8.
        auto fixFrame = [](unsigned char* frame) {
            char name[0x18];
            std::memcpy(name, frame + 0xB0, 0x18);
            put<void*>(frame, 0xA0, frame + 0xA0);
            put<void*>(frame, 0xA8, frame + 0xA0);
            put<void*>(frame, 0xB0, nullptr); // child
            put<void*>(frame, 0xB8, nullptr); // next
            put<void*>(frame, 0xC0, frame);   // root
            std::memcpy(frame + 0xC8, name, 0x18);
        };
        fixFrame(aux + 0x1800);
        if (std::strstr(sym, "RebuildCutscenePlayer")) {
            for (int j = 0; j < 2; ++j)
                fixFrame(s.objBuf + 0xE400 + j * 0x200);
        }
        // Clump destroy (dtor DeleteRwObject /
        // PreInstanceClump): empty light/camera lists.
        if (std::strstr(sym, "PedD1Ev") ||
            std::strstr(sym, "PedD2Ev") ||
            std::strstr(sym, "PreInstanceClump")) {
            unsigned char* cl = s.clumpBuf;
            put<void*>(cl, 0x20, cl + 0x20); // light list
            put<void*>(cl, 0x28, cl + 0x20);
            put<void*>(cl, 0x30, cl + 0x30); // camera list
            put<void*>(cl, 0x38, cl + 0x30);
        }
        if (std::strstr(sym, "14ProcessControl")) {
            // Idle standing cop/medic: SkipPhysics
            // path, buoyancy early return.
            put<int>(s.objBuf, 0x720,
                     std::strstr(sym, "CCopPed") ? 6 : 18);
            s.objBuf[0x584] |= 0x05; // standing|looking
            s.objBuf[0x585] &= ~0x01; // not in vehicle
            put<float>(s.objBuf, 0x68, 0.0f); // move speed
            put<float>(s.objBuf, 0x6C, 0.0f);
            put<float>(s.objBuf, 0x70, 0.0f);
            put<float>(s.objBuf, 0x634, 0.0f); // extracted
            put<float>(s.objBuf, 0x638, 0.0f);
            put<int>(s.objBuf, 0x550, 1); // PEDMOVE_STILL
            put<void*>(s.objBuf, 0x6D8, nullptr); // ground
            put<void*>(s.objBuf, 0x540, nullptr); // player data
            // Event scanner not due; recording task
            // simple with self subtask (ManageTasks
            // must not delete subBuf).
            put<int>(s.intelBuf, 0x2D0, 2000000000);
            put<int>(s.subBuf, 0x1C, 1); // IsSimpleTask
            put<void*>(s.subBuf, 0x10, s.subBuf);
            for (int off = 0x28; off < 0x60; off += 8)
                put<void*>(s.intelBuf, off, nullptr);
            put<void*>(s.intelBuf, 0x20, s.subBuf);
            // Intelligence/task-manager/event-handler
            // m_pPed lanes point at the self ped (the
            // event-handler lane +0x68 was zero).
            put<void*>(s.intelBuf, 0, s.objBuf);
            put<void*>(s.intelBuf, 0x60, s.objBuf);
            put<void*>(s.intelBuf, 0x68, s.objBuf);
            s.objBuf[0x58E] |= 0x40; // dont accept IK look-ats
        }
    }
    if (mode >= 14) {
        // Batch57 mode 14 (variant _c): see header.
        // Explicit model-info lanes the ctor/SetModel-
        // Index/speech paths read (fixture was mostly
        // zero by accident; make it deliberate).
        unsigned char* model = aux + 0x3C80;
        put<int16_t>(model, 0x24, 0);      // txd index
        put<int>(model, 0x50, 0);          // motion anim group
        put<int>(model, 0x54, 4);          // default ped type
        put<int>(model, 0x58, 0);          // ped stats index
        put<void*>(model, 0x60, aux + 0x3D40); // hit col
        put<int16_t>(model, 0x6C, 0);      // audio ped type
        put<int16_t>(model, 0x6E, 0);      // first voice
        put<int16_t>(model, 0x70, 0);      // last voice
        put<int16_t>(model, 0x72, 0);      // next voice
        // RpSkin real lanes: numBones +0x00 (the old
        // fixture wrote it at +0x30, the platform
        // maxWeights lane, so GetNumBones read 0).
        unsigned char* skin = aux + 0x1C00;
        std::memset(skin + 0x38, 0, 8);    // used bone list
        put<int>(skin, 0x00, 8);           // numBones
        put<int>(skin, 0x04, 8);           // numUsedBones
        put<void*>(skin, 0x08, skin + 0x38);
        put<void*>(skin, 0x10, aux + 0x1B00); // inv matrices
        put<int>(skin, 0x18, 1);           // maxWeights
        put<void*>(skin, 0x20, aux + 0x2300); // bone indices
        put<void*>(skin, 0x28, aux + 0x2400); // bone weights
        put<int>(skin, 0x30, 1);           // platform maxWeights
        // Interpolator keyframe sizes (HAnimOpen uses
        // 0x30); the cutscene hierarchy create reads
        // currentAnim+0x40, which was zero.
        put<int>(aux + 0x1F80, 0x40, 0x30);
        put<int>(aux + 0x1F80, 0x44, 0x30);
        // Geometry in stream/construct shape: flags
        // 0x35 (as ConstructGeometryAndSkinArrays
        // creates), one texcoord set + prelit lane,
        // empty material list/mesh, no rep entry.
        unsigned char* ge = s.clumpBuf + 0x180;
        std::memset(aux + 0x1C40, 0, 0x40); // mesh header
        std::memset(aux + 0x2280, 0, 8 * 4); // prelit
        put<int>(ge, 0x10, 0x35);          // flags
        put<int16_t>(ge, 0x14, 0);         // lockedSinceLastInst
        put<int16_t>(ge, 0x16, 2);         // refCount
        put<int>(ge, 0x18, 0);             // numTriangles
        put<int>(ge, 0x1C, 8);             // numVertices
        put<int>(ge, 0x20, 1);             // numMorphTargets
        put<int>(ge, 0x24, 1);             // numTexCoordSets
        put<void*>(ge, 0x28, aux + 0x1CE0); // materials
        put<int>(ge, 0x30, 0);             // numMaterials
        put<int>(ge, 0x34, 0);             // matList space
        put<void*>(ge, 0x38, aux + 0x1CC0); // triangles
        put<void*>(ge, 0x40, aux + 0x2280); // preLitLum
        put<void*>(ge, 0x48, aux + 0x2200); // texCoords[0]
        for (int j = 1; j < 8; ++j)
            put<void*>(ge, 0x48 + j * 8, nullptr);
        put<void*>(ge, 0x88, nullptr);     // vertex buffer
        put<void*>(ge, 0x90, aux + 0x1C40); // mesh
        put<void*>(ge, 0x98, nullptr);     // rep entry
        put<void*>(ge, 0xA0, s.clumpBuf + 0x280); // morph
        put<void*>(ge, 0xA8, skin);        // skin plugin slot
        // Atomic/clump/frame plugin + list lanes.
        unsigned char* atomic = aux + 0x1900;
        put<void*>(atomic, 0x50, nullptr); // world
        put<void*>(atomic, 0x58, s.clumpBuf); // clump
        put<float>(atomic, 0x38, 0.0f);    // bounding sphere
        put<float>(atomic, 0x3C, 0.0f);
        put<float>(atomic, 0x40, 0.0f);
        put<float>(atomic, 0x44, 2.0f);
        put<int>(atomic, 0x78, 0);         // interpolator flags
        put<void*>(atomic, 0xA0, nullptr); // pipeline
        put<void*>(atomic, 0xA8, aux + 0x1A00); // hierarchy
        put<int16_t>(atomic, 0xB0, -1);    // visibility model
        put<uint16_t>(atomic, 0xB2, 0);    // visibility id
        unsigned char* frame = aux + 0x1800;
        put<int>(frame, 0xE0, 0);          // HAnim id
        put<void*>(frame, 0xE8, nullptr);  // HAnim hierarchy
        put<void*>(frame, 0xF0, nullptr);  // visibility info
        unsigned char* cl = s.clumpBuf;
        put<void*>(cl, 0x40,
                   reinterpret_cast<void*>(&fakeIdentity));
        put<void*>(cl, 0x48, nullptr);
        put<int>(cl, 0x5C, 255);           // visibility alpha
        if (std::strstr(sym, "14ProcessControl")) {
            // Terminal simple recording task: the
            // mode-13 self subtask made GetSimplest-
            // Task loop forever (the two timeouts).
            put<void*>(s.subBuf, 0x08, nullptr); // parent
            put<void*>(s.subBuf, 0x10, nullptr); // subtask
            put<int>(s.subBuf, 0x1C, 1);         // simple
            put<int>(s.objBuf, 0x54C, 55);       // PED_DEAD
            put<int>(s.intelBuf, 0x2D0, 2000000000);
        }
        if (std::strstr(sym, "PreInstanceClump")) {
            // Empty light/camera lists (mode 13) plus
            // a morph bounding sphere in shape.
            unsigned char* mo = s.clumpBuf + 0x280;
            put<void*>(mo, 0, ge);
            put<float>(mo, 0x08, 0.0f);
            put<float>(mo, 0x0C, 0.0f);
            put<float>(mo, 0x10, 0.0f);
            put<float>(mo, 0x14, 2.0f);
            put<void*>(mo, 0x18, aux + 0x2000); // verts
            put<void*>(mo, 0x20, aux + 0x2100); // normals
        }
        if (std::strstr(sym, "RebuildCutscenePlayer") ||
            std::strstr(sym, "ConstructTextures")) {
            // Txd-def + dict lanes: refcount/parent,
            // empty texturesInDict and lInInstance.
            unsigned char* txdDef = aux + 0x11A0;
            put<void*>(txdDef, 0, s.clumpBuf + 0x300);
            put<int16_t>(txdDef, 0x08, 1);  // refCount
            put<int16_t>(txdDef, 0x0A, -1); // parentId
            put<int>(txdDef, 0x0C, 0);      // hash key
            std::memcpy(txdDef + 0x10, "player", 7);
            txdDef[0x24] = 0;               // dbname
            unsigned char* dict = s.clumpBuf + 0x300;
            put<void*>(dict, 0x10, dict + 0x10);
            put<void*>(dict, 0x18, dict + 0x10);
            put<void*>(dict, 0x20, dict + 0x20);
            put<void*>(dict, 0x28, dict + 0x20);
        }
        if (std::strstr(sym, "RebuildCutscenePlayer")) {
            // Fat/ripped atomics/frames in the same
            // plugin/list shape as the normal atomic.
            for (int j = 0; j < 2; ++j) {
                unsigned char* a =
                    s.objBuf + 0xE000 + j * 0x200;
                unsigned char* f =
                    s.objBuf + 0xE400 + j * 0x200;
                put<void*>(a, 0x50, nullptr);
                put<void*>(a, 0x58, s.clumpBuf);
                put<float>(a, 0x38, 0.0f);
                put<float>(a, 0x3C, 0.0f);
                put<float>(a, 0x40, 0.0f);
                put<float>(a, 0x44, 2.0f);
                put<void*>(a, 0xA0, nullptr);
                put<int16_t>(a, 0xB0, -1);
                put<uint16_t>(a, 0xB2, 0);
                put<int>(f, 0xE0, 0);
                put<void*>(f, 0xE8, nullptr);
                put<void*>(f, 0xF0, nullptr);
            }
        }
        if (std::strstr(sym, "ConstructTextures")) {
            // Fixture texture/raster explicit lanes
            // (clumpBuf multi-view): cFormat at raster
            // +0x2E, not the cType byte +0x2C.
            unsigned char* ra = s.clumpBuf + 0x100;
            put<void*>(ra, 0, nullptr);     // parent
            put<void*>(ra, 0x08, aux + 0x2000); // cpPixels
            put<void*>(ra, 0x10, aux + 0x2000); // palette
            put<int>(ra, 0x18, 4);          // width
            put<int>(ra, 0x1C, 4);          // height
            put<int>(ra, 0x20, 32);         // depth
            put<int>(ra, 0x24, 16);         // stride
            ra[0x2C] = 0;                   // cType
            ra[0x2D] = 0;                   // cFlags
            ra[0x2E] = 4;                   // cFormat
            put<void*>(s.clumpBuf, 0, ra);  // texture raster
            put<void*>(s.clumpBuf, 8,
                       s.clumpBuf + 0x300); // texture dict
            std::memcpy(s.clumpBuf + 0x20, "test", 5);
            s.clumpBuf[0x40] = 0;           // mask
            put<int>(s.clumpBuf, 0x60, 2);  // filterAddressing
            put<int>(s.clumpBuf, 0x64, 1);  // refCount
            // DB entries fully loaded (status 3 in
            // the +0x0C bitfield): GetRWTexture then
            // returns the instance without streaming.
            unsigned char* entries = s.objBuf + 0xA200;
            for (int i = 0; i < g_texCount; ++i)
                put<uint16_t>(entries + i * 0x1F, 0x0C,
                              0x3000);
        }
    }
    if (mode >= 15) {
        // Batch58 mode 15 (variant _d): see header.
        // MatrixGlobals at eng+0x340: freeList null,
        // optimizations 0, multFn eng+0x350.
        unsigned char* eng = s.engBuf;
        put<void*>(eng, 0x340, nullptr);
        put<int>(eng, 0x348, 0);
        put<void*>(eng, 0x350,
                   reinterpret_cast<void*>(
                       &fakeMatrixMultiply));
        // RwTextureGlobals at eng+0x380 (textureModule
        // globalsOffset was likewise unseeded, so
        // RwTexDictionaryCreate inserted its instance
        // link into eng+0 and clobbered the render-
        // state gate): instance list self-linked,
        // free lists null (fake alloc ignores them),
        // current dict null, find callback zero.
        std::memset(eng + 0x380, 0, 0x60);
        put<void*>(eng, 0x380, eng + 0x380);
        put<void*>(eng, 0x388, eng + 0x380);
        put<void*>(eng, 0x3B0,
                   reinterpret_cast<void*>(&fakeGeneric));
        // Engine string-uppercase dispatch slot
        // (+0x230): GetModelCDName branches through
        // it in ConvertBufferToObject; it was zero.
        put<void*>(eng, 0x230,
                   reinterpret_cast<void*>(&fakeUppercase));
        // Rev GetModelCDName double-derefs the engine
        // (At<Fn>(*RwEngineInstance, 0x230)); eng[0]
        // is the mode-10 table at objBuf+0x8000, so
        // seed the same slot there too. Orig reads
        // eng+0x230 directly (single deref).
        put<void*>(s.objBuf + 0x8000, 0x230,
                   reinterpret_cast<void*>(&fakeUppercase));
        // ClumpData numBones: IsInitialized gate for
        // GetFirstAssociation (PlayFootSteps).
        put<int>(aux + 0x1C80, 0x10, 19);
        // Atomic repEntry/lFrame/sync real lanes.
        auto fixAtomic = [](unsigned char* a) {
            put<void*>(a, 0x10, a + 0x10); // lFrame next
            put<void*>(a, 0x18, a + 0x10); // lFrame prev
            put<void*>(a, 0x20,
                       reinterpret_cast<void*>(
                           &fakeIdentity)); // sync
            put<void*>(a, 0x28, nullptr);  // repEntry
        };
        fixAtomic(aux + 0x1900);
        if (std::strstr(sym, "RebuildCutscenePlayer")) {
            for (int j = 0; j < 2; ++j)
                fixAtomic(s.objBuf + 0xE000 + j * 0x200);
        }
        // Texture DB name in the relocated lane.
        put<void*>(s.objBuf + 0xA000, 8,
                   s.objBuf + 0x11480);
        // Frame visibility slot (+0xF0) holds the
        // clump model info (GetClumpModelInfo reads
        // *FrameInfo; RemoveWeaponModel RemoveRefs
        // it) and the dirty-list link (+0x10/+0x18)
        // is self-linked so frame destroy can unlink
        // it (privateFlags dirty bits are set in the
        // fixture pattern).
        auto fixFrame15 = [&](unsigned char* f) {
            put<void*>(f, 0x10, f + 0x10);
            put<void*>(f, 0x18, f + 0x10);
            put<void*>(f, 0xF0, aux + 0x3C80);
        };
        fixFrame15(aux + 0x1800);
        if (std::strstr(sym, "RebuildCutscenePlayer")) {
            for (int j = 0; j < 2; ++j)
                fixFrame15(s.objBuf + 0xE400 + j * 0x200);
        }
        if (std::strstr(sym, "14ProcessControl")) {
            // Recording task ProcessPed slot (9) must
            // return false; the shared fake slot is
            // fakeSetSubTask, which wrote the ped into
            // the subtask lane and ManageTasks then
            // walked into the ped vtable.
            static void* taskVt[16];
            for (int j = 0; j < 16; ++j)
                taskVt[j] = g_fakeVtable[j];
            taskVt[9] =
                reinterpret_cast<void*>(&fakeGeneric);
            put<void*>(s.subBuf, 0, taskVt);
        }
    }
    if (mode >= 16) {
        // Batch59 mode 16 (variant _e): see header.
        // Real ped clump shape for the ctor
        // SetModelIndex path: hierarchy nodeIDs are
        // root 0 + the ConvertPedNode2BoneTag table,
        // so FillFrameArray node i resolves to frame
        // index i instead of -1 (frames[-1] heap
        // header) for the 14 tags outside 0..18.
        static const int kNodeIds[19] = {
            0,  3,  5,  32, 22, 34, 24, 41, 51, 43,
            53, 52, 42, 33, 23, 31, 21, 4,  8};
        unsigned char* hnodes = aux + 0xA00;
        for (int j = 0; j < 19; ++j)
            put<int>(hnodes, j * 0x18, kNodeIds[j]);
        // Skin numBones 19 (frame array holds every
        // resolved index; was 8, so node 18 also
        // landed one past the array) with 19
        // identity skin-to-bone matrices in the free
        // objBuf tail (SkinGetBonePositionsToTable
        // reads matrices[i] for i < numBones; the
        // old aux+0x1B00 array held only 8 and the
        // rest aliased skin/clumpData fixture).
        // Identity + zero node flags => zero bone
        // positions on both sides.
        unsigned char* skin = aux + 0x1C00;
        put<int>(skin, 0x00, 19); // numBones
        unsigned char* invMats = s.objBuf + 0x11800;
        std::memset(invMats, 0, 19 * 0x40);
        for (int j = 0; j < 19; ++j) {
            float* m = reinterpret_cast<float*>(
                invMats + j * 0x40);
            m[0] = m[5] = m[10] = 1.0f;
        }
        put<void*>(skin, 0x10, invMats);
    }
    (void)iter;
}

// Classify a pointer against one side's fixtures.
long ptrClass(Side& s, const void* p) {
    if (!p) return -1;
    const int64_t sv = static_cast<int64_t>(
        reinterpret_cast<uint64_t>(p));
    if (sv > -0x100000 && sv < 0x100000) return static_cast<long>(sv);
    const uint64_t v = reinterpret_cast<uint64_t>(p);
    long t = s.task.offsetOf(v);
    if (t >= 0) return t / 0xA8;
    long a = s.alloc.offsetOf(v);
    if (a >= 0) return 0x100 + a / 0x30;
    auto rel = [](uint64_t v, const void* base, size_t n) -> long {
        const uint64_t b = reinterpret_cast<uint64_t>(base);
        return v >= b && v < b + n ? static_cast<long>(v - b) : -1;
    };
    long e = rel(v, s.entBuf, sizeof s.entBuf);
    if (e >= 0) return 0x1000 + e;
    if (rel(v, s.subBuf, sizeof s.subBuf) >= 0) return 0x2000;
    if (rel(v, s.objBuf, sizeof s.objBuf) >= 0) return 0x2001;
    if (rel(v, s.pedBuf, sizeof s.pedBuf) >= 0) return 0x2002;
    long i = rel(v, s.intelBuf, sizeof s.intelBuf);
    if (i >= 0) return 0x3000 + i;
    long x = rel(v, s.auxBuf, sizeof s.auxBuf);
    if (x >= 0) return 0x4000 + x;
    if (rel(v, s.matBuf, sizeof s.matBuf) >= 0) return 0x5000;
    long ev = rel(v, s.eventBuf, sizeof s.eventBuf);
    if (ev >= 0) return 0x6000 + ev;
    long cl = rel(v, s.clumpBuf, sizeof s.clumpBuf);
    if (cl >= 0) return 0x7000 + cl;
    long as = rel(v, s.assocGroups, sizeof s.assocGroups);
    if (as >= 0) return 0x8000 + as;
    long gr = rel(v, s.groupBuf, sizeof s.groupBuf);
    if (gr >= 0) return 0x9000 + gr;
    return 0x7FFF; // heap/other, both sides must agree on class
}


// True when [p, p+n) is mapped (wave 8); guards the heap-lane
// compare against wild addresses formed by scalar field
// pairs. Wave 11/12 lacked this guard: expectNorm memcpy'd
// any ptr-like lane pair, so a wild lane crashed the compare
// itself and was recorded as a body crash (triage r12).
bool mapped(const void* p, size_t n) {
    static const long page = sysconf(_SC_PAGESIZE);
    const uintptr_t a =
        static_cast<uintptr_t>(untag(reinterpret_cast<uint64_t>(p)));
    const uintptr_t start = a & ~static_cast<uintptr_t>(page - 1);
    const uintptr_t end = (a + n + page - 1) &
                          ~static_cast<uintptr_t>(page - 1);
    unsigned char vec[8] = {};
    if ((end - start) / page > sizeof vec) return false;
    return mincore(reinterpret_cast<void*>(start),
                   end - start, vec) == 0;
}

// Compare buffers with pointer-lane normalisation (wave 8).
void expectNorm(dt::Ctx& c, const unsigned char* obuf,
                const unsigned char* rbuf, size_t n, Guards& g,
                const void* fnO, const void* fnR, int patSeed,
                const char* what) {
    static unsigned char ob[0x14000], rb[0x14000];
    std::memcpy(ob, obuf, n);
    std::memcpy(rb, rbuf, n);
    if (patSeed >= 0) {
        for (size_t i = 0; i < n; ++i) {
            unsigned char pat = static_cast<unsigned char>(
                patSeed + i * 37 + (i >> 3));
            if (ob[i] == pat) rb[i] = pat;
        }
    }
    const uint64_t fo = reinterpret_cast<uint64_t>(fnO);
    const uint64_t fr = reinterpret_cast<uint64_t>(fnR);
    auto relOff = [](uint64_t p, const void* base, size_t size) -> long {
        const uint64_t b = reinterpret_cast<uint64_t>(base);
        return p >= b && p < b + size ? static_cast<long>(p - b) : -1;
    };
    for (size_t off = 0; off + 8 <= n; off += 8) {
        const uint64_t a = untag(get<uint64_t>(ob, off));
        const uint64_t b = untag(get<uint64_t>(rb, off));
        if (a == b) continue;
        if (off == 0) { // vtable lane
            put<uint64_t>(ob, off, 0xB000);
            put<uint64_t>(rb, off, 0xB000);
            continue;
        }
        if (!ptrLike(a) || !ptrLike(b)) {
            // Batch48: unaligned pointer lane (rodata string
            // / name pointer; low bytes a3/29 in every _y
            // case) -- mask only when both values lie near
            // their own library's function address, which a
            // scalar pair would have to coincide with in
            // both libs. Other unaligned lanes stay raw.
            if (a > fo - 0x8000000 && a < fo + 0x8000000 &&
                b > fr - 0x8000000 && b < fr + 0x8000000) {
                put<uint64_t>(ob, off, 0xB006);
                put<uint64_t>(rb, off, 0xB006);
            }
            continue;
        }
        // Classify a pointer pair against the fixture
        // pools/buffers. Reused for lanes inside a heap
        // pointee head below (batch47): the head compare
        // previously masked only head+0, so a vtable/
        // fixture pointer at head+8/+0x10 failed raw on
        // its low byte (all 18 ped _y cases, aux head
        // @8 orig=a3 rev=29) even when both sides held
        // the equivalent pointer lane.
        auto classify = [&](uint64_t x, uint64_t y,
                            long& px, long& py) {
            px = -1; py = -1;
            auto tryPool = [&](auto& poolO, auto& poolR) {
                if (px >= 0) return;
                px = poolO.offsetOf(x);
                py = poolR.offsetOf(y);
                if (px < 0) py = -1;
            };
            tryPool(g.o.task, g.r.task);
            tryPool(g.o.alloc, g.r.alloc);
            tryPool(g.o.point, g.r.point);
            tryPool(g.o.node, g.r.node);
            tryPool(g.o.patrol, g.r.patrol);
            auto tryBuf = [&](const void* baseO,
                              const void* baseR,
                              size_t size, long tag) {
                if (px >= 0) return;
                long ox = relOff(x, baseO, size);
                long oy = relOff(y, baseR, size);
                if (ox >= 0 && oy >= 0) {
                    px = tag + ox; py = tag + oy;
                }
            };
            tryBuf(g.o.entBuf, g.r.entBuf,
                   sizeof g.o.entBuf, 0x10000);
            tryBuf(g.o.pedBuf, g.r.pedBuf,
                   sizeof g.o.pedBuf, 0x20000);
            tryBuf(g.o.objBuf, g.r.objBuf,
                   sizeof g.o.objBuf, 0x30000);
            tryBuf(g.o.subBuf, g.r.subBuf,
                   sizeof g.o.subBuf, 0x40000);
            tryBuf(g.o.intelBuf, g.r.intelBuf,
                   sizeof g.o.intelBuf, 0x50000);
            tryBuf(g.o.auxBuf, g.r.auxBuf,
                   sizeof g.o.auxBuf, 0x60000);
            tryBuf(g.o.matBuf, g.r.matBuf,
                   sizeof g.o.matBuf, 0x70000);
            tryBuf(g.o.nodes, g.r.nodes,
                   sizeof g.o.nodes, 0x80000);
            tryBuf(g.o.eventBuf, g.r.eventBuf,
                   sizeof g.o.eventBuf, 0x90000);
            tryBuf(g.o.clumpBuf, g.r.clumpBuf,
                   sizeof g.o.clumpBuf, 0xA0000);
            tryBuf(g.o.assocGroups, g.r.assocGroups,
                   sizeof g.o.assocGroups, 0xB0000);
            tryBuf(g.o.groupBuf, g.r.groupBuf,
                   sizeof g.o.groupBuf, 0xC0000);
        };
        long pa = -1, pb = -1;
        classify(a, b, pa, pb);
        if (pa >= 0 && pa == pb) {
            put<uint64_t>(ob, off, 0xB001);
            put<uint64_t>(rb, off, 0xB001);
            continue;
        }
        const bool nearO = a > fo - 0x8000000 && a < fo + 0x8000000;
        const bool nearR = b > fr - 0x8000000 && b < fr + 0x8000000;
        if (nearO && nearR) { // vtable / function lane
            put<uint64_t>(ob, off, 0xB002);
            put<uint64_t>(rb, off, 0xB002);
        } else if (!(nearO && nearR) && pa < 0 && pb < 0 &&
                   mapped(reinterpret_cast<const void*>(a), 0x1C) &&
                   mapped(reinterpret_cast<const void*>(b), 0x1C)) {
            // Heap pointee (clone/string): compare head with
            // its vtable lane masked (wave 8).
            unsigned char ha[0x1C], hb[0x1C];
            std::memcpy(ha, reinterpret_cast<const void*>(a), sizeof ha);
            std::memcpy(hb, reinterpret_cast<const void*>(b), sizeof hb);
            std::memset(ha, 0, 8);
            std::memset(hb, 0, 8);
            // Normalise pointer lanes inside the head
            // (+8/+0x10) by the same rules as top-level
            // lanes: same fixture offset, or both near
            // their own library's function (vtable slot),
            // or same-arena heap. Scalar lanes still
            // compare raw.
            for (size_t hoff = 8; hoff + 8 <= sizeof ha;
                 hoff += 8) {
                const uint64_t hx =
                    untag(get<uint64_t>(ha, hoff));
                const uint64_t hy =
                    untag(get<uint64_t>(hb, hoff));
                // Batch48: no ptrLike gate here -- an
                // unaligned rodata/name pointer at head+8
                // (low bytes a3/29, every _y case) was
                // rejected before the near-lib rule could
                // fire. classify() range-checks fixture
                // lanes itself; the same-arena rule below
                // additionally requires both sides mapped.
                if (hx == hy)
                    continue;
                long px = -1, py = -1;
                classify(hx, hy, px, py);
                const bool hNearO =
                    hx > fo - 0x8000000 &&
                    hx < fo + 0x8000000;
                const bool hNearR =
                    hy > fr - 0x8000000 &&
                    hy < fr + 0x8000000;
                if ((px >= 0 && px == py) ||
                    (hNearO && hNearR) ||
                    (px < 0 && py < 0 && ptrLike(hx) &&
                     ptrLike(hy) &&
                     mapped(reinterpret_cast<const void*>(hx),
                            1) &&
                     mapped(reinterpret_cast<const void*>(hy),
                            1) &&
                     (hx > hy ? hx - hy < 0x100000
                              : hy - hx < 0x100000))) {
                    put<uint64_t>(ha, hoff, 0xB005);
                    put<uint64_t>(hb, hoff, 0xB005);
                }
            }
            // Batch59 mode 16: the 0x1C head truncates
            // the +0x18 lane to its low half, so a
            // pointer there (clumpData extracted-
            // velocity = &self.m_extractedVelocity,
            // intelligence task lanes) failed raw on
            // the side base address even when both
            // sides held the equivalent lane. Read the
            // full lane and apply the same rules as
            // +8/+0x10; a scalar at +0x18 (frame
            // boneTag) is not ptrLike and still
            // compares raw.
            if (g.curMode >= 16 &&
                mapped(reinterpret_cast<const void*>(a),
                       0x20) &&
                mapped(reinterpret_cast<const void*>(b),
                       0x20)) {
                const uint64_t hx = untag(
                    get<uint64_t>(
                        reinterpret_cast<const unsigned char*>(
                            a),
                        0x18));
                const uint64_t hy = untag(
                    get<uint64_t>(
                        reinterpret_cast<const unsigned char*>(
                            b),
                        0x18));
                if (hx != hy && ptrLike(hx) &&
                    ptrLike(hy)) {
                    long px = -1, py = -1;
                    classify(hx, hy, px, py);
                    const bool hNearO =
                        hx > fo - 0x8000000 &&
                        hx < fo + 0x8000000;
                    const bool hNearR =
                        hy > fr - 0x8000000 &&
                        hy < fr + 0x8000000;
                    if ((px >= 0 && px == py) ||
                        (hNearO && hNearR) ||
                        (px < 0 && py < 0 &&
                         mapped(reinterpret_cast<
                                    const void*>(hx),
                                1) &&
                         mapped(reinterpret_cast<
                                    const void*>(hy),
                                1) &&
                         (hx > hy ? hx - hy < 0x100000
                                  : hy - hx < 0x100000))) {
                        put<uint32_t>(ha, 0x18, 0xB005);
                        put<uint32_t>(hb, 0x18, 0xB005);
                    }
                }
            }
            // Batch48: distinct tag + lane offset so a
            // head+8 diff is distinguishable from a
            // top-level aux+8 diff in the jsonl.
            char headTag[600];
            std::snprintf(headTag, sizeof headTag,
                          "%s [head@%zu]", what, off);
            c.expectMem(ha, hb, sizeof ha, headTag);
            put<uint64_t>(ob, off, 0xB003);
            put<uint64_t>(rb, off, 0xB003);
        } else if (!(nearO && nearR) && pa < 0 && pb < 0 &&
                   (a > b ? a - b < 0x100000 : b - a < 0x100000)) {
            // Same-arena heap lane whose pointee head could
            // not be read (wave 8 triage r11): mask without
            // dereferencing. Wild scalar-pair lanes differ by
            // far more and still fail raw -- as a recorded
            // failure, not a compare crash.
            put<uint64_t>(ob, off, 0xB004);
            put<uint64_t>(rb, off, 0xB004);
        }
    }
    c.expectMem(ob, rb, n, what);
}

void expectSideState(dt::Ctx& c, Guards& g, const void* fnO,
                     const void* fnR, int iter, const char* what,
                     int win) {
    char tag[560];
    auto tagged = [&](const char* buf) {
        std::snprintf(tag, sizeof tag, "%s [%s]", what, buf);
        return tag;
    };
    expectNorm(c, g.o.objBuf, g.r.objBuf, win, g, fnO, fnR, -1, tagged("self"));
    expectNorm(c, g.o.groupBuf, g.r.groupBuf, sizeof g.o.groupBuf,
               g, fnO, fnR, -1, tagged("group"));
    expectNorm(c, g.o.globSnap, g.r.globSnap, g.globBytes, g, fnO,
               fnR, -1, tagged("glob"));
    expectNorm(c, g.o.subBuf, g.r.subBuf, 0xA8, g, fnO, fnR, -1, tagged("sub"));
    expectNorm(c, g.o.pedBuf, g.r.pedBuf, sizeof g.o.pedBuf, g, fnO,
               fnR, -1, tagged("ped"));
    expectNorm(c, g.o.entBuf, g.r.entBuf, 0x1000, g, fnO, fnR, -1, tagged("ent"));
    expectNorm(c, g.o.intelBuf, g.r.intelBuf, sizeof g.o.intelBuf, g,
               fnO, fnR, -1, tagged("intel"));
    expectNorm(c, g.o.auxBuf, g.r.auxBuf, sizeof g.o.auxBuf, g, fnO,
               fnR, -1, tagged("aux"));
    expectNorm(c, g.o.matBuf, g.r.matBuf, sizeof g.o.matBuf, g, fnO,
               fnR, -1, tagged("mat"));
    expectNorm(c, g.o.eventBuf, g.r.eventBuf, sizeof g.o.eventBuf, g,
               fnO, fnR, -1, tagged("event"));
    expectNorm(c, g.o.clumpBuf, g.r.clumpBuf, sizeof g.o.clumpBuf, g,
               fnO, fnR, -1, tagged("clump"));
    expectNorm(c, g.o.assocGroups, g.r.assocGroups,
               sizeof g.o.assocGroups, g, fnO, fnR, -1, tagged("assoc"));
    expectNorm(c, g.o.task.storage, g.r.task.storage,
               sizeof g.o.task.storage, g, fnO, fnR, 0x33 + iter, what);
    expectNorm(c, g.o.alloc.storage, g.r.alloc.storage,
               sizeof g.o.alloc.storage, g, fnO, fnR, 0x41 + iter, what);
    expectNorm(c, g.o.point.storage, g.r.point.storage,
               sizeof g.o.point.storage, g, fnO, fnR, 0x31, what);
    expectNorm(c, g.o.node.storage, g.r.node.storage,
               sizeof g.o.node.storage, g, fnO, fnR, 0x47, what);
    expectNorm(c, g.o.patrol.storage, g.r.patrol.storage,
               sizeof g.o.patrol.storage, g, fnO, fnR, 0x59, what);
    c.expectMem(g.o.task.flags, g.r.task.flags, sizeof g.o.task.flags, what);
    c.expectMem(g.o.alloc.flags, g.r.alloc.flags, sizeof g.o.alloc.flags, what);
    c.expectMem(g.o.point.flags, g.r.point.flags, sizeof g.o.point.flags, what);
    c.expectMem(g.o.node.flags, g.r.node.flags, sizeof g.o.node.flags, what);
    c.expectMem(g.o.patrol.flags, g.r.patrol.flags, sizeof g.o.patrol.flags, what);
    c.expectEq<int>(g.o.task.pool.freeIndex, g.r.task.pool.freeIndex, what);
    c.expectEq<int>(g.o.alloc.pool.freeIndex, g.r.alloc.pool.freeIndex, what);
    c.expectEq<int>(g.o.point.pool.freeIndex, g.r.point.pool.freeIndex, what);
    c.expectEq<int>(g.o.node.pool.freeIndex, g.r.node.pool.freeIndex, what);
    c.expectEq<int>(g.o.patrol.pool.freeIndex, g.r.patrol.pool.freeIndex, what);
    for (int i = 0; i < 12; ++i) {
        c.expectMem(g.o.sharedFlags[i], g.r.sharedFlags[i], 64, what);
        c.expectEq<int>(g.o.shared[i].freeIndex, g.r.shared[i].freeIndex,
                        what);
    }
    long nextO[64], nextR[64], refO[64], refR[64];
    for (int i = 0; i < 64; ++i) {
        nextO[i] = ptrClass(g.o, g.o.nodes[i].next);
        nextR[i] = ptrClass(g.r, g.r.nodes[i].next);
        refO[i] = ptrClass(g.o, g.o.nodes[i].ref);
        refR[i] = ptrClass(g.r, g.r.nodes[i].ref);
    }
    c.expectMem(nextO, nextR, sizeof nextO, what);
    c.expectMem(refO, refR, sizeof refO, what);
}

void expectRecEq(dt::Ctx& c, Guards& g, const Rec& o, const Rec& r,
                 const char* what) {
    bool ok = o.d0 == r.d0 && o.clone == r.clone && o.type == r.type &&
              o.sub == r.sub && o.simple == r.simple &&
              o.stop == r.stop && o.abort == r.abort && o.ser == r.ser &&
              o.setsub == r.setsub && o.createNext == r.createNext &&
              o.createFirst == r.createFirst && o.control == r.control &&
              o.abortPrio == r.abortPrio &&
              o.abortPedNull == r.abortPedNull &&
              o.abortEventNull == r.abortEventNull;
    for (int i = 0; i < 8 && ok; ++i)
        ok = ptrClass(g.o, o.d0Seq[i]) == ptrClass(g.r, r.d0Seq[i]) &&
             ptrClass(g.o, o.stopSeq[i]) == ptrClass(g.r, r.stopSeq[i]);
    c.check(ok, what);
}

// flags: 1 = static (no self), 2 = ctor, 16 = void
// return (ctor/void: return register not compared),
// bits 2-3 = return kind (0 int/ptr, 1 float,
// 2 CVector). selfKind: 0 ped-like, 1 intelligence,
// 2 group intelligence, 3 none (static); win = self
// compare window (class size). kinds: one char per
// explicit argument -- p ped, e entity/vehicle/object,
// t task/allocator (recording subtask), n event,
// i intelligence, g ped group, A anim association (aux),
// a aux object, l empty list (aux), x vector ref (aux
// slot), y int/bool ref (aux slot), z float ref (aux
// slot), c col point (aux), d node address (aux),
// r route (aux), s string, P ped** lane, E entity**
// lane, m matrix, q task pair (aux), k clump,
// o pool slot 0 (operator delete), I small int, B bool,
// F float, V CVector by value, W CVector2D by value,
// T attractor, S SArray, M membership, U effect*& lane,
// Y palette buffer, K RW double-ptr lane, h clothes desc,
// D decision/array, Q decision maker, f anim frame,
// v void* data, O oct-tree pool slot.
struct Entry { const char* sym; const char* vtable;
               const char* kinds; int flags; int selfKind;
               int win; };
struct Vec { float x, y, z; };
using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnV = Vec (*)(void*, void*, void*, void*, void*, void*,
                    void*, void*, void*, void*, void*, void*,
                    float, float, float, float, float, float,
                    float, float, float, float, float, float);

// mode (triage r12): 0 base fixture, 1 enriched fixture
// (enrichSide) -- variant _v for crash-case entries.
void runEntry(dt::Ctx& c, const Entry& e, Guards& g,
              int mode = 0) {
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = e.vtable[0] ? c.origFn(e.vtable) : nullptr;
    void* rvt = e.vtable[0] ? c.revFn(e.vtable) : nullptr;
    g.curMode = mode;
    g.curSym = e.sym;
    if (mode >= 15) g.installMode15(c);
    else if (mode >= 11) g.installMode11(c);
    else if (mode >= 10) g.installMode10(c);
    else if (mode >= 9) g.installMode9(c);
    static const int kSmall[4] = {0, 1, 2, 1};
    for (int iter = 0; iter < 4; ++iter) {
        void* retO = nullptr;
        void* retR = nullptr;
        float fretO = 0, fretR = 0;
        Vec vretO{}, vretR{};
        Rec recO, recR;
        for (int side = 0; side < 2; ++side) {
            const bool origSide = side == 0;
            Side& s = origSide ? g.o : g.r;
            g.resetSide(origSide, iter, e.selfKind);
            if (mode >= 1)
                enrichSide(s, iter, mode, e.selfKind, e.win,
                           e.sym);
            if (mode >= 4) {
                // Batch45: install the fake engine and seed
                // the oct-tree pool through each side's own
                // InitPool (16 slots over aux+0x3800, flags
                // at aux+0x3B00) as unclaimed setup.
                void** engSlot =
                    origSide ? g.engSlotO : g.engSlotR;
                if (engSlot) *engSlot = s.engBuf;
                using InitPoolFn = void (*)(void*, int);
                void* ip = origSide
                    ? c.origFn("_ZN8COctTree8InitPoolEPvi")
                    : c.revFn("_ZN8COctTree8InitPoolEPvi");
                if (ip)
                    reinterpret_cast<InitPoolFn>(ip)(
                        s.auxBuf + 0x3800, 0x310);
            }
            if (mode >= 3) {
                // Model-info stand-in seeded by enrichSide.
                void** mi = origSide ? g.modelO : g.modelR;
                if (mi)
                    for (int i = 0; i < Guards::kModelInfos; ++i)
                        mi[i] = s.auxBuf + 0x3C80;
            }
            void* vt = origSide ? ovt : rvt;
            if (e.vtable[0]) // polymorphic self: real vtable
                put<void*>(s.objBuf, 0,
                           vt ? static_cast<unsigned char*>(vt) + 0x10
                              : static_cast<void*>(g_genericVtable));
            // Parent chain: self-loop in base mode only;
            // mode >= 2 enrichSide nulled it and that must
            // survive (triage r19: it was replanted here).
            if (mode < 2)
                put<void*>(s.subBuf, 0x08, s.subBuf);
            void* xa[12] = {};
            float sa[12] = {};
            int xi = 0, si = 0;
            if (!(e.flags & 1)) xa[xi++] = s.objBuf;
            for (int j = 0; e.kinds[j]; ++j) {
                const char k = e.kinds[j];
                void* slot = s.auxBuf + 0x200 + (j & 7) * 0x40;
                switch (k) {
                case 'p': xa[xi++] = s.pedBuf; break;
                case 'e': xa[xi++] = s.entBuf; break;
                case 't': xa[xi++] = s.subBuf; break;
                case 'n': xa[xi++] = s.eventBuf; break;
                case 'i': xa[xi++] = s.intelBuf; break;
                case 'g': xa[xi++] = s.groupBuf; break;
                case 'A': xa[xi++] = s.auxBuf; break;
                case 'a': xa[xi++] = s.auxBuf + 0xC00; break;
                case 'q': xa[xi++] = s.auxBuf + 0xD00; break;
                case 'k': xa[xi++] = s.clumpBuf; break;
                case 'o': xa[xi++] = s.entBuf; break;
                case 'O': xa[xi++] = s.auxBuf + 0x3800; break;
                case 'T': xa[xi++] = s.auxBuf + 0x3100; break;
                case 'S': xa[xi++] = s.auxBuf + 0x3000; break;
                case 'M': xa[xi++] = s.auxBuf + 0x3200; break;
                case 'U': xa[xi++] = s.auxBuf + 0x600; break;
                case 'Y': xa[xi++] = s.auxBuf + 0x2000; break;
                case 'K': xa[xi++] = s.auxBuf + 0x3500; break;
                case 'h': xa[xi++] = s.auxBuf + 0xC80; break;
                case 'D': xa[xi++] = s.auxBuf + 0x3300; break;
                case 'Q': xa[xi++] = s.objBuf + 0x8000; break;
                case 'f': xa[xi++] = s.auxBuf + 0x800; break;
                case 'v': xa[xi++] = s.auxBuf + 0x3400; break;
                case 'l': xa[xi++] = s.auxBuf + 0x500; break;
                case 'x': xa[xi++] = slot; break;
                case 'y': xa[xi++] = static_cast<unsigned char*>(slot) + 0x10; break;
                case 'z': xa[xi++] = static_cast<unsigned char*>(slot) + 0x18; break;
                case 'c': xa[xi++] = s.auxBuf + 0x100; break;
                case 'd': xa[xi++] = s.auxBuf + 0x180; break;
                case 'r': xa[xi++] = s.auxBuf + 0x480; break;
                case 's': xa[xi++] = s.auxBuf + 0x700; break;
                case 'P': xa[xi++] = s.auxBuf + 0x600 + (j & 7) * 8; break;
                case 'E': xa[xi++] = s.auxBuf + 0x640 + (j & 7) * 8; break;
                case 'm': xa[xi++] = s.matBuf; break;
                case 'I': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>(kSmall[(iter + j) & 3]));
                          break;
                case 'B': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>((iter + j) & 1));
                          break;
                case 'F': sa[si++] = 0.5f + 0.25f * (iter + j); break;
                case 'V':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    sa[si++] = 3.0f;
                    break;
                case 'W':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    break;
                default: xa[xi++] = s.auxBuf; break;
                }
            }
            if (mode >= 5 &&
                !std::strcmp(e.sym,
                             "_ZN6CPedIK14GetWorldMatrixEP7RwFrame"
                             "P11RwMatrixTag")) {
                // Parentless frame + distinct out matrix
                // (generic kinds handed it clump/clump, so
                // the parent walk derefed a float lane and
                // RwMatrixTransform hit the null engine).
                xa[0] = s.auxBuf + 0x1800;
                xa[1] = s.auxBuf + 0x1750;
            }
            if (mode >= 5 &&
                !std::strcmp(e.sym,
                             "_ZN15CClothesBuilder17ReducePalette"
                             "SizeEP9RwTexturei")) {
                // Colors target past the seeded
                // noOfColsLeft (small-arg target was
                // unreachable, ReduceOnce derefed a null
                // candidate on both sides).
                xa[1] = reinterpret_cast<void*>(
                    static_cast<uintptr_t>(300));
            }
            if (mode >= 6) {
                // Batch49 arg overrides (see header):
                // in-range indices/keys and real atomic
                // arguments instead of generic kinds.
                if (!std::strcmp(e.sym,
                                 "_ZN29CDecisionMakerTypesFileLoader"
                                 "12GetGrpDMNameEiPc") ||
                    !std::strcmp(e.sym,
                                 "_ZN15CClothesBuilder17GetClothes"
                                 "TextureEjPKc"))
                    xa[0] = nullptr; // index/key 0
                if (!std::strcmp(e.sym,
                                 "_ZN15CClothesBuilder22Construct"
                                 "GeometryArrayEPP10RpGeometryPjfff") ||
                    !std::strcmp(e.sym,
                                 "_ZN15CClothesBuilder17Construct"
                                 "TexturesEP15RwTexDictionaryPjfff")) {
                    // All-zero model/texture key array.
                    std::memset(s.auxBuf + 0x900, 0, 0x80);
                    xa[1] = s.auxBuf + 0x900;
                }
                if (!std::strcmp(e.sym,
                                 "_Z20CloneAtomicToFrameCBP8RwObject"
                                 "Pv")) {
                    xa[0] = s.auxBuf + 0x1900; // atomic
                    xa[1] = s.auxBuf + 0x1800; // frame
                }
                if (!std::strcmp(e.sym,
                                 "_Z20FindAtomicFromNameCBP8RpAtomic"
                                 "Pv"))
                    xa[0] = s.auxBuf + 0x1900; // atomic
            }
            if (mode >= 7) {
                // Batch50 arg/vtable overrides (see header).
                if (!std::strcmp(e.sym,
                                 "_ZN13CPedAttractor16Broadcast"
                                 "ArrivalEP4CPed"))
                    // GetType is pure virtual in the base
                    // vtable (__cxa_pure_virtual abort).
                    put<void*>(s.objBuf, 0, g_genericVtable);
                if (!std::strcmp(e.sym,
                                 "_ZN15CClothesBuilder30Construct"
                                 "GeometryAndSkinArraysEP16RpHAnim"
                                 "HierarchyPP10RpGeometryPP15RwMatrix"
                                 "WeightsPPjjS4_PP10RpMaterial")) {
                    xa[0] = s.auxBuf + 0x1A00; // hierarchy
                    xa[1] = s.auxBuf + 0x9C0;  // out geometry
                    xa[2] = s.auxBuf + 0x9C8;  // out weights
                    xa[3] = s.auxBuf + 0x9D0;  // out indices
                    xa[4] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(1)); // count
                    xa[5] = s.auxBuf + 0x900; // geometries
                    xa[6] = s.auxBuf + 0x980; // materials
                }
                if (!std::strcmp(e.sym, "_Z10TryClothesPKcS0_S0_")) {
                    xa[0] = s.auxBuf + 0x720; // "-"
                    xa[1] = s.auxBuf + 0x720; // "-"
                    xa[2] = s.auxBuf + 0x728; // "torso"
                }
                if (!std::strcmp(e.sym,
                                 "_ZN15CClothesBuilder15Request"
                                 "GeometryEij")) {
                    xa[0] = nullptr; // modelId 0
                    xa[1] = nullptr; // modelKey 0
                }
                if (!std::strcmp(e.sym,
                                 "_ZN29CDecisionMakerTypesFileLoader"
                                 "17LoadDecisionMakerEPKchhi")) {
                    xa[1] = nullptr;
                    xa[2] = nullptr;
                    xa[3] = nullptr;
                }
            }
            if (mode >= 8) {
                // Batch51: desc + old-desc default model
                // keys so CreateSkinnedClump early-returns
                // unchanged (see header (2)).
                static const char* const kDescSyms[] = {
                    "_ZN8CClothes17ConstructPedModelEjR15"
                    "CPedClothesDescPKS0_b",
                    "_ZN8CClothes13RebuildPlayerEP10CPlayer"
                    "Pedb",
                    "_ZN8CClothes21RebuildCutscenePlayerEP10"
                    "CPlayerPedi",
                    "_Z10SetFatStatf", "_Z13SetMuscleStatf",
                    "_Z10TryClothesPKcS0_S0_",
                };
                bool descSym = false;
                for (const char* d : kDescSyms)
                    descSym = descSym || !std::strcmp(e.sym, d);
                if (descSym) {
                    using KeyFn = uint32_t (*)(const char*);
                    KeyFn keyFn = reinterpret_cast<KeyFn>(
                        c.origFn("_ZN7CKeyGen15GetUppercase"
                                 "KeyEPKc"));
                    static const char* const kNames[5] = {
                        "torsoDffName", "headDffName",
                        "handsDffName", "legsDffName",
                        "feetDffName",
                    };
                    unsigned char* desc = s.auxBuf + 0xC80;
                    unsigned char* old =
                        origSide ? g.oldDescO : g.oldDescR;
                    for (int j = 0; j < 5; ++j) {
                        const char* const* namePtr =
                            c.orig<const char* const*>(
                                kNames[j]);
                        const uint32_t key =
                            keyFn && namePtr && *namePtr
                                ? keyFn(*namePtr)
                                : 0;
                        put<uint32_t>(desc, j * 4, key);
                        if (old) put<uint32_t>(old, j * 4, key);
                    }
                    if (mode >= 10 && old) {
                        // SetFat/SetMuscle argument (sa[0]
                        // formula) as old fat/strength so
                        // ratios stay unchanged.
                        const float arg = 0.5f + 0.25f * iter;
                        if (!std::strcmp(e.sym,
                                         "_Z10SetFatStatf"))
                            put<float>(old, 0x70, arg);
                        if (!std::strcmp(e.sym,
                                         "_Z13SetMuscleStatf"))
                            put<float>(old, 0x74, arg);
                    }
                }
                if (!std::strcmp(e.sym,
                                 "_ZN15CClothesBuilder17Construct"
                                 "TexturesEP15RwTexDictionaryPj"
                                 "fff")) {
                    // Zero texture keys (tattoo/extra slots
                    // take the null path).
                    std::memset(s.auxBuf + 0x900, 0, 0x80);
                    xa[1] = s.auxBuf + 0x900;
                }
            }
            if (mode >= 4 &&
                !std::strcmp(e.sym,
                             "_ZN15CClothesBuilder17DestroySkin"
                             "ArraysEP15RwMatrixWeightsPj")) {
                // Batch45: delete[] needs heap arguments;
                // the generic kinds handed it fixture
                // buffers and both sides crashed in free.
                xa[0] = std::calloc(1, 0x100);
                xa[1] = std::calloc(1, 0x100);
            }
            if (mode >= 10 &&
                !std::strcmp(e.sym,
                             "_ZN15CClothesBuilder17Construct"
                             "TexturesEP15RwTexDictionaryPj"
                             "fff"))
                xa[0] = s.clumpBuf + 0x300; // fixture dict
            if (mode >= 9) {
                // Batch52: fresh file mutex + font state
                // + sandbox files per side/iter (hud45).
                if (g.fileInitFn[side]) g.fileInitFn[side]();
                if (g.fontInitFn[side]) g.fontInitFn[side]();
                rewriteSandboxFiles(mode);
            }
            if (mode >= 15) g.seedMode15Side(side);
            else if (mode >= 14) g.seedMode14Side(side);
            else if (mode >= 13) g.seedMode13Side(side);
            else if (mode >= 11) g.seedMode11Side(side);
            else if (mode >= 10) g.seedMode10Side(side);
            g_freelistRing = mode >= 11;
            g_freelistRingNext = 0;
            g_rec.reset();
            void* fn = origSide ? fnO : fnR;
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                const float v = reinterpret_cast<FnF>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], sa[0], sa[1],
                    sa[2], sa[3], sa[4], sa[5], sa[6], sa[7], sa[8],
                    sa[9], sa[10], sa[11]);
                if (origSide) fretO = v; else fretR = v;
            } else if (retKind == 2) {
                const Vec v = reinterpret_cast<FnV>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], sa[0], sa[1],
                    sa[2], sa[3], sa[4], sa[5], sa[6], sa[7], sa[8],
                    sa[9], sa[10], sa[11]);
                if (origSide) vretO = v; else vretR = v;
            } else {
                void* v = reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], sa[0], sa[1],
                    sa[2], sa[3], sa[4], sa[5], sa[6], sa[7], sa[8],
                    sa[9], sa[10], sa[11]);
                if (origSide) retO = v; else retR = v;
            }
            g.snapshotGlobals(origSide);
            if (origSide) recO = g_rec; else recR = g_rec;
        }
        if (!(e.flags & 18)) { // ctor / void: no return compare
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                c.expectF32(fretO, fretR, e.sym);
            } else if (retKind == 2) {
                c.expectF32(vretO.x, vretR.x, e.sym);
                c.expectF32(vretO.y, vretR.y, e.sym);
                c.expectF32(vretO.z, vretR.z, e.sym);
            } else {
                c.expectEq<long>(ptrClass(g.o, retO),
                                 ptrClass(g.r, retR), e.sym);
            }
        }
        expectRecEq(c, g, recO, recR, e.sym);
        expectSideState(c, g, fnO, fnR, iter, e.sym, e.win);
    }
}

const Entry kEntries[] = {
    {"_Z23GetClothesModelFromNamePKc", "", "s", 1, 3, 0xa8}, // GetClothesModelFromName(char const*)
    {"_Z22GetPedAttractorManagerv", "", "", 1, 3, 0xa8}, // GetPedAttractorManager()
    {"_Z16GetTouchDistancebfff7CVectorS_Pf", "", "BFFFVVz", 1, 3, 0xa8}, // GetTouchDistance(bool, float, float, float, CVector, CVector, float*)
    {"_Z17IsPedPointerValidP4CPed", "", "p", 1, 3, 0xa8}, // IsPedPointerValid(CPed*)
    {"_Z21LOSBlockedBetweenPedsP7CEntityS0_", "", "ee", 1, 3, 0xa8}, // LOSBlockedBetweenPeds(CEntity*, CEntity*)
    {"_Z33PlayRandomAnimationsFromAnimBlockP4CPed12AssocGroupIdji", "", "pIII", 17, 3, 0xa8}, // PlayRandomAnimationsFromAnimBlock(CPed*, AssocGroupId, unsigned int, int)
    {"_Z29RecurseFrameChildrenToCloneCBP7RwFramePv", "", "kv", 1, 3, 0xa8}, // RecurseFrameChildrenToCloneCB(RwFrame*, void*)
    {"_Z32RecurseFrameChildrenVisibilityCBP7RwFramePv", "", "kv", 1, 3, 0xa8}, // RecurseFrameChildrenVisibilityCB(RwFrame*, void*)
    {"_Z17ResolveClothesIDsv", "", "", 17, 3, 0xa8}, // ResolveClothesIDs()
    {"_Z10SetFatStatf", "", "F", 17, 3, 0xa8}, // SetFatStat(float)
    {"_Z13SetMuscleStatf", "", "F", 17, 3, 0xa8}, // SetMuscleStat(float)
    {"_ZN17CAttractorScanner9AddEffectEP9C2dEffectP7CEntityRK4CPed", "", "aep", 16, 5, 0xe8}, // CAttractorScanner::AddEffect(C2dEffect*, CEntity*, CPed const&)
    {"_ZN17CAttractorScanner5ClearEv", "", "", 16, 5, 0xe8}, // CAttractorScanner::Clear()
    {"_ZN17CAttractorScanner25GetClosestAttractorOfTypeERK7CVectorfiiPKcbPK9C2dEffectRPS5_RP7CEntity", "", "xFIIsBaUE", 1, 3, 0xa8}, // CAttractorScanner::GetClosestAttractorOfType(CVector const&, float, int, int, char const*, bool, C2dEffect const*, C2dEffect*&, CEntity*&)
    {"_ZNK17CAttractorScanner26GetNearestAttractorInRangeERP9C2dEffectRP7CEntity", "", "UE", 16, 5, 0xe8}, // CAttractorScanner::GetNearestAttractorInRange(C2dEffect*&, CEntity*&) const
    {"_ZN17CAttractorScanner30GetNearestPedNotUsingAttractorERK9C2dEffect", "", "a", 1, 3, 0xa8}, // CAttractorScanner::GetNearestPedNotUsingAttractor(C2dEffect const&)
    {"_ZN12CCivilianPedC1E8ePedTypej", "_ZTV12CCivilianPed", "II", 18, 0, 0x988}, // CCivilianPed::CCivilianPed(ePedType, unsigned int)
    {"_ZN12CCivilianPedC2E8ePedTypej", "_ZTV12CCivilianPed", "II", 18, 0, 0x988}, // CCivilianPed::CCivilianPed(ePedType, unsigned int)
    {"_ZN12CCivilianPedD1Ev", "_ZTV12CCivilianPed", "", 16, 0, 0x988}, // CCivilianPed::~CCivilianPed()
    {"_ZN12CCivilianPedD2Ev", "_ZTV12CCivilianPed", "", 16, 0, 0x988}, // CCivilianPed::~CCivilianPed()
    {"_ZN7CCopPed17AddCriminalToKillEP4CPed", "_ZTV7CCopPed", "p", 0, 0, 0x9c8}, // CCopPed::AddCriminalToKill(CPed*)
    {"_ZN7CCopPedC1E8eCopType", "_ZTV7CCopPed", "I", 18, 0, 0x9c8}, // CCopPed::CCopPed(eCopType)
    {"_ZN7CCopPedC2E8eCopType", "_ZTV7CCopPed", "I", 18, 0, 0x9c8}, // CCopPed::CCopPed(eCopType)
    {"_ZN7CCopPed20ClearCriminalsToKillEv", "_ZTV7CCopPed", "", 16, 0, 0x9c8}, // CCopPed::ClearCriminalsToKill()
    {"_ZN7CCopPed20RemoveCriminalToKillEP4CPedi", "_ZTV7CCopPed", "pI", 16, 0, 0x9c8}, // CCopPed::RemoveCriminalToKill(CPed*, int)
    {"_ZN7CCopPed10SetPartnerEPS_", "_ZTV7CCopPed", "p", 16, 0, 0x9c8}, // CCopPed::SetPartner(CCopPed*)
    {"_ZN7CCopPedD1Ev", "_ZTV7CCopPed", "", 16, 0, 0x9c8}, // CCopPed::~CCopPed()
    {"_ZN7CCopPedD2Ev", "_ZTV7CCopPed", "", 16, 0, 0x9c8}, // CCopPed::~CCopPed()
    {"_ZN9CDecision3AddEiPfPi", "", "Izy", 16, 12, 0x40}, // CDecision::Add(int, float*, int*)
    {"_ZN9CDecision4FromERKS_", "", "D", 16, 12, 0x40}, // CDecision::From(CDecision const&)
    {"_ZNK9CDecision12MakeDecisionEibiiiiRsS0_", "", "IBIIIIyy", 16, 12, 0x40}, // CDecision::MakeDecision(int, bool, int, int, int, int, short&, short&) const
    {"_ZN9CDecision3SetEPiPA4_fPA2_iPA6_f", "", "yDDD", 16, 12, 0x40}, // CDecision::Set(int*, float (*) [4], int (*) [2], float (*) [6])
    {"_ZN9CDecision10SetDefaultEv", "", "", 16, 12, 0x40}, // CDecision::SetDefault()
    {"_ZN9CDecisionaSERKS_", "", "D", 0, 12, 0x40}, // CDecision::operator=(CDecision const&)
    {"_ZN19CDecisionMakerTypes16AddDecisionMakerERK14CDecisionMakerhhi", "", "QIII", 0, 7, 0xf1c0}, // CDecisionMakerTypes::AddDecisionMaker(CDecisionMaker const&, unsigned char, unsigned char, int)
    {"_ZN19CDecisionMakerTypes16AddEventResponseEiiiPfPi", "", "IIIzy", 16, 7, 0xf1c0}, // CDecisionMakerTypes::AddEventResponse(int, int, int, float*, int*)
    {"_ZN19CDecisionMakerTypes17CopyDecisionMakerEiih", "", "III", 0, 7, 0xf1c0}, // CDecisionMakerTypes::CopyDecisionMaker(int, int, unsigned char)
    {"_ZN19CDecisionMakerTypes31FlushDecisionMakerEventResponseEii", "", "II", 16, 7, 0xf1c0}, // CDecisionMakerTypes::FlushDecisionMakerEventResponse(int, int)
    {"_ZNK19CDecisionMakerTypes11HasResponseERK4CPedPKii", "", "pyI", 0, 7, 0xf1c0}, // CDecisionMakerTypes::HasResponse(CPed const&, int const*, int) const
    {"_ZN19CDecisionMakerTypes16LoadEventIndicesEv", "", "", 16, 7, 0xf1c0}, // CDecisionMakerTypes::LoadEventIndices()
    {"_ZNK19CDecisionMakerTypes12MakeDecisionERK4CPediibiiiibRsS3_", "", "pIIBIIIIByy", 16, 7, 0xf1c0}, // CDecisionMakerTypes::MakeDecision(CPed const&, int, int, bool, int, int, int, int, bool, short&, short&) const
    {"_ZNK19CDecisionMakerTypes12MakeDecisionERK9CPedGroupiibiiii", "", "gIIBIIII", 0, 7, 0xf1c0}, // CDecisionMakerTypes::MakeDecision(CPedGroup const&, int, int, bool, int, int, int, int) const
    {"_ZN19CDecisionMakerTypes19RemoveDecisionMakerEi", "", "I", 16, 7, 0xf1c0}, // CDecisionMakerTypes::RemoveDecisionMaker(int)
    {"_ZN29CDecisionMakerTypesFileLoader12GetGrpDMNameEiPc", "", "Iy", 17, 3, 0xa8}, // CDecisionMakerTypesFileLoader::GetGrpDMName(int, char*)
    {"_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc", "", "Iy", 17, 3, 0xa8}, // CDecisionMakerTypesFileLoader::GetPedDMName(int, char*)
    {"_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKcR14CDecisionMaker", "", "sQ", 1, 3, 0xa8}, // CDecisionMakerTypesFileLoader::LoadDecisionMaker(char const*, CDecisionMaker&)
    {"_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi", "", "sIII", 1, 3, 0xa8}, // CDecisionMakerTypesFileLoader::LoadDecisionMaker(char const*, unsigned char, unsigned char, int)
    {"_ZN29CDecisionMakerTypesFileLoader7ReStartEv", "", "", 17, 3, 0xa8}, // CDecisionMakerTypesFileLoader::ReStart()
    {"_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi", "", "I", 17, 3, 0xa8}, // CDecisionMakerTypesFileLoader::UnloadDecisionMaker(int)
    {"_ZNK15CDecisionSimple12MakeDecisionEiRsRi", "", "Iyy", 16, 12, 0x38}, // CDecisionSimple::MakeDecision(int, short&, int&) const
    {"_ZN15CDecisionSimple3SetEPiPhi", "", "yYI", 16, 12, 0x38}, // CDecisionSimple::Set(int*, unsigned char*, int)
    {"_ZN15CDecisionSimple10SetDefaultEv", "", "", 16, 12, 0x38}, // CDecisionSimple::SetDefault()
    {"_ZN13CEmergencyPedC1Ejj", "_ZTV13CEmergencyPed", "II", 18, 0, 0x988}, // CEmergencyPed::CEmergencyPed(unsigned int, unsigned int)
    {"_ZN13CEmergencyPedC2Ejj", "_ZTV13CEmergencyPed", "II", 18, 0, 0x988}, // CEmergencyPed::CEmergencyPed(unsigned int, unsigned int)
    {"_ZN13CEmergencyPed7InRangeEP4CPed", "_ZTV13CEmergencyPed", "p", 0, 0, 0x988}, // CEmergencyPed::InRange(CPed*)
    {"_ZN14CEntityScanner5ClearEv", "", "", 16, 5, 0x98}, // CEntityScanner::Clear()
    {"_ZN13CEventScannerC1Ev", "", "", 18, 5, 0x130}, // CEventScanner::CEventScanner()
    {"_ZN13CEventScannerC2Ev", "", "", 18, 5, 0x130}, // CEventScanner::CEventScanner()
    {"_ZN13CEventScanner5ClearEv", "", "", 16, 5, 0x130}, // CEventScanner::Clear()
    {"_ZN13CEventScannerD2Ev", "", "", 16, 5, 0x130}, // CEventScanner::~CEventScanner()
    {"_ZN6CGangs18ChooseGangPedModelEs", "", "I", 1, 3, 0xa8}, // CGangs::ChooseGangPedModel(short)
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", "", "Ie", 16, 8, 0x178}, // CInterestingEvents::Add(CInterestingEvents::EType, CEntity*)
    {"_ZN18CInterestingEventsC1Ev", "", "", 18, 8, 0x178}, // CInterestingEvents::CInterestingEvents()
    {"_ZN18CInterestingEventsC2Ev", "", "", 18, 8, 0x178}, // CInterestingEvents::CInterestingEvents()
    {"_ZN18CInterestingEvents19GetInterestingEventEv", "", "", 0, 8, 0x178}, // CInterestingEvents::GetInterestingEvent()
    {"_ZN18CInterestingEvents15InvalidateEventEPK17TInterestingEvent", "", "a", 16, 8, 0x178}, // CInterestingEvents::InvalidateEvent(TInterestingEvent const*)
    {"_ZN18CInterestingEvents26InvalidateNonVisibleEventsEv", "", "", 16, 8, 0x178}, // CInterestingEvents::InvalidateNonVisibleEvents()
    {"_ZN18CInterestingEventsD1Ev", "", "", 16, 8, 0x178}, // CInterestingEvents::~CInterestingEvents()
    {"_ZN18CInterestingEventsD2Ev", "", "", 16, 8, 0x178}, // CInterestingEvents::~CInterestingEvents()
    {"_ZN15CLoadedCarGroup18PickLeastUsedModelEi", "", "I", 0, 11, 0x30}, // CLoadedCarGroup::PickLeastUsedModel(int)
    {"_ZN15CLoadedCarGroup13PickRandomCarEbb", "", "BB", 0, 11, 0x30}, // CLoadedCarGroup::PickRandomCar(bool, bool)
    {"_ZN15CLoadedCarGroup16SortBasedOnUsageEv", "", "", 16, 11, 0x30}, // CLoadedCarGroup::SortBasedOnUsage()
    {"_ZN8COctTree11FillPaletteEPh", "_ZTV8COctTree", "Y", 16, 10, 0x30}, // COctTree::FillPalette(unsigned char*)
    {"_ZN8COctTree17FindNearestColourEhhh", "_ZTV8COctTree", "III", 0, 10, 0x30}, // COctTree::FindNearestColour(unsigned char, unsigned char, unsigned char)
    {"_ZN8COctTree8InitPoolEPvi", "", "OI", 17, 3, 0xa8}, // COctTree::InitPool(void*, int)
    {"_ZN8COctTree10InsertTreeEhhh", "_ZTV8COctTree", "III", 0, 10, 0x30}, // COctTree::InsertTree(unsigned char, unsigned char, unsigned char)
    {"_ZN8COctTree10ReduceTreeEv", "_ZTV8COctTree", "", 16, 10, 0x30}, // COctTree::ReduceTree()
    {"_ZN8COctTree14RemoveChildrenEv", "_ZTV8COctTree", "", 16, 10, 0x30}, // COctTree::RemoveChildren()
    {"_ZN8COctTree12ShutdownPoolEv", "", "", 17, 3, 0xa8}, // COctTree::ShutdownPool()
    {"_ZN8COctTree5emptyEv", "_ZTV8COctTree", "", 16, 10, 0x30}, // COctTree::empty()
    {"_ZN8COctTreenwEm", "", "I", 1, 3, 0xa8}, // COctTree::operator new(unsigned long)
    {"_ZN8COctTreeD1Ev", "_ZTV8COctTree", "", 16, 10, 0x30}, // COctTree::~COctTree()
    {"_ZN8COctTreeD2Ev", "_ZTV8COctTree", "", 16, 10, 0x30}, // COctTree::~COctTree()
    {"_ZN12COctTreeBase11FillPaletteEPh", "_ZTV12COctTreeBase", "Y", 16, 10, 0x38}, // COctTreeBase::FillPalette(unsigned char*)
    {"_ZN12COctTreeBase4InitEi", "_ZTV12COctTreeBase", "I", 16, 10, 0x38}, // COctTreeBase::Init(int)
    {"_ZN12COctTreeBase6InsertEhhh", "_ZTV12COctTreeBase", "III", 0, 10, 0x38}, // COctTreeBase::Insert(unsigned char, unsigned char, unsigned char)
    {"_ZN12COctTreeBase10InsertTreeEhhh", "_ZTV12COctTreeBase", "III", 0, 10, 0x38}, // COctTreeBase::InsertTree(unsigned char, unsigned char, unsigned char)
    {"_ZN12COctTreeBase14ReduceBranchesEi", "_ZTV12COctTreeBase", "I", 16, 10, 0x38}, // COctTreeBase::ReduceBranches(int)
    {"_ZN23CPedAcquaintanceScanner20AddAcquaintanceEventERK4CPediPS0_", "", "pIp", 0, 5, 0x10}, // CPedAcquaintanceScanner::AddAcquaintanceEvent(CPed const&, int, CPed*)
    {"_ZN23CPedAcquaintanceScanner13CanJoinLARiotERK4CPedS2_", "", "pp", 1, 3, 0xa8}, // CPedAcquaintanceScanner::CanJoinLARiot(CPed const&, CPed const&)
    {"_ZN23CPedAcquaintanceScanner23FindClosestAcquaintanceER4CPediPP7CEntityiRPS0_Ri", "", "pIEIPy", 16, 5, 0x10}, // CPedAcquaintanceScanner::FindClosestAcquaintance(CPed&, int, CEntity**, int, CPed*&, int&)
    {"_ZNK23CPedAcquaintanceScanner15IsScanPermittedERK4CPed", "", "p", 0, 5, 0x10}, // CPedAcquaintanceScanner::IsScanPermitted(CPed const&) const
    {"_ZN23CPedAcquaintanceScanner21ScanAcquaintanceTypesERK4CPediiPS0_RS3_Ri", "", "pIIpPy", 0, 5, 0x10}, // CPedAcquaintanceScanner::ScanAcquaintanceTypes(CPed const&, int, int, CPed*, CPed*&, int&)
    {"_ZN13CPedAttractor13AbortPedTasksEv", "_ZTV13CPedAttractor", "", 16, 4, 0xd0}, // CPedAttractor::AbortPedTasks()
    {"_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff", "_ZTV13CPedAttractor", "aeIIFFFFFFF", 18, 4, 0xd0}, // CPedAttractor::CPedAttractor(C2dEffect*, CEntity*, int, int, float, float, float, float, float, float, float)
    {"_ZNK13CPedAttractor13GetTaskForPedEP4CPed", "_ZTV13CPedAttractor", "p", 0, 4, 0xd0}, // CPedAttractor::GetTaskForPed(CPed*) const
    {"_ZN13CPedAttractor13SetTaskForPedEP4CPedP5CTask", "_ZTV13CPedAttractor", "pt", 16, 4, 0xd0}, // CPedAttractor::SetTaskForPed(CPed*, CTask*)
    {"_ZN13CPedAttractordlEPv", "", "o", 17, 3, 0xa8}, // CPedAttractor::operator delete(void*)
    {"_ZN13CPedAttractornwEm", "", "I", 1, 3, 0xa8}, // CPedAttractor::operator new(unsigned long)
    {"_ZN13CPedAttractorD2Ev", "_ZTV13CPedAttractor", "", 16, 4, 0xd0}, // CPedAttractor::~CPedAttractor()
    {"_ZN20CPedAttractorManager23ComputeEffectForwardDirEPK9C2dEffectRK7CMatrixR7CVector", "", "amx", 17, 3, 0xa8}, // CPedAttractorManager::ComputeEffectForwardDir(C2dEffect const*, CMatrix const&, CVector&)
    {"_ZN20CPedAttractorManager16ComputeEffectPosEPK9C2dEffectRK7CMatrixR7CVector", "", "amx", 17, 3, 0xa8}, // CPedAttractorManager::ComputeEffectPos(C2dEffect const*, CMatrix const&, CVector&)
    {"_ZN20CPedAttractorManager21ComputeEffectQueueDirEPK9C2dEffectRK7CMatrixR7CVector", "", "amx", 17, 3, 0xa8}, // CPedAttractorManager::ComputeEffectQueueDir(C2dEffect const*, CMatrix const&, CVector&)
    {"_ZN20CPedAttractorManager19ComputeEffectUseDirEPK9C2dEffectRK7CMatrixR7CVector", "", "amx", 17, 3, 0xa8}, // CPedAttractorManager::ComputeEffectUseDir(C2dEffect const*, CMatrix const&, CVector&)
    {"_ZNK20CPedAttractorManager23FindAssociatedAttractorEPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE", "", "aeS", 0, 4, 0xa0}, // CPedAttractorManager::FindAssociatedAttractor(C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&) const
    {"_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntity", "", "ae", 0, 4, 0xa0}, // CPedAttractorManager::GetPedUsingEffect(C2dEffect const*, CEntity const*)
    {"_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE", "", "aeS", 0, 4, 0xa0}, // CPedAttractorManager::GetPedUsingEffect(C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&)
    {"_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4CPedPK9C2dEffectPK7CEntity", "", "pae", 0, 4, 0xa0}, // CPedAttractorManager::GetRelevantAttractor(CPed const*, C2dEffect const*, CEntity const*) const
    {"_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4CPedPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE", "", "paeS", 0, 4, 0xa0}, // CPedAttractorManager::GetRelevantAttractor(CPed const*, C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&) const
    {"_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity", "", "ae", 0, 4, 0xa0}, // CPedAttractorManager::HasEmptySlot(C2dEffect const*, CEntity const*) const
    {"_ZN20CPedAttractorManager25HasQueueTailArrivedAtSlotEPK9C2dEffectPK7CEntity", "", "ae", 0, 4, 0xa0}, // CPedAttractorManager::HasQueueTailArrivedAtSlot(C2dEffect const*, CEntity const*)
    {"_ZN20CPedAttractorManager14IsApproachableEP9C2dEffectRK7CMatrixiP4CPed", "", "amIp", 1, 3, 0xa8}, // CPedAttractorManager::IsApproachable(C2dEffect*, CMatrix const&, int, CPed*)
    {"_ZNK20CPedAttractorManager15IsPedRegisteredEP4CPedRK6SArrayIP13CPedAttractorE", "", "pS", 0, 4, 0xa0}, // CPedAttractorManager::IsPedRegistered(CPed*, SArray<CPedAttractor*> const&) const
    {"_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPed", "", "p", 0, 4, 0xa0}, // CPedAttractorManager::IsPedRegisteredWithEffect(CPed*) const
    {"_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPedPK9C2dEffectPK7CEntity", "", "pae", 0, 4, 0xa0}, // CPedAttractorManager::IsPedRegisteredWithEffect(CPed*, C2dEffect const*, CEntity const*) const
    {"_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPedPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE", "", "paeS", 0, 4, 0xa0}, // CPedAttractorManager::IsPedRegisteredWithEffect(CPed*, C2dEffect const*, CEntity const*, SArray<CPedAttractor*> const&) const
    {"_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffect", "", "a", 0, 4, 0xa0}, // CPedAttractorManager::RemoveEffect(C2dEffect const*) const
    {"_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffectRK6SArrayIP13CPedAttractorE", "", "aS", 0, 4, 0xa0}, // CPedAttractorManager::RemoveEffect(C2dEffect const*, SArray<CPedAttractor*> const&) const
    {"_ZN20CPedAttractorManager19RestoreStuffFromMemEv", "", "", 16, 4, 0xa0}, // CPedAttractorManager::RestoreStuffFromMem()
    {"_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity", "", "pe", 1, 3, 0xa8}, // CPedGeometryAnalyser::CanPedJumpObstacle(CPed const&, CEntity const&)
    {"_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_", "", "pexx", 1, 3, 0xa8}, // CPedGeometryAnalyser::CanPedJumpObstacle(CPed const&, CEntity const&, CVector const&, CVector const&)
    {"_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b", "", "ppB", 1, 3, 0xa8}, // CPedGeometryAnalyser::CanPedTargetPed(CPed&, CPed&, bool)
    {"_ZN20CPedGeometryAnalyser17CanPedTargetPointERK4CPedRK7CVectorb", "", "pxB", 1, 3, 0xa8}, // CPedGeometryAnalyser::CanPedTargetPoint(CPed const&, CVector const&, bool)
    {"_ZN20CPedGeometryAnalyser24ComputeBuildingHitPointsERK7CVectorS2_", "", "xx", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeBuildingHitPoints(CVector const&, CVector const&)
    {"_ZN20CPedGeometryAnalyser18ComputeClearTargetERK4CPedRK7CVectorRS3_", "", "pxx", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeClearTarget(CPed const&, CVector const&, CVector&)
    {"_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPedR7CEntityR7CVector", "", "pex", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeClosestSurfacePoint(CPed const&, CEntity&, CVector&)
    {"_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK7CVectorR7CEntityRS0_", "", "xex", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeClosestSurfacePoint(CVector const&, CEntity&, CVector&)
    {"_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK7CVectorPS1_RS0_", "", "xxx", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeClosestSurfacePoint(CVector const&, CVector const*, CVector&)
    {"_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxCentreEfR7CEntityR7CVector", "", "Fex", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxCentre(float, CEntity&, CVector&)
    {"_ZN20CPedGeometryAnalyser38ComputeEntityBoundingBoxCentreUncachedEfPK7CVectorRS0_", "", "Fxx", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxCentreUncached(float, CVector const*, CVector&)
    {"_ZN20CPedGeometryAnalyser41ComputeEntityBoundingBoxCentreUncachedAllEfR7CEntityR7CVector", "", "Fex", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxCentreUncachedAll(float, CEntity&, CVector&)
    {"_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector", "", "Fex", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(float, CEntity&, CVector*)
    {"_ZN20CPedGeometryAnalyser39ComputeEntityBoundingBoxCornersUncachedEfR7CEntityP7CVector", "", "Fex", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxCornersUncached(float, CEntity&, CVector*)
    {"_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf", "", "Fexz", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(float, CEntity&, CVector*, float*)
    {"_ZN20CPedGeometryAnalyser38ComputeEntityBoundingBoxPlanesUncachedEfPK7CVectorPS0_Pf", "", "Fxxz", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanesUncached(float, CVector const*, CVector*, float*)
    {"_ZN20CPedGeometryAnalyser41ComputeEntityBoundingBoxPlanesUncachedAllEfR7CEntityP7CVectorPf", "", "Fexz", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanesUncachedAll(float, CEntity&, CVector*, float*)
    {"_ZN20CPedGeometryAnalyser37ComputeEntityBoundingBoxSegmentPlanesEfR7CEntityP7CVectorPf", "", "Fexz", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanes(float, CEntity&, CVector*, float*)
    {"_ZN20CPedGeometryAnalyser45ComputeEntityBoundingBoxSegmentPlanesUncachedEPK7CVectorRS0_PS0_Pf", "", "xxxz", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanesUncached(CVector const*, CVector&, CVector*, float*)
    {"_ZN20CPedGeometryAnalyser48ComputeEntityBoundingBoxSegmentPlanesUncachedAllEfR7CEntityP7CVectorPf", "", "Fexz", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanesUncachedAll(float, CEntity&, CVector*, float*)
    {"_ZN20CPedGeometryAnalyser27ComputeEntityBoundingSphereERK4CPedR7CEntityR10CColSphere", "", "pec", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityBoundingSphere(CPed const&, CEntity&, CColSphere&)
    {"_ZN20CPedGeometryAnalyser17ComputeEntityDirsERK7CEntityP7CVector", "", "ex", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityDirs(CEntity const&, CVector*)
    {"_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity", "", "pe", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityHitSide(CPed const&, CEntity&)
    {"_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorR7CEntity", "", "xe", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityHitSide(CVector const&, CEntity&)
    {"_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorPS1_PKf", "", "xxz", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeEntityHitSide(CVector const&, CVector const*, float const*)
    {"_ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector", "", "pex", 17, 3, 0xa8}, // CPedGeometryAnalyser::ComputeMoveDirToAvoidEntity(CPed const&, CEntity&, CVector&)
    {"_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK9CPhysical", "", "pe", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputePedHitSide(CPed const&, CPhysical const&)
    {"_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector", "", "px", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputePedHitSide(CPed const&, CVector const&)
    {"_ZN20CPedGeometryAnalyser18ComputePedShotSideERK4CPedRK7CVector", "", "px", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputePedShotSide(CPed const&, CVector const&)
    {"_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei", "", "pexrI", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(CPed const&, CEntity&, CVector const&, CPointRoute&, int)
    {"_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedRK7CVectorR7CEntityS5_R11CPointRoutei", "", "pxexrI", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(CPed const&, CVector const&, CEntity&, CVector const&, CPointRoute&, int)
    {"_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphereERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_", "", "pcxxxx", 1, 3, 0xa8}, // CPedGeometryAnalyser::ComputeRouteRoundSphere(CPed const&, CColSphere const&, CVector const&, CVector const&, CVector&, CVector&)
    {"_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK4CPedRK7CVectorR7CEntityRf", "", "pxez", 1, 3, 0xa8}, // CPedGeometryAnalyser::GetIsLineOfSightClear(CPed const&, CVector const&, CEntity&, float&)
    {"_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK7CVectorS2_R7CEntity", "", "xxe", 1, 3, 0xa8}, // CPedGeometryAnalyser::GetIsLineOfSightClear(CVector const&, CVector const&, CEntity&)
    {"_ZN20CPedGeometryAnalyser13GetNearestPedERK7CVector", "", "x", 1, 3, 0xa8}, // CPedGeometryAnalyser::GetNearestPed(CVector const&)
    {"_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntityRK7CVectorf", "", "exF", 1, 3, 0xa8}, // CPedGeometryAnalyser::IsEntityBlockingTarget(CEntity*, CVector const&, float)
    {"_ZN20CPedGeometryAnalyser7IsInAirERK4CPed", "", "p", 1, 3, 0xa8}, // CPedGeometryAnalyser::IsInAir(CPed const&)
    {"_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi", "", "xxFI", 1, 3, 0xa8}, // CPedGeometryAnalyser::IsWanderPathClear(CVector const&, CVector const&, float, int)
    {"_ZN20CPedGeometryAnalyser21LiesInsideBoundingBoxERK4CPedRK7CVectorR7CEntity", "", "pxe", 1, 3, 0xa8}, // CPedGeometryAnalyser::LiesInsideBoundingBox(CPed const&, CVector const&, CEntity&)
    {"_ZN9CPedGroup28FindDistanceToFurthestMemberEv", "", "", 4, 2, 0x4a0}, // CPedGroup::FindDistanceToFurthestMember()
    {"_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed", "", "P", 4, 2, 0x4a0}, // CPedGroup::FindDistanceToNearestMember(CPed**)
    {"_ZN9CPedGroup5FlushEv", "", "", 16, 2, 0x4a0}, // CPedGroup::Flush()
    {"_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf", "", "pz", 0, 2, 0x4a0}, // CPedGroup::GetClosestGroupPed(CPed*, float*)
    {"_ZNK9CPedGroup16IsAnyoneUsingCarERK8CVehicle", "", "e", 0, 2, 0x4a0}, // CPedGroup::IsAnyoneUsingCar(CVehicle const&) const
    {"_ZN9CPedGroup24PlayerGaveCommand_AttackEP4CPedS1_", "", "pp", 16, 2, 0x4a0}, // CPedGroup::PlayerGaveCommand_Attack(CPed*, CPed*)
    {"_ZN9CPedGroup24PlayerGaveCommand_GatherEP4CPed", "", "p", 16, 2, 0x4a0}, // CPedGroup::PlayerGaveCommand_Gather(CPed*)
    {"_ZN9CPedGroup18RemoveAllFollowersEv", "", "", 16, 2, 0x4a0}, // CPedGroup::RemoveAllFollowers()
    {"_ZN9CPedGroup8TeleportERK7CVector", "", "x", 16, 2, 0x4a0}, // CPedGroup::Teleport(CVector const&)
    {"_ZNK33CPedGroupDefaultTaskAllocatorChat20AllocateDefaultTasksEP9CPedGroupP4CPed", "_ZTV33CPedGroupDefaultTaskAllocatorChat", "gp", 16, 1, 0x10}, // CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks(CPedGroup*, CPed*) const
    {"_ZNK33CPedGroupDefaultTaskAllocatorChat7GetTypeEv", "_ZTV33CPedGroupDefaultTaskAllocatorChat", "", 0, 1, 0x10}, // CPedGroupDefaultTaskAllocatorChat::GetType() const
    {"_ZNK43CPedGroupDefaultTaskAllocatorFollowAnyMeans20AllocateDefaultTasksEP9CPedGroupP4CPed", "_ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans", "gp", 16, 1, 0x10}, // CPedGroupDefaultTaskAllocatorFollowAnyMeans::AllocateDefaultTasks(CPedGroup*, CPed*) const
    {"_ZNK43CPedGroupDefaultTaskAllocatorFollowAnyMeans7GetTypeEv", "_ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans", "", 0, 1, 0x10}, // CPedGroupDefaultTaskAllocatorFollowAnyMeans::GetType() const
    {"_ZNK42CPedGroupDefaultTaskAllocatorFollowLimited20AllocateDefaultTasksEP9CPedGroupP4CPed", "_ZTV42CPedGroupDefaultTaskAllocatorFollowLimited", "gp", 16, 1, 0x10}, // CPedGroupDefaultTaskAllocatorFollowLimited::AllocateDefaultTasks(CPedGroup*, CPed*) const
    {"_ZNK42CPedGroupDefaultTaskAllocatorFollowLimited7GetTypeEv", "_ZTV42CPedGroupDefaultTaskAllocatorFollowLimited", "", 0, 1, 0x10}, // CPedGroupDefaultTaskAllocatorFollowLimited::GetType() const
    {"_ZNK35CPedGroupDefaultTaskAllocatorRandom20AllocateDefaultTasksEP9CPedGroupP4CPed", "_ZTV35CPedGroupDefaultTaskAllocatorRandom", "gp", 16, 1, 0x10}, // CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks(CPedGroup*, CPed*) const
    {"_ZNK35CPedGroupDefaultTaskAllocatorRandom7GetTypeEv", "_ZTV35CPedGroupDefaultTaskAllocatorRandom", "", 0, 1, 0x10}, // CPedGroupDefaultTaskAllocatorRandom::GetType() const
    {"_ZNK43CPedGroupDefaultTaskAllocatorSitInLeaderCar20AllocateDefaultTasksEP9CPedGroupP4CPed", "_ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar", "gp", 16, 1, 0x10}, // CPedGroupDefaultTaskAllocatorSitInLeaderCar::AllocateDefaultTasks(CPedGroup*, CPed*) const
    {"_ZNK43CPedGroupDefaultTaskAllocatorSitInLeaderCar7GetTypeEv", "_ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar", "", 0, 1, 0x10}, // CPedGroupDefaultTaskAllocatorSitInLeaderCar::GetType() const
    {"_ZNK39CPedGroupDefaultTaskAllocatorStandStill20AllocateDefaultTasksEP9CPedGroupP4CPed", "_ZTV39CPedGroupDefaultTaskAllocatorStandStill", "gp", 16, 1, 0x10}, // CPedGroupDefaultTaskAllocatorStandStill::AllocateDefaultTasks(CPedGroup*, CPed*) const
    {"_ZNK39CPedGroupDefaultTaskAllocatorStandStill7GetTypeEv", "_ZTV39CPedGroupDefaultTaskAllocatorStandStill", "", 0, 1, 0x10}, // CPedGroupDefaultTaskAllocatorStandStill::GetType() const
    {"_ZN30CPedGroupDefaultTaskAllocators3GetEi", "", "I", 1, 3, 0xa8}, // CPedGroupDefaultTaskAllocators::Get(int)
    {"_ZN19CPedGroupMembership11AddFollowerEP4CPed", "", "p", 16, 6, 0x50}, // CPedGroupMembership::AddFollower(CPed*)
    {"_ZN19CPedGroupMembership9AddMemberEP4CPedi", "", "pI", 16, 6, 0x50}, // CPedGroupMembership::AddMember(CPed*, int)
    {"_ZN19CPedGroupMembership16AppointNewLeaderEv", "", "", 16, 6, 0x50}, // CPedGroupMembership::AppointNewLeader()
    {"_ZN19CPedGroupMembershipC1ERKS_", "", "M", 18, 6, 0x50}, // CPedGroupMembership::CPedGroupMembership(CPedGroupMembership const&)
    {"_ZN19CPedGroupMembershipC2ERKS_", "", "M", 18, 6, 0x50}, // CPedGroupMembership::CPedGroupMembership(CPedGroupMembership const&)
    {"_ZN19CPedGroupMembership5FlushEv", "", "", 16, 6, 0x50}, // CPedGroupMembership::Flush()
    {"_ZN19CPedGroupMembership4FromERKS_", "", "M", 16, 6, 0x50}, // CPedGroupMembership::From(CPedGroupMembership const&)
    {"_ZN19CPedGroupMembership18RemoveAllFollowersEb", "", "B", 16, 6, 0x50}, // CPedGroupMembership::RemoveAllFollowers(bool)
    {"_ZN19CPedGroupMembership12RemoveMemberEP4CPed", "", "p", 16, 6, 0x50}, // CPedGroupMembership::RemoveMember(CPed*)
    {"_ZN19CPedGroupMembership12RemoveMemberEi", "", "I", 16, 6, 0x50}, // CPedGroupMembership::RemoveMember(int)
    {"_ZN19CPedGroupMembership16RemoveNFollowersEi", "", "I", 16, 6, 0x50}, // CPedGroupMembership::RemoveNFollowers(int)
    {"_ZN19CPedGroupMembership9SetLeaderEP4CPed", "", "p", 16, 6, 0x50}, // CPedGroupMembership::SetLeader(CPed*)
    {"_ZN10CPedGroups8AddGroupEv", "", "", 1, 3, 0xa8}, // CPedGroups::AddGroup()
    {"_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_", "", "pp", 1, 3, 0xa8}, // CPedGroups::AreInSameGroup(CPed const*, CPed const*)
    {"_ZN10CPedGroups18CleanUpForShutDownEv", "", "", 17, 3, 0xa8}, // CPedGroups::CleanUpForShutDown()
    {"_ZN10CPedGroups10GetGroupIdEP9CPedGroup", "", "g", 1, 3, 0xa8}, // CPedGroups::GetGroupId(CPedGroup*)
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", "", "p", 1, 3, 0xa8}, // CPedGroups::GetPedsGroup(CPed const*)
    {"_ZN10CPedGroups4InitEv", "", "", 17, 3, 0xa8}, // CPedGroups::Init()
    {"_ZN10CPedGroups13IsGroupLeaderEP4CPed", "", "p", 1, 3, 0xa8}, // CPedGroups::IsGroupLeader(CPed*)
    {"_ZN10CPedGroups16IsInPlayersGroupEPK4CPed", "", "p", 1, 3, 0xa8}, // CPedGroups::IsInPlayersGroup(CPed const*)
    {"_ZN10CPedGroups20RegisterKillByPlayerEv", "", "", 17, 3, 0xa8}, // CPedGroups::RegisterKillByPlayer()
    {"_ZN10CPedGroups27RemoveAllFollowersFromGroupEi", "", "I", 17, 3, 0xa8}, // CPedGroups::RemoveAllFollowersFromGroup(int)
    {"_ZN10CPedGroups11RemoveGroupEi", "", "I", 17, 3, 0xa8}, // CPedGroups::RemoveGroup(int)
    {"_ZN6CPedIK14GetWorldMatrixEP7RwFrameP11RwMatrixTag", "", "kk", 1, 3, 0xa8}, // CPedIK::GetWorldMatrix(RwFrame*, RwMatrixTag*)
    {"_ZN6CPedIK13PitchForSlopeEv", "", "", 16, 14, 0x28}, // CPedIK::PitchForSlope()
    {"_ZN6CPedIK18PointGunAtPositionERK7CVectorf", "", "xF", 0, 14, 0x28}, // CPedIK::PointGunAtPosition(CVector const&, float)
    {"_ZN6CPedIK19PointGunInDirectionEffbf", "", "FFBF", 0, 14, 0x28}, // CPedIK::PointGunInDirection(float, float, bool, float)
    {"_ZN6CPedIK11RotateTorsoEP18AnimBlendFrameDataR15LimbOrientationb", "", "fDB", 16, 14, 0x28}, // CPedIK::RotateTorso(AnimBlendFrameData*, LimbOrientation&, bool)
    {"_ZN6CPedIK17RotateTorsoForArmERK7CVector", "", "x", 16, 14, 0x28}, // CPedIK::RotateTorsoForArm(CVector const&)
    {"_ZN18CPedPizzaAttractor22GetHeadOfQueueWaitTimeEv", "_ZTV18CPedPizzaAttractor", "", 4, 4, 0xd0}, // CPedPizzaAttractor::GetHeadOfQueueWaitTime()
    {"_ZN13CPedPlacement15FindZCoorForPedEP7CVector", "", "x", 1, 3, 0xa8}, // CPedPlacement::FindZCoorForPed(CVector*)
    {"_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh", "", "xFIEIII", 1, 3, 0xa8}, // CPedPlacement::IsPositionClearForPed(CVector const&, float, int, CEntity**, unsigned char, unsigned char, unsigned char)
    {"_ZN13CPedPlacement21IsPositionClearOfCarsEPK4CPed", "", "p", 1, 3, 0xa8}, // CPedPlacement::IsPositionClearOfCars(CPed const*)
    {"_ZN13CPedPlacement21IsPositionClearOfCarsEPK7CVector", "", "x", 1, 3, 0xa8}, // CPedPlacement::IsPositionClearOfCars(CVector const*)
    {"_ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand", "", "n", 1, 3, 0xa8}, // CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(CEventScriptCommand*)
    {"_ZN22CPedScriptedTaskRecord27GetRecordAssociatedWithTaskEP5CTask", "", "t", 1, 3, 0xa8}, // CPedScriptedTaskRecord::GetRecordAssociatedWithTask(CTask*)
    {"_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPed", "", "p", 1, 3, 0xa8}, // CPedScriptedTaskRecord::GetStatus(CPed const*)
    {"_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPedi", "", "pI", 1, 3, 0xa8}, // CPedScriptedTaskRecord::GetStatus(CPed const*, int)
    {"_ZN22CPedScriptedTaskRecord13GetVacantSlotEv", "", "", 1, 3, 0xa8}, // CPedScriptedTaskRecord::GetVacantSlot()
    {"_ZN26CPedScriptedTaskRecordData5FlushEv", "", "", 16, 15, 0x28}, // CPedScriptedTaskRecordData::Flush()
    {"_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK19CEventScriptCommand", "", "pIn", 16, 15, 0x28}, // CPedScriptedTaskRecordData::Set(CPed*, int, CEventScriptCommand const*)
    {"_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK5CTask", "", "pIt", 16, 15, 0x28}, // CPedScriptedTaskRecordData::Set(CPed*, int, CTask const*)
    {"_ZN26CPedScriptedTaskRecordData24SetAsAttractorScriptTaskEP4CPediPK5CTask", "", "pIt", 16, 15, 0x28}, // CPedScriptedTaskRecordData::SetAsAttractorScriptTask(CPed*, int, CTask const*)
    {"_ZN26CPedScriptedTaskRecordData14SetAsGroupTaskEP4CPediPK5CTask", "", "pIt", 16, 15, 0x28}, // CPedScriptedTaskRecordData::SetAsGroupTask(CPed*, int, CTask const*)
    {"_ZNK20CPedShelterAttractor21ComputeAttractHeadingEiRf", "_ZTV20CPedShelterAttractor", "Iz", 16, 4, 0xd0}, // CPedShelterAttractor::ComputeAttractHeading(int, float&) const
    {"_ZNK20CPedShelterAttractor17ComputeAttractPosEiR7CVector", "_ZTV20CPedShelterAttractor", "Ix", 16, 4, 0xd0}, // CPedShelterAttractor::ComputeAttractPos(int, CVector&) const
    {"_ZN20CPedShelterAttractor15GetDisplacementEi", "", "I", 1, 3, 0xa8}, // CPedShelterAttractor::GetDisplacement(int)
    {"_ZN9CPedStats8ShutdownEv", "", "", 17, 3, 0xa8}, // CPedStats::Shutdown()
    {"_ZN16CPedStuckChecker12TestPedStuckEP4CPedP11CEventGroup", "", "pn", 0, 1, 0x10}, // CPedStuckChecker::TestPedStuck(CPed*, CEventGroup*)
    {"_ZN12CPedTaskPair5FlushEv", "", "", 16, 1, 0x20}, // CPedTaskPair::Flush()
    {"_ZN8CPedType10InitialiseEv", "", "", 17, 3, 0xa8}, // CPedType::Initialise()
    {"_ZN8CPedType11LoadPedDataEv", "", "", 17, 3, 0xa8}, // CPedType::LoadPedData()
    {"_ZN8CPedType8ShutdownEv", "", "", 17, 3, 0xa8}, // CPedType::Shutdown()
    {"_ZN9CPopCycle14FindNewPedTypeEP8ePedTypePibb", "", "yyBB", 1, 3, 0xa8}, // CPopCycle::FindNewPedType(ePedType*, int*, bool, bool)
    {"_ZN9CPopCycle20GetCurrentMaxNumCarsEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentMaxNumCars()
    {"_ZN9CPopCycle20GetCurrentMaxNumPedsEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentMaxNumPeds()
    {"_ZN9CPopCycle18GetCurrentPercCopsEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentPercCops()
    {"_ZN9CPopCycle21GetCurrentPercDealersEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentPercDealers()
    {"_ZN9CPopCycle19GetCurrentPercGangsEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentPercGangs()
    {"_ZN9CPopCycle24GetCurrentPercOther_CarsEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentPercOther_Cars()
    {"_ZN9CPopCycle24GetCurrentPercOther_PedsEv", "", "", 1, 3, 0xa8}, // CPopCycle::GetCurrentPercOther_Peds()
    {"_ZN9CPopCycle23GetCurrentPercTypeGroupEi", "", "I", 1, 3, 0xa8}, // CPopCycle::GetCurrentPercTypeGroup(int)
    {"_ZN9CPopCycle28PedIsAcceptableInCurrentZoneEi", "", "I", 1, 3, 0xa8}, // CPopCycle::PedIsAcceptableInCurrentZone(int)
    {"_ZN9CPopCycle19PlayerKilledADealerEv", "", "", 17, 3, 0xa8}, // CPopCycle::PlayerKilledADealer()
    {"_Z10TryClothesPKcS0_S0_", "", "sss", 17, 3, 0xa8}, // TryClothes(char const*, char const*, char const*)
    {"_Z9TryTattooPKcS0_", "", "ss", 17, 3, 0xa8}, // TryTattoo(char const*, char const*)
    {"_ZN13CPedAttractor16BroadcastArrivalEP4CPed", "_ZTV13CPedAttractor", "p", 0, 4, 0xd0}, // CPedAttractor::BroadcastArrival(CPed*)
    {"_ZN13CPedAttractor18BroadcastDepartureEP4CPed", "_ZTV13CPedAttractor", "p", 0, 4, 0xd0}, // CPedAttractor::BroadcastDeparture(CPed*)
    {"_ZN13CPedAttractor13DeRegisterPedEP4CPed", "_ZTV13CPedAttractor", "p", 0, 4, 0xd0}, // CPedAttractor::DeRegisterPed(CPed*)
    {"_ZN13CPedAttractor11RegisterPedEP4CPed", "_ZTV13CPedAttractor", "p", 0, 4, 0xd0}, // CPedAttractor::RegisterPed(CPed*)
    {"_ZN20CPedAttractorManager16BroadcastArrivalEP4CPedP13CPedAttractor", "", "pT", 0, 4, 0xa0}, // CPedAttractorManager::BroadcastArrival(CPed*, CPedAttractor*)
    {"_ZN20CPedAttractorManager16BroadcastArrivalEP4CPedP13CPedAttractorR6SArrayIS3_E", "", "pTS", 0, 4, 0xa0}, // CPedAttractorManager::BroadcastArrival(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)
    {"_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractor", "", "pT", 0, 4, 0xa0}, // CPedAttractorManager::BroadcastDeparture(CPed*, CPedAttractor*)
    {"_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractorR6SArrayIS3_E", "", "pTS", 0, 4, 0xa0}, // CPedAttractorManager::BroadcastDeparture(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)
    {"_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13CPedAttractor", "", "pT", 0, 4, 0xa0}, // CPedAttractorManager::DeRegisterPed(CPed*, CPedAttractor*)
    {"_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13CPedAttractorR6SArrayIS3_E", "", "pTS", 0, 4, 0xa0}, // CPedAttractorManager::DeRegisterPed(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)
    {"_ZN20CPedAttractorManager11RegisterPedEP4CPedP9C2dEffectP7CEntityiR6SArrayIP13CPedAttractorE", "", "paeIS", 0, 4, 0xa0}, // CPedAttractorManager::RegisterPed(CPed*, C2dEffect*, CEntity*, int, SArray<CPedAttractor*>&)
    {"_ZN20CPedAttractorManager24RegisterPedWithAttractorEP4CPedP9C2dEffectP7CEntityi", "", "paeI", 0, 4, 0xa0}, // CPedAttractorManager::RegisterPedWithAttractor(CPed*, C2dEffect*, CEntity*, int)
    {"_ZN20CPedShelterAttractor18BroadcastDepartureEP4CPed", "_ZTV20CPedShelterAttractor", "p", 0, 4, 0xd0}, // CPedShelterAttractor::BroadcastDeparture(CPed*)
    {"_ZN9CPopCycle27PickARandomGroupOfOtherPedsEv", "", "", 1, 3, 0xa8}, // CPopCycle::PickARandomGroupOfOtherPeds()
    {"_ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv", "", "", 1, 3, 0xa8}, // CPopCycle::PickPedMIToStreamInForCurrentZone()
    {"_ZN9CPopCycle6UpdateEv", "", "", 17, 3, 0xa8}, // CPopCycle::Update()
    {"_ZN9CPopCycle19UpdateAreaDodgynessEv", "", "", 17, 3, 0xa8}, // CPopCycle::UpdateAreaDodgyness()
    {"_ZN9CPopCycle21UpdateDealerStrengthsEv", "", "", 17, 3, 0xa8}, // CPopCycle::UpdateDealerStrengths()
    {"_ZN9CPopCycle16UpdateIsGangAreaEv", "", "", 17, 3, 0xa8}, // CPopCycle::UpdateIsGangArea()
    {"_ZN9CPopCycle17UpdatePercentagesEv", "", "", 17, 3, 0xa8}, // CPopCycle::UpdatePercentages()
    {"_ZN17CAttractorScanner26ScanForAttractorsInPtrListER8CPtrListRK4CPed", "", "lp", 16, 5, 0xe8}, // CAttractorScanner::ScanForAttractorsInPtrList(CPtrList&, CPed const&)
    {"_ZN17CAttractorScanner24ScanForAttractorsInRangeERK4CPed", "", "p", 16, 5, 0xe8}, // CAttractorScanner::ScanForAttractorsInRange(CPed const&)
    {"_ZN34CBuildingPotentialCollisionScanner39ScanForBuildingPotentialCollisionEventsERK4CPed", "", "p", 16, 5, 0x10}, // CBuildingPotentialCollisionScanner::ScanForBuildingPotentialCollisionEvents(CPed const&)
    {"_ZN12CCivilianPed14ProcessControlEv", "_ZTV12CCivilianPed", "", 16, 0, 0x988}, // CCivilianPed::ProcessControl()
    {"_ZN22CCollisionEventScanner22ScanForCollisionEventsER4CPedP11CEventGroup", "", "pn", 16, 5, 0x10}, // CCollisionEventScanner::ScanForCollisionEvents(CPed&, CEventGroup*)
    {"_ZN7CCopPed14ProcessControlEv", "_ZTV7CCopPed", "", 16, 0, 0x9c8}, // CCopPed::ProcessControl()
    {"_ZN13CEmergencyPed14ProcessControlEv", "_ZTV13CEmergencyPed", "", 16, 0, 0x988}, // CEmergencyPed::ProcessControl()
    {"_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed", "", "Ip", 16, 5, 0x98}, // CEntityScanner::ScanForEntitiesInRange(int, CPed const&)
    {"_ZN13CEventScanner13ScanForEventsER4CPed", "", "p", 16, 5, 0x130}, // CEventScanner::ScanForEvents(CPed&)
    {"_ZN13CEventScanner16ScanForEventsNowERK4CPedi", "", "pI", 16, 5, 0x130}, // CEventScanner::ScanForEventsNow(CPed const&, int)
    {"_ZN18CInterestingEvents21ScanForNearbyEntitiesEv", "", "", 16, 8, 0x178}, // CInterestingEvents::ScanForNearbyEntities()
    {"_ZN12CMentalState7ProcessERK4CPed", "", "p", 16, 1, 0x20}, // CMentalState::Process(CPed const&)
    {"_ZN18CNearbyFireScanner18ScanForNearbyFiresERK4CPed", "", "p", 16, 5, 0x10}, // CNearbyFireScanner::ScanForNearbyFires(CPed const&)
    {"_ZN32CObjectPotentialCollisionScanner37ScanForObjectPotentialCollisionEventsERK4CPed", "", "p", 16, 5, 0x10}, // CObjectPotentialCollisionScanner::ScanForObjectPotentialCollisionEvents(CPed const&)
    {"_ZN14CObjectScanner21ScanForObjectsInRangeERK4CPed", "_ZTV14CObjectScanner", "p", 16, 5, 0x98}, // CObjectScanner::ScanForObjectsInRange(CPed const&)
    {"_ZN23CPedAcquaintanceScanner28ScanForPedAcquaintanceEventsER4CPedPP7CEntityi", "", "pEI", 16, 5, 0x10}, // CPedAcquaintanceScanner::ScanForPedAcquaintanceEvents(CPed&, CEntity**, int)
    {"_ZN22CPedAttractorPedPlacer16PlacePedAtEffectERK9C2dEffectP7CEntityP4CPedf", "", "aepF", 17, 3, 0xa8}, // CPedAttractorPedPlacer::PlacePedAtEffect(C2dEffect const&, CEntity*, CPed*, float)
    {"_ZN9CPedGroup7ProcessEv", "", "", 16, 2, 0x4a0}, // CPedGroup::Process()
    {"_ZN19CPedGroupMembership7ProcessEv", "", "", 16, 6, 0x50}, // CPedGroupMembership::Process()
    {"_ZNK15CPedGroupPlacer14PlaceChatGroupE8ePedTypeiRK7CVectori", "", "IIxI", 0, 1, 0x10}, // CPedGroupPlacer::PlaceChatGroup(ePedType, int, CVector const&, int) const
    {"_ZNK15CPedGroupPlacer19PlaceFormationGroupE8ePedTypeiRK7CVectori", "", "IIxI", 0, 1, 0x10}, // CPedGroupPlacer::PlaceFormationGroup(ePedType, int, CVector const&, int) const
    {"_ZNK15CPedGroupPlacer10PlaceGroupE8ePedTypeiRK7CVectori", "", "IIxI", 0, 1, 0x10}, // CPedGroupPlacer::PlaceGroup(ePedType, int, CVector const&, int) const
    {"_ZNK15CPedGroupPlacer16PlaceRandomGroupE8ePedTypeiRK7CVectori", "", "IIxI", 0, 1, 0x10}, // CPedGroupPlacer::PlaceRandomGroup(ePedType, int, CVector const&, int) const
    {"_ZN10CPedGroups7ProcessEv", "", "", 17, 3, 0xa8}, // CPedGroups::Process()
    {"_ZNK29CPedPotentialCollisionScanner34ScanForPedPotentialCollisionEventsERK4CPedPS0_", "", "pp", 16, 5, 0x10}, // CPedPotentialCollisionScanner::ScanForPedPotentialCollisionEvents(CPed const&, CPed*) const
    {"_ZN11CPedScanner18ScanForPedsInRangeERK4CPed", "_ZTV11CPedScanner", "p", 16, 5, 0x98}, // CPedScanner::ScanForPedsInRange(CPed const&)
    {"_ZN22CPedScriptedTaskRecord7ProcessEv", "", "", 17, 3, 0xa8}, // CPedScriptedTaskRecord::Process()
    {"_ZN15CSexyPedScanner20ScanForSexyPedEventsERK4CPedPP7CEntityi", "", "pEI", 16, 5, 0x10}, // CSexyPedScanner::ScanForSexyPedEvents(CPed const&, CEntity**, int)
    {"_ZN33CVehiclePotentialCollisionScanner38ScanForVehiclePotentialCollisionEventsERK4CPedPP7CEntityi", "", "pEI", 16, 5, 0x10}, // CVehiclePotentialCollisionScanner::ScanForVehiclePotentialCollisionEvents(CPed const&, CEntity**, int)
    {"_ZN15CVehicleScanner22ScanForVehiclesInRangeERK4CPed", "_ZTV15CVehicleScanner", "p", 16, 5, 0x98}, // CVehicleScanner::ScanForVehiclesInRange(CPed const&)
    {"_Z16AddPlayerTextureP15RwTexDictionaryP9RwTexture", "", "kk", 17, 3, 0xa8}, // AddPlayerTexture(RwTexDictionary*, RwTexture*)
    {"_Z20CloneAtomicToFrameCBP8RwObjectPv", "", "kv", 1, 3, 0xa8}, // CloneAtomicToFrameCB(RwObject*, void*)
    {"_Z20FindAtomicFromNameCBP8RpAtomicPv", "", "kv", 1, 3, 0xa8}, // FindAtomicFromNameCB(RpAtomic*, void*)
    {"_Z17GetAtomicWithNameP7RpClumpPKc", "", "ks", 1, 3, 0xa8}, // GetAtomicWithName(RpClump*, char const*)
    {"_ZL16InstanceAtomicCBP8RpAtomicPv", "", "kv", 1, 3, 0xa8}, // InstanceAtomicCB(RpAtomic*, void*)
    {"_Z16PreInstanceClumpP7RpClump", "", "k", 1, 3, 0xa8}, // PreInstanceClump(RpClump*)
    {"_Z29RemoveAnimsFromAnimationBlockP7RpClumpPKc", "", "ks", 17, 3, 0xa8}, // RemoveAnimsFromAnimationBlock(RpClump*, char const*)
    {"_ZL16RemoveTexturesCBP9RwTexturePv", "", "kv", 1, 3, 0xa8}, // RemoveTexturesCB(RwTexture*, void*)
    {"_Z21SetAtomicVisibilityCBP8RwObjectPv", "", "kv", 1, 3, 0xa8}, // SetAtomicVisibilityCB(RwObject*, void*)
    {"_Z24SetPedAtomicVisibilityCBP8RwObjectPv", "", "kv", 1, 3, 0xa8}, // SetPedAtomicVisibilityCB(RwObject*, void*)
    {"_Z11WriteRasterP8RwRasterPKc", "", "ks", 17, 3, 0xa8}, // WriteRaster(RwRaster*, char const*)
    {"_ZN8CClothes17ConstructPedModelEjR15CPedClothesDescPKS0_b", "", "IhhB", 17, 3, 0xa8}, // CClothes::ConstructPedModel(unsigned int, CPedClothesDesc&, CPedClothesDesc const*, bool)
    {"_ZN8CClothes27GetDefaultPlayerMotionGroupEv", "", "", 1, 3, 0xa8}, // CClothes::GetDefaultPlayerMotionGroup()
    {"_ZN8CClothes26GetPlayerMotionGroupToLoadEv", "", "", 1, 3, 0xa8}, // CClothes::GetPlayerMotionGroupToLoad()
    {"_ZN8CClothes4InitEv", "", "", 17, 3, 0xa8}, // CClothes::Init()
    {"_ZN8CClothes15LoadClothesFileEv", "", "", 17, 3, 0xa8}, // CClothes::LoadClothesFile()
    {"_ZN8CClothes21RebuildCutscenePlayerEP10CPlayerPedi", "", "pI", 17, 3, 0xa8}, // CClothes::RebuildCutscenePlayer(CPlayerPed*, int)
    {"_ZN8CClothes13RebuildPlayerEP10CPlayerPedb", "", "pB", 17, 3, 0xa8}, // CClothes::RebuildPlayer(CPlayerPed*, bool)
    {"_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed", "", "p", 17, 3, 0xa8}, // CClothes::RebuildPlayerIfNeeded(CPlayerPed*)
    {"_ZN8CClothes23RequestMotionGroupAnimsEv", "", "", 17, 3, 0xa8}, // CClothes::RequestMotionGroupAnims()
    {"_ZN15CClothesBuilder9AddColourEP6RwRGBA", "", "Y", 1, 3, 0xa8}, // CClothesBuilder::AddColour(RwRGBA*)
    {"_ZN15CClothesBuilder13BlendGeometryEP7RpClumpPKcS3_S3_fff", "", "ksssFFF", 1, 3, 0xa8}, // CClothesBuilder::BlendGeometry(RpClump*, char const*, char const*, char const*, float, float, float)
    {"_ZN15CClothesBuilder13BlendGeometryEP7RpClumpPKcS3_ff", "", "kssFF", 1, 3, 0xa8}, // CClothesBuilder::BlendGeometry(RpClump*, char const*, char const*, float, float)
    {"_ZN15CClothesBuilder13BlendTexturesEP9RwTextureS1_S1_fffi", "", "kkkFFFI", 17, 3, 0xa8}, // CClothesBuilder::BlendTextures(RwTexture*, RwTexture*, RwTexture*, float, float, float, int)
    {"_ZN15CClothesBuilder13BlendTexturesEP9RwTextureS1_S1_fffiS1_", "", "kkkFFFIk", 17, 3, 0xa8}, // CClothesBuilder::BlendTextures(RwTexture*, RwTexture*, RwTexture*, float, float, float, int, RwTexture*)
    {"_ZN15CClothesBuilder13BlendTexturesEP9RwTextureS1_ffi", "", "kkFFI", 17, 3, 0xa8}, // CClothesBuilder::BlendTextures(RwTexture*, RwTexture*, float, float, int)
    {"_ZN15CClothesBuilder29BuildBoneIndexConversionTableEPhP16RpHAnimHierarchyi", "", "YkI", 17, 3, 0xa8}, // CClothesBuilder::BuildBoneIndexConversionTable(unsigned char*, RpHAnimHierarchy*, int)
    {"_ZN15CClothesBuilder30ConstructGeometryAndSkinArraysEP16RpHAnimHierarchyPP10RpGeometryPP15RwMatrixWeightsPPjjS4_PP10RpMaterial", "", "kKKKIKK", 17, 3, 0xa8}, // CClothesBuilder::ConstructGeometryAndSkinArrays(RpHAnimHierarchy*, RpGeometry**, RwMatrixWeights**, unsigned int**, unsigned int, RpGeometry**, RpMaterial**)
    {"_ZN15CClothesBuilder22ConstructGeometryArrayEPP10RpGeometryPjfff", "", "KyFFF", 17, 3, 0xa8}, // CClothesBuilder::ConstructGeometryArray(RpGeometry**, unsigned int*, float, float, float)
    {"_ZN15CClothesBuilder17ConstructTexturesEP15RwTexDictionaryPjfff", "", "kyFFF", 17, 3, 0xa8}, // CClothesBuilder::ConstructTextures(RwTexDictionary*, unsigned int*, float, float, float)
    {"_ZN15CClothesBuilder12CopyGeometryEP7RpClumpPKcS3_", "", "kss", 1, 3, 0xa8}, // CClothesBuilder::CopyGeometry(RpClump*, char const*, char const*)
    {"_ZN15CClothesBuilder11CopyTextureEP9RwTexture", "", "k", 1, 3, 0xa8}, // CClothesBuilder::CopyTexture(RwTexture*)
    {"_ZN15CClothesBuilder18CreateSkinnedClumpEP7RpClumpP15RwTexDictionaryR15CPedClothesDescPKS4_b", "", "kkhhB", 1, 3, 0xa8}, // CClothesBuilder::CreateSkinnedClump(RpClump*, RwTexDictionary*, CPedClothesDesc&, CPedClothesDesc const*, bool)
    {"_ZN15CClothesBuilder17DestroySkinArraysEP15RwMatrixWeightsPj", "", "ky", 17, 3, 0xa8}, // CClothesBuilder::DestroySkinArrays(RwMatrixWeights*, unsigned int*)
    {"_ZN15CClothesBuilder11FillPaletteEP6RwRGBA", "", "Y", 17, 3, 0xa8}, // CClothesBuilder::FillPalette(RwRGBA*)
    {"_ZN15CClothesBuilder17FindNearestColourEP6RwRGBA", "", "Y", 1, 3, 0xa8}, // CClothesBuilder::FindNearestColour(RwRGBA*)
    {"_ZN15CClothesBuilder17GetClothesTextureEjPKc", "", "Is", 1, 3, 0xa8}, // CClothesBuilder::GetClothesTexture(unsigned int, char const*)
    {"_ZN15CClothesBuilder18InitPaletteOctTreeEi", "", "I", 17, 3, 0xa8}, // CClothesBuilder::InitPaletteOctTree(int)
    {"_ZN15CClothesBuilder15LoadCdDirectoryEv", "", "", 17, 3, 0xa8}, // CClothesBuilder::LoadCdDirectory()
    {"_ZN15CClothesBuilder26PlaceTextureOnTopOfTextureEP9RwTextureS1_b", "", "kkB", 17, 3, 0xa8}, // CClothesBuilder::PlaceTextureOnTopOfTexture(RwTexture*, RwTexture*, bool)
    {"_ZN15CClothesBuilder21PreprocessClothesDescER15CPedClothesDescb", "", "hB", 17, 3, 0xa8}, // CClothesBuilder::PreprocessClothesDesc(CPedClothesDesc&, bool)
    {"_ZN15CClothesBuilder12PutOnClothesEP9RwTextureS1_b", "", "kkB", 1, 3, 0xa8}, // CClothesBuilder::PutOnClothes(RwTexture*, RwTexture*, bool)
    {"_ZN15CClothesBuilder20ReducePaletteOctTreeEi", "", "I", 17, 3, 0xa8}, // CClothesBuilder::ReducePaletteOctTree(int)
    {"_ZN15CClothesBuilder17ReducePaletteSizeEP9RwTexturei", "", "kI", 17, 3, 0xa8}, // CClothesBuilder::ReducePaletteSize(RwTexture*, int)
    {"_ZN15CClothesBuilder15ReleaseGeometryEi", "", "I", 17, 3, 0xa8}, // CClothesBuilder::ReleaseGeometry(int)
    {"_ZN15CClothesBuilder15RequestGeometryEij", "", "II", 17, 3, 0xa8}, // CClothesBuilder::RequestGeometry(int, unsigned int)
    {"_ZN15CClothesBuilder22ShutdownPaletteOctTreeEv", "", "", 17, 3, 0xa8}, // CClothesBuilder::ShutdownPaletteOctTree()
    {"_ZN15CClothesBuilder14StoreBoneArrayEP7RpClumpi", "", "kI", 17, 3, 0xa8}, // CClothesBuilder::StoreBoneArray(RpClump*, int)
    {"_ZN19CPedDebugVisualiser15SetRenderStatesEv", "", "", 16, 1, 0x10}, // CPedDebugVisualiser::SetRenderStates()
    {"_ZNK19CPedDebugVisualiser28VisualiseAttractorsInPtrListER8CPtrListRK4CPed", "", "lp", 16, 1, 0x10}, // CPedDebugVisualiser::VisualiseAttractorsInPtrList(CPtrList&, CPed const&) const
    {"_ZNK19CPedDebugVisualiser24VisualiseBoundingVolumesER4CPed", "", "p", 16, 1, 0x10}, // CPedDebugVisualiser::VisualiseBoundingVolumes(CPed&) const
    {"_ZNK19CPedDebugVisualiser25VisualiseHitSidesToPlayerER4CPed", "", "p", 16, 1, 0x10}, // CPedDebugVisualiser::VisualiseHitSidesToPlayer(CPed&) const
    {"_ZNK19CPedDebugVisualiser25VisualiseNearbyAttractorsERK4CPed", "", "p", 16, 1, 0x10}, // CPedDebugVisualiser::VisualiseNearbyAttractors(CPed const&) const
    {"_ZN19CPedDebugVisualiser23VisualisePedsNearPlayerEv", "", "", 16, 1, 0x10}, // CPedDebugVisualiser::VisualisePedsNearPlayer()
    {"_ZNK19CPedDebugVisualiser13VisualiseTextERK4CPed", "", "p", 16, 1, 0x10}, // CPedDebugVisualiser::VisualiseText(CPed const&) const
};

} // namespace

// Triage r13: ped_w13_0 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_0_0, "_Z23GetClothesModelFromNamePKc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g);
}
DT_TEST(ped_wave13, ped_w13_0_0_v, "_Z23GetClothesModelFromNamePKc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[0], g, 2);
}
DT_TEST(ped_wave13, ped_w13_0_1, "_Z22GetPedAttractorManagerv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g);
}
DT_TEST(ped_wave13, ped_w13_0_1_v, "_Z22GetPedAttractorManagerv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[1], g, 2);
}
DT_TEST(ped_wave13, ped_w13_0_2, "_Z16GetTouchDistancebfff7CVectorS_Pf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g);
}
DT_TEST(ped_wave13, ped_w13_0_2_v, "_Z16GetTouchDistancebfff7CVectorS_Pf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[2], g, 2);
}
DT_TEST(ped_wave13, ped_w13_0_3, "_Z17IsPedPointerValidP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g);
}
DT_TEST(ped_wave13, ped_w13_0_3_v, "_Z17IsPedPointerValidP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[3], g, 2);
}
DT_TEST(ped_wave13, ped_w13_0_4, "_Z21LOSBlockedBetweenPedsP7CEntityS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g);
}
DT_TEST(ped_wave13, ped_w13_0_4_v, "_Z21LOSBlockedBetweenPedsP7CEntityS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 2);
}
DT_TEST(ped_wave13, ped_w13_0_5, "_Z33PlayRandomAnimationsFromAnimBlockP4CPed12AssocGroupIdji") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g);
}
DT_TEST(ped_wave13, ped_w13_0_5_v, "_Z33PlayRandomAnimationsFromAnimBlockP4CPed12AssocGroupIdji") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 2);
}

// Triage r13: ped_w13_1 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_1_0, "_Z17ResolveClothesIDsv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g);
}
DT_TEST(ped_wave13, ped_w13_1_0_v, "_Z17ResolveClothesIDsv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[8], g, 2);
}
DT_TEST(ped_wave13, ped_w13_1_3, "_ZN17CAttractorScanner9AddEffectEP9C2dEffectP7CEntityRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g);
}
DT_TEST(ped_wave13, ped_w13_1_3_v, "_ZN17CAttractorScanner9AddEffectEP9C2dEffectP7CEntityRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 2);
}
DT_TEST(ped_wave13, ped_w13_1_4, "_ZN17CAttractorScanner5ClearEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g);
}
DT_TEST(ped_wave13, ped_w13_1_4_v, "_ZN17CAttractorScanner5ClearEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[12], g, 2);
}
DT_TEST(ped_wave13, ped_w13_1_5, "_ZN17CAttractorScanner25GetClosestAttractorOfTypeERK7CVectorfiiPKcbPK9C2dEffectRPS5_RP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g);
}
DT_TEST(ped_wave13, ped_w13_1_5_v, "_ZN17CAttractorScanner25GetClosestAttractorOfTypeERK7CVectorfiiPKcbPK9C2dEffectRPS5_RP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[13], g, 2);
}
DT_TEST(ped_wave13, ped_w13_1_6, "_ZNK17CAttractorScanner26GetNearestAttractorInRangeERP9C2dEffectRP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g);
}
DT_TEST(ped_wave13, ped_w13_1_6_v, "_ZNK17CAttractorScanner26GetNearestAttractorInRangeERP9C2dEffectRP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[14], g, 2);
}

// Triage r13: ped_w13_2 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_2_4, "_ZN7CCopPed17AddCriminalToKillEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g);
}
DT_TEST(ped_wave13, ped_w13_2_4_v, "_ZN7CCopPed17AddCriminalToKillEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[20], g, 2);
}
DT_TEST(ped_wave13, ped_w13_2_7, "_ZN7CCopPed20ClearCriminalsToKillEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g);
}
DT_TEST(ped_wave13, ped_w13_2_7_v, "_ZN7CCopPed20ClearCriminalsToKillEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[23], g, 2);
}

// Triage r13: ped_w13_3 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_3_0, "_ZN7CCopPed20RemoveCriminalToKillEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g);
}
DT_TEST(ped_wave13, ped_w13_3_0_v, "_ZN7CCopPed20RemoveCriminalToKillEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[24], g, 2);
}
DT_TEST(ped_wave13, ped_w13_3_1, "_ZN7CCopPed10SetPartnerEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g);
}
DT_TEST(ped_wave13, ped_w13_3_1_v, "_ZN7CCopPed10SetPartnerEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[25], g, 2);
}
DT_TEST(ped_wave13, ped_w13_3_4, "_ZN9CDecision3AddEiPfPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g);
}
DT_TEST(ped_wave13, ped_w13_3_4_v, "_ZN9CDecision3AddEiPfPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[28], g, 2);
}
DT_TEST(ped_wave13, ped_w13_3_5, "_ZN9CDecision4FromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g);
}
DT_TEST(ped_wave13, ped_w13_3_5_v, "_ZN9CDecision4FromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[29], g, 2);
}
DT_TEST(ped_wave13, ped_w13_3_6, "_ZNK9CDecision12MakeDecisionEibiiiiRsS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g);
}
DT_TEST(ped_wave13, ped_w13_3_6_v, "_ZNK9CDecision12MakeDecisionEibiiiiRsS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[30], g, 2);
}
DT_TEST(ped_wave13, ped_w13_3_7, "_ZN9CDecision3SetEPiPA4_fPA2_iPA6_f") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g);
}
DT_TEST(ped_wave13, ped_w13_3_7_v, "_ZN9CDecision3SetEPiPA4_fPA2_iPA6_f") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[31], g, 2);
}

// Triage r13: ped_w13_4 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_4_0, "_ZN9CDecision10SetDefaultEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g);
}
DT_TEST(ped_wave13, ped_w13_4_0_v, "_ZN9CDecision10SetDefaultEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[32], g, 2);
}
DT_TEST(ped_wave13, ped_w13_4_1, "_ZN9CDecisionaSERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g);
}
DT_TEST(ped_wave13, ped_w13_4_1_v, "_ZN9CDecisionaSERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[33], g, 2);
}
DT_TEST(ped_wave13, ped_w13_4_2, "_ZN19CDecisionMakerTypes16AddDecisionMakerERK14CDecisionMakerhhi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g);
}
DT_TEST(ped_wave13, ped_w13_4_2_v, "_ZN19CDecisionMakerTypes16AddDecisionMakerERK14CDecisionMakerhhi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[34], g, 2);
}
DT_TEST(ped_wave13, ped_w13_4_3, "_ZN19CDecisionMakerTypes16AddEventResponseEiiiPfPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g);
}
DT_TEST(ped_wave13, ped_w13_4_3_v, "_ZN19CDecisionMakerTypes16AddEventResponseEiiiPfPi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[35], g, 2);
}
DT_TEST(ped_wave13, ped_w13_4_4, "_ZN19CDecisionMakerTypes17CopyDecisionMakerEiih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g);
}
DT_TEST(ped_wave13, ped_w13_4_4_v, "_ZN19CDecisionMakerTypes17CopyDecisionMakerEiih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[36], g, 2);
}
DT_TEST(ped_wave13, ped_w13_4_5, "_ZN19CDecisionMakerTypes31FlushDecisionMakerEventResponseEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g);
}
DT_TEST(ped_wave13, ped_w13_4_5_v, "_ZN19CDecisionMakerTypes31FlushDecisionMakerEventResponseEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 2);
}
DT_TEST(ped_wave13, ped_w13_4_6, "_ZNK19CDecisionMakerTypes11HasResponseERK4CPedPKii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g);
}
DT_TEST(ped_wave13, ped_w13_4_6_v, "_ZNK19CDecisionMakerTypes11HasResponseERK4CPedPKii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[38], g, 2);
}

// Triage r13: ped_w13_5 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_5_0, "_ZNK19CDecisionMakerTypes12MakeDecisionERK4CPediibiiiibRsS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g);
}
DT_TEST(ped_wave13, ped_w13_5_0_v, "_ZNK19CDecisionMakerTypes12MakeDecisionERK4CPediibiiiibRsS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[40], g, 2);
}
DT_TEST(ped_wave13, ped_w13_5_1, "_ZNK19CDecisionMakerTypes12MakeDecisionERK9CPedGroupiibiiii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g);
}
DT_TEST(ped_wave13, ped_w13_5_1_v, "_ZNK19CDecisionMakerTypes12MakeDecisionERK9CPedGroupiibiiii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[41], g, 2);
}
DT_TEST(ped_wave13, ped_w13_5_4, "_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g);
}
DT_TEST(ped_wave13, ped_w13_5_4_v, "_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[44], g, 2);
}
DT_TEST(ped_wave13, ped_w13_5_7, "_ZN29CDecisionMakerTypesFileLoader7ReStartEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g);
}
DT_TEST(ped_wave13, ped_w13_5_7_v, "_ZN29CDecisionMakerTypesFileLoader7ReStartEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[47], g, 2);
}

// Triage r13: ped_w13_6 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_6_1, "_ZNK15CDecisionSimple12MakeDecisionEiRsRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g);
}
DT_TEST(ped_wave13, ped_w13_6_1_v, "_ZNK15CDecisionSimple12MakeDecisionEiRsRi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[49], g, 2);
}
DT_TEST(ped_wave13, ped_w13_6_2, "_ZN15CDecisionSimple3SetEPiPhi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g);
}
DT_TEST(ped_wave13, ped_w13_6_2_v, "_ZN15CDecisionSimple3SetEPiPhi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[50], g, 2);
}
DT_TEST(ped_wave13, ped_w13_6_3, "_ZN15CDecisionSimple10SetDefaultEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g);
}
DT_TEST(ped_wave13, ped_w13_6_3_v, "_ZN15CDecisionSimple10SetDefaultEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[51], g, 2);
}
DT_TEST(ped_wave13, ped_w13_6_6, "_ZN13CEmergencyPed7InRangeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g);
}
DT_TEST(ped_wave13, ped_w13_6_6_v, "_ZN13CEmergencyPed7InRangeEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[54], g, 2);
}
// Triage r13: ped_w13_7 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_7_0, "_ZN13CEventScannerC1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g);
}
DT_TEST(ped_wave13, ped_w13_7_0_v, "_ZN13CEventScannerC1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_1, "_ZN13CEventScannerC2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g);
}
DT_TEST(ped_wave13, ped_w13_7_1_v, "_ZN13CEventScannerC2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[57], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_2, "_ZN13CEventScanner5ClearEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g);
}
DT_TEST(ped_wave13, ped_w13_7_2_v, "_ZN13CEventScanner5ClearEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_3, "_ZN13CEventScannerD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g);
}
DT_TEST(ped_wave13, ped_w13_7_3_v, "_ZN13CEventScannerD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[59], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_4, "_ZN6CGangs18ChooseGangPedModelEs") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g);
}
DT_TEST(ped_wave13, ped_w13_7_4_v, "_ZN6CGangs18ChooseGangPedModelEs") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[60], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_5, "_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g);
}
DT_TEST(ped_wave13, ped_w13_7_5_v, "_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[61], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_6, "_ZN18CInterestingEventsC1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g);
}
DT_TEST(ped_wave13, ped_w13_7_6_v, "_ZN18CInterestingEventsC1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[62], g, 2);
}
DT_TEST(ped_wave13, ped_w13_7_7, "_ZN18CInterestingEventsC2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g);
}
DT_TEST(ped_wave13, ped_w13_7_7_v, "_ZN18CInterestingEventsC2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[63], g, 2);
}

DT_TEST(ped_wave13, ped_w13_10_1, "_ZN8COctTreeD1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g);
}
DT_TEST(ped_wave13, ped_w13_10_1_v, "_ZN8COctTreeD1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 2);
}
DT_TEST(ped_wave13, ped_w13_10_2, "_ZN8COctTreeD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[82], g);
}
DT_TEST(ped_wave13, ped_w13_10_2_v, "_ZN8COctTreeD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[82], g, 2);
}
DT_TEST(ped_wave13, ped_w13_10_3, "_ZN12COctTreeBase11FillPaletteEPh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[83], g);
}
DT_TEST(ped_wave13, ped_w13_10_3_v, "_ZN12COctTreeBase11FillPaletteEPh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[83], g, 2);
}
DT_TEST(ped_wave13, ped_w13_10_4, "_ZN12COctTreeBase4InitEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[84], g);
}
DT_TEST(ped_wave13, ped_w13_10_4_v, "_ZN12COctTreeBase4InitEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[84], g, 2);
}
DT_TEST(ped_wave13, ped_w13_10_5, "_ZN12COctTreeBase6InsertEhhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g);
}
DT_TEST(ped_wave13, ped_w13_10_5_v, "_ZN12COctTreeBase6InsertEhhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 2);
}
DT_TEST(ped_wave13, ped_w13_10_6, "_ZN12COctTreeBase10InsertTreeEhhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g);
}
DT_TEST(ped_wave13, ped_w13_10_6_v, "_ZN12COctTreeBase10InsertTreeEhhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g, 2);
}
DT_TEST(ped_wave13, ped_w13_10_7, "_ZN12COctTreeBase14ReduceBranchesEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g);
}
DT_TEST(ped_wave13, ped_w13_10_7_v, "_ZN12COctTreeBase14ReduceBranchesEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 2);
}

// Triage r13: ped_w13_11 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_11_0, "_ZN23CPedAcquaintanceScanner20AddAcquaintanceEventERK4CPediPS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g);
}
DT_TEST(ped_wave13, ped_w13_11_0_v, "_ZN23CPedAcquaintanceScanner20AddAcquaintanceEventERK4CPediPS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[88], g, 2);
}
DT_TEST(ped_wave13, ped_w13_11_1, "_ZN23CPedAcquaintanceScanner13CanJoinLARiotERK4CPedS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g);
}
DT_TEST(ped_wave13, ped_w13_11_1_v, "_ZN23CPedAcquaintanceScanner13CanJoinLARiotERK4CPedS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 2);
}
DT_TEST(ped_wave13, ped_w13_11_2, "_ZN23CPedAcquaintanceScanner23FindClosestAcquaintanceER4CPediPP7CEntityiRPS0_Ri") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g);
}
DT_TEST(ped_wave13, ped_w13_11_2_v, "_ZN23CPedAcquaintanceScanner23FindClosestAcquaintanceER4CPediPP7CEntityiRPS0_Ri") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 2);
}
DT_TEST(ped_wave13, ped_w13_11_3, "_ZNK23CPedAcquaintanceScanner15IsScanPermittedERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g);
}
DT_TEST(ped_wave13, ped_w13_11_3_v, "_ZNK23CPedAcquaintanceScanner15IsScanPermittedERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[91], g, 2);
}
DT_TEST(ped_wave13, ped_w13_11_4, "_ZN23CPedAcquaintanceScanner21ScanAcquaintanceTypesERK4CPediiPS0_RS3_Ri") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g);
}
DT_TEST(ped_wave13, ped_w13_11_4_v, "_ZN23CPedAcquaintanceScanner21ScanAcquaintanceTypesERK4CPediiPS0_RS3_Ri") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 2);
}
DT_TEST(ped_wave13, ped_w13_11_6, "_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g);
}
DT_TEST(ped_wave13, ped_w13_11_6_v, "_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[94], g, 2);
}
// Triage r13: ped_w13_12 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_12_1, "_ZN13CPedAttractordlEPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g);
}
DT_TEST(ped_wave13, ped_w13_12_1_v, "_ZN13CPedAttractordlEPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 2);
}
DT_TEST(ped_wave13, ped_w13_12_2, "_ZN13CPedAttractornwEm") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g);
}
DT_TEST(ped_wave13, ped_w13_12_2_v, "_ZN13CPedAttractornwEm") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[98], g, 2);
}
DT_TEST(ped_wave13, ped_w13_12_4, "_ZN20CPedAttractorManager23ComputeEffectForwardDirEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g);
}
DT_TEST(ped_wave13, ped_w13_12_4_v, "_ZN20CPedAttractorManager23ComputeEffectForwardDirEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[100], g, 2);
}
DT_TEST(ped_wave13, ped_w13_12_5, "_ZN20CPedAttractorManager16ComputeEffectPosEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g);
}
DT_TEST(ped_wave13, ped_w13_12_5_v, "_ZN20CPedAttractorManager16ComputeEffectPosEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 2);
}
DT_TEST(ped_wave13, ped_w13_12_6, "_ZN20CPedAttractorManager21ComputeEffectQueueDirEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g);
}
DT_TEST(ped_wave13, ped_w13_12_6_v, "_ZN20CPedAttractorManager21ComputeEffectQueueDirEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[102], g, 2);
}
DT_TEST(ped_wave13, ped_w13_12_7, "_ZN20CPedAttractorManager19ComputeEffectUseDirEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g);
}
DT_TEST(ped_wave13, ped_w13_12_7_v, "_ZN20CPedAttractorManager19ComputeEffectUseDirEPK9C2dEffectRK7CMatrixR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[103], g, 2);
}

// Triage r13: ped_w13_13 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_13_0, "_ZNK20CPedAttractorManager23FindAssociatedAttractorEPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g);
}
DT_TEST(ped_wave13, ped_w13_13_0_v, "_ZNK20CPedAttractorManager23FindAssociatedAttractorEPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[104], g, 2);
}
DT_TEST(ped_wave13, ped_w13_13_2, "_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g);
}
DT_TEST(ped_wave13, ped_w13_13_2_v, "_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 2);
}
DT_TEST(ped_wave13, ped_w13_13_4, "_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4CPedPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g);
}
DT_TEST(ped_wave13, ped_w13_13_4_v, "_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4CPedPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[108], g, 2);
}
DT_TEST(ped_wave13, ped_w13_13_7, "_ZN20CPedAttractorManager14IsApproachableEP9C2dEffectRK7CMatrixiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g);
}
DT_TEST(ped_wave13, ped_w13_13_7_v, "_ZN20CPedAttractorManager14IsApproachableEP9C2dEffectRK7CMatrixiP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[111], g, 2);
}

// Triage r13: ped_w13_14 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_14_0, "_ZNK20CPedAttractorManager15IsPedRegisteredEP4CPedRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g);
}
DT_TEST(ped_wave13, ped_w13_14_0_v, "_ZNK20CPedAttractorManager15IsPedRegisteredEP4CPedRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 2);
}
DT_TEST(ped_wave13, ped_w13_14_3, "_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPedPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g);
}
DT_TEST(ped_wave13, ped_w13_14_3_v, "_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPedPK9C2dEffectPK7CEntityRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[115], g, 2);
}
DT_TEST(ped_wave13, ped_w13_14_5, "_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffectRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g);
}
DT_TEST(ped_wave13, ped_w13_14_5_v, "_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffectRK6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[117], g, 2);
}
DT_TEST(ped_wave13, ped_w13_14_6, "_ZN20CPedAttractorManager19RestoreStuffFromMemEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g);
}
DT_TEST(ped_wave13, ped_w13_14_6_v, "_ZN20CPedAttractorManager19RestoreStuffFromMemEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[118], g, 2);
}
DT_TEST(ped_wave13, ped_w13_14_7, "_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g);
}
DT_TEST(ped_wave13, ped_w13_14_7_v, "_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[119], g, 2);
}

// Triage r13: ped_w13_15 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_15_0, "_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g);
}
DT_TEST(ped_wave13, ped_w13_15_0_v, "_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 2);
}
DT_TEST(ped_wave13, ped_w13_15_1, "_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g);
}
DT_TEST(ped_wave13, ped_w13_15_1_v, "_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 2);
}
DT_TEST(ped_wave13, ped_w13_15_2, "_ZN20CPedGeometryAnalyser17CanPedTargetPointERK4CPedRK7CVectorb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g);
}
DT_TEST(ped_wave13, ped_w13_15_2_v, "_ZN20CPedGeometryAnalyser17CanPedTargetPointERK4CPedRK7CVectorb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[122], g, 2);
}
DT_TEST(ped_wave13, ped_w13_15_3, "_ZN20CPedGeometryAnalyser24ComputeBuildingHitPointsERK7CVectorS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g);
}
DT_TEST(ped_wave13, ped_w13_15_3_v, "_ZN20CPedGeometryAnalyser24ComputeBuildingHitPointsERK7CVectorS2_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[123], g, 2);
}
DT_TEST(ped_wave13, ped_w13_15_4, "_ZN20CPedGeometryAnalyser18ComputeClearTargetERK4CPedRK7CVectorRS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g);
}
DT_TEST(ped_wave13, ped_w13_15_4_v, "_ZN20CPedGeometryAnalyser18ComputeClearTargetERK4CPedRK7CVectorRS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 2);
}
DT_TEST(ped_wave13, ped_w13_15_7, "_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK7CVectorPS1_RS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g);
}
DT_TEST(ped_wave13, ped_w13_15_7_v, "_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK7CVectorPS1_RS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 2);
}

// Triage r13: ped_w13_16 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_16_1, "_ZN20CPedGeometryAnalyser38ComputeEntityBoundingBoxCentreUncachedEfPK7CVectorRS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g);
}
DT_TEST(ped_wave13, ped_w13_16_1_v, "_ZN20CPedGeometryAnalyser38ComputeEntityBoundingBoxCentreUncachedEfPK7CVectorRS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[129], g, 2);
}
DT_TEST(ped_wave13, ped_w13_16_6, "_ZN20CPedGeometryAnalyser38ComputeEntityBoundingBoxPlanesUncachedEfPK7CVectorPS0_Pf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g);
}
DT_TEST(ped_wave13, ped_w13_16_6_v, "_ZN20CPedGeometryAnalyser38ComputeEntityBoundingBoxPlanesUncachedEfPK7CVectorPS0_Pf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 2);
}
// Triage r13: ped_w13_17 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_17_1, "_ZN20CPedGeometryAnalyser45ComputeEntityBoundingBoxSegmentPlanesUncachedEPK7CVectorRS0_PS0_Pf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g);
}
DT_TEST(ped_wave13, ped_w13_17_1_v, "_ZN20CPedGeometryAnalyser45ComputeEntityBoundingBoxSegmentPlanesUncachedEPK7CVectorRS0_PS0_Pf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[137], g, 2);
}
DT_TEST(ped_wave13, ped_w13_17_4, "_ZN20CPedGeometryAnalyser17ComputeEntityDirsERK7CEntityP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g);
}
DT_TEST(ped_wave13, ped_w13_17_4_v, "_ZN20CPedGeometryAnalyser17ComputeEntityDirsERK7CEntityP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[140], g, 2);
}
DT_TEST(ped_wave13, ped_w13_17_7, "_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorPS1_PKf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g);
}
DT_TEST(ped_wave13, ped_w13_17_7_v, "_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorPS1_PKf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[143], g, 2);
}

// Triage r13: ped_w13_18 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_18_1, "_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK9CPhysical") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g);
}
DT_TEST(ped_wave13, ped_w13_18_1_v, "_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK9CPhysical") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 2);
}
DT_TEST(ped_wave13, ped_w13_18_2, "_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g);
}
DT_TEST(ped_wave13, ped_w13_18_2_v, "_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[146], g, 2);
}
DT_TEST(ped_wave13, ped_w13_18_3, "_ZN20CPedGeometryAnalyser18ComputePedShotSideERK4CPedRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g);
}
DT_TEST(ped_wave13, ped_w13_18_3_v, "_ZN20CPedGeometryAnalyser18ComputePedShotSideERK4CPedRK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[147], g, 2);
}
DT_TEST(ped_wave13, ped_w13_18_6, "_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphereERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g);
}
DT_TEST(ped_wave13, ped_w13_18_6_v, "_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphereERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 2);
}
// Triage r13: ped_w13_19 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_19_1, "_ZN20CPedGeometryAnalyser13GetNearestPedERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g);
}
DT_TEST(ped_wave13, ped_w13_19_1_v, "_ZN20CPedGeometryAnalyser13GetNearestPedERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[153], g, 2);
}
DT_TEST(ped_wave13, ped_w13_19_3_v, "_ZN20CPedGeometryAnalyser7IsInAirERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[155], g, 2);
}
DT_TEST(ped_wave13, ped_w13_19_4, "_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g);
}
DT_TEST(ped_wave13, ped_w13_19_4_v, "_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[156], g, 2);
}
DT_TEST(ped_wave13, ped_w13_19_6, "_ZN9CPedGroup28FindDistanceToFurthestMemberEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g);
}
DT_TEST(ped_wave13, ped_w13_19_6_v, "_ZN9CPedGroup28FindDistanceToFurthestMemberEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 2);
}
DT_TEST(ped_wave13, ped_w13_19_7, "_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g);
}
DT_TEST(ped_wave13, ped_w13_19_7_v, "_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 2);
}

// Triage r13: ped_w13_20 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_20_0, "_ZN9CPedGroup5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g);
}
DT_TEST(ped_wave13, ped_w13_20_0_v, "_ZN9CPedGroup5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[160], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_1, "_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g);
}
DT_TEST(ped_wave13, ped_w13_20_1_v, "_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_2_v, "_ZNK9CPedGroup16IsAnyoneUsingCarERK8CVehicle") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[162], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_3, "_ZN9CPedGroup24PlayerGaveCommand_AttackEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g);
}
DT_TEST(ped_wave13, ped_w13_20_3_v, "_ZN9CPedGroup24PlayerGaveCommand_AttackEP4CPedS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[163], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_4_v, "_ZN9CPedGroup24PlayerGaveCommand_GatherEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[164], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_5, "_ZN9CPedGroup18RemoveAllFollowersEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g);
}
DT_TEST(ped_wave13, ped_w13_20_5_v, "_ZN9CPedGroup18RemoveAllFollowersEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_6, "_ZN9CPedGroup8TeleportERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g);
}
DT_TEST(ped_wave13, ped_w13_20_6_v, "_ZN9CPedGroup8TeleportERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[166], g, 2);
}
DT_TEST(ped_wave13, ped_w13_20_7, "_ZNK33CPedGroupDefaultTaskAllocatorChat20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g);
}
DT_TEST(ped_wave13, ped_w13_20_7_v, "_ZNK33CPedGroupDefaultTaskAllocatorChat20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[167], g, 2);
}


// Triage r13: ped_w13_22 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_22_0, "_ZNK43CPedGroupDefaultTaskAllocatorSitInLeaderCar7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g);
}
DT_TEST(ped_wave13, ped_w13_22_0_v, "_ZNK43CPedGroupDefaultTaskAllocatorSitInLeaderCar7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[176], g, 2);
}
DT_TEST(ped_wave13, ped_w13_22_1, "_ZNK39CPedGroupDefaultTaskAllocatorStandStill20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g);
}
DT_TEST(ped_wave13, ped_w13_22_1_v, "_ZNK39CPedGroupDefaultTaskAllocatorStandStill20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[177], g, 2);
}
DT_TEST(ped_wave13, ped_w13_22_2, "_ZNK39CPedGroupDefaultTaskAllocatorStandStill7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g);
}
DT_TEST(ped_wave13, ped_w13_22_2_v, "_ZNK39CPedGroupDefaultTaskAllocatorStandStill7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 2);
}
DT_TEST(ped_wave13, ped_w13_22_3, "_ZN30CPedGroupDefaultTaskAllocators3GetEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g);
}
DT_TEST(ped_wave13, ped_w13_22_3_v, "_ZN30CPedGroupDefaultTaskAllocators3GetEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[179], g, 2);
}
DT_TEST(ped_wave13, ped_w13_22_4, "_ZN19CPedGroupMembership11AddFollowerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g);
}
DT_TEST(ped_wave13, ped_w13_22_4_v, "_ZN19CPedGroupMembership11AddFollowerEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[180], g, 2);
}
DT_TEST(ped_wave13, ped_w13_22_5, "_ZN19CPedGroupMembership9AddMemberEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g);
}
DT_TEST(ped_wave13, ped_w13_22_5_v, "_ZN19CPedGroupMembership9AddMemberEP4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[181], g, 2);
}
DT_TEST(ped_wave13, ped_w13_22_6, "_ZN19CPedGroupMembership16AppointNewLeaderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g);
}
DT_TEST(ped_wave13, ped_w13_22_6_v, "_ZN19CPedGroupMembership16AppointNewLeaderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 2);
}
// Triage r13: ped_w13_23 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_23_1, "_ZN19CPedGroupMembership5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g);
}
DT_TEST(ped_wave13, ped_w13_23_1_v, "_ZN19CPedGroupMembership5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[185], g, 2);
}
DT_TEST(ped_wave13, ped_w13_23_3, "_ZN19CPedGroupMembership18RemoveAllFollowersEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g);
}
DT_TEST(ped_wave13, ped_w13_23_3_v, "_ZN19CPedGroupMembership18RemoveAllFollowersEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[187], g, 2);
}
DT_TEST(ped_wave13, ped_w13_23_4, "_ZN19CPedGroupMembership12RemoveMemberEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g);
}
DT_TEST(ped_wave13, ped_w13_23_4_v, "_ZN19CPedGroupMembership12RemoveMemberEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[188], g, 2);
}
DT_TEST(ped_wave13, ped_w13_23_6, "_ZN19CPedGroupMembership16RemoveNFollowersEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g);
}
DT_TEST(ped_wave13, ped_w13_23_6_v, "_ZN19CPedGroupMembership16RemoveNFollowersEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[190], g, 2);
}
DT_TEST(ped_wave13, ped_w13_24,
        "_ZN10CPedGroups8AddGroupEv",
        "_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_",
        "_ZN10CPedGroups18CleanUpForShutDownEv",
        "_ZN10CPedGroups10GetGroupIdEP9CPedGroup",
        "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
        "_ZN10CPedGroups4InitEv",
        "_ZN10CPedGroups13IsGroupLeaderEP4CPed",
        "_ZN10CPedGroups16IsInPlayersGroupEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 192; i < 200; ++i)
        runEntry(c, kEntries[i], g);
}

// Triage r13: ped_w13_25 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_25_0, "_ZN10CPedGroups20RegisterKillByPlayerEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g);
}
DT_TEST(ped_wave13, ped_w13_25_0_v, "_ZN10CPedGroups20RegisterKillByPlayerEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[200], g, 2);
}
DT_TEST(ped_wave13, ped_w13_25_1, "_ZN10CPedGroups27RemoveAllFollowersFromGroupEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g);
}
DT_TEST(ped_wave13, ped_w13_25_1_v, "_ZN10CPedGroups27RemoveAllFollowersFromGroupEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[201], g, 2);
}
DT_TEST(ped_wave13, ped_w13_25_2, "_ZN10CPedGroups11RemoveGroupEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g);
}
DT_TEST(ped_wave13, ped_w13_25_2_v, "_ZN10CPedGroups11RemoveGroupEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[202], g, 2);
}

// Triage r13: ped_w13_26 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_26_1, "_ZN18CPedPizzaAttractor22GetHeadOfQueueWaitTimeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g);
}
DT_TEST(ped_wave13, ped_w13_26_1_v, "_ZN18CPedPizzaAttractor22GetHeadOfQueueWaitTimeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 2);
}
DT_TEST(ped_wave13, ped_w13_26_2, "_ZN13CPedPlacement15FindZCoorForPedEP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[210], g);
}
DT_TEST(ped_wave13, ped_w13_26_2_v, "_ZN13CPedPlacement15FindZCoorForPedEP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[210], g, 2);
}
DT_TEST(ped_wave13, ped_w13_26_3, "_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[211], g);
}
DT_TEST(ped_wave13, ped_w13_26_3_v, "_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[211], g, 2);
}
DT_TEST(ped_wave13, ped_w13_26_4, "_ZN13CPedPlacement21IsPositionClearOfCarsEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[212], g);
}
DT_TEST(ped_wave13, ped_w13_26_4_v, "_ZN13CPedPlacement21IsPositionClearOfCarsEPK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[212], g, 2);
}
DT_TEST(ped_wave13, ped_w13_26_5, "_ZN13CPedPlacement21IsPositionClearOfCarsEPK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[213], g);
}
DT_TEST(ped_wave13, ped_w13_26_5_v, "_ZN13CPedPlacement21IsPositionClearOfCarsEPK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[213], g, 2);
}
DT_TEST(ped_wave13, ped_w13_26_6, "_ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g);
}
DT_TEST(ped_wave13, ped_w13_26_6_v, "_ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[214], g, 2);
}
DT_TEST(ped_wave13, ped_w13_26_7, "_ZN22CPedScriptedTaskRecord27GetRecordAssociatedWithTaskEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[215], g);
}
DT_TEST(ped_wave13, ped_w13_26_7_v, "_ZN22CPedScriptedTaskRecord27GetRecordAssociatedWithTaskEP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[215], g, 2);
}

DT_TEST(ped_wave13, ped_w13_27,
        "_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPed",
        "_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPedi",
        "_ZN22CPedScriptedTaskRecord13GetVacantSlotEv",
        "_ZN26CPedScriptedTaskRecordData5FlushEv",
        "_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK19CEventScriptCommand",
        "_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK5CTask",
        "_ZN26CPedScriptedTaskRecordData24SetAsAttractorScriptTaskEP4CPediPK5CTask",
        "_ZN26CPedScriptedTaskRecordData14SetAsGroupTaskEP4CPediPK5CTask") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 216; i < 224; ++i)
        runEntry(c, kEntries[i], g);
}

// Triage r13: ped_w13_28 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_28_0, "_ZNK20CPedShelterAttractor21ComputeAttractHeadingEiRf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g);
}
DT_TEST(ped_wave13, ped_w13_28_0_v, "_ZNK20CPedShelterAttractor21ComputeAttractHeadingEiRf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[224], g, 2);
}
DT_TEST(ped_wave13, ped_w13_28_1, "_ZNK20CPedShelterAttractor17ComputeAttractPosEiR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g);
}
DT_TEST(ped_wave13, ped_w13_28_1_v, "_ZNK20CPedShelterAttractor17ComputeAttractPosEiR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[225], g, 2);
}
DT_TEST(ped_wave13, ped_w13_28_2, "_ZN20CPedShelterAttractor15GetDisplacementEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g);
}
DT_TEST(ped_wave13, ped_w13_28_2_v, "_ZN20CPedShelterAttractor15GetDisplacementEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[226], g, 2);
}
DT_TEST(ped_wave13, ped_w13_28_4, "_ZN16CPedStuckChecker12TestPedStuckEP4CPedP11CEventGroup") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g);
}
DT_TEST(ped_wave13, ped_w13_28_4_v, "_ZN16CPedStuckChecker12TestPedStuckEP4CPedP11CEventGroup") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 2);
}

// Triage r13: ped_w13_29 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_29_1, "_ZN9CPopCycle14FindNewPedTypeEP8ePedTypePibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g);
}
DT_TEST(ped_wave13, ped_w13_29_1_v, "_ZN9CPopCycle14FindNewPedTypeEP8ePedTypePibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[233], g, 2);
}
DT_TEST(ped_wave13, ped_w13_29_2, "_ZN9CPopCycle20GetCurrentMaxNumCarsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g);
}
DT_TEST(ped_wave13, ped_w13_29_2_v, "_ZN9CPopCycle20GetCurrentMaxNumCarsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[234], g, 2);
}
DT_TEST(ped_wave13, ped_w13_29_3, "_ZN9CPopCycle20GetCurrentMaxNumPedsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g);
}
DT_TEST(ped_wave13, ped_w13_29_3_v, "_ZN9CPopCycle20GetCurrentMaxNumPedsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[235], g, 2);
}
DT_TEST(ped_wave13, ped_w13_29_4, "_ZN9CPopCycle18GetCurrentPercCopsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g);
}
DT_TEST(ped_wave13, ped_w13_29_4_v, "_ZN9CPopCycle18GetCurrentPercCopsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[236], g, 2);
}
DT_TEST(ped_wave13, ped_w13_29_5, "_ZN9CPopCycle21GetCurrentPercDealersEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g);
}
DT_TEST(ped_wave13, ped_w13_29_5_v, "_ZN9CPopCycle21GetCurrentPercDealersEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[237], g, 2);
}
DT_TEST(ped_wave13, ped_w13_29_6, "_ZN9CPopCycle19GetCurrentPercGangsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g);
}
DT_TEST(ped_wave13, ped_w13_29_6_v, "_ZN9CPopCycle19GetCurrentPercGangsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[238], g, 2);
}
DT_TEST(ped_wave13, ped_w13_29_7, "_ZN9CPopCycle24GetCurrentPercOther_CarsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g);
}
DT_TEST(ped_wave13, ped_w13_29_7_v, "_ZN9CPopCycle24GetCurrentPercOther_CarsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[239], g, 2);
}

// Triage r13: ped_w13_30 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_30_0, "_ZN9CPopCycle24GetCurrentPercOther_PedsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g);
}
DT_TEST(ped_wave13, ped_w13_30_0_v, "_ZN9CPopCycle24GetCurrentPercOther_PedsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[240], g, 2);
}
DT_TEST(ped_wave13, ped_w13_30_1, "_ZN9CPopCycle23GetCurrentPercTypeGroupEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g);
}
DT_TEST(ped_wave13, ped_w13_30_1_v, "_ZN9CPopCycle23GetCurrentPercTypeGroupEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 2);
}
DT_TEST(ped_wave13, ped_w13_30_2, "_ZN9CPopCycle28PedIsAcceptableInCurrentZoneEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g);
}
DT_TEST(ped_wave13, ped_w13_30_2_v, "_ZN9CPopCycle28PedIsAcceptableInCurrentZoneEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 2);
}
DT_TEST(ped_wave13, ped_w13_30_3, "_ZN9CPopCycle19PlayerKilledADealerEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g);
}
DT_TEST(ped_wave13, ped_w13_30_3_v, "_ZN9CPopCycle19PlayerKilledADealerEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[243], g, 2);
}
DT_TEST(ped_wave13, ped_w13_30_5, "_Z9TryTattooPKcS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g);
}
DT_TEST(ped_wave13, ped_w13_30_5_v, "_Z9TryTattooPKcS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[245], g, 2);
}

// Triage r13: ped_w13_31 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_31_5, "_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractorR6SArrayIS3_E") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g);
}
DT_TEST(ped_wave13, ped_w13_31_5_v, "_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractorR6SArrayIS3_E") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 2);
}
DT_TEST(ped_wave13, ped_w13_31_7, "_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13CPedAttractorR6SArrayIS3_E") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[255], g);
}
DT_TEST(ped_wave13, ped_w13_31_7_v, "_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13CPedAttractorR6SArrayIS3_E") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[255], g, 2);
}

// Triage r13: ped_w13_32 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_32_1, "_ZN20CPedAttractorManager24RegisterPedWithAttractorEP4CPedP9C2dEffectP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[257], g);
}
DT_TEST(ped_wave13, ped_w13_32_1_v, "_ZN20CPedAttractorManager24RegisterPedWithAttractorEP4CPedP9C2dEffectP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[257], g, 2);
}
DT_TEST(ped_wave13, ped_w13_q260, "_ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[260], g, 6);
}
DT_TEST(ped_wave13, ped_w13_32_5, "_ZN9CPopCycle6UpdateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g);
}
DT_TEST(ped_wave13, ped_w13_32_5_v, "_ZN9CPopCycle6UpdateEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[261], g, 2);
}
DT_TEST(ped_wave13, ped_w13_32_6, "_ZN9CPopCycle19UpdateAreaDodgynessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g);
}
DT_TEST(ped_wave13, ped_w13_32_6_v, "_ZN9CPopCycle19UpdateAreaDodgynessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[262], g, 2);
}
DT_TEST(ped_wave13, ped_w13_32_7, "_ZN9CPopCycle21UpdateDealerStrengthsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g);
}
DT_TEST(ped_wave13, ped_w13_32_7_v, "_ZN9CPopCycle21UpdateDealerStrengthsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 2);
}

// Triage r13: ped_w13_33 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_33_0, "_ZN9CPopCycle16UpdateIsGangAreaEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g);
}
DT_TEST(ped_wave13, ped_w13_33_0_v, "_ZN9CPopCycle16UpdateIsGangAreaEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[264], g, 2);
}
DT_TEST(ped_wave13, ped_w13_33_1, "_ZN9CPopCycle17UpdatePercentagesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g);
}
DT_TEST(ped_wave13, ped_w13_33_1_v, "_ZN9CPopCycle17UpdatePercentagesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[265], g, 2);
}
DT_TEST(ped_wave13, ped_w13_33_2, "_ZN17CAttractorScanner26ScanForAttractorsInPtrListER8CPtrListRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g);
}
DT_TEST(ped_wave13, ped_w13_33_2_v, "_ZN17CAttractorScanner26ScanForAttractorsInPtrListER8CPtrListRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[266], g, 2);
}
DT_TEST(ped_wave13, ped_w13_33_3, "_ZN17CAttractorScanner24ScanForAttractorsInRangeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g);
}
DT_TEST(ped_wave13, ped_w13_33_3_v, "_ZN17CAttractorScanner24ScanForAttractorsInRangeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[267], g, 2);
}
DT_TEST(ped_wave13, ped_w13_33_4, "_ZN34CBuildingPotentialCollisionScanner39ScanForBuildingPotentialCollisionEventsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g);
}
DT_TEST(ped_wave13, ped_w13_33_4_v, "_ZN34CBuildingPotentialCollisionScanner39ScanForBuildingPotentialCollisionEventsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[268], g, 2);
}
DT_TEST(ped_wave13, ped_w13_33_6, "_ZN22CCollisionEventScanner22ScanForCollisionEventsER4CPedP11CEventGroup") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g);
}
DT_TEST(ped_wave13, ped_w13_33_6_v, "_ZN22CCollisionEventScanner22ScanForCollisionEventsER4CPedP11CEventGroup") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[270], g, 2);
}

// Triage r13: ped_w13_34 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_34_1_v, "_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[273], g, 2);
}
DT_TEST(ped_wave13, ped_w13_34_2_v, "_ZN13CEventScanner13ScanForEventsER4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[274], g, 2);
}
DT_TEST(ped_wave13, ped_w13_34_3, "_ZN13CEventScanner16ScanForEventsNowERK4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g);
}
DT_TEST(ped_wave13, ped_w13_34_3_v, "_ZN13CEventScanner16ScanForEventsNowERK4CPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[275], g, 2);
}
DT_TEST(ped_wave13, ped_w13_34_4, "_ZN18CInterestingEvents21ScanForNearbyEntitiesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g);
}
DT_TEST(ped_wave13, ped_w13_34_4_v, "_ZN18CInterestingEvents21ScanForNearbyEntitiesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 2);
}
DT_TEST(ped_wave13, ped_w13_34_5, "_ZN12CMentalState7ProcessERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g);
}
DT_TEST(ped_wave13, ped_w13_34_5_v, "_ZN12CMentalState7ProcessERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 2);
}
DT_TEST(ped_wave13, ped_w13_34_6_v, "_ZN18CNearbyFireScanner18ScanForNearbyFiresERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 2);
}
DT_TEST(ped_wave13, ped_w13_34_7, "_ZN32CObjectPotentialCollisionScanner37ScanForObjectPotentialCollisionEventsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g);
}
DT_TEST(ped_wave13, ped_w13_34_7_v, "_ZN32CObjectPotentialCollisionScanner37ScanForObjectPotentialCollisionEventsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 2);
}

// Triage r13: ped_w13_35 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_35_0_v, "_ZN14CObjectScanner21ScanForObjectsInRangeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[280], g, 2);
}
DT_TEST(ped_wave13, ped_w13_35_1, "_ZN23CPedAcquaintanceScanner28ScanForPedAcquaintanceEventsER4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g);
}
DT_TEST(ped_wave13, ped_w13_35_1_v, "_ZN23CPedAcquaintanceScanner28ScanForPedAcquaintanceEventsER4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 2);
}
DT_TEST(ped_wave13, ped_w13_35_2, "_ZN22CPedAttractorPedPlacer16PlacePedAtEffectERK9C2dEffectP7CEntityP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g);
}
DT_TEST(ped_wave13, ped_w13_35_2_v, "_ZN22CPedAttractorPedPlacer16PlacePedAtEffectERK9C2dEffectP7CEntityP4CPedf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[282], g, 2);
}
DT_TEST(ped_wave13, ped_w13_35_4, "_ZN19CPedGroupMembership7ProcessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g);
}
DT_TEST(ped_wave13, ped_w13_35_4_v, "_ZN19CPedGroupMembership7ProcessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[284], g, 2);
}

// Triage r13: ped_w13_36 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_36_2, "_ZNK29CPedPotentialCollisionScanner34ScanForPedPotentialCollisionEventsERK4CPedPS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g);
}
DT_TEST(ped_wave13, ped_w13_36_2_v, "_ZNK29CPedPotentialCollisionScanner34ScanForPedPotentialCollisionEventsERK4CPedPS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[290], g, 2);
}
DT_TEST(ped_wave13, ped_w13_36_3_v, "_ZN11CPedScanner18ScanForPedsInRangeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 2);
}
DT_TEST(ped_wave13, ped_w13_36_4, "_ZN22CPedScriptedTaskRecord7ProcessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g);
}
DT_TEST(ped_wave13, ped_w13_36_4_v, "_ZN22CPedScriptedTaskRecord7ProcessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[292], g, 2);
}
DT_TEST(ped_wave13, ped_w13_36_5, "_ZN15CSexyPedScanner20ScanForSexyPedEventsERK4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g);
}
DT_TEST(ped_wave13, ped_w13_36_5_v, "_ZN15CSexyPedScanner20ScanForSexyPedEventsERK4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 2);
}
DT_TEST(ped_wave13, ped_w13_36_6, "_ZN33CVehiclePotentialCollisionScanner38ScanForVehiclePotentialCollisionEventsERK4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g);
}
DT_TEST(ped_wave13, ped_w13_36_6_v, "_ZN33CVehiclePotentialCollisionScanner38ScanForVehiclePotentialCollisionEventsERK4CPedPP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[294], g, 2);
}
DT_TEST(ped_wave13, ped_w13_36_7_v, "_ZN15CVehicleScanner22ScanForVehiclesInRangeERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[295], g, 2);
}

// Triage r13: ped_w13_37 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_37_0, "_Z16AddPlayerTextureP15RwTexDictionaryP9RwTexture") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g);
}
DT_TEST(ped_wave13, ped_w13_37_0_v, "_Z16AddPlayerTextureP15RwTexDictionaryP9RwTexture") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 2);
}
DT_TEST(ped_wave13, ped_w13_37_3, "_Z17GetAtomicWithNameP7RpClumpPKc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[299], g);
}
DT_TEST(ped_wave13, ped_w13_37_6_v, "_Z29RemoveAnimsFromAnimationBlockP7RpClumpPKc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[302], g, 2);
}

// Triage r13: ped_w13_38 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_38_0, "_Z21SetAtomicVisibilityCBP8RwObjectPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g);
}
DT_TEST(ped_wave13, ped_w13_38_0_v, "_Z21SetAtomicVisibilityCBP8RwObjectPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[304], g, 2);
}
DT_TEST(ped_wave13, ped_w13_38_1, "_Z24SetPedAtomicVisibilityCBP8RwObjectPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g);
}
DT_TEST(ped_wave13, ped_w13_38_1_v, "_Z24SetPedAtomicVisibilityCBP8RwObjectPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 2);
}
DT_TEST(ped_wave13, ped_w13_38_4, "_ZN8CClothes27GetDefaultPlayerMotionGroupEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g);
}
DT_TEST(ped_wave13, ped_w13_38_4_v, "_ZN8CClothes27GetDefaultPlayerMotionGroupEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[308], g, 2);
}
DT_TEST(ped_wave13, ped_w13_38_5, "_ZN8CClothes26GetPlayerMotionGroupToLoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g);
}
DT_TEST(ped_wave13, ped_w13_38_5_v, "_ZN8CClothes26GetPlayerMotionGroupToLoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[309], g, 2);
}

// Triage r13: ped_w13_39 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_39_3, "_ZN8CClothes23RequestMotionGroupAnimsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g);
}
DT_TEST(ped_wave13, ped_w13_39_3_v, "_ZN8CClothes23RequestMotionGroupAnimsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[315], g, 2);
}

// Triage r13: ped_w13_40 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_40_2, "_ZN15CClothesBuilder29BuildBoneIndexConversionTableEPhP16RpHAnimHierarchyi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g);
}
DT_TEST(ped_wave13, ped_w13_40_2_v, "_ZN15CClothesBuilder29BuildBoneIndexConversionTableEPhP16RpHAnimHierarchyi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 2);
}

// Triage r13: ped_w13_41 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).

// Triage r13: ped_w13_42 was crash/fail/timeout as a group of
// 8; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_42_0, "_ZN15CClothesBuilder21PreprocessClothesDescER15CPedClothesDescb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g);
}
DT_TEST(ped_wave13, ped_w13_42_0_v, "_ZN15CClothesBuilder21PreprocessClothesDescER15CPedClothesDescb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 2);
}
DT_TEST(ped_wave13, ped_w13_42_4, "_ZN15CClothesBuilder15ReleaseGeometryEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g);
}
DT_TEST(ped_wave13, ped_w13_42_4_v, "_ZN15CClothesBuilder15ReleaseGeometryEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 2);
}
DT_TEST(ped_wave13, ped_w13_42_6, "_ZN15CClothesBuilder22ShutdownPaletteOctTreeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g);
}
DT_TEST(ped_wave13, ped_w13_42_6_v, "_ZN15CClothesBuilder22ShutdownPaletteOctTreeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 2);
}

// Triage r13: ped_w13_43 was crash/fail/timeout as a group of
// 7; split per entry + mode-2 variant _v so one
// bad entry no longer hides the rest (311/351 symbols
// never passed any variant in r13).
DT_TEST(ped_wave13, ped_w13_43_1, "_ZNK19CPedDebugVisualiser28VisualiseAttractorsInPtrListER8CPtrListRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g);
}
DT_TEST(ped_wave13, ped_w13_43_1_v, "_ZNK19CPedDebugVisualiser28VisualiseAttractorsInPtrListER8CPtrListRK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 2);
}
DT_TEST(ped_wave13, ped_w13_43_4, "_ZNK19CPedDebugVisualiser25VisualiseNearbyAttractorsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g);
}
DT_TEST(ped_wave13, ped_w13_43_4_v, "_ZNK19CPedDebugVisualiser25VisualiseNearbyAttractorsERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 2);
}
DT_TEST(ped_wave13, ped_w13_43_5, "_ZN19CPedDebugVisualiser23VisualisePedsNearPlayerEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g);
}
DT_TEST(ped_wave13, ped_w13_43_5_v, "_ZN19CPedDebugVisualiser23VisualisePedsNearPlayerEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 2);
}
DT_TEST(ped_wave13, ped_w13_43_6, "_ZNK19CPedDebugVisualiser13VisualiseTextERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g);
}
DT_TEST(ped_wave13, ped_w13_43_6_v, "_ZNK19CPedDebugVisualiser13VisualiseTextERK4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[350], g, 2);
}

// Triage r19: mode-3 variant _x for the observed-root
// clusters only (see header note): geometry analyser,
// attractor/manager, group membership, scanner Clear.
DT_TEST(ped_wave13, ped_w13_x55, "_ZN14CEntityScanner5ClearEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x93, "_ZN13CPedAttractor13AbortPedTasksEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[93], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x95, "_ZNK13CPedAttractor13GetTaskForPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[95], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x96, "_ZN13CPedAttractor13SetTaskForPedEP4CPedP5CTask") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x105, "_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x107, "_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4CPedPK9C2dEffectPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[107], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x109, "_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[109], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x110, "_ZN20CPedAttractorManager25HasQueueTailArrivedAtSlotEPK9C2dEffectPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[110], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x113, "_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[113], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x114, "_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPedPK9C2dEffectPK7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[114], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x116, "_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffect") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[116], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x125, "_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPedR7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x126, "_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK7CVectorR7CEntityRS0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[126], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x128, "_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxCentreEfR7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x130, "_ZN20CPedGeometryAnalyser41ComputeEntityBoundingBoxCentreUncachedAllEfR7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[130], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x131, "_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[131], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x132, "_ZN20CPedGeometryAnalyser39ComputeEntityBoundingBoxCornersUncachedEfR7CEntityP7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[132], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x133, "_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x135, "_ZN20CPedGeometryAnalyser41ComputeEntityBoundingBoxPlanesUncachedAllEfR7CEntityP7CVectorPf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[135], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x136, "_ZN20CPedGeometryAnalyser37ComputeEntityBoundingBoxSegmentPlanesEfR7CEntityP7CVectorPf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x138, "_ZN20CPedGeometryAnalyser48ComputeEntityBoundingBoxSegmentPlanesUncachedAllEfR7CEntityP7CVectorPf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[138], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x139, "_ZN20CPedGeometryAnalyser27ComputeEntityBoundingSphereERK4CPedR7CEntityR10CColSphere") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x144, "_ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x151, "_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK4CPedRK7CVectorR7CEntityRf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[151], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x154, "_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntityRK7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[154], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x157, "_ZN20CPedGeometryAnalyser21LiesInsideBoundingBoxERK4CPedRK7CVectorR7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[157], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x183, "_ZN19CPedGroupMembershipC1ERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x184, "_ZN19CPedGroupMembershipC2ERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[184], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x186, "_ZN19CPedGroupMembership4FromERKS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[186], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x189, "_ZN19CPedGroupMembership12RemoveMemberEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[189], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x191, "_ZN19CPedGroupMembership9SetLeaderEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[191], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x248, "_ZN13CPedAttractor13DeRegisterPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x249, "_ZN13CPedAttractor11RegisterPedEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x250, "_ZN20CPedAttractorManager16BroadcastArrivalEP4CPedP13CPedAttractor") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[250], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x252, "_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractor") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[252], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x254, "_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13CPedAttractor") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[254], g, 3);
}
DT_TEST(ped_wave13, ped_w13_x257, "_ZN20CPedAttractorManager24RegisterPedWithAttractorEP4CPedP9C2dEffectP7CEntityi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[257], g, 3);
}

// Batch45 mode-4 variant _y cases retired in batch50
// (veto retirement; each symbol keeps its mode-5 _z).

DT_TEST(ped_wave13, ped_w13_8,
        "_ZN18CInterestingEvents19GetInterestingEventEv",
        "_ZN18CInterestingEvents15InvalidateEventEPK17TInterestingEvent",
        "_ZN18CInterestingEvents26InvalidateNonVisibleEventsEv",
        "_ZN18CInterestingEventsD1Ev",
        "_ZN18CInterestingEventsD2Ev",
        "_ZN15CLoadedCarGroup18PickLeastUsedModelEi",
        "_ZN15CLoadedCarGroup13PickRandomCarEbb",
        "_ZN15CLoadedCarGroup16SortBasedOnUsageEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 64; i < 72; ++i)
        runEntry(c, kEntries[i], g);
}
DT_TEST(ped_wave13, ped_w13_9,
        "_ZN8COctTree11FillPaletteEPh",
        "_ZN8COctTree17FindNearestColourEhhh",
        "_ZN8COctTree8InitPoolEPvi",
        "_ZN8COctTree10InsertTreeEhhh",
        "_ZN8COctTree10ReduceTreeEv",
        "_ZN8COctTree14RemoveChildrenEv",
        "_ZN8COctTree12ShutdownPoolEv",
        "_ZN8COctTree5emptyEv") {
    Guards g;
    if (!g.install(c)) return;
    for (int i = 72; i < 80; ++i)
        runEntry(c, kEntries[i], g);
}

// Batch48 mode-5 variant _z: every never-pass reversed
// entry from batch47 (94) plus the 8 allocator entries
// split from the retired ped_w13_21 group case.
// cases.inc regen by integrator before rerun.
DT_TEST(ped_wave13, ped_w13_z6, "_Z29RecurseFrameChildrenToCloneCBP7RwFramePv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[6], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z7, "_Z32RecurseFrameChildrenVisibilityCBP7RwFramePv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[7], g, 5);
}
DT_TEST(ped_wave13, ped_w13_b9, "_Z10SetFatStatf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[9], g, 13);
}
DT_TEST(ped_wave13, ped_w13_b10, "_Z13SetMuscleStatf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[10], g, 13);
}
DT_TEST(ped_wave13, ped_w13_q15, "_ZN17CAttractorScanner30GetNearestPedNotUsingAttractorERK9C2dEffect") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[15], g, 6);
}
DT_TEST(ped_wave13, ped_w13_e16, "_ZN12CCivilianPedC1E8ePedTypej") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[16], g, 16);
}
DT_TEST(ped_wave13, ped_w13_e17, "_ZN12CCivilianPedC2E8ePedTypej") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[17], g, 16);
}
DT_TEST(ped_wave13, ped_w13_b18, "_ZN12CCivilianPedD1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[18], g, 13);
}
DT_TEST(ped_wave13, ped_w13_b19, "_ZN12CCivilianPedD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[19], g, 13);
}
DT_TEST(ped_wave13, ped_w13_e21, "_ZN7CCopPedC1E8eCopType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[21], g, 16);
}
DT_TEST(ped_wave13, ped_w13_e22, "_ZN7CCopPedC2E8eCopType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[22], g, 16);
}
DT_TEST(ped_wave13, ped_w13_b26, "_ZN7CCopPedD1Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[26], g, 13);
}
DT_TEST(ped_wave13, ped_w13_b27, "_ZN7CCopPedD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 13);
}
DT_TEST(ped_wave13, ped_w13_t39, "_ZN19CDecisionMakerTypes16LoadEventIndicesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[39], g, 9);
}
DT_TEST(ped_wave13, ped_w13_q42, "_ZN19CDecisionMakerTypes19RemoveDecisionMakerEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[42], g, 6);
}
DT_TEST(ped_wave13, ped_w13_q43, "_ZN29CDecisionMakerTypesFileLoader12GetGrpDMNameEiPc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[43], g, 6);
}
DT_TEST(ped_wave13, ped_w13_t45, "_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKcR14CDecisionMaker") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[45], g, 9);
}
DT_TEST(ped_wave13, ped_w13_t46, "_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[46], g, 9);
}
DT_TEST(ped_wave13, ped_w13_q48, "_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[48], g, 6);
}
DT_TEST(ped_wave13, ped_w13_e52, "_ZN13CEmergencyPedC1Ejj") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[52], g, 16);
}
DT_TEST(ped_wave13, ped_w13_e53, "_ZN13CEmergencyPedC2Ejj") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[53], g, 16);
}
DT_TEST(ped_wave13, ped_w13_z80, "_ZN8COctTreenwEm") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[80], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z99, "_ZN13CPedAttractorD2Ev") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[99], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z141, "_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[141], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z142, "_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorR7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[142], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z148, "_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[148], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z149, "_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedRK7CVectorR7CEntityS5_R11CPointRoutei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[149], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z152, "_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK7CVectorS2_R7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[152], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z168, "_ZNK33CPedGroupDefaultTaskAllocatorChat7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[168], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z169, "_ZNK43CPedGroupDefaultTaskAllocatorFollowAnyMeans20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z170, "_ZNK43CPedGroupDefaultTaskAllocatorFollowAnyMeans7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z171, "_ZNK42CPedGroupDefaultTaskAllocatorFollowLimited20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[171], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z172, "_ZNK42CPedGroupDefaultTaskAllocatorFollowLimited7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[172], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z173, "_ZNK35CPedGroupDefaultTaskAllocatorRandom20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z174, "_ZNK35CPedGroupDefaultTaskAllocatorRandom7GetTypeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[174], g, 5);
}
DT_TEST(ped_wave13, ped_w13_s175, "_ZNK43CPedGroupDefaultTaskAllocatorSitInLeaderCar20AllocateDefaultTasksEP9CPedGroupP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[175], g, 8);
}
DT_TEST(ped_wave13, ped_w13_z203, "_ZN6CPedIK14GetWorldMatrixEP7RwFrameP11RwMatrixTag") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 5);
}
DT_TEST(ped_wave13, ped_w13_q204, "_ZN6CPedIK13PitchForSlopeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[204], g, 6);
}
DT_TEST(ped_wave13, ped_w13_u205, "_ZN6CPedIK18PointGunAtPositionERK7CVectorf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[205], g, 10);
}
DT_TEST(ped_wave13, ped_w13_u206, "_ZN6CPedIK19PointGunInDirectionEffbf") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[206], g, 10);
}
DT_TEST(ped_wave13, ped_w13_u207, "_ZN6CPedIK11RotateTorsoEP18AnimBlendFrameDataR15LimbOrientationb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[207], g, 10);
}
DT_TEST(ped_wave13, ped_w13_u208, "_ZN6CPedIK17RotateTorsoForArmERK7CVector") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[208], g, 10);
}
DT_TEST(ped_wave13, ped_w13_z227, "_ZN9CPedStats8ShutdownEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 5);
}
DT_TEST(ped_wave13, ped_w13_r229, "_ZN12CPedTaskPair5FlushEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[229], g, 7);
}
DT_TEST(ped_wave13, ped_w13_t230, "_ZN8CPedType10InitialiseEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[230], g, 9);
}
DT_TEST(ped_wave13, ped_w13_t231, "_ZN8CPedType11LoadPedDataEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[231], g, 9);
}
DT_TEST(ped_wave13, ped_w13_r232, "_ZN8CPedType8ShutdownEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[232], g, 7);
}
DT_TEST(ped_wave13, ped_w13_b244, "_Z10TryClothesPKcS0_S0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[244], g, 13);
}
DT_TEST(ped_wave13, ped_w13_r246, "_ZN13CPedAttractor16BroadcastArrivalEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[246], g, 7);
}
DT_TEST(ped_wave13, ped_w13_q247, "_ZN13CPedAttractor18BroadcastDepartureEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[247], g, 6);
}
DT_TEST(ped_wave13, ped_w13_r251, "_ZN20CPedAttractorManager16BroadcastArrivalEP4CPedP13CPedAttractorR6SArrayIS3_E") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[251], g, 7);
}
DT_TEST(ped_wave13, ped_w13_z256, "_ZN20CPedAttractorManager11RegisterPedEP4CPedP9C2dEffectP7CEntityiR6SArrayIP13CPedAttractorE") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 5);
}
DT_TEST(ped_wave13, ped_w13_q258, "_ZN20CPedShelterAttractor18BroadcastDepartureEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[258], g, 6);
}
DT_TEST(ped_wave13, ped_w13_z259, "_ZN9CPopCycle27PickARandomGroupOfOtherPedsEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[259], g, 5);
}
DT_TEST(ped_wave13, ped_w13_q269, "_ZN12CCivilianPed14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[269], g, 6);
}
DT_TEST(ped_wave13, ped_w13_d271, "_ZN7CCopPed14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[271], g, 15);
}
DT_TEST(ped_wave13, ped_w13_d272, "_ZN13CEmergencyPed14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 15);
}
DT_TEST(ped_wave13, ped_w13_r283, "_ZN9CPedGroup7ProcessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[283], g, 7);
}
DT_TEST(ped_wave13, ped_w13_q285, "_ZNK15CPedGroupPlacer14PlaceChatGroupE8ePedTypeiRK7CVectori") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[285], g, 6);
}
DT_TEST(ped_wave13, ped_w13_q286, "_ZNK15CPedGroupPlacer19PlaceFormationGroupE8ePedTypeiRK7CVectori") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[286], g, 6);
}
DT_TEST(ped_wave13, ped_w13_q287, "_ZNK15CPedGroupPlacer10PlaceGroupE8ePedTypeiRK7CVectori") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[287], g, 6);
}
DT_TEST(ped_wave13, ped_w13_q288, "_ZNK15CPedGroupPlacer16PlaceRandomGroupE8ePedTypeiRK7CVectori") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 6);
}
DT_TEST(ped_wave13, ped_w13_q289, "_ZN10CPedGroups7ProcessEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[289], g, 6);
}
DT_TEST(ped_wave13, ped_w13_b297, "_Z20CloneAtomicToFrameCBP8RwObjectPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 13);
}
DT_TEST(ped_wave13, ped_w13_r298, "_Z20FindAtomicFromNameCBP8RpAtomicPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[298], g, 7);
}
DT_TEST(ped_wave13, ped_w13_z300, "_ZL16InstanceAtomicCBP8RpAtomicPv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[300], g, 5);
}
DT_TEST(ped_wave13, ped_w13_d301, "_Z16PreInstanceClumpP7RpClump") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[301], g, 15);
}
DT_TEST(ped_wave13, ped_w13_z303, "_ZL16RemoveTexturesCBP9RwTexturePv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[303], g, 5);
}
DT_TEST(ped_wave13, ped_w13_q306, "_Z11WriteRasterP8RwRasterPKc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[306], g, 6);
}
DT_TEST(ped_wave13, ped_w13_t307, "_ZN8CClothes17ConstructPedModelEjR15CPedClothesDescPKS0_b") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[307], g, 9);
}
DT_TEST(ped_wave13, ped_w13_t310, "_ZN8CClothes4InitEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[310], g, 9);
}
DT_TEST(ped_wave13, ped_w13_t311, "_ZN8CClothes15LoadClothesFileEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[311], g, 9);
}
DT_TEST(ped_wave13, ped_w13_d312, "_ZN8CClothes21RebuildCutscenePlayerEP10CPlayerPedi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[312], g, 15);
}
DT_TEST(ped_wave13, ped_w13_b313, "_ZN8CClothes13RebuildPlayerEP10CPlayerPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[313], g, 13);
}
DT_TEST(ped_wave13, ped_w13_s314, "_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[314], g, 8);
}
DT_TEST(ped_wave13, ped_w13_z316, "_ZN15CClothesBuilder9AddColourEP6RwRGBA") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[316], g, 5);
}
DT_TEST(ped_wave13, ped_w13_u317, "_ZN15CClothesBuilder13BlendGeometryEP7RpClumpPKcS3_S3_fff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[317], g, 10);
}
DT_TEST(ped_wave13, ped_w13_u318, "_ZN15CClothesBuilder13BlendGeometryEP7RpClumpPKcS3_ff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[318], g, 10);
}
DT_TEST(ped_wave13, ped_w13_z319, "_ZN15CClothesBuilder13BlendTexturesEP9RwTextureS1_S1_fffi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[319], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z320, "_ZN15CClothesBuilder13BlendTexturesEP9RwTextureS1_S1_fffiS1_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[320], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z321, "_ZN15CClothesBuilder13BlendTexturesEP9RwTextureS1_ffi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[321], g, 5);
}
DT_TEST(ped_wave13, ped_w13_u323, "_ZN15CClothesBuilder30ConstructGeometryAndSkinArraysEP16RpHAnimHierarchyPP10RpGeometryPP15RwMatrixWeightsPPjjS4_PP10RpMaterial") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 10);
}
DT_TEST(ped_wave13, ped_w13_q324, "_ZN15CClothesBuilder22ConstructGeometryArrayEPP10RpGeometryPjfff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[324], g, 6);
}
DT_TEST(ped_wave13, ped_w13_d325, "_ZN15CClothesBuilder17ConstructTexturesEP15RwTexDictionaryPjfff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[325], g, 15);
}
DT_TEST(ped_wave13, ped_w13_r326, "_ZN15CClothesBuilder12CopyGeometryEP7RpClumpPKcS3_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[326], g, 7);
}
DT_TEST(ped_wave13, ped_w13_z327, "_ZN15CClothesBuilder11CopyTextureEP9RwTexture") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 5);
}
DT_TEST(ped_wave13, ped_w13_t328, "_ZN15CClothesBuilder18CreateSkinnedClumpEP7RpClumpP15RwTexDictionaryR15CPedClothesDescPKS4_b") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[328], g, 9);
}
DT_TEST(ped_wave13, ped_w13_z329, "_ZN15CClothesBuilder17DestroySkinArraysEP15RwMatrixWeightsPj") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[329], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z330, "_ZN15CClothesBuilder11FillPaletteEP6RwRGBA") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z331, "_ZN15CClothesBuilder17FindNearestColourEP6RwRGBA") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 5);
}
DT_TEST(ped_wave13, ped_w13_q332, "_ZN15CClothesBuilder17GetClothesTextureEjPKc") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[332], g, 6);
}
DT_TEST(ped_wave13, ped_w13_z333, "_ZN15CClothesBuilder18InitPaletteOctTreeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 5);
}
DT_TEST(ped_wave13, ped_w13_t334, "_ZN15CClothesBuilder15LoadCdDirectoryEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 9);
}
DT_TEST(ped_wave13, ped_w13_z335, "_ZN15CClothesBuilder26PlaceTextureOnTopOfTextureEP9RwTextureS1_b") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z337, "_ZN15CClothesBuilder12PutOnClothesEP9RwTextureS1_b") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[337], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z338, "_ZN15CClothesBuilder20ReducePaletteOctTreeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z339, "_ZN15CClothesBuilder17ReducePaletteSizeEP9RwTexturei") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 5);
}
DT_TEST(ped_wave13, ped_w13_u341, "_ZN15CClothesBuilder15RequestGeometryEij") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 10);
}
DT_TEST(ped_wave13, ped_w13_r343, "_ZN15CClothesBuilder14StoreBoneArrayEP7RpClumpi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 7);
}
DT_TEST(ped_wave13, ped_w13_w344, "_ZN19CPedDebugVisualiser15SetRenderStatesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[344], g, 11);
}
DT_TEST(ped_wave13, ped_w13_z346, "_ZNK19CPedDebugVisualiser24VisualiseBoundingVolumesER4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 5);
}
DT_TEST(ped_wave13, ped_w13_z347, "_ZNK19CPedDebugVisualiser25VisualiseHitSidesToPlayerER4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[347], g, 5);
}
