// Differential A/B wave 15: SaveLoad + Scripting remainder.
//
// Ledger arithmetic at HEAD 509dabf (verified 9,510/18,265,
// TERAMATI from ledger/functions-arm64.csv vs every existing
// DT_TEST list in device-test/native/tests/, including the
// in-flight wave14/wave15_core/hud/lib/rw files, read-only):
// subsystem SaveLoad has 159 symbols of which 119 are
// `reversed` with no DT_TEST coverage, and subsystem
// Scripting has 12 of which 4 are uncovered `reversed`.
// 119+4 = 123 is below the 300-symbol wave target, so this
// file merges the nearest coherent groups: the script
// classes the ledger files under other subsystems
// (CTheScripts/CRunningScript/CScriptsForBrains/
// CStreamedScripts/CMissionCleanup in Platform/Input,
// CScripted2dEffects/Pair(s) in World/Streaming,
// CAEScriptAudioEntity + scripted-speech
// CAEPedSpeechAudioEntity in Audio) and the save-named
// remainder (SaveScreen/SaveDone, cloud-save OS wrappers in
// Library/CRT, CCarCtrl/CRoadBlocks script helpers,
// CPad checkpoint-save, CFireManager::StartScriptFire,
// CFileLoader::SaveTexDictionary, CVehicleRecording::
// SaveOrRetrieveDataForThisFrame, CEventHandler::
// ComputeScriptCommandResponse, GetSavedGameDateAndTime,
// GxtCharToAsciiForSaveLoad, SaveCheckpoint,
// SaveGameForPause/IsSaveGameForPause, LoadMissionScript).
// Pool: 311 uncovered `reversed` symbols; 305 are called
// here in 39 cases of <=8 symbols (one crash blocks at most
// 8, wave-4 lesson), ordered by risk: ctors/D1-D2 dtors and
// plain getters first, Save/Load/Construct/Extract and
// script-table mutation next, opcode dispatch
// (ProcessCommands*/ProcessOneCommand), file/cloud save
// entry points and Draw/Render last.
//
// NOT covered here (6 symbols, stay `reversed`): the D0
// deleting destructors SaveSelectScreen, SaveScreen,
// SaveScreen::SaveScreenSelection, CloudWaitScreen,
// CPedTriggerScriptAttractor, CPedScriptedAttractor --
// self is a fixture buffer, not a heap/pool allocation, so
// operator delete(this) would free the fixture (same
// exclusion as waves 11-15). No symbol is listed in a
// DT_TEST header without being called by the case body:
// every entry below is resolved on both sides and invoked
// with identical inputs (4 iterations, small scalars
// 0/1/2, bool alternating, small floats).
//
// Strategy (generic ABI driver, same family as
// test_wave15_hud.cpp): argument kinds from the ledger
// demangled signatures (I small int/enum/CNodeAddress,
// B bool, F float, V CVector by value, s empty string,
// g empty GXT, a zeroed aux object with generic recording
// vtable, y zeroed out-scalar slot); static-vs-member and
// return kind (void / int-or-pointer lane / float /
// CVector for CPathFind::FindNodeCoorsForScript) from the
// reversed source declarations matched by class+name.
// AAPCS64 assigns integer and FP register classes
// independently, so one prototype (integer args first,
// float args last) reproduces every signature here; the
// widest entry needs 10 integer + 9 FP slots, inside the
// 16/12 driver lanes, so no stack-spill ordering arises.
// Self is a zeroed 0x10000 fixture (generic vtable;
// CRunningScript additionally gets Base/PC pointing at an
// empty bytecode buffer, bActive=0 -- opcode 0 only, no
// real mission bytecode is executed by design, though
// ProcessCommands* dispatch on the small command ids
// 0/1/2 is exactly what those entries test). Globals these
// bodies read are reset per side before every call and
// snapshot-compared after it: the CTheScripts tables
// (ScriptsArray, pActive/pIdleScripts, mission locals,
// MissionCleanUp/ScriptsForBrains/ScriptResourceManager/
// StreamedScripts blobs, waiting-brain/used-object/sphere/
// rectangle/sprite/building-swap/invisibility/anim-group/
// connect-lod/multi-script/card/effect-system/searchlight/
// checkpoint/sequence tables; ScriptSpace is zero-seeded
// seed-only, 339000 bytes, not snapshot-compared), the
// CGenericGameStorage state (slot names/dates, checksum,
// work buffer redirected to a per-side 0x8000 aux scratch
// so Save/Load serialise into fixture memory, not a file,
// ms_BlockTagName="BLOCK", file handle/pos/size zero),
// RsGlobal (1920x1080), FrontEndMenuManager, gMobileMenu,
// TheText, TheCamera, AudioEngine, Pads, CTimer,
// CWorld::Players (null ped) + PlayerInFocus. Resolution
// is optional per global (missing = zero snapshot both
// sides, shared copy seeded once per side). Compared:
// return lane (pointer lanes normalised to
// self/aux/global offsets, foreign pointers by non-null
// class only -- documented weakening, same as wave 5/7/15),
// self window (0x400 for members), aux buffer incl. the
// save work-buffer scratch, and the global snapshots;
// float lanes use the framework near-miss tolerance.
//
// Honest scope: empty-state only -- no live mission,
// populated pools, real save file contents, cloud account
// or render queue is exercised; Save/Load bodies run
// against the zeroed tables + fixture work buffer above,
// so most take their empty/not-found/failed paths, and a
// body that dereferences null live state unconditionally
// crashes both sides and is recorded per case for triage.
// The file/cloud entry points in the last cases
// (GenericSave/Load, OpenFile*, C_PcSave slot functions,
// cloud-save wrappers, SaveCheckpoint/SaveGameForPause)
// are called with small slot ids and empty names inside
// the forked case child; they may attempt real file/JNI
// work in the test app sandbox -- that is why they are
// grouped last, and any such side effect is confined to
// the test APK's own storage, never the game cache.
// Globals defined only in the original and not in the
// reset list (e.g. the shared ScriptParams) are shared
// between sides, so a body mutating one can make the
// second side see mutated state -- recorded as a failure
// for triage, not hidden. CTask::CreateTask is called as
// a member per its reversed definition; if the original
// is static, its case records the mismatch for triage.
#include "../framework.h"

#include <cstdlib>
#include <initializer_list>
#include <string>

namespace {

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
uint64_t untag(uint64_t v) { return v & 0x00FFFFFFFFFFFFFFULL; }
bool ptrLike(uint64_t v) {
    v = untag(v);
    // No alignment requirement: GxtCharToAsciiForSaveLoad
    // returns an unaligned static buffer (TERAMATI orig
    // return %8==2 classified as a raw integer vs rev -1).
    return v > 0x100000 && v < 0x800000000000ULL;
}

// Generic object vtable: every virtual returns 0.
long fakeGeneric(void*) { return 0; }
void* g_genericVtable[128];
struct GenericVtableInit {
    GenericVtableInit() {
        for (auto& s : g_genericVtable)
            s = reinterpret_cast<void*>(&fakeGeneric);
    }
} g_genericVtableInit;
// Triage r16: the ctor above is dynamic-init, neutered to
// dt_noop in libdtrev.so, so g_genericVtable stayed all-null
// and any virtual dispatch through self/aux jumped to 0.
// Fill it lazily on first use instead.
void fillGenericVtable() {
    if (g_genericVtable[0]) return;
    for (auto& slot : g_genericVtable)
        slot = reinterpret_cast<void*>(&fakeGeneric);
}
// Triage r16 _v variant: bounded tuples + enriched seeding.
bool g_variant = false;
// Triage r19 save/platform: mode 0 base, 1 _v, 2 _w.
// _w adds only source-observed seeding (pool slot 0
// occupied, sentinel tables, heap work-buffer, fence /
// mission flags zero, player-data wanted/clothes,
// colModel, mission-audio empty slots) plus identical
// stack/heap poison so untouched padding bytes in
// Save structures compare deterministically instead of
// masking them. Base/_v cases are unchanged.
int g_mode = 0;
// Batch37 diag split: -1 = both sides + compares (normal
// case); 0/1 = run only orig/rev side of runEntry, no
// compares, no claim. Localises a crash to one side in a
// single rerun (payload carries no checkpoint).
int g_diagSide = -1;
void poisonStackHeap() {
    volatile unsigned char buf[0x4000];
    std::memset(const_cast<unsigned char*>(buf), 0xA5, sizeof buf);
    for (size_t n : {4u, 0x28u, 0x34u, 0x88u, 0x15Cu, 0x1A4u,
                     0x400u}) {
        void* q = std::malloc(n);
        if (q) { std::memset(q, 0xA5, n); std::free(q); }
    }
}
// One real path region (36: x=4,y=4 for coors 10,20) with
// 8 nodes; layout CPathFind/CPathNode from PathFind.h.
void seedPathFind(unsigned char* pf, unsigned char* aux) {
    unsigned char* nodes = aux + 0x3000;
    unsigned char* adj = aux + 0x3200;
    unsigned char* adjFlags = aux + 0x3240;
    unsigned char* adjDist = aux + 0x3280;
    for (int i = 0; i < 8; ++i) {
        unsigned char* nd = nodes + i * 0x28;
        put<int16_t>(nd, 0x10, static_cast<int16_t>(80 + i * 8));
        put<int16_t>(nd, 0x12, 160);
        put<int16_t>(nd, 0x14, 24);
        put<int16_t>(nd, 0x18, static_cast<int16_t>(i));
        put<uint32_t>(nd, 0x1A, 36u | (uint32_t(i) << 16));
        nd[0x1E] = 8;    // Width
        nd[0x20] = 1;    // NumberAdjNodes
        nd[0x22] = 15;   // Density
        put<uint32_t>(adj, i * 4,
                      36u | (uint32_t((i + 1) % 8) << 16));
        adjFlags[i] = 0;
        put<uint16_t>(adjDist, i * 2, 100);
    }
    put<void*>(pf, 0x1008 + 36 * 8, nodes);
    put<void*>(pf, 0x1488 + 36 * 8, adj);
    put<void*>(pf, 0x16C8 + 36 * 8, adjDist);
    put<void*>(pf, 0x1908 + 36 * 8, adjFlags);
    put<int32_t>(pf, 0x1FC8 + 36 * 4, 8);
    put<int32_t>(pf, 0x20E8 + 36 * 4, 4);
    put<int32_t>(pf, 0x2208 + 36 * 4, 4);
    put<int32_t>(pf, 0x2448 + 36 * 4, 8);
}

struct Side {
    alignas(1024) unsigned char selfBuf[0x10000];
    alignas(1024) unsigned char auxBuf[0x10000];
    unsigned char globSnap[0x40000];
    unsigned char* workBuf = nullptr; // _w heap work-buffer
};

// Reset-and-snapshot globals. seed: 0 zero, 1 RsGlobal
// 1920x1080, 2 float 1, 3 int 1000, 4 ms_BlockTagName
// "BLOCK", 5 work-buffer EndianBuffer -> aux+0x4000,
// 6 work-buffer pointer -> aux+0x4000, 7 int 65000.
// snap=false: seed only (ScriptSpace, _Z11gMobileMenu
// alias copy); seed-only globals are not saved/restored.
struct GlobDef { const char* sym; int size; int seed; bool snap; };
const GlobDef kGlobs[] = {
    {"RsGlobal", 0x20, 1, true},
    {"FrontEndMenuManager", 0x1B60, 0, true},
    {"gMobileMenu", 0xD0, 0, true},
    {"_Z11gMobileMenu", 0xD0, 0, false},
    {"TheText", 0xAB0, 0, true},
    {"TheCamera", 0xDB0, 0, true},
    {"AudioEngine", 0x2F50, 0, true},
    {"Pads", 0x2B0, 0, true},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 4, 3, true},
    {"_ZN6CTimer12ms_fTimeStepE", 4, 2, true},
    // Sizes are the dynsym OBJECT sizes in BOTH DSOs
    // (batch34 crash-massal.md cluster E, re-verified offline
    // readelf 2026-12-19): Players 944 (was 0x400),
    // PlayerInFocus 1 (was 4), ScriptParams 128 (was 0x200).
    // Oversized install/restore/seed memcpy/memset corrupted
    // neighbouring globals.
    {"_ZN6CWorld7PlayersE", 944, 0, true},
    {"_ZN6CWorld13PlayerInFocusE", 1, 0, true},
    // CTheScripts tables (sizes from TheScripts.h).
    {"_ZN11CTheScripts12ScriptsArrayE", 96 * 0x130, 0, true},
    {"_ZN11CTheScripts14pActiveScriptsE", 8, 0, true},
    {"_ZN11CTheScripts12pIdleScriptsE", 8, 0, true},
    {"_ZN11CTheScripts11ScriptSpaceE", 339000, 0, false},
    {"_ZN11CTheScripts31LocalVariablesForCurrentMissionE", 4096, 0, true},
    {"_ZN11CTheScripts14MissionCleanUpE", 604, 0, true},
    {"_ZN11CTheScripts14UpsideDownCarsE", 48, 0, true},
    {"_ZN11CTheScripts9StuckCarsE", 576, 0, true},
    {"_ZN11CTheScripts16ScriptsForBrainsE", 1400, 0, true},
    {"_ZN11CTheScripts21ScriptResourceManagerE", 1800, 0, true},
    {"_ZN11CTheScripts15StreamedScriptsE", 3288, 0, true},
    {"_ZN11CTheScripts29EntitiesWaitingForScriptBrainE", 150 * 16, 0, true},
    {"_ZN11CTheScripts14OnAMissionFlagE", 4, 0, true},
    {"_ZN11CTheScripts15UsedObjectArrayE", 395 * 28, 0, true},
    {"_ZN11CTheScripts19NumberOfUsedObjectsE", 2, 0, true},
    {"_ZN11CTheScripts17ScriptSphereArrayE", 16 * 24, 0, true},
    {"_ZN11CTheScripts15IntroRectanglesE", 128 * 0x3C, 0, true},
    {"_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE", 2, 0, true},
    {"_ZN11CTheScripts13ScriptSpritesE", 1024, 0, true},
    {"_ZN11CTheScripts17BuildingSwapArrayE", 25 * 16, 0, true},
    {"_ZN11CTheScripts24InvisibilitySettingArrayE", 20 * 8, 0, true},
    {"_ZN11CTheScripts24ScriptAttachedAnimGroupsE", 8 * 20, 0, true},
    {"_ZN11CTheScripts24ScriptConnectLodsObjectsE", 10 * 8, 0, true},
    {"_ZN11CTheScripts16MultiScriptArrayE", 200 * 4, 0, true},
    {"_ZN11CTheScripts14MainScriptSizeE", 4, 0, true},
    {"_ZN11CTheScripts24LargestMissionScriptSizeE", 4, 0, true},
    {"_ZN11CTheScripts9CardStackE", 624, 0, true},
    {"_ZN11CTheScripts23ScriptEffectSystemArrayE", 32 * 16, 0, true},
    {"_ZN11CTheScripts22ScriptSearchLightArrayE", 8 * 0x98, 0, true},
    {"_ZN11CTheScripts26NumberOfScriptSearchLightsE", 2, 0, true},
    {"_ZN11CTheScripts21ScriptCheckpointArrayE", 20 * 16, 0, true},
    {"_ZN11CTheScripts25NumberOfScriptCheckpointsE", 2, 0, true},
    {"_ZN11CTheScripts23ScriptSequenceTaskArrayE", 64 * 4, 0, true},
    // CGenericGameStorage state (sizes GenericGameStorage.h).
    {"_ZN19CGenericGameStorage26m_currentSlotVersionNumberE", 4, 0, true},
    {"_ZN19CGenericGameStorage11ms_CheckSumE", 4, 0, true},
    {"_ZN19CGenericGameStorage15ms_LoadFileNameE", 260, 0, true},
    {"_ZN19CGenericGameStorage23ms_LoadFileNameWithPathE", 260, 0, true},
    {"_ZN19CGenericGameStorage16ms_ValidSaveNameE", 260, 0, true},
    {"_ZN19CGenericGameStorage24ms_SaveFileNameJustSavedE", 260, 0, true},
    {"_ZN19CGenericGameStorage15ms_BlockTagNameE", 6, 4, true},
    {"_ZN19CGenericGameStorage8ms_SlotsE", 9 * 4, 0, true},
    {"_ZN19CGenericGameStorage15ms_SlotFileNameE", 9 * 260 * 2, 0, true},
    {"_ZN19CGenericGameStorage15ms_SlotSaveDateE", 9 * 70 * 2, 0, true},
    {"_ZN19CGenericGameStorage14ms_LevelToLoadE", 4, 0, true},
    {"_ZN19CGenericGameStorage13ms_WorkBufferE", 16, 5, true},
    {"_ZN19CGenericGameStorage14_ms_WorkBufferE", 8, 6, true},
    {"_ZN19CGenericGameStorage16ms_WorkBufferPosE", 4, 0, true},
    {"_ZN19CGenericGameStorage17ms_WorkBufferSizeE", 4, 7, true},
    {"_ZN19CGenericGameStorage13ms_FileHandleE", 8, 0, true},
    {"_ZN19CGenericGameStorage10ms_FilePosE", 4, 0, true},
    {"_ZN19CGenericGameStorage11ms_FileSizeE", 4, 0, true},
    {"_ZN19CGenericGameStorage10ms_bFailedE", 1, 0, true},
    {"_ZN19CGenericGameStorage11ms_bLoadingE", 1, 0, true},
    // r19 variant-only (seed >= 100): live-state globals the
    // Save/Load/script bodies dereference (orig populated vs
    // rev null). Seeded/snapshotted only in _v cases so base
    // cases never wipe live pools/ThePaths.
    {"_ZN6CPools25ms_pPtrNodeSingleLinkPoolE", 8, 100, true},
    {"_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE", 8, 101, true},
    {"_ZN6CPools21ms_pEntryInfoNodePoolE", 8, 102, true},
    {"_ZN6CPools11ms_pPedPoolE", 8, 103, true},
    {"_ZN6CPools15ms_pVehiclePoolE", 8, 104, true},
    {"_ZN6CPools16ms_pBuildingPoolE", 8, 105, true},
    {"_ZN6CPools14ms_pObjectPoolE", 8, 106, true},
    {"_ZN6CPools13ms_pDummyPoolE", 8, 107, true},
    {"_ZN6CPools16ms_pColModelPoolE", 8, 108, true},
    {"_ZN6CPools12ms_pTaskPoolE", 8, 109, true},
    {"_ZN6CPools13ms_pEventPoolE", 8, 110, true},
    {"_ZN6CPools18ms_pPointRoutePoolE", 8, 111, true},
    {"_ZN6CPools19ms_pPatrolRoutePoolE", 8, 112, true},
    {"_ZN6CPools17ms_pNodeRoutePoolE", 8, 113, true},
    {"_ZN6CPools21ms_pTaskAllocatorPoolE", 8, 114, true},
    {"_ZN6CPools23ms_pPedIntelligencePoolE", 8, 115, true},
    {"_ZN17CEntryExitManager17mp_poolEntryExitsE", 8, 116, true},
    {"_ZN9CIplStore8ms_pPoolE", 8, 117, true},
    {"_Z8ThePaths", 0x4CA8, 118, true},
    {"_Z12ScriptParams", 128, 118, true},
    {"_ZN11CReferences10pEmptyListE", 8, 119, true},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 8, 120, true},
    // _w only (seed >= 200): fence/mission flags and the
    // manager statics Save/Load dereference. Seeded and
    // snapshot-compared only in mode 2.
    {"UseDataFence", 1, 200, true},
    {"currentSaveFenceCount", 4, 200, true},
    {"DataFence", 2, 200, true},
    {"IsMissionSave", 1, 200, true},
    {"IsMissionLoad", 1, 200, true},
    {"DoingCheckpointLoad", 1, 200, true},
    {"SaveGameStateType", 4, 200, true},
    // Batch39: seed 205 = RO di orig. DbgFlag orig ada di
    // segmen R E libGTASA.so (0x7414f0, .rodata, nilai 0;
    // TERAMATI readelf+byte file), rev RW. memset seed /
    // memcpy restore ke orig = SIGSEGV: akar _w crash
    // 59/59 + diag_w_install/onscreen crash rerun
    // 2026-12-21 (diag install crash tanpa panggil badan).
    // Seed/restore orig dilewati, rev di-nol-kan (= nilai
    // RO orig), snapshot-compare tetap jalan.
    {"_ZN11CTheScripts7DbgFlagE", 1, 205, true},
    {"_ZN19CDecisionMakerTypes11m_bIsActiveE", 20, 200, true},
    {"_ZN19CDecisionMakerTypes20ScriptReferenceIndexE", 40, 200, true},
    {"_ZN19CDecisionMakerTypes7m_typesE", 20, 200, true},
    {"_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE", 8, 201, true},
    {"_ZN8CPedType13ms_apPedTypesE", 8, 202, true},
    {"_ZN17CStuntJumpManager17mp_poolStuntJumpsE", 8, 203, true},
    {"_ZN17CStuntJumpManager9mp_ActiveE", 8, 200, true},
    {"_ZN17CStuntJumpManager9m_bActiveE", 1, 200, true},
    {"_ZN17CStuntJumpManager12m_bHitRewardE", 1, 200, true},
    {"_ZN17CStuntJumpManager8m_iTimerE", 4, 200, true},
    {"_ZN17CStuntJumpManager11m_jumpStateE", 4, 200, true},
    {"_ZN17CStuntJumpManager11m_iNumJumpsE", 4, 200, true},
    {"_ZN17CStuntJumpManager15m_iNumCompletedE", 4, 200, true},
    {"_ZN17CEntryExitManager17ms_entryExitStackE", 32, 200, true},
    {"_ZN17CEntryExitManager21ms_entryExitStackPosnE", 4, 200, true},
    {"_ZN14CTaskSequences12ms_bIsOpenedE", 64, 200, true},
    {"_ZN14CTaskSequences15ms_taskSequenceE", 64 * 0x70, 200, true},
    {"_ZN14CTaskSequences18ms_iActiveSequenceE", 4, 204, true},
    {"_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE", 5120, 200, true},
    // Batch38 §4a / batch39: state direktori CFileMgr
    // disamakan kedua sisi (PopulateSlotInfo fail @95424:
    // orig tak mencapai CheckDataNotCorrupt, rev mencapai;
    // ukuran TERAMATI dynsym kedua DSO 128/128/4).
    // Ditaruh di akhir agar offset globSnap entri lama
    // tidak bergeser.
    {"_ZN8CFileMgr10ms_dirNameE", 128, 0, true},
    {"_ZN8CFileMgr14ms_rootDirNameE", 128, 0, true},
    {"_ZN8CFileMgr12fileDataAreaE", 4, 0, true},
};

struct Guards {
    Side o, r;
    struct GlobSlot { unsigned char* po = nullptr;
                      unsigned char* pr = nullptr; int off = 0; };
    GlobSlot globs[sizeof kGlobs / sizeof kGlobs[0]];
    int globBytes = 0;
    unsigned char globSavedO[0x40000];
    unsigned char globSavedR[0x40000];
    alignas(16) unsigned char decisionBuf[2][0xF200];
    // Seed gating (batch34 crash-massal.md cluster E): seed
    // >=100 globals are variant-only, seed >=200 are _w-only.
    // install/restore must honour the same gating as
    // seedGlobals/snapshotGlobals -- base mode must not touch
    // ThePaths/ScriptParams/pools at all (they only became
    // resolvable with the loader plain-name fallback, and
    // copying them in/out every base case corrupted
    // neighbours). Requires g_mode/g_variant set before
    // installGlobals (runCase does).
    static bool globActive(int seed) {
        if (seed >= 200) return g_mode >= 2;
        if (seed >= 100) return g_variant;
        return true;
    }
    void installGlobals(dt::Ctx& c) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            GlobSlot& g = globs[i];
            g.po = c.orig<unsigned char*>(kGlobs[i].sym);
            g.pr = c.rev<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = g.pr;
            if (!g.pr) g.pr = g.po;
            if (!kGlobs[i].snap) continue;
            // Offset assigned for every snap global regardless
            // of gating, so snapshotGlobals offsets stay stable.
            g.off = globBytes;
            globBytes += (kGlobs[i].size + 7) & ~7;
            if (!globActive(kGlobs[i].seed)) continue;
            if (g.po) std::memcpy(globSavedO + g.off, g.po, kGlobs[i].size);
            if (g.pr) std::memcpy(globSavedR + g.off, g.pr, kGlobs[i].size);
            if (kGlobs[i].seed == 120) {
                // Batch38 §2b: simpan per sisi; dulu hanya
                // orig, array rev tertinggal menunjuk aux
                // sesudah case variant.
                for (int side = 0; side < 2; ++side) {
                    unsigned char* gp = side ? g.pr : g.po;
                    if (!gp) continue;
                    void** arr = reinterpret_cast<void**>(gp);
                    for (int j = 0; j < 16; ++j)
                        savedModelPtrs[side][j] = arr[j];
                    savedModelPtrs[side][16] = arr[400];
                }
            }
        }
    }
    void* savedModelPtrs[2][17] = {};
    void restoreGlobals() {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (kGlobs[i].seed == 120 && globActive(120)) {
                for (int side = 0; side < 2; ++side) {
                    unsigned char* gp =
                        side ? globs[i].pr : globs[i].po;
                    if (!gp) continue;
                    if (side && gp == globs[i].po) continue;
                    void** arr = reinterpret_cast<void**>(gp);
                    for (int j = 0; j < 16; ++j)
                        arr[j] = savedModelPtrs[side][j];
                    arr[400] = savedModelPtrs[side][16];
                }
            }
        }
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (!kGlobs[i].snap) continue;
            if (!globActive(kGlobs[i].seed)) continue;
            // Seed 205: orig RO (DbgFlag), restore tulis =
            // SIGSEGV yang sama dengan seed; lewati sisi orig.
            if (globs[i].po && kGlobs[i].seed != 205)
                std::memcpy(globs[i].po, globSavedO + globs[i].off,
                            kGlobs[i].size);
            if (globs[i].pr && globs[i].pr != globs[i].po)
                std::memcpy(globs[i].pr, globSavedR + globs[i].off,
                            kGlobs[i].size);
        }
    }
    void seedGlobals(bool origSide) {
        Side& s = origSide ? o : r;
        if (g_variant) {
            // Empty pools in aux: objects +0x8000, flags
            // +0x8800 (0x80=free), shared zero storage +0x9000,
            // reference nodes +0x8A00, fake model info +0x8C00.
            for (int i = 0; i < 18; ++i) {
                unsigned char* pool = s.auxBuf + 0x8000 + i * 0x20;
                std::memset(pool, 0, 0x20);
                put<void*>(pool, 0x00, s.auxBuf + 0x9000);
                put<void*>(pool, 0x08, s.auxBuf + 0x8800 + i * 0x10);
                put<int32_t>(pool, 0x10, 2); // m_nSize
                put<int32_t>(pool, 0x14, 0); // m_nFreeIndex
                std::memset(s.auxBuf + 0x8800 + i * 0x10, 0x80, 0x10);
            }
            for (int i = 0; i < 32; ++i) {
                put<void*>(s.auxBuf, 0x8A00 + i * 0x10,
                           i < 31 ? (void*)(s.auxBuf + 0x8A00 +
                                            (i + 1) * 0x10)
                                  : nullptr);
                put<void*>(s.auxBuf, 0x8A00 + i * 0x10 + 8, nullptr);
            }
            unsigned char* mi = s.auxBuf + 0x8C00;
            put<void*>(mi, 0, static_cast<void*>(g_genericVtable));
            put<int32_t>(mi, 0x54, 5);
            put<uint16_t>(mi, 0x6C, 1);
            put<int16_t>(mi, 0x72, 3);
            if (g_mode >= 2) {
                // Handle 0 must resolve: ped/vehicle/object
                // pool slot 0 occupied, generation 0 (pool
                // order 100..117: ped=3, vehicle=4, object=6).
                // Object storage is the aux entity itself so
                // ObjectHandle(aux) == 0, not a negative index.
                for (int poolIdx : {3, 4, 6})
                    s.auxBuf[0x8800 + poolIdx * 0x10] = 0;
                put<void*>(s.auxBuf + 0x8000 + 6 * 0x20, 0,
                           s.auxBuf + 0xA00);
                // Pool entity image at +0x9000 (ped/vehicle
                // storage): matrix/model/type/ped-type/health.
                unsigned char* pe = s.auxBuf + 0x9000;
                put<void*>(pe, 0, static_cast<void*>(g_genericVtable));
                put<float>(pe, 0x08, 10.0f);
                put<float>(pe, 0x0C, 20.0f);
                put<float>(pe, 0x10, 30.0f);
                put<void*>(pe, 0x18, s.auxBuf + 0xB00);
                put<int16_t>(pe, 0x32, 400);
                pe[0x5A] = 2;
                pe[0x5EF] = 0xFF; // no special col model
                put<void*>(pe, 0x538, s.auxBuf + 0xC00);
                put<void*>(pe, 0x540, s.auxBuf + 0xD00);
                put<float>(pe, 0x6AC, 100.0f);
                put<int32_t>(pe, 0x720, 2); // ped type: not player
                // Aux entity: not a player ped; player-data
                // wanted/clothes buffers.
                unsigned char* e = s.auxBuf + 0xA00;
                e[0x5EF] = 0xFF;
                put<int32_t>(e, 0x720, 2);
                put<void*>(s.auxBuf + 0xD00, 0, s.auxBuf + 0xF00);
                put<void*>(s.auxBuf + 0xD00, 8, s.auxBuf + 0xF80);
                // Fake model info colModel + one sphere.
                unsigned char* cm = s.auxBuf + 0x8E00;
                put<float>(cm, 0x24, 1.0f);
                put<void*>(cm, 0x30, s.auxBuf + 0x8E40);
                put<int16_t>(s.auxBuf + 0x8E40, 0, 1);
                put<void*>(s.auxBuf + 0x8E40, 8, s.auxBuf + 0x8E60);
                put<float>(s.auxBuf + 0x8E60, 0, 10.0f);
                put<float>(s.auxBuf + 0x8E60, 4, 20.0f);
                put<float>(s.auxBuf + 0x8E60, 8, 30.0f);
                put<float>(s.auxBuf + 0x8E60, 0xC, 1.0f);
                put<void*>(mi, 0x30, cm);
            }
        }
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (!p) continue;
            if (kGlobs[i].seed >= 200) {
                if (g_mode < 2) continue;
                // Seed 205: orig RO (DbgFlag), jangan tulis;
                // rev di-nol-kan menyamai nilai RO orig (0).
                if (!(kGlobs[i].seed == 205 && origSide))
                    std::memset(p, 0, kGlobs[i].size);
                if (kGlobs[i].seed == 201) {
                    unsigned char* db = decisionBuf[origSide ? 0 : 1];
                    std::memset(db, 0, 0xF200);
                    put<void*>(p, 0, db);
                } else if (kGlobs[i].seed == 202) {
                    put<void*>(p, 0, s.auxBuf + 0x2000);
                } else if (kGlobs[i].seed == 203) {
                    unsigned char* pool = s.auxBuf + 0x2400;
                    std::memset(s.auxBuf + 0x2900, 0x80, 256);
                    put<void*>(pool, 0, s.auxBuf + 0x2800);
                    put<void*>(pool, 8, s.auxBuf + 0x2900);
                    put<int32_t>(pool, 0x10, 256);
                    put<void*>(p, 0, pool);
                } else if (kGlobs[i].seed == 204) {
                    put<int32_t>(p, 0, -1);
                }
                continue;
            }
            if (kGlobs[i].seed >= 100) {
                if (!g_variant) continue;
                if (kGlobs[i].seed <= 117) {
                    put<void*>(p, 0,
                               s.auxBuf + 0x8000 +
                                   (kGlobs[i].seed - 100) * 0x20);
                } else if (kGlobs[i].seed == 118) {
                    std::memset(p, 0, kGlobs[i].size);
                } else if (kGlobs[i].seed == 119) {
                    put<void*>(p, 0, s.auxBuf + 0x8A00);
                } else if (kGlobs[i].seed == 120) {
                    void** arr = reinterpret_cast<void**>(p);
                    for (int j = 0; j < 16; ++j)
                        arr[j] = s.auxBuf + 0x8C00;
                    arr[400] = s.auxBuf + 0x8C00;
                }
                continue;
            }
            std::memset(p, 0, kGlobs[i].size);
            switch (kGlobs[i].seed) {
            case 1:
                put<int32_t>(p, 8, 1920);
                put<int32_t>(p, 12, 1080);
                break;
            case 2: put<float>(p, 0, 1.0f); break;
            case 3: put<int32_t>(p, 0, 1000); break;
            case 4: std::memcpy(p, "BLOCK", 6); break;
            case 5:
                // Heap work-buffer (0x20000) in every mode
                // (batch37, see resetSide): Save bodies do not
                // overflow aux scratch and CloseFile's
                // delete[] frees a heap pointer, not fixture.
                put<void*>(p, 0, (void*)s.workBuf);
                put<uint64_t>(p, 8, 0x20000);
                break;
            case 6:
                put<void*>(p, 0, (void*)s.workBuf);
                break;
            case 7:
                put<int32_t>(p, 0, g_mode >= 2 ? 0x20000 : 65000);
                break;
            default: break;
            }
        }
        if (g_mode >= 2) {
            // Sentinel tables (source-observed empty markers):
            // connect-LOD handleA=-1, anim-group model=-1,
            // waiting-brain index=-1, brain index=-1,
            // streamed-script memory -> empty bytecode,
            // idle list -> ScriptsArray[0], ThePaths region.
            unsigned char* scriptsArray = nullptr;
            unsigned char* idle = nullptr;
            for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0];
                 ++i) {
                unsigned char* p = origSide ? globs[i].po : globs[i].pr;
                if (!p) continue;
                const char* sym = kGlobs[i].sym;
                if (std::strcmp(sym, "_ZN11CTheScripts24ScriptConnectLodsObjectsE") == 0) {
                    for (int j = 0; j < 10; ++j)
                        put<int32_t>(p, j * 8, -1);
                } else if (std::strcmp(sym, "_ZN11CTheScripts24ScriptAttachedAnimGroupsE") == 0) {
                    for (int j = 0; j < 8; ++j)
                        put<int32_t>(p, j * 20, -1);
                } else if (std::strcmp(sym, "_ZN11CTheScripts29EntitiesWaitingForScriptBrainE") == 0) {
                    for (int j = 0; j < 150; ++j)
                        put<int16_t>(p, j * 16 + 8, -1);
                } else if (std::strcmp(sym, "_ZN11CTheScripts16ScriptsForBrainsE") == 0) {
                    for (int j = 0; j < 70; ++j)
                        put<int16_t>(p, j * 0x14, -1);
                } else if (std::strcmp(sym, "_ZN11CTheScripts15StreamedScriptsE") == 0) {
                    for (int j = 0; j < 82; ++j) {
                        put<void*>(p, j * 0x28, s.auxBuf + 0x600);
                        put<int16_t>(p, j * 0x28 + 0xA,
                                   static_cast<int16_t>(j));
                    }
                } else if (std::strcmp(sym, "_ZN11CTheScripts12ScriptsArrayE") == 0) {
                    scriptsArray = p;
                } else if (std::strcmp(sym, "_ZN11CTheScripts12pIdleScriptsE") == 0) {
                    idle = p;
                } else if (std::strcmp(sym, "_Z8ThePaths") == 0) {
                    seedPathFind(p, s.auxBuf);
                }
            }
            if (idle && scriptsArray)
                put<void*>(idle, 0, scriptsArray);
        }
    }
    void snapshotGlobals(bool origSide) {
        Side& s = origSide ? o : r;
        std::memset(s.globSnap, 0, sizeof s.globSnap);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (!kGlobs[i].snap) continue;
            if (!globActive(kGlobs[i].seed)) continue;
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (p && kGlobs[i].seed != 120)
                std::memcpy(s.globSnap + globs[i].off, p, kGlobs[i].size);
        }
    }
    // True while the body's _ms_WorkBuffer still points at
    // the fixture heap buffer; DeleteWorkBuffer nulls it
    // after delete[], and comparing freed bytes would be
    // UAF/allocator-metadata noise, not oracle.
    bool workBufferAlive(bool origSide) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0];
             ++i) {
            if (std::strcmp(kGlobs[i].sym,
                            "_ZN19CGenericGameStorage14_ms_WorkBufferE") != 0)
                continue;
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (!p) return false;
            void* v = nullptr;
            std::memcpy(&v, p, sizeof v);
            return v != nullptr;
        }
        return false;
    }
    void resetSide(bool origSide, int iter) {
        Side& s = origSide ? o : r;
        std::memset(s.selfBuf, 0, sizeof s.selfBuf);
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        // Aux layout: +0x000 generic entity/object (recording
        // vtable), +0x400 CVector slot, +0x440 CVector2D slot,
        // +0x480 CRect, +0x500 out-scalar slots, +0x600 empty
        // string / empty bytecode, +0x700 char const** array
        // -> empty strings, +0x800 empty GXT, +0x900 sprite
        // (null texture), +0xA00 generic object, +0x1000..
        // per-argument slots, +0x4000 save work-buffer scratch.
        put<void*>(s.auxBuf, 0, static_cast<void*>(g_genericVtable));
        put<float>(s.auxBuf, 0x400, 10.0f + iter);
        put<float>(s.auxBuf, 0x404, 20.0f);
        put<float>(s.auxBuf, 0x408, 3.0f);
        put<float>(s.auxBuf, 0x440, 100.0f + iter);
        put<float>(s.auxBuf, 0x444, 200.0f);
        put<float>(s.auxBuf, 0x484, 100.0f);
        put<float>(s.auxBuf, 0x488, 100.0f);
        for (int j = 0; j < 8; ++j)
            put<void*>(s.auxBuf, 0x700 + j * 8, s.auxBuf + 0x600);
        put<void*>(s.auxBuf + 0xA00, 0,
                   static_cast<void*>(g_genericVtable));
        if (g_variant) {
            // Entity-like aux object: matrix, model, type,
            // intelligence/player-data/handling heads.
            unsigned char* e = s.auxBuf + 0xA00;
            put<float>(e, 0x08, 10.0f);
            put<float>(e, 0x0C, 20.0f);
            put<float>(e, 0x10, 30.0f);
            unsigned char* m = s.auxBuf + 0xB00;
            put<float>(m, 0x00, 1.0f);
            put<float>(m, 0x14, 1.0f);
            put<float>(m, 0x28, 1.0f);
            put<float>(m, 0x30, 10.0f);
            put<float>(m, 0x34, 20.0f);
            put<float>(m, 0x38, 30.0f);
            put<void*>(e, 0x18, m);
            put<int16_t>(e, 0x32, 400);
            e[0x5A] = 2;
            put<float>(e, 0x68, 1.0f);
            put<float>(e, 0xB0, 1000.0f);
            put<void*>(e, 0x538, s.auxBuf + 0xC00);
            put<void*>(e, 0x540, s.auxBuf + 0xD00);
            put<float>(e, 0x6AC, 100.0f);
            put<void*>(s.auxBuf, 0x18, m);
            put<int16_t>(s.auxBuf, 0x32, 400);
            s.auxBuf[0x5A] = 2;
        }
        // Fresh heap work-buffer per side/iter in EVERY mode
        // (batch37): base/_v used to seed _ms_WorkBuffer =
        // aux+0x4000, and CloseFile/DeleteWorkBuffer delete[]s
        // it -- free of a non-heap fixture pointer, abort
        // signal 6 in base+_v (TERAMATI rerun batch34: 4
        // simbol storage/streamed; rev DeleteWorkBuffer
        // GenericGameStorage.cpp:229-235). Intentionally
        // leaked when the body does not free it (forked
        // child); oracle unchanged -- workBuf bytes are
        // compared in runEntry instead of via aux scratch.
        s.workBuf = static_cast<unsigned char*>(
            std::malloc(0x20000));
        std::memset(s.workBuf, 0, 0x20000);
        seedGlobals(origSide);
        if (g_variant) {
            // Fake player ped in both Players slots (null ped
            // dereferenced by script/save bodies) and audio
            // sub-entity vtable heads in AudioEngine.
            for (size_t i = 0;
                 i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
                unsigned char* gp =
                    origSide ? globs[i].po : globs[i].pr;
                if (!gp) continue;
                if (std::strcmp(kGlobs[i].sym,
                                "_ZN6CWorld7PlayersE") == 0) {
                    put<void*>(gp, 0, s.auxBuf + 0xA00);
                    put<void*>(gp, 0x1D8, s.auxBuf + 0xA00);
                    gp[0x18B] = 100;
                    gp[0x1D8 + 0x18B] = 100;
                } else if (std::strcmp(kGlobs[i].sym,
                                       "AudioEngine") == 0) {
                    for (uint32_t off : {0xB8u, 0x300u, 0x5A8u,
                                         0x2D50u, 0x2EB0u}) {
                        put<void*>(gp, off,
                                   static_cast<void*>(
                                       g_genericVtable));
                        put<void*>(gp, off + 8,
                                   s.auxBuf + 0xA00);
                    }
                    put<void*>(gp, 0x2D48, s.auxBuf + 0xA00);
                }
            }
        }
    }
};

// Classify a pointer lane for comparison: offsets inside the
// side buffers / known globals compare equal across sides.
long ptrClass(Guards& g, bool origSide, const void* p) {
    if (!p) return 0;
    const uint64_t v = untag(reinterpret_cast<uint64_t>(p));
    Side& s = origSide ? g.o : g.r;
    const uint64_t self = reinterpret_cast<uint64_t>(s.selfBuf);
    if (v >= self && v < self + sizeof s.selfBuf)
        return 0x100000 + static_cast<long>(v - self);
    const uint64_t aux = reinterpret_cast<uint64_t>(s.auxBuf);
    if (v >= aux && v < aux + sizeof s.auxBuf)
        return 0x200000 + static_cast<long>(v - aux);
    if (s.workBuf) {
        const uint64_t wb = reinterpret_cast<uint64_t>(s.workBuf);
        if (v >= wb && v < wb + 0x20000)
            return 0x500000 + static_cast<long>(v - wb);
    }
    for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
        unsigned char* gp = origSide ? g.globs[i].po : g.globs[i].pr;
        if (!gp) continue;
        const uint64_t base = reinterpret_cast<uint64_t>(gp);
        if (v >= base && v < base + static_cast<uint64_t>(kGlobs[i].size))
            return 0x300000 + static_cast<long>(i * 0x20000 + (v - base));
    }
    if (v == reinterpret_cast<uint64_t>(g_genericVtable))
        return 0x400000;
    return ptrLike(v) ? -1 : static_cast<long>(v);
}

void expectNorm(dt::Ctx& c, Guards& g, const unsigned char* a,
                const unsigned char* b, size_t n, const char* what) {
    static unsigned char x[0x40000], y[0x40000];
    if (n > sizeof x) { c.check(false, "expectNorm too big"); return; }
    std::memcpy(x, a, n);
    std::memcpy(y, b, n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t va, vb;
        std::memcpy(&va, x + off, 8);
        std::memcpy(&vb, y + off, 8);
        const long ca = ptrClass(g, true,
                                 reinterpret_cast<const void*>(va));
        const long cb = ptrClass(g, false,
                                 reinterpret_cast<const void*>(vb));
        if (ca != 0 && ca == cb) {
            std::memset(x + off, 0, 8);
            std::memset(y + off, 0, 8);
        }
    }
    c.expectMem(x, y, n, what);
}

// flags: 1 = static (no self), 16 = void return (return
// register not compared), 32 = int8 return (byte only),
// bits 2-3 = return kind (0 int/ptr
// lane, 1 float, 2 CVector). win = self compare window
// (0 for statics). preset: 1 = CRunningScript (Base/PC ->
// empty bytecode). kinds: one char per explicit argument --
// s empty string, g empty GXT, a generic aux object,
// y out-scalar slot, I small int/enum, B bool, F float,
// V CVector by value.
struct Entry { const char* sym; const char* kinds;
               int flags; int win; int preset; };
struct Vec3 { float x, y, z; };
using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnV = Vec3 (*)(void*, void*, void*, void*, void*, void*,
                     void*, void*, void*, void*, void*, void*,
                     void*, void*, void*, void*,
                     float, float, float, float, float, float,
                     float, float, float, float, float, float);

void runEntry(dt::Ctx& c, const Entry& e, Guards& g,
              int mode = 0) {
    g_mode = mode;
    g_variant = mode >= 1;
    const bool variant = g_variant;
    fillGenericVtable();
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    static const int kSmall[4] = {0, 1, 2, 1};
    for (int iter = 0; iter < 4; ++iter) {
        void* retO = nullptr;
        void* retR = nullptr;
        float fretO = 0, fretR = 0;
        Vec3 vretO{}, vretR{};
        for (int side = 0; side < 2; ++side) {
            if (g_diagSide >= 0 && side != g_diagSide) continue;
            const bool origSide = side == 0;
            Side& s = origSide ? g.o : g.r;
            g.resetSide(origSide, iter);
            put<void*>(s.selfBuf, 0,
                       static_cast<void*>(g_genericVtable));
            if (variant) {
                put<void*>(s.selfBuf, 0x18, s.auxBuf + 0xB00);
                put<int16_t>(s.selfBuf, 0x32, 400);
                s.selfBuf[0x5A] = 2;
                put<float>(s.selfBuf, 0x08, 10.0f);
                put<float>(s.selfBuf, 0x0C, 20.0f);
                put<float>(s.selfBuf, 0x10, 30.0f);
            }
            if (g_mode >= 2) {
                auto has = [&](const char* sub) {
                    return std::strstr(e.sym, sub) != nullptr;
                };
                if (has("CPedIntelligence") || has("CEventHandler") ||
                    has("CStreamedScripts") ||
                    has("CScriptsForBrains") ||
                    has("CAEScriptAudioEntity") ||
                    has("CFireManager") || has("COnscreenTimer") ||
                    has("CPathFind") ||
                    has("CDecisionMakerTypes") ||
                    has("CPlayerPedDataSaveStructure") ||
                    has("CPedSaveStructure") ||
                    has("CVehicleSaveStructure")) {
                    // Non-entity self: entity-head vtable/floats
                    // pollute field 0 (task slots, streamed
                    // memory pointer, brain array, ...).
                    std::memset(s.selfBuf, 0, 0x1000);
                    if (has("CAEScriptAudioEntity")) {
                        for (int j = 0; j < 4; ++j) {
                            put<int32_t>(s.selfBuf,
                                         0xA8 + j * 0x30 + 0x24, -1);
                            put<int32_t>(s.selfBuf,
                                         0xA8 + j * 0x30 + 0x28, -1);
                        }
                    } else if (has("CFireManager")) {
                        // All fires script+first-generation:
                        // GetNextFreeFire(steal) returns null.
                        for (int j = 0; j < 60; ++j)
                            s.selfBuf[j * 0x38] = 0x13;
                    } else if (has("CEventHandler")) {
                        put<void*>(s.selfBuf, 0, s.auxBuf + 0xA00);
                    } else if (has("CScriptsForBrains")) {
                        for (int j = 0; j < 70; ++j)
                            put<int16_t>(s.selfBuf, j * 0x14, -1);
                    } else if (has("FindNodeCoorsForScript")) {
                        seedPathFind(s.selfBuf, s.auxBuf);
                    }
                } else {
                    put<void*>(s.selfBuf, 0x538, s.auxBuf + 0xC00);
                    put<void*>(s.selfBuf, 0x540, s.auxBuf + 0xD00);
                    s.selfBuf[0x5EF] = 0xFF;
                }
                if (has("CPlayerPedDataSaveStructure")) {
                    // Arg is CPlayerPedData*: wanted/clothes.
                    put<void*>(s.auxBuf + 0xA00, 0, s.auxBuf + 0xF00);
                    put<void*>(s.auxBuf + 0xA00, 8, s.auxBuf + 0xF80);
                }
                if (has("CEntryExitManager4Load")) {
                    // Input stream: stackPosn=0, next=0xFFFF.
                    put<uint16_t>(s.workBuf, 4, 0xFFFF);
                }
                if (has("CPools4Save") ||
                    has("CPools14SaveObjectPool")) {
                    // Empty-pool domain: slot 0 free again so
                    // Save does not serialise the fake entity.
                    for (int poolIdx : {3, 4, 6})
                        s.auxBuf[0x8800 + poolIdx * 0x10] = 0x80;
                }
                if (has("SetCoordsOfScriptCar")) {
                    // Vehicle arg must be pool slot 0.
                    put<void*>(s.auxBuf + 0x8000 + 4 * 0x20, 0,
                               s.auxBuf + 0xA00);
                    // Batch41: type 5 at +0x734 takes the
                    // ClearSpace-only branch; type 0 (zeroed
                    // aux) ran CAutomobile::PlaceOnRoadProperly
                    // + JoinCarWithRoad on the fake vehicle
                    // (crash _w batch39). Bounded domain.
                    put<int32_t>(s.auxBuf + 0xA00, 0x734, 5);
                }
                if (has("StartNewStreamedScriptBrain") ||
                    has("StartOrRequestNewStreamedScriptBrain")) {
                    // Batch41: sentinel int16 -1 at +0 is
                    // StreamedScriptIndex (empty slot,
                    // ScriptsForBrains.h:39), and
                    // StartNewStreamedScriptBrain passes it
                    // unchecked to StartNewStreamedScript(-1)
                    // -> ScriptStructures[-1] (crash _w
                    // batch39, INFERENSI dari rev source).
                    // Seed slot 0..69 as streamed index 0,
                    // type 2 (PED_GENERATOR_STREAMED: starts
                    // the script, no entity handling).
                    for (int j = 0; j < 70; ++j) {
                        put<int16_t>(s.selfBuf, j * 0x14, 0);
                        s.selfBuf[j * 0x14 + 2] = 2;
                    }
                }
                if (has("ScriptTaskPickUpObject") ||
                    has("PlayAnimScriptCommand") ||
                    has("GivePedScriptedTask")) {
                    // Batch41: sequence-building domain.
                    // ms_iActiveSequence seeded -1 (seed 204)
                    // makes GivePedScriptedTask(-1) index
                    // ms_taskSequence[-1]; seed 0 here only.
                    for (size_t i = 0;
                         i < sizeof kGlobs / sizeof kGlobs[0];
                         ++i) {
                        if (std::strcmp(
                                kGlobs[i].sym,
                                "_ZN14CTaskSequences18ms_iActiveSequenceE") != 0)
                            continue;
                        unsigned char* gp =
                            origSide ? g.globs[i].po : g.globs[i].pr;
                        if (gp) put<int32_t>(gp, 0, 0);
                    }
                    // Bytecode at aux+0x600 (preset PC):
                    // type-4 int8 operands + type-14 "NULL"
                    // text labels, so anim/group resolve to
                    // the null-anim path instead of an empty
                    // name lookup, and pedHandle=-1 selects
                    // the sequence path (crash/signal 6 _w
                    // batch39 on the ped path with fake
                    // ped/task; INFERENSI rev source).
                    unsigned char* bc = s.auxBuf + 0x600;
                    if (has("ScriptTaskPickUpObject")) {
                        // Collect(7): -1,0,0,0,0,0,0; labels;
                        // Collect(1): 0.
                        int o = 0;
                        for (int j = 0; j < 7; ++j) {
                            bc[o++] = 4;
                            bc[o++] = j == 0 ? 0xFF : 0;
                        }
                        for (int j = 0; j < 2; ++j) {
                            bc[o++] = 14; bc[o++] = 4;
                            std::memcpy(bc + o, "NULL", 4);
                            o += 4;
                        }
                        bc[o++] = 4; bc[o++] = 0;
                    } else if (has("PlayAnimScriptCommand")) {
                        // Collect(1): -1; labels; command
                        // 0x605 (xa override below) then
                        // Collect(6): all zero.
                        int o = 0;
                        bc[o++] = 4; bc[o++] = 0xFF;
                        for (int j = 0; j < 2; ++j) {
                            bc[o++] = 14; bc[o++] = 4;
                            std::memcpy(bc + o, "NULL", 4);
                            o += 4;
                        }
                        for (int j = 0; j < 6; ++j) {
                            bc[o++] = 4; bc[o++] = 0;
                        }
                    }
                }
            }
            if (e.preset == 1) {
                // CRunningScript: Base +0x18, PC +0x20 ->
                // empty bytecode; bActive +0x114 stays 0.
                put<void*>(s.selfBuf, 0x18, s.auxBuf + 0x600);
                put<void*>(s.selfBuf, 0x20, s.auxBuf + 0x600);
            }
            void* xa[16] = {};
            float sa[12] = {};
            int xi = 0, si = 0;
            if (!(e.flags & 1)) xa[xi++] = s.selfBuf;
            for (int j = 0; e.kinds[j]; ++j) {
                const char k = e.kinds[j];
                switch (k) {
                case 's': xa[xi++] = s.auxBuf + 0x600; break;
                case 'g': xa[xi++] = s.auxBuf + 0x800; break;
                case 'a': xa[xi++] = s.auxBuf + 0xA00; break;
                case 'y': xa[xi++] = s.auxBuf + 0x500 + (j & 7) * 8; break;
                case 'I': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>(
                                  variant ? ((iter + j) & 1)
                                          : kSmall[(iter + j) & 3]));
                          break;
                case 'B': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>((iter + j) & 1));
                          break;
                case 'F': sa[si++] = variant
                              ? (iter & 1 ? 0.5f : 0.0f)
                              : 0.5f + 0.25f * (iter + j); break;
                case 'V':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    sa[si++] = 3.0f;
                    break;
                default: xa[xi++] = s.auxBuf + 0xA00; break;
                }
            }
            void* fn = origSide ? fnO : fnR;
            // Same libc rand sequence per side (entity ctors
            // store rand() into RandomSeed; sequence drift
            // false-fails snapshot compares, cf. anim r19).
            if (g_mode >= 2) {
                if (std::strstr(e.sym, "ScriptConnectLodsFunction")) {
                    xa[0] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(-1));
                    xa[1] = xa[0];
                } else if (std::strstr(e.sym,
                                       "FindNodeCoorsForScript")) {
                    xa[1] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(36));
                    xa[2] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(36 | (1 << 16)));
                } else if (std::strstr(
                               e.sym,
                               "ComputeScriptCommandResponse")) {
                    // Batch41: event arg was the aux entity
                    // itself, so event+0x18 (task) read the
                    // matrix pointer and SetTask dispatched
                    // through float bits (crash _w batch39,
                    // INFERENSI rev EventHandler.cpp:1742).
                    // Zeroed event at aux+0x1000: primary
                    // index 0, task null.
                    std::memset(s.auxBuf + 0x1000, 0, 0x100);
                    xa[1] = s.auxBuf + 0x1000;
                } else if (std::strstr(e.sym,
                                       "GivePedScriptedTask")) {
                    // Batch41 sequence domain (see bytecode
                    // seeding above): pedHandle -1.
                    xa[1] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(-1));
                } else if (std::strstr(e.sym,
                                       "PlayAnimScriptCommand")) {
                    // 0x605: Collect(6) after the labels.
                    xa[1] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(0x605));
                }
            }
            std::srand(1234 + iter);
            if (g_mode >= 2) poisonStackHeap();
            const int retKind = (e.flags >> 2) & 3;
            if (e.flags & 16) {
                reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
            } else if (retKind == 1) {
                const float v = reinterpret_cast<FnF>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) fretO = v; else fretR = v;
            } else if (retKind == 2) {
                const Vec3 v = reinterpret_cast<FnV>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) vretO = v; else vretR = v;
            } else {
                void* v = reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) retO = v; else retR = v;
            }
            g.snapshotGlobals(origSide);
        }
        if (g_diagSide >= 0) continue;
        if (!(e.flags & 16)) {
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                c.expectF32(fretO, fretR, e.sym);
            } else if (retKind == 2) {
                c.expectF32(vretO.x, vretR.x, e.sym);
                c.expectF32(vretO.y, vretR.y, e.sym);
                c.expectF32(vretO.z, vretR.z, e.sym);
            } else if (e.flags & 32) {
                // int8 return (ProcessCommands*): orig
                // zero-extends (255), rev sign-extends (-1);
                // compare the byte only.
                c.expectEq<long>(
                    static_cast<long>(
                        reinterpret_cast<uintptr_t>(retO) & 0xFF),
                    static_cast<long>(
                        reinterpret_cast<uintptr_t>(retR) & 0xFF),
                    e.sym);
            } else if (e.flags & 32) {
                // int8 return (ProcessCommands*): orig
                // zero-extends (255), rev sign-extends (-1);
                // compare the byte only.
                c.expectEq<long>(
                    static_cast<long>(
                        reinterpret_cast<uintptr_t>(retO) & 0xFF),
                    static_cast<long>(
                        reinterpret_cast<uintptr_t>(retR) & 0xFF),
                    e.sym);
            } else {
                c.expectEq<long>(ptrClass(g, true, retO),
                                 ptrClass(g, false, retR), e.sym);
            }
        }
        if (e.win > 0)
            expectNorm(c, g, g.o.selfBuf, g.r.selfBuf,
                       static_cast<size_t>(e.win), e.sym);
        expectNorm(c, g, g.o.auxBuf, g.r.auxBuf, 0xC000, e.sym);
        // Work-buffer oracle in every mode (batch37 heap
        // buffer); skipped only when a body freed it
        // (DeleteWorkBuffer nulls _ms_WorkBuffer -- the
        // bytes no longer exist to compare).
        if (g.workBufferAlive(true) && g.workBufferAlive(false))
            expectNorm(c, g, g.o.workBuf, g.r.workBuf, 0x20000,
                       e.sym);
        if (g_mode >= 2) {
            expectNorm(c, g, g.decisionBuf[0], g.decisionBuf[1],
                       0xF200, e.sym);
        }
        expectNorm(c, g, g.o.globSnap, g.r.globSnap,
                   static_cast<size_t>(g.globBytes), e.sym);
    }
}

const Entry kEntries[] = {
    {"_ZN15CMissionCleanupC1Ev", "", 16, 1024, 0}, // CMissionCleanup::CMissionCleanup()
    {"_ZN15CMissionCleanupC2Ev", "", 16, 1024, 0}, // CMissionCleanup::CMissionCleanup()
    {"_ZN19CScriptedEffectPairC1Ev", "", 16, 1024, 0}, // CScriptedEffectPair::CScriptedEffectPair()
    {"_ZN19CScriptedEffectPairC2Ev", "", 16, 1024, 0}, // CScriptedEffectPair::CScriptedEffectPair()
    {"_ZN19CScriptedEffectPairD1Ev", "", 16, 1024, 0}, // CScriptedEffectPair::~CScriptedEffectPair()
    {"_ZN19CScriptedEffectPairD2Ev", "", 16, 1024, 0}, // CScriptedEffectPair::~CScriptedEffectPair()
    {"_ZN20CScriptedEffectPairsC1Ev", "", 16, 1024, 0}, // CScriptedEffectPairs::CScriptedEffectPairs()
    {"_ZN20CScriptedEffectPairsC2Ev", "", 16, 1024, 0}, // CScriptedEffectPairs::CScriptedEffectPairs()
    {"_ZN20CScriptedEffectPairsD1Ev", "", 16, 1024, 0}, // CScriptedEffectPairs::~CScriptedEffectPairs()
    {"_ZN20CScriptedEffectPairsD2Ev", "", 16, 1024, 0}, // CScriptedEffectPairs::~CScriptedEffectPairs()
    {"_ZN17CScriptsForBrainsC1Ev", "", 16, 1024, 0}, // CScriptsForBrains::CScriptsForBrains()
    {"_ZN17CScriptsForBrainsC2Ev", "", 16, 1024, 0}, // CScriptsForBrains::CScriptsForBrains()
    {"_Z23GetSavedGameDateAndTimei", "I", 1, 0, 0}, // GetSavedGameDateAndTime(int)
    {"_Z25GxtCharToAsciiForSaveLoadPt", "g", 1, 0, 0}, // GxtCharToAsciiForSaveLoad(unsigned short*)
    {"_Z14IsGameResumingb", "B", 1, 0, 0}, // IsGameResuming(bool)
    {"_Z10LoadBriefsv", "", 17, 0, 0}, // LoadBriefs()
    {"_Z10SaveBriefsv", "", 17, 0, 0}, // SaveBriefs()
    {"_ZN23CAEPedSpeechAudioEntity35GetSoundAndBankIDsForScriptedSpeechEi", "I", 0, 1024, 0}, // CAEPedSpeechAudioEntity::GetSoundAndBankIDsForScriptedSpeech(int)
    {"_ZN20CAEScriptAudioEntity28GetMissionAudioLoadingStatusEh", "I", 0, 1024, 0}, // CAEScriptAudioEntity::GetMissionAudioLoadingStatus(unsigned char)
    {"_ZN20CAEScriptAudioEntity23GetMissionAudioPositionEh", "I", 0, 1024, 0}, // CAEScriptAudioEntity::GetMissionAudioPosition(unsigned char)
    {"_ZN20CAEScriptAudioEntity28IsMissionAudioSampleFinishedEh", "I", 0, 1024, 0}, // CAEScriptAudioEntity::IsMissionAudioSampleFinished(unsigned char)
    {"_ZN19CGenericGameStorage9CloseFileEv", "", 1, 0, 0}, // CGenericGameStorage::CloseFile()
    {"_ZN15CMissionCleanup8FindFreeEv", "", 0, 1024, 0}, // CMissionCleanup::FindFree()
    {"_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressS0_PfPb", "IIyy", 8, 1024, 0}, // CPathFind::FindNodeCoorsForScript(CNodeAddress, CNodeAddress, float*, bool*)
    {"_ZN11CRoadBlocks23RegisterScriptRoadBlockE7CVectorS0_b", "VVB", 17, 0, 0}, // CRoadBlocks::RegisterScriptRoadBlock(CVector, CVector, bool)
    {"_ZN14CRunningScript11GetPadStateEtt", "II", 0, 1024, 1}, // CRunningScript::GetPadState(unsigned short, unsigned short)
    {"_ZN14CRunningScript22ScriptTaskPickUpObjectEi", "I", 16, 1024, 1}, // CRunningScript::ScriptTaskPickUpObject(int)
    {"_ZN18CScripted2dEffects14GetEffectPairsEPK9C2dEffect", "a", 1, 0, 0}, // CScripted2dEffects::GetEffectPairs(C2dEffect const*)
    {"_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect", "a", 1, 0, 0}, // CScripted2dEffects::GetIndex(C2dEffect const*)
    {"_ZN18CScripted2dEffects22ReturnScripted2DEffectEi", "I", 17, 0, 0}, // CScripted2dEffects::ReturnScripted2DEffect(int)
    {"_ZN17CScriptsForBrains33GetIndexOfScriptBrainWithThisNameEPKca", "sI", 0, 1024, 0}, // CScriptsForBrains::GetIndexOfScriptBrainWithThisName(char const*, signed char)
    {"_ZN5CTask10CreateTaskEv", "", 0, 1024, 0}, // CTask::CreateTask()
    {"_ZN11CTheScripts28IsEntityWithinAnySearchLightEP7CEntityPi", "ay", 1, 0, 0}, // CTheScripts::IsEntityWithinAnySearchLight(CEntity*, int*)
    {"_ZN11CTheScripts25IsEntityWithinSearchLightEiP7CEntity", "Ia", 1, 0, 0}, // CTheScripts::IsEntityWithinSearchLight(int, CEntity*)
    {"_ZN11CTheScripts12IsPedStoppedEP4CPed", "a", 1, 0, 0}, // CTheScripts::IsPedStopped(CPed*)
    {"_ZN11CTheScripts24IsPointWithinSearchLightER7CVectori", "aI", 1, 0, 0}, // CTheScripts::IsPointWithinSearchLight(CVector&, int)
    {"_ZN11CTheScripts14PrintListSizesEv", "", 17, 0, 0}, // CTheScripts::PrintListSizes()
    {"_ZN11CTheScripts36ReadMultiScriptFileOffsetsFromScriptEv", "", 17, 0, 0}, // CTheScripts::ReadMultiScriptFileOffsetsFromScript()
    {"_ZN11CTheScripts25ReadObjectNamesFromScriptEv", "", 17, 0, 0}, // CTheScripts::ReadObjectNamesFromScript()
    {"_ZN11CTheScripts32ScriptAttachAnimGroupToCharModelEiPc", "Is", 1, 0, 0}, // CTheScripts::ScriptAttachAnimGroupToCharModel(int, char*)
    {"_ZN11CTheScripts25ScriptConnectLodsFunctionEii", "II", 1, 0, 0}, // CTheScripts::ScriptConnectLodsFunction(int, int)
    {"_ZN11CTheScripts19ScriptDebugCircle2DEffffi", "FFFFI", 17, 0, 0}, // CTheScripts::ScriptDebugCircle2D(float, float, float, float, int)
    {"_ZN8C_PcSave20GenerateGameFilenameEiPc", "Is", 16, 1024, 0}, // C_PcSave::GenerateGameFilename(int, char*)
    {"_ZN10C3dMarkers17LoadUser3dMarkersEv", "", 1, 0, 0}, // C3dMarkers::LoadUser3dMarkers()
    {"_ZN10C3dMarkers17SaveUser3dMarkersEv", "", 1, 0, 0}, // C3dMarkers::SaveUser3dMarkers()
    {"_ZN23CAEPedSpeechAudioEntity17AddScriptSayEventEiihhh", "IIIII", 16, 1024, 0}, // CAEPedSpeechAudioEntity::AddScriptSayEvent(int, int, unsigned char, unsigned char, unsigned char)
    {"_ZN23CAEPedSpeechAudioEntity31DisablePedSpeechForScriptSpeechEs", "I", 16, 1024, 0}, // CAEPedSpeechAudioEntity::DisablePedSpeechForScriptSpeech(short)
    {"_ZN20CAERadioTrackManager4LoadEv", "", 1, 0, 0}, // CAERadioTrackManager::Load()
    {"_ZN20CAERadioTrackManager4SaveEv", "", 1, 0, 0}, // CAERadioTrackManager::Save()
    {"_ZN20CAEScriptAudioEntity28AttachMissionAudioToPhysicalEhP9CPhysical", "Ia", 16, 1024, 0}, // CAEScriptAudioEntity::AttachMissionAudioToPhysical(unsigned char, CPhysical*)
    {"_ZN20CAEScriptAudioEntity17ClearMissionAudioEh", "I", 16, 1024, 0}, // CAEScriptAudioEntity::ClearMissionAudio(unsigned char)
    {"_ZN20CAEScriptAudioEntity10InitialiseEv", "", 16, 1024, 0}, // CAEScriptAudioEntity::Initialise()
    {"_ZN20CAEScriptAudioEntity24ProcessMissionAudioEventEtR7CVectorP9CPhysicalff", "IaaFF", 16, 1024, 0}, // CAEScriptAudioEntity::ProcessMissionAudioEvent(unsigned short, CVector&, CPhysical*, float, float)
    {"_ZN20CAEScriptAudioEntity23ReportMissionAudioEventEtP9CPhysicalff", "IaFF", 16, 1024, 0}, // CAEScriptAudioEntity::ReportMissionAudioEvent(unsigned short, CPhysical*, float, float)
    {"_ZN20CAEScriptAudioEntity23ReportMissionAudioEventEtR7CVector", "Ia", 16, 1024, 0}, // CAEScriptAudioEntity::ReportMissionAudioEvent(unsigned short, CVector&)
    {"_ZN20CAEScriptAudioEntity5ResetEv", "", 16, 1024, 0}, // CAEScriptAudioEntity::Reset()
    {"_ZN20CAEScriptAudioEntity7ServiceEv", "", 16, 1024, 0}, // CAEScriptAudioEntity::Service()
    {"_ZN20CAEScriptAudioEntity16UpdateParametersEP8CAESounds", "aI", 16, 1024, 0}, // CAEScriptAudioEntity::UpdateParameters(CAESound*, short)
    {"_ZN12CAudioEngine4LoadEv", "", 17, 0, 0}, // CAudioEngine::Load()
    {"_ZN12CAudioEngine4SaveEv", "", 17, 0, 0}, // CAudioEngine::Save()
    {"_ZN11CAutomobile4LoadEv", "", 0, 1024, 0}, // CAutomobile::Load()
    {"_ZN11CAutomobile4SaveEv", "", 0, 1024, 0}, // CAutomobile::Save()
    {"_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh", "IVI", 1, 0, 0}, // CCarCtrl::CreateCarForScript(int, CVector, unsigned char)
    {"_ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector", "IV", 1, 0, 0}, // CCarCtrl::ScriptGenerateOneEmergencyServicesCar(unsigned int, CVector)
    {"_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh", "aFFFII", 17, 0, 0}, // CCarCtrl::SetCoordsOfScriptCar(CVehicle*, float, float, float, unsigned char, unsigned char)
    {"_ZN19CDecisionMakerTypes4LoadEv", "", 16, 1024, 0}, // CDecisionMakerTypes::Load()
    {"_ZN19CDecisionMakerTypes4SaveEv", "", 16, 1024, 0}, // CDecisionMakerTypes::Save()
    {"_ZN17CEntryExitManager4LoadEv", "", 1, 0, 0}, // CEntryExitManager::Load()
    {"_ZN17CEntryExitManager4SaveEv", "", 1, 0, 0}, // CEntryExitManager::Save()
    {"_ZN13CEventHandler28ComputeScriptCommandResponseEP6CEventP5CTaskS3_", "aaa", 16, 1024, 0}, // CEventHandler::ComputeScriptCommandResponse(CEvent*, CTask*, CTask*)
    {"_ZN12CFireManager15StartScriptFireERK7CVectorP7CEntityfhai", "aaFIII", 0, 1024, 0}, // CFireManager::StartScriptFire(CVector const&, CEntity*, float, unsigned char, signed char, int)
    {"_ZN10CGameLogic4LoadEv", "", 1, 0, 0}, // CGameLogic::Load()
    {"_ZN10CGameLogic4SaveEv", "", 1, 0, 0}, // CGameLogic::Save()
    {"_ZN9CGangWars4LoadEv", "", 1, 0, 0}, // CGangWars::Load()
    {"_ZN9CGangWars4SaveEv", "", 1, 0, 0}, // CGangWars::Save()
    {"_ZN22CGangWarsSaveStructure9ConstructEv", "", 16, 1024, 0}, // CGangWarsSaveStructure::Construct()
    {"_ZN22CGangWarsSaveStructure7ExtractEv", "", 16, 1024, 0}, // CGangWarsSaveStructure::Extract()
    {"_ZN6CGangs4LoadEv", "", 1, 0, 0}, // CGangs::Load()
    {"_ZN6CGangs4SaveEv", "", 1, 0, 0}, // CGangs::Save()
    {"_ZN8CGarages4LoadEv", "", 1, 0, 0}, // CGarages::Load()
    {"_ZN8CGarages4SaveEv", "", 1, 0, 0}, // CGarages::Save()
    {"_ZN19CGenericGameStorage35DoAnytimeSavingStuffAfterSucessLoadEv", "", 17, 0, 0}, // CGenericGameStorage::DoAnytimeSavingStuffAfterSucessLoad()
    {"_ZN19CGenericGameStorage34DoGameSpecificStuffAfterSucessLoadEv", "", 17, 0, 0}, // CGenericGameStorage::DoGameSpecificStuffAfterSucessLoad()
    {"_ZN19CGenericGameStorage29DoGameSpecificStuffBeforeSaveEv", "", 17, 0, 0}, // CGenericGameStorage::DoGameSpecificStuffBeforeSave()
    {"_ZN9CIplStore4LoadEv", "", 1, 0, 0}, // CIplStore::Load()
    {"_ZN9CIplStore4SaveEv", "", 1, 0, 0}, // CIplStore::Save()
    {"_ZN15CMissionCleanup15AddEntityToListEih", "II", 16, 1024, 0}, // CMissionCleanup::AddEntityToList(int, unsigned char)
    {"_ZN15CMissionCleanup42CheckIfCollisionHasLoadedForMissionObjectsEv", "", 16, 1024, 0}, // CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects()
    {"_ZN15CMissionCleanup18DoFadeScrewUpCheckEv", "", 16, 1024, 0}, // CMissionCleanup::DoFadeScrewUpCheck()
    {"_ZN15CMissionCleanup4InitEv", "", 16, 1024, 0}, // CMissionCleanup::Init()
    {"_ZN15CMissionCleanup7ProcessEv", "", 16, 1024, 0}, // CMissionCleanup::Process()
    {"_ZN15CMissionCleanup20RemoveEntityFromListEih", "II", 16, 1024, 0}, // CMissionCleanup::RemoveEntityFromList(int, unsigned char)
    {"_ZN7CObject4LoadEv", "", 0, 1024, 0}, // CObject::Load()
    {"_ZN7CObject4SaveEv", "", 0, 1024, 0}, // CObject::Save()
    {"_ZN20CObjectSaveStructure9ConstructEP7CObject", "a", 16, 1024, 0}, // CObjectSaveStructure::Construct(CObject*)
    {"_ZN20CObjectSaveStructure7ExtractEP7CObject", "a", 16, 1024, 0}, // CObjectSaveStructure::Extract(CObject*)
    {"_ZN14COnscreenTimer4LoadEv", "", 16, 1024, 0}, // COnscreenTimer::Load()
    {"_ZN14COnscreenTimer4SaveEv", "", 16, 1024, 0}, // COnscreenTimer::Save()
    {"_ZN4CPad14CheckPointSaveEv", "", 16, 1024, 0}, // CPad::CheckPointSave()
    {"_ZN4CPad16FixPadsAfterSaveEv", "", 16, 1024, 0}, // CPad::FixPadsAfterSave()
    {"_ZN9CPathFind4LoadEv", "", 0, 1024, 0}, // CPathFind::Load()
    {"_ZN9CPathFind4SaveEv", "", 0, 1024, 0}, // CPathFind::Save()
    {"_ZN4CPed4LoadEv", "", 0, 1024, 0}, // CPed::Load()
    {"_ZN4CPed4SaveEv", "", 0, 1024, 0}, // CPed::Save()
    {"_ZN10CPedGroups4LoadEv", "", 17, 0, 0}, // CPedGroups::Load()
    {"_ZN10CPedGroups4SaveEv", "", 17, 0, 0}, // CPedGroups::Save()
    {"_ZN16CPedIntelligence4LoadEv", "", 16, 1024, 0}, // CPedIntelligence::Load()
    {"_ZN16CPedIntelligence4SaveEv", "", 16, 1024, 0}, // CPedIntelligence::Save()
    {"_ZN17CPedSaveStructure9ConstructEP4CPed", "a", 16, 1024, 0}, // CPedSaveStructure::Construct(CPed*)
    {"_ZN17CPedSaveStructure7ExtractEP4CPed", "a", 16, 1024, 0}, // CPedSaveStructure::Extract(CPed*)
    {"_ZN22CPedScriptedTaskRecord4LoadEv", "", 17, 0, 0}, // CPedScriptedTaskRecord::Load()
    {"_ZN22CPedScriptedTaskRecord4SaveEv", "", 17, 0, 0}, // CPedScriptedTaskRecord::Save()
    {"_ZN8CPedType4LoadEv", "", 1, 0, 0}, // CPedType::Load()
    {"_ZN8CPedType4SaveEv", "", 1, 0, 0}, // CPedType::Save()
    {"_ZN8CPickups4LoadEv", "", 1, 0, 0}, // CPickups::Load()
    {"_ZN8CPickups4SaveEv", "", 1, 0, 0}, // CPickups::Save()
    {"_ZN6CPools4LoadEv", "", 1, 0, 0}, // CPools::Load()
    {"_ZN6CPools14LoadObjectPoolEv", "", 1, 0, 0}, // CPools::LoadObjectPool()
    {"_ZN6CPools11LoadPedPoolEv", "", 1, 0, 0}, // CPools::LoadPedPool()
    {"_ZN6CPools12LoadPedTasksEv", "", 1, 0, 0}, // CPools::LoadPedTasks()
    {"_ZN6CPools15LoadVehiclePoolEv", "", 1, 0, 0}, // CPools::LoadVehiclePool()
    {"_ZN6CPools4SaveEv", "", 1, 0, 0}, // CPools::Save()
    {"_ZN6CPools14SaveObjectPoolEv", "", 1, 0, 0}, // CPools::SaveObjectPool()
    {"_ZN6CPools11SavePedPoolEv", "", 1, 0, 0}, // CPools::SavePedPool()
    {"_ZN6CPools12SavePedTasksEv", "", 1, 0, 0}, // CPools::SavePedTasks()
    {"_ZN6CPools15SaveVehiclePoolEv", "", 1, 0, 0}, // CPools::SaveVehiclePool()
    {"_ZN12CPostEffects4LoadEv", "", 17, 0, 0}, // CPostEffects::Load()
    {"_ZN12CPostEffects4SaveEv", "", 17, 0, 0}, // CPostEffects::Save()
    {"_ZN6CRadar4LoadEv", "", 1, 0, 0}, // CRadar::Load()
    {"_ZN6CRadar4SaveEv", "", 1, 0, 0}, // CRadar::Save()
    {"_ZN8CRestart4LoadEv", "", 1, 0, 0}, // CRestart::Load()
    {"_ZN8CRestart4SaveEv", "", 1, 0, 0}, // CRestart::Save()
    {"_ZN11CRoadBlocks21ClearScriptRoadBlocksEv", "", 17, 0, 0}, // CRoadBlocks::ClearScriptRoadBlocks()
    {"_ZN14CRunningScript21CarInAreaCheckCommandEi", "I", 16, 1024, 1}, // CRunningScript::CarInAreaCheckCommand(int)
    {"_ZN14CRunningScript28CharInAngledAreaCheckCommandEi", "I", 16, 1024, 1}, // CRunningScript::CharInAngledAreaCheckCommand(int)
    {"_ZN14CRunningScript22CharInAreaCheckCommandEi", "I", 16, 1024, 1}, // CRunningScript::CharInAreaCheckCommand(int)
    {"_ZN14CRunningScript18DoDeatharrestCheckEv", "", 16, 1024, 1}, // CRunningScript::DoDeatharrestCheck()
    {"_ZN14CRunningScript29FlameInAngledAreaCheckCommandEi", "I", 16, 1024, 1}, // CRunningScript::FlameInAngledAreaCheckCommand(int)
    {"_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski", "IaI", 16, 1024, 1}, // CRunningScript::GivePedScriptedTask(int, CTask*, int)
    {"_ZN14CRunningScript16LocateCarCommandEi", "I", 16, 1024, 1}, // CRunningScript::LocateCarCommand(int)
    {"_ZN14CRunningScript20LocateCharCarCommandEi", "I", 16, 1024, 1}, // CRunningScript::LocateCharCarCommand(int)
    {"_ZN14CRunningScript21LocateCharCharCommandEi", "I", 16, 1024, 1}, // CRunningScript::LocateCharCharCommand(int)
    {"_ZN14CRunningScript17LocateCharCommandEi", "I", 16, 1024, 1}, // CRunningScript::LocateCharCommand(int)
    {"_ZN14CRunningScript23LocateCharObjectCommandEi", "I", 16, 1024, 1}, // CRunningScript::LocateCharObjectCommand(int)
    {"_ZN14CRunningScript19LocateObjectCommandEi", "I", 16, 1024, 1}, // CRunningScript::LocateObjectCommand(int)
    {"_ZN14CRunningScript30ObjectInAngledAreaCheckCommandEi", "I", 16, 1024, 1}, // CRunningScript::ObjectInAngledAreaCheckCommand(int)
    {"_ZN14CRunningScript24ObjectInAreaCheckCommandEi", "I", 16, 1024, 1}, // CRunningScript::ObjectInAreaCheckCommand(int)
    {"_ZN14CRunningScript7ProcessEv", "", 0, 1024, 1}, // CRunningScript::Process()
    {"_ZN14CRunningScript18SetCharCoordinatesEP4CPedfffbb", "aFFFBB", 16, 1024, 1}, // CRunningScript::SetCharCoordinates(CPed*, float, float, float, bool, bool)
    {"_ZN14CRunningScript18ShutdownThisScriptEv", "", 16, 1024, 1}, // CRunningScript::ShutdownThisScript()
    {"_ZN22CScriptResourceManager4LoadEv", "", 16, 1024, 0}, // CScriptResourceManager::Load()
    {"_ZN22CScriptResourceManager4SaveEv", "", 16, 1024, 0}, // CScriptResourceManager::Save()
    {"_ZN18CScripted2dEffects19AddScripted2DEffectEf", "F", 1, 0, 0}, // CScripted2dEffects::AddScripted2DEffect(float)
    {"_ZN18CScripted2dEffects4InitEv", "", 17, 0, 0}, // CScripted2dEffects::Init()
    {"_ZN18CScripted2dEffects4LoadEv", "", 17, 0, 0}, // CScripted2dEffects::Load()
    {"_ZN18CScripted2dEffects4SaveEv", "", 17, 0, 0}, // CScripted2dEffects::Save()
    {"_ZN19CScriptedEffectPair5FlushEv", "", 16, 1024, 0}, // CScriptedEffectPair::Flush()
    {"_ZN20CScriptedEffectPairs7AddPairERK19CScriptedEffectPair", "a", 16, 1024, 0}, // CScriptedEffectPairs::AddPair(CScriptedEffectPair const&)
    {"_ZN20CScriptedEffectPairs5FlushEv", "", 16, 1024, 0}, // CScriptedEffectPairs::Flush()
    {"_ZN17CScriptsForBrains17AddNewScriptBrainEsstaaf", "IIIIIF", 16, 1024, 0}, // CScriptsForBrains::AddNewScriptBrain(short, short, unsigned short, signed char, signed char, float)
    {"_ZN17CScriptsForBrains35AddNewStreamedScriptBrainForCodeUseEsPca", "IsI", 16, 1024, 0}, // CScriptsForBrains::AddNewStreamedScriptBrainForCodeUse(short, char*, signed char)
    {"_ZN17CScriptsForBrains27CheckIfNewEntityNeedsScriptEP7CEntityaP13CPedGenerator", "aIa", 16, 1024, 0}, // CScriptsForBrains::CheckIfNewEntityNeedsScript(CEntity*, signed char, CPedGenerator*)
    {"_ZN17CScriptsForBrains41HasAttractorScriptBrainWithThisNameLoadedEPKc", "s", 0, 1024, 0}, // CScriptsForBrains::HasAttractorScriptBrainWithThisNameLoaded(char const*)
    {"_ZN17CScriptsForBrains4InitEv", "", 16, 1024, 0}, // CScriptsForBrains::Init()
    {"_ZN17CScriptsForBrains34IsObjectWithinBrainActivationRangeEP7CObjectRK7CVector", "aa", 0, 1024, 0}, // CScriptsForBrains::IsObjectWithinBrainActivationRange(CObject*, CVector const&)
    {"_ZN17CScriptsForBrains52MarkAttractorScriptBrainWithThisNameAsNoLongerNeededEPKc", "s", 16, 1024, 0}, // CScriptsForBrains::MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(char const*)
    {"_ZN17CScriptsForBrains39RequestAttractorScriptBrainWithThisNameEPKc", "s", 16, 1024, 0}, // CScriptsForBrains::RequestAttractorScriptBrainWithThisName(char const*)
    {"_ZN17CScriptsForBrains37StartAttractorScriptBrainWithThisNameEPKcP7CEntityh", "saI", 16, 1024, 0}, // CScriptsForBrains::StartAttractorScriptBrainWithThisName(char const*, CEntity*, unsigned char)
    {"_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityh", "IaI", 16, 1024, 0}, // CScriptsForBrains::StartNewStreamedScriptBrain(unsigned char, CEntity*, unsigned char)
    {"_ZN17CScriptsForBrains36StartOrRequestNewStreamedScriptBrainEhP7CEntityah", "IaII", 16, 1024, 0}, // CScriptsForBrains::StartOrRequestNewStreamedScriptBrain(unsigned char, CEntity*, signed char, unsigned char)
    {"_ZN17CScriptsForBrains48StartOrRequestNewStreamedScriptBrainWithThisNameEPKcP7CEntitya", "saI", 16, 1024, 0}, // CScriptsForBrains::StartOrRequestNewStreamedScriptBrainWithThisName(char const*, CEntity*, signed char)
    {"_ZN17CScriptsForBrains31SwitchAllObjectBrainsWithThisIDEab", "IB", 16, 1024, 0}, // CScriptsForBrains::SwitchAllObjectBrainsWithThisID(signed char, bool)
    {"_ZN10CSetPieces4LoadEv", "", 1, 0, 0}, // CSetPieces::Load()
    {"_ZN10CSetPieces4SaveEv", "", 1, 0, 0}, // CSetPieces::Save()
    {"_ZN9CShopping4LoadEv", "", 1, 0, 0}, // CShopping::Load()
    {"_ZN9CShopping4SaveEv", "", 1, 0, 0}, // CShopping::Save()
    {"_ZN6CStats4LoadEv", "", 1, 0, 0}, // CStats::Load()
    {"_ZN6CStats4SaveEv", "", 1, 0, 0}, // CStats::Save()
    {"_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi", "I", 16, 1024, 0}, // CStreamedScripts::RemoveStreamedScriptFromMemory(int)
    {"_ZN16CStreamedScripts22StartNewStreamedScriptEi", "I", 0, 1024, 0}, // CStreamedScripts::StartNewStreamedScript(int)
    {"_ZN10CStreaming4LoadEv", "", 1, 0, 0}, // CStreaming::Load()
    {"_ZN10CStreaming4SaveEv", "", 1, 0, 0}, // CStreaming::Save()
    {"_ZN17CStuntJumpManager4LoadEv", "", 1, 0, 0}, // CStuntJumpManager::Load()
    {"_ZN17CStuntJumpManager4SaveEv", "", 1, 0, 0}, // CStuntJumpManager::Save()
    {"_ZN11CTagManager4LoadEv", "", 1, 0, 0}, // CTagManager::Load()
    {"_ZN11CTagManager4SaveEv", "", 1, 0, 0}, // CTagManager::Save()
    {"_ZN5CTask9SerializeEv", "", 16, 1024, 0}, // CTask::Serialize()
    {"_ZN17CTheCarGenerators4LoadEv", "", 1, 0, 0}, // CTheCarGenerators::Load()
    {"_ZN17CTheCarGenerators4SaveEv", "", 1, 0, 0}, // CTheCarGenerators::Save()
    {"_ZN11CTheScripts19AddScriptCheckpointEfffffffi", "FFFFFFFI", 1, 0, 0}, // CTheScripts::AddScriptCheckpoint(float, float, float, float, float, float, float, int)
    {"_ZN11CTheScripts21AddScriptEffectSystemEP10FxSystem_c", "a", 1, 0, 0}, // CTheScripts::AddScriptEffectSystem(FxSystem_c*)
    {"_ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff", "FFFaFFFFF", 1, 0, 0}, // CTheScripts::AddScriptSearchLight(float, float, float, CEntity*, float, float, float, float, float)
    {"_ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_", "aa", 17, 0, 0}, // CTheScripts::AddToListOfConnectedLodObjects(CObject*, CObject*)
    {"_ZN11CTheScripts31AddToWaitingForScriptBrainArrayEP7CEntitys", "aI", 17, 0, 0}, // CTheScripts::AddToWaitingForScriptBrainArray(CEntity*, short)
    {"_ZN11CTheScripts36AttachSearchlightToSearchlightObjectEiP7CObjectS1_S1_fff", "IaaaFFF", 17, 0, 0}, // CTheScripts::AttachSearchlightToSearchlightObject(int, CObject*, CObject*, CObject*, float, float, float)
    {"_ZN11CTheScripts17CleanUpThisObjectEP7CObject", "a", 17, 0, 0}, // CTheScripts::CleanUpThisObject(CObject*)
    {"_ZN11CTheScripts14CleanUpThisPedEP4CPed", "a", 17, 0, 0}, // CTheScripts::CleanUpThisPed(CPed*)
    {"_ZN11CTheScripts18CleanUpThisVehicleEP8CVehicle", "a", 17, 0, 0}, // CTheScripts::CleanUpThisVehicle(CVehicle*)
    {"_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity", "aa", 17, 0, 0}, // CTheScripts::ClearSpaceForMissionEntity(CVector const&, CEntity*)
    {"_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv", "", 17, 0, 0}, // CTheScripts::DoScriptSetupAfterPoolsHaveLoaded()
    {"_ZN11CTheScripts28HighlightImportantAngledAreaEyfffffffff", "IFFFFFFFFF", 17, 0, 0}, // CTheScripts::HighlightImportantAngledArea(unsigned long long, float, float, float, float, float, float, float, float, float)
    {"_ZN11CTheScripts22HighlightImportantAreaEyfffff", "IFFFFF", 17, 0, 0}, // CTheScripts::HighlightImportantArea(unsigned long long, float, float, float, float, float)
    {"_ZN11CTheScripts4InitEv", "", 17, 0, 0}, // CTheScripts::Init()
    {"_ZN11CTheScripts4LoadEv", "", 17, 0, 0}, // CTheScripts::Load()
    {"_ZN11CTheScripts9LoadAfterEv", "", 17, 0, 0}, // CTheScripts::LoadAfter()
    {"_ZN11CTheScripts31MoveSearchLightBetweenTwoPointsEifffffff", "IFFFFFFF", 17, 0, 0}, // CTheScripts::MoveSearchLightBetweenTwoPoints(int, float, float, float, float, float, float, float)
    {"_ZN11CTheScripts23MoveSearchLightToEntityEiP7CEntityf", "IaF", 17, 0, 0}, // CTheScripts::MoveSearchLightToEntity(int, CEntity*, float)
    {"_ZN11CTheScripts29MoveSearchLightToPointAndStopEiffff", "IFFFF", 17, 0, 0}, // CTheScripts::MoveSearchLightToPointAndStop(int, float, float, float, float)
    {"_ZN11CTheScripts7ProcessEv", "", 17, 0, 0}, // CTheScripts::Process()
    {"_ZN11CTheScripts22ProcessAllSearchLightsEv", "", 17, 0, 0}, // CTheScripts::ProcessAllSearchLights()
    {"_ZN11CTheScripts33ProcessWaitingForScriptBrainArrayEv", "", 17, 0, 0}, // CTheScripts::ProcessWaitingForScriptBrainArray()
    {"_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys", "aI", 17, 0, 0}, // CTheScripts::RemoveFromWaitingForScriptBrainArray(CEntity*, short)
    {"_ZN11CTheScripts22RemoveScriptCheckpointEi", "I", 17, 0, 0}, // CTheScripts::RemoveScriptCheckpoint(int)
    {"_ZN11CTheScripts24RemoveScriptEffectSystemEi", "I", 17, 0, 0}, // CTheScripts::RemoveScriptEffectSystem(int)
    {"_ZN11CTheScripts23RemoveScriptSearchLightEi", "I", 17, 0, 0}, // CTheScripts::RemoveScriptSearchLight(int)
    {"_ZN11CTheScripts29RemoveScriptTextureDictionaryEv", "", 17, 0, 0}, // CTheScripts::RemoveScriptTextureDictionary()
    {"_ZN11CTheScripts13RemoveThisPedEP4CPed", "a", 17, 0, 0}, // CTheScripts::RemoveThisPed(CPed*)
    {"_ZN11CTheScripts4SaveEv", "", 17, 0, 0}, // CTheScripts::Save()
    {"_ZN11CTheScripts9SaveAfterEv", "", 17, 0, 0}, // CTheScripts::SaveAfter()
    {"_ZN11CTheScripts17UndoBuildingSwapsEv", "", 17, 0, 0}, // CTheScripts::UndoBuildingSwaps()
    {"_ZN11CTheScripts30UndoEntityInvisibilitySettingsEv", "", 17, 0, 0}, // CTheScripts::UndoEntityInvisibilitySettings()
    {"_ZN11CTheScripts19UpdateObjectIndicesEv", "", 17, 0, 0}, // CTheScripts::UpdateObjectIndices()
    {"_ZN9CTheZones4LoadEv", "", 1, 0, 0}, // CTheZones::Load()
    {"_ZN9CTheZones4SaveEv", "", 1, 0, 0}, // CTheZones::Save()
    {"_ZN8CVehicle4LoadEv", "", 0, 1024, 0}, // CVehicle::Load()
    {"_ZN8CVehicle4SaveEv", "", 0, 1024, 0}, // CVehicle::Save()
    {"_ZN17CVehicleRecording30SaveOrRetrieveDataForThisFrameEv", "", 16, 1024, 0}, // CVehicleRecording::SaveOrRetrieveDataForThisFrame()
    {"_ZN21CVehicleSaveStructure9ConstructEP8CVehicle", "a", 16, 1024, 0}, // CVehicleSaveStructure::Construct(CVehicle*)
    {"_ZN21CVehicleSaveStructure7ExtractEP8CVehicle", "a", 16, 1024, 0}, // CVehicleSaveStructure::Extract(CVehicle*)
    {"_ZN8C_PcSave16SetSaveDirectoryEPKc", "s", 16, 1024, 0}, // C_PcSave::SetSaveDirectory(char const*)
    {"_ZN10SaveScreen19SaveScreenSelection8SaveDoneEPv", "a", 16, 1024, 0}, // SaveScreen::SaveScreenSelection::SaveDone(void*)
    {"_Z18IsSaveGameForPausev", "", 1, 0, 0}, // IsSaveGameForPause()
    {"_Z27LIB_GameServiceSaveSnapshotPKcS0_PKhii", "sssII", 17, 0, 0}, // LIB_GameServiceSaveSnapshot(char const*, char const*, unsigned char const*, int, int)
    {"_Z26LIB_GameServiceSaveToCloudPKhm", "sI", 17, 0, 0}, // LIB_GameServiceSaveToCloud(unsigned char const*, unsigned long)
    {"_Z17LoadMissionScripti", "I", 17, 0, 0}, // LoadMissionScript(int)
    {"_Z21NewCloudSaveAvailablei", "I", 1, 0, 0}, // NewCloudSaveAvailable(int)
    {"_Z14SaveCheckpointPKci", "sI", 17, 0, 0}, // SaveCheckpoint(char const*, int)
    {"_Z16SaveGameForPause10eSaveTypesPc", "Is", 1, 0, 0}, // SaveGameForPause(eSaveTypes, char*)
    {"_Z15SaveGameToCloudjPKcj", "IsI", 17, 0, 0}, // SaveGameToCloud(unsigned int, char const*, unsigned int)
    {"_Z29WarGameService_SaveScreenshotPKhi", "sI", 17, 0, 0}, // WarGameService_SaveScreenshot(unsigned char const*, int)
    {"_Z27WarGameService_SaveSnapshotPKcS0_PKhii", "sssII", 17, 0, 0}, // WarGameService_SaveSnapshot(char const*, char const*, unsigned char const*, int, int)
    {"_Z26WarGameService_SaveToCloudPKhi", "sI", 17, 0, 0}, // WarGameService_SaveToCloud(unsigned char const*, int)
    {"_ZN23CAEPedSpeechAudioEntity23CanWePlayScriptedSpeechEv", "", 0, 1024, 0}, // CAEPedSpeechAudioEntity::CanWePlayScriptedSpeech()
    {"_ZN20CAEScriptAudioEntity22PlayLoadedMissionAudioEh", "I", 16, 1024, 0}, // CAEScriptAudioEntity::PlayLoadedMissionAudio(unsigned char)
    {"_ZN20CAEScriptAudioEntity20PlayMissionBankSoundEtR7CVectorP9CPhysicalshhfff", "IaaIIIFFF", 16, 1024, 0}, // CAEScriptAudioEntity::PlayMissionBankSound(unsigned short, CVector&, CPhysical*, short, unsigned char, unsigned char, float, float, float)
    {"_ZN20CAEScriptAudioEntity22PlayResidentSoundEventEssstR7CVectorP9CPhysicalffsf", "IIIIaaFFIF", 16, 1024, 0}, // CAEScriptAudioEntity::PlayResidentSoundEvent(short, short, short, unsigned short, CVector&, CPhysical*, float, float, short, float)
    {"_ZN20CAEScriptAudioEntity19PreloadMissionAudioEhi", "II", 16, 1024, 0}, // CAEScriptAudioEntity::PreloadMissionAudio(unsigned char, int)
    {"_ZN11CFileLoader17SaveTexDictionaryEP15RwTexDictionaryPKc", "as", 17, 0, 0}, // CFileLoader::SaveTexDictionary(RwTexDictionary*, char const*)
    {"_ZN19CGenericGameStorage19CheckDataNotCorruptEiPc", "Is", 1, 0, 0}, // CGenericGameStorage::CheckDataNotCorrupt(int, char*)
    {"_ZN19CGenericGameStorage18CheckSlotDataValidEib", "IB", 1, 0, 0}, // CGenericGameStorage::CheckSlotDataValid(int, bool)
    {"_ZN19CGenericGameStorage11GenericLoadERb", "y", 1, 0, 0}, // CGenericGameStorage::GenericLoad(bool&)
    {"_ZN19CGenericGameStorage11GenericSaveEi", "I", 1, 0, 0}, // CGenericGameStorage::GenericSave(int)
    {"_ZN19CGenericGameStorage18OpenFileForReadingEPcj", "sI", 1, 0, 0}, // CGenericGameStorage::OpenFileForReading(char*, unsigned int)
    {"_ZN19CGenericGameStorage18OpenFileForWritingEv", "", 1, 0, 0}, // CGenericGameStorage::OpenFileForWriting()
    {"_ZN11CPlayerInfo4LoadEv", "", 0, 1024, 0}, // CPlayerInfo::Load()
    {"_ZN11CPlayerInfo4SaveEv", "", 0, 1024, 0}, // CPlayerInfo::Save()
    {"_ZN24CPlayerInfoSaveStructure9ConstructEP11CPlayerInfo", "a", 16, 1024, 0}, // CPlayerInfoSaveStructure::Construct(CPlayerInfo*)
    {"_ZN24CPlayerInfoSaveStructure7ExtractEP11CPlayerInfo", "a", 16, 1024, 0}, // CPlayerInfoSaveStructure::Extract(CPlayerInfo*)
    {"_ZN10CPlayerPed4LoadEv", "", 0, 1024, 0}, // CPlayerPed::Load()
    {"_ZN10CPlayerPed4SaveEv", "", 0, 1024, 0}, // CPlayerPed::Save()
    {"_ZN27CPlayerPedDataSaveStructure9ConstructEP14CPlayerPedData", "a", 16, 1024, 0}, // CPlayerPedDataSaveStructure::Construct(CPlayerPedData*)
    {"_ZN27CPlayerPedDataSaveStructure7ExtractEP14CPlayerPedData", "a", 16, 1024, 0}, // CPlayerPedDataSaveStructure::Extract(CPlayerPedData*)
    {"_ZN14CRunningScript21PlayAnimScriptCommandEi", "I", 16, 1024, 1}, // CRunningScript::PlayAnimScriptCommand(int)
    {"_ZN14CRunningScript20ProcessCommands0To99Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands0To99(int)
    {"_ZN14CRunningScript25ProcessCommands1000To1099Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1000To1099(int)
    {"_ZN14CRunningScript23ProcessCommands100To199Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands100To199(int)
    {"_ZN14CRunningScript25ProcessCommands1100To1199Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1100To1199(int)
    {"_ZN14CRunningScript25ProcessCommands1200To1299Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1200To1299(int)
    {"_ZN14CRunningScript25ProcessCommands1300To1399Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1300To1399(int)
    {"_ZN14CRunningScript25ProcessCommands1400To1499Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1400To1499(int)
    {"_ZN14CRunningScript25ProcessCommands1500To1599Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1500To1599(int)
    {"_ZN14CRunningScript25ProcessCommands1600To1699Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1600To1699(int)
    {"_ZN14CRunningScript25ProcessCommands1700To1799Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1700To1799(int)
    {"_ZN14CRunningScript25ProcessCommands1800To1899Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1800To1899(int)
    {"_ZN14CRunningScript25ProcessCommands1900To1999Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands1900To1999(int)
    {"_ZN14CRunningScript25ProcessCommands2000To2099Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2000To2099(int)
    {"_ZN14CRunningScript23ProcessCommands200To299Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands200To299(int)
    {"_ZN14CRunningScript25ProcessCommands2100To2199Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2100To2199(int)
    {"_ZN14CRunningScript25ProcessCommands2200To2299Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2200To2299(int)
    {"_ZN14CRunningScript25ProcessCommands2300To2399Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2300To2399(int)
    {"_ZN14CRunningScript25ProcessCommands2400To2499Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2400To2499(int)
    {"_ZN14CRunningScript25ProcessCommands2500To2599Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2500To2599(int)
    {"_ZN14CRunningScript25ProcessCommands2600To2699Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands2600To2699(int)
    {"_ZN14CRunningScript23ProcessCommands300To399Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands300To399(int)
    {"_ZN14CRunningScript23ProcessCommands400To499Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands400To499(int)
    {"_ZN14CRunningScript23ProcessCommands500To599Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands500To599(int)
    {"_ZN14CRunningScript23ProcessCommands600To699Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands600To699(int)
    {"_ZN14CRunningScript23ProcessCommands700To799Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands700To799(int)
    {"_ZN14CRunningScript23ProcessCommands800To899Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands800To899(int)
    {"_ZN14CRunningScript23ProcessCommands900To999Ei", "I", 32, 1024, 1}, // CRunningScript::ProcessCommands900To999(int)
    {"_ZN14CRunningScript17ProcessOneCommandEv", "", 32, 1024, 1}, // CRunningScript::ProcessOneCommand()
    {"_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami", "aI", 0, 1024, 0}, // CStreamedScripts::LoadStreamedScript(RwStream*, int)
    {"_ZN16CStreamedScripts22ReadStreamedScriptDataEv", "", 16, 1024, 0}, // CStreamedScripts::ReadStreamedScriptData()
    {"_ZN11CTheScripts21DrawDebugAngledSquareEffffffff", "FFFFFFFF", 17, 0, 0}, // CTheScripts::DrawDebugAngledSquare(float, float, float, float, float, float, float, float)
    {"_ZN11CTheScripts15DrawDebugSquareEffff", "FFFF", 17, 0, 0}, // CTheScripts::DrawDebugSquare(float, float, float, float)
    {"_ZN11CTheScripts17DrawScriptSpheresEv", "", 17, 0, 0}, // CTheScripts::DrawScriptSpheres()
    {"_ZN11CTheScripts30DrawScriptSpritesAndRectanglesEh", "I", 17, 0, 0}, // CTheScripts::DrawScriptSpritesAndRectangles(unsigned char)
    {"_ZN11CTheScripts21RenderAllSearchLightsEv", "", 17, 0, 0}, // CTheScripts::RenderAllSearchLights()
    {"_ZN11CTheScripts14StartNewScriptEPh", "s", 1, 0, 0}, // CTheScripts::StartNewScript(unsigned char*)
    {"_ZN11CTheScripts14StartNewScriptEPht", "sI", 1, 0, 0}, // CTheScripts::StartNewScript(unsigned char*, unsigned short)
    {"_ZN11CTheScripts15StartTestScriptEv", "", 17, 0, 0}, // CTheScripts::StartTestScript()
    {"_ZN8C_PcSave10DeleteSlotEa", "I", 0, 1024, 0}, // C_PcSave::DeleteSlot(signed char)
    {"_ZN8C_PcSave16PopulateSlotInfoEv", "", 16, 1024, 0}, // C_PcSave::PopulateSlotInfo()
    {"_ZN8C_PcSave8SaveSlotEab", "IB", 0, 1024, 0}, // C_PcSave::SaveSlot(signed char, bool)
    {"_ZN15CloudWaitScreen8SaveDoneEPv", "a", 16, 1024, 0}, // CloudWaitScreen::SaveDone(void*)
};

void runCase(dt::Ctx& c, int first, int count,
             int mode = 0) {
    static Guards g;
    fillGenericVtable();
    // Mode must be set before installGlobals: its seed gating
    // (globActive) reads g_mode/g_variant. runEntry re-sets the
    // same values per entry.
    g_mode = mode;
    g_variant = mode >= 1;
    g.installGlobals(c);
    for (int i = 0; i < count; ++i)
        runEntry(c, kEntries[first + i], g, mode);
    g.restoreGlobals();
}

// ---- Diag batch35 (proposals/batch35/save-wave31.md §1) ----
// Tanpa klaim: _w crash 59/59 termasuk 7 simbol yang pass
// base+_v, jadi pemicu khusus mode 2 di fixture dicurigai
// (seed>=200/sentinel/workBuf/poison/selfBuf memset), titik
// persis BELUM TERBUKTI. Tiga case membelah: (a) install+
// seed+snapshot+restore mode 2 tanpa panggil badan, (b)
// COnscreenTimer::Save orig-saja, (c) rev-saja -- prep self
// persis runEntry iter 0 untuk entri itu. (a) crash =
// fixture mode 2; hanya satu sisi crash = badan/global
// sisi itu. Jangan tambah seeding _w sebelum hasil ini.
// Prep self runEntry untuk COnscreenTimer (non-entity:
// memset 0x1000 sesudah entity-head variant).
void diagPrepSelfW(Guards& g, bool origSide) {
    Side& s = origSide ? g.o : g.r;
    put<void*>(s.selfBuf, 0, static_cast<void*>(g_genericVtable));
    put<void*>(s.selfBuf, 0x18, s.auxBuf + 0xB00);
    put<int16_t>(s.selfBuf, 0x32, 400);
    s.selfBuf[0x5A] = 2;
    put<float>(s.selfBuf, 0x08, 10.0f);
    put<float>(s.selfBuf, 0x0C, 20.0f);
    put<float>(s.selfBuf, 0x10, 30.0f);
    std::memset(s.selfBuf, 0, 0x1000);
}
void runDiagWInstall(dt::Ctx& c) {
    static Guards g;
    fillGenericVtable();
    g_mode = 2;
    g_variant = true;
    g.installGlobals(c);
    c.check(true, "diag_w checkpoint sesudah installGlobals");
    for (int side = 0; side < 2; ++side) {
        const bool origSide = side == 0;
        g.resetSide(origSide, 0); // seedGlobals + workBuf heap
        diagPrepSelfW(g, origSide);
        std::srand(1234);
        poisonStackHeap();
        g.snapshotGlobals(origSide);
        c.check(true, origSide
                          ? "diag_w checkpoint seed+snapshot orig"
                          : "diag_w checkpoint seed+snapshot rev");
    }
    g.restoreGlobals();
    c.check(true, "diag_w checkpoint sesudah restoreGlobals");
}
void runDiagWOnscreen(dt::Ctx& c, bool origSide) {
    static Guards g;
    fillGenericVtable();
    g_mode = 2;
    g_variant = true;
    g.installGlobals(c);
    g.resetSide(origSide, 0);
    diagPrepSelfW(g, origSide);
    const char* sym = "_ZN14COnscreenTimer4SaveEv";
    void* fn = origSide ? c.origFn(sym) : c.revFn(sym);
    if (!fn) {
        c.check(false, sym);
        g.restoreGlobals();
        return;
    }
    std::srand(1234);
    poisonStackHeap();
    c.check(true, origSide ? "diag_w checkpoint sebelum Save orig"
                           : "diag_w checkpoint sebelum Save rev");
    Side& s = origSide ? g.o : g.r;
    reinterpret_cast<FnI>(fn)(
        s.selfBuf, nullptr, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, nullptr, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    c.check(true, origSide ? "diag_w checkpoint sesudah Save orig"
                           : "diag_w checkpoint sesudah Save rev");
    g.snapshotGlobals(origSide);
    g.restoreGlobals();
}
// Resolve-check eksplisit kGlobs seed>=100 (pool/ThePaths/
// sentinel _w): installGlobals meng-alias po/pr bila satu
// sisi tak ter-resolve, jadi pool absen dynsym (mis.
// CPools::ms_pObjectPool dkk, TERAMATI triase batch35)
// ter-seed diam-diam ke storage sisi lain. Case ini resolve
// langsung tanpa alias dan gagal eksplisit per global;
// ringkasan pertama agar firstFail memuat daftarnya.
void runDiagKGlobsResolve(dt::Ctx& c) {
    g_mode = 2;
    g_variant = true;
    std::string missing;
    int total = 0;
    // Batch38 §1c: semua kGlobs, bukan hanya seed>=100 --
    // nama seed<100 yang salah juga diam-diam tak ter-seed.
    for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
        ++total;
        void* po = c.origFn(kGlobs[i].sym);
        void* pr = c.revFn(kGlobs[i].sym);
        if (!po || !pr) {
            if (!missing.empty()) missing += ",";
            missing += kGlobs[i].sym;
            missing += !po && !pr ? ":both-null"
                       : !po      ? ":orig-null"
                                  : ":rev-null";
        }
    }
    const std::string summary =
        "diag kGlobs tak ter-resolve: " +
        (missing.empty() ? std::string("-") : missing);
    c.check(missing.empty(), summary.c_str());
    for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
        void* po = c.origFn(kGlobs[i].sym);
        void* pr = c.revFn(kGlobs[i].sym);
        c.check(po && pr, kGlobs[i].sym);
    }
    c.check(total > 0, "diag kGlobs total");
}

// Batch37 diag split per simbol (proposals/batch37/
// save-wave15.md): cluster crash terbesar rerun batch34 =
// CRunningScript (46 case-crash) + CTheScripts (43) +
// 4 simbol signal 6; 34 simbol crash di semua mode yang
// ada. Mode _v (seeding live-state terkaya di luar _w yang
// masih tersangka fixture, diag batch35 belum rerun).
// Tanpa klaim: crash case _o/_r melokalisasi sisi; pass
// dua-duanya = crash ada di compare/restore, bukan badan.
void runCaseDiag(dt::Ctx& c, int entryIdx, int side) {
    g_diagSide = side;
    runCase(c, entryIdx, 1, 1);
    g_diagSide = -1;
}
// Batch41 diag split mode 2 untuk 7 simbol crash _w rerun
// batch39 (sesudah seeding terarah batch41; tanpa klaim).
void runCaseDiagW(dt::Ctx& c, int entryIdx, int side) {
    g_diagSide = side;
    runCase(c, entryIdx, 1, 2);
    g_diagSide = -1;
}

} // namespace

// Diag batch35 tanpa klaim (lihat helper di atas).
DT_TEST(save_wave15, save_w15_diag_w_install) {
    runDiagWInstall(c);
}

DT_TEST(save_wave15, save_w15_diag_w_onscreen_orig) {
    runDiagWOnscreen(c, true);
}

DT_TEST(save_wave15, save_w15_diag_w_onscreen_rev) {
    runDiagWOnscreen(c, false);
}

DT_TEST(save_wave15, save_w15_diag_kglobs_resolve) {
    runDiagKGlobsResolve(c);
}

// Triage split: save_w15_0 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_0_0,
    "_ZN15CMissionCleanupC1Ev") {
    runCase(c, 0, 1);
}

DT_TEST(save_wave15, save_w15_0_1,
    "_ZN15CMissionCleanupC2Ev") {
    runCase(c, 1, 1);
}

DT_TEST(save_wave15, save_w15_0_2,
    "_ZN19CScriptedEffectPairC1Ev") {
    runCase(c, 2, 1);
}

DT_TEST(save_wave15, save_w15_0_3,
    "_ZN19CScriptedEffectPairC2Ev") {
    runCase(c, 3, 1);
}

DT_TEST(save_wave15, save_w15_0_4,
    "_ZN19CScriptedEffectPairD1Ev") {
    runCase(c, 4, 1);
}

DT_TEST(save_wave15, save_w15_0_5,
    "_ZN19CScriptedEffectPairD2Ev") {
    runCase(c, 5, 1);
}

DT_TEST(save_wave15, save_w15_0_6,
    "_ZN20CScriptedEffectPairsC1Ev") {
    runCase(c, 6, 1);
}

DT_TEST(save_wave15, save_w15_0_7,
    "_ZN20CScriptedEffectPairsC2Ev") {
    runCase(c, 7, 1);
}

// Triage split: save_w15_1 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_1_0,
    "_ZN20CScriptedEffectPairsD1Ev") {
    runCase(c, 8, 1);
}

DT_TEST(save_wave15, save_w15_1_1,
    "_ZN20CScriptedEffectPairsD2Ev") {
    runCase(c, 9, 1);
}

DT_TEST(save_wave15, save_w15_1_2,
    "_ZN17CScriptsForBrainsC1Ev") {
    runCase(c, 10, 1);
}

DT_TEST(save_wave15, save_w15_1_3,
    "_ZN17CScriptsForBrainsC2Ev") {
    runCase(c, 11, 1);
}

DT_TEST(save_wave15, save_w15_1_4,
    "_Z23GetSavedGameDateAndTimei") {
    runCase(c, 12, 1);
}

DT_TEST(save_wave15, save_w15_1_5,
    "_Z25GxtCharToAsciiForSaveLoadPt") {
    runCase(c, 13, 1);
}

DT_TEST(save_wave15, save_w15_1_6,
    "_Z14IsGameResumingb") {
    runCase(c, 14, 1);
}

DT_TEST(save_wave15, save_w15_1_7,
    "_Z10LoadBriefsv") {
    runCase(c, 15, 1);
}

// Triage split: save_w15_2 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_2_0,
    "_Z10SaveBriefsv") {
    runCase(c, 16, 1);
}

DT_TEST(save_wave15, save_w15_2_1,
    "_ZN23CAEPedSpeechAudioEntity35GetSoundAndBankIDsForScriptedSpeechEi") {
    runCase(c, 17, 1);
}

DT_TEST(save_wave15, save_w15_2_2,
    "_ZN20CAEScriptAudioEntity28GetMissionAudioLoadingStatusEh") {
    runCase(c, 18, 1);
}

DT_TEST(save_wave15, save_w15_2_3,
    "_ZN20CAEScriptAudioEntity23GetMissionAudioPositionEh") {
    runCase(c, 19, 1);
}

DT_TEST(save_wave15, save_w15_2_4,
    "_ZN20CAEScriptAudioEntity28IsMissionAudioSampleFinishedEh") {
    runCase(c, 20, 1);
}

DT_TEST(save_wave15, save_w15_2_5,
    "_ZN19CGenericGameStorage9CloseFileEv") {
    runCase(c, 21, 1);
}

DT_TEST(save_wave15, save_w15_2_6,
    "_ZN15CMissionCleanup8FindFreeEv") {
    runCase(c, 22, 1);
}

DT_TEST(save_wave15, save_w15_2_7,
    "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressS0_PfPb") {
    runCase(c, 23, 1);
}

// Triage split: save_w15_3 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_3_0,
    "_ZN11CRoadBlocks23RegisterScriptRoadBlockE7CVectorS0_b") {
    runCase(c, 24, 1);
}

DT_TEST(save_wave15, save_w15_3_1,
    "_ZN14CRunningScript11GetPadStateEtt") {
    runCase(c, 25, 1);
}

DT_TEST(save_wave15, save_w15_3_2,
    "_ZN14CRunningScript22ScriptTaskPickUpObjectEi") {
    runCase(c, 26, 1);
}

DT_TEST(save_wave15, save_w15_3_3,
    "_ZN18CScripted2dEffects14GetEffectPairsEPK9C2dEffect") {
    runCase(c, 27, 1);
}

DT_TEST(save_wave15, save_w15_3_4,
    "_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect") {
    runCase(c, 28, 1);
}

DT_TEST(save_wave15, save_w15_3_5,
    "_ZN18CScripted2dEffects22ReturnScripted2DEffectEi") {
    runCase(c, 29, 1);
}

DT_TEST(save_wave15, save_w15_3_6,
    "_ZN17CScriptsForBrains33GetIndexOfScriptBrainWithThisNameEPKca") {
    runCase(c, 30, 1);
}

DT_TEST(save_wave15, save_w15_3_7,
    "_ZN5CTask10CreateTaskEv") {
    runCase(c, 31, 1);
}

// Triage split: save_w15_4 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_4_0,
    "_ZN11CTheScripts28IsEntityWithinAnySearchLightEP7CEntityPi") {
    runCase(c, 32, 1);
}

DT_TEST(save_wave15, save_w15_4_1,
    "_ZN11CTheScripts25IsEntityWithinSearchLightEiP7CEntity") {
    runCase(c, 33, 1);
}

DT_TEST(save_wave15, save_w15_4_2,
    "_ZN11CTheScripts12IsPedStoppedEP4CPed") {
    runCase(c, 34, 1);
}

DT_TEST(save_wave15, save_w15_4_3,
    "_ZN11CTheScripts24IsPointWithinSearchLightER7CVectori") {
    runCase(c, 35, 1);
}

DT_TEST(save_wave15, save_w15_4_4,
    "_ZN11CTheScripts14PrintListSizesEv") {
    runCase(c, 36, 1);
}

DT_TEST(save_wave15, save_w15_4_5,
    "_ZN11CTheScripts36ReadMultiScriptFileOffsetsFromScriptEv") {
    runCase(c, 37, 1);
}

DT_TEST(save_wave15, save_w15_4_6,
    "_ZN11CTheScripts25ReadObjectNamesFromScriptEv") {
    runCase(c, 38, 1);
}

DT_TEST(save_wave15, save_w15_4_7,
    "_ZN11CTheScripts32ScriptAttachAnimGroupToCharModelEiPc") {
    runCase(c, 39, 1);
}

// Triage split: save_w15_5 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_5_0,
    "_ZN11CTheScripts25ScriptConnectLodsFunctionEii") {
    runCase(c, 40, 1);
}

DT_TEST(save_wave15, save_w15_5_1,
    "_ZN11CTheScripts19ScriptDebugCircle2DEffffi") {
    runCase(c, 41, 1);
}

DT_TEST(save_wave15, save_w15_5_2,
    "_ZN8C_PcSave20GenerateGameFilenameEiPc") {
    runCase(c, 42, 1);
}

DT_TEST(save_wave15, save_w15_5_3,
    "_ZN10C3dMarkers17LoadUser3dMarkersEv") {
    runCase(c, 43, 1);
}

DT_TEST(save_wave15, save_w15_5_4,
    "_ZN10C3dMarkers17SaveUser3dMarkersEv") {
    runCase(c, 44, 1);
}

DT_TEST(save_wave15, save_w15_5_5,
    "_ZN23CAEPedSpeechAudioEntity17AddScriptSayEventEiihhh") {
    runCase(c, 45, 1);
}

DT_TEST(save_wave15, save_w15_5_6,
    "_ZN23CAEPedSpeechAudioEntity31DisablePedSpeechForScriptSpeechEs") {
    runCase(c, 46, 1);
}

DT_TEST(save_wave15, save_w15_5_7,
    "_ZN20CAERadioTrackManager4LoadEv") {
    runCase(c, 47, 1);
}

DT_TEST(save_wave15, save_w15_6,
    "_ZN20CAERadioTrackManager4SaveEv",
    "_ZN20CAEScriptAudioEntity28AttachMissionAudioToPhysicalEhP9CPhysical",
    "_ZN20CAEScriptAudioEntity17ClearMissionAudioEh",
    "_ZN20CAEScriptAudioEntity10InitialiseEv",
    "_ZN20CAEScriptAudioEntity24ProcessMissionAudioEventEtR7CVectorP9CPhysicalff",
    "_ZN20CAEScriptAudioEntity23ReportMissionAudioEventEtP9CPhysicalff",
    "_ZN20CAEScriptAudioEntity23ReportMissionAudioEventEtR7CVector",
    "_ZN20CAEScriptAudioEntity5ResetEv") {
    runCase(c, 48, 8);
}

// Triage split: save_w15_7 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_7_0,
    "_ZN20CAEScriptAudioEntity7ServiceEv") {
    runCase(c, 56, 1);
}

DT_TEST(save_wave15, save_w15_7_1,
    "_ZN20CAEScriptAudioEntity16UpdateParametersEP8CAESounds") {
    runCase(c, 57, 1);
}

DT_TEST(save_wave15, save_w15_7_2,
    "_ZN12CAudioEngine4LoadEv") {
    runCase(c, 58, 1);
}

DT_TEST(save_wave15, save_w15_7_3,
    "_ZN12CAudioEngine4SaveEv") {
    runCase(c, 59, 1);
}

DT_TEST(save_wave15, save_w15_7_4,
    "_ZN11CAutomobile4LoadEv") {
    runCase(c, 60, 1);
}

DT_TEST(save_wave15, save_w15_7_5,
    "_ZN11CAutomobile4SaveEv") {
    runCase(c, 61, 1);
}

DT_TEST(save_wave15, save_w15_7_6,
    "_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh") {
    runCase(c, 62, 1);
}

DT_TEST(save_wave15, save_w15_7_7,
    "_ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector") {
    runCase(c, 63, 1);
}

// Triage split: save_w15_8 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_8_0,
    "_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh") {
    runCase(c, 64, 1);
}

DT_TEST(save_wave15, save_w15_8_1,
    "_ZN19CDecisionMakerTypes4LoadEv") {
    runCase(c, 65, 1);
}

DT_TEST(save_wave15, save_w15_8_2,
    "_ZN19CDecisionMakerTypes4SaveEv") {
    runCase(c, 66, 1);
}

DT_TEST(save_wave15, save_w15_8_3,
    "_ZN17CEntryExitManager4LoadEv") {
    runCase(c, 67, 1);
}

DT_TEST(save_wave15, save_w15_8_4,
    "_ZN17CEntryExitManager4SaveEv") {
    runCase(c, 68, 1);
}

DT_TEST(save_wave15, save_w15_8_5,
    "_ZN13CEventHandler28ComputeScriptCommandResponseEP6CEventP5CTaskS3_") {
    runCase(c, 69, 1);
}

DT_TEST(save_wave15, save_w15_8_6,
    "_ZN12CFireManager15StartScriptFireERK7CVectorP7CEntityfhai") {
    runCase(c, 70, 1);
}

DT_TEST(save_wave15, save_w15_8_7,
    "_ZN10CGameLogic4LoadEv") {
    runCase(c, 71, 1);
}

DT_TEST(save_wave15, save_w15_9,
    "_ZN10CGameLogic4SaveEv",
    "_ZN9CGangWars4LoadEv",
    "_ZN9CGangWars4SaveEv",
    "_ZN22CGangWarsSaveStructure9ConstructEv",
    "_ZN22CGangWarsSaveStructure7ExtractEv",
    "_ZN6CGangs4LoadEv",
    "_ZN6CGangs4SaveEv",
    "_ZN8CGarages4LoadEv") {
    runCase(c, 72, 8);
}

// Triage split: save_w15_10 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_10_0,
    "_ZN8CGarages4SaveEv") {
    runCase(c, 80, 1);
}

DT_TEST(save_wave15, save_w15_10_1,
    "_ZN19CGenericGameStorage35DoAnytimeSavingStuffAfterSucessLoadEv") {
    runCase(c, 81, 1);
}

DT_TEST(save_wave15, save_w15_10_2,
    "_ZN19CGenericGameStorage34DoGameSpecificStuffAfterSucessLoadEv") {
    runCase(c, 82, 1);
}

DT_TEST(save_wave15, save_w15_10_3,
    "_ZN19CGenericGameStorage29DoGameSpecificStuffBeforeSaveEv") {
    runCase(c, 83, 1);
}

DT_TEST(save_wave15, save_w15_10_4,
    "_ZN9CIplStore4LoadEv") {
    runCase(c, 84, 1);
}

DT_TEST(save_wave15, save_w15_10_5,
    "_ZN9CIplStore4SaveEv") {
    runCase(c, 85, 1);
}

DT_TEST(save_wave15, save_w15_10_6,
    "_ZN15CMissionCleanup15AddEntityToListEih") {
    runCase(c, 86, 1);
}

DT_TEST(save_wave15, save_w15_10_7,
    "_ZN15CMissionCleanup42CheckIfCollisionHasLoadedForMissionObjectsEv") {
    runCase(c, 87, 1);
}

// Triage split: save_w15_11 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_11_0,
    "_ZN15CMissionCleanup18DoFadeScrewUpCheckEv") {
    runCase(c, 88, 1);
}

DT_TEST(save_wave15, save_w15_11_1,
    "_ZN15CMissionCleanup4InitEv") {
    runCase(c, 89, 1);
}

DT_TEST(save_wave15, save_w15_11_2,
    "_ZN15CMissionCleanup7ProcessEv") {
    runCase(c, 90, 1);
}

DT_TEST(save_wave15, save_w15_11_3,
    "_ZN15CMissionCleanup20RemoveEntityFromListEih") {
    runCase(c, 91, 1);
}

DT_TEST(save_wave15, save_w15_11_4,
    "_ZN7CObject4LoadEv") {
    runCase(c, 92, 1);
}

DT_TEST(save_wave15, save_w15_11_5,
    "_ZN7CObject4SaveEv") {
    runCase(c, 93, 1);
}

DT_TEST(save_wave15, save_w15_11_6,
    "_ZN20CObjectSaveStructure9ConstructEP7CObject") {
    runCase(c, 94, 1);
}

DT_TEST(save_wave15, save_w15_11_7,
    "_ZN20CObjectSaveStructure7ExtractEP7CObject") {
    runCase(c, 95, 1);
}

// Triage split: save_w15_12 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_12_0,
    "_ZN14COnscreenTimer4LoadEv") {
    runCase(c, 96, 1);
}

DT_TEST(save_wave15, save_w15_12_1,
    "_ZN14COnscreenTimer4SaveEv") {
    runCase(c, 97, 1);
}

DT_TEST(save_wave15, save_w15_12_2,
    "_ZN4CPad14CheckPointSaveEv") {
    runCase(c, 98, 1);
}

DT_TEST(save_wave15, save_w15_12_3,
    "_ZN4CPad16FixPadsAfterSaveEv") {
    runCase(c, 99, 1);
}

DT_TEST(save_wave15, save_w15_12_4,
    "_ZN9CPathFind4LoadEv") {
    runCase(c, 100, 1);
}

DT_TEST(save_wave15, save_w15_12_5,
    "_ZN9CPathFind4SaveEv") {
    runCase(c, 101, 1);
}

DT_TEST(save_wave15, save_w15_12_6,
    "_ZN4CPed4LoadEv") {
    runCase(c, 102, 1);
}

DT_TEST(save_wave15, save_w15_12_7,
    "_ZN4CPed4SaveEv") {
    runCase(c, 103, 1);
}

// Triage split: save_w15_13 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_13_0,
    "_ZN10CPedGroups4LoadEv") {
    runCase(c, 104, 1);
}

DT_TEST(save_wave15, save_w15_13_1,
    "_ZN10CPedGroups4SaveEv") {
    runCase(c, 105, 1);
}

DT_TEST(save_wave15, save_w15_13_2,
    "_ZN16CPedIntelligence4LoadEv") {
    runCase(c, 106, 1);
}

DT_TEST(save_wave15, save_w15_13_3,
    "_ZN16CPedIntelligence4SaveEv") {
    runCase(c, 107, 1);
}

DT_TEST(save_wave15, save_w15_13_4,
    "_ZN17CPedSaveStructure9ConstructEP4CPed") {
    runCase(c, 108, 1);
}

DT_TEST(save_wave15, save_w15_13_5,
    "_ZN17CPedSaveStructure7ExtractEP4CPed") {
    runCase(c, 109, 1);
}

DT_TEST(save_wave15, save_w15_13_6,
    "_ZN22CPedScriptedTaskRecord4LoadEv") {
    runCase(c, 110, 1);
}

DT_TEST(save_wave15, save_w15_13_7,
    "_ZN22CPedScriptedTaskRecord4SaveEv") {
    runCase(c, 111, 1);
}

// Triage split: save_w15_14 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_14_0,
    "_ZN8CPedType4LoadEv") {
    runCase(c, 112, 1);
}

DT_TEST(save_wave15, save_w15_14_1,
    "_ZN8CPedType4SaveEv") {
    runCase(c, 113, 1);
}

DT_TEST(save_wave15, save_w15_14_2,
    "_ZN8CPickups4LoadEv") {
    runCase(c, 114, 1);
}

DT_TEST(save_wave15, save_w15_14_3,
    "_ZN8CPickups4SaveEv") {
    runCase(c, 115, 1);
}

DT_TEST(save_wave15, save_w15_14_4,
    "_ZN6CPools4LoadEv") {
    runCase(c, 116, 1);
}

DT_TEST(save_wave15, save_w15_14_5,
    "_ZN6CPools14LoadObjectPoolEv") {
    runCase(c, 117, 1);
}

DT_TEST(save_wave15, save_w15_14_6,
    "_ZN6CPools11LoadPedPoolEv") {
    runCase(c, 118, 1);
}

DT_TEST(save_wave15, save_w15_14_7,
    "_ZN6CPools12LoadPedTasksEv") {
    runCase(c, 119, 1);
}

// Triage split: save_w15_15 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_15_0,
    "_ZN6CPools15LoadVehiclePoolEv") {
    runCase(c, 120, 1);
}

DT_TEST(save_wave15, save_w15_15_1,
    "_ZN6CPools4SaveEv") {
    runCase(c, 121, 1);
}

DT_TEST(save_wave15, save_w15_15_2,
    "_ZN6CPools14SaveObjectPoolEv") {
    runCase(c, 122, 1);
}

DT_TEST(save_wave15, save_w15_15_3,
    "_ZN6CPools11SavePedPoolEv") {
    runCase(c, 123, 1);
}

DT_TEST(save_wave15, save_w15_15_4,
    "_ZN6CPools12SavePedTasksEv") {
    runCase(c, 124, 1);
}

DT_TEST(save_wave15, save_w15_15_5,
    "_ZN6CPools15SaveVehiclePoolEv") {
    runCase(c, 125, 1);
}

DT_TEST(save_wave15, save_w15_15_6,
    "_ZN12CPostEffects4LoadEv") {
    runCase(c, 126, 1);
}

DT_TEST(save_wave15, save_w15_15_7,
    "_ZN12CPostEffects4SaveEv") {
    runCase(c, 127, 1);
}

// Triage split: save_w15_16 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_16_0,
    "_ZN6CRadar4LoadEv") {
    runCase(c, 128, 1);
}

DT_TEST(save_wave15, save_w15_16_1,
    "_ZN6CRadar4SaveEv") {
    runCase(c, 129, 1);
}

DT_TEST(save_wave15, save_w15_16_2,
    "_ZN8CRestart4LoadEv") {
    runCase(c, 130, 1);
}

DT_TEST(save_wave15, save_w15_16_3,
    "_ZN8CRestart4SaveEv") {
    runCase(c, 131, 1);
}

DT_TEST(save_wave15, save_w15_16_4,
    "_ZN11CRoadBlocks21ClearScriptRoadBlocksEv") {
    runCase(c, 132, 1);
}

DT_TEST(save_wave15, save_w15_16_5,
    "_ZN14CRunningScript21CarInAreaCheckCommandEi") {
    runCase(c, 133, 1);
}

DT_TEST(save_wave15, save_w15_16_6,
    "_ZN14CRunningScript28CharInAngledAreaCheckCommandEi") {
    runCase(c, 134, 1);
}

DT_TEST(save_wave15, save_w15_16_7,
    "_ZN14CRunningScript22CharInAreaCheckCommandEi") {
    runCase(c, 135, 1);
}

// Triage split: save_w15_17 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_17_0,
    "_ZN14CRunningScript18DoDeatharrestCheckEv") {
    runCase(c, 136, 1);
}

DT_TEST(save_wave15, save_w15_17_1,
    "_ZN14CRunningScript29FlameInAngledAreaCheckCommandEi") {
    runCase(c, 137, 1);
}

DT_TEST(save_wave15, save_w15_17_2,
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski") {
    runCase(c, 138, 1);
}

DT_TEST(save_wave15, save_w15_17_3,
    "_ZN14CRunningScript16LocateCarCommandEi") {
    runCase(c, 139, 1);
}

DT_TEST(save_wave15, save_w15_17_4,
    "_ZN14CRunningScript20LocateCharCarCommandEi") {
    runCase(c, 140, 1);
}

DT_TEST(save_wave15, save_w15_17_5,
    "_ZN14CRunningScript21LocateCharCharCommandEi") {
    runCase(c, 141, 1);
}

DT_TEST(save_wave15, save_w15_17_6,
    "_ZN14CRunningScript17LocateCharCommandEi") {
    runCase(c, 142, 1);
}

DT_TEST(save_wave15, save_w15_17_7,
    "_ZN14CRunningScript23LocateCharObjectCommandEi") {
    runCase(c, 143, 1);
}

// Triage split: save_w15_18 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_18_0,
    "_ZN14CRunningScript19LocateObjectCommandEi") {
    runCase(c, 144, 1);
}

DT_TEST(save_wave15, save_w15_18_1,
    "_ZN14CRunningScript30ObjectInAngledAreaCheckCommandEi") {
    runCase(c, 145, 1);
}

DT_TEST(save_wave15, save_w15_18_2,
    "_ZN14CRunningScript24ObjectInAreaCheckCommandEi") {
    runCase(c, 146, 1);
}

DT_TEST(save_wave15, save_w15_18_3,
    "_ZN14CRunningScript7ProcessEv") {
    runCase(c, 147, 1);
}

DT_TEST(save_wave15, save_w15_18_4,
    "_ZN14CRunningScript18SetCharCoordinatesEP4CPedfffbb") {
    runCase(c, 148, 1);
}

DT_TEST(save_wave15, save_w15_18_5,
    "_ZN14CRunningScript18ShutdownThisScriptEv") {
    runCase(c, 149, 1);
}

DT_TEST(save_wave15, save_w15_18_6,
    "_ZN22CScriptResourceManager4LoadEv") {
    runCase(c, 150, 1);
}

DT_TEST(save_wave15, save_w15_18_7,
    "_ZN22CScriptResourceManager4SaveEv") {
    runCase(c, 151, 1);
}

// Triage split: save_w15_19 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_19_0,
    "_ZN18CScripted2dEffects19AddScripted2DEffectEf") {
    runCase(c, 152, 1);
}

DT_TEST(save_wave15, save_w15_19_1,
    "_ZN18CScripted2dEffects4InitEv") {
    runCase(c, 153, 1);
}

DT_TEST(save_wave15, save_w15_19_2,
    "_ZN18CScripted2dEffects4LoadEv") {
    runCase(c, 154, 1);
}

DT_TEST(save_wave15, save_w15_19_3,
    "_ZN18CScripted2dEffects4SaveEv") {
    runCase(c, 155, 1);
}

DT_TEST(save_wave15, save_w15_19_4,
    "_ZN19CScriptedEffectPair5FlushEv") {
    runCase(c, 156, 1);
}

DT_TEST(save_wave15, save_w15_19_5,
    "_ZN20CScriptedEffectPairs7AddPairERK19CScriptedEffectPair") {
    runCase(c, 157, 1);
}

DT_TEST(save_wave15, save_w15_19_6,
    "_ZN20CScriptedEffectPairs5FlushEv") {
    runCase(c, 158, 1);
}

DT_TEST(save_wave15, save_w15_19_7,
    "_ZN17CScriptsForBrains17AddNewScriptBrainEsstaaf") {
    runCase(c, 159, 1);
}

DT_TEST(save_wave15, save_w15_20,
    "_ZN17CScriptsForBrains35AddNewStreamedScriptBrainForCodeUseEsPca",
    "_ZN17CScriptsForBrains27CheckIfNewEntityNeedsScriptEP7CEntityaP13CPedGenerator",
    "_ZN17CScriptsForBrains41HasAttractorScriptBrainWithThisNameLoadedEPKc",
    "_ZN17CScriptsForBrains4InitEv",
    "_ZN17CScriptsForBrains34IsObjectWithinBrainActivationRangeEP7CObjectRK7CVector",
    "_ZN17CScriptsForBrains52MarkAttractorScriptBrainWithThisNameAsNoLongerNeededEPKc",
    "_ZN17CScriptsForBrains39RequestAttractorScriptBrainWithThisNameEPKc",
    "_ZN17CScriptsForBrains37StartAttractorScriptBrainWithThisNameEPKcP7CEntityh") {
    runCase(c, 160, 8);
}

// Triage split: save_w15_21 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_21_0,
    "_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityh") {
    runCase(c, 168, 1);
}

DT_TEST(save_wave15, save_w15_21_1,
    "_ZN17CScriptsForBrains36StartOrRequestNewStreamedScriptBrainEhP7CEntityah") {
    runCase(c, 169, 1);
}

DT_TEST(save_wave15, save_w15_21_2,
    "_ZN17CScriptsForBrains48StartOrRequestNewStreamedScriptBrainWithThisNameEPKcP7CEntitya") {
    runCase(c, 170, 1);
}

DT_TEST(save_wave15, save_w15_21_3,
    "_ZN17CScriptsForBrains31SwitchAllObjectBrainsWithThisIDEab") {
    runCase(c, 171, 1);
}

DT_TEST(save_wave15, save_w15_21_4,
    "_ZN10CSetPieces4LoadEv") {
    runCase(c, 172, 1);
}

DT_TEST(save_wave15, save_w15_21_5,
    "_ZN10CSetPieces4SaveEv") {
    runCase(c, 173, 1);
}

DT_TEST(save_wave15, save_w15_21_6,
    "_ZN9CShopping4LoadEv") {
    runCase(c, 174, 1);
}

DT_TEST(save_wave15, save_w15_21_7,
    "_ZN9CShopping4SaveEv") {
    runCase(c, 175, 1);
}

// Triage split: save_w15_22 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_22_0,
    "_ZN6CStats4LoadEv") {
    runCase(c, 176, 1);
}

DT_TEST(save_wave15, save_w15_22_1,
    "_ZN6CStats4SaveEv") {
    runCase(c, 177, 1);
}

DT_TEST(save_wave15, save_w15_22_2,
    "_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi") {
    runCase(c, 178, 1);
}

DT_TEST(save_wave15, save_w15_22_3,
    "_ZN16CStreamedScripts22StartNewStreamedScriptEi") {
    runCase(c, 179, 1);
}

DT_TEST(save_wave15, save_w15_22_4,
    "_ZN10CStreaming4LoadEv") {
    runCase(c, 180, 1);
}

DT_TEST(save_wave15, save_w15_22_5,
    "_ZN10CStreaming4SaveEv") {
    runCase(c, 181, 1);
}

DT_TEST(save_wave15, save_w15_22_6,
    "_ZN17CStuntJumpManager4LoadEv") {
    runCase(c, 182, 1);
}

DT_TEST(save_wave15, save_w15_22_7,
    "_ZN17CStuntJumpManager4SaveEv") {
    runCase(c, 183, 1);
}

// Triage split: save_w15_23 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_23_0,
    "_ZN11CTagManager4LoadEv") {
    runCase(c, 184, 1);
}

DT_TEST(save_wave15, save_w15_23_1,
    "_ZN11CTagManager4SaveEv") {
    runCase(c, 185, 1);
}

DT_TEST(save_wave15, save_w15_23_2,
    "_ZN5CTask9SerializeEv") {
    runCase(c, 186, 1);
}

DT_TEST(save_wave15, save_w15_23_3,
    "_ZN17CTheCarGenerators4LoadEv") {
    runCase(c, 187, 1);
}

DT_TEST(save_wave15, save_w15_23_4,
    "_ZN17CTheCarGenerators4SaveEv") {
    runCase(c, 188, 1);
}

DT_TEST(save_wave15, save_w15_23_5,
    "_ZN11CTheScripts19AddScriptCheckpointEfffffffi") {
    runCase(c, 189, 1);
}

DT_TEST(save_wave15, save_w15_23_6,
    "_ZN11CTheScripts21AddScriptEffectSystemEP10FxSystem_c") {
    runCase(c, 190, 1);
}

DT_TEST(save_wave15, save_w15_23_7,
    "_ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff") {
    runCase(c, 191, 1);
}

// Triage split: save_w15_24 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_24_0,
    "_ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_") {
    runCase(c, 192, 1);
}

DT_TEST(save_wave15, save_w15_24_1,
    "_ZN11CTheScripts31AddToWaitingForScriptBrainArrayEP7CEntitys") {
    runCase(c, 193, 1);
}

DT_TEST(save_wave15, save_w15_24_2,
    "_ZN11CTheScripts36AttachSearchlightToSearchlightObjectEiP7CObjectS1_S1_fff") {
    runCase(c, 194, 1);
}

DT_TEST(save_wave15, save_w15_24_3,
    "_ZN11CTheScripts17CleanUpThisObjectEP7CObject") {
    runCase(c, 195, 1);
}

DT_TEST(save_wave15, save_w15_24_4,
    "_ZN11CTheScripts14CleanUpThisPedEP4CPed") {
    runCase(c, 196, 1);
}

DT_TEST(save_wave15, save_w15_24_5,
    "_ZN11CTheScripts18CleanUpThisVehicleEP8CVehicle") {
    runCase(c, 197, 1);
}

DT_TEST(save_wave15, save_w15_24_6,
    "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity") {
    runCase(c, 198, 1);
}

DT_TEST(save_wave15, save_w15_24_7,
    "_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv") {
    runCase(c, 199, 1);
}

// Triage split: save_w15_25 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_25_0,
    "_ZN11CTheScripts28HighlightImportantAngledAreaEyfffffffff") {
    runCase(c, 200, 1);
}

DT_TEST(save_wave15, save_w15_25_1,
    "_ZN11CTheScripts22HighlightImportantAreaEyfffff") {
    runCase(c, 201, 1);
}

DT_TEST(save_wave15, save_w15_25_2,
    "_ZN11CTheScripts4InitEv") {
    runCase(c, 202, 1);
}

DT_TEST(save_wave15, save_w15_25_3,
    "_ZN11CTheScripts4LoadEv") {
    runCase(c, 203, 1);
}

DT_TEST(save_wave15, save_w15_25_4,
    "_ZN11CTheScripts9LoadAfterEv") {
    runCase(c, 204, 1);
}

DT_TEST(save_wave15, save_w15_25_5,
    "_ZN11CTheScripts31MoveSearchLightBetweenTwoPointsEifffffff") {
    runCase(c, 205, 1);
}

DT_TEST(save_wave15, save_w15_25_6,
    "_ZN11CTheScripts23MoveSearchLightToEntityEiP7CEntityf") {
    runCase(c, 206, 1);
}

DT_TEST(save_wave15, save_w15_25_7,
    "_ZN11CTheScripts29MoveSearchLightToPointAndStopEiffff") {
    runCase(c, 207, 1);
}

// Triage split: save_w15_26 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_26_0,
    "_ZN11CTheScripts7ProcessEv") {
    runCase(c, 208, 1);
}

DT_TEST(save_wave15, save_w15_26_1,
    "_ZN11CTheScripts22ProcessAllSearchLightsEv") {
    runCase(c, 209, 1);
}

DT_TEST(save_wave15, save_w15_26_2,
    "_ZN11CTheScripts33ProcessWaitingForScriptBrainArrayEv") {
    runCase(c, 210, 1);
}

DT_TEST(save_wave15, save_w15_26_3,
    "_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys") {
    runCase(c, 211, 1);
}

DT_TEST(save_wave15, save_w15_26_4,
    "_ZN11CTheScripts22RemoveScriptCheckpointEi") {
    runCase(c, 212, 1);
}

DT_TEST(save_wave15, save_w15_26_5,
    "_ZN11CTheScripts24RemoveScriptEffectSystemEi") {
    runCase(c, 213, 1);
}

DT_TEST(save_wave15, save_w15_26_6,
    "_ZN11CTheScripts23RemoveScriptSearchLightEi") {
    runCase(c, 214, 1);
}

DT_TEST(save_wave15, save_w15_26_7,
    "_ZN11CTheScripts29RemoveScriptTextureDictionaryEv") {
    runCase(c, 215, 1);
}

// Triage split: save_w15_27 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_27_0,
    "_ZN11CTheScripts13RemoveThisPedEP4CPed") {
    runCase(c, 216, 1);
}

DT_TEST(save_wave15, save_w15_27_1,
    "_ZN11CTheScripts4SaveEv") {
    runCase(c, 217, 1);
}

DT_TEST(save_wave15, save_w15_27_2,
    "_ZN11CTheScripts9SaveAfterEv") {
    runCase(c, 218, 1);
}

DT_TEST(save_wave15, save_w15_27_3,
    "_ZN11CTheScripts17UndoBuildingSwapsEv") {
    runCase(c, 219, 1);
}

DT_TEST(save_wave15, save_w15_27_4,
    "_ZN11CTheScripts30UndoEntityInvisibilitySettingsEv") {
    runCase(c, 220, 1);
}

DT_TEST(save_wave15, save_w15_27_5,
    "_ZN11CTheScripts19UpdateObjectIndicesEv") {
    runCase(c, 221, 1);
}

DT_TEST(save_wave15, save_w15_27_6,
    "_ZN9CTheZones4LoadEv") {
    runCase(c, 222, 1);
}

DT_TEST(save_wave15, save_w15_27_7,
    "_ZN9CTheZones4SaveEv") {
    runCase(c, 223, 1);
}

// Triage split: save_w15_28 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_28_0,
    "_ZN8CVehicle4LoadEv") {
    runCase(c, 224, 1);
}

DT_TEST(save_wave15, save_w15_28_1,
    "_ZN8CVehicle4SaveEv") {
    runCase(c, 225, 1);
}

DT_TEST(save_wave15, save_w15_28_2,
    "_ZN17CVehicleRecording30SaveOrRetrieveDataForThisFrameEv") {
    runCase(c, 226, 1);
}

DT_TEST(save_wave15, save_w15_28_3,
    "_ZN21CVehicleSaveStructure9ConstructEP8CVehicle") {
    runCase(c, 227, 1);
}

DT_TEST(save_wave15, save_w15_28_4,
    "_ZN21CVehicleSaveStructure7ExtractEP8CVehicle") {
    runCase(c, 228, 1);
}

DT_TEST(save_wave15, save_w15_28_5,
    "_ZN8C_PcSave16SetSaveDirectoryEPKc") {
    runCase(c, 229, 1);
}

DT_TEST(save_wave15, save_w15_28_6,
    "_ZN10SaveScreen19SaveScreenSelection8SaveDoneEPv") {
    runCase(c, 230, 1);
}

DT_TEST(save_wave15, save_w15_28_7,
    "_Z18IsSaveGameForPausev") {
    runCase(c, 231, 1);
}

// Triage split: save_w15_29 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_29_0,
    "_Z27LIB_GameServiceSaveSnapshotPKcS0_PKhii") {
    runCase(c, 232, 1);
}

DT_TEST(save_wave15, save_w15_29_1,
    "_Z26LIB_GameServiceSaveToCloudPKhm") {
    runCase(c, 233, 1);
}

DT_TEST(save_wave15, save_w15_29_2,
    "_Z17LoadMissionScripti") {
    runCase(c, 234, 1);
}

DT_TEST(save_wave15, save_w15_29_3,
    "_Z21NewCloudSaveAvailablei") {
    runCase(c, 235, 1);
}

DT_TEST(save_wave15, save_w15_29_4,
    "_Z14SaveCheckpointPKci") {
    runCase(c, 236, 1);
}

DT_TEST(save_wave15, save_w15_29_5,
    "_Z16SaveGameForPause10eSaveTypesPc") {
    runCase(c, 237, 1);
}

DT_TEST(save_wave15, save_w15_29_6,
    "_Z15SaveGameToCloudjPKcj") {
    runCase(c, 238, 1);
}

DT_TEST(save_wave15, save_w15_29_7,
    "_Z29WarGameService_SaveScreenshotPKhi") {
    runCase(c, 239, 1);
}

// Triage split: save_w15_30 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_30_0,
    "_Z27WarGameService_SaveSnapshotPKcS0_PKhii") {
    runCase(c, 240, 1);
}

DT_TEST(save_wave15, save_w15_30_1,
    "_Z26WarGameService_SaveToCloudPKhi") {
    runCase(c, 241, 1);
}

DT_TEST(save_wave15, save_w15_30_2,
    "_ZN23CAEPedSpeechAudioEntity23CanWePlayScriptedSpeechEv") {
    runCase(c, 242, 1);
}

DT_TEST(save_wave15, save_w15_30_3,
    "_ZN20CAEScriptAudioEntity22PlayLoadedMissionAudioEh") {
    runCase(c, 243, 1);
}

DT_TEST(save_wave15, save_w15_30_4,
    "_ZN20CAEScriptAudioEntity20PlayMissionBankSoundEtR7CVectorP9CPhysicalshhfff") {
    runCase(c, 244, 1);
}

DT_TEST(save_wave15, save_w15_30_5,
    "_ZN20CAEScriptAudioEntity22PlayResidentSoundEventEssstR7CVectorP9CPhysicalffsf") {
    runCase(c, 245, 1);
}

DT_TEST(save_wave15, save_w15_30_6,
    "_ZN20CAEScriptAudioEntity19PreloadMissionAudioEhi") {
    runCase(c, 246, 1);
}

DT_TEST(save_wave15, save_w15_30_7,
    "_ZN11CFileLoader17SaveTexDictionaryEP15RwTexDictionaryPKc") {
    runCase(c, 247, 1);
}

// Triage split: save_w15_31 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_31_0,
    "_ZN19CGenericGameStorage19CheckDataNotCorruptEiPc") {
    runCase(c, 248, 1);
}

DT_TEST(save_wave15, save_w15_31_1,
    "_ZN19CGenericGameStorage18CheckSlotDataValidEib") {
    runCase(c, 249, 1);
}

DT_TEST(save_wave15, save_w15_31_2,
    "_ZN19CGenericGameStorage11GenericLoadERb") {
    runCase(c, 250, 1);
}

DT_TEST(save_wave15, save_w15_31_3,
    "_ZN19CGenericGameStorage11GenericSaveEi") {
    runCase(c, 251, 1);
}

DT_TEST(save_wave15, save_w15_31_4,
    "_ZN19CGenericGameStorage18OpenFileForReadingEPcj") {
    runCase(c, 252, 1);
}

DT_TEST(save_wave15, save_w15_31_5,
    "_ZN19CGenericGameStorage18OpenFileForWritingEv") {
    runCase(c, 253, 1);
}

DT_TEST(save_wave15, save_w15_31_6,
    "_ZN11CPlayerInfo4LoadEv") {
    runCase(c, 254, 1);
}

DT_TEST(save_wave15, save_w15_31_7,
    "_ZN11CPlayerInfo4SaveEv") {
    runCase(c, 255, 1);
}

// Triage split: save_w15_32 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_32_0,
    "_ZN24CPlayerInfoSaveStructure9ConstructEP11CPlayerInfo") {
    runCase(c, 256, 1);
}

DT_TEST(save_wave15, save_w15_32_1,
    "_ZN24CPlayerInfoSaveStructure7ExtractEP11CPlayerInfo") {
    runCase(c, 257, 1);
}

DT_TEST(save_wave15, save_w15_32_2,
    "_ZN10CPlayerPed4LoadEv") {
    runCase(c, 258, 1);
}

DT_TEST(save_wave15, save_w15_32_3,
    "_ZN10CPlayerPed4SaveEv") {
    runCase(c, 259, 1);
}

DT_TEST(save_wave15, save_w15_32_4,
    "_ZN27CPlayerPedDataSaveStructure9ConstructEP14CPlayerPedData") {
    runCase(c, 260, 1);
}

DT_TEST(save_wave15, save_w15_32_5,
    "_ZN27CPlayerPedDataSaveStructure7ExtractEP14CPlayerPedData") {
    runCase(c, 261, 1);
}

DT_TEST(save_wave15, save_w15_32_6,
    "_ZN14CRunningScript21PlayAnimScriptCommandEi") {
    runCase(c, 262, 1);
}

DT_TEST(save_wave15, save_w15_32_7,
    "_ZN14CRunningScript20ProcessCommands0To99Ei") {
    runCase(c, 263, 1);
}

// Triage split: save_w15_33 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_33_0,
    "_ZN14CRunningScript25ProcessCommands1000To1099Ei") {
    runCase(c, 264, 1);
}

DT_TEST(save_wave15, save_w15_33_1,
    "_ZN14CRunningScript23ProcessCommands100To199Ei") {
    runCase(c, 265, 1);
}

DT_TEST(save_wave15, save_w15_33_2,
    "_ZN14CRunningScript25ProcessCommands1100To1199Ei") {
    runCase(c, 266, 1);
}

DT_TEST(save_wave15, save_w15_33_3,
    "_ZN14CRunningScript25ProcessCommands1200To1299Ei") {
    runCase(c, 267, 1);
}

DT_TEST(save_wave15, save_w15_33_4,
    "_ZN14CRunningScript25ProcessCommands1300To1399Ei") {
    runCase(c, 268, 1);
}

DT_TEST(save_wave15, save_w15_33_5,
    "_ZN14CRunningScript25ProcessCommands1400To1499Ei") {
    runCase(c, 269, 1);
}

DT_TEST(save_wave15, save_w15_33_6,
    "_ZN14CRunningScript25ProcessCommands1500To1599Ei") {
    runCase(c, 270, 1);
}

DT_TEST(save_wave15, save_w15_33_7,
    "_ZN14CRunningScript25ProcessCommands1600To1699Ei") {
    runCase(c, 271, 1);
}

// Triage split: save_w15_34 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_34_0,
    "_ZN14CRunningScript25ProcessCommands1700To1799Ei") {
    runCase(c, 272, 1);
}

DT_TEST(save_wave15, save_w15_34_1,
    "_ZN14CRunningScript25ProcessCommands1800To1899Ei") {
    runCase(c, 273, 1);
}

DT_TEST(save_wave15, save_w15_34_2,
    "_ZN14CRunningScript25ProcessCommands1900To1999Ei") {
    runCase(c, 274, 1);
}

DT_TEST(save_wave15, save_w15_34_3,
    "_ZN14CRunningScript25ProcessCommands2000To2099Ei") {
    runCase(c, 275, 1);
}

DT_TEST(save_wave15, save_w15_34_4,
    "_ZN14CRunningScript23ProcessCommands200To299Ei") {
    runCase(c, 276, 1);
}

DT_TEST(save_wave15, save_w15_34_5,
    "_ZN14CRunningScript25ProcessCommands2100To2199Ei") {
    runCase(c, 277, 1);
}

DT_TEST(save_wave15, save_w15_34_6,
    "_ZN14CRunningScript25ProcessCommands2200To2299Ei") {
    runCase(c, 278, 1);
}

DT_TEST(save_wave15, save_w15_34_7,
    "_ZN14CRunningScript25ProcessCommands2300To2399Ei") {
    runCase(c, 279, 1);
}

// Triage split: save_w15_35 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_35_0,
    "_ZN14CRunningScript25ProcessCommands2400To2499Ei") {
    runCase(c, 280, 1);
}

DT_TEST(save_wave15, save_w15_35_1,
    "_ZN14CRunningScript25ProcessCommands2500To2599Ei") {
    runCase(c, 281, 1);
}

DT_TEST(save_wave15, save_w15_35_2,
    "_ZN14CRunningScript25ProcessCommands2600To2699Ei") {
    runCase(c, 282, 1);
}

DT_TEST(save_wave15, save_w15_35_3,
    "_ZN14CRunningScript23ProcessCommands300To399Ei") {
    runCase(c, 283, 1);
}

DT_TEST(save_wave15, save_w15_35_4,
    "_ZN14CRunningScript23ProcessCommands400To499Ei") {
    runCase(c, 284, 1);
}

DT_TEST(save_wave15, save_w15_35_5,
    "_ZN14CRunningScript23ProcessCommands500To599Ei") {
    runCase(c, 285, 1);
}

DT_TEST(save_wave15, save_w15_35_6,
    "_ZN14CRunningScript23ProcessCommands600To699Ei") {
    runCase(c, 286, 1);
}

DT_TEST(save_wave15, save_w15_35_7,
    "_ZN14CRunningScript23ProcessCommands700To799Ei") {
    runCase(c, 287, 1);
}

// Triage split: save_w15_36 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_36_0,
    "_ZN14CRunningScript23ProcessCommands800To899Ei") {
    runCase(c, 288, 1);
}

DT_TEST(save_wave15, save_w15_36_1,
    "_ZN14CRunningScript23ProcessCommands900To999Ei") {
    runCase(c, 289, 1);
}

DT_TEST(save_wave15, save_w15_36_2,
    "_ZN14CRunningScript17ProcessOneCommandEv") {
    runCase(c, 290, 1);
}

DT_TEST(save_wave15, save_w15_36_3,
    "_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami") {
    runCase(c, 291, 1);
}

DT_TEST(save_wave15, save_w15_36_4,
    "_ZN16CStreamedScripts22ReadStreamedScriptDataEv") {
    runCase(c, 292, 1);
}

DT_TEST(save_wave15, save_w15_36_5,
    "_ZN11CTheScripts21DrawDebugAngledSquareEffffffff") {
    runCase(c, 293, 1);
}

DT_TEST(save_wave15, save_w15_36_6,
    "_ZN11CTheScripts15DrawDebugSquareEffff") {
    runCase(c, 294, 1);
}

DT_TEST(save_wave15, save_w15_36_7,
    "_ZN11CTheScripts17DrawScriptSpheresEv") {
    runCase(c, 295, 1);
}

// Triage split: save_w15_37 was crash/fail as a group; one
// entry per case so a crash blocks only itself.

DT_TEST(save_wave15, save_w15_37_0,
    "_ZN11CTheScripts30DrawScriptSpritesAndRectanglesEh") {
    runCase(c, 296, 1);
}

DT_TEST(save_wave15, save_w15_37_1,
    "_ZN11CTheScripts21RenderAllSearchLightsEv") {
    runCase(c, 297, 1);
}

DT_TEST(save_wave15, save_w15_37_2,
    "_ZN11CTheScripts14StartNewScriptEPh") {
    runCase(c, 298, 1);
}

DT_TEST(save_wave15, save_w15_37_3,
    "_ZN11CTheScripts14StartNewScriptEPht") {
    runCase(c, 299, 1);
}

DT_TEST(save_wave15, save_w15_37_4,
    "_ZN11CTheScripts15StartTestScriptEv") {
    runCase(c, 300, 1);
}

DT_TEST(save_wave15, save_w15_37_5,
    "_ZN8C_PcSave10DeleteSlotEa") {
    runCase(c, 301, 1);
}

DT_TEST(save_wave15, save_w15_37_6,
    "_ZN8C_PcSave16PopulateSlotInfoEv") {
    runCase(c, 302, 1);
}

DT_TEST(save_wave15, save_w15_37_7,
    "_ZN8C_PcSave8SaveSlotEab") {
    runCase(c, 303, 1);
}

DT_TEST(save_wave15, save_w15_38,
    "_ZN15CloudWaitScreen8SaveDoneEPv") {
    runCase(c, 304, 1);
}

// ---- Triage r16 _v variants (never-pass at HEAD 0ee1050) ----
// Bounded tuples + enriched seeding (see runEntry variant
// flag). A _v pass verifies the bounded/seeded domain only;
// residual divergence on the original tuples stays labelled
// in the triage report, not hidden.
DT_TEST(save_wave15, save_w15_0_6_v,
    "_ZN20CScriptedEffectPairsC1Ev") {
    runCase(c, 6, 1, true);
}

DT_TEST(save_wave15, save_w15_0_7_v,
    "_ZN20CScriptedEffectPairsC2Ev") {
    runCase(c, 7, 1, true);
}

DT_TEST(save_wave15, save_w15_2_2_v,
    "_ZN20CAEScriptAudioEntity28GetMissionAudioLoadingStatusEh") {
    runCase(c, 18, 1, true);
}

DT_TEST(save_wave15, save_w15_2_5_v,
    "_ZN19CGenericGameStorage9CloseFileEv") {
    runCase(c, 21, 1, true);
}

DT_TEST(save_wave15, save_w15_2_7_v,
    "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressS0_PfPb") {
    runCase(c, 23, 1, true);
}

DT_TEST(save_wave15, save_w15_3_2_v,
    "_ZN14CRunningScript22ScriptTaskPickUpObjectEi") {
    runCase(c, 26, 1, true);
}

DT_TEST(save_wave15, save_w15_3_4_v,
    "_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect") {
    runCase(c, 28, 1, true);
}

DT_TEST(save_wave15, save_w15_4_2_v,
    "_ZN11CTheScripts12IsPedStoppedEP4CPed") {
    runCase(c, 34, 1, true);
}

DT_TEST(save_wave15, save_w15_4_7_v,
    "_ZN11CTheScripts32ScriptAttachAnimGroupToCharModelEiPc") {
    runCase(c, 39, 1, true);
}

DT_TEST(save_wave15, save_w15_5_0_v,
    "_ZN11CTheScripts25ScriptConnectLodsFunctionEii") {
    runCase(c, 40, 1, true);
}

DT_TEST(save_wave15, save_w15_5_1_v,
    "_ZN11CTheScripts19ScriptDebugCircle2DEffffi") {
    runCase(c, 41, 1, true);
}

DT_TEST(save_wave15, save_w15_7_4_v,
    "_ZN11CAutomobile4LoadEv") {
    runCase(c, 60, 1, true);
}

DT_TEST(save_wave15, save_w15_7_5_v,
    "_ZN11CAutomobile4SaveEv") {
    runCase(c, 61, 1, true);
}

DT_TEST(save_wave15, save_w15_7_6_v,
    "_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh") {
    runCase(c, 62, 1, true);
}

DT_TEST(save_wave15, save_w15_7_7_v,
    "_ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector") {
    runCase(c, 63, 1, true);
}

DT_TEST(save_wave15, save_w15_8_0_v,
    "_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh") {
    runCase(c, 64, 1, true);
}

DT_TEST(save_wave15, save_w15_8_1_v,
    "_ZN19CDecisionMakerTypes4LoadEv") {
    runCase(c, 65, 1, true);
}

DT_TEST(save_wave15, save_w15_8_2_v,
    "_ZN19CDecisionMakerTypes4SaveEv") {
    runCase(c, 66, 1, true);
}

DT_TEST(save_wave15, save_w15_8_3_v,
    "_ZN17CEntryExitManager4LoadEv") {
    runCase(c, 67, 1, true);
}

DT_TEST(save_wave15, save_w15_8_4_v,
    "_ZN17CEntryExitManager4SaveEv") {
    runCase(c, 68, 1, true);
}

DT_TEST(save_wave15, save_w15_8_5_v,
    "_ZN13CEventHandler28ComputeScriptCommandResponseEP6CEventP5CTaskS3_") {
    runCase(c, 69, 1, true);
}

DT_TEST(save_wave15, save_w15_8_6_v,
    "_ZN12CFireManager15StartScriptFireERK7CVectorP7CEntityfhai") {
    runCase(c, 70, 1, true);
}

DT_TEST(save_wave15, save_w15_10_2_v,
    "_ZN19CGenericGameStorage34DoGameSpecificStuffAfterSucessLoadEv") {
    runCase(c, 82, 1, true);
}

DT_TEST(save_wave15, save_w15_10_3_v,
    "_ZN19CGenericGameStorage29DoGameSpecificStuffBeforeSaveEv") {
    runCase(c, 83, 1, true);
}

DT_TEST(save_wave15, save_w15_10_4_v,
    "_ZN9CIplStore4LoadEv") {
    runCase(c, 84, 1, true);
}

DT_TEST(save_wave15, save_w15_10_5_v,
    "_ZN9CIplStore4SaveEv") {
    runCase(c, 85, 1, true);
}

DT_TEST(save_wave15, save_w15_11_2_v,
    "_ZN15CMissionCleanup7ProcessEv") {
    runCase(c, 90, 1, true);
}

DT_TEST(save_wave15, save_w15_11_4_v,
    "_ZN7CObject4LoadEv") {
    runCase(c, 92, 1, true);
}

DT_TEST(save_wave15, save_w15_11_5_v,
    "_ZN7CObject4SaveEv") {
    runCase(c, 93, 1, true);
}

DT_TEST(save_wave15, save_w15_11_6_v,
    "_ZN20CObjectSaveStructure9ConstructEP7CObject") {
    runCase(c, 94, 1, true);
}

DT_TEST(save_wave15, save_w15_11_7_v,
    "_ZN20CObjectSaveStructure7ExtractEP7CObject") {
    runCase(c, 95, 1, true);
}

DT_TEST(save_wave15, save_w15_12_0_v,
    "_ZN14COnscreenTimer4LoadEv") {
    runCase(c, 96, 1, true);
}

DT_TEST(save_wave15, save_w15_12_1_v,
    "_ZN14COnscreenTimer4SaveEv") {
    runCase(c, 97, 1, true);
}

DT_TEST(save_wave15, save_w15_12_2_v,
    "_ZN4CPad14CheckPointSaveEv") {
    runCase(c, 98, 1, true);
}

DT_TEST(save_wave15, save_w15_12_4_v,
    "_ZN9CPathFind4LoadEv") {
    runCase(c, 100, 1, true);
}

DT_TEST(save_wave15, save_w15_12_5_v,
    "_ZN9CPathFind4SaveEv") {
    runCase(c, 101, 1, true);
}

DT_TEST(save_wave15, save_w15_12_6_v,
    "_ZN4CPed4LoadEv") {
    runCase(c, 102, 1, true);
}

DT_TEST(save_wave15, save_w15_12_7_v,
    "_ZN4CPed4SaveEv") {
    runCase(c, 103, 1, true);
}

DT_TEST(save_wave15, save_w15_13_3_v,
    "_ZN16CPedIntelligence4SaveEv") {
    runCase(c, 107, 1, true);
}

DT_TEST(save_wave15, save_w15_13_5_v,
    "_ZN17CPedSaveStructure7ExtractEP4CPed") {
    runCase(c, 109, 1, true);
}

DT_TEST(save_wave15, save_w15_13_6_v,
    "_ZN22CPedScriptedTaskRecord4LoadEv") {
    runCase(c, 110, 1, true);
}

DT_TEST(save_wave15, save_w15_14_0_v,
    "_ZN8CPedType4LoadEv") {
    runCase(c, 112, 1, true);
}

DT_TEST(save_wave15, save_w15_14_1_v,
    "_ZN8CPedType4SaveEv") {
    runCase(c, 113, 1, true);
}

DT_TEST(save_wave15, save_w15_14_4_v,
    "_ZN6CPools4LoadEv") {
    runCase(c, 116, 1, true);
}

DT_TEST(save_wave15, save_w15_15_0_v,
    "_ZN6CPools15LoadVehiclePoolEv") {
    runCase(c, 120, 1, true);
}

DT_TEST(save_wave15, save_w15_15_1_v,
    "_ZN6CPools4SaveEv") {
    runCase(c, 121, 1, true);
}

DT_TEST(save_wave15, save_w15_15_2_v,
    "_ZN6CPools14SaveObjectPoolEv") {
    runCase(c, 122, 1, true);
}

DT_TEST(save_wave15, save_w15_15_3_v,
    "_ZN6CPools11SavePedPoolEv") {
    runCase(c, 123, 1, true);
}

DT_TEST(save_wave15, save_w15_15_4_v,
    "_ZN6CPools12SavePedTasksEv") {
    runCase(c, 124, 1, true);
}

DT_TEST(save_wave15, save_w15_15_5_v,
    "_ZN6CPools15SaveVehiclePoolEv") {
    runCase(c, 125, 1, true);
}

DT_TEST(save_wave15, save_w15_15_7_v,
    "_ZN12CPostEffects4SaveEv") {
    runCase(c, 127, 1, true);
}

DT_TEST(save_wave15, save_w15_16_5_v,
    "_ZN14CRunningScript21CarInAreaCheckCommandEi") {
    runCase(c, 133, 1, true);
}

DT_TEST(save_wave15, save_w15_16_6_v,
    "_ZN14CRunningScript28CharInAngledAreaCheckCommandEi") {
    runCase(c, 134, 1, true);
}

DT_TEST(save_wave15, save_w15_16_7_v,
    "_ZN14CRunningScript22CharInAreaCheckCommandEi") {
    runCase(c, 135, 1, true);
}

DT_TEST(save_wave15, save_w15_17_2_v,
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski") {
    runCase(c, 138, 1, true);
}

DT_TEST(save_wave15, save_w15_17_3_v,
    "_ZN14CRunningScript16LocateCarCommandEi") {
    runCase(c, 139, 1, true);
}

DT_TEST(save_wave15, save_w15_17_4_v,
    "_ZN14CRunningScript20LocateCharCarCommandEi") {
    runCase(c, 140, 1, true);
}

DT_TEST(save_wave15, save_w15_17_5_v,
    "_ZN14CRunningScript21LocateCharCharCommandEi") {
    runCase(c, 141, 1, true);
}

DT_TEST(save_wave15, save_w15_17_6_v,
    "_ZN14CRunningScript17LocateCharCommandEi") {
    runCase(c, 142, 1, true);
}

DT_TEST(save_wave15, save_w15_17_7_v,
    "_ZN14CRunningScript23LocateCharObjectCommandEi") {
    runCase(c, 143, 1, true);
}

DT_TEST(save_wave15, save_w15_18_0_v,
    "_ZN14CRunningScript19LocateObjectCommandEi") {
    runCase(c, 144, 1, true);
}

DT_TEST(save_wave15, save_w15_18_1_v,
    "_ZN14CRunningScript30ObjectInAngledAreaCheckCommandEi") {
    runCase(c, 145, 1, true);
}

DT_TEST(save_wave15, save_w15_18_2_v,
    "_ZN14CRunningScript24ObjectInAreaCheckCommandEi") {
    runCase(c, 146, 1, true);
}

DT_TEST(save_wave15, save_w15_18_4_v,
    "_ZN14CRunningScript18SetCharCoordinatesEP4CPedfffbb") {
    runCase(c, 148, 1, true);
}

DT_TEST(save_wave15, save_w15_18_5_v,
    "_ZN14CRunningScript18ShutdownThisScriptEv") {
    runCase(c, 149, 1, true);
}

DT_TEST(save_wave15, save_w15_18_6_v,
    "_ZN22CScriptResourceManager4LoadEv") {
    runCase(c, 150, 1, true);
}

DT_TEST(save_wave15, save_w15_19_6_v,
    "_ZN20CScriptedEffectPairs5FlushEv") {
    runCase(c, 158, 1, true);
}

DT_TEST(save_wave15, save_w15_21_0_v,
    "_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityh") {
    runCase(c, 168, 1, true);
}

DT_TEST(save_wave15, save_w15_21_1_v,
    "_ZN17CScriptsForBrains36StartOrRequestNewStreamedScriptBrainEhP7CEntityah") {
    runCase(c, 169, 1, true);
}

DT_TEST(save_wave15, save_w15_22_2_v,
    "_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi") {
    runCase(c, 178, 1, true);
}

DT_TEST(save_wave15, save_w15_22_3_v,
    "_ZN16CStreamedScripts22StartNewStreamedScriptEi") {
    runCase(c, 179, 1, true);
}

DT_TEST(save_wave15, save_w15_22_7_v,
    "_ZN17CStuntJumpManager4SaveEv") {
    runCase(c, 183, 1, true);
}

DT_TEST(save_wave15, save_w15_23_5_v,
    "_ZN11CTheScripts19AddScriptCheckpointEfffffffi") {
    runCase(c, 189, 1, true);
}

DT_TEST(save_wave15, save_w15_23_7_v,
    "_ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff") {
    runCase(c, 191, 1, true);
}

DT_TEST(save_wave15, save_w15_24_0_v,
    "_ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_") {
    runCase(c, 192, 1, true);
}

DT_TEST(save_wave15, save_w15_24_1_v,
    "_ZN11CTheScripts31AddToWaitingForScriptBrainArrayEP7CEntitys") {
    runCase(c, 193, 1, true);
}

DT_TEST(save_wave15, save_w15_24_6_v,
    "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity") {
    runCase(c, 198, 1, true);
}

DT_TEST(save_wave15, save_w15_24_7_v,
    "_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv") {
    runCase(c, 199, 1, true);
}

DT_TEST(save_wave15, save_w15_25_0_v,
    "_ZN11CTheScripts28HighlightImportantAngledAreaEyfffffffff") {
    runCase(c, 200, 1, true);
}

DT_TEST(save_wave15, save_w15_25_1_v,
    "_ZN11CTheScripts22HighlightImportantAreaEyfffff") {
    runCase(c, 201, 1, true);
}

DT_TEST(save_wave15, save_w15_25_2_v,
    "_ZN11CTheScripts4InitEv") {
    runCase(c, 202, 1, true);
}

DT_TEST(save_wave15, save_w15_25_3_v,
    "_ZN11CTheScripts4LoadEv") {
    runCase(c, 203, 1, true);
}

DT_TEST(save_wave15, save_w15_26_0_v,
    "_ZN11CTheScripts7ProcessEv") {
    runCase(c, 208, 1, true);
}

DT_TEST(save_wave15, save_w15_26_7_v,
    "_ZN11CTheScripts29RemoveScriptTextureDictionaryEv") {
    runCase(c, 215, 1, true);
}

DT_TEST(save_wave15, save_w15_27_0_v,
    "_ZN11CTheScripts13RemoveThisPedEP4CPed") {
    runCase(c, 216, 1, true);
}

DT_TEST(save_wave15, save_w15_27_1_v,
    "_ZN11CTheScripts4SaveEv") {
    runCase(c, 217, 1, true);
}

DT_TEST(save_wave15, save_w15_27_3_v,
    "_ZN11CTheScripts17UndoBuildingSwapsEv") {
    runCase(c, 219, 1, true);
}

DT_TEST(save_wave15, save_w15_28_0_v,
    "_ZN8CVehicle4LoadEv") {
    runCase(c, 224, 1, true);
}

DT_TEST(save_wave15, save_w15_28_1_v,
    "_ZN8CVehicle4SaveEv") {
    runCase(c, 225, 1, true);
}

DT_TEST(save_wave15, save_w15_28_3_v,
    "_ZN21CVehicleSaveStructure9ConstructEP8CVehicle") {
    runCase(c, 227, 1, true);
}

DT_TEST(save_wave15, save_w15_28_4_v,
    "_ZN21CVehicleSaveStructure7ExtractEP8CVehicle") {
    runCase(c, 228, 1, true);
}

DT_TEST(save_wave15, save_w15_29_0_v,
    "_Z27LIB_GameServiceSaveSnapshotPKcS0_PKhii") {
    runCase(c, 232, 1, true);
}

DT_TEST(save_wave15, save_w15_29_1_v,
    "_Z26LIB_GameServiceSaveToCloudPKhm") {
    runCase(c, 233, 1, true);
}

DT_TEST(save_wave15, save_w15_29_2_v,
    "_Z17LoadMissionScripti") {
    runCase(c, 234, 1, true);
}

DT_TEST(save_wave15, save_w15_29_7_v,
    "_Z29WarGameService_SaveScreenshotPKhi") {
    runCase(c, 239, 1, true);
}

DT_TEST(save_wave15, save_w15_30_0_v,
    "_Z27WarGameService_SaveSnapshotPKcS0_PKhii") {
    runCase(c, 240, 1, true);
}

DT_TEST(save_wave15, save_w15_30_1_v,
    "_Z26WarGameService_SaveToCloudPKhi") {
    runCase(c, 241, 1, true);
}

DT_TEST(save_wave15, save_w15_30_3_v,
    "_ZN20CAEScriptAudioEntity22PlayLoadedMissionAudioEh") {
    runCase(c, 243, 1, true);
}

DT_TEST(save_wave15, save_w15_30_4_v,
    "_ZN20CAEScriptAudioEntity20PlayMissionBankSoundEtR7CVectorP9CPhysicalshhfff") {
    runCase(c, 244, 1, true);
}

DT_TEST(save_wave15, save_w15_30_5_v,
    "_ZN20CAEScriptAudioEntity22PlayResidentSoundEventEssstR7CVectorP9CPhysicalffsf") {
    runCase(c, 245, 1, true);
}

DT_TEST(save_wave15, save_w15_30_7_v,
    "_ZN11CFileLoader17SaveTexDictionaryEP15RwTexDictionaryPKc") {
    runCase(c, 247, 1, true);
}

DT_TEST(save_wave15, save_w15_31_0_v,
    "_ZN19CGenericGameStorage19CheckDataNotCorruptEiPc") {
    runCase(c, 248, 1, true);
}

DT_TEST(save_wave15, save_w15_31_2_v,
    "_ZN19CGenericGameStorage11GenericLoadERb") {
    runCase(c, 250, 1, true);
}

DT_TEST(save_wave15, save_w15_31_7_v,
    "_ZN11CPlayerInfo4SaveEv") {
    runCase(c, 255, 1, true);
}

DT_TEST(save_wave15, save_w15_32_2_v,
    "_ZN10CPlayerPed4LoadEv") {
    runCase(c, 258, 1, true);
}

DT_TEST(save_wave15, save_w15_32_3_v,
    "_ZN10CPlayerPed4SaveEv") {
    runCase(c, 259, 1, true);
}

DT_TEST(save_wave15, save_w15_32_4_v,
    "_ZN27CPlayerPedDataSaveStructure9ConstructEP14CPlayerPedData") {
    runCase(c, 260, 1, true);
}

DT_TEST(save_wave15, save_w15_32_5_v,
    "_ZN27CPlayerPedDataSaveStructure7ExtractEP14CPlayerPedData") {
    runCase(c, 261, 1, true);
}

DT_TEST(save_wave15, save_w15_32_6_v,
    "_ZN14CRunningScript21PlayAnimScriptCommandEi") {
    runCase(c, 262, 1, true);
}

DT_TEST(save_wave15, save_w15_36_3_v,
    "_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami") {
    runCase(c, 291, 1, true);
}

DT_TEST(save_wave15, save_w15_36_5_v,
    "_ZN11CTheScripts21DrawDebugAngledSquareEffffffff") {
    runCase(c, 293, 1, true);
}

DT_TEST(save_wave15, save_w15_36_6_v,
    "_ZN11CTheScripts15DrawDebugSquareEffff") {
    runCase(c, 294, 1, true);
}

DT_TEST(save_wave15, save_w15_37_2_v,
    "_ZN11CTheScripts14StartNewScriptEPh") {
    runCase(c, 298, 1, true);
}

DT_TEST(save_wave15, save_w15_37_4_v,
    "_ZN11CTheScripts15StartTestScriptEv") {
    runCase(c, 300, 1, true);
}

DT_TEST(save_wave15, save_w15_37_5_v,
    "_ZN8C_PcSave10DeleteSlotEa") {
    runCase(c, 301, 1, true);
}

DT_TEST(save_wave15, save_w15_37_6_v,
    "_ZN8C_PcSave16PopulateSlotInfoEv") {
    runCase(c, 302, 1, true);
}

DT_TEST(save_wave15, save_w15_37_7_v,
    "_ZN8C_PcSave8SaveSlotEab") {
    runCase(c, 303, 1, true);
}

// Triage r19 _w (mode 2): source-observed seeding only;
// see g_mode comment. Domains are bounded (empty pools /
// sentinel tables / handle 0 / empty mission-audio slots /
// all-fires-protected) and labelled as such in the report.

DT_TEST(save_wave15, save_w15_2_2_w,
    "_ZN20CAEScriptAudioEntity28GetMissionAudioLoadingStatusEh") {
    runCase(c, 18, 1, 2);
}

DT_TEST(save_wave15, save_w15_2_5_w,
    "_ZN19CGenericGameStorage9CloseFileEv") {
    runCase(c, 21, 1, 2);
}

DT_TEST(save_wave15, save_w15_2_7_w,
    "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressS0_PfPb") {
    runCase(c, 23, 1, 2);
}

DT_TEST(save_wave15, save_w15_3_2_w,
    "_ZN14CRunningScript22ScriptTaskPickUpObjectEi") {
    runCase(c, 26, 1, 2);
}

DT_TEST(save_wave15, save_w15_4_2_w,
    "_ZN11CTheScripts12IsPedStoppedEP4CPed") {
    runCase(c, 34, 1, 2);
}

DT_TEST(save_wave15, save_w15_5_0_w,
    "_ZN11CTheScripts25ScriptConnectLodsFunctionEii") {
    runCase(c, 40, 1, 2);
}

DT_TEST(save_wave15, save_w15_7_4_w,
    "_ZN11CAutomobile4LoadEv") {
    runCase(c, 60, 1, 2);
}

DT_TEST(save_wave15, save_w15_7_5_w,
    "_ZN11CAutomobile4SaveEv") {
    runCase(c, 61, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_0_w,
    "_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh") {
    runCase(c, 64, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_1_w,
    "_ZN19CDecisionMakerTypes4LoadEv") {
    runCase(c, 65, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_2_w,
    "_ZN19CDecisionMakerTypes4SaveEv") {
    runCase(c, 66, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_3_w,
    "_ZN17CEntryExitManager4LoadEv") {
    runCase(c, 67, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_4_w,
    "_ZN17CEntryExitManager4SaveEv") {
    runCase(c, 68, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_5_w,
    "_ZN13CEventHandler28ComputeScriptCommandResponseEP6CEventP5CTaskS3_") {
    runCase(c, 69, 1, 2);
}

DT_TEST(save_wave15, save_w15_8_6_w,
    "_ZN12CFireManager15StartScriptFireERK7CVectorP7CEntityfhai") {
    runCase(c, 70, 1, 2);
}

DT_TEST(save_wave15, save_w15_11_5_w,
    "_ZN7CObject4SaveEv") {
    runCase(c, 93, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_0_w,
    "_ZN14COnscreenTimer4LoadEv") {
    runCase(c, 96, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_1_w,
    "_ZN14COnscreenTimer4SaveEv") {
    runCase(c, 97, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_4_w,
    "_ZN9CPathFind4LoadEv") {
    runCase(c, 100, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_5_w,
    "_ZN9CPathFind4SaveEv") {
    runCase(c, 101, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_7_w,
    "_ZN4CPed4SaveEv") {
    runCase(c, 103, 1, 2);
}

DT_TEST(save_wave15, save_w15_13_3_w,
    "_ZN16CPedIntelligence4SaveEv") {
    runCase(c, 107, 1, 2);
}

DT_TEST(save_wave15, save_w15_14_0_w,
    "_ZN8CPedType4LoadEv") {
    runCase(c, 112, 1, 2);
}

DT_TEST(save_wave15, save_w15_14_1_w,
    "_ZN8CPedType4SaveEv") {
    runCase(c, 113, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_1_w,
    "_ZN6CPools4SaveEv") {
    runCase(c, 121, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_2_w,
    "_ZN6CPools14SaveObjectPoolEv") {
    runCase(c, 122, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_7_w,
    "_ZN12CPostEffects4SaveEv") {
    runCase(c, 127, 1, 2);
}

DT_TEST(save_wave15, save_w15_16_5_w,
    "_ZN14CRunningScript21CarInAreaCheckCommandEi") {
    runCase(c, 133, 1, 2);
}

DT_TEST(save_wave15, save_w15_16_6_w,
    "_ZN14CRunningScript28CharInAngledAreaCheckCommandEi") {
    runCase(c, 134, 1, 2);
}

DT_TEST(save_wave15, save_w15_16_7_w,
    "_ZN14CRunningScript22CharInAreaCheckCommandEi") {
    runCase(c, 135, 1, 2);
}

DT_TEST(save_wave15, save_w15_17_2_w,
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski") {
    runCase(c, 138, 1, 2);
}

DT_TEST(save_wave15, save_w15_17_3_w,
    "_ZN14CRunningScript16LocateCarCommandEi") {
    runCase(c, 139, 1, 2);
}

DT_TEST(save_wave15, save_w15_17_4_w,
    "_ZN14CRunningScript20LocateCharCarCommandEi") {
    runCase(c, 140, 1, 2);
}

DT_TEST(save_wave15, save_w15_17_5_w,
    "_ZN14CRunningScript21LocateCharCharCommandEi") {
    runCase(c, 141, 1, 2);
}

DT_TEST(save_wave15, save_w15_17_6_w,
    "_ZN14CRunningScript17LocateCharCommandEi") {
    runCase(c, 142, 1, 2);
}

DT_TEST(save_wave15, save_w15_17_7_w,
    "_ZN14CRunningScript23LocateCharObjectCommandEi") {
    runCase(c, 143, 1, 2);
}

DT_TEST(save_wave15, save_w15_18_0_w,
    "_ZN14CRunningScript19LocateObjectCommandEi") {
    runCase(c, 144, 1, 2);
}

DT_TEST(save_wave15, save_w15_18_1_w,
    "_ZN14CRunningScript30ObjectInAngledAreaCheckCommandEi") {
    runCase(c, 145, 1, 2);
}

DT_TEST(save_wave15, save_w15_18_2_w,
    "_ZN14CRunningScript24ObjectInAreaCheckCommandEi") {
    runCase(c, 146, 1, 2);
}

DT_TEST(save_wave15, save_w15_18_4_w,
    "_ZN14CRunningScript18SetCharCoordinatesEP4CPedfffbb") {
    runCase(c, 148, 1, 2);
}

DT_TEST(save_wave15, save_w15_21_0_w,
    "_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityh") {
    runCase(c, 168, 1, 2);
}

DT_TEST(save_wave15, save_w15_22_2_w,
    "_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi") {
    runCase(c, 178, 1, 2);
}

DT_TEST(save_wave15, save_w15_22_3_w,
    "_ZN16CStreamedScripts22StartNewStreamedScriptEi") {
    runCase(c, 179, 1, 2);
}

DT_TEST(save_wave15, save_w15_22_7_w,
    "_ZN17CStuntJumpManager4SaveEv") {
    runCase(c, 183, 1, 2);
}

DT_TEST(save_wave15, save_w15_24_0_w,
    "_ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_") {
    runCase(c, 192, 1, 2);
}

DT_TEST(save_wave15, save_w15_24_6_w,
    "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity") {
    runCase(c, 198, 1, 2);
}

DT_TEST(save_wave15, save_w15_24_7_w,
    "_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv") {
    runCase(c, 199, 1, 2);
}

DT_TEST(save_wave15, save_w15_27_1_w,
    "_ZN11CTheScripts4SaveEv") {
    runCase(c, 217, 1, 2);
}

DT_TEST(save_wave15, save_w15_28_0_w,
    "_ZN8CVehicle4LoadEv") {
    runCase(c, 224, 1, 2);
}

DT_TEST(save_wave15, save_w15_28_1_w,
    "_ZN8CVehicle4SaveEv") {
    runCase(c, 225, 1, 2);
}

DT_TEST(save_wave15, save_w15_30_3_w,
    "_ZN20CAEScriptAudioEntity22PlayLoadedMissionAudioEh") {
    runCase(c, 243, 1, 2);
}

DT_TEST(save_wave15, save_w15_31_7_w,
    "_ZN11CPlayerInfo4SaveEv") {
    runCase(c, 255, 1, 2);
}

DT_TEST(save_wave15, save_w15_32_2_w,
    "_ZN10CPlayerPed4LoadEv") {
    runCase(c, 258, 1, 2);
}

DT_TEST(save_wave15, save_w15_32_3_w,
    "_ZN10CPlayerPed4SaveEv") {
    runCase(c, 259, 1, 2);
}

DT_TEST(save_wave15, save_w15_32_4_w,
    "_ZN27CPlayerPedDataSaveStructure9ConstructEP14CPlayerPedData") {
    runCase(c, 260, 1, 2);
}

DT_TEST(save_wave15, save_w15_32_5_w,
    "_ZN27CPlayerPedDataSaveStructure7ExtractEP14CPlayerPedData") {
    runCase(c, 261, 1, 2);
}

DT_TEST(save_wave15, save_w15_32_6_w,
    "_ZN14CRunningScript21PlayAnimScriptCommandEi") {
    runCase(c, 262, 1, 2);
}

DT_TEST(save_wave15, save_w15_37_2_w,
    "_ZN11CTheScripts14StartNewScriptEPh") {
    runCase(c, 298, 1, 2);
}

DT_TEST(save_wave15, save_w15_37_4_w,
    "_ZN11CTheScripts15StartTestScriptEv") {
    runCase(c, 300, 1, 2);
}


// Batch41: _w (mode 2) untuk 50 simbol crash base/_v yang
// belum punya case _w (rerun batch39: 229 crash = base 99 +
// _v 67 + _w 7 + diag 56; _w subset lama 47 pass/7 crash/
// 5 fail sesudah fix DbgFlag, dan 39 simbol crash base/_v
// pass di _w). Domain _w sama seperti seksi r19 di atas
// (bounded, labelled); base/_v tidak diubah. Diag batch39:
// 26 simbol crash dua sisi (fabrikasi bersama), 4 orig-saja
// (AddToListOfConnectedLodObjects/CTheScripts::Save/
// StartNewScript/StartTestScript; dua terakhir sudah pass
// _w), 4 survive dua sisi. BELUM TERBUKTI sampai rerun.

DT_TEST(save_wave15, save_w15_4_7_w,
    "_ZN11CTheScripts32ScriptAttachAnimGroupToCharModelEiPc") {
    runCase(c, 39, 1, 2);
}

DT_TEST(save_wave15, save_w15_5_1_w,
    "_ZN11CTheScripts19ScriptDebugCircle2DEffffi") {
    runCase(c, 41, 1, 2);
}

DT_TEST(save_wave15, save_w15_7_6_w,
    "_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh") {
    runCase(c, 62, 1, 2);
}

DT_TEST(save_wave15, save_w15_7_7_w,
    "_ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector") {
    runCase(c, 63, 1, 2);
}

DT_TEST(save_wave15, save_w15_10_2_w,
    "_ZN19CGenericGameStorage34DoGameSpecificStuffAfterSucessLoadEv") {
    runCase(c, 82, 1, 2);
}

DT_TEST(save_wave15, save_w15_10_3_w,
    "_ZN19CGenericGameStorage29DoGameSpecificStuffBeforeSaveEv") {
    runCase(c, 83, 1, 2);
}

DT_TEST(save_wave15, save_w15_10_4_w,
    "_ZN9CIplStore4LoadEv") {
    runCase(c, 84, 1, 2);
}

DT_TEST(save_wave15, save_w15_10_5_w,
    "_ZN9CIplStore4SaveEv") {
    runCase(c, 85, 1, 2);
}

DT_TEST(save_wave15, save_w15_11_2_w,
    "_ZN15CMissionCleanup7ProcessEv") {
    runCase(c, 90, 1, 2);
}

DT_TEST(save_wave15, save_w15_11_4_w,
    "_ZN7CObject4LoadEv") {
    runCase(c, 92, 1, 2);
}

DT_TEST(save_wave15, save_w15_11_6_w,
    "_ZN20CObjectSaveStructure9ConstructEP7CObject") {
    runCase(c, 94, 1, 2);
}

DT_TEST(save_wave15, save_w15_11_7_w,
    "_ZN20CObjectSaveStructure7ExtractEP7CObject") {
    runCase(c, 95, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_2_w,
    "_ZN4CPad14CheckPointSaveEv") {
    runCase(c, 98, 1, 2);
}

DT_TEST(save_wave15, save_w15_12_6_w,
    "_ZN4CPed4LoadEv") {
    runCase(c, 102, 1, 2);
}

DT_TEST(save_wave15, save_w15_13_5_w,
    "_ZN17CPedSaveStructure7ExtractEP4CPed") {
    runCase(c, 109, 1, 2);
}

DT_TEST(save_wave15, save_w15_13_6_w,
    "_ZN22CPedScriptedTaskRecord4LoadEv") {
    runCase(c, 110, 1, 2);
}

DT_TEST(save_wave15, save_w15_14_4_w,
    "_ZN6CPools4LoadEv") {
    runCase(c, 116, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_0_w,
    "_ZN6CPools15LoadVehiclePoolEv") {
    runCase(c, 120, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_3_w,
    "_ZN6CPools11SavePedPoolEv") {
    runCase(c, 123, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_4_w,
    "_ZN6CPools12SavePedTasksEv") {
    runCase(c, 124, 1, 2);
}

DT_TEST(save_wave15, save_w15_15_5_w,
    "_ZN6CPools15SaveVehiclePoolEv") {
    runCase(c, 125, 1, 2);
}

DT_TEST(save_wave15, save_w15_18_5_w,
    "_ZN14CRunningScript18ShutdownThisScriptEv") {
    runCase(c, 149, 1, 2);
}

DT_TEST(save_wave15, save_w15_18_6_w,
    "_ZN22CScriptResourceManager4LoadEv") {
    runCase(c, 150, 1, 2);
}

DT_TEST(save_wave15, save_w15_21_1_w,
    "_ZN17CScriptsForBrains36StartOrRequestNewStreamedScriptBrainEhP7CEntityah") {
    runCase(c, 169, 1, 2);
}

DT_TEST(save_wave15, save_w15_23_5_w,
    "_ZN11CTheScripts19AddScriptCheckpointEfffffffi") {
    runCase(c, 189, 1, 2);
}

DT_TEST(save_wave15, save_w15_23_7_w,
    "_ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff") {
    runCase(c, 191, 1, 2);
}

DT_TEST(save_wave15, save_w15_24_1_w,
    "_ZN11CTheScripts31AddToWaitingForScriptBrainArrayEP7CEntitys") {
    runCase(c, 193, 1, 2);
}

DT_TEST(save_wave15, save_w15_25_0_w,
    "_ZN11CTheScripts28HighlightImportantAngledAreaEyfffffffff") {
    runCase(c, 200, 1, 2);
}

DT_TEST(save_wave15, save_w15_25_1_w,
    "_ZN11CTheScripts22HighlightImportantAreaEyfffff") {
    runCase(c, 201, 1, 2);
}

DT_TEST(save_wave15, save_w15_25_2_w,
    "_ZN11CTheScripts4InitEv") {
    runCase(c, 202, 1, 2);
}

DT_TEST(save_wave15, save_w15_25_3_w,
    "_ZN11CTheScripts4LoadEv") {
    runCase(c, 203, 1, 2);
}

DT_TEST(save_wave15, save_w15_26_0_w,
    "_ZN11CTheScripts7ProcessEv") {
    runCase(c, 208, 1, 2);
}

DT_TEST(save_wave15, save_w15_26_7_w,
    "_ZN11CTheScripts29RemoveScriptTextureDictionaryEv") {
    runCase(c, 215, 1, 2);
}

DT_TEST(save_wave15, save_w15_27_0_w,
    "_ZN11CTheScripts13RemoveThisPedEP4CPed") {
    runCase(c, 216, 1, 2);
}

DT_TEST(save_wave15, save_w15_28_3_w,
    "_ZN21CVehicleSaveStructure9ConstructEP8CVehicle") {
    runCase(c, 227, 1, 2);
}

DT_TEST(save_wave15, save_w15_28_4_w,
    "_ZN21CVehicleSaveStructure7ExtractEP8CVehicle") {
    runCase(c, 228, 1, 2);
}

DT_TEST(save_wave15, save_w15_29_0_w,
    "_Z27LIB_GameServiceSaveSnapshotPKcS0_PKhii") {
    runCase(c, 232, 1, 2);
}

DT_TEST(save_wave15, save_w15_29_1_w,
    "_Z26LIB_GameServiceSaveToCloudPKhm") {
    runCase(c, 233, 1, 2);
}

DT_TEST(save_wave15, save_w15_29_2_w,
    "_Z17LoadMissionScripti") {
    runCase(c, 234, 1, 2);
}

DT_TEST(save_wave15, save_w15_29_7_w,
    "_Z29WarGameService_SaveScreenshotPKhi") {
    runCase(c, 239, 1, 2);
}

DT_TEST(save_wave15, save_w15_30_0_w,
    "_Z27WarGameService_SaveSnapshotPKcS0_PKhii") {
    runCase(c, 240, 1, 2);
}

DT_TEST(save_wave15, save_w15_30_1_w,
    "_Z26WarGameService_SaveToCloudPKhi") {
    runCase(c, 241, 1, 2);
}

DT_TEST(save_wave15, save_w15_30_4_w,
    "_ZN20CAEScriptAudioEntity20PlayMissionBankSoundEtR7CVectorP9CPhysicalshhfff") {
    runCase(c, 244, 1, 2);
}

DT_TEST(save_wave15, save_w15_30_5_w,
    "_ZN20CAEScriptAudioEntity22PlayResidentSoundEventEssstR7CVectorP9CPhysicalffsf") {
    runCase(c, 245, 1, 2);
}

DT_TEST(save_wave15, save_w15_30_7_w,
    "_ZN11CFileLoader17SaveTexDictionaryEP15RwTexDictionaryPKc") {
    runCase(c, 247, 1, 2);
}

DT_TEST(save_wave15, save_w15_31_0_w,
    "_ZN19CGenericGameStorage19CheckDataNotCorruptEiPc") {
    runCase(c, 248, 1, 2);
}

DT_TEST(save_wave15, save_w15_31_2_w,
    "_ZN19CGenericGameStorage11GenericLoadERb") {
    runCase(c, 250, 1, 2);
}

DT_TEST(save_wave15, save_w15_36_3_w,
    "_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami") {
    runCase(c, 291, 1, 2);
}

DT_TEST(save_wave15, save_w15_37_5_w,
    "_ZN8C_PcSave10DeleteSlotEa") {
    runCase(c, 301, 1, 2);
}

DT_TEST(save_wave15, save_w15_37_7_w,
    "_ZN8C_PcSave8SaveSlotEab") {
    runCase(c, 303, 1, 2);
}
// Diag batch37 tanpa klaim: split orig/rev per simbol
// cluster script + signal 6 (lihat runCaseDiag).

// CGenericGameStorage::CloseFile()

DT_TEST(save_wave15, save_w15_diag_e21_o) {
    runCaseDiag(c, 21, 0);
}

DT_TEST(save_wave15, save_w15_diag_e21_r) {
    runCaseDiag(c, 21, 1);
}

// CRunningScript::ScriptTaskPickUpObject(int)

DT_TEST(save_wave15, save_w15_diag_e26_o) {
    runCaseDiag(c, 26, 0);
}

DT_TEST(save_wave15, save_w15_diag_e26_r) {
    runCaseDiag(c, 26, 1);
}

// CTheScripts::IsPedStopped(CPed*)

DT_TEST(save_wave15, save_w15_diag_e34_o) {
    runCaseDiag(c, 34, 0);
}

DT_TEST(save_wave15, save_w15_diag_e34_r) {
    runCaseDiag(c, 34, 1);
}

// CTheScripts::ScriptConnectLodsFunction(int, int)

DT_TEST(save_wave15, save_w15_diag_e40_o) {
    runCaseDiag(c, 40, 0);
}

DT_TEST(save_wave15, save_w15_diag_e40_r) {
    runCaseDiag(c, 40, 1);
}

// CTheScripts::ScriptDebugCircle2D(float, float, float, float, int)

DT_TEST(save_wave15, save_w15_diag_e41_o) {
    runCaseDiag(c, 41, 0);
}

DT_TEST(save_wave15, save_w15_diag_e41_r) {
    runCaseDiag(c, 41, 1);
}

// CRunningScript::CarInAreaCheckCommand(int)

DT_TEST(save_wave15, save_w15_diag_e133_o) {
    runCaseDiag(c, 133, 0);
}

DT_TEST(save_wave15, save_w15_diag_e133_r) {
    runCaseDiag(c, 133, 1);
}

// CRunningScript::CharInAngledAreaCheckCommand(int)

DT_TEST(save_wave15, save_w15_diag_e134_o) {
    runCaseDiag(c, 134, 0);
}

DT_TEST(save_wave15, save_w15_diag_e134_r) {
    runCaseDiag(c, 134, 1);
}

// CRunningScript::CharInAreaCheckCommand(int)

DT_TEST(save_wave15, save_w15_diag_e135_o) {
    runCaseDiag(c, 135, 0);
}

DT_TEST(save_wave15, save_w15_diag_e135_r) {
    runCaseDiag(c, 135, 1);
}

// CRunningScript::GivePedScriptedTask(int, CTask*, int)

DT_TEST(save_wave15, save_w15_diag_e138_o) {
    runCaseDiag(c, 138, 0);
}

DT_TEST(save_wave15, save_w15_diag_e138_r) {
    runCaseDiag(c, 138, 1);
}

// CRunningScript::LocateCarCommand(int)

DT_TEST(save_wave15, save_w15_diag_e139_o) {
    runCaseDiag(c, 139, 0);
}

DT_TEST(save_wave15, save_w15_diag_e139_r) {
    runCaseDiag(c, 139, 1);
}

// CRunningScript::LocateCharCarCommand(int)

DT_TEST(save_wave15, save_w15_diag_e140_o) {
    runCaseDiag(c, 140, 0);
}

DT_TEST(save_wave15, save_w15_diag_e140_r) {
    runCaseDiag(c, 140, 1);
}

// CRunningScript::LocateCharCharCommand(int)

DT_TEST(save_wave15, save_w15_diag_e141_o) {
    runCaseDiag(c, 141, 0);
}

DT_TEST(save_wave15, save_w15_diag_e141_r) {
    runCaseDiag(c, 141, 1);
}

// CRunningScript::LocateCharCommand(int)

DT_TEST(save_wave15, save_w15_diag_e142_o) {
    runCaseDiag(c, 142, 0);
}

DT_TEST(save_wave15, save_w15_diag_e142_r) {
    runCaseDiag(c, 142, 1);
}

// CRunningScript::LocateCharObjectCommand(int)

DT_TEST(save_wave15, save_w15_diag_e143_o) {
    runCaseDiag(c, 143, 0);
}

DT_TEST(save_wave15, save_w15_diag_e143_r) {
    runCaseDiag(c, 143, 1);
}

// CRunningScript::LocateObjectCommand(int)

DT_TEST(save_wave15, save_w15_diag_e144_o) {
    runCaseDiag(c, 144, 0);
}

DT_TEST(save_wave15, save_w15_diag_e144_r) {
    runCaseDiag(c, 144, 1);
}

// CRunningScript::ObjectInAngledAreaCheckCommand(int)

DT_TEST(save_wave15, save_w15_diag_e145_o) {
    runCaseDiag(c, 145, 0);
}

DT_TEST(save_wave15, save_w15_diag_e145_r) {
    runCaseDiag(c, 145, 1);
}

// CRunningScript::ObjectInAreaCheckCommand(int)

DT_TEST(save_wave15, save_w15_diag_e146_o) {
    runCaseDiag(c, 146, 0);
}

DT_TEST(save_wave15, save_w15_diag_e146_r) {
    runCaseDiag(c, 146, 1);
}

// CRunningScript::SetCharCoordinates(CPed*, float, float, float, bool, bool)

DT_TEST(save_wave15, save_w15_diag_e148_o) {
    runCaseDiag(c, 148, 0);
}

DT_TEST(save_wave15, save_w15_diag_e148_r) {
    runCaseDiag(c, 148, 1);
}

// CStreamedScripts::RemoveStreamedScriptFromMemory(int)

DT_TEST(save_wave15, save_w15_diag_e178_o) {
    runCaseDiag(c, 178, 0);
}

DT_TEST(save_wave15, save_w15_diag_e178_r) {
    runCaseDiag(c, 178, 1);
}

// CTheScripts::AddToListOfConnectedLodObjects(CObject*, CObject*)

DT_TEST(save_wave15, save_w15_diag_e192_o) {
    runCaseDiag(c, 192, 0);
}

DT_TEST(save_wave15, save_w15_diag_e192_r) {
    runCaseDiag(c, 192, 1);
}

// CTheScripts::ClearSpaceForMissionEntity(CVector const&, CEntity*)

DT_TEST(save_wave15, save_w15_diag_e198_o) {
    runCaseDiag(c, 198, 0);
}

DT_TEST(save_wave15, save_w15_diag_e198_r) {
    runCaseDiag(c, 198, 1);
}

// CTheScripts::DoScriptSetupAfterPoolsHaveLoaded()

DT_TEST(save_wave15, save_w15_diag_e199_o) {
    runCaseDiag(c, 199, 0);
}

DT_TEST(save_wave15, save_w15_diag_e199_r) {
    runCaseDiag(c, 199, 1);
}

// CTheScripts::HighlightImportantAngledArea(unsigned long long, float, float, float, float, float, float, float, float, float)

DT_TEST(save_wave15, save_w15_diag_e200_o) {
    runCaseDiag(c, 200, 0);
}

DT_TEST(save_wave15, save_w15_diag_e200_r) {
    runCaseDiag(c, 200, 1);
}

// CTheScripts::HighlightImportantArea(unsigned long long, float, float, float, float, float)

DT_TEST(save_wave15, save_w15_diag_e201_o) {
    runCaseDiag(c, 201, 0);
}

DT_TEST(save_wave15, save_w15_diag_e201_r) {
    runCaseDiag(c, 201, 1);
}

// CTheScripts::Init()

DT_TEST(save_wave15, save_w15_diag_e202_o) {
    runCaseDiag(c, 202, 0);
}

DT_TEST(save_wave15, save_w15_diag_e202_r) {
    runCaseDiag(c, 202, 1);
}

// CTheScripts::Load()

DT_TEST(save_wave15, save_w15_diag_e203_o) {
    runCaseDiag(c, 203, 0);
}

DT_TEST(save_wave15, save_w15_diag_e203_r) {
    runCaseDiag(c, 203, 1);
}

// CTheScripts::RemoveScriptTextureDictionary()

DT_TEST(save_wave15, save_w15_diag_e215_o) {
    runCaseDiag(c, 215, 0);
}

DT_TEST(save_wave15, save_w15_diag_e215_r) {
    runCaseDiag(c, 215, 1);
}

// CTheScripts::RemoveThisPed(CPed*)

DT_TEST(save_wave15, save_w15_diag_e216_o) {
    runCaseDiag(c, 216, 0);
}

DT_TEST(save_wave15, save_w15_diag_e216_r) {
    runCaseDiag(c, 216, 1);
}

// CTheScripts::Save()

DT_TEST(save_wave15, save_w15_diag_e217_o) {
    runCaseDiag(c, 217, 0);
}

DT_TEST(save_wave15, save_w15_diag_e217_r) {
    runCaseDiag(c, 217, 1);
}

// CGenericGameStorage::CheckDataNotCorrupt(int, char*)

DT_TEST(save_wave15, save_w15_diag_e248_o) {
    runCaseDiag(c, 248, 0);
}

DT_TEST(save_wave15, save_w15_diag_e248_r) {
    runCaseDiag(c, 248, 1);
}

// CGenericGameStorage::GenericLoad(bool&)

DT_TEST(save_wave15, save_w15_diag_e250_o) {
    runCaseDiag(c, 250, 0);
}

DT_TEST(save_wave15, save_w15_diag_e250_r) {
    runCaseDiag(c, 250, 1);
}

// CRunningScript::PlayAnimScriptCommand(int)

DT_TEST(save_wave15, save_w15_diag_e262_o) {
    runCaseDiag(c, 262, 0);
}

DT_TEST(save_wave15, save_w15_diag_e262_r) {
    runCaseDiag(c, 262, 1);
}

// CTheScripts::StartNewScript(unsigned char*)

DT_TEST(save_wave15, save_w15_diag_e298_o) {
    runCaseDiag(c, 298, 0);
}

DT_TEST(save_wave15, save_w15_diag_e298_r) {
    runCaseDiag(c, 298, 1);
}

// CTheScripts::StartTestScript()

DT_TEST(save_wave15, save_w15_diag_e300_o) {
    runCaseDiag(c, 300, 0);
}

DT_TEST(save_wave15, save_w15_diag_e300_r) {
    runCaseDiag(c, 300, 1);
}

// Diag batch41 mode 2 tanpa klaim (lihat runCaseDiagW).

DT_TEST(save_wave15, save_w15_diagw_e26_o) {
    runCaseDiagW(c, 26, 0); // ScriptTaskPickUpObject
}

DT_TEST(save_wave15, save_w15_diagw_e26_r) {
    runCaseDiagW(c, 26, 1); // ScriptTaskPickUpObject
}

DT_TEST(save_wave15, save_w15_diagw_e64_o) {
    runCaseDiagW(c, 64, 0); // SetCoordsOfScriptCar
}

DT_TEST(save_wave15, save_w15_diagw_e64_r) {
    runCaseDiagW(c, 64, 1); // SetCoordsOfScriptCar
}

DT_TEST(save_wave15, save_w15_diagw_e69_o) {
    runCaseDiagW(c, 69, 0); // ComputeScriptCommandResponse
}

DT_TEST(save_wave15, save_w15_diagw_e69_r) {
    runCaseDiagW(c, 69, 1); // ComputeScriptCommandResponse
}

DT_TEST(save_wave15, save_w15_diagw_e138_o) {
    runCaseDiagW(c, 138, 0); // GivePedScriptedTask
}

DT_TEST(save_wave15, save_w15_diagw_e138_r) {
    runCaseDiagW(c, 138, 1); // GivePedScriptedTask
}

DT_TEST(save_wave15, save_w15_diagw_e168_o) {
    runCaseDiagW(c, 168, 0); // StartNewStreamedScriptBrain
}

DT_TEST(save_wave15, save_w15_diagw_e168_r) {
    runCaseDiagW(c, 168, 1); // StartNewStreamedScriptBrain
}

DT_TEST(save_wave15, save_w15_diagw_e217_o) {
    runCaseDiagW(c, 217, 0); // CTheScriptsSave
}

DT_TEST(save_wave15, save_w15_diagw_e217_r) {
    runCaseDiagW(c, 217, 1); // CTheScriptsSave
}

DT_TEST(save_wave15, save_w15_diagw_e262_o) {
    runCaseDiagW(c, 262, 0); // PlayAnimScriptCommand
}

DT_TEST(save_wave15, save_w15_diagw_e262_r) {
    runCaseDiagW(c, 262, 1); // PlayAnimScriptCommand
}
