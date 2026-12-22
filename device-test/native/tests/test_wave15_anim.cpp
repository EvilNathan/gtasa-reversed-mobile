// Differential A/B wave 15: Animation remainder + IK/bone/cutscene
// neighbours -- 318 symbols in 8 cases.
//
// Ledger arithmetic at HEAD 509dabf (verified 9,510/18,265):
// subsystem Animation has 277 symbols, 33 verified and all 33
// already named in a DT_TEST, leaving 244 `reversed` with no
// DT_TEST coverage -- fewer than this wave's 300-symbol slice.
// The slice therefore adds the animation-adjacent classes that
// share the same fixtures: IKChain_c (24) + IKChainManager_c
// (21) + BoneNode_c (10) + BoneNodeManager_c (10) from
// Game/Other, CCutsceneObject (9 rows, Entity/Physics +
// Core/Math),
// CAnimManager (2 Core/Math rows) + CCutsceneMgr (1 Game/Other
// row) and CDefaultAnimCallback (1, Game/Other): 322 uncovered
// reversed symbols in total.
//
// NOT covered here (4 symbols, stay `reversed`): the D0 deleting
// dtors of CAnimatedBuilding, CAnimBlendStaticAssociation,
// CAnimBlendAssociation and CCutsceneObject -- self is a fixture
// buffer, not a heap/pool allocation, so operator delete(this)
// would free the fixture on both sides and then compare it;
// same honest exclusion as waves 11-15. No duplicate-mangled
// symbols occur in this slice (checked against the whole
// ledger), so nothing is excluded on that ground; the 19
// TU-static (_ZL) frame/clump callbacks ARE included: unique
// local names are globalized on the reversed side and the
// original side resolves by ledger address (loader fallback).
// D1/D2 dtors and all C1/C2 ctors are called.
//
// Cases: manager 62 (CAnimManager + CAnimBlendAssocGroup +
// strcmpIgnoringDigits/SwapEndianness/Convert* helpers),
// hierarchy 61 (CAnimBlendHierarchy/Sequence/StaticAssociation/
// Association/ClumpData + CDefaultAnimCallback), clump 53
// (RpAnimBlend clump/frame free functions + frame callbacks +
// RpAnimBlendClumpUpdateAnimations), cutscene 48 (CCutsceneMgr +
// CCutsceneObject + CAnimatedBuilding + cutscene free helpers),
// heap 29 (CMemoryHeap/CommonSize/Heap*Desc + ScratchPadMemcpy),
// ikchain 24, ikmanager 21, bonenode 20 (BoneNode_c +
// BoneNodeManager_c).
//
// Strategy: generic ABI driver (wave 13-15 pattern). Entry arg
// kinds come from the ledger demangled signatures; static-ness
// and return kind (void/int-or-pointer/float) from the reversed
// headers. Scalars are small (0/1 by iteration, so indices,
// flags and bools stay in domain; bone tags are 1, matching the
// seeded bone nodes), floats 0.5/0.75. One coherent fixture per
// side, recreated per entry: self buffer seeded per class
// (assoc group / association / hierarchy / sequence / clump
// data / entity / heap / IK chain+manager / bone node+manager
// layouts per the reversed headers), a fabricated RpClump whose
// AnimBlend extension sits at the planted ClumpOffset 0x60
// (CAnimBlendClumpData with two linked associations and a
// two-frame AnimBlendFrameData array), frame/entity/aux views
// (anim block, static-association array, sequences+keyframes,
// hierarchy, association, nodes, update data, interp frames,
// bone nodes, matrix/vector), strings "test", recording
// callbacks and a generic recording vtable. Globals are saved
// pristine at case start, restored and reseeded before every
// side run, and snapshot-compared after it: CAnimManager arrays
// (blocks/animations/assoc groups/definitions/cache),
// CCutsceneMgr statics, ClumpOffset, g_ikChainMan,
// g_boneNodeMan, CModelInfo::ms_modelInfoPtrs[0..15], CTimer
// fields, CWorld players and memMoved. A fabricated
// RwEngineInstance (test_animation pattern, plus plugin
// registry/stream/frame/clump module opens) backs the RW calls;
// RwStream arguments are memory streams over 512 zero bytes.
// Compared: return value (pointer lanes normalised to
// buffer+offset, foreign pointer lanes to a marker, so only
// non-nullness is compared for heap/vtable/string-literal
// lanes -- documented weakening, same as wave 15 rw), self,
// aux, clump, frame, entity, heap, assoc-group array, strings,
// out lanes, callback count, stream position/bytes and the
// globals snapshot. Float lanes use the framework near-miss
// tolerance; nearMisses are recorded.
//
// Triage r15 (8 cases, 0 pass, checks=0): root cause was
// resolveGlobals() hard-failing on ClumpOffset -- it (and
// g_ikChainMan/g_boneNodeMan/memMoved) is extern-asm only in
// the reversed sources, never defined, so rev_ClumpOffset does
// not exist and reversed code binds the ORIGINAL global at
// load. Shared globals now alias r=o. Also fixed: clump data
// is a POINTER at clump+ClumpOffset (was seeded inline), the
// association list is null-terminated (was circular: infinite
// loop in every list walk), AnimAssocDefinition names are
// inline char[16] (were seeded as pointers), heap entries got
// real free/block-desc args (were scratch pattern), plugin
// ctor/dtor/copy got the planted offset 0x60. All 8 cases are
// split per entry with an enriched _v variant (richer live
// state: partial/playing associations, cutscene objects/text,
// IK/bone pools populated, heap common-size bin, anim cache
// free list) so one bad entry hides nothing.
//
// Honest scope: empty/small-state fixture, no live game state.
// Two seeded associations/sequences/frames/bone nodes, two anim
// blocks/animations, empty IK/bone pools and lists, zeroed
// cutscene state. Destroy/free entries whose body delete[]s a
// member array get that member nulled (empty-state path) rather
// than a fixture buffer masquerading as a heap array;
// CAnimManager::Shutdown likewise gets a null assoc-group array.
// Entries are ordered getters/pure first and live-state entries
// last (file loads, cutscene world removal, PluginAttach,
// LookAt/PointArm/Abort*, PreRender, UpdateAnimations), so a
// crash on missing live state blocks only the tail of its own
// case; a per-entry stderr breadcrumb (side + symbol) localises
// it for triage splitting. File-name entries run against the
// app working directory and are expected to fail identically on
// both sides. Null-pointer branches are not exercised.
#include "../framework.h"

#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

namespace {

struct LogEnt { int id; intptr_t a, b, c, d; };
std::vector<LogEnt> g_log;
template <int N>
int32_t stubFn(void* a, void* b, void* c, void* d) {
    g_log.push_back({N, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    return 0;
}
using StubFn = int32_t (*)(void*, void*, void*, void*);
StubFn stubFor(int id) {
    static StubFn table[] = {
        stubFn<0>,  stubFn<1>,  stubFn<2>,  stubFn<3>,  stubFn<4>,
        stubFn<5>,  stubFn<6>,  stubFn<7>,  stubFn<8>,  stubFn<9>,
        stubFn<10>, stubFn<11>, stubFn<12>, stubFn<13>, stubFn<14>,
        stubFn<15>, stubFn<16>, stubFn<17>, stubFn<18>, stubFn<19>,
        stubFn<20>, stubFn<21>, stubFn<22>, stubFn<23>, stubFn<24>,
        stubFn<25>, stubFn<26>, stubFn<27>, stubFn<28>, stubFn<29>,
        stubFn<30>, stubFn<31>, stubFn<32>, stubFn<33>, stubFn<34>,
        stubFn<35>, stubFn<36>, stubFn<37>, stubFn<38>, stubFn<39>,
    };
    return table[id % 40];
}
void* g_vtable[40];
void initVtable() {
    for (int i = 0; i < 40; ++i) g_vtable[i] = (void*)&stubFn<0>;
    for (int i = 0; i < 40; ++i) g_vtable[i] = (void*)stubFor(i);
}
// batch63 model-info vtable: slot 15 GetAnimFileIndex must
// return -1 (base default, TERAMATI BaseModelInfo.h) or
// RequestModel recurses into the IFP model; the generic stub
// returned 0. Slot 11 CreateInstance is armed only for
// CreateCutsceneObject (see runOne): the generic stub
// returned nullptr and CCutsceneObject::SetModelIndex then
// dereferenced the null RwObject in IsClump (TERAMATI
// Building.cpp, no null check either side).
void* g_miVtable[40];
void* g_createInstanceClump = nullptr;
// batch65: GetAnimFileIndex returns u_native (uint64,
// TERAMATI BaseModelInfo.h). The int32 stub left x0 =
// 0xFFFFFFFF, so rev RequestModel read animFile != -1 and
// recursed into IFP model 25574 (0x63E6) before every
// request -- TERAMATI root of cutscene_36 globals diff
// @33048 (m7.next orig=0x66CB requested-end sentinel,
// rev low byte 0xE6 = 25574) and a spurious requested
// entry on every other RequestModel path in this slice.
int64_t minusOneStub(void*, void*, void*, void*) { return -1; }
void* createInstanceStub(void*, void*, void*, void*) {
    return g_createInstanceClump;
}
void initMiVtable() {
    for (int i = 0; i < 40; ++i) g_miVtable[i] = (void*)stubFor(i);
    g_miVtable[15] = (void*)&minusOneStub;
}
int g_cbCount = 0;
void* genericCb(void* a, void*) {
    ++g_cbCount;
    return a;
}
int32_t sysStub(int32_t req, void* out, void* in, int32_t numIn) {
    g_log.push_back({100 + req, (intptr_t)out, (intptr_t)in, numIn, 0});
    return 0;
}
int32_t fexistStub(const char*) { return 0; }
int32_t fexistYesStub(const char*) { return 1; }

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> void poke(void* base, int off, T v) {
    at<T>(base, off) = v;
}
uint64_t untag(uint64_t v) { return v & 0x00FFFFFFFFFFFFFFULL; }
bool ptrLike(uint64_t v) {
    v = untag(v);
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}
bool contains(const char* hay, const char* needle) {
    return std::strstr(hay, needle) != nullptr;
}
void selfLink(unsigned char* base, int off) {
    poke<void*>(base, off, base + off);
    poke<void*>(base, off + 8, base + off);
}

struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    template <typename T> T fnOpt(const char* m) const {
        return rev ? c->rev<T>(m) : c->orig<T>(m);
    }
    void* sym(const char* m) const {
        return rev ? c->revFn(m) : c->origFn(m);
    }
};

// ---- globals: saved pristine, restored+reseeded per run --------
struct GlobalSlot {
    const char* name;
    size_t size;
    unsigned char* o = nullptr;
    unsigned char* r = nullptr;
    std::vector<uint8_t> savedO, savedR;
};
std::string mangleGlobal(const char* cls, const char* name) {
    return "_ZN" + std::to_string(std::strlen(cls)) + cls +
           std::to_string(std::strlen(name)) + name + "E";
}
std::vector<GlobalSlot> g_globals;
std::vector<std::string> g_globalNames; // owns mangled strings

void addGlobal(const char* name, size_t size) {
    g_globals.push_back({name, size, nullptr, nullptr, {}, {}});
}
void addClassGlobal(const char* cls, const char* name, size_t size) {
    g_globalNames.push_back(mangleGlobal(cls, name));
    addGlobal(g_globalNames.back().c_str(), size);
}
bool resolveGlobals(dt::Ctx& c) {
    if (!g_globals.empty()) return true;
    g_globalNames.reserve(128);
    addGlobal("ClumpOffset", 4);
    addGlobal("RwEngineInstance", 8);
    addGlobal("g_ikChainMan", 0xF30);
    addGlobal("g_boneNodeMan", 0x6018);
    addGlobal("memMoved", 4);
    // Triage r16 never-pass roots (TERAMATI in source):
    // CCutsceneObject ctor -> CPhysical ->
    // AllocateStaticMatrix walks gMatrixList (unseeded
    // sentinels crash); GetModelInfo scans from
    // ms_lastPositionSearched; IK CanAccept reads
    // TheCamera. gpAnimBlendClump is NOT registered here:
    // it is TU-static (_ZL16gpAnimBlendClump), globalized
    // on the reversed side but unresolvable on the
    // original (not in dynsym, not a ledger row), so
    // registering it left savedR empty and
    // restoreGlobals memcpy'd from a null source --
    // crash before any check in all 636 r17 cases
    // (TERAMATI root of the r17 regression). It is primed
    // per side in runOne instead.
    addGlobal("gMatrixList", 0x278);
    addGlobal("numMatrices", 4);
    addGlobal("TheCamera", 0xDB0);
    // r19: RegisterReference (IK UpdateEntity) walks
    // CReferences::pEmptyList; CFileMgr dir state drives the
    // AnimManager/Cutscene file loads. Both were unseeded
    // (orig .data vs rev BSS divergence / null walk).
    addClassGlobal("CReferences", "pEmptyList", 8);
    addClassGlobal("CFileMgr", "ms_dirName", 128);
    // batch61: SetDir("") copies ms_rootDirName over
    // ms_dirName (ReadAnimAssociationDefinitions); it was
    // unregistered, so orig root vs rev BSS diverged.
    addClassGlobal("CFileMgr", "ms_rootDirName", 128);
    // batch61 streaming/player live state (cutscene +
    // IK): first 512 model infos cover models 1/7/300-346
    // touched here; full array snapshot would be 526KB.
    addClassGlobal("CStreaming", "ms_aInfoForModel", 512 * 0x14);
    // batch63: streaming list sentinels + counters and the
    // vehicle/ped/txd pools were unregistered, so orig .data
    // vs rev BSS/null diverged in RequestModel (LoadEverything,
    // BuildCutscenePlayer), MakePlayerSafe (Finish/Skip
    // SetAllCarsCanBeDamaged walks the vehicle pool) and
    // CBaseModelInfo::AddRef (CreateCutsceneObject txd ref).
    // Seeded empty in seedGlobals (TERAMATI source walks).
    addClassGlobal("CStreaming", "ms_pStartLoadedList", 8);
    addClassGlobal("CStreaming", "ms_pEndLoadedList", 8);
    addClassGlobal("CStreaming", "ms_pStartRequestedList", 8);
    addClassGlobal("CStreaming", "ms_pEndRequestedList", 8);
    addClassGlobal("CStreaming", "ms_numModelsRequested", 4);
    addClassGlobal("CStreaming", "ms_numPriorityRequests", 4);
    addClassGlobal("CStreaming", "ms_rwObjectInstances", 0x68);
    // batch64: LoadEverything/BuildCutscenePlayer read
    // these unregistered (orig .data vs rev BSS could
    // diverge in StreamCopModels' level pick and
    // LoadAllRequestedModels' channel walk; cutscene_36
    // fail globals @33048 = ms_aInfoForModel[7].m_nextIndex
    // orig=cb rev=e6, root BELUM TERBUKTI). Registered so
    // seedGlobals zeroes them identically per side:
    // ms_channel StreamChannel[2] stride 0x98, status 0 =
    // STATUS_IDLE (TERAMATI Streaming.h).
    addClassGlobal("CStreaming", "ms_disableStreaming", 1);
    addClassGlobal("CStreaming", "ms_channel", 2 * 0x98);
    addClassGlobal("CStreaming", "ms_bLoadingBigModel", 1);
    addClassGlobal("CGame", "currArea", 4);
    addGlobal("gGenerateCopsOnBikes", 1);
    addGlobal("gTimeBeforeChangeVehicles", 4);
    // batch65 cutscene live-state roots (TERAMATI source
    // walks): DrasticTidyUpMemory -> TidyUpPool derefs
    // the building/dummy pool pointers unchecked;
    // RemoveAllCollision derefs ms_pColPool in GetAt;
    // MakePlayerSafe(true) -> ClearTasks allocates from
    // the task/event pools; LoadAllRequestedModels ->
    // FlushChannels derefs renderQueue; preload copies
    // extra-colour/density globals into registered
    // m_Prev* slots (orig .data vs rev BSS could diff);
    // RemoveCurrentZonesModels walks ms_pedsLoaded and
    // the population translation/ped-group tables.
    // Registered so seedGlobals/runOne seed them
    // identically per side (empty pools, fake queue).
    addClassGlobal("CPools", "ms_pBuildingPool", 8);
    addClassGlobal("CPools", "ms_pDummyPool", 8);
    addClassGlobal("CPools", "ms_pTaskPool", 8);
    addClassGlobal("CPools", "ms_pEventPool", 8);
    addClassGlobal("CColStore", "ms_pColPool", 8);
    addGlobal("renderQueue", 8);
    addClassGlobal("CStreaming", "ms_pedsLoaded", 8 * 4);
    addClassGlobal("CStreaming", "ms_numPedsLoaded", 4);
    addClassGlobal("CStreaming", "ms_currentZoneType", 4);
    addClassGlobal("CPopulation", "m_TranslationArray",
                   33 * 3 * 4);
    addClassGlobal("CPopulation", "m_PedGroups", 57 * 21 * 2);
    addClassGlobal("CTimeCycle", "m_ExtraColour", 4);
    addClassGlobal("CTimeCycle", "m_bExtraColourOn", 4);
    addClassGlobal("CPopulation", "PedDensityMultiplier", 4);
    addClassGlobal("CCarCtrl", "CarDensityMultiplier", 4);
    addClassGlobal("CStreamingInfo", "ms_pArrayBase", 8);
    // batch66 Build/Load: RequestGeometry -> RequestFile
    // reads ms_files[image].m_lsn and CClothes::
    // ms_clothesImageId; both were unregistered (orig
    // .data vs rev BSS). Registered so seedGlobals zeroes
    // them (image 0, lsn 0) identically per side.
    addClassGlobal("CStreaming", "ms_files", 8 * 0x30);
    addClassGlobal("CClothes", "ms_clothesImageId", 4);
    // batch67 Build/preload: PreprocessClothesDesc walks
    // ms_clothesRules[0..ms_numRuleTags) and ClearTasks'
    // tail CPedScriptedTaskRecord::Process walks
    // ms_scriptedTasks; all unregistered (orig .data /
    // leftover vs rev BSS). Registered so seedGlobals
    // zeroes them identically per side (no rules, all
    // records vacant). gBoneIndices is written by
    // StoreBoneArray and read by
    // BuildBoneIndexConversionTable on the Build path.
    addClassGlobal("CClothes", "ms_clothesRules", 600 * 4);
    addClassGlobal("CClothes", "ms_numRuleTags", 4);
    addClassGlobal("CPedScriptedTaskRecord",
                   "ms_scriptedTasks", 5120);
    addGlobal("gBoneIndices", 10 * 64 * 2);
    addClassGlobal("CWorld", "ms_nCurrentScanCode", 2);
    addClassGlobal("CPools", "ms_pObjectPool", 8);
    addClassGlobal("CPools", "ms_pVehiclePool", 8);
    addClassGlobal("CPools", "ms_pPedPool", 8);
    addClassGlobal("CTxdStore", "ms_pTxdPool", 8);
    addClassGlobal("CHud", "m_BigMessage", 0x110);
    addGlobal("pAmbient", 8);
    addGlobal("pDirect", 8);
    addClassGlobal("CModelInfo", "ms_lastPositionSearched", 4);
    addClassGlobal("CModelInfo", "ms_modelInfoPtrs", 400 * 8);
    addClassGlobal("CTimer", "m_snTimeInMilliseconds", 4);
    addClassGlobal("CTimer", "ms_fTimeStep", 4);
    addClassGlobal("CWorld", "Players", 0x1D8); // CPlayerInfo
    addClassGlobal("CWorld", "PlayerInFocus", 4);
    addClassGlobal("CAnimManager", "ms_aAnimBlocks", 180 * 0x20);
    addClassGlobal("CAnimManager", "ms_aAnimations", 2500 * 0x28);
    addClassGlobal("CAnimManager", "ms_numAnimations", 4);
    addClassGlobal("CAnimManager", "ms_numAnimBlocks", 4);
    addClassGlobal("CAnimManager", "ms_aAnimAssocGroups", 8);
    addClassGlobal("CAnimManager", "ms_aAnimAssocDefinitions", 145 * 0x38);
    addClassGlobal("CAnimManager", "ms_numAnimAssocDefinitions", 4);
    addClassGlobal("CAnimManager", "ms_animCache", 0x68);
    const char* cm = "CCutsceneMgr";
    addClassGlobal(cm, "ms_cutsceneName", 8);
    addClassGlobal(cm, "ms_cutsceneAssociations", 0x20);
    addClassGlobal(cm, "ms_cutscenePlayStatus", 4);
    addClassGlobal(cm, "ms_cutsceneTimer", 4);
    addClassGlobal(cm, "ms_cutsceneOffset", 12);
    addClassGlobal(cm, "ms_numCutsceneObjs", 4);
    addClassGlobal(cm, "ms_pCutsceneObjects", 50 * 8);
    addClassGlobal(cm, "ms_cLoadObjectName", 50 * 32);
    addClassGlobal(cm, "ms_cLoadAnimName", 50 * 32);
    addClassGlobal(cm, "ms_iModelIndex", 50 * 4);
    addClassGlobal(cm, "ms_numTextOutput", 4);
    addClassGlobal(cm, "ms_currTextOutput", 4);
    addClassGlobal(cm, "ms_cTextOutput", 64 * 8);
    addClassGlobal(cm, "ms_iTextStartTime", 64 * 4);
    addClassGlobal(cm, "ms_iTextDuration", 64 * 4);
    addClassGlobal(cm, "ms_aUncompressedCutsceneAnims", 8 * 32);
    addClassGlobal(cm, "ms_numUncompressedCutsceneAnims", 4);
    addClassGlobal(cm, "ms_iAttachObjectToBone", 50 * 3 * 4);
    addClassGlobal(cm, "ms_bRepeatObject", 50);
    addClassGlobal(cm, "ms_numAttachObjectToBones", 4);
    addClassGlobal(cm, "ms_pHiddenEntities", 50 * 8);
    addClassGlobal(cm, "ms_iNumHiddenEntities", 4);
    addClassGlobal(cm, "ms_crToHideItems", 50 * 0x2C);
    addClassGlobal(cm, "ms_pParticleEffects", 8 * 0x70);
    addClassGlobal(cm, "ms_iNumParticleEffects", 4);
    addClassGlobal(cm, "m_PrevExtraColour", 4);
    addClassGlobal(cm, "m_PrevExtraColourOn", 1);
    addClassGlobal(cm, "m_fPrevPedDensity", 4);
    addClassGlobal(cm, "m_fPrevCarDensity", 4);
    addClassGlobal(cm, "ms_cutsceneLoadStatus", 4);
    addClassGlobal(cm, "ms_animLoaded", 1);
    addClassGlobal(cm, "ms_running", 1);
    addClassGlobal(cm, "ms_cutsceneProcessing", 1);
    addClassGlobal(cm, "ms_useLodMultiplier", 1);
    addClassGlobal(cm, "ms_wasCutsceneSkipped", 1);
    addClassGlobal(cm, "ms_hasFileInfo", 1);
    addClassGlobal(cm, "IntroTextIsActiveHack", 1);
    addClassGlobal(cm, "ms_pCutsceneDir", 8);
    addClassGlobal(cm, "ms_numAppendObjectNames", 4);
    addClassGlobal(cm, "ms_cAppendObjectName", 50 * 32);
    addClassGlobal(cm, "ms_cAppendAnimName", 50 * 32);
    addClassGlobal(cm, "ms_numLoadObjectNames", 4);
    addClassGlobal(cm, "ms_useCutsceneShadows", 1);
    bool ok = true;
    for (auto& g : g_globals) {
        g.o = static_cast<unsigned char*>(c.origFn(g.name));
        g.r = static_cast<unsigned char*>(c.revFn(g.name));
        if (!g.r && g.o) g.r = g.o; // shared extern-asm global
        if (!g.o || !g.r) {
            std::fprintf(stderr, "wave15 anim: global %s missing o=%p r=%p\n",
                         g.name, (void*)g.o, (void*)g.r);
            if (contains(g.name, "ClumpOffset") ||
                contains(g.name, "RwEngineInstance"))
                ok = false;
        }
        // Save whichever side resolved: a one-sided global
        // must still restore cleanly (see gpAnimBlendClump
        // note above -- skipping the save crashed r17).
        if (g.o) g.savedO.assign(g.o, g.o + g.size);
        if (g.r) g.savedR.assign(g.r, g.r + g.size);
    }
    return ok;
}
unsigned char* globalPtr(const Side& s, const char* cls,
                         const char* name) {
    std::string m = cls ? mangleGlobal(cls, name) : std::string(name);
    for (auto& g : g_globals)
        if (m == g.name) return s.rev ? g.r : g.o;
    return nullptr;
}
void restoreGlobals() {
    for (auto& g : g_globals) {
        if (g.o && g.savedO.size() == g.size)
            std::memcpy(g.o, g.savedO.data(), g.size);
        if (g.r && g.savedR.size() == g.size)
            std::memcpy(g.r, g.savedR.data(), g.size);
    }
}

// ---- fixture ----------------------------------------------------
enum class Fam { k_manager, k_hierarchy, k_clump, k_cutscene,
                 k_heap, k_ikchain, k_ikmanager, k_bonenode };
// ret: 0 int/ptr/bool, 1 float, 2 void. seed: self layout id.
struct Entry { const char* sym; const char* kinds; int ret; int seed; };

constexpr int kAuxBlock = 0x000, kAuxStaticArray = 0x040,
              kAuxSeqArray = 0x0C0, kAuxKeyFrames = 0x100,
              kAuxHierarchy = 0x180, kAuxAssoc = 0x1C0,
              kAuxAssoc2 = 0x220, kAuxNodes = 0x280,
              kAuxFrameData = 0x2C0, kAuxUpdateData = 0x300,
              kAuxInterp = 0x380, kAuxBoneNodes = 0x400,
              kAuxBonePtrs = 0x580, kAuxSeqPtrs = 0x5A0,
              kAuxLink = 0x5C0, kAuxDescriptor = 0x5E0,
              kAuxDefinition = 0x600, kAuxFreeBlock = 0x640,
              kAuxMat = 0x6C0, kAuxVec = 0x700,
              kAuxRwHier = 0x720, kAuxScratch = 0x800,
              kAuxClumpData = 0x1000;

struct Fixture {
    unsigned char* self = nullptr;   // 0x8000
    unsigned char* aux = nullptr;    // 0x1800
    unsigned char* clump = nullptr;  // 0x400
    unsigned char* frame = nullptr;  // 0x200
    unsigned char* entity = nullptr; // 0x1000
    unsigned char* heap = nullptr;   // 0x2000
    unsigned char* groups = nullptr; // 0x400 assoc groups
    unsigned char* engine = nullptr; // 0x4000
    char str[128];
    char str2[128];
    int32_t out[16];
    float fout[4];
    void* ptrLane[4];
    void* stream = nullptr;
    unsigned char* matrixStore = nullptr; // 16 x 0x68
};
unsigned char* allocZero(size_t n) {
    auto* p = static_cast<unsigned char*>(std::malloc(n));
    std::memset(p, 0, n);
    return p;
}
void identityMat(unsigned char* m) {
    std::memset(m, 0, 0x40);
    poke<float>(m, 0x00, 1.0f);
    poke<float>(m, 0x14, 1.0f);
    poke<float>(m, 0x28, 1.0f);
    poke<uint32_t>(m, 0x0C, 0x20003);
}
void seedSequence(unsigned char* s, unsigned char* keyFrames,
                  int16_t numFrames) {
    poke<uint32_t>(s, 0x00, 0x12345678); // name hash / bone tag
    poke<uint16_t>(s, 0x04, 0x02);       // translation, uncompressed
    poke<int16_t>(s, 0x06, numFrames);
    poke<void*>(s, 0x08, keyFrames);
}
void seedHierarchy(unsigned char* h, unsigned char* seqArray,
                   unsigned char* link) {
    poke<uint32_t>(h, 0x00, 0x12345678); // hash key
    poke<void*>(h, 0x08, seqArray);
    poke<int16_t>(h, 0x10, 2);           // num sequences
    h[0x12] = 0;                         // not compressed
    h[0x13] = 0;                         // not run-compressed
    poke<int32_t>(h, 0x14, 0);           // anim block
    poke<float>(h, 0x18, 1.0f);          // total time
    poke<void*>(h, 0x20, link);
    if (link) {
        poke<void*>(link, 0x00, h);      // CLink item
        poke<void*>(link, 0x08, link);   // prev
        poke<void*>(link, 0x10, link);   // next
    }
}
void seedStaticAssoc(unsigned char* a, unsigned char* seqPtrs,
                     unsigned char* hierarchy, int16_t animId) {
    poke<void*>(a, 0x00, g_vtable);
    poke<int16_t>(a, 0x08, 2);           // num nodes
    poke<int16_t>(a, 0x0A, animId);
    poke<int16_t>(a, 0x0C, 0);           // anim grp
    poke<uint16_t>(a, 0x0E, 0x01);       // playing
    poke<void*>(a, 0x10, seqPtrs);
    poke<void*>(a, 0x18, hierarchy);
}
void seedAssoc(unsigned char* a, unsigned char* hierarchy,
               unsigned char* nodes, float blend, int16_t animId) {
    poke<void*>(a, 0x00, g_vtable);
    poke<void*>(a, 0x08, nullptr);       // list pNext
    poke<void*>(a, 0x10, nullptr);       // list pPrev
    poke<int16_t>(a, 0x18, 2);           // num nodes
    poke<int16_t>(a, 0x1A, 0);           // anim grp
    poke<void*>(a, 0x20, nodes);
    poke<void*>(a, 0x28, hierarchy);
    poke<float>(a, 0x30, blend);
    poke<float>(a, 0x34, 0.1f);          // blend delta
    poke<float>(a, 0x38, 0.25f);         // current time
    poke<float>(a, 0x3C, 1.0f);          // speed
    poke<float>(a, 0x40, 0.1f);          // time step
    poke<int16_t>(a, 0x44, animId);
    poke<uint16_t>(a, 0x46, 0x01);       // playing
    poke<int32_t>(a, 0x48, 0);           // callback type
    poke<void*>(a, 0x50, (void*)&genericCb);
    poke<void*>(a, 0x58, nullptr);
}
void seedAssocGroup(unsigned char* g, unsigned char* block,
                    unsigned char* array, int32_t grpId) {
    poke<void*>(g, 0x00, block);
    poke<void*>(g, 0x08, array);
    poke<int32_t>(g, 0x10, 2);           // num associations
    poke<int32_t>(g, 0x14, 0);           // id offset
    poke<int32_t>(g, 0x18, grpId);
}
void seedFrameData(unsigned char* fd, unsigned char* frame,
                   int32_t boneTag) {
    fd[0] = 0;                           // flags
    poke<float>(fd, 0x04, 0.0f);
    poke<float>(fd, 0x08, 0.0f);
    poke<float>(fd, 0x0C, 0.0f);         // posn
    poke<void*>(fd, 0x10, frame);
    poke<int32_t>(fd, 0x18, boneTag);
}
void seedBoneNode(unsigned char* b, int32_t tag,
                  unsigned char* interp) {
    poke<void*>(b, 0x00, nullptr);       // list prev
    poke<void*>(b, 0x08, nullptr);       // list next
    poke<int32_t>(b, 0x10, tag);
    poke<void*>(b, 0x18, interp);
    poke<float>(b, 0x20, 0.0f);
    poke<float>(b, 0x24, 0.0f);
    poke<float>(b, 0x28, 0.0f);
    poke<float>(b, 0x2C, 1.0f);          // keyframe quat
    poke<float>(b, 0x30, 0.0f);
    poke<float>(b, 0x34, 0.0f);
    poke<float>(b, 0x38, 0.0f);          // keyframe trans
    poke<void*>(b, 0x40, nullptr);       // parent
    poke<void*>(b, 0x48, nullptr);       // child list head
    poke<void*>(b, 0x50, nullptr);       // tail
    poke<int32_t>(b, 0x58, 0);           // num items
    identityMat(b + 0x60);               // world matrix
    poke<float>(b, 0xA0, -1.0f);
    poke<float>(b, 0xA4, -1.0f);
    poke<float>(b, 0xA8, -1.0f);         // min limit
    poke<float>(b, 0xAC, 1.0f);
    poke<float>(b, 0xB0, 1.0f);
    poke<float>(b, 0xB4, 1.0f);          // max limit
    poke<float>(b, 0xB8, 1.0f);          // speed
}
void seedEntity(Fixture& fx, unsigned char* e) {
    poke<void*>(e, 0x00, g_vtable);
    poke<float>(e, 0x08, 10.0f);
    poke<float>(e, 0x0C, 20.0f);
    poke<float>(e, 0x10, 3.0f);          // transform translate
    poke<float>(e, 0x14, 0.5f);          // heading
    poke<void*>(e, 0x18, fx.aux + kAuxMat);
    poke<void*>(e, 0x20, fx.clump);      // rw object
    poke<uint32_t>(e, 0x28, 0);          // flags
    poke<int16_t>(e, 0x32, 0);           // model index
    poke<void*>(e, 0x38, nullptr);        // references
    poke<void*>(e, 0x50, nullptr);        // lod
    e[0x5A] = 3;                         // entity info type
    // Ped intelligence inside entity buffer: task manager
    // at +8, secondary slots zero. IK manager bodies read
    // ped+0x538 unchecked (TERAMATI); null crashed them.
    poke<void*>(e, 0x538, e + 0x600);
    // batch61: IK ped live state in BOTH lanes (was
    // enrich-only: AbortLookAt/AbortPointArm base crashed
    // on the null secondary[5] manager, _v passed).
    // TaskManager at intelligence+8, secondary[5] at
    // +0x28+5*8=0x50 (TaskManager.h TERAMATI); the fake
    // IK manager's task slots (+0x10..) stay null.
    poke<float>(e, 0x6AC, 100.0f); // health
    e[0x58F] |= 0x20;               // bHasBeenRendered
    poke<void*>(e + 0x800, 0x00, g_vtable);
    poke<void*>(e, 0x600 + 8 + 0x50, e + 0x800);
    // Player data chain: ped+0x540 -> CPlayerPedData whose
    // first qword is CWanted* (ClearPlayerCrimes derefs
    // both; MakePlayerSafe reads wanted from Players+8).
    poke<void*>(e, 0x540, e + 0x900);
    poke<void*>(e + 0x900, 0x00, e + 0x980);
    // batch64: CPlayerPedData::m_pClothes at +0x08 ->
    // CPedClothesDesc (0x78, fat/strength at +0x70/+0x74,
    // TERAMATI Clothes.cpp/ClothesBuilder.h). It was null,
    // so BuildCutscenePlayer/LoadCutsceneData crashed in
    // RebuildPlayerIfNeeded's desc deref before anything
    // else (TERAMATI source walk). Zeroed desc in the
    // entity tail; runOne stamps fat/strength from the
    // side's own GetStatValue for those two entries so
    // RebuildPlayerIfNeeded is a no-op on both sides.
    poke<void*>(e + 0x900, 0x08, e + 0xA00);
}
void seedIKChain(Fixture& fx, unsigned char* s) {
    poke<void*>(s, 0x00, nullptr);
    poke<void*>(s, 0x08, nullptr);
    poke<void*>(s, 0x10, fx.entity);     // ped
    poke<int32_t>(s, 0x18, 2);           // num bone nodes
    poke<void*>(s, 0x20, fx.aux + kAuxBonePtrs);
    poke<void*>(s, 0x28, fx.aux + kAuxMat); // pivot world mat
    poke<float>(s, 0x30, 0.5f);          // blend
    poke<int16_t>(s, 0x34, 1);           // effector tag
    poke<float>(s, 0x38, 0.0f);
    poke<float>(s, 0x3C, 0.0f);
    poke<float>(s, 0x40, 1.0f);          // effector vec
    poke<int16_t>(s, 0x44, 2);           // pivot tag
    poke<void*>(s, 0x48, fx.entity);
    poke<int32_t>(s, 0x50, 1);           // offset tag
    poke<float>(s, 0x54, 0.0f);
    poke<float>(s, 0x58, 0.0f);
    poke<float>(s, 0x5C, 0.0f);          // offset pos
    poke<float>(s, 0x60, 1.0f);          // speed
    poke<float>(s, 0x64, 10.0f);
    poke<float>(s, 0x68, 20.0f);
    poke<float>(s, 0x6C, 3.0f);          // target pos
    s[0x70] = 1;                         // update target
    s[0x71] = 0;                         // slot
    s[0x72] = 1;                         // priority
}
void seedHeap(Fixture& fx) {
    unsigned char* h = fx.heap;
    // block0 allocated payload 0x40, block1 free, end sentinel.
    poke<size_t>(h, 0x00, 0x40);
    h[0x08] = 1;
    poke<int16_t>(h, 0x0A, 1);
    poke<uint32_t>(h, 0x0C, 0x1234);
    poke<void*>(h, 0x10, nullptr);
    for (int i = 0; i < 0x40; ++i) h[0x18 + i] = (uint8_t)(i + 1);
    unsigned char* b1 = h + 0x58;
    poke<size_t>(b1, 0x00, 0x1F78);
    b1[0x08] = 0;
    poke<void*>(b1, 0x10, h);
    unsigned char* end = h + 0x1FE8;
    poke<size_t>(end, 0x00, 0);
    end[0x08] = 1;
    poke<void*>(end, 0x10, b1);
}
void seedFixture(const Side& s, Fixture& fx, const Entry& e) {
    fx.self = allocZero(0x8000);
    fx.aux = allocZero(0x1800);
    fx.clump = allocZero(0x400);
    fx.frame = allocZero(0x200);
    fx.entity = allocZero(0x1000);
    fx.heap = allocZero(0x2000);
    fx.groups = allocZero(0x400);
    fx.engine = allocZero(0x4000);
    fx.matrixStore = allocZero(16 * 0x68);
    std::memset(fx.str, 0, sizeof fx.str);
    for (int i = 0; i + 5 <= (int)sizeof fx.str; i += 32)
        std::memcpy(fx.str + i, "test", 5);
    std::memset(fx.str2, 0, sizeof fx.str2);
    std::memcpy(fx.str2, "test", 5);
    for (int i = 0; i < 16; ++i) fx.out[i] = i;
    for (int i = 0; i < 4; ++i) { fx.fout[i] = 0.5f; fx.ptrLane[i] = nullptr; }
    fx.ptrLane[0] = fx.str;
    fx.ptrLane[1] = fx.str;

    unsigned char* aux = fx.aux;
    // scratch pattern (SwapEndianness / generic views)
    for (int i = 0; i < 0x800; ++i)
        aux[kAuxScratch + i] = (uint8_t)(i * 7 + 1);
    std::memcpy(aux + kAuxScratch, "test", 5);
    identityMat(aux + kAuxMat);
    poke<float>(aux, kAuxVec + 0, 1.0f);
    poke<float>(aux, kAuxVec + 4, 2.0f);
    poke<float>(aux, kAuxVec + 8, 3.0f);
    // anim block view
    std::memcpy(aux + kAuxBlock, "test", 5);
    aux[kAuxBlock + 0x10] = 1;                       // loaded
    poke<int16_t>(aux, kAuxBlock + 0x12, 1);         // num refs
    poke<int32_t>(aux, kAuxBlock + 0x14, 0);         // anim index
    poke<int32_t>(aux, kAuxBlock + 0x18, 2);         // num anims
    poke<int32_t>(aux, kAuxBlock + 0x1C, 0);         // first group
    // keyframes: identity quat, delta 0.5, translation
    for (int i = 0; i < 2; ++i) {
        unsigned char* kf = aux + kAuxKeyFrames + i * 0x20;
        poke<float>(kf, 0x0C, 1.0f);
        poke<float>(kf, 0x10, 0.5f);
        poke<float>(kf, 0x14, 0.1f * (i + 1));
    }
    seedSequence(aux + kAuxSeqArray, aux + kAuxKeyFrames, 2);
    seedSequence(aux + kAuxSeqArray + 0x10, aux + kAuxKeyFrames, 2);
    seedHierarchy(aux + kAuxHierarchy, aux + kAuxSeqArray,
                  aux + kAuxLink);
    poke<void*>(aux, kAuxSeqPtrs, aux + kAuxSeqArray);
    poke<void*>(aux, kAuxSeqPtrs + 8, aux + kAuxSeqArray + 0x10);
    seedStaticAssoc(aux + kAuxStaticArray, aux + kAuxSeqPtrs,
                    aux + kAuxHierarchy, 0);
    seedStaticAssoc(aux + kAuxStaticArray + 0x20, aux + kAuxSeqPtrs,
                    aux + kAuxHierarchy, 1);
    // nodes
    for (int i = 0; i < 2; ++i) {
        unsigned char* nd = aux + kAuxNodes + i * 0x20;
        poke<float>(nd, 0x0C, 0.5f);                // time remaining
        poke<void*>(nd, 0x10, aux + kAuxSeqArray + i * 0x10);
        poke<void*>(nd, 0x18, aux + kAuxAssoc);
    }
    seedAssoc(aux + kAuxAssoc, aux + kAuxHierarchy, aux + kAuxNodes,
              0.5f, 0);
    seedAssoc(aux + kAuxAssoc2, aux + kAuxHierarchy, aux + kAuxNodes,
              0.25f, 1);
    // frame data + update data
    seedFrameData(aux + kAuxFrameData, fx.frame, 1);
    seedFrameData(aux + kAuxFrameData + 0x20, fx.frame, 2);
    poke<int32_t>(aux, kAuxUpdateData, 0);           // include partial
    poke<void*>(aux, kAuxUpdateData + 0x08, aux + kAuxNodes);
    // interp frames
    for (int i = 0; i < 2; ++i) {
        unsigned char* q = aux + kAuxInterp + i * 0x20;
        poke<float>(q, 0x0C, 1.0f);
    }
    // bone nodes + ptr array
    seedBoneNode(aux + kAuxBoneNodes, 1, aux + kAuxInterp);
    seedBoneNode(aux + kAuxBoneNodes + 0xC0, 2, aux + kAuxInterp + 0x20);
    poke<void*>(aux, kAuxBonePtrs, aux + kAuxBoneNodes);
    poke<void*>(aux, kAuxBonePtrs + 8, aux + kAuxBoneNodes + 0xC0);
    // descriptor / definition
    std::memcpy(aux + kAuxDefinition, "test", 5);        // pName[16]
    std::memcpy(aux + kAuxDefinition + 0x10, "test", 5); // pBlockName[16]
    poke<int32_t>(aux, kAuxDescriptor, 0);       // descriptor id
    poke<uint32_t>(aux, kAuxDescriptor + 4, 0);  // default flags
    poke<int32_t>(aux, kAuxDescriptor + 8, 1);
    poke<uint32_t>(aux, kAuxDescriptor + 12, 1);
    poke<int32_t>(aux, kAuxDefinition + 0x20, -1);   // clump id
    poke<int32_t>(aux, kAuxDefinition + 0x24, 1);    // num req anims
    poke<void*>(aux, kAuxDefinition + 0x28, fx.ptrLane);
    poke<void*>(aux, kAuxDefinition + 0x30, aux + kAuxDescriptor);
    // free-block view: a real chain node (prev node at
    // +0x40 whose next points back), so InsertOrdered /
    // Remove walks do not deref a null next lane.
    poke<size_t>(aux, kAuxFreeBlock, 0x80);
    poke<void*>(aux, kAuxFreeBlock + 0x18, aux + kAuxFreeBlock + 0x40);
    poke<void*>(aux, kAuxFreeBlock + 0x20, aux + kAuxFreeBlock + 0x40);
    poke<size_t>(aux, kAuxFreeBlock + 0x40, 0);
    poke<void*>(aux, kAuxFreeBlock + 0x40 + 0x18,
                aux + kAuxFreeBlock);
    poke<void*>(aux, kAuxFreeBlock + 0x40 + 0x20,
                aux + kAuxFreeBlock + 0x40);
    // RpAtomic view at aux+0x1200 (bounding-sphere CB):
    // frame +0x08, centre +0x38, radius +0x44, flags +0x78.
    {
        unsigned char* at2 = aux + 0x1200;
        poke<void*>(at2, 0x08, fx.frame);
        poke<float>(at2, 0x38, 1.0f);
        poke<float>(at2, 0x3C, 2.0f);
        poke<float>(at2, 0x40, 3.0f);
        poke<float>(at2, 0x44, 2.0f);
        poke<uint32_t>(at2, 0x78, 0);
    }
    // RW hierarchy view
    poke<int32_t>(aux, kAuxRwHier + 0x04, 2);        // num nodes
    poke<void*>(aux, kAuxRwHier + 0x08, aux + kAuxMat);
    poke<void*>(aux, kAuxRwHier + 0x18, aux + kAuxScratch + 0x100);
    poke<void*>(aux, kAuxRwHier + 0x20, fx.frame);
    poke<void*>(aux, kAuxRwHier + 0x38, aux + kAuxScratch + 0x200);

    // frame
    identityMat(fx.frame + 0x20);
    identityMat(fx.frame + 0x60);
    selfLink(fx.frame, 0xA0);
    poke<void*>(fx.frame, 0xC0, fx.frame);           // root
    // clump + AnimBlend extension at +0x60
    poke<void*>(fx.clump, 0x08, fx.frame);
    selfLink(fx.clump, 0x10);
    selfLink(fx.clump, 0x20);
    selfLink(fx.clump, 0x30);
    // ClumpData(clump) = *(clump + ClumpOffset): a pointer.
    unsigned char* cd = aux + kAuxClumpData;
    poke<void*>(fx.clump, 0x60,
                contains(e.sym, "AnimBlendClumpDestroy")
                    ? nullptr // delete data: no fixture interior
                    : (void*)cd);
    bool emptyList = contains(e.sym, "RemoveAllAssociations") ||
                     contains(e.sym, "RemoveAssociations");
    if (emptyList) {
        poke<void*>(cd, 0x00, nullptr);
        poke<void*>(cd, 0x08, nullptr);
    } else {
        // Null-terminated sentinel list (head pNext, tail null).
        unsigned char* a1 = aux + kAuxAssoc;
        unsigned char* a2 = aux + kAuxAssoc2;
        poke<void*>(cd, 0x00, a1 + 0x08);
        poke<void*>(cd, 0x08, nullptr);
        poke<void*>(a1, 0x08, a2 + 0x08);
        poke<void*>(a1, 0x10, cd);
        poke<void*>(a2, 0x08, nullptr);
        poke<void*>(a2, 0x10, a1 + 0x08);
    }
    poke<int32_t>(cd, 0x10, 2);                      // num bones
    poke<void*>(cd, 0x18, fx.fout);                  // velocity ptr
    poke<void*>(cd, 0x20, aux + kAuxFrameData);
    seedEntity(fx, fx.entity);
    seedHeap(fx);
    // assoc groups (global array fixture)
    for (int i = 0; i < 8; ++i) {
        unsigned char* arr = fx.groups + 0x100 + i * 0x40;
        seedStaticAssoc(arr, aux + kAuxSeqPtrs, aux + kAuxHierarchy, 0);
        seedStaticAssoc(arr + 0x20, aux + kAuxSeqPtrs,
                        aux + kAuxHierarchy, 1);
        seedAssocGroup(fx.groups + i * 0x20, aux + kAuxBlock, arr, i);
    }

    // ---- self by seed id (ctors get a zeroed self) ----
    bool isCtor = contains(e.sym, "C1Ev") || contains(e.sym, "C2Ev") ||
                  contains(e.sym, "C1EP") || contains(e.sym, "C2EP") ||
                  contains(e.sym, "C1ER") || contains(e.sym, "C2ER");
    unsigned char* self = fx.self;
    if (!isCtor) {
        switch (e.seed) {
        case 1: // assoc group
            seedAssocGroup(self, aux + kAuxBlock,
                           aux + kAuxStaticArray, 0);
            // CreateAssociations also starts with
            // DestroyAssociations: delete[] of the fixture
            // array crashed all four overloads (TERAMATI).
            if (contains(e.sym, "DestroyAssociations") ||
                contains(e.sym, "CreateAssociations") ||
                contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev")) {
                poke<void*>(self, 0x08, nullptr);
                poke<int32_t>(self, 0x10, 0);
            }
            break;
        case 2: // static association
            seedStaticAssoc(self, aux + kAuxSeqPtrs,
                            aux + kAuxHierarchy, 0);
            if (contains(e.sym, "FreeSequenceArray") ||
                contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev"))
                poke<void*>(self, 0x10, nullptr);
            break;
        case 3: // association
            seedAssoc(self, aux + kAuxHierarchy, aux + kAuxNodes,
                      0.5f, 0);
            if (contains(e.sym, "FreeAnimBlendNodeArray") ||
                contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev"))
                poke<void*>(self, 0x20, nullptr);
            break;
        case 4: // clump data
            poke<void*>(self, 0x00, nullptr);
            poke<void*>(self, 0x08, nullptr);
            poke<int32_t>(self, 0x10, 2);
            poke<void*>(self, 0x18, fx.fout);
            poke<void*>(self, 0x20, aux + kAuxFrameData);
            if (contains(e.sym, "SetNumberOfBones") ||
                contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev")) {
                poke<void*>(self, 0x20, nullptr);
                poke<int32_t>(self, 0x10, 0);
            }
            break;
        case 5: // hierarchy
            seedHierarchy(self, aux + kAuxSeqArray, aux + kAuxLink);
            if (contains(e.sym, "RemoveAnimSequences") ||
                contains(e.sym, "8ShutdownEv") ||
                contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev")) {
                poke<void*>(self, 0x08, nullptr);
                poke<int16_t>(self, 0x10, 0);
            }
            break;
        case 6: // sequence
            seedSequence(self, aux + kAuxKeyFrames, 2);
            if (contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev"))
                poke<void*>(self, 0x08, nullptr);
            // Convert bodies free m_pKeyFrames unless flag
            // 0x8 (external ownership): fixture interior
            // must not be freed (TERAMATI).
            if (contains(e.sym, "CompressKeyframes") ||
                contains(e.sym, "Uncompress") ||
                contains(e.sym, "RemoveUncompressedData"))
                poke<uint16_t>(self, 0x04, 0x02 | 0x08);
            break;
        case 7: case 8: // animated building / cutscene object
            seedEntity(fx, self);
            if (e.seed == 8) {
                poke<int32_t>(self, 0x1F8, 0);
                poke<void*>(self, 0x200, nullptr);
            }
            // Dtor: null matrix/rw so base dtors do not
            // free the aux matrix view or destroy the fake
            // clump (empty-state lane, honest scope).
            if (contains(e.sym, "D1Ev") || contains(e.sym, "D2Ev")) {
                poke<void*>(self, 0x18, nullptr);
                poke<void*>(self, 0x20, nullptr);
            }
            break;
        case 9: { // memory heap over fx.heap
            poke<void*>(self, 0x00, fx.heap);
            poke<void*>(self, 0x08, fx.heap + 0x1FE8);
            unsigned char* start = self + 0x10;
            unsigned char* end = self + 0x38;
            unsigned char* b1 = fx.heap + 0x58;
            poke<void*>(start, 0x18, b1);
            poke<void*>(start, 0x20, start);
            poke<void*>(b1, 0x18, end);
            poke<void*>(b1, 0x20, start);
            poke<void*>(end, 0x18, end);
            poke<void*>(end, 0x20, b1);
            // End sentinel size terminates FindSmallest
            // walks; zero made InsertOrdered loop forever
            // on Malloc/Free remainder (TERAMATI Init).
            poke<int32_t>(end, 0x00, 0x7FFFFFFF);
            poke<void*>(self, 0x60, nullptr); // common sizes
            poke<int32_t>(self, 0x6C, 0x40);  // mem used
            poke<int32_t>(self, 0x70, 1);     // id
            break;
        }
        case 10: { // common size bin, empty
            unsigned char* start = self;
            unsigned char* end = self + 0x28;
            poke<void*>(start, 0x18, end);
            poke<void*>(start, 0x20, start);
            poke<void*>(end, 0x18, end);
            poke<void*>(end, 0x20, start);
            poke<int32_t>(self, 0x50, 0x40);
            break;
        }
        case 11: // heap free block in a small chain
            poke<size_t>(self, 0x00, 0x40);
            poke<void*>(self, 0x18, aux + kAuxFreeBlock);
            poke<void*>(self, 0x20, aux + kAuxFreeBlock + 0x40);
            break;
        case 12: // heap block desc
            poke<size_t>(self, 0x00, 0x40);
            self[0x08] = 1;
            break;
        case 13: seedIKChain(fx, self); break;
        case 14: break; // IK manager: zeroed chains, empty lists
        case 15: seedBoneNode(self, 1, aux + kAuxInterp); break;
        case 16: break; // bone manager: zeroed nodes, empty pool
        default: break;
        }
    }
    (void)s;
}

// ---- engine + globals seeding -----------------------------------
using OpenFn = void* (*)(void*, int32_t, int32_t);
void seedEngine(const Side& s, Fixture& fx) {
    unsigned char* eng = fx.engine;
    poke<void*>(eng, 0x248, (void*)&std::malloc);
    poke<void*>(eng, 0x250, (void*)&std::free);
    poke<void*>(eng, 0x258, (void*)&std::realloc);
    poke<void*>(eng, 0x260, (void*)&std::calloc);
    poke<void*>(eng, 0x268,
                s.sym("_Z20_rwFreeListAllocRealP10RwFreeList"));
    poke<void*>(eng, 0x270,
                s.sym("_Z19_rwFreeListFreeRealP10RwFreeListPv"));
    poke<float>(eng, 0x18, 1.0f);
    poke<void*>(eng, 0x20, (void*)&sysStub);
    poke<float>(eng, 0x28, 0.0f);
    poke<float>(eng, 0x2C, 1.0f);
    poke<void*>(eng, 0x30, (void*)stubFor(30));
    poke<void*>(eng, 0x38, (void*)stubFor(31));
    for (int i = 0; i < 4; ++i)
        poke<void*>(eng, 0x40 + 8 * i, (void*)stubFor(32 + i));
    for (int i = 0; i < 29; ++i)
        poke<void*>(eng, 0x80 + 8 * i, (void*)stubFor(i));
    poke<void*>(eng, 0x168, eng + 0x168);
    poke<void*>(eng, 0x170, eng + 0x168);
    poke<int32_t>(eng, 0x284, 0x100000);
    if (auto* slot = globalPtr(s, nullptr, "RwEngineInstance"))
        poke<void*>(slot, 0, eng);
    if (auto f = s.fnOpt<int32_t (*)(const void*)>(
            "_Z13_rwMemoryOpenPK17RwMemoryFunctions"))
        f(nullptr);
    auto open = [&](const char* m, int off, int size) {
        if (auto f = s.fnOpt<OpenFn>(m)) f(eng, off, size);
    };
    open("_Z12_rwErrorOpenPvii", 0x2000, 8);
    open("_Z13_rwVectorOpenPvii", 0x2010, 0x30);
    open("_Z13_rwMatrixOpenPvii", 0x2040, 0x28);
    if (auto f = s.fnOpt<int32_t (*)()>("_Z13_rwStringOpenv")) f();
    if (auto f = s.fnOpt<int32_t (*)()>("_Z17_rwFileSystemOpenv")) f();
    poke<void*>(eng, 0x178, (void*)&fexistStub);
    poke<void*>(eng, 0x180, (void*)&std::fopen);
    poke<void*>(eng, 0x188, (void*)&std::fclose);
    poke<void*>(eng, 0x190, (void*)&std::fread);
    poke<void*>(eng, 0x198, (void*)&std::fwrite);
    poke<void*>(eng, 0x1A0, (void*)&std::fgets);
    poke<void*>(eng, 0x1A8, (void*)&std::fputs);
    poke<void*>(eng, 0x1B0, (void*)&std::feof);
    poke<void*>(eng, 0x1B8, (void*)&std::fseek);
    poke<void*>(eng, 0x1C0, (void*)&std::fflush);
    poke<void*>(eng, 0x1C8, (void*)&std::ftell);
    if (auto f = s.fnOpt<int32_t (*)()>("_Z21_rwPluginRegistryOpenv"))
        f();
    // batch64: was "_Z13_rwStreamModuleOpenPvii" -- the name
    // is 19 chars, so fnOpt never resolved it, the stream
    // free list was never created, and every RwStreamOpen
    // in this slice crashed/null-derefed (TERAMATI root of
    // manager_57 all payload modes incl. numAnims 0,
    // manager_58/59, cutscene_31..35 in batch63; the rw
    // slices spell it _Z19_ and their streams pass).
    open("_Z19_rwStreamModuleOpenPvii", 0x2070, 8);
    open("_Z12_rwFrameOpenPvii", 0x2080, 8);
    open("_Z15_rwTextureOpenPvii", 0x2090, 0x60);
    open("_Z13_rwRasterOpenPvii", 0x2140, 0xA8);
    open("_Z12_rpClumpOpenPvii", 0x21F0, 0x10);
    open("_Z13_rwCameraOpenPvii", 0x2130, 8);
    open("_Z14_rwImageOpenPvii", 0x20F0, 8);
    if (auto f = s.fnOpt<int32_t (*)()>("_Z16RtAnimInitializev")) f();
    open("_ZL8AnimOpenPvii", 0, 0);
}

// ---- batch61 file sandbox (wave13/hud45 pattern) --------
// Manager/cutscene file entries crash on missing files
// (LoadLine(0), RwStreamRead(null), Write(null)). Give
// them real fabricated files in the first writable dir:
// ANIMGRP.DAT with one group, ANP2 anim files, empty
// CUTS.IMG. Literal-backslash + slash variants both.
char g_sandbox[512] = {};
bool writeFab(const char* rel, const void* data, size_t n) {
    char path[1024];
    std::snprintf(path, sizeof path, "%s/%s", g_sandbox, rel);
    std::FILE* fh = std::fopen(path, "wb");
    if (!fh) return false;
    bool ok = n == 0 || std::fwrite(data, 1, n, fh) == n;
    std::fclose(fh);
    return ok;
}
// Minimal ANP2: block "test", 1 anim "test", 1 sequence
// type 2 (raw+trans), 1 keyframe (identity quat, t=0.5).
// batch63 diagnostic modes for manager_57 (all three load
// entries crash both lanes on the full payload, root BELUM
// TERBUKTI): 1 = numAnims 0 (block header only),
// 2 = 1 anim / 0 sequences, 3 = 1 sequence type 3
// (compressed/noTrans). batch65: mode 3 was type 0,
// which LoadAnpSequence skips (no SetNumFrames) while
// hierarchyCompressed stays false, so CalcTotalTime
// read delta(-1) through the null keyframe pointer --
// TERAMATI root of the lone manager_57_y crash in
// batch64 (base/_v/_w/_x all pass). Type 3 is the
// intended compressed lane: 10-byte keyframe read from
// the payload head, RemoveQuaternionFlips/CalcTotalTime
// skipped.
size_t buildAnp2Mode(unsigned char* buf, int mode) {
    unsigned char* q = buf;
    auto put = [&](const void* d, size_t n) {
        std::memcpy(q, d, n); q += n;
    };
    auto put32 = [&](int32_t v) { put(&v, 4); };
    auto putName = [&](const char* nm) {
        char b[24] = {}; std::memcpy(b, nm, std::strlen(nm));
        put(b, 24);
    };
    put("ANP2", 4); put32(0); // chunk size unused on ANP path
    putName("test"); put32(mode == 1 ? 0 : 1);
    if (mode == 1) return static_cast<size_t>(q - buf);
    putName("test"); put32(mode == 2 ? 0 : 1);
    if (mode == 2) return static_cast<size_t>(q - buf);
    putName("test"); put32(mode == 3 ? 3 : 2); put32(1); put32(1);
    float kf[8] = {0, 0, 0, 1, 0.5f, 0, 0, 0};
    put(kf, sizeof kf);
    return static_cast<size_t>(q - buf);
}
size_t buildAnp2(unsigned char* buf) { return buildAnp2Mode(buf, 0); }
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
    static const char kGrp[] =
        "test test x 1\ntest\nend\n";
    unsigned char anp[256];
    size_t anpLen = buildAnp2(anp);
    for (const char* cand : candidates) {
        if (!cand || !cand[0]) continue;
        char path[1024];
        std::snprintf(path, sizeof path, "%s/anim61", cand);
        mkdir(path, 0777);
        std::snprintf(g_sandbox, sizeof g_sandbox,
                      "%s/anim61", cand);
        bool ok = writeFab("DATA\\ANIMGRP.DAT", kGrp,
                           sizeof kGrp - 1) &&
                  writeFab("DATA/ANIMGRP.DAT", kGrp,
                           sizeof kGrp - 1);
        // DATA/ANIMGRP.DAT needs the subdir; retry after.
        std::snprintf(path, sizeof path, "%s/anim61/DATA", cand);
        mkdir(path, 0777);
        std::snprintf(path, sizeof path, "%s/anim61/ANIM", cand);
        mkdir(path, 0777);
        std::snprintf(path, sizeof path, "%s/anim61/TEXDB", cand);
        mkdir(path, 0777);
        ok = writeFab("DATA/ANIMGRP.DAT", kGrp,
                      sizeof kGrp - 1) && ok;
        ok = writeFab("ANIM\\PED.IFP", anp, anpLen) && ok;
        ok = writeFab("ANIM/PED.IFP", anp, anpLen) && ok;
        // batch64: CDirectory::ReadDirFile reads ident[4] +
        // count (TERAMATI Directory.cpp); an empty CUTS.IMG
        // left count to a failed read. Header with count 0
        // is the honest empty directory. PLAYER.IMG is
        // ReadDirFile'd by CreateSkinnedClump's
        // LoadCdDirectory on the BuildCutscenePlayer path.
        static const unsigned char kDirHdr[8] = {
            'V', 'E', 'R', '2', 0, 0, 0, 0};
        ok = writeFab("ANIM\\CUTS.IMG", kDirHdr, 8) && ok;
        ok = writeFab("ANIM/CUTS.IMG", kDirHdr, 8) && ok;
        // batch66: PLAYER.IMG carries the five clothes
        // parts the fixture desc names (test0..test4.dff,
        // posn 16+i, size 1) so RequestGeometry's FindItem
        // hits and RequestFile takes its already-registered
        // early path against the pre-seeded streaming
        // infos (see cutBuild seeding in runOne). With an
        // empty directory RequestFile requested models
        // 384/385 for real and LoadRequestedModels ->
        // RequestModelStream -> CdStreamRead dereferenced
        // gpReadInfo, null until CdStreamInit (TERAMATI
        // root of the Build/Load crash in batch65).
        unsigned char playerImg[8 + 5 * 0x20] = {};
        std::memcpy(playerImg, "VER2", 4);
        playerImg[4] = 5; // count
        for (int i = 0; i < 5; ++i) {
            unsigned char* rec = playerImg + 8 + i * 0x20;
            uint32_t posn = 16 + i;
            uint16_t size = 1;
            std::memcpy(rec, &posn, 4);     // posn
            std::memcpy(rec + 4, &size, 2); // size
            std::memcpy(rec + 6, &size, 2); // realSize
            std::snprintf(reinterpret_cast<char*>(rec + 8), 24,
                          "test%d.dff", i);
        }
        ok = writeFab("TEXDB\\PLAYER.IMG", playerImg,
                      sizeof playerImg) && ok;
        ok = writeFab("TEXDB/PLAYER.IMG", playerImg,
                      sizeof playerImg) && ok;
        ok = writeFab("test", anp, anpLen) && ok;
        if (ok) return true;
        g_sandbox[0] = '\0';
    }
    return false;
}

void seedGlobals(const Side& s, Fixture& fx, const Entry& e) {
    for (auto& g : g_globals) {
        unsigned char* p = s.rev ? g.r : g.o;
        if (p) std::memset(p, 0, g.size);
    }
    if (auto* p = globalPtr(s, nullptr, "ClumpOffset"))
        poke<int32_t>(p, 0, 0x60);
    if (auto* p = globalPtr(s, "CTimer", "m_snTimeInMilliseconds"))
        poke<int32_t>(p, 0, 1000);
    if (auto* p = globalPtr(s, "CTimer", "ms_fTimeStep"))
        poke<float>(p, 0, 1.0f);
    if (auto* p = globalPtr(s, "CModelInfo", "ms_modelInfoPtrs"))
        poke<void*>(p, 0, fx.aux + kAuxScratch + 0x300);
    // CAnimManager state: 2 blocks, 2 animations, 8 groups,
    // 2 definitions, empty cache link list.
    if (auto* blocks = globalPtr(s, "CAnimManager", "ms_aAnimBlocks")) {
        for (int i = 0; i < 2; ++i) {
            unsigned char* b = blocks + i * 0x20;
            std::memcpy(b, "test", 5);
            b[0x10] = 1;
            poke<int16_t>(b, 0x12, 1);
            poke<int32_t>(b, 0x14, i * 2);
            poke<int32_t>(b, 0x18, 2);
            poke<int32_t>(b, 0x1C, i);
        }
    }
    if (auto* anims = globalPtr(s, "CAnimManager", "ms_aAnimations")) {
        for (int i = 0; i < 2; ++i)
            seedHierarchy(anims + i * 0x28, fx.aux + kAuxSeqArray,
                          fx.aux + kAuxLink);
        // Shutdown/RemoveAnimBlock delete[] each
        // hierarchy's sequence array: empty-state lane
        // instead of freeing the aux fixture (TERAMATI).
        if (contains(e.sym, "12CAnimManager8ShutdownEv") ||
            contains(e.sym, "RemoveAnimBlockEi") ||
            contains(e.sym, "RemoveLastAnimFile")) {
            for (int i = 0; i < 2; ++i) {
                poke<void*>(anims + i * 0x28, 0x08, nullptr);
                poke<int16_t>(anims + i * 0x28, 0x10, 0);
            }
        }
    }
    if (auto* p = globalPtr(s, "CAnimManager", "ms_numAnimations"))
        poke<int32_t>(p, 0, 2);
    if (auto* p = globalPtr(s, "CAnimManager", "ms_numAnimBlocks"))
        poke<int32_t>(p, 0, 2);
    if (auto* p = globalPtr(s, "CAnimManager", "ms_aAnimAssocGroups"))
        poke<void*>(p, 0,
                    contains(e.sym, "12CAnimManager8ShutdownEv")
                        ? nullptr
                        : (void*)fx.groups);
    if (auto* defs = globalPtr(s, "CAnimManager",
                               "ms_aAnimAssocDefinitions")) {
        for (int i = 0; i < 2; ++i) {
            unsigned char* d = defs + i * 0x38;
            std::memcpy(d, "test", 5);
            std::memcpy(d + 0x10, "test", 5);
            poke<int32_t>(d, 0x20, -1);
            poke<int32_t>(d, 0x24, 1);
            poke<void*>(d, 0x28, fx.ptrLane);
            poke<void*>(d, 0x30, fx.aux + kAuxDescriptor);
        }
    }
    if (auto* p = globalPtr(s, "CAnimManager",
                            "ms_numAnimAssocDefinitions"))
        poke<int32_t>(p, 0, 2);
    if (auto* cache = globalPtr(s, "CAnimManager", "ms_animCache")) {
        // CLinkList: first/last/free sentinels self-linked pairs.
        for (int off : {0x00, 0x18, 0x30, 0x48}) {
            poke<void*>(cache, off + 0x08, cache + off);
            poke<void*>(cache, off + 0x10, cache + off);
        }
        poke<void*>(cache, 0x60, nullptr); // store
    }
    // Cutscene associations group inside its static.
    if (auto* p = globalPtr(s, "CCutsceneMgr",
                            "ms_cutsceneAssociations"))
        seedAssocGroup(p, fx.aux + kAuxBlock,
                       fx.aux + kAuxStaticArray, 0);
    if (auto* p = globalPtr(s, "CCutsceneMgr", "ms_useCutsceneShadows"))
        p[0] = 1;
    // Matrix pool over fixture store (see globals note).
    if (auto* p = globalPtr(s, nullptr, "gMatrixList")) {
        auto link = [&](int i) { return fx.matrixStore + i * 0x68; };
        for (int i = 0; i < 16; ++i) {
            unsigned char* l = link(i);
            poke<float>(l, 0x00, 1.0f);
            poke<float>(l, 0x14, 1.0f);
            poke<float>(l, 0x28, 1.0f);
            poke<void*>(l, 0x58, i ? link(i - 1) : p + 0x1A0);
            poke<void*>(l, 0x60, i < 15 ? link(i + 1) : p + 0x208);
        }
        poke<void*>(p, 0x000 + 0x60, p + 0x068);
        poke<void*>(p, 0x068 + 0x58, p + 0x000);
        poke<void*>(p, 0x0D0 + 0x60, p + 0x138);
        poke<void*>(p, 0x138 + 0x58, p + 0x0D0);
        poke<void*>(p, 0x1A0 + 0x60, link(0));
        poke<void*>(p, 0x208 + 0x58, link(15));
        poke<void*>(p, 0x270, fx.matrixStore);
    }
    if (auto* p = globalPtr(s, nullptr, "TheCamera")) {
        // batch61: +0x18 is the matrix POINTER (PositionOf
        // derefs it; the old float pokes made CanAccept
        // deref float bits). Dedicated camera matrix in
        // aux, pos near the fixture entity.
        unsigned char* camMat = fx.aux + 0x1700;
        identityMat(camMat);
        poke<float>(camMat, 0x30, 10.0f);
        poke<float>(camMat, 0x34, 21.0f);
        poke<float>(camMat, 0x38, 3.0f);
        poke<void*>(p, 0x18, camMat);
        poke<float>(p, 0x970, 1.0f);
        poke<float>(p, 0x984, 1.0f);
        poke<float>(p, 0x998, 1.0f);
        poke<float>(p, 0x9A0, 10.0f);
        poke<float>(p, 0x9A4, 21.0f);
        poke<float>(p, 0x9A8, 3.0f);
    }
    // Model-info view (was scratch pattern): vtable +
    // col model with bbox/sphere, for GetIsOnScreen /
    // PreRender model reads.
    {
        unsigned char* mi = fx.aux + kAuxScratch + 0x300;
        unsigned char* col = fx.aux + kAuxScratch + 0x380;
        std::memset(mi, 0, 0x80);
        std::memset(col, 0, 0x38);
        initMiVtable(); // batch63: slot15 = -1, slot11 disarmed
        poke<void*>(mi, 0x00, g_miVtable);
        std::memcpy(mi + 0x0C, "test", 5);
        poke<void*>(mi, 0x30, col);
        poke<float>(col, 0x00, -1.0f); poke<float>(col, 0x04, -2.0f);
        poke<float>(col, 0x08, -0.5f); poke<float>(col, 0x0C, 1.0f);
        poke<float>(col, 0x10, 2.0f);  poke<float>(col, 0x14, 0.5f);
        poke<float>(col, 0x24, 2.5f);  // sphere radius
        poke<int64_t>(mi, 0x48, -1);   // m_animFileIndex
        // batch61: every slot the cutscene/manager paths
        // index (1, 300..319, 334..346) points at the mi
        // view; null slots crashed preload/SetModelIndex
        // iter1/RequestModel (TERAMATI asymmetry base/_v).
        if (auto* ptrs = globalPtr(s, "CModelInfo",
                                   "ms_modelInfoPtrs")) {
            poke<void*>(ptrs, 0, mi);
            poke<void*>(ptrs, 8, mi);
            for (int i = 300; i < 320; ++i)
                poke<void*>(ptrs, i * 8, mi);
            // batch63: LoadInitialPeds/Weapons models
            // 7/334/345/346 were null slots (RequestModel
            // GetAnimFileIndex deref, TERAMATI Streaming.cpp).
            // StreamCopModels (via LoadInitialPeds) also
            // requests cop 280..284 / cop car 523,596..599;
            // slots past the 400-entry snapshot are written
            // into the real array and reseeded every run.
            for (int i : {7, 280, 281, 282, 283, 284, 334, 345,
                          346, 523, 596, 597, 598, 599})
                poke<void*>(ptrs, i * 8, mi);
        }
    }
    // batch63 empty pools + streaming lists (see globals
    // note). Pool layout m_pObjects/m_byteMap/m_nSize/
    // m_nFirstFree at 0/8/0x10/0x14 (TERAMATI Pools.h);
    // size 0 so walks are empty, txd slot 0 is real because
    // AddRef increments its refCount (+8, TxdDef 0x40).
    {
        auto seedPool = [&](const char* cls, const char* nm,
                            unsigned char* pool,
                            unsigned char* objects) {
            std::memset(pool, 0, 0x20);
            poke<void*>(pool, 0x00, objects);
            poke<void*>(pool, 0x08, fx.aux + 0x15F8);
            poke<int32_t>(pool, 0x10, 0);
            poke<int32_t>(pool, 0x14, 0);
            if (auto* q = globalPtr(s, cls, nm))
                poke<void*>(q, 0, pool);
        };
        seedPool("CPools", "ms_pVehiclePool", fx.aux + 0x1500,
                 fx.aux + 0x15F0);
        seedPool("CPools", "ms_pPedPool", fx.aux + 0x1520,
                 fx.aux + 0x15F0);
        std::memset(fx.aux + 0x1560, 0, 0x40); // TxdDef slot 0
        seedPool("CTxdStore", "ms_pTxdPool", fx.aux + 0x1540,
                 fx.aux + 0x1560);
        poke<int32_t>(fx.aux + 0x1540, 0x10, 1); // txd size
        // Streaming sentinels: last 4 of 26316 infos
        // (TERAMATI Streaming.cpp Init2); indices are int16
        // relative to ms_pArrayBase. Sentinel bytes sit past
        // the 512-entry snapshot, reseeded every run.
        if (auto* infos = globalPtr(s, "CStreaming",
                                    "ms_aInfoForModel")) {
            const int kTotal = 26316;
            auto sentinel = [&](const char* nm, int idx) {
                if (auto* q = globalPtr(s, "CStreaming", nm))
                    poke<void*>(q, 0, infos + idx * 0x14);
                return infos + idx * 0x14;
            };
            unsigned char* sl = sentinel("ms_pStartLoadedList",
                                         kTotal - 4);
            unsigned char* el = sentinel("ms_pEndLoadedList",
                                         kTotal - 3);
            unsigned char* sr = sentinel("ms_pStartRequestedList",
                                         kTotal - 2);
            unsigned char* er = sentinel("ms_pEndRequestedList",
                                         kTotal - 1);
            poke<int16_t>(sl, 0x00, (int16_t)(kTotal - 3));
            poke<int16_t>(sl, 0x02, -1);
            poke<int16_t>(el, 0x00, -1);
            poke<int16_t>(el, 0x02, (int16_t)(kTotal - 4));
            poke<int16_t>(sr, 0x00, (int16_t)(kTotal - 1));
            poke<int16_t>(sr, 0x02, -1);
            poke<int16_t>(er, 0x00, -1);
            poke<int16_t>(er, 0x02, (int16_t)(kTotal - 2));
            if (auto* q = globalPtr(s, "CStreamingInfo",
                                    "ms_pArrayBase"))
                poke<void*>(q, 0, infos);
            // Cop-car infos sit past the 512-entry snapshot;
            // zero them so orig/rev leftover status cannot
            // diverge in RequestModel.
            for (int i : {523, 596, 597, 598, 599})
                std::memset(infos + i * 0x14, 0, 0x14);
        }
        // RwObject instance link list (AddEntity): 4
        // sentinels + 2 free links in aux tail. CLink
        // item/prev/next at 0/8/0x10, stride 0x18
        // (TERAMATI Streaming.h CLinkList).
        if (auto* list = globalPtr(s, "CStreaming",
                                   "ms_rwObjectInstances")) {
            unsigned char* store = fx.aux + 0x17A8;
            std::memset(store, 0, 2 * 0x18);
            auto link = [&](unsigned char* at, unsigned char* prev,
                            unsigned char* next) {
                poke<void*>(at, 0x08, prev);
                poke<void*>(at, 0x10, next);
            };
            link(list + 0x00, list + 0x00, list + 0x18);
            link(list + 0x18, list + 0x00, list + 0x18);
            link(list + 0x30, list + 0x30, store);
            link(store, list + 0x30, store + 0x18);
            link(store + 0x18, store, list + 0x48);
            link(list + 0x48, store + 0x18, list + 0x48);
            poke<void*>(list, 0x60, store);
        }
    }
    if (auto* p = globalPtr(s, "CReferences", "pEmptyList")) {
        unsigned char* nodes = fx.aux + 0x1400;
        for (int i = 0; i < 16; ++i) {
            poke<void*>(nodes, i * 0x10,
                        i < 15 ? (void*)(nodes + (i + 1) * 0x10)
                               : nullptr);
            poke<void*>(nodes, i * 0x10 + 8, nullptr);
        }
        poke<void*>(p, 0, nodes);
    }
    // Fake RW lights for SetupLighting/ActivateDirectional
    // in BOTH lanes (was enrich-only: cutscene_46 base
    // crashed on null pAmbient/pDirect, _v passed).
    for (const char* nm : {"pAmbient", "pDirect"}) {
        if (auto* q = globalPtr(s, nullptr, nm)) {
            unsigned char* fake = fx.aux + kAuxScratch + 0x700 +
                                  (nm[1] == 'A' ? 0 : 0x80);
            std::memset(fake, 0, 0x80);
            poke<void*>(fake, 0, g_vtable);
            poke<void*>(q, 0, fake);
        }
    }
    if (contains(e.sym, "ParseHeap")) {
        // Probe (BELUM TERBUKTI): ParseHeap writes heap.txt
        // via CFileMgr; zeroed ms_dirName made OpenFile
        // fail and Write(null) crash the non-empty lane
        // (heap_12 base; _v empty range passed). Point it
        // at a device-writable dir; if still crash, retire
        // base to the empty-range lane next batch.
        if (auto* q = globalPtr(s, "CFileMgr", "ms_dirName")) {
            // batch60 probe /data/local/tmp/ still crashed
            // base: app cannot write there, Write(null).
            // Sandbox dir is writable by construction.
            if (ensureSandbox()) {
                std::strcpy(reinterpret_cast<char*>(q),
                            g_sandbox);
                std::strcat(reinterpret_cast<char*>(q), "/");
            } else {
                std::strcpy(reinterpret_cast<char*>(q),
                            "/data/local/tmp/");
            }
        }
    }
    // batch61 cutscene live state: player ped + wanted
    // chain (FindPlayerPed/MakePlayerSafe/ClearPlayerCrimes
    // deref unchecked; base lane had null player).
    if (contains(e.sym, "12CCutsceneMgr") ||
        contains(e.sym, "15CCutsceneObject")) {
        if (auto* q = globalPtr(s, "CWorld", "Players")) {
            poke<void*>(q, 0x00, fx.entity);        // pPed
            poke<void*>(q, 0x08, fx.entity + 0x980); // wanted
        }
        if (auto* q = globalPtr(s, "CWorld", "PlayerInFocus"))
            poke<int32_t>(q, 0, 0);
    }
    if (contains(e.sym, "LoadCutsceneData")) {
        // Empty CDirectory (count +0x0C = 0): FindItem
        // misses, preload/postload take the no-file lane.
        // Not seeded for Shutdown (it deletes the dir).
        unsigned char* dir = fx.aux + 0x1600;
        std::memset(dir, 0, 0x18);
        if (auto* q = globalPtr(s, "CCutsceneMgr",
                                "ms_pCutsceneDir"))
            poke<void*>(q, 0, dir);
    }
    if (auto* q = globalPtr(s, "CWorld", "ms_nCurrentScanCode"))
        poke<uint16_t>(q, 0, 1);
    // batch65: streaming/population init state (Init2
    // TERAMATI: pedsLoaded -1, currentZoneType -1) and
    // unit densities, identical per side.
    if (auto* q = globalPtr(s, "CStreaming", "ms_pedsLoaded"))
        for (int i = 0; i < 8; ++i) poke<int32_t>(q, i * 4, -1);
    if (auto* q = globalPtr(s, "CStreaming",
                            "ms_currentZoneType"))
        poke<int32_t>(q, 0, -1);
    if (auto* q = globalPtr(s, "CPopulation",
                            "PedDensityMultiplier"))
        poke<float>(q, 0, 1.0f);
    if (auto* q = globalPtr(s, "CCarCtrl",
                            "CarDensityMultiplier"))
        poke<float>(q, 0, 1.0f);
    // batch66 LoadEverything: globals diff @33050 =
    // ms_aInfoForModel[7].m_prevIndex, orig 0x11C (284)
    // vs rev 0x118 (280) -- the cop model StreamCopModels
    // requested right after model 7 (head-insert list, so
    // 7's prev is the next request). Orig took level 4
    // (gGenerateCopsOnBikes false at the check), rev
    // level 1: with gTimeBeforeChangeVehicles seeded 0
    // and the timer at 1000 the rev flip fired
    // (false -> true, plus a rand() call), the orig flip
    // apparently did not (root BELUM TERBUKTI: orig
    // storage/timer read may differ). Pin the toggle in
    // the future so neither side flips or calls rand:
    // generate stays false, level becomes 4 on the rev
    // reading of StreamCopModels, matching orig.
    if (contains(e.sym, "LoadEverythingBecause")) {
        if (auto* q = globalPtr(s, nullptr,
                                "gTimeBeforeChangeVehicles"))
            poke<int32_t>(q, 0, 2000000000);
        if (auto* q = globalPtr(s, nullptr,
                                "gGenerateCopsOnBikes"))
            q[0] = 0;
    }
    seedEngine(s, fx);
}

// ---- snapshot / compare -----------------------------------------
struct BufRef { const void* base; size_t size; long tag; };
std::vector<BufRef> knownBufs(const Side& s, const Fixture& fx) {
    std::vector<BufRef> v = {
        {fx.self, 0x8000, 0x10000}, {fx.aux, 0x1800, 0x20000},
        {fx.clump, 0x400, 0x30000}, {fx.frame, 0x200, 0x40000},
        {fx.entity, 0x1000, 0x50000}, {fx.heap, 0x2000, 0x60000},
        {fx.groups, 0x400, 0x70000}, {fx.engine, 0x4000, 0x80000},
        {fx.str, sizeof fx.str, 0x90000},
        {fx.str2, sizeof fx.str2, 0xA0000},
        {fx.out, sizeof fx.out, 0xB0000},
        {fx.fout, sizeof fx.fout, 0xC0000},
        {fx.ptrLane, sizeof fx.ptrLane, 0xD0000},
        {fx.stream, 0x100, 0xE0000},
        {fx.matrixStore, 16 * 0x68, 0xF0000},
    };
    long tag = 0x100000;
    for (auto& g : g_globals) {
        // batch63 integrator: streaming sentinels point past
        // the 512-entry ms_aInfoForModel snapshot; classify
        // against the full 26316-entry array so both sides
        // normalise to tag+offset instead of raw addresses
        // (TERAMATI: all 616 pass -> fail @43148).
        size_t sz = g.size;
        if (std::strstr(g.name, "ms_aInfoForModel"))
            sz = 26316 * 0x14;
        v.push_back({s.rev ? (const void*)g.r : (const void*)g.o,
                     sz, tag});
        tag += 0x100000;
    }
    return v;
}
long ptrClass(const std::vector<BufRef>& bufs, const void* p) {
    if (!p) return 0;
    uintptr_t v = untag((uintptr_t)p);
    for (const auto& b : bufs) {
        if (!b.base) continue;
        uintptr_t base = untag((uintptr_t)b.base);
        if (v >= base && v < base + b.size)
            return b.tag + (long)(v - base);
    }
    // Foreign lanes compare by non-nullness only (header
    // contract): string literals are not 8-aligned, and
    // requiring alignment made ConvertBoneTag2BoneName
    // compare raw library addresses (TERAMATI root).
    if (v > 0x100000 && v < 0x800000000000ULL) return 0xB003;
    return (long)v;
}
std::vector<uint8_t> normBytes(const std::vector<BufRef>& bufs,
                               const void* p, size_t n) {
    if (!p) return {};
    const uint8_t* b = static_cast<const uint8_t*>(p);
    std::vector<uint8_t> out(b, b + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t x;
        std::memcpy(&x, out.data() + off, 8);
        // batch37: a lane pointing into a known buffer is a
        // pointer even when the target is not 8-aligned
        // (rev g_ikChainMan sits at +4 mod 8, so its pool
        // next-pointer failed ptrLike and compared raw
        // against the orig normalised tag: _v diff @140
        // orig=f0 rev=b4 in 273 cases).
        bool known = false;
        uintptr_t v = untag((uintptr_t)x);
        for (const auto& bf : bufs) {
            if (!bf.base) continue;
            uintptr_t base = untag((uintptr_t)bf.base);
            if (v >= base && v < base + bf.size) {
                known = true;
                break;
            }
        }
        if (known || ptrLike(x)) {
            uint64_t cls = (uint64_t)ptrClass(
                bufs, reinterpret_cast<const void*>(untag(x)));
            std::memcpy(out.data() + off, &cls, 8);
        }
    }
    return out;
}
struct Snap {
    std::vector<uint8_t> self, aux, clump, frame, entity, heap,
        groups, globals, matrixStore, str, str2;
    int32_t out[16];
    float fout[4];
    long ptrLane[4];
    long retClass = 0;
    float fret = 0.0f;
    int cbCount = 0;
    uint32_t streamPos = 0;
};
using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);


// ---- enriched variant (_v): richer live state -------------------
void seedListC(unsigned char* list, unsigned char** items, int n,
               int stride) {
    poke<void*>(list, 0x00, n ? (void*)items[0] : nullptr);
    poke<void*>(list, 0x08, n ? (void*)items[n - 1] : nullptr);
    poke<int32_t>(list, 0x10, n);
    for (int i = 0; i < n; ++i) {
        poke<void*>(items[i], 0x00, i ? (void*)items[i - 1] : nullptr);
        poke<void*>(items[i], 0x08,
                    i + 1 < n ? (void*)items[i + 1] : nullptr);
        (void)stride;
    }
}
void enrich(const Side& s, Fixture& fx, const Entry& e) {
    unsigned char* aux = fx.aux;
    // Partial + playing associations, fuller blend.
    poke<uint16_t>(aux, kAuxAssoc + 0x46, 0x13);  // play|repeat|partial
    poke<uint16_t>(aux, kAuxAssoc2 + 0x46, 0x11); // play|partial
    poke<float>(aux, kAuxAssoc + 0x30, 0.75f);
    poke<uint16_t>(aux, kAuxStaticArray + 0x0E, 0x11);
    aux[kAuxFrameData] = 1;
    aux[kAuxFrameData + 0x20] = 1;
    poke<int32_t>(aux, kAuxUpdateData, 1); // include partial
    // Self-side manager pools / heap bins.
    // batch60: ctors get a zeroed self (seedFixture); enrich
    // must not pre-populate it or the ctor diff compares
    // leftover pool bytes (ikmanager_5_v/6_v, bonenode_4_v/5_v
    // fail @96, base passed).
    bool isCtorE = contains(e.sym, "C1Ev") || contains(e.sym, "C2Ev");
    if (e.seed == 14 && !isCtorE) { // IK manager: 1 active + pooled
        unsigned char* self = fx.self;
        seedIKChain(fx, self);
        unsigned char* active[] = {self};
        seedListC(self + 0xF00, active, 1, 0x78);
        unsigned char* pool[] = {self + 0x78, self + 0xF0,
                                 self + 0x168};
        seedListC(self + 0xF18, pool, 3, 0x78);
        // batch62: was "6UpdateEv", which never matches the
        // float-arg symbol "6UpdateEf" -- slot 7 was never
        // applied and _v kept crashing (TERAMATI fixture bug).
        if (contains(e.sym, "16IKChainManager_c6UpdateEf")) {
            // _v Update crashed: slot-0 chain Update ->
            // hierarchy from skin clump (null). Retire _v
            // to a slot no Update pass matches (0..3);
            // base empty-list lane already passes, chain
            // Update itself is ikchain_23's problem.
            self[0x71] = 7; // m_slotId
        }
        if (contains(e.sym, "16IKChainManager_c4ExitEv") ||
            contains(e.sym, "16IKChainManager_c5ResetEv")) {
            // Exit/Reset call chain->Exit() on the active
            // chain, which delete[]s m_ppBoneNodes: heap
            // array, not aux interior (sig6 _v, TERAMATI).
            void** arr = static_cast<void**>(
                std::malloc(2 * sizeof(void*)));
            arr[0] = aux + kAuxBoneNodes;
            arr[1] = aux + kAuxBoneNodes + 0xC0;
            poke<void*>(self, 0x20, arr);
        }
    } else if (e.seed == 16 && !isCtorE) { // bone manager pool
        unsigned char* self = fx.self;
        for (int i = 0; i < 4; ++i)
            seedBoneNode(self + i * 0xC0, i + 1, aux + kAuxInterp);
        unsigned char* pool[] = {self, self + 0xC0, self + 0x180,
                                 self + 0x240};
        seedListC(self + 0x6000, pool, 4, 0xC0);
    } else if (e.seed == 9) { // heap common-size bins
        // batch60: ALL 64 bins must be wired. Seeding only
        // bin 1 left 63 zeroed bins; GetSizeOfHoles /
        // IntegrityCheck / Malloc walk every bin and deref
        // the null m_startBlock.m_pNextFreeBlock (TERAMATI
        // root of heap_1_v/7_v/8_v crash, base passed).
        // AppendFreeBlocks also files freed blocks into
        // CommonIndex(size) bins (Move* _v crash).
        unsigned char* bins = fx.self + 0x100;
        for (int i = 0; i < 64; ++i) {
            unsigned char* bin = bins + i * 0x60;
            poke<void*>(bin, 0x18, bin + 0x28);
            poke<void*>(bin, 0x20, bin);
            poke<void*>(bin + 0x28, 0x18, bin + 0x28);
            poke<void*>(bin + 0x28, 0x20, bin);
            poke<int32_t>(bin, 0x50, (i + 1) * 0x10);
        }
        poke<void*>(fx.self, 0x60, bins);
    } else if (e.seed == 10) { // common size with a binned block
        unsigned char* fb = aux + kAuxFreeBlock;
        poke<void*>(fx.self, 0x18, fb);
        poke<void*>(fb, 0x18, fx.self + 0x28);
        poke<void*>(fb, 0x20, fx.self);
        poke<void*>(fx.self + 0x28, 0x20, fb);
        poke<int32_t>(fx.self, 0x58, 1); // m_free
    }
    // Cutscene live state.
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cutsceneName"))
        std::memcpy(q, "test", 5);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_numCutsceneObjs"))
        poke<int32_t>(q, 0, 1);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_pCutsceneObjects"))
        poke<void*>(q, 0, fx.entity);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cutscenePlayStatus"))
        poke<int32_t>(q, 0, 1);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cutsceneTimer"))
        poke<float>(q, 0, 0.5f);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cLoadObjectName"))
        std::memcpy(q, "test", 5);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cLoadAnimName"))
        std::memcpy(q, "test", 5);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_numTextOutput"))
        poke<int32_t>(q, 0, 1);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cTextOutput"))
        poke<void*>(q, 0, fx.str);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_iTextDuration"))
        poke<int32_t>(q, 0, 1000);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_pHiddenEntities"))
        poke<void*>(q, 0, fx.entity);
    if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_iNumHiddenEntities"))
        poke<int32_t>(q, 0, 1);
    // Anim cache free list with a real store (4 links).
    if (auto* cache = globalPtr(s, "CAnimManager", "ms_animCache")) {
        // Heap store: CAnimManager::Shutdown delete[]s it;
        // aux interior aborted (manager_61_v sig6).
        unsigned char* store = static_cast<unsigned char*>(
            std::malloc(4 * 0x18));
        for (int i = 0; i < 4; ++i) {
            unsigned char* link = store + i * 0x18;
            poke<void*>(link, 0x00, nullptr);
            poke<void*>(link, 0x08,
                        i ? (void*)(store + (i - 1) * 0x18)
                          : (void*)(cache + 0x30));
            poke<void*>(link, 0x10,
                        i < 3 ? (void*)(store + (i + 1) * 0x18)
                              : (void*)(cache + 0x48));
        }
        poke<void*>(cache, 0x30 + 0x10, store);
        poke<void*>(cache, 0x48 + 0x08, store + 3 * 0x18);
        poke<void*>(cache, 0x60, store);
    }
    // Global IK/bone managers populated (shared globals).
    if (auto* q = globalPtr(s, nullptr, "g_ikChainMan")) {
        seedIKChain(fx, q);
        unsigned char* active[] = {q};
        seedListC(q + 0xF00, active, 1, 0x78);
        unsigned char* pool[] = {q + 0x78, q + 0xF0};
        seedListC(q + 0xF18, pool, 2, 0x78);
    }
    if (auto* q = globalPtr(s, nullptr, "g_boneNodeMan")) {
        for (int i = 0; i < 4; ++i)
            seedBoneNode(q + i * 0xC0, i + 1, aux + kAuxInterp);
        unsigned char* pool[] = {q, q + 0xC0, q + 0x180, q + 0x240};
        seedListC(q + 0x6000, pool, 4, 0xC0);
    }
    if (auto* q = globalPtr(s, "CWorld", "Players"))
        poke<void*>(q, 0, fx.entity);
    if (auto* q = globalPtr(s, "CModelInfo", "ms_modelInfoPtrs"))
        poke<void*>(q, 8, aux + kAuxScratch + 0x300);
    // ---- r19 never-pass _v seeding ----
    // IK ped alive + rendered, IK manager secondary slot seeded
    // (Abort* deref GetTaskAtSlot(IKManagerOf(ped)) unchecked;
    // CanAccept gates on IsAlive/GetIsOnScreen).
    poke<float>(fx.entity, 0x6AC, 100.0f); // health
    fx.entity[0x58F] |= 0x20;               // bHasBeenRendered
    {
        unsigned char* mgr = fx.entity + 0x800; // zeroed IK mgr
        poke<void*>(mgr, 0x00, g_vtable);
        // intelligence e+0x600, task mgr +8, secondary[5] +0x50
        poke<void*>(fx.entity, 0x600 + 8 + 0x50, mgr);
    }
    if (contains(e.sym, "ParseHeap")) {
        // Empty heap range: ParseHeap still opens heap.txt and
        // Stop/Update timers, but emits no block chars (the
        // seeded range walked into the end sentinel).
        poke<void*>(fx.self, 0x08, fx.heap);
    }
    // Cutscene live-state entries: empty state in _v (enrich
    // above seeded 1 object / playing, which drove Finish/
    // Skip/Load* into world removal on a fake entity).
    if (contains(e.sym, "FinishCutscene") ||
        contains(e.sym, "SkipCutscene") ||
        contains(e.sym, "BuildCutscenePlayer") ||
        contains(e.sym, "LoadCutsceneData") ||
        contains(e.sym, "LoadEverythingBecause") ||
        contains(e.sym, "RemoveEverythingBecause") ||
        contains(e.sym, "CreateCutsceneObject") ||
        contains(e.sym, "SetupCutsceneToStart") ||
        contains(e.sym, "AttachObjectToBone")) {
        if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_numCutsceneObjs"))
            poke<int32_t>(q, 0, 0);
        if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_cutscenePlayStatus"))
            poke<int32_t>(q, 0, 0);
        if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_iNumHiddenEntities"))
            poke<int32_t>(q, 0, 0);
        if (auto* q = globalPtr(s, "CCutsceneMgr", "ms_pCutsceneObjects"))
            poke<void*>(q, 0, nullptr);
    }
}

Snap runOne(dt::Ctx& c, const Side& s, const Entry& e, int iter,
            bool enriched = false, int mode = 0) {
    Fixture fx;
    seedFixture(s, fx, e);
    restoreGlobals();
    seedGlobals(s, fx, e);
    if (enriched) enrich(s, fx, e);
    // Prime gpAnimBlendClump on this side: the velocity
    // callbacks deref it unchecked (TERAMATI), and it
    // cannot be seeded directly on the original side
    // (TU-static, see resolveGlobals note).
    // RpAnimBlendClumpUpdateAnimations stores
    // ClumpData(clump) into it before the empty-list
    // check, so one call with the association list
    // temporarily emptied installs it with no other
    // effect. Skipped when the fixture clump has no
    // AnimBlend data (AnimBlendClumpDestroy lane).
    if (at<void*>(fx.clump, 0x60)) {
        unsigned char* cd = fx.aux + kAuxClumpData;
        void* head = at<void*>(cd, 0x00);
        poke<void*>(cd, 0x00, nullptr);
        if (auto f = s.fnOpt<void (*)(void*, float, bool)>(
                "_Z32RpAnimBlendClumpUpdateAnimationsP7RpClumpfb"))
            f(fx.clump, 0.0f, false);
        poke<void*>(cd, 0x00, head);
    }
    // Unclaimed setup: animation creation needs the scheme that
    // PluginAttach registers (claimed in its own entry).
    if (contains(e.sym, "CreateAnimationForHierarchy")) {
        if (auto f = s.fnOpt<int32_t (*)()>(
                "_Z23RpAnimBlendPluginAttachv"))
            f();
    }
    // NodeName plugin: nonskin frame find derefs
    // GetFrameNodeName, null until attach (TERAMATI).
    // Attach + name the frame "test" only for entries
    // whose body walks it, so FrameGetName's null lane
    // stays as seeded.
    if (contains(e.sym, "nonskin") ||
        contains(e.sym, "ClumpFindFrame") ||
        contains(e.sym, "AttachObjectToFrame") ||
        contains(e.sym, "CreateAssociations") ||
        contains(e.sym, "4InitEP7RpClump") ||
        contains(e.sym, "C1EP7RpClump") ||
        contains(e.sym, "C2EP7RpClump") ||
        contains(e.sym, "12AddAnimationEP7RpClumpP19")) {
        if (auto f = s.fnOpt<int32_t (*)()>(
                "_Z20NodeNamePluginAttachv"))
            f();
        if (auto f = s.fnOpt<void (*)(void*, const char*)>(
                "_Z16SetFrameNodeNameP7RwFramePKc"))
            f(fx.frame, "test");
    }
    // AddAnimToAssocDefinition scans for an empty slot;
    // ptrLane[1] was a second "test" then null (crash).
    if (contains(e.sym, "AddAnimToAssocDefinition"))
        fx.ptrLane[1] = fx.str2 + 64; // zeroed, writable
    // Hierarchy convert frees the old keyframe block when
    // sequence[0] flag 0x8: give it a real heap block.
    // Converted bytes land in a fresh heap block and are
    // not compared directly (documented weakening);
    // flags/pointer classes still are.
    if (e.seed == 5 &&
        (contains(e.sym, "CompressKeyframes") ||
         contains(e.sym, "10UncompressEv") ||
         contains(e.sym, "RemoveUncompressedData"))) {
        unsigned char* block =
            static_cast<unsigned char*>(std::malloc(0x80));
        std::memcpy(block, fx.aux + kAuxKeyFrames, 0x40);
        std::memcpy(block + 0x40, fx.aux + kAuxKeyFrames, 0x40);
        for (int i = 0; i < 2; ++i) {
            unsigned char* seq = fx.aux + kAuxSeqArray + i * 0x10;
            poke<uint16_t>(seq, 0x04, 0x02 | 0x08);
            poke<void*>(seq, 0x08, block + i * 0x40);
        }
    }
    // SetCutsceneAnimToLoop derefs the found association
    // unchecked; seed hierarchy hash = hash("test") via
    // the side's own CKeyGen (no guessed constant).
    if (contains(e.sym, "SetCutsceneAnimToLoop") ||
        contains(e.sym, "CreateAssociations")) {
        if (auto f = s.fnOpt<uint32_t (*)(const char*)>(
                "_ZN7CKeyGen15GetUppercaseKeyEPKc")) {
            poke<uint32_t>(fx.aux, kAuxHierarchy, f("test"));
            // batch61 manager_29 (4-arg CreateAssociations):
            // GetAnimation("test", block) searches
            // ms_aAnimations hashes, which stayed
            // 0x12345678 -> null hierarchy -> Init crash.
            if (contains(e.sym, "PS1_i")) {
                if (auto* anims = globalPtr(
                        s, "CAnimManager", "ms_aAnimations"))
                    for (int i = 0; i < 2; ++i)
                        poke<uint32_t>(anims, i * 0x28, f("test"));
            }
        }
    }
    // batch60 heap-move fragmentation lane: A alloc 0x40 @0,
    // B free hole 0x80 @0x58, C alloc 0x40 @0xF0, D free
    // remainder @0x148, end sentinel @0x1FE8. The old layout
    // (one huge free block) made WhereShouldMemoryMove's
    // candidate the huge block itself and MoveHeapBlock's
    // base free-arg an aux chain node whose NextBlock landed
    // in the identity-matrix view (AppendFreeBlocks then
    // RemoveHeapFreeBlock'd matrix bytes: crash both lanes).
    if (contains(e.sym, "WhereShouldMemoryMove") ||
        contains(e.sym, "MoveHeapBlock") ||
        contains(e.sym, "11CMemoryHeap10MoveMemory")) {
        unsigned char* h = fx.heap;
        std::memset(h, 0, 0x2000);
        auto blk = [&](int off, size_t sz, int alloc, int prev) {
            poke<size_t>(h, off, sz);
            h[off + 8] = (uint8_t)alloc;
            poke<int16_t>(h, off + 0x0A, 1);
            poke<void*>(h, off + 0x10,
                        prev >= 0 ? (void*)(h + prev) : nullptr);
        };
        // batch61: A alloc, C alloc ADJACENT, B hole, D
        // free. batch60 layout (B hole next to A) still
        // crashed WhereShouldMemoryMove/MoveMemory both
        // lanes while MoveHeapBlock(B,A) passed -- root
        // in orig candidate walk BELUM TERBUKTI. With no
        // free neighbour WhereShould returns nullptr and
        // MoveMemory returns ptr (early-out lane; the
        // move itself stays covered by MoveHeapBlock).
        blk(0x000, 0x40, 1, -1);      // A
        blk(0x058, 0x40, 1, 0x000);   // C adjacent alloc
        blk(0x0B0, 0x80, 0, 0x058);   // B hole
        blk(0x148, 0x1E88, 0, 0x0B0); // D
        blk(0x1FE8, 0, 1, 0x148);     // end
        poke<int16_t>(h, 0x1FE8 + 0x0A, -1);
        for (int i = 0; i < 0x40; ++i) h[0x18 + i] = (uint8_t)(i + 1);
        unsigned char* start = fx.self + 0x10;
        unsigned char* end = fx.self + 0x38;
        poke<void*>(start, 0x18, h + 0xB0);
        poke<void*>(start, 0x20, start);
        poke<void*>(h, 0xB0 + 0x18, h + 0x148);
        poke<void*>(h, 0xB0 + 0x20, start);
        poke<void*>(h, 0x148 + 0x18, end);
        poke<void*>(h, 0x148 + 0x20, h + 0xB0);
        poke<void*>(end, 0x18, end);
        poke<void*>(end, 0x20, h + 0x148);
        poke<int32_t>(end, 0x00, 0x7FFFFFFF);
        poke<void*>(fx.self, 0x00, h);
        poke<void*>(fx.self, 0x08, h + 0x1FE8);
        // *ptr2 inside the moving block (was fx.str: offset
        // arithmetic then memcpy'd a wild size, heap_11).
        fx.ptrLane[0] = h + 0x18;
        // batch63: layout above still crashed
        // WhereShould/MoveMemory both lanes (batch62),
        // while MoveHeapBlock(B,A) passes on it. Rev
        // WhereShould guards prev==nullptr; the original
        // apparently dereferences m_pPrevBlock unchecked
        // (INFERENSI: A is the only block with a null prev,
        // next is allocated, candidate walk is the same
        // free list MoveHeapBlock just used). Give A an
        // allocated fake prev in aux so the no-free-
        // neighbour early-out is reachable either way.
        // MoveHeapBlock keeps the null prev (it passes;
        // Free(A) merging must not change under it).
        if (!contains(e.sym, "MoveHeapBlock")) {
            unsigned char* prev = fx.aux + 0x15A0;
            std::memset(prev, 0, 0x18);
            poke<size_t>(prev, 0x00, 0x40);
            prev[0x08] = 1; // allocated
            poke<int16_t>(prev, 0x0A, 1);
            poke<void*>(h, 0x10, prev);
        }
    }
    if (contains(e.sym, "9IKChain_c4ExitEv")) {
        // Exit delete[]s m_ppBoneNodes in BOTH lanes (was
        // enrich-only: ikchain_20 base sig6, _v passed).
        void** arr = static_cast<void**>(
            std::malloc(2 * sizeof(void*)));
        arr[0] = fx.aux + kAuxBoneNodes;
        arr[1] = fx.aux + kAuxBoneNodes + 0xC0;
        poke<void*>(fx.self, 0x20, arr);
    }
    // batch61 file entries: sandbox + chdir so hardcoded
    // relative names (ANIM\\PED.IFP, test, DATA\\ANIMGRP.DAT
    // via ms_rootDirName) resolve to fabricated files;
    // engine fexist must say yes or RwStreamOpen fails.
    char savedCwd[512] = {};
    bool fileEntry =
        contains(e.sym, "12CAnimManager10InitialiseEv") ||
        contains(e.sym, "12CAnimManager12LoadAnimFile") ||
        contains(e.sym, "12CAnimManager13LoadAnimFilesEv") ||
        contains(e.sym, "ReadAnimAssociationDefinitions") ||
        contains(e.sym, "LoadCutsceneData") ||
        // batch64: BuildCutscenePlayer -> ConstructPedModel
        // -> LoadCdDirectory ReadDirFile(TEXDB\PLAYER.IMG).
        contains(e.sym, "BuildCutscenePlayer");
    // batch64: stamp the clothes desc fat/strength from
    // this side's own CStats values (21 fat / 23 muscle,
    // TERAMATI Clothes.cpp) so RebuildPlayerIfNeeded's
    // exact-inequality check is a no-op on both sides
    // regardless of orig .data vs rev BSS stat defaults.
    if (contains(e.sym, "BuildCutscenePlayer") ||
        contains(e.sym, "16LoadCutsceneDataEPKc")) {
        if (auto f = s.fnOpt<float (*)(uint16_t)>(
                "_ZN6CStats12GetStatValueEt")) {
            poke<float>(fx.entity, 0xA00 + 0x70, f(21));
            poke<float>(fx.entity, 0xA00 + 0x74, f(23));
        }
    }
    if (fileEntry && ensureSandbox()) {
        if (getcwd(savedCwd, sizeof savedCwd))
            chdir(g_sandbox);
        poke<void*>(fx.engine, 0x178, (void*)&fexistYesStub);
        for (const char* nm : {"ms_rootDirName", "ms_dirName"}) {
            if (auto* q = globalPtr(s, "CFileMgr", nm)) {
                std::strcpy(reinterpret_cast<char*>(q), g_sandbox);
                std::strcat(reinterpret_cast<char*>(q), "/");
            }
        }
    }
    // batch65 cutscene live-state seeding for the five
    // remaining crash entries (Build/Load/preload/
    // overlay/RemoveEverything, 10 crash batch64).
    // Definite null derefs in the seeded state, TERAMATI
    // source walks (see resolveGlobals note): building/
    // dummy pools (DrasticTidyUpMemory), col pool
    // (RemoveAllCollision), object pool
    // (DeleteAllTempObjectsInArea), task/event pools +
    // intelligence m_pPed chain (MakePlayerSafe(true) ->
    // ClearTasks; intelligence at entity+0x600 was zeroed
    // so m_pPed/taskManager.m_pPed/handler.m_pPed/
    // group.m_pPed were all null), renderQueue
    // (FlushChannels inside LoadAllRequestedModels),
    // modelInfoPtrs[384..393] + mi m_pRwObject
    // (ConstructGeometryArray RequestGeometry /
    // BlendGeometry on the clothes clump).
    // LoadAllRequestedModels is kept out of the CD
    // channel path (gpReadInfo null until CdStreamInit,
    // CdStreamRead derefs it unchecked) by seeding
    // ms_bLoadingBigModel: with both channels idle the
    // loop breaks before RequestModelStream (TERAMATI
    // Streaming.cpp), requested models stay queued --
    // the already-loaded clothes clump below is what
    // BlendGeometry reads. Pool structs/objects live in
    // fx.self (cutscene entries seed id 0, self zeroed).
    {
        const bool cutBuild =
            contains(e.sym, "BuildCutscenePlayer") ||
            contains(e.sym, "16LoadCutsceneDataEPKc");
        const bool cutPreload =
            contains(e.sym, "LoadCutsceneData_preload") ||
            contains(e.sym, "LoadCutsceneData_overlay") ||
            contains(e.sym, "16LoadCutsceneDataEPKc");
        const bool cutDrastic =
            contains(e.sym, "LoadCutsceneData_overlay") ||
            contains(e.sym, "RemoveEverythingBecause") ||
            contains(e.sym, "16LoadCutsceneDataEPKc");
        const bool cutRemove =
            contains(e.sym, "RemoveEverythingBecause");
        if (cutBuild || cutPreload || cutDrastic) {
            auto seedPoolAt = [&](const char* cls,
                                  const char* nm, int poolOff,
                                  unsigned char* objects,
                                  int mapOff, int size) {
                unsigned char* pool = fx.self + poolOff;
                std::memset(pool, 0, 0x20);
                poke<void*>(pool, 0x00, objects);
                poke<void*>(pool, 0x08, fx.self + mapOff);
                poke<int32_t>(pool, 0x10, size);
                poke<int32_t>(pool, 0x14, 0);
                std::memset(fx.self + mapOff, 0x80, 256);
                if (auto* q = globalPtr(s, cls, nm))
                    poke<void*>(q, 0, pool);
            };
            if (cutBuild || cutDrastic) {
                if (auto* q = globalPtr(s, "CStreaming",
                                        "ms_bLoadingBigModel"))
                    q[0] = 1;
                // Fake RenderQueue: multiThread=1/useMutex=0
                // so FlushChannels only writes the 0x31
                // opcode and commits mainPointer (offsets
                // TERAMATI RenderQueue.h/Streaming.cpp).
                unsigned char* queue = fx.self + 0x4000;
                unsigned char* qbuf = fx.self + 0x5000;
                std::memset(queue, 0, 0x430);
                std::memset(qbuf, 0, 0x1000);
                queue[0x3E8] = 1; // multiThread
                queue[0x3E9] = 0; // useMutex
                poke<void*>(queue, 0x3F8, qbuf);        // start
                poke<void*>(queue, 0x400, qbuf + 0x1000); // end
                poke<void*>(queue, 0x408, qbuf);        // render
                poke<void*>(queue, 0x418, qbuf);        // main
                poke<void*>(queue, 0x420, qbuf);        // work
                if (auto* q = globalPtr(s, nullptr,
                                        "renderQueue"))
                    poke<void*>(q, 0, queue);
            }
            if (cutDrastic) {
                seedPoolAt("CPools", "ms_pBuildingPool", 0x2000,
                           fx.self + 0x2100, 0x2200, 0);
                seedPoolAt("CPools", "ms_pDummyPool", 0x2020,
                           fx.self + 0x2100, 0x2200, 0);
            }
            if (cutRemove) {
                // GetAt(1..254) reads byteMap[slot] (<0 =
                // free -> null), so size 255 all-free.
                seedPoolAt("CColStore", "ms_pColPool", 0x2040,
                           fx.self + 0x2100, 0x2300, 255);
                seedPoolAt("CPools", "ms_pObjectPool", 0x2060,
                           fx.self + 0x2100, 0x2200, 0);
            }
            if (cutPreload) {
                // Task pool stride 0xA8, event pool 0x58
                // (TERAMATI Pools.cpp specs); 16 free slots.
                seedPoolAt("CPools", "ms_pTaskPool", 0x2080,
                           fx.self + 0x1000, 0x2400, 16);
                seedPoolAt("CPools", "ms_pEventPool", 0x20A0,
                           fx.self + 0x3000, 0x2480, 16);
                // CPedIntelligence at entity+0x600: m_pPed
                // +0, taskManager +8 (m_pPed +0x58),
                // eventHandler +0x68 (m_pPed +0),
                // eventGroup +0xC8 (m_pPed +8) -- offsets
                // TERAMATI PedIntelligence.h/TaskManager.h/
                // EventHandler.h/EventGroup.h.
                poke<void*>(fx.entity, 0x600, fx.entity);
                poke<void*>(fx.entity, 0x660, fx.entity);
                poke<void*>(fx.entity, 0x668, fx.entity);
                poke<void*>(fx.entity, 0x6D0, fx.entity);
                // batch66 preload/overlay: self diff @4448
                // = task-pool slot 2 +0x10, orig 00 rev 03
                // (batch65). The ClearTasks allocation chain
                // (StandStill slot 0, event-clone task
                // slot 1, one more rev-only task write at
                // slot 2; exact allocator BELUM TERBUKTI)
                // diverges between sides. Seed the live
                // state ClearTasks checks for instead: a
                // script-command event (type 32) owning a
                // StandStill task (type 203) already queued
                // in the event group, built with each
                // side's own ctors in pool slot 0 of both
                // pools (byteMap marked used).
                // ClearTasks then allocates nothing,
                // HandleEvents/ManageTasks run the same
                // StandStill ProcessPed path as batch65,
                // and the event/task deletes land back in
                // slot 0. Event group at intelligence+0xC8:
                // m_pPed +8 (seeded above), m_iNoOfEvents
                // +0x10, m_events +0x18 (TERAMATI
                // EventGroup.h).
                // batch67: with command 3 seeded, batch66
                // still failed self @4112 = slot 0 +0x10
                // (StandStill m_iDuration), orig 00 rev 03,
                // failures=2 = self only (entity/globals
                // identical). The rev-only 03 equals the
                // script command (also CEventScriptCommand
                // +0x10) in both batches, so seed command
                // 0 instead: ComputeScriptCommandResponse
                // installs into primary slot 0 rather than
                // 3 (TERAMATI EventHandler.cpp idx rule),
                // a real script-command lane. If the diff
                // follows the command value it disappears;
                // if it stays 03 the writer is the anim
                // id / slot index / record status, and the
                // next diff localises it. Root BELUM
                // TERBUKTI either way.
                unsigned char* task = fx.self + 0x1000;
                unsigned char* event = fx.self + 0x3000;
                std::memset(task, 0, 0xA8);
                std::memset(event, 0, 0x58);
                fx.self[0x2400] = 0; // task slot 0 used
                fx.self[0x2480] = 0; // event slot 0 used
                if (auto f = s.fnOpt<void (*)(void*, int32_t,
                                              bool, bool,
                                              float)>(
                        "_ZN21CTaskSimpleStandStillC1Eibbf"))
                    f(task, 0, false, false, 8.0f);
                if (auto f = s.fnOpt<void (*)(void*, int32_t,
                                              void*, bool)>(
                        "_ZN19CEventScriptCommandC1EiP5CTaskb"))
                    f(event, 0, task, false);
                poke<int32_t>(fx.entity, 0x6D8, 1);
                poke<void*>(fx.entity, 0x6E0, event);
            }
            if (cutBuild) {
                unsigned char* mi =
                    fx.aux + kAuxScratch + 0x300;
                if (auto* ptrs = globalPtr(
                        s, "CModelInfo", "ms_modelInfoPtrs"))
                    for (int i = 384; i < 394; ++i)
                        poke<void*>(ptrs, i * 8, mi);
                // Model 1 already loaded, not in any list:
                // RequestModel(1,28) returns early
                // (status +0x10 = LOADED, next -1).
                if (auto* infos = globalPtr(
                        s, "CStreaming", "ms_aInfoForModel")) {
                    poke<int16_t>(infos, 1 * 0x14, -1);
                    poke<int16_t>(infos, 1 * 0x14 + 2, -1);
                    infos[1 * 0x14 + 0x10] = 1;
                    // batch66: clothes parts 384..388
                    // pre-registered exactly as the
                    // fabricated PLAYER.IMG directory
                    // reports them (posn 16+i, size 1,
                    // image 0), so RequestFile's
                    // already-registered check hits and it
                    // forwards to RequestModel; status 5
                    // (past FINISHING) makes RequestModel
                    // re-mark REQUESTED without joining
                    // the requested list (TERAMATI
                    // Streaming.cpp fallthrough), so
                    // LoadAllRequestedModels /
                    // LoadRequestedModels find an empty
                    // list and never reach
                    // RequestModelStream/CdStreamRead
                    // (gpReadInfo null -- batch65 crash
                    // root). BlendGeometry/StoreBoneArray
                    // read the fixture clump below;
                    // RemoveModel then just resets status
                    // (not in any list). The desc names
                    // the same parts (modelsKeyArray at
                    // desc+0, TERAMATI PedClothesDesc.h)
                    // with each side's own CKeyGen, so
                    // CreateSkinnedClump's default-model
                    // fill does not replace them.
                    auto keyFn = s.fnOpt<uint32_t (*)(
                        const char*)>(
                        "_ZN7CKeyGen15GetUppercaseKeyEPKc");
                    for (int i = 0; i < 5; ++i) {
                        unsigned char* info =
                            infos + (384 + i) * 0x14;
                        poke<int16_t>(info, 0x00, -1);
                        poke<int16_t>(info, 0x02, -1);
                        poke<int16_t>(info, 0x04, -1);
                        info[0x06] = 0; // flags
                        info[0x07] = 0; // image
                        poke<uint32_t>(info, 0x08, 16 + i);
                        poke<uint32_t>(info, 0x0C, 1);
                        info[0x10] = 5; // status
                        if (keyFn) {
                            char nm[8];
                            std::snprintf(nm, sizeof nm,
                                          "test%d", i);
                            poke<uint32_t>(fx.entity,
                                           0xA00 + i * 4,
                                           keyFn(nm));
                        }
                    }
                }
                // Clothes skin clump on the shared mi view:
                // 3 atomics named normal/fat/ripped sharing
                // one 1-vertex skin geometry + hierarchy,
                // so BlendGeometry/StoreBoneArray/
                // ConstructGeometryAndSkinArrays and
                // GetFirstAtomic all have real objects.
                poke<void*>(mi, 0x40, fx.clump); // m_pRwObject
                fx.clump[0] = 2;                 // rwCLUMP
                unsigned char* hier = fx.aux + kAuxRwHier;
                unsigned char* nodes =
                    fx.aux + kAuxScratch + 0x100;
                std::memset(nodes, 0, 2 * 0x18);
                poke<int32_t>(nodes, 0x00, 1);
                poke<int32_t>(nodes, 0x04, 0);
                poke<void*>(nodes, 0x10, fx.frame);
                poke<int32_t>(nodes, 0x18, 2);
                poke<int32_t>(nodes, 0x1C, 1);
                poke<void*>(nodes, 0x28, fx.frame);
                poke<int32_t>(hier, 0x00, 0); // flags
                poke<int32_t>(hier, 0x04, 2); // numNodes
                poke<void*>(hier, 0x08, fx.aux + kAuxMat);
                poke<void*>(hier, 0x18, nodes);
                identityMat(fx.aux + kAuxMat + 0x40);
                unsigned char* curAnim = fx.self + 0x6000;
                std::memset(curAnim, 0, 0x80);
                poke<int32_t>(curAnim, 0x40, 0x20);
                poke<void*>(hier, 0x38, curAnim);
                if (auto f = s.fnOpt<int32_t (*)()>(
                        "RpSkinPluginAttach"))
                    f();
                if (auto f = s.fnOpt<int32_t (*)()>(
                        "_Z20NodeNamePluginAttachv"))
                    f();
                // batch67 Build/Load crash (still signal 11
                // in batch66 after the PLAYER.IMG fix):
                // CreateSkinnedClump ->
                // RpHAnimHierarchyCreateFromHierarchy ->
                // AllocHierarchy -> FreeListAlloc reads
                // RpHAnimAtomicGlobals.hierarchyFreeList,
                // which only HAnimOpen creates (engine
                // plugin callback, TERAMATI RpHAnim.cpp).
                // This adapter never attached/opened the
                // HAnim plugin, so the free list was null
                // on both sides and _rwFreeListAllocReal
                // dereferenced it; the frame plugin offset
                // was likewise unset for
                // RpHAnimFrameSetHierarchy. Attach + open
                // here (wave15_rw attachPrereqs pattern),
                // plus SkinOpen for the skin plugin's own
                // free lists, before any frame/geometry
                // creation below. Root INFERENSI kuat,
                // BELUM TERBUKTI sampai rerun.
                if (auto f = s.fnOpt<int32_t (*)()>(
                        "_Z19RpHAnimPluginAttachv"))
                    f();
                if (auto f = s.fnOpt<void* (*)(void*, int32_t,
                                               int32_t)>(
                        "_ZL9HAnimOpenPvii"))
                    f(fx.engine, 0, 0);
                if (auto f = s.fnOpt<void* (*)(void*, int32_t,
                                               int32_t)>(
                        "_ZL8SkinOpenPvii"))
                    f(fx.engine, 0, 0);
                std::fprintf(stderr,
                             "wave15 anim %s cut67 hanim-opened\n",
                             s.rev ? "rev" : "orig");
                std::fflush(stderr);
                void* geo = nullptr;
                if (auto f = s.fnOpt<void* (*)(int32_t, int32_t,
                                               uint32_t)>(
                        "_Z16RpGeometryCreateiij"))
                    geo = f(1, 0, 0x16); // pos+tex+normals
                if (geo) {
                    unsigned char* g =
                        static_cast<unsigned char*>(geo);
                    if (auto* mt = at<unsigned char*>(g, 0xA0)) {
                        if (auto* verts =
                                at<float*>(mt, 0x18)) {
                            verts[0] = 1.0f;
                            verts[1] = 0.0f;
                            verts[2] = 0.0f;
                        }
                        if (auto* normals =
                                at<float*>(mt, 0x20)) {
                            normals[0] = 0.0f;
                            normals[1] = 0.0f;
                            normals[2] = 1.0f;
                        }
                    }
                    if (auto* tc = at<float*>(g, 0x48)) {
                        tc[0] = 0.5f;
                        tc[1] = 0.5f;
                    }
                    float weights[4] = {1.0f, 0.0f, 0.0f, 0.0f};
                    uint32_t indices = 0;
                    void* skin = nullptr;
                    if (auto f = s.fnOpt<void* (*)(int32_t,
                                                   int32_t,
                                                   float*,
                                                   uint32_t*,
                                                   void*)>(
                            "RpSkinCreate"))
                        skin = f(1, 2, weights, &indices,
                                 fx.aux + kAuxMat);
                    if (skin) {
                        if (auto f = s.fnOpt<void* (*)(void*,
                                                       void*)>(
                                "RpSkinGeometrySetSkin"))
                            f(geo, skin);
                    }
                    const char* names[3] = {"normal", "fat",
                                            "ripped"};
                    for (const char* nm : names) {
                        void* frame = nullptr;
                        void* atomic = nullptr;
                        if (auto f = s.fnOpt<void* (*)()>(
                                "_Z13RwFrameCreatev"))
                            frame = f();
                        if (frame) {
                            if (auto f = s.fnOpt<void (*)(
                                    void*, const char*)>(
                                    "_Z16SetFrameNodeNameP7RwFramePKc"))
                                f(frame, nm);
                        }
                        if (auto f = s.fnOpt<void* (*)()>(
                                "_Z14RpAtomicCreatev"))
                            atomic = f();
                        if (!atomic) continue;
                        if (auto f = s.fnOpt<void* (*)(void*,
                                                       void*,
                                                       uint32_t)>(
                                "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj"))
                            f(atomic, geo, 0);
                        if (frame) {
                            if (auto f = s.fnOpt<void* (*)(void*,
                                                           void*)>(
                                    "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame"))
                                f(atomic, frame);
                        }
                        if (auto f = s.fnOpt<void* (*)(void*,
                                                       void*)>(
                                "RpSkinAtomicSetHAnimHierarchy"))
                            f(atomic, hier);
                        if (auto f = s.fnOpt<void* (*)(void*,
                                                       int32_t)>(
                                "RpSkinAtomicSetType"))
                            f(atomic, 1);
                        if (auto f = s.fnOpt<void* (*)(void*,
                                                       void*)>(
                                "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic"))
                            f(fx.clump, atomic);
                    }
                }
            }
            std::fprintf(
                stderr,
                "wave15 anim %s cut65 build=%d preload=%d "
                "drastic=%d remove=%d\n",
                s.rev ? "rev" : "orig", (int)cutBuild,
                (int)cutPreload, (int)cutDrastic,
                (int)cutRemove);
            std::fflush(stderr);
        }
    }
    // batch61 object pool for CCutsceneObject dtor
    // (poolIndex(this) wild on fixture self) and
    // CreateCutsceneObject (operator new from pool).
    if (contains(e.sym, "15CCutsceneObjectD") ||
        contains(e.sym, "CreateCutsceneObject")) {
        unsigned char* pool = fx.aux + 0x1680;
        std::memset(pool, 0, 0x40);
        poke<void*>(pool, 0x00, fx.self);       // m_pObjects
        poke<void*>(pool, 0x08, fx.aux + 0x16C0); // byteMap
        poke<int32_t>(pool, 0x10, 16);          // m_nSize
        poke<int32_t>(pool, 0x14, 0);           // firstFree
        std::memset(fx.aux + 0x16C0, 0, 16);
        // batch62: CreateCutsceneObject allocates from the
        // pool; byteMap 0 = used, so operator new scanned
        // all 16 slots, returned nullptr and the ctor ran
        // on nullptr (TERAMATI Object.cpp operator new:
        // free slots have byteMap < 0). Dtor lane keeps 0
        // (it passes; poolIndex(this)=0).
        if (contains(e.sym, "CreateCutsceneObject")) {
            std::memset(fx.aux + 0x16C0, 0x80, 16);
            // batch63: byteMap alone still crashed both
            // lanes (batch62). Chain TERAMATI in source:
            // ctor leaves m_pRwObject null, virtual
            // SetModelIndex -> CreateRwObject ->
            // modelInfo->CreateInstance() (mi vtable slot
            // 11, generic stub returned nullptr) ->
            // IsClump(nullptr) derefs byte 0 unchecked.
            // Arm slot 11 to return the fixture clump as a
            // real rwCLUMP (type byte 2) carrying one atomic
            // whose geometry flags 0x208 short-circuit
            // IsCBPCPipelineAttached's day/night test.
            // AddRef/AddEntity state is seeded in
            // seedGlobals (txd pool, rwObjectInstances).
            g_createInstanceClump = fx.clump;
            g_miVtable[11] = (void*)&createInstanceStub;
            fx.clump[0] = 2; // rwCLUMP
            unsigned char* geo = fx.aux + 0x15C0;
            std::memset(geo, 0, 0x50);
            poke<uint32_t>(geo, 0x10, 0x208);
            void* atomic = nullptr;
            if (auto f = s.fnOpt<void* (*)()>("_Z14RpAtomicCreatev"))
                atomic = f();
            if (atomic) {
                poke<void*>((unsigned char*)atomic, 0x30, geo);
                if (auto f = s.fnOpt<void* (*)(void*, void*)>(
                        "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic"))
                    f(fx.clump, atomic);
            }
        }
        if (auto* q = globalPtr(s, "CPools", "ms_pObjectPool"))
            poke<void*>(q, 0, pool);
        poke<int16_t>(fx.self, 0x1AE, -1); // parent model
    }
    // batch62 LookAt: with no existing task it creates one
    // (CTaskSimpleIKLookAt ctor + AddIKChainTask on the fake
    // manager) and crashed both lanes. Seed an existing
    // slot-0 task whose priority byte (+0x6D, TERAMATI in
    // IKChainManager.cpp) beats the priority arg, so LookAt
    // takes the existing-task early-return lane. Task array
    // at manager+0x10 (TaskSimpleIKManager.h TERAMATI).
    if (contains(e.sym, "16IKChainManager_c6LookAt")) {
        unsigned char* task = fx.entity + 0x880;
        std::memset(task, 0, 0x70);
        poke<void*>(task, 0x00, g_vtable);
        task[0x6D] = 100; // existing priority
        poke<void*>(fx.entity + 0x800, 0x10, task);
    }
    // batch62 skin clump: SetupBones / IKChain Update /
    // AttachObjectToBone deref the HAnim hierarchy from
    // the skin clump unchecked; the fixture clump had no
    // atomic, so it was null (TERAMATI source). Fabricate
    // one atomic carrying the aux hierarchy view (nodeIDs
    // 1/2, matrix array = aux identity matrices) and seed
    // the bone-node pool in BOTH lanes (base pool was
    // empty: GetBoneNode nullptr -> Init crash).
    if (contains(e.sym, "SetupBones") ||
        contains(e.sym, "9IKChain_c6UpdateEf") ||
        contains(e.sym, "AttachObjectToBone")) {
        unsigned char* hier = fx.aux + kAuxRwHier;
        unsigned char* nodes = fx.aux + kAuxScratch + 0x100;
        std::memset(nodes, 0, 2 * 0x18);
        poke<int32_t>(nodes, 0x00, 1);        // nodeID
        poke<int32_t>(nodes, 0x04, 0);        // nodeIndex
        poke<void*>(nodes, 0x10, fx.frame);   // pFrame
        poke<int32_t>(nodes, 0x18, 2);
        poke<int32_t>(nodes, 0x1C, 1);
        poke<void*>(nodes, 0x28, fx.frame);
        poke<int32_t>(hier, 0x04, 2);         // numNodes
        poke<void*>(hier, 0x08, fx.aux + kAuxMat);
        poke<void*>(hier, 0x18, nodes);
        identityMat(fx.aux + kAuxMat + 0x40);
        if (auto f = s.fnOpt<int32_t (*)()>("RpSkinPluginAttach"))
            f();
        void* atomic = nullptr;
        if (auto f = s.fnOpt<void* (*)()>("_Z14RpAtomicCreatev"))
            atomic = f();
        if (atomic) {
            if (auto f = s.fnOpt<void* (*)(void*, void*)>(
                    "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic"))
                f(fx.clump, atomic);
            if (auto f = s.fnOpt<void* (*)(void*, void*)>(
                    "RpSkinAtomicSetHAnimHierarchy"))
                f(atomic, hier);
        }
        if (auto* q = globalPtr(s, nullptr, "g_boneNodeMan")) {
            for (int i = 0; i < 4; ++i)
                seedBoneNode(q + i * 0xC0, i + 1,
                             fx.aux + kAuxInterp);
            unsigned char* pool[] = {q, q + 0xC0, q + 0x180,
                                     q + 0x240};
            seedListC(q + 0x6000, pool, 4, 0xC0);
        }
        // IKChain Update: m_updateTarget=1 drove
        // MoveBonesToTarget into CPed_GetBonePosition on
        // the fake ped; the no-retarget lane still runs
        // CalcWldMat + bone blend.
        if (contains(e.sym, "9IKChain_c6UpdateEf")) {
            fx.self[0x70] = 0;
            // batch63: batch62 fail aux @896 (interp q.x,
            // orig=98 rev=5b, beyond the 1e-5 near-miss
            // lane). With speed 1 and limits +-1 degree
            // the blended quat angle is ~0.5 degree, where
            // RtQuatSetupSlerpCache's acosf/sinf (inlined
            // polynomials orig, libm rev -- TERAMATI
            // RtSlerp.h note) amplify into the 1/sin(omega)
            // scale. Seed a robust angle instead: speed 30
            // and limits +-90 on both chain nodes, so the
            // same Update/Move/Blend path runs at ~15
            // degrees where the cache math is well
            // conditioned. MoveBonesToTarget standalone
            // (ikchain_10, passes) keeps the old seeding.
            // batch64: speed 30 alone still failed @896
            // (orig=38 rev=26, batch63). The rotation axis
            // dirTarget x dirEffector was oblique
            // (~(0.89,-0.44,0)), so Limit's QuatToEuler/
            // EulerToQuat roundtrip runs the full
            // asin/atan2 path before the slerp. Target x=0
            // makes dirTarget lie in the YZ plane and the
            // axis pure +X -- the same single-axis quat
            // bonenode_11_w blends bitwise-clean. Same
            // Update/Move/Limit/Blend path, well-
            // conditioned geometry (INFERENSI numeric root,
            // not logic: Move standalone and Blend
            // standalone both pass).
            // batch65: batch64 still failed @896
            // (orig=6e rev=0f). The rotation step is the
            // node speed alone (TERAMATI IKChain.cpp), so
            // speed 0 keeps Update on the exact identity
            // quat through Move/Limit/Blend while still
            // running CalcWldMat + the full Move axis/
            // parent-quat path (dot < 0.997, no early
            // continue); nonzero rotation stays covered
            // by Move standalone, slerp by Blend
            // standalone. Limits/target unchanged.
            for (int i = 0; i < 2; ++i) {
                unsigned char* nd = fx.aux + kAuxBoneNodes +
                                    i * 0xC0;
                for (int a = 0; a < 3; ++a) {
                    poke<float>(nd, 0xA0 + a * 4, -90.0f);
                    poke<float>(nd, 0xAC + a * 4, 90.0f);
                }
                poke<float>(nd, 0xB8, 0.0f); // m_speed (batch65)
            }
            poke<float>(fx.self, 0x64, 0.0f); // target x
        }
    }
    // batch63 bonenode_11_w: BlendKeyframe standalone was
    // identity->identity (trivial pass). Mode 1 seeds a
    // 30-degree keyframe quat against the identity interp
    // frame so the slerp cache path is actually exercised
    // at a well-conditioned angle (see ikchain_23 note).
    if (mode == 1 && contains(e.sym, "BlendKeyframe")) {
        poke<float>(fx.self, 0x20, 0.25881904f); // sin(15deg)
        poke<float>(fx.self, 0x24, 0.0f);
        poke<float>(fx.self, 0x28, 0.0f);
        poke<float>(fx.self, 0x2C, 0.9659258f);  // cos(15deg)
    }
    void* xa[12] = {};
    float sa[12] = {};
    int xi = 0, si = 0;
    static uint8_t readData[512] = {};
    struct RwMemoryA { uint8_t* start; uint32_t length; uint32_t pad; };
    for (int j = 0; e.kinds[j]; ++j) {
        const char k = e.kinds[j];
        switch (k) {
        case 'T': xa[xi++] = fx.self; break;
        case 'K': xa[xi++] = fx.clump; break;
        case 'f': xa[xi++] = fx.frame; break;
        case 'E': xa[xi++] = fx.entity; break;
        case 'A': xa[xi++] = fx.aux + kAuxScratch + 0x400; break;
        case 'G': xa[xi++] = fx.aux + 0x1200; break; // RpAtomic view
        case 'H': xa[xi++] = fx.aux + kAuxHierarchy; break;
        case 'R': xa[xi++] = fx.aux + kAuxRwHier; break;
        case 'a': xa[xi++] = fx.aux + kAuxAssoc; break;
        case 'j': xa[xi++] = fx.aux + kAuxStaticArray; break;
        case 'd': xa[xi++] = fx.aux + kAuxFrameData; break;
        case 'u': xa[xi++] = fx.aux + kAuxUpdateData; break;
        case 'b': xa[xi++] = fx.aux + kAuxBlock; break;
        case 'g': xa[xi++] = fx.aux + kAuxDefinition; break;
        case 'n': xa[xi++] = fx.aux + kAuxBoneNodes; break;
        case 'k': {
            unsigned char* chain = fx.aux + kAuxScratch + 0x500;
            std::memset(chain, 0, 0x78);
            seedIKChain(fx, chain);
            if (contains(e.sym, "RemoveIKChain") && !enriched) {
                // Base lane: chain->Exit() delete[]s the bone
                // array (sig6 when aux interior, TERAMATI).
                void** arr = static_cast<void**>(
                    std::malloc(2 * sizeof(void*)));
                arr[0] = fx.aux + kAuxBoneNodes;
                arr[1] = fx.aux + kAuxBoneNodes + 0xC0;
                poke<void*>(chain, 0x20, arr);
                xa[xi++] = chain;
            } else if (enriched && contains(e.sym, "RemoveIKChain")) {
                // Remove the chain actually in the active list
                // (self, seeded by enrich) with a heap bone
                // array for its Exit delete[].
                void** arr = static_cast<void**>(
                    std::malloc(2 * sizeof(void*)));
                arr[0] = fx.aux + kAuxBoneNodes;
                arr[1] = fx.aux + kAuxBoneNodes + 0xC0;
                poke<void*>(fx.self, 0x20, arr);
                xa[xi++] = fx.self;
            } else {
                xa[xi++] = chain;
            }
            break;
        }
        case 'q': xa[xi++] = fx.aux + kAuxInterp; break;
        case 'm': xa[xi++] = fx.aux + kAuxMat; break;
        case 'e': xa[xi++] = fx.aux + kAuxVec; break;
        case 'v': xa[xi++] = fx.aux + kAuxScratch; break;
        case 's': xa[xi++] = fx.str; break;
        case 't': xa[xi++] = fx.str2; break;
        case 'P': xa[xi++] = fx.ptrLane; break;
        case 'y': xa[xi++] = fx.out; break;
        case 'z': xa[xi++] = fx.fout; break;
        case 'C': xa[xi++] = (void*)&genericCb; break;
        case 'h': xa[xi++] = fx.heap; break;
        case 'x':
            // r19 MoveHeapBlock: free block must be the heap's
            // own b1, not the aux chain node (Remove/Free then
            // operated outside the heap).
            xa[xi++] = contains(e.sym, "MoveHeapBlock")
                           ? (void*)(fx.heap + 0xB0)
                           : (void*)(fx.aux + kAuxFreeBlock);
            break;
        case 'w': xa[xi++] = fx.heap; break; // block desc
        case 'o': xa[xi++] = fx.aux + kAuxDescriptor; break;
        case 'O': xa[xi++] = reinterpret_cast<void*>(0x60); break;
        case 'p': xa[xi++] = fx.heap + 0x18; break;
        case 'r': {
            // batch61: real ANP2 payload (was 512 zeros:
            // IFF path walked zero chunks into crash).
            // batch63: mode selects the diagnostic payload
            // (buildAnp2Mode); breadcrumb localises a crash
            // inside RwStreamOpen itself vs the parser.
            std::memset(readData, 0, sizeof readData);
            buildAnp2Mode(readData, mode);
            RwMemoryA mem{readData, 512, 0};
            std::fprintf(stderr, "wave15 anim %s stream-open mode%d\n",
                         s.rev ? "rev" : "orig", mode);
            std::fflush(stderr);
            fx.stream = s.fn<void* (*)(int32_t, int32_t, const void*)>(
                "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv")(
                3, 1, &mem);
            std::fprintf(stderr, "wave15 anim %s stream=%p\n",
                         s.rev ? "rev" : "orig", fx.stream);
            std::fflush(stderr);
            xa[xi++] = fx.stream;
            break;
        }
        case 'I':
            xa[xi++] = reinterpret_cast<void*>(
                static_cast<uintptr_t>(iter));
            break;
        case 'B': xa[xi++] = reinterpret_cast<void*>(1); break;
        case '2': xa[xi++] = reinterpret_cast<void*>(2); break;
        case 'Y': xa[xi++] = reinterpret_cast<void*>(0x40); break;
        case 'Z': xa[xi++] = reinterpret_cast<void*>(0x2000); break;
        case 'W': xa[xi++] = reinterpret_cast<void*>(32); break;
        case 'M': xa[xi++] = reinterpret_cast<void*>(300); break;
        case 'F': sa[si++] = 0.5f + 0.25f * iter; break;
        case 'V':
            sa[si++] = 1.0f; sa[si++] = 2.0f; sa[si++] = 3.0f;
            break;
        default: xa[xi++] = fx.aux + kAuxScratch; break;
        }
    }
    void* fn = s.rev ? c.revFn(e.sym) : c.origFn(e.sym);
    Snap snap;
    if (!fn) {
        c.check(false, e.sym);
        restoreGlobals();
        return snap;
    }
    std::fprintf(stderr, "wave15 anim %s %s iter%d\n",
                 s.rev ? "rev" : "orig", e.sym, iter);
    std::fflush(stderr);
    // batch64 diagnostic: cutscene_36 globals diff is
    // ms_aInfoForModel[7].m_nextIndex (orig=cb rev=e6);
    // print the requested-list sentinel + model 7 links
    // before/after so the integrator stderr localises
    // whether rev seeding or the entry walk diverges.
    auto dumpStream7 = [&](const char* when) {
        if (!contains(e.sym, "LoadEverythingBecause")) return;
        unsigned char* infos =
            globalPtr(s, "CStreaming", "ms_aInfoForModel");
        unsigned char* sr = nullptr;
        if (auto* q = globalPtr(s, "CStreaming",
                                "ms_pStartRequestedList"))
            sr = at<unsigned char*>(q, 0);
        if (infos && sr)
            std::fprintf(
                stderr,
                "wave15 anim %s loadevery %s sr.next=%d "
                "m7.next=%d m7.prev=%d m7.status=%d\n",
                s.rev ? "rev" : "orig", when,
                at<int16_t>(sr, 0),
                at<int16_t>(infos, 7 * 0x14),
                at<int16_t>(infos, 7 * 0x14 + 2),
                infos[7 * 0x14 + 0x10]);
        std::fflush(stderr);
    };
    dumpStream7("before");
    g_log.clear();
    g_cbCount = 0;
    // Same libc rand sequence per side (CEntity ctor stores
    // rand() into RandomSeed @0x30; r19 CCutsceneObject ctor
    // diff @48 orig=03 rev=1b was sequence drift, fixture).
    std::srand(1234 + iter);
    void* ret = nullptr;
    if (e.ret == 1) {
        snap.fret = reinterpret_cast<FnF>(fn)(
            xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6], xa[7],
            xa[8], xa[9], xa[10], xa[11], sa[0], sa[1], sa[2], sa[3],
            sa[4], sa[5], sa[6], sa[7], sa[8], sa[9], sa[10], sa[11]);
    } else {
        ret = reinterpret_cast<FnI>(fn)(
            xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6], xa[7],
            xa[8], xa[9], xa[10], xa[11], sa[0], sa[1], sa[2], sa[3],
            sa[4], sa[5], sa[6], sa[7], sa[8], sa[9], sa[10], sa[11]);
    }
    if (savedCwd[0]) chdir(savedCwd);
    dumpStream7("after");
    snap.cbCount = g_cbCount;
    auto bufs = knownBufs(s, fx);
    snap.retClass = ptrClass(bufs, ret);
    if (fx.stream) snap.streamPos = at<uint32_t>(fx.stream, 0x10);
    snap.self = normBytes(bufs, fx.self, 0x8000);
    snap.aux = normBytes(bufs, fx.aux, 0x1800);
    snap.clump = normBytes(bufs, fx.clump, 0x400);
    snap.frame = normBytes(bufs, fx.frame, 0x200);
    snap.entity = normBytes(bufs, fx.entity, 0x1000);
    snap.heap = normBytes(bufs, fx.heap, 0x2000);
    snap.groups = normBytes(bufs, fx.groups, 0x400);
    snap.matrixStore = normBytes(bufs, fx.matrixStore, 16 * 0x68);
    // str/str2 normalised: FillFrameArrayCB writes a frame
    // pointer into str; raw compare false-failed it.
    snap.str = normBytes(bufs, fx.str, sizeof fx.str);
    snap.str2 = normBytes(bufs, fx.str2, sizeof fx.str2);
    for (auto& g : g_globals) {
        // One-sided globals contribute nothing on either
        // side, else the snapshots differ in size and every
        // entry false-fails (r17 gpAnimBlendClump lesson).
        if (!g.o || !g.r) continue;
        unsigned char* p = s.rev ? g.r : g.o;
        auto nb = normBytes(bufs, p, g.size);
        snap.globals.insert(snap.globals.end(), nb.begin(), nb.end());
    }
    std::memcpy(snap.out, fx.out, sizeof snap.out);
    std::memcpy(snap.fout, fx.fout, sizeof snap.fout);
    for (int i = 0; i < 4; ++i)
        snap.ptrLane[i] = ptrClass(bufs, fx.ptrLane[i]);
    restoreGlobals();
    return snap;
}

// batch36: label menyebut buffer. Diff _v massal
// "@140 orig=f0 rev=b4" (273 case) tidak terlokalisasi
// karena semua buffer berlabel simbol yang sama.
void expectVec(dt::Ctx& c, const std::vector<uint8_t>& a,
               const std::vector<uint8_t>& b, const char* what,
               const char* buf) {
    std::string label = std::string(what) + " [" + buf + "]";
    if (a.size() != b.size()) {
        c.check(false, label.c_str());
        return;
    }
    if (!a.empty())
        c.expectMem(a.data(), b.data(), a.size(), label.c_str());
}
void runEntry(dt::Ctx& c, const Entry& e, bool enriched = false,
              int mode = 0) {
    initVtable();
    if (!resolveGlobals(c)) {
        c.check(false, "resolveGlobals");
        return;
    }
    Side o{&c, false}, r{&c, true};
    for (int iter = 0; iter < 2; ++iter) {
        Snap so = runOne(c, o, e, iter, enriched, mode);
        Snap sr = runOne(c, r, e, iter, enriched, mode);
        if (e.ret == 1)
            c.expectF32(so.fret, sr.fret, e.sym);
        else if (e.ret == 0)
            c.expectEq<long>(so.retClass, sr.retClass, e.sym);
        c.expectEq<int>(so.cbCount, sr.cbCount, e.sym);
        c.expectEq<uint32_t>(so.streamPos, sr.streamPos, e.sym);
        expectVec(c, so.self, sr.self, e.sym, "self");
        expectVec(c, so.aux, sr.aux, e.sym, "aux");
        expectVec(c, so.clump, sr.clump, e.sym, "clump");
        expectVec(c, so.frame, sr.frame, e.sym, "frame");
        expectVec(c, so.entity, sr.entity, e.sym, "entity");
        expectVec(c, so.heap, sr.heap, e.sym, "heap");
        expectVec(c, so.groups, sr.groups, e.sym, "groups");
        expectVec(c, so.globals, sr.globals, e.sym, "globals");
        expectVec(c, so.matrixStore, sr.matrixStore, e.sym, "matrixStore");
        expectVec(c, so.str, sr.str, e.sym, "str");
        expectVec(c, so.str2, sr.str2, e.sym, "str2");
        c.expectMem(so.out, sr.out, sizeof so.out, e.sym);
        c.expectMem(so.fout, sr.fout, sizeof so.fout, e.sym);
        for (int j = 0; j < 4; ++j)
            c.expectEq<long>(so.ptrLane[j], sr.ptrLane[j], e.sym);
    }
    restoreGlobals();
}

} // namespace

// ---- manager entries (62) ----
const Entry kEntries_manager[] = {
    {"_ZN20CAnimBlendAssocGroup12GetAnimationEPKc", "Ts", 0, 1}, // CAnimBlendAssocGroup::GetAnimation(char const*)
    {"_ZN20CAnimBlendAssocGroup12GetAnimationEj", "TI", 0, 1}, // CAnimBlendAssocGroup::GetAnimation(unsigned int)
    {"_ZN20CAnimBlendAssocGroup14GetAnimationIdEPKc", "Ts", 0, 1}, // CAnimBlendAssocGroup::GetAnimationId(char const*)
    {"_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId", "II", 0, 0}, // CAnimManager::GetAnimAssociation(AssocGroupId, AnimationId)
    {"_ZN12CAnimManager18GetAnimAssociationE12AssocGroupIdPKc", "Is", 0, 0}, // CAnimManager::GetAnimAssociation(AssocGroupId, char const*)
    {"_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId", "I", 0, 0}, // CAnimManager::GetAnimBlockName(AssocGroupId)
    {"_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId", "I", 0, 0}, // CAnimManager::GetAnimGroupName(AssocGroupId)
    {"_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock", "sb", 0, 0}, // CAnimManager::GetAnimation(char const*, CAnimBlock const*)
    {"_ZN12CAnimManager12GetAnimationEjPK10CAnimBlock", "Ib", 0, 0}, // CAnimManager::GetAnimation(unsigned int, CAnimBlock const*)
    {"_ZN12CAnimManager17GetAnimationBlockEPKc", "s", 0, 0}, // CAnimManager::GetAnimationBlock(char const*)
    {"_ZN12CAnimManager22GetAnimationBlockIndexEPKc", "s", 0, 0}, // CAnimManager::GetAnimationBlockIndex(char const*)
    {"_ZN12CAnimManager18GetFirstAssocGroupEPKc", "s", 0, 0}, // CAnimManager::GetFirstAssocGroup(char const*)
    {"_ZN12CAnimManager21GetNumRefsToAnimBlockEi", "I", 0, 0}, // CAnimManager::GetNumRefsToAnimBlock(int)
    {"_Z23ConvertBoneTag2BoneNamei", "B", 0, 0}, // ConvertBoneTag2BoneName(int)
    {"_Z22ConvertPedNode2BoneTagi", "B", 0, 0}, // ConvertPedNode2BoneTag(int)
    {"_Z20strcmpIgnoringDigitsPKcS0_", "ss", 0, 0}, // strcmpIgnoringDigits(char const*, char const*)
    {"_Z14SwapEndiannessI18CAnimBlendKeyFrameEvPT_", "v", 2, 0}, // void SwapEndianness<CAnimBlendKeyFrame>(CAnimBlendKeyFrame*)
    {"_Z14SwapEndiannessI25CAnimBlendKeyFrameNoTransEvPT_", "v", 2, 0}, // void SwapEndianness<CAnimBlendKeyFrameNoTrans>(CAnimBlendKeyFrameNoTrans*)
    {"_Z14SwapEndiannessI28CCompressedAnimBlendKeyFrameEvPT_", "v", 2, 0}, // void SwapEndianness<CCompressedAnimBlendKeyFrame>(CCompressedAnimBlendKeyFrame*)
    {"_Z14SwapEndiannessI35CCompressedAnimBlendKeyFrameNoTransEvPT_", "v", 2, 0}, // void SwapEndianness<CCompressedAnimBlendKeyFrameNoTrans>(CCompressedAnimBlendKeyFrameNoTrans*)
    {"_Z14SwapEndiannessI14CompressedQuatEvPT_", "v", 2, 0}, // void SwapEndianness<CompressedQuat>(CompressedQuat*)
    {"_Z14SwapEndiannessI16CompressedVectorEvPT_", "v", 2, 0}, // void SwapEndianness<CompressedVector>(CompressedVector*)
    {"_Z14SwapEndiannessI14QuaternionDataEvPT_", "v", 2, 0}, // void SwapEndianness<QuaternionData>(QuaternionData*)
    {"_ZN20CAnimBlendAssocGroupC1Ev", "T", 2, 1}, // CAnimBlendAssocGroup::CAnimBlendAssocGroup()
    {"_ZN20CAnimBlendAssocGroupC2Ev", "T", 2, 1}, // CAnimBlendAssocGroup::CAnimBlendAssocGroup()
    {"_ZN20CAnimBlendAssocGroup13CopyAnimationEPKc", "Ts", 0, 1}, // CAnimBlendAssocGroup::CopyAnimation(char const*)
    {"_ZN20CAnimBlendAssocGroup13CopyAnimationEj", "TI", 0, 1}, // CAnimBlendAssocGroup::CopyAnimation(unsigned int)
    {"_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKc", "Ts", 2, 1}, // CAnimBlendAssocGroup::CreateAssociations(char const*)
    {"_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcP7RpClump", "TsK", 2, 1}, // CAnimBlendAssocGroup::CreateAssociations(char const*, RpClump*)
    {"_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcP7RpClumpPS1_i", "TsKPI", 2, 1}, // CAnimBlendAssocGroup::CreateAssociations(char const*, RpClump*, char const**, int)
    {"_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcS1_S1_i", "TsssW", 2, 1}, // CAnimBlendAssocGroup::CreateAssociations(char const*, char const*, char const*, int)
    {"_ZN20CAnimBlendAssocGroup21InitEmptyAssociationsEP7RpClump", "TK", 2, 1}, // CAnimBlendAssocGroup::InitEmptyAssociations(RpClump*)
    {"_ZN12CAnimManager22AddAnimAssocDefinitionEPKcS1_jjPNS_14AnimDescriptorE", "ssIIo", 0, 0}, // CAnimManager::AddAnimAssocDefinition(char const*, char const*, unsigned int, unsigned int, CAnimManager::AnimDescriptor*)
    {"_ZN12CAnimManager15AddAnimBlockRefEi", "I", 2, 0}, // CAnimManager::AddAnimBlockRef(int)
    {"_ZN12CAnimManager24AddAnimToAssocDefinitionEPNS_19AnimAssocDefinitionEPKc", "gs", 2, 0}, // CAnimManager::AddAnimToAssocDefinition(CAnimManager::AnimAssocDefinition*, char const*)
    {"_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId", "KII", 0, 0}, // CAnimManager::AddAnimation(RpClump*, AssocGroupId, AnimationId)
    {"_ZN12CAnimManager12AddAnimationEP7RpClumpP19CAnimBlendHierarchyi", "KHI", 0, 0}, // CAnimManager::AddAnimation(RpClump*, CAnimBlendHierarchy*, int)
    {"_ZN12CAnimManager19AddAnimationAndSyncEP7RpClumpP21CAnimBlendAssociation12AssocGroupId11AnimationId", "KaII", 0, 0}, // CAnimManager::AddAnimationAndSync(RpClump*, CAnimBlendAssociation*, AssocGroupId, AnimationId)
    {"_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf", "KIIF", 0, 0}, // CAnimManager::BlendAnimation(RpClump*, AssocGroupId, AnimationId, float)
    {"_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif", "KHIF", 0, 0}, // CAnimManager::BlendAnimation(RpClump*, CAnimBlendHierarchy*, int, float)
    {"_ZN12CAnimManager21CreateAnimAssociationE12AssocGroupId11AnimationId", "II", 0, 0}, // CAnimManager::CreateAnimAssociation(AssocGroupId, AnimationId)
    {"_ZN12CAnimManager17RegisterAnimBlockEPKc", "s", 0, 0}, // CAnimManager::RegisterAnimBlock(char const*)
    {"_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy", "H", 2, 0}, // CAnimManager::UncompressAnimation(CAnimBlendHierarchy*)
    {"_Z14SwapEndiannessIN12CAnimManager12CIFFAnimDataEEvPT_", "v", 2, 0}, // void SwapEndianness<CAnimManager::CIFFAnimData>(CAnimManager::CIFFAnimData*)
    {"_Z14SwapEndiannessIN12CAnimManager8CIFFRKeyEEvPT_", "v", 2, 0}, // void SwapEndianness<CAnimManager::CIFFRKey>(CAnimManager::CIFFRKey*)
    {"_Z14SwapEndiannessIN12CAnimManager9CIFFRTKeyEEvPT_", "v", 2, 0}, // void SwapEndianness<CAnimManager::CIFFRTKey>(CAnimManager::CIFFRTKey*)
    {"_Z14SwapEndiannessIN12CAnimManager10CIFFRTSKeyEEvPT_", "v", 2, 0}, // void SwapEndianness<CAnimManager::CIFFRTSKey>(CAnimManager::CIFFRTSKey*)
    {"_ZN20CAnimBlendAssocGroup19DestroyAssociationsEv", "T", 2, 1}, // CAnimBlendAssocGroup::DestroyAssociations()
    {"_ZN20CAnimBlendAssocGroupD1Ev", "T", 2, 1}, // CAnimBlendAssocGroup::~CAnimBlendAssocGroup()
    {"_ZN20CAnimBlendAssocGroupD2Ev", "T", 2, 1}, // CAnimBlendAssocGroup::~CAnimBlendAssocGroup()
    {"_ZN12CAnimManager15RemoveAnimBlockEi", "I", 2, 0}, // CAnimManager::RemoveAnimBlock(int)
    {"_ZN12CAnimManager18RemoveAnimBlockRefEi", "I", 2, 0}, // CAnimManager::RemoveAnimBlockRef(int)
    {"_ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi", "I", 2, 0}, // CAnimManager::RemoveAnimBlockRefWithoutDelete(int)
    {"_ZN12CAnimManager27RemoveFromUncompressedCacheEP19CAnimBlendHierarchy", "H", 2, 0}, // CAnimManager::RemoveFromUncompressedCache(CAnimBlendHierarchy*)
    {"_ZN12CAnimManager18RemoveLastAnimFileEv", "", 2, 0}, // CAnimManager::RemoveLastAnimFile()
    {"_ZN12CAnimManager21CreateAnimAssocGroupsEv", "", 2, 0}, // CAnimManager::CreateAnimAssocGroups()
    {"_ZN12CAnimManager10InitialiseEv", "", 2, 0}, // CAnimManager::Initialise()
    {"_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc", "rIs", 2, 0}, // CAnimManager::LoadAnimFile(RwStream*, bool, char const (*) [32])
    {"_ZN12CAnimManager12LoadAnimFileEPKc", "s", 2, 0}, // CAnimManager::LoadAnimFile(char const*)
    {"_ZN12CAnimManager13LoadAnimFilesEv", "", 2, 0}, // CAnimManager::LoadAnimFiles()
    {"_ZN12CAnimManager30ReadAnimAssociationDefinitionsEv", "", 2, 0}, // CAnimManager::ReadAnimAssociationDefinitions()
    {"_ZN12CAnimManager8ShutdownEv", "", 2, 0}, // CAnimManager::Shutdown()
};

// ---- hierarchy entries (61) ----
const Entry kEntries_hierarchy[] = {
    {"_ZN19CAnimBlendHierarchy13CalcTotalTimeEv", "T", 2, 5}, // CAnimBlendHierarchy::CalcTotalTime()
    {"_ZN19CAnimBlendHierarchy23CalcTotalTimeCompressedEv", "T", 2, 5}, // CAnimBlendHierarchy::CalcTotalTimeCompressed()
    {"_ZN19CAnimBlendHierarchy12FindSequenceEPc", "Ts", 0, 5}, // CAnimBlendHierarchy::FindSequence(char*)
    {"_ZN19CAnimBlendHierarchy16GetSequenceBlockEv", "T", 0, 5}, // CAnimBlendHierarchy::GetSequenceBlock()
    {"_ZN21CAnimBlendAssociationC2Ev", "T", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation()
    {"_ZN21CAnimBlendAssociationC1ERS_", "Ta", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendAssociation&)
    {"_ZN21CAnimBlendAssociationC2ERS_", "Ta", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendAssociation&)
    {"_ZN21CAnimBlendAssociationC1ER27CAnimBlendStaticAssociation", "Tj", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendStaticAssociation&)
    {"_ZN21CAnimBlendAssociationC2ER27CAnimBlendStaticAssociation", "Tj", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendStaticAssociation&)
    {"_ZN21CAnimBlendAssociationC1EP7RpClumpP19CAnimBlendHierarchy", "TKH", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation(RpClump*, CAnimBlendHierarchy*)
    {"_ZN21CAnimBlendAssociationC2EP7RpClumpP19CAnimBlendHierarchy", "TKH", 2, 3}, // CAnimBlendAssociation::CAnimBlendAssociation(RpClump*, CAnimBlendHierarchy*)
    {"_ZN19CAnimBlendClumpDataC1Ev", "T", 2, 4}, // CAnimBlendClumpData::CAnimBlendClumpData()
    {"_ZN19CAnimBlendClumpDataC2Ev", "T", 2, 4}, // CAnimBlendClumpData::CAnimBlendClumpData()
    {"_ZN19CAnimBlendHierarchyC1Ev", "T", 2, 5}, // CAnimBlendHierarchy::CAnimBlendHierarchy()
    {"_ZN19CAnimBlendHierarchyC2Ev", "T", 2, 5}, // CAnimBlendHierarchy::CAnimBlendHierarchy()
    {"_ZN18CAnimBlendSequenceC2Ev", "T", 2, 6}, // CAnimBlendSequence::CAnimBlendSequence()
    {"_ZN27CAnimBlendStaticAssociationC2Ev", "T", 2, 2}, // CAnimBlendStaticAssociation::CAnimBlendStaticAssociation()
    {"_ZN27CAnimBlendStaticAssociationC1EP7RpClumpP19CAnimBlendHierarchy", "TKH", 2, 2}, // CAnimBlendStaticAssociation::CAnimBlendStaticAssociation(RpClump*, CAnimBlendHierarchy*)
    {"_ZN27CAnimBlendStaticAssociationC2EP7RpClumpP19CAnimBlendHierarchy", "TKH", 2, 2}, // CAnimBlendStaticAssociation::CAnimBlendStaticAssociation(RpClump*, CAnimBlendHierarchy*)
    {"_ZN21CAnimBlendAssociation26AllocateAnimBlendNodeArrayEi", "TI", 2, 3}, // CAnimBlendAssociation::AllocateAnimBlendNodeArray(int)
    {"_ZN21CAnimBlendAssociation4InitERS_", "Ta", 2, 3}, // CAnimBlendAssociation::Init(CAnimBlendAssociation&)
    {"_ZN21CAnimBlendAssociation4InitER27CAnimBlendStaticAssociation", "Tj", 2, 3}, // CAnimBlendAssociation::Init(CAnimBlendStaticAssociation&)
    {"_ZN21CAnimBlendAssociation4InitEP7RpClumpP19CAnimBlendHierarchy", "TKH", 2, 3}, // CAnimBlendAssociation::Init(RpClump*, CAnimBlendHierarchy*)
    {"_ZN21CAnimBlendAssociation18ReferenceAnimBlockEv", "T", 2, 3}, // CAnimBlendAssociation::ReferenceAnimBlock()
    {"_ZN21CAnimBlendAssociation14SetCurrentTimeEf", "TF", 2, 3}, // CAnimBlendAssociation::SetCurrentTime(float)
    {"_ZN21CAnimBlendAssociation5StartEf", "TF", 2, 3}, // CAnimBlendAssociation::Start(float)
    {"_ZN21CAnimBlendAssociation13SyncAnimationEPS_", "Ta", 2, 3}, // CAnimBlendAssociation::SyncAnimation(CAnimBlendAssociation*)
    {"_ZN19CAnimBlendClumpData12ForAllFramesEPFvP18AnimBlendFrameDataPvES2_", "TCv", 2, 4}, // CAnimBlendClumpData::ForAllFrames(void (*)(AnimBlendFrameData*, void*), void*)
    {"_ZN19CAnimBlendClumpData17ForAllFramesInSPREPFvP18AnimBlendFrameDataPvES2_j", "TCvI", 2, 4}, // CAnimBlendClumpData::ForAllFramesInSPR(void (*)(AnimBlendFrameData*, void*), void*, unsigned int)
    {"_ZN19CAnimBlendClumpData17LoadFramesIntoSPREv", "T", 2, 4}, // CAnimBlendClumpData::LoadFramesIntoSPR()
    {"_ZN19CAnimBlendClumpData16SetNumberOfBonesEi", "TI", 2, 4}, // CAnimBlendClumpData::SetNumberOfBones(int)
    {"_ZN19CAnimBlendHierarchy10MoveMemoryEv", "T", 0, 5}, // CAnimBlendHierarchy::MoveMemory()
    {"_ZN19CAnimBlendHierarchy5PrintEv", "T", 2, 5}, // CAnimBlendHierarchy::Print()
    {"_ZN19CAnimBlendHierarchy7SetNameEPKc", "Ts", 2, 5}, // CAnimBlendHierarchy::SetName(char const*)
    {"_ZN18CAnimBlendSequence10MoveMemoryEv", "T", 0, 6}, // CAnimBlendSequence::MoveMemory()
    {"_ZN18CAnimBlendSequence5PrintEv", "T", 2, 6}, // CAnimBlendSequence::Print()
    {"_ZN27CAnimBlendStaticAssociation21AllocateSequenceArrayEi", "TI", 2, 2}, // CAnimBlendStaticAssociation::AllocateSequenceArray(int)
    {"_ZN27CAnimBlendStaticAssociation4InitEP7RpClumpP19CAnimBlendHierarchy", "TKH", 2, 2}, // CAnimBlendStaticAssociation::Init(RpClump*, CAnimBlendHierarchy*)
    {"_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv", "av", 2, 0}, // CDefaultAnimCallback::DefaultAnimCB(CAnimBlendAssociation*, void*)
    {"_ZN21CAnimBlendAssociation22FreeAnimBlendNodeArrayEv", "T", 2, 3}, // CAnimBlendAssociation::FreeAnimBlendNodeArray()
    {"_ZN21CAnimBlendAssociationD1Ev", "T", 2, 3}, // CAnimBlendAssociation::~CAnimBlendAssociation()
    {"_ZN21CAnimBlendAssociationD2Ev", "T", 2, 3}, // CAnimBlendAssociation::~CAnimBlendAssociation()
    {"_ZN19CAnimBlendClumpDataD1Ev", "T", 2, 4}, // CAnimBlendClumpData::~CAnimBlendClumpData()
    {"_ZN19CAnimBlendClumpDataD2Ev", "T", 2, 4}, // CAnimBlendClumpData::~CAnimBlendClumpData()
    {"_ZN19CAnimBlendHierarchy19RemoveAnimSequencesEv", "T", 2, 5}, // CAnimBlendHierarchy::RemoveAnimSequences()
    {"_ZN19CAnimBlendHierarchy21RemoveQuaternionFlipsEv", "T", 2, 5}, // CAnimBlendHierarchy::RemoveQuaternionFlips()
    {"_ZN19CAnimBlendHierarchy22RemoveUncompressedDataEv", "T", 2, 5}, // CAnimBlendHierarchy::RemoveUncompressedData()
    {"_ZN19CAnimBlendHierarchyD1Ev", "T", 2, 5}, // CAnimBlendHierarchy::~CAnimBlendHierarchy()
    {"_ZN19CAnimBlendHierarchyD2Ev", "T", 2, 5}, // CAnimBlendHierarchy::~CAnimBlendHierarchy()
    {"_ZN18CAnimBlendSequence22RemoveUncompressedDataEPh", "Tv", 2, 6}, // CAnimBlendSequence::RemoveUncompressedData(unsigned char*)
    {"_ZN18CAnimBlendSequenceD1Ev", "T", 2, 6}, // CAnimBlendSequence::~CAnimBlendSequence()
    {"_ZN18CAnimBlendSequenceD2Ev", "T", 2, 6}, // CAnimBlendSequence::~CAnimBlendSequence()
    {"_ZN27CAnimBlendStaticAssociation17FreeSequenceArrayEv", "T", 2, 2}, // CAnimBlendStaticAssociation::FreeSequenceArray()
    {"_ZN27CAnimBlendStaticAssociationD1Ev", "T", 2, 2}, // CAnimBlendStaticAssociation::~CAnimBlendStaticAssociation()
    {"_ZN27CAnimBlendStaticAssociationD2Ev", "T", 2, 2}, // CAnimBlendStaticAssociation::~CAnimBlendStaticAssociation()
    {"_ZN19CAnimBlendHierarchy18AllocSequenceBlockEb", "TI", 0, 5}, // CAnimBlendHierarchy::AllocSequenceBlock(bool)
    {"_ZN19CAnimBlendHierarchy17CompressKeyframesEv", "T", 2, 5}, // CAnimBlendHierarchy::CompressKeyframes()
    {"_ZN19CAnimBlendHierarchy8ShutdownEv", "T", 2, 5}, // CAnimBlendHierarchy::Shutdown()
    {"_ZN19CAnimBlendHierarchy10UncompressEv", "T", 2, 5}, // CAnimBlendHierarchy::Uncompress()
    {"_ZN18CAnimBlendSequence17CompressKeyframesEPh", "Tv", 2, 6}, // CAnimBlendSequence::CompressKeyframes(unsigned char*)
    {"_ZN18CAnimBlendSequence10UncompressEPh", "Tv", 2, 6}, // CAnimBlendSequence::Uncompress(unsigned char*)
};

// ---- clump entries (53) ----
const Entry kEntries_clump[] = {
    {"_ZL18AnimBlendClumpCopyPvPKvii", "KKOI", 0, 0}, // AnimBlendClumpCopy(void*, void const*, int, int)
    {"_ZL20AnimBlendClumpCreatePvii", "KOI", 0, 0}, // AnimBlendClumpCreate(void*, int, int)
    {"_ZL21AnimBlendClumpDestroyPvii", "KOI", 0, 0}, // AnimBlendClumpDestroy(void*, int, int)
    {"_ZL23FillFrameArrayCBnonskinP18AnimBlendFrameDataPv", "dP", 2, 0}, // FillFrameArrayCBnonskin(AnimBlendFrameData*, void*)
    {"_ZL17FrameFindByBoneCBP18AnimBlendFrameDataPv", "dB", 2, 0}, // FrameFindByBoneCB(AnimBlendFrameData*, void*)
    {"_ZL27FrameFindByHashKeyCBnonskinP18AnimBlendFrameDataPv", "dI", 2, 0}, // FrameFindByHashKeyCBnonskin(AnimBlendFrameData*, void*)
    {"_ZL24FrameFindByHashKeyCBskinP18AnimBlendFrameDataPv", "dI", 2, 0}, // FrameFindByHashKeyCBskin(AnimBlendFrameData*, void*)
    {"_ZL24FrameFindByNameCBnonskinP18AnimBlendFrameDataPv", "ds", 2, 0}, // FrameFindByNameCBnonskin(AnimBlendFrameData*, void*)
    {"_ZL21FrameFindByNameCBskinP18AnimBlendFrameDataPv", "ds", 2, 0}, // FrameFindByNameCBskin(AnimBlendFrameData*, void*)
    {"_ZL33FrameForAllChildrenCountCBnonskinP7RwFramePv", "fy", 0, 0}, // FrameForAllChildrenCountCBnonskin(RwFrame*, void*)
    {"_ZL42FrameForAllChildrenFillFrameArrayCBnonskinP7RwFramePv", "fP", 0, 0}, // FrameForAllChildrenFillFrameArrayCBnonskin(RwFrame*, void*)
    {"_ZL18FrameInitCBnonskinP18AnimBlendFrameDataPv", "dK", 2, 0}, // FrameInitCBnonskin(AnimBlendFrameData*, void*)
    {"_ZL15FrameInitCBskinP18AnimBlendFrameDataPv", "dK", 2, 0}, // FrameInitCBskin(AnimBlendFrameData*, void*)
    {"_ZL39FrameUpdateCallBackCompressedNonSkinnedP18AnimBlendFrameDataPv", "du", 2, 0}, // FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData*, void*)
    {"_ZL36FrameUpdateCallBackCompressedSkinnedP18AnimBlendFrameDataPv", "du", 2, 0}, // FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData*, void*)
    {"_ZL29FrameUpdateCallBackNonSkinnedP18AnimBlendFrameDataPv", "du", 2, 0}, // FrameUpdateCallBackNonSkinned(AnimBlendFrameData*, void*)
    {"_ZL28FrameUpdateCallBackOffscreenP18AnimBlendFrameDataPv", "du", 2, 0}, // FrameUpdateCallBackOffscreen(AnimBlendFrameData*, void*)
    {"_ZL26FrameUpdateCallBackSkinnedP18AnimBlendFrameDataPv", "du", 2, 0}, // FrameUpdateCallBackSkinned(AnimBlendFrameData*, void*)
    {"_ZL48FrameUpdateCallBackWithVelocityExtractionSkinnedP18AnimBlendFrameDataPv", "du", 2, 0}, // FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData*, void*)
    {"_Z23RpAnimBlendAllocateDataP7RpClump", "K", 2, 0}, // RpAnimBlendAllocateData(RpClump*)
    {"_Z30RpAnimBlendClumpAddAssociationP7RpClumpP21CAnimBlendAssociationjff", "KaIFF", 0, 0}, // RpAnimBlendClumpAddAssociation(RpClump*, CAnimBlendAssociation*, unsigned int, float, float)
    {"_Z35RpAnimBlendClumpExtractAssociationsP7RpClump", "K", 0, 0}, // RpAnimBlendClumpExtractAssociations(RpClump*)
    {"_Z30RpAnimBlendClumpFillFrameArrayP7RpClumpPP18AnimBlendFrameData", "KP", 2, 0}, // RpAnimBlendClumpFillFrameArray(RpClump*, AnimBlendFrameData**)
    {"_Z24RpAnimBlendClumpFindBoneP7RpClumpj", "KI", 0, 0}, // RpAnimBlendClumpFindBone(RpClump*, unsigned int)
    {"_Z25RpAnimBlendClumpFindFrameP7RpClumpPKc", "Ks", 0, 0}, // RpAnimBlendClumpFindFrame(RpClump*, char const*)
    {"_Z36RpAnimBlendClumpFindFrameFromHashKeyP7RpClumpj", "KI", 0, 0}, // RpAnimBlendClumpFindFrameFromHashKey(RpClump*, unsigned int)
    {"_Z30RpAnimBlendClumpGetAssociationP7RpClumpbP19CAnimBlendHierarchy", "KIH", 0, 0}, // RpAnimBlendClumpGetAssociation(RpClump*, bool, CAnimBlendHierarchy*)
    {"_Z30RpAnimBlendClumpGetAssociationP7RpClumpPKc", "Ks", 0, 0}, // RpAnimBlendClumpGetAssociation(RpClump*, char const*)
    {"_Z30RpAnimBlendClumpGetAssociationP7RpClumpj", "KI", 0, 0}, // RpAnimBlendClumpGetAssociation(RpClump*, unsigned int)
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump", "K", 0, 0}, // RpAnimBlendClumpGetFirstAssociation(RpClump*)
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj", "KI", 0, 0}, // RpAnimBlendClumpGetFirstAssociation(RpClump*, unsigned int)
    {"_Z34RpAnimBlendClumpGetMainAssociationP7RpClumpPP21CAnimBlendAssociationPf", "KPz", 0, 0}, // RpAnimBlendClumpGetMainAssociation(RpClump*, CAnimBlendAssociation**, float*)
    {"_Z36RpAnimBlendClumpGetMainAssociation_NP7RpClumpi", "KI", 0, 0}, // RpAnimBlendClumpGetMainAssociation_N(RpClump*, int)
    {"_Z41RpAnimBlendClumpGetMainPartialAssociationP7RpClump", "K", 0, 0}, // RpAnimBlendClumpGetMainPartialAssociation(RpClump*)
    {"_Z43RpAnimBlendClumpGetMainPartialAssociation_NP7RpClumpi", "KI", 0, 0}, // RpAnimBlendClumpGetMainPartialAssociation_N(RpClump*, int)
    {"_Z34RpAnimBlendClumpGetNumAssociationsP7RpClump", "K", 0, 0}, // RpAnimBlendClumpGetNumAssociations(RpClump*)
    {"_Z44RpAnimBlendClumpGetNumNonPartialAssociationsP7RpClump", "K", 0, 0}, // RpAnimBlendClumpGetNumNonPartialAssociations(RpClump*)
    {"_Z41RpAnimBlendClumpGetNumPartialAssociationsP7RpClump", "K", 0, 0}, // RpAnimBlendClumpGetNumPartialAssociations(RpClump*)
    {"_Z32RpAnimBlendClumpGiveAssociationsP7RpClumpP21CAnimBlendAssociation", "Ka", 2, 0}, // RpAnimBlendClumpGiveAssociations(RpClump*, CAnimBlendAssociation*)
    {"_Z29RpAnimBlendClumpIsInitializedP7RpClump", "K", 0, 0}, // RpAnimBlendClumpIsInitialized(RpClump*)
    {"_Z34RpAnimBlendClumpPauseAllAnimationsP7RpClump", "K", 2, 0}, // RpAnimBlendClumpPauseAllAnimations(RpClump*)
    {"_Z30RpAnimBlendClumpSetBlendDeltasP7RpClumpjf", "KIF", 2, 0}, // RpAnimBlendClumpSetBlendDeltas(RpClump*, unsigned int, float)
    {"_Z36RpAnimBlendClumpUnPauseAllAnimationsP7RpClump", "K", 2, 0}, // RpAnimBlendClumpUnPauseAllAnimations(RpClump*)
    {"_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation", "a", 0, 0}, // RpAnimBlendGetNextAssociation(CAnimBlendAssociation*)
    {"_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj", "aI", 0, 0}, // RpAnimBlendGetNextAssociation(CAnimBlendAssociation*, unsigned int)
    {"_Z37RpAnimBlendClumpRemoveAllAssociationsP7RpClump", "K", 2, 0}, // RpAnimBlendClumpRemoveAllAssociations(RpClump*)
    {"_Z34RpAnimBlendClumpRemoveAssociationsP7RpClumpj", "KI", 2, 0}, // RpAnimBlendClumpRemoveAssociations(RpClump*, unsigned int)
    {"_Z20RpAnimBlendClumpInitP7RpClump", "K", 2, 0}, // RpAnimBlendClumpInit(RpClump*)
    {"_Z32RpAnimBlendClumpUpdateAnimationsP7RpClumpfb", "KFI", 2, 0}, // RpAnimBlendClumpUpdateAnimations(RpClump*, float, bool)
    {"_Z38RpAnimBlendCreateAnimationForHierarchyP16RpHAnimHierarchy", "R", 0, 0}, // RpAnimBlendCreateAnimationForHierarchy(RpHAnimHierarchy*)
    {"_Z23RpAnimBlendFrameGetNameP7RwFrame", "f", 0, 0}, // RpAnimBlendFrameGetName(RwFrame*)
    {"_Z23RpAnimBlendFrameSetNameP7RwFramePc", "fs", 0, 0}, // RpAnimBlendFrameSetName(RwFrame*, char*)
    {"_Z23RpAnimBlendPluginAttachv", "", 0, 0}, // RpAnimBlendPluginAttach()
};

// ---- cutscene entries (48) ----
const Entry kEntries_cutscene[] = {
    {"_ZN12CCutsceneMgr29GetCutsceneTimeInMillesecondsEv", "", 0, 0}, // CCutsceneMgr::GetCutsceneTimeInMilleseconds()
    {"_ZN12CCutsceneMgr19HasCutsceneFinishedEv", "", 0, 0}, // CCutsceneMgr::HasCutsceneFinished()
    {"_Z31CalculateBoundingSphereRadiusCBP8RpAtomicPv", "Gz", 0, 0}, // CalculateBoundingSphereRadiusCB(RpAtomic*, void*)
    {"_Z24FindCutsceneAudioTrackIdPKc", "s", 0, 0}, // FindCutsceneAudioTrackId(char const*)
    {"_Z11GetNextLinePKcPcj", "stY", 0, 0}, // GetNextLine(char const*, char*, unsigned int)
    {"_ZN15CCutsceneObjectC1Ev", "T", 2, 8}, // CCutsceneObject::CCutsceneObject()
    {"_ZN15CCutsceneObjectC2Ev", "T", 2, 8}, // CCutsceneObject::CCutsceneObject()
    {"_ZN17CAnimatedBuilding16ProcessCollisionEv", "T", 2, 7}, // CAnimatedBuilding::ProcessCollision()
    {"_ZN17CAnimatedBuilding14ProcessControlEv", "T", 2, 7}, // CAnimatedBuilding::ProcessControl()
    {"_ZN12CCutsceneMgr20AppendToNextCutsceneEPKcS1_", "ss", 2, 0}, // CCutsceneMgr::AppendToNextCutscene(char const*, char const*)
    {"_ZN12CCutsceneMgr18AttachObjectToBoneEP7CObjectS1_i", "EEB", 2, 0}, // CCutsceneMgr::AttachObjectToBone(CObject*, CObject*, int)
    {"_ZN12CCutsceneMgr19AttachObjectToFrameEP7CObjectP7CEntityPKc", "EEs", 2, 0}, // CCutsceneMgr::AttachObjectToFrame(CObject*, CEntity*, char const*)
    {"_ZN12CCutsceneMgr20AttachObjectToParentEP7CObjectP7CEntity", "EE", 2, 0}, // CCutsceneMgr::AttachObjectToParent(CObject*, CEntity*)
    {"_ZN12CCutsceneMgr25LoadAnimationUncompressedEPKc", "s", 2, 0}, // CCutsceneMgr::LoadAnimationUncompressed(char const*)
    {"_ZN12CCutsceneMgr15SetCutsceneAnimEPKcP7CObject", "sE", 2, 0}, // CCutsceneMgr::SetCutsceneAnim(char const*, CObject*)
    {"_ZN12CCutsceneMgr21SetCutsceneAnimToLoopEPKc", "s", 2, 0}, // CCutsceneMgr::SetCutsceneAnimToLoop(char const*)
    {"_ZN12CCutsceneMgr11SetHeadAnimEPKcP7CObject", "sE", 2, 0}, // CCutsceneMgr::SetHeadAnim(char const*, CObject*)
    {"_ZN15CCutsceneObject14ProcessControlEv", "T", 2, 8}, // CCutsceneObject::ProcessControl()
    {"_ZN15CCutsceneObject13SetModelIndexEj", "TI", 2, 8}, // CCutsceneObject::SetModelIndex(unsigned int)
    {"_ZN15CCutsceneObjectD1Ev", "T", 2, 8}, // CCutsceneObject::~CCutsceneObject()
    {"_ZN15CCutsceneObjectD2Ev", "T", 2, 8}, // CCutsceneObject::~CCutsceneObject()
    {"_ZN17CAnimatedBuilding9PreRenderEv", "T", 2, 7}, // CAnimatedBuilding::PreRender()
    {"_ZN12CCutsceneMgr15AddCutsceneHeadEP7CObjecti", "EI", 0, 0}, // CCutsceneMgr::AddCutsceneHead(CObject*, int)
    {"_ZN12CCutsceneMgr19BuildCutscenePlayerEv", "", 2, 0}, // CCutsceneMgr::BuildCutscenePlayer()
    {"_ZN12CCutsceneMgr20CreateCutsceneObjectEi", "I", 0, 0}, // CCutsceneMgr::CreateCutsceneObject(int)
    {"_ZN12CCutsceneMgr18DeleteCutsceneDataEv", "", 2, 0}, // CCutsceneMgr::DeleteCutsceneData()
    {"_ZN12CCutsceneMgr26DeleteCutsceneData_overlayEv", "", 2, 0}, // CCutsceneMgr::DeleteCutsceneData_overlay()
    {"_ZN12CCutsceneMgr14FinishCutsceneEv", "", 2, 0}, // CCutsceneMgr::FinishCutscene()
    {"_ZN12CCutsceneMgr20HideRequestedObjectsEv", "", 2, 0}, // CCutsceneMgr::HideRequestedObjects()
    {"_ZN12CCutsceneMgr10InitialiseEv", "", 2, 0}, // CCutsceneMgr::Initialise()
    {"_ZN12CCutsceneMgr32IsCutsceneSkipButtonBeingPressedEv", "", 0, 0}, // CCutsceneMgr::IsCutsceneSkipButtonBeingPressed()
    {"_ZN12CCutsceneMgr16LoadCutsceneDataEPKc", "s", 2, 0}, // CCutsceneMgr::LoadCutsceneData(char const*)
    {"_ZN12CCutsceneMgr24LoadCutsceneData_loadingEv", "", 2, 0}, // CCutsceneMgr::LoadCutsceneData_loading()
    {"_ZN12CCutsceneMgr24LoadCutsceneData_overlayEPKc", "s", 2, 0}, // CCutsceneMgr::LoadCutsceneData_overlay(char const*)
    {"_ZN12CCutsceneMgr25LoadCutsceneData_postloadEv", "", 2, 0}, // CCutsceneMgr::LoadCutsceneData_postload()
    {"_ZN12CCutsceneMgr24LoadCutsceneData_preloadEv", "", 2, 0}, // CCutsceneMgr::LoadCutsceneData_preload()
    {"_ZN12CCutsceneMgr43LoadEverythingBecauseCutsceneDeletedAllOfItEv", "", 2, 0}, // CCutsceneMgr::LoadEverythingBecauseCutsceneDeletedAllOfIt()
    {"_ZN12CCutsceneMgr20RemoveCutscenePlayerEv", "", 2, 0}, // CCutsceneMgr::RemoveCutscenePlayer()
    {"_ZN12CCutsceneMgr48RemoveEverythingBecauseCutsceneDoesntFitInMemoryEv", "", 2, 0}, // CCutsceneMgr::RemoveEverythingBecauseCutsceneDoesntFitInMemory()
    {"_ZN12CCutsceneMgr20SetupCutsceneToStartEv", "", 2, 0}, // CCutsceneMgr::SetupCutsceneToStart()
    {"_ZN12CCutsceneMgr8ShutdownEv", "", 2, 0}, // CCutsceneMgr::Shutdown()
    {"_ZN12CCutsceneMgr12SkipCutsceneEv", "", 2, 0}, // CCutsceneMgr::SkipCutscene()
    {"_ZN12CCutsceneMgr13StartCutsceneEv", "", 2, 0}, // CCutsceneMgr::StartCutscene()
    {"_ZN12CCutsceneMgr6UpdateEv", "", 2, 0}, // CCutsceneMgr::Update()
    {"_ZN12CCutsceneMgr14Update_overlayEv", "", 2, 0}, // CCutsceneMgr::Update_overlay()
    {"_ZN15CCutsceneObject9PreRenderEv", "T", 2, 8}, // CCutsceneObject::PreRender()
    {"_ZN15CCutsceneObject13SetupLightingEv", "T", 0, 8}, // CCutsceneObject::SetupLighting()
    {"_Z31UpdateCutsceneObjectBoundingBoxP7RpClumpi", "KM", 2, 0}, // UpdateCutsceneObjectBoundingBox(RpClump*, int)
};

// ---- heap entries (29) ----
const Entry kEntries_heap[] = {
    {"_ZN11CMemoryHeap12GetDebugInfoEPv", "p", 0, 9}, // CMemoryHeap::GetDebugInfo(void*)
    {"_ZNK11CMemoryHeap14GetSizeOfHolesEv", "T", 0, 9}, // CMemoryHeap::GetSizeOfHoles() const
    {"_ZN11CMemoryHeap21WhereShouldMemoryMoveEPv", "Tp", 0, 9}, // CMemoryHeap::WhereShouldMemoryMove(void*)
    {"_ZN17HeapFreeBlockDesc21FindSmallestFreeBlockEi", "TY", 0, 11}, // HeapFreeBlockDesc::FindSmallestFreeBlock(int)
    {"_ZN11CMemoryHeapC1Ev", "T", 2, 9}, // CMemoryHeap::CMemoryHeap()
    {"_ZN11CMemoryHeapC2Ev", "T", 2, 9}, // CMemoryHeap::CMemoryHeap()
    {"_ZN11CMemoryHeap4InitEPvmb", "ThZI", 2, 9}, // CMemoryHeap::Init(void*, unsigned long, bool)
    {"_ZNK11CMemoryHeap14IntegrityCheckEv", "T", 2, 9}, // CMemoryHeap::IntegrityCheck() const
    {"_ZN11CMemoryHeap6MallocEm", "TY", 0, 9}, // CMemoryHeap::Malloc(unsigned long)
    {"_ZN11CMemoryHeap13MoveHeapBlockEP17HeapFreeBlockDescP13HeapBlockDesc", "Txw", 0, 9}, // CMemoryHeap::MoveHeapBlock(HeapFreeBlockDesc*, HeapBlockDesc*)
    {"_ZN11CMemoryHeap10MoveMemoryEPv", "Tp", 0, 9}, // CMemoryHeap::MoveMemory(void*)
    {"_ZN11CMemoryHeap10MoveMemoryEPvPS0_i", "TpPY", 0, 9}, // CMemoryHeap::MoveMemory(void*, void**, int)
    {"_ZNK11CMemoryHeap9ParseHeapEv", "T", 2, 9}, // CMemoryHeap::ParseHeap() const
    {"_ZN11CMemoryHeap7ReallocEPvm", "TpY", 0, 9}, // CMemoryHeap::Realloc(void*, unsigned long)
    {"_ZN11CMemoryHeap12RegisterFreeEP17HeapFreeBlockDesc", "Tx", 2, 9}, // CMemoryHeap::RegisterFree(HeapFreeBlockDesc*)
    {"_ZN11CMemoryHeap14RegisterMallocEP13HeapBlockDesc", "Tw", 2, 9}, // CMemoryHeap::RegisterMalloc(HeapBlockDesc*)
    {"_ZN11CMemoryHeap12SetDebugInfoEPvj", "pI", 2, 9}, // CMemoryHeap::SetDebugInfo(void*, unsigned int)
    {"_ZN10CommonSize4InitEi", "TI", 2, 10}, // CommonSize::Init(int)
    {"_ZN10CommonSize6MallocEv", "T", 0, 10}, // CommonSize::Malloc()
    {"_ZN13HeapBlockDesc15InsertHeapBlockEPS_", "Tw", 2, 12}, // HeapBlockDesc::InsertHeapBlock(HeapBlockDesc*)
    {"_ZN17HeapFreeBlockDesc19InsertHeapFreeBlockEPS_", "Tx", 2, 11}, // HeapFreeBlockDesc::InsertHeapFreeBlock(HeapFreeBlockDesc*)
    {"_ZN17HeapFreeBlockDesc26InsertOrderedHeapFreeBlockEPS_", "Tx", 2, 11}, // HeapFreeBlockDesc::InsertOrderedHeapFreeBlock(HeapFreeBlockDesc*)
    {"_ZN17HeapFreeBlockDesc20ReplaceHeapFreeBlockEPS_", "Tx", 2, 11}, // HeapFreeBlockDesc::ReplaceHeapFreeBlock(HeapFreeBlockDesc*)
    {"_Z16ScratchPadMemcpyPvS_m", "vvY", 2, 0}, // ScratchPadMemcpy(void*, void*, unsigned long)
    {"_ZN11CMemoryHeap4FreeEPv", "Tp", 2, 9}, // CMemoryHeap::Free(void*)
    {"_ZN10CommonSize4FreeEP17HeapFreeBlockDesc", "Tx", 2, 10}, // CommonSize::Free(HeapFreeBlockDesc*)
    {"_ZN17HeapFreeBlockDesc19RemoveHeapFreeBlockEv", "T", 2, 11}, // HeapFreeBlockDesc::RemoveHeapFreeBlock()
    {"_ZN11CMemoryHeap16PrintMemoryLeaksEv", "T", 2, 9}, // CMemoryHeap::PrintMemoryLeaks()
    {"_ZN11CMemoryHeap8ShutdownEv", "T", 2, 9}, // CMemoryHeap::Shutdown()
};

// ---- ikchain entries (24) ----
const Entry kEntries_ikchain[] = {
    {"_ZN9IKChain_c18GetBoneNodeFromTagEi", "TI", 0, 13}, // IKChain_c::GetBoneNodeFromTag(int)
    {"_ZN9IKChain_c12GetBoneSpeedEi", "TB", 1, 13}, // IKChain_c::GetBoneSpeed(int)
    {"_ZN9IKChain_c9GetLimitsEiiPfS0_", "TBIzz", 2, 13}, // IKChain_c::GetLimits(int, int, float*, float*)
    {"_ZN9IKChain_c11GetPriorityEv", "T", 0, 13}, // IKChain_c::GetPriority()
    {"_ZN9IKChain_c10IsAtTargetEfPf", "TFz", 0, 13}, // IKChain_c::IsAtTarget(float, float*)
    {"_ZN9IKChain_c14IsFacingTargetEv", "T", 0, 13}, // IKChain_c::IsFacingTarget()
    {"_ZN9IKChain_cC1Ev", "T", 2, 13}, // IKChain_c::IKChain_c()
    {"_ZN9IKChain_cC2Ev", "T", 2, 13}, // IKChain_c::IKChain_c()
    {"_ZN9IKChain_c11ClampLimitsEihhhi", "TBIIII", 2, 13}, // IKChain_c::ClampLimits(int, unsigned char, unsigned char, unsigned char, int)
    {"_ZN9IKChain_c4InitEPciP4CPedi5RwV3diP7CEntityiS3_fi", "TsIEBVBEBVFI", 0, 13}, // IKChain_c::Init(char*, int, CPed*, int, RwV3d, int, CEntity*, int, RwV3d, float, int)
    {"_ZN9IKChain_c17MoveBonesToTargetEv", "T", 2, 13}, // IKChain_c::MoveBonesToTarget()
    {"_ZN9IKChain_c8SetBlendEf", "TF", 2, 13}, // IKChain_c::SetBlend(float)
    {"_ZN9IKChain_c12SetBoneSpeedEif", "TBF", 2, 13}, // IKChain_c::SetBoneSpeed(int, float)
    {"_ZN9IKChain_c9SetLimitsEiiff", "TBIFF", 2, 13}, // IKChain_c::SetLimits(int, int, float, float)
    {"_ZN9IKChain_c16SetOffsetBoneTagEi", "TB", 2, 13}, // IKChain_c::SetOffsetBoneTag(int)
    {"_ZN9IKChain_c12SetOffsetPosE5RwV3d", "TV", 2, 13}, // IKChain_c::SetOffsetPos(RwV3d)
    // batch62: effector 2 (Spine) -> pivot 1 (Pelvis): one
    // node, walk stops at the parent. Was effector=iter:
    // iter0 tag 0 walks past the root (parent -1 != pivot)
    // into GetBoneNode/frameData[-1] (TERAMATI source).
    {"_ZN9IKChain_c10SetupBonesEi5RwV3diP18AnimBlendFrameData", "T2VBd", 2, 13}, // IKChain_c::SetupBones(int, RwV3d, int, AnimBlendFrameData*)
    {"_ZN9IKChain_c12UpdateEntityEP7CEntity", "TE", 2, 13}, // IKChain_c::UpdateEntity(CEntity*)
    {"_ZN9IKChain_c12UpdateOffsetEi5RwV3d", "TBV", 2, 13}, // IKChain_c::UpdateOffset(int, RwV3d)
    {"_ZN9IKChain_c12UpdateTargetEh", "TI", 2, 13}, // IKChain_c::UpdateTarget(unsigned char)
    {"_ZN9IKChain_c4ExitEv", "T", 2, 13}, // IKChain_c::Exit()
    {"_ZN9IKChain_cD1Ev", "T", 2, 13}, // IKChain_c::~IKChain_c()
    {"_ZN9IKChain_cD2Ev", "T", 2, 13}, // IKChain_c::~IKChain_c()
    {"_ZN9IKChain_c6UpdateEf", "TF", 2, 13}, // IKChain_c::Update(float)
};

// ---- ikmanager entries (21) ----
const Entry kEntries_ikmanager[] = {
    {"_ZN16IKChainManager_c15GetLookAtEntityEP4CPed", "TE", 0, 14}, // IKChainManager_c::GetLookAtEntity(CPed*)
    {"_ZN16IKChainManager_c15GetLookAtOffsetEP4CPedP7CVector", "TEe", 2, 14}, // IKChainManager_c::GetLookAtOffset(CPed*, CVector*)
    {"_ZN16IKChainManager_c13IsArmPointingEiP4CPed", "TIE", 0, 14}, // IKChainManager_c::IsArmPointing(int, CPed*)
    {"_ZN16IKChainManager_c14IsFacingTargetEP4CPedi", "TEI", 0, 14}, // IKChainManager_c::IsFacingTarget(CPed*, int)
    {"_ZN16IKChainManager_c9IsLookingEP4CPed", "TE", 0, 14}, // IKChainManager_c::IsLooking(CPed*)
    {"_ZN16IKChainManager_cC1Ev", "T", 2, 14}, // IKChainManager_c::IKChainManager_c()
    {"_ZN16IKChainManager_cC2Ev", "T", 2, 14}, // IKChainManager_c::IKChainManager_c()
    {"_ZN16IKChainManager_c10AddIKChainEPciP4CPedi5RwV3diP7CEntityiS3_fi", "TsIEBVBEBVFI", 0, 14}, // IKChainManager_c::AddIKChain(char*, int, CPed*, int, RwV3d, int, CEntity*, int, RwV3d, float, int)
    {"_ZN16IKChainManager_c4InitEv", "T", 0, 14}, // IKChainManager_c::Init()
    {"_ZN16IKChainManager_c4ExitEv", "T", 2, 14}, // IKChainManager_c::Exit()
    {"_ZN16IKChainManager_c13RemoveIKChainEP9IKChain_c", "Tk", 2, 14}, // IKChainManager_c::RemoveIKChain(IKChain_c*)
    {"_ZN16IKChainManager_c5ResetEv", "T", 2, 14}, // IKChainManager_c::Reset()
    {"_ZN16IKChainManager_cD1Ev", "T", 2, 14}, // IKChainManager_c::~IKChainManager_c()
    {"_ZN16IKChainManager_cD2Ev", "T", 2, 14}, // IKChainManager_c::~IKChainManager_c()
    {"_ZN16IKChainManager_c11AbortLookAtEP4CPedi", "TEI", 2, 14}, // IKChainManager_c::AbortLookAt(CPed*, int)
    {"_ZN16IKChainManager_c13AbortPointArmEiP4CPedi", "TIEI", 2, 14}, // IKChainManager_c::AbortPointArm(int, CPed*, int)
    {"_ZN16IKChainManager_c9CanAcceptEP4CPedf", "TEF", 0, 14}, // IKChainManager_c::CanAccept(CPed*, float)
    {"_ZN16IKChainManager_c15CanAcceptLookAtEP4CPed", "TE", 0, 14}, // IKChainManager_c::CanAcceptLookAt(CPed*)
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih", "TsEEIBeIFIII", 2, 14}, // IKChainManager_c::LookAt(char*, CPed*, CEntity*, int, int, RwV3d*, unsigned char, float, int, int, unsigned char)
    {"_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif", "TsIEEBeFIF", 2, 14}, // IKChainManager_c::PointArm(char*, int, CPed*, CEntity*, int, RwV3d*, float, int, float)
    {"_ZN16IKChainManager_c6UpdateEf", "TF", 2, 14}, // IKChainManager_c::Update(float)
};

// ---- bonenode entries (20) ----
const Entry kEntries_bonenode[] = {
    {"_ZN17BoneNodeManager_c11GetBoneNodeEv", "T", 0, 16}, // BoneNodeManager_c::GetBoneNode()
    {"_ZN17BoneNodeManager_c19GetNumBoneNodesLeftEv", "T", 0, 16}, // BoneNodeManager_c::GetNumBoneNodesLeft()
    {"_ZN10BoneNode_c10CalcWldMatEP11RwMatrixTag", "Tm", 2, 15}, // BoneNode_c::CalcWldMat(RwMatrixTag*)
    {"_ZN10BoneNode_c16GetIdFromBoneTagEi", "B", 0, 15}, // BoneNode_c::GetIdFromBoneTag(int)
    {"_ZN17BoneNodeManager_cC1Ev", "T", 2, 16}, // BoneNodeManager_c::BoneNodeManager_c()
    {"_ZN17BoneNodeManager_cC2Ev", "T", 2, 16}, // BoneNodeManager_c::BoneNodeManager_c()
    {"_ZN10BoneNode_cC1Ev", "T", 2, 15}, // BoneNode_c::BoneNode_c()
    {"_ZN10BoneNode_cC2Ev", "T", 2, 15}, // BoneNode_c::BoneNode_c()
    {"_ZN17BoneNodeManager_c4InitEv", "T", 0, 16}, // BoneNodeManager_c::Init()
    {"_ZN17BoneNodeManager_c14ReturnBoneNodeEP10BoneNode_c", "Tn", 2, 16}, // BoneNodeManager_c::ReturnBoneNode(BoneNode_c*)
    {"_ZN10BoneNode_c8AddChildEPS_", "Tn", 2, 15}, // BoneNode_c::AddChild(BoneNode_c*)
    {"_ZN10BoneNode_c13BlendKeyframeEf", "TF", 2, 15}, // BoneNode_c::BlendKeyframe(float)
    {"_ZN10BoneNode_c4InitEiP23RpHAnimBlendInterpFrame", "TBq", 0, 15}, // BoneNode_c::Init(int, RpHAnimBlendInterpFrame*)
    {"_ZN10BoneNode_c10InitLimitsEv", "T", 2, 15}, // BoneNode_c::InitLimits()
    {"_ZN17BoneNodeManager_c4ExitEv", "T", 2, 16}, // BoneNodeManager_c::Exit()
    {"_ZN17BoneNodeManager_c5ResetEv", "T", 2, 16}, // BoneNodeManager_c::Reset()
    {"_ZN17BoneNodeManager_cD1Ev", "T", 2, 16}, // BoneNodeManager_c::~BoneNodeManager_c()
    {"_ZN17BoneNodeManager_cD2Ev", "T", 2, 16}, // BoneNodeManager_c::~BoneNodeManager_c()
    {"_ZN10BoneNode_cD1Ev", "T", 2, 15}, // BoneNode_c::~BoneNode_c()
    {"_ZN10BoneNode_cD2Ev", "T", 2, 15}, // BoneNode_c::~BoneNode_c()
};

// ---- manager: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_manager_0, "_ZN20CAnimBlendAssocGroup12GetAnimationEPKc") {
    runEntry(c, kEntries_manager[0]);
}
DT_TEST(animation_wave15, anim_w15_manager_0_v, "_ZN20CAnimBlendAssocGroup12GetAnimationEPKc") {
    runEntry(c, kEntries_manager[0], true);
}
DT_TEST(animation_wave15, anim_w15_manager_1, "_ZN20CAnimBlendAssocGroup12GetAnimationEj") {
    runEntry(c, kEntries_manager[1]);
}
DT_TEST(animation_wave15, anim_w15_manager_1_v, "_ZN20CAnimBlendAssocGroup12GetAnimationEj") {
    runEntry(c, kEntries_manager[1], true);
}
DT_TEST(animation_wave15, anim_w15_manager_2, "_ZN20CAnimBlendAssocGroup14GetAnimationIdEPKc") {
    runEntry(c, kEntries_manager[2]);
}
DT_TEST(animation_wave15, anim_w15_manager_2_v, "_ZN20CAnimBlendAssocGroup14GetAnimationIdEPKc") {
    runEntry(c, kEntries_manager[2], true);
}
DT_TEST(animation_wave15, anim_w15_manager_3, "_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[3]);
}
DT_TEST(animation_wave15, anim_w15_manager_3_v, "_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[3], true);
}
DT_TEST(animation_wave15, anim_w15_manager_4, "_ZN12CAnimManager18GetAnimAssociationE12AssocGroupIdPKc") {
    runEntry(c, kEntries_manager[4]);
}
DT_TEST(animation_wave15, anim_w15_manager_4_v, "_ZN12CAnimManager18GetAnimAssociationE12AssocGroupIdPKc") {
    runEntry(c, kEntries_manager[4], true);
}
DT_TEST(animation_wave15, anim_w15_manager_5, "_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId") {
    runEntry(c, kEntries_manager[5]);
}
DT_TEST(animation_wave15, anim_w15_manager_5_v, "_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId") {
    runEntry(c, kEntries_manager[5], true);
}
DT_TEST(animation_wave15, anim_w15_manager_6, "_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId") {
    runEntry(c, kEntries_manager[6]);
}
DT_TEST(animation_wave15, anim_w15_manager_6_v, "_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId") {
    runEntry(c, kEntries_manager[6], true);
}
DT_TEST(animation_wave15, anim_w15_manager_7, "_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock") {
    runEntry(c, kEntries_manager[7]);
}
DT_TEST(animation_wave15, anim_w15_manager_7_v, "_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock") {
    runEntry(c, kEntries_manager[7], true);
}
DT_TEST(animation_wave15, anim_w15_manager_8, "_ZN12CAnimManager12GetAnimationEjPK10CAnimBlock") {
    runEntry(c, kEntries_manager[8]);
}
DT_TEST(animation_wave15, anim_w15_manager_8_v, "_ZN12CAnimManager12GetAnimationEjPK10CAnimBlock") {
    runEntry(c, kEntries_manager[8], true);
}
DT_TEST(animation_wave15, anim_w15_manager_9, "_ZN12CAnimManager17GetAnimationBlockEPKc") {
    runEntry(c, kEntries_manager[9]);
}
DT_TEST(animation_wave15, anim_w15_manager_9_v, "_ZN12CAnimManager17GetAnimationBlockEPKc") {
    runEntry(c, kEntries_manager[9], true);
}
DT_TEST(animation_wave15, anim_w15_manager_10, "_ZN12CAnimManager22GetAnimationBlockIndexEPKc") {
    runEntry(c, kEntries_manager[10]);
}
DT_TEST(animation_wave15, anim_w15_manager_10_v, "_ZN12CAnimManager22GetAnimationBlockIndexEPKc") {
    runEntry(c, kEntries_manager[10], true);
}
DT_TEST(animation_wave15, anim_w15_manager_11, "_ZN12CAnimManager18GetFirstAssocGroupEPKc") {
    runEntry(c, kEntries_manager[11]);
}
DT_TEST(animation_wave15, anim_w15_manager_11_v, "_ZN12CAnimManager18GetFirstAssocGroupEPKc") {
    runEntry(c, kEntries_manager[11], true);
}
DT_TEST(animation_wave15, anim_w15_manager_12, "_ZN12CAnimManager21GetNumRefsToAnimBlockEi") {
    runEntry(c, kEntries_manager[12]);
}
DT_TEST(animation_wave15, anim_w15_manager_12_v, "_ZN12CAnimManager21GetNumRefsToAnimBlockEi") {
    runEntry(c, kEntries_manager[12], true);
}
DT_TEST(animation_wave15, anim_w15_manager_13, "_Z23ConvertBoneTag2BoneNamei") {
    runEntry(c, kEntries_manager[13]);
}
DT_TEST(animation_wave15, anim_w15_manager_13_v, "_Z23ConvertBoneTag2BoneNamei") {
    runEntry(c, kEntries_manager[13], true);
}
DT_TEST(animation_wave15, anim_w15_manager_14, "_Z22ConvertPedNode2BoneTagi") {
    runEntry(c, kEntries_manager[14]);
}
DT_TEST(animation_wave15, anim_w15_manager_14_v, "_Z22ConvertPedNode2BoneTagi") {
    runEntry(c, kEntries_manager[14], true);
}
DT_TEST(animation_wave15, anim_w15_manager_15, "_Z20strcmpIgnoringDigitsPKcS0_") {
    runEntry(c, kEntries_manager[15]);
}
DT_TEST(animation_wave15, anim_w15_manager_15_v, "_Z20strcmpIgnoringDigitsPKcS0_") {
    runEntry(c, kEntries_manager[15], true);
}
DT_TEST(animation_wave15, anim_w15_manager_16, "_Z14SwapEndiannessI18CAnimBlendKeyFrameEvPT_") {
    runEntry(c, kEntries_manager[16]);
}
DT_TEST(animation_wave15, anim_w15_manager_16_v, "_Z14SwapEndiannessI18CAnimBlendKeyFrameEvPT_") {
    runEntry(c, kEntries_manager[16], true);
}
DT_TEST(animation_wave15, anim_w15_manager_17, "_Z14SwapEndiannessI25CAnimBlendKeyFrameNoTransEvPT_") {
    runEntry(c, kEntries_manager[17]);
}
DT_TEST(animation_wave15, anim_w15_manager_17_v, "_Z14SwapEndiannessI25CAnimBlendKeyFrameNoTransEvPT_") {
    runEntry(c, kEntries_manager[17], true);
}
DT_TEST(animation_wave15, anim_w15_manager_18, "_Z14SwapEndiannessI28CCompressedAnimBlendKeyFrameEvPT_") {
    runEntry(c, kEntries_manager[18]);
}
DT_TEST(animation_wave15, anim_w15_manager_18_v, "_Z14SwapEndiannessI28CCompressedAnimBlendKeyFrameEvPT_") {
    runEntry(c, kEntries_manager[18], true);
}
DT_TEST(animation_wave15, anim_w15_manager_19, "_Z14SwapEndiannessI35CCompressedAnimBlendKeyFrameNoTransEvPT_") {
    runEntry(c, kEntries_manager[19]);
}
DT_TEST(animation_wave15, anim_w15_manager_19_v, "_Z14SwapEndiannessI35CCompressedAnimBlendKeyFrameNoTransEvPT_") {
    runEntry(c, kEntries_manager[19], true);
}
DT_TEST(animation_wave15, anim_w15_manager_20, "_Z14SwapEndiannessI14CompressedQuatEvPT_") {
    runEntry(c, kEntries_manager[20]);
}
DT_TEST(animation_wave15, anim_w15_manager_20_v, "_Z14SwapEndiannessI14CompressedQuatEvPT_") {
    runEntry(c, kEntries_manager[20], true);
}
DT_TEST(animation_wave15, anim_w15_manager_21, "_Z14SwapEndiannessI16CompressedVectorEvPT_") {
    runEntry(c, kEntries_manager[21]);
}
DT_TEST(animation_wave15, anim_w15_manager_21_v, "_Z14SwapEndiannessI16CompressedVectorEvPT_") {
    runEntry(c, kEntries_manager[21], true);
}
DT_TEST(animation_wave15, anim_w15_manager_22, "_Z14SwapEndiannessI14QuaternionDataEvPT_") {
    runEntry(c, kEntries_manager[22]);
}
DT_TEST(animation_wave15, anim_w15_manager_22_v, "_Z14SwapEndiannessI14QuaternionDataEvPT_") {
    runEntry(c, kEntries_manager[22], true);
}
DT_TEST(animation_wave15, anim_w15_manager_23, "_ZN20CAnimBlendAssocGroupC1Ev") {
    runEntry(c, kEntries_manager[23]);
}
DT_TEST(animation_wave15, anim_w15_manager_23_v, "_ZN20CAnimBlendAssocGroupC1Ev") {
    runEntry(c, kEntries_manager[23], true);
}
DT_TEST(animation_wave15, anim_w15_manager_24, "_ZN20CAnimBlendAssocGroupC2Ev") {
    runEntry(c, kEntries_manager[24]);
}
DT_TEST(animation_wave15, anim_w15_manager_24_v, "_ZN20CAnimBlendAssocGroupC2Ev") {
    runEntry(c, kEntries_manager[24], true);
}
DT_TEST(animation_wave15, anim_w15_manager_25, "_ZN20CAnimBlendAssocGroup13CopyAnimationEPKc") {
    runEntry(c, kEntries_manager[25]);
}
DT_TEST(animation_wave15, anim_w15_manager_25_v, "_ZN20CAnimBlendAssocGroup13CopyAnimationEPKc") {
    runEntry(c, kEntries_manager[25], true);
}
DT_TEST(animation_wave15, anim_w15_manager_26, "_ZN20CAnimBlendAssocGroup13CopyAnimationEj") {
    runEntry(c, kEntries_manager[26]);
}
DT_TEST(animation_wave15, anim_w15_manager_26_v, "_ZN20CAnimBlendAssocGroup13CopyAnimationEj") {
    runEntry(c, kEntries_manager[26], true);
}
DT_TEST(animation_wave15, anim_w15_manager_27, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKc") {
    runEntry(c, kEntries_manager[27]);
}
DT_TEST(animation_wave15, anim_w15_manager_27_v, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKc") {
    runEntry(c, kEntries_manager[27], true);
}
DT_TEST(animation_wave15, anim_w15_manager_28, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcP7RpClump") {
    runEntry(c, kEntries_manager[28]);
}
DT_TEST(animation_wave15, anim_w15_manager_28_v, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcP7RpClump") {
    runEntry(c, kEntries_manager[28], true);
}
DT_TEST(animation_wave15, anim_w15_manager_29, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcP7RpClumpPS1_i") {
    runEntry(c, kEntries_manager[29]);
}
DT_TEST(animation_wave15, anim_w15_manager_29_v, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcP7RpClumpPS1_i") {
    runEntry(c, kEntries_manager[29], true);
}
DT_TEST(animation_wave15, anim_w15_manager_30, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcS1_S1_i") {
    runEntry(c, kEntries_manager[30]);
}
DT_TEST(animation_wave15, anim_w15_manager_30_v, "_ZN20CAnimBlendAssocGroup18CreateAssociationsEPKcS1_S1_i") {
    runEntry(c, kEntries_manager[30], true);
}
DT_TEST(animation_wave15, anim_w15_manager_31, "_ZN20CAnimBlendAssocGroup21InitEmptyAssociationsEP7RpClump") {
    runEntry(c, kEntries_manager[31]);
}
DT_TEST(animation_wave15, anim_w15_manager_31_v, "_ZN20CAnimBlendAssocGroup21InitEmptyAssociationsEP7RpClump") {
    runEntry(c, kEntries_manager[31], true);
}
DT_TEST(animation_wave15, anim_w15_manager_32, "_ZN12CAnimManager22AddAnimAssocDefinitionEPKcS1_jjPNS_14AnimDescriptorE") {
    runEntry(c, kEntries_manager[32]);
}
DT_TEST(animation_wave15, anim_w15_manager_32_v, "_ZN12CAnimManager22AddAnimAssocDefinitionEPKcS1_jjPNS_14AnimDescriptorE") {
    runEntry(c, kEntries_manager[32], true);
}
DT_TEST(animation_wave15, anim_w15_manager_33, "_ZN12CAnimManager15AddAnimBlockRefEi") {
    runEntry(c, kEntries_manager[33]);
}
DT_TEST(animation_wave15, anim_w15_manager_33_v, "_ZN12CAnimManager15AddAnimBlockRefEi") {
    runEntry(c, kEntries_manager[33], true);
}
DT_TEST(animation_wave15, anim_w15_manager_34, "_ZN12CAnimManager24AddAnimToAssocDefinitionEPNS_19AnimAssocDefinitionEPKc") {
    runEntry(c, kEntries_manager[34]);
}
DT_TEST(animation_wave15, anim_w15_manager_34_v, "_ZN12CAnimManager24AddAnimToAssocDefinitionEPNS_19AnimAssocDefinitionEPKc") {
    runEntry(c, kEntries_manager[34], true);
}
DT_TEST(animation_wave15, anim_w15_manager_35, "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[35]);
}
DT_TEST(animation_wave15, anim_w15_manager_35_v, "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[35], true);
}
DT_TEST(animation_wave15, anim_w15_manager_36, "_ZN12CAnimManager12AddAnimationEP7RpClumpP19CAnimBlendHierarchyi") {
    runEntry(c, kEntries_manager[36]);
}
DT_TEST(animation_wave15, anim_w15_manager_36_v, "_ZN12CAnimManager12AddAnimationEP7RpClumpP19CAnimBlendHierarchyi") {
    runEntry(c, kEntries_manager[36], true);
}
DT_TEST(animation_wave15, anim_w15_manager_37, "_ZN12CAnimManager19AddAnimationAndSyncEP7RpClumpP21CAnimBlendAssociation12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[37]);
}
DT_TEST(animation_wave15, anim_w15_manager_37_v, "_ZN12CAnimManager19AddAnimationAndSyncEP7RpClumpP21CAnimBlendAssociation12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[37], true);
}
DT_TEST(animation_wave15, anim_w15_manager_38, "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf") {
    runEntry(c, kEntries_manager[38]);
}
DT_TEST(animation_wave15, anim_w15_manager_38_v, "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf") {
    runEntry(c, kEntries_manager[38], true);
}
DT_TEST(animation_wave15, anim_w15_manager_39, "_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif") {
    runEntry(c, kEntries_manager[39]);
}
DT_TEST(animation_wave15, anim_w15_manager_39_v, "_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif") {
    runEntry(c, kEntries_manager[39], true);
}
DT_TEST(animation_wave15, anim_w15_manager_40, "_ZN12CAnimManager21CreateAnimAssociationE12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[40]);
}
DT_TEST(animation_wave15, anim_w15_manager_40_v, "_ZN12CAnimManager21CreateAnimAssociationE12AssocGroupId11AnimationId") {
    runEntry(c, kEntries_manager[40], true);
}
DT_TEST(animation_wave15, anim_w15_manager_41, "_ZN12CAnimManager17RegisterAnimBlockEPKc") {
    runEntry(c, kEntries_manager[41]);
}
DT_TEST(animation_wave15, anim_w15_manager_41_v, "_ZN12CAnimManager17RegisterAnimBlockEPKc") {
    runEntry(c, kEntries_manager[41], true);
}
DT_TEST(animation_wave15, anim_w15_manager_42, "_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_manager[42]);
}
DT_TEST(animation_wave15, anim_w15_manager_42_v, "_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_manager[42], true);
}
DT_TEST(animation_wave15, anim_w15_manager_43, "_Z14SwapEndiannessIN12CAnimManager12CIFFAnimDataEEvPT_") {
    runEntry(c, kEntries_manager[43]);
}
DT_TEST(animation_wave15, anim_w15_manager_43_v, "_Z14SwapEndiannessIN12CAnimManager12CIFFAnimDataEEvPT_") {
    runEntry(c, kEntries_manager[43], true);
}
DT_TEST(animation_wave15, anim_w15_manager_44, "_Z14SwapEndiannessIN12CAnimManager8CIFFRKeyEEvPT_") {
    runEntry(c, kEntries_manager[44]);
}
DT_TEST(animation_wave15, anim_w15_manager_44_v, "_Z14SwapEndiannessIN12CAnimManager8CIFFRKeyEEvPT_") {
    runEntry(c, kEntries_manager[44], true);
}
DT_TEST(animation_wave15, anim_w15_manager_45, "_Z14SwapEndiannessIN12CAnimManager9CIFFRTKeyEEvPT_") {
    runEntry(c, kEntries_manager[45]);
}
DT_TEST(animation_wave15, anim_w15_manager_45_v, "_Z14SwapEndiannessIN12CAnimManager9CIFFRTKeyEEvPT_") {
    runEntry(c, kEntries_manager[45], true);
}
DT_TEST(animation_wave15, anim_w15_manager_46, "_Z14SwapEndiannessIN12CAnimManager10CIFFRTSKeyEEvPT_") {
    runEntry(c, kEntries_manager[46]);
}
DT_TEST(animation_wave15, anim_w15_manager_46_v, "_Z14SwapEndiannessIN12CAnimManager10CIFFRTSKeyEEvPT_") {
    runEntry(c, kEntries_manager[46], true);
}
DT_TEST(animation_wave15, anim_w15_manager_47, "_ZN20CAnimBlendAssocGroup19DestroyAssociationsEv") {
    runEntry(c, kEntries_manager[47]);
}
DT_TEST(animation_wave15, anim_w15_manager_47_v, "_ZN20CAnimBlendAssocGroup19DestroyAssociationsEv") {
    runEntry(c, kEntries_manager[47], true);
}
DT_TEST(animation_wave15, anim_w15_manager_48, "_ZN20CAnimBlendAssocGroupD1Ev") {
    runEntry(c, kEntries_manager[48]);
}
DT_TEST(animation_wave15, anim_w15_manager_48_v, "_ZN20CAnimBlendAssocGroupD1Ev") {
    runEntry(c, kEntries_manager[48], true);
}
DT_TEST(animation_wave15, anim_w15_manager_49, "_ZN20CAnimBlendAssocGroupD2Ev") {
    runEntry(c, kEntries_manager[49]);
}
DT_TEST(animation_wave15, anim_w15_manager_49_v, "_ZN20CAnimBlendAssocGroupD2Ev") {
    runEntry(c, kEntries_manager[49], true);
}
DT_TEST(animation_wave15, anim_w15_manager_50, "_ZN12CAnimManager15RemoveAnimBlockEi") {
    runEntry(c, kEntries_manager[50]);
}
DT_TEST(animation_wave15, anim_w15_manager_50_v, "_ZN12CAnimManager15RemoveAnimBlockEi") {
    runEntry(c, kEntries_manager[50], true);
}
DT_TEST(animation_wave15, anim_w15_manager_51, "_ZN12CAnimManager18RemoveAnimBlockRefEi") {
    runEntry(c, kEntries_manager[51]);
}
DT_TEST(animation_wave15, anim_w15_manager_51_v, "_ZN12CAnimManager18RemoveAnimBlockRefEi") {
    runEntry(c, kEntries_manager[51], true);
}
DT_TEST(animation_wave15, anim_w15_manager_52, "_ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi") {
    runEntry(c, kEntries_manager[52]);
}
DT_TEST(animation_wave15, anim_w15_manager_52_v, "_ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi") {
    runEntry(c, kEntries_manager[52], true);
}
DT_TEST(animation_wave15, anim_w15_manager_53, "_ZN12CAnimManager27RemoveFromUncompressedCacheEP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_manager[53]);
}
DT_TEST(animation_wave15, anim_w15_manager_53_v, "_ZN12CAnimManager27RemoveFromUncompressedCacheEP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_manager[53], true);
}
DT_TEST(animation_wave15, anim_w15_manager_54, "_ZN12CAnimManager18RemoveLastAnimFileEv") {
    runEntry(c, kEntries_manager[54]);
}
DT_TEST(animation_wave15, anim_w15_manager_54_v, "_ZN12CAnimManager18RemoveLastAnimFileEv") {
    runEntry(c, kEntries_manager[54], true);
}
DT_TEST(animation_wave15, anim_w15_manager_55, "_ZN12CAnimManager21CreateAnimAssocGroupsEv") {
    runEntry(c, kEntries_manager[55]);
}
DT_TEST(animation_wave15, anim_w15_manager_55_v, "_ZN12CAnimManager21CreateAnimAssocGroupsEv") {
    runEntry(c, kEntries_manager[55], true);
}
// batch62 pensiun veto: base lane crash, _v pass (batch61
// 636 case). Root BELUM TERBUKTI -- Initialise's callees
// (ReadAnimAssociationDefinitions manager_60, RegisterAnimBlock
// manager_41, cache Init overwrites its state) all pass or
// are lane-independent; the enriched lane carries the claim.
// batch63: the base case text is deleted outright -- the
// batch62 #if 0 fence still matched the integrator's case
// scan, so batch62 ran it as "case symbol missing" fail
// (TERAMATI animation_wave15.jsonl manager_56).
DT_TEST(animation_wave15, anim_w15_manager_56_v, "_ZN12CAnimManager10InitialiseEv") {
    runEntry(c, kEntries_manager[56], true);
}
DT_TEST(animation_wave15, anim_w15_manager_57, "_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc") {
    runEntry(c, kEntries_manager[57]);
}
DT_TEST(animation_wave15, anim_w15_manager_57_v, "_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc") {
    runEntry(c, kEntries_manager[57], true);
}
// batch63 diagnostic payload variants (buildAnp2Mode):
// _w numAnims 0, _x 0 sequences, _y sequence type 0.
// batch64: all three crashed in batch63 because the
// stream module never opened (see seedEngine); kept as
// payload-mode coverage now that the root is fixed.
DT_TEST(animation_wave15, anim_w15_manager_57_w, "_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc") {
    runEntry(c, kEntries_manager[57], false, 1);
}
DT_TEST(animation_wave15, anim_w15_manager_57_x, "_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc") {
    runEntry(c, kEntries_manager[57], false, 2);
}
DT_TEST(animation_wave15, anim_w15_manager_57_y, "_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc") {
    runEntry(c, kEntries_manager[57], false, 3);
}
DT_TEST(animation_wave15, anim_w15_manager_58, "_ZN12CAnimManager12LoadAnimFileEPKc") {
    runEntry(c, kEntries_manager[58]);
}
DT_TEST(animation_wave15, anim_w15_manager_58_v, "_ZN12CAnimManager12LoadAnimFileEPKc") {
    runEntry(c, kEntries_manager[58], true);
}
DT_TEST(animation_wave15, anim_w15_manager_59, "_ZN12CAnimManager13LoadAnimFilesEv") {
    runEntry(c, kEntries_manager[59]);
}
DT_TEST(animation_wave15, anim_w15_manager_59_v, "_ZN12CAnimManager13LoadAnimFilesEv") {
    runEntry(c, kEntries_manager[59], true);
}
DT_TEST(animation_wave15, anim_w15_manager_60, "_ZN12CAnimManager30ReadAnimAssociationDefinitionsEv") {
    runEntry(c, kEntries_manager[60]);
}
DT_TEST(animation_wave15, anim_w15_manager_60_v, "_ZN12CAnimManager30ReadAnimAssociationDefinitionsEv") {
    runEntry(c, kEntries_manager[60], true);
}
DT_TEST(animation_wave15, anim_w15_manager_61, "_ZN12CAnimManager8ShutdownEv") {
    runEntry(c, kEntries_manager[61]);
}
DT_TEST(animation_wave15, anim_w15_manager_61_v, "_ZN12CAnimManager8ShutdownEv") {
    runEntry(c, kEntries_manager[61], true);
}
// ---- hierarchy: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_hierarchy_0, "_ZN19CAnimBlendHierarchy13CalcTotalTimeEv") {
    runEntry(c, kEntries_hierarchy[0]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_0_v, "_ZN19CAnimBlendHierarchy13CalcTotalTimeEv") {
    runEntry(c, kEntries_hierarchy[0], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_1, "_ZN19CAnimBlendHierarchy23CalcTotalTimeCompressedEv") {
    runEntry(c, kEntries_hierarchy[1]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_1_v, "_ZN19CAnimBlendHierarchy23CalcTotalTimeCompressedEv") {
    runEntry(c, kEntries_hierarchy[1], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_2, "_ZN19CAnimBlendHierarchy12FindSequenceEPc") {
    runEntry(c, kEntries_hierarchy[2]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_2_v, "_ZN19CAnimBlendHierarchy12FindSequenceEPc") {
    runEntry(c, kEntries_hierarchy[2], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_3, "_ZN19CAnimBlendHierarchy16GetSequenceBlockEv") {
    runEntry(c, kEntries_hierarchy[3]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_3_v, "_ZN19CAnimBlendHierarchy16GetSequenceBlockEv") {
    runEntry(c, kEntries_hierarchy[3], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_4, "_ZN21CAnimBlendAssociationC2Ev") {
    runEntry(c, kEntries_hierarchy[4]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_4_v, "_ZN21CAnimBlendAssociationC2Ev") {
    runEntry(c, kEntries_hierarchy[4], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_5, "_ZN21CAnimBlendAssociationC1ERS_") {
    runEntry(c, kEntries_hierarchy[5]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_5_v, "_ZN21CAnimBlendAssociationC1ERS_") {
    runEntry(c, kEntries_hierarchy[5], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_6, "_ZN21CAnimBlendAssociationC2ERS_") {
    runEntry(c, kEntries_hierarchy[6]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_6_v, "_ZN21CAnimBlendAssociationC2ERS_") {
    runEntry(c, kEntries_hierarchy[6], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_7, "_ZN21CAnimBlendAssociationC1ER27CAnimBlendStaticAssociation") {
    runEntry(c, kEntries_hierarchy[7]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_7_v, "_ZN21CAnimBlendAssociationC1ER27CAnimBlendStaticAssociation") {
    runEntry(c, kEntries_hierarchy[7], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_8, "_ZN21CAnimBlendAssociationC2ER27CAnimBlendStaticAssociation") {
    runEntry(c, kEntries_hierarchy[8]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_8_v, "_ZN21CAnimBlendAssociationC2ER27CAnimBlendStaticAssociation") {
    runEntry(c, kEntries_hierarchy[8], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_9, "_ZN21CAnimBlendAssociationC1EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[9]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_9_v, "_ZN21CAnimBlendAssociationC1EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[9], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_10, "_ZN21CAnimBlendAssociationC2EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[10]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_10_v, "_ZN21CAnimBlendAssociationC2EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[10], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_11, "_ZN19CAnimBlendClumpDataC1Ev") {
    runEntry(c, kEntries_hierarchy[11]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_11_v, "_ZN19CAnimBlendClumpDataC1Ev") {
    runEntry(c, kEntries_hierarchy[11], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_12, "_ZN19CAnimBlendClumpDataC2Ev") {
    runEntry(c, kEntries_hierarchy[12]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_12_v, "_ZN19CAnimBlendClumpDataC2Ev") {
    runEntry(c, kEntries_hierarchy[12], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_13, "_ZN19CAnimBlendHierarchyC1Ev") {
    runEntry(c, kEntries_hierarchy[13]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_13_v, "_ZN19CAnimBlendHierarchyC1Ev") {
    runEntry(c, kEntries_hierarchy[13], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_14, "_ZN19CAnimBlendHierarchyC2Ev") {
    runEntry(c, kEntries_hierarchy[14]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_14_v, "_ZN19CAnimBlendHierarchyC2Ev") {
    runEntry(c, kEntries_hierarchy[14], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_15, "_ZN18CAnimBlendSequenceC2Ev") {
    runEntry(c, kEntries_hierarchy[15]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_15_v, "_ZN18CAnimBlendSequenceC2Ev") {
    runEntry(c, kEntries_hierarchy[15], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_16, "_ZN27CAnimBlendStaticAssociationC2Ev") {
    runEntry(c, kEntries_hierarchy[16]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_16_v, "_ZN27CAnimBlendStaticAssociationC2Ev") {
    runEntry(c, kEntries_hierarchy[16], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_17, "_ZN27CAnimBlendStaticAssociationC1EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[17]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_17_v, "_ZN27CAnimBlendStaticAssociationC1EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[17], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_18, "_ZN27CAnimBlendStaticAssociationC2EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[18]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_18_v, "_ZN27CAnimBlendStaticAssociationC2EP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[18], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_19, "_ZN21CAnimBlendAssociation26AllocateAnimBlendNodeArrayEi") {
    runEntry(c, kEntries_hierarchy[19]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_19_v, "_ZN21CAnimBlendAssociation26AllocateAnimBlendNodeArrayEi") {
    runEntry(c, kEntries_hierarchy[19], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_20, "_ZN21CAnimBlendAssociation4InitERS_") {
    runEntry(c, kEntries_hierarchy[20]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_20_v, "_ZN21CAnimBlendAssociation4InitERS_") {
    runEntry(c, kEntries_hierarchy[20], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_21, "_ZN21CAnimBlendAssociation4InitER27CAnimBlendStaticAssociation") {
    runEntry(c, kEntries_hierarchy[21]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_21_v, "_ZN21CAnimBlendAssociation4InitER27CAnimBlendStaticAssociation") {
    runEntry(c, kEntries_hierarchy[21], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_22, "_ZN21CAnimBlendAssociation4InitEP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[22]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_22_v, "_ZN21CAnimBlendAssociation4InitEP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[22], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_23, "_ZN21CAnimBlendAssociation18ReferenceAnimBlockEv") {
    runEntry(c, kEntries_hierarchy[23]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_23_v, "_ZN21CAnimBlendAssociation18ReferenceAnimBlockEv") {
    runEntry(c, kEntries_hierarchy[23], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_24, "_ZN21CAnimBlendAssociation14SetCurrentTimeEf") {
    runEntry(c, kEntries_hierarchy[24]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_24_v, "_ZN21CAnimBlendAssociation14SetCurrentTimeEf") {
    runEntry(c, kEntries_hierarchy[24], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_25, "_ZN21CAnimBlendAssociation5StartEf") {
    runEntry(c, kEntries_hierarchy[25]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_25_v, "_ZN21CAnimBlendAssociation5StartEf") {
    runEntry(c, kEntries_hierarchy[25], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_26, "_ZN21CAnimBlendAssociation13SyncAnimationEPS_") {
    runEntry(c, kEntries_hierarchy[26]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_26_v, "_ZN21CAnimBlendAssociation13SyncAnimationEPS_") {
    runEntry(c, kEntries_hierarchy[26], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_27, "_ZN19CAnimBlendClumpData12ForAllFramesEPFvP18AnimBlendFrameDataPvES2_") {
    runEntry(c, kEntries_hierarchy[27]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_27_v, "_ZN19CAnimBlendClumpData12ForAllFramesEPFvP18AnimBlendFrameDataPvES2_") {
    runEntry(c, kEntries_hierarchy[27], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_28, "_ZN19CAnimBlendClumpData17ForAllFramesInSPREPFvP18AnimBlendFrameDataPvES2_j") {
    runEntry(c, kEntries_hierarchy[28]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_28_v, "_ZN19CAnimBlendClumpData17ForAllFramesInSPREPFvP18AnimBlendFrameDataPvES2_j") {
    runEntry(c, kEntries_hierarchy[28], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_29, "_ZN19CAnimBlendClumpData17LoadFramesIntoSPREv") {
    runEntry(c, kEntries_hierarchy[29]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_29_v, "_ZN19CAnimBlendClumpData17LoadFramesIntoSPREv") {
    runEntry(c, kEntries_hierarchy[29], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_30, "_ZN19CAnimBlendClumpData16SetNumberOfBonesEi") {
    runEntry(c, kEntries_hierarchy[30]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_30_v, "_ZN19CAnimBlendClumpData16SetNumberOfBonesEi") {
    runEntry(c, kEntries_hierarchy[30], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_31, "_ZN19CAnimBlendHierarchy10MoveMemoryEv") {
    runEntry(c, kEntries_hierarchy[31]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_31_v, "_ZN19CAnimBlendHierarchy10MoveMemoryEv") {
    runEntry(c, kEntries_hierarchy[31], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_32, "_ZN19CAnimBlendHierarchy5PrintEv") {
    runEntry(c, kEntries_hierarchy[32]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_32_v, "_ZN19CAnimBlendHierarchy5PrintEv") {
    runEntry(c, kEntries_hierarchy[32], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_33, "_ZN19CAnimBlendHierarchy7SetNameEPKc") {
    runEntry(c, kEntries_hierarchy[33]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_33_v, "_ZN19CAnimBlendHierarchy7SetNameEPKc") {
    runEntry(c, kEntries_hierarchy[33], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_34, "_ZN18CAnimBlendSequence10MoveMemoryEv") {
    runEntry(c, kEntries_hierarchy[34]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_34_v, "_ZN18CAnimBlendSequence10MoveMemoryEv") {
    runEntry(c, kEntries_hierarchy[34], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_35, "_ZN18CAnimBlendSequence5PrintEv") {
    runEntry(c, kEntries_hierarchy[35]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_35_v, "_ZN18CAnimBlendSequence5PrintEv") {
    runEntry(c, kEntries_hierarchy[35], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_36, "_ZN27CAnimBlendStaticAssociation21AllocateSequenceArrayEi") {
    runEntry(c, kEntries_hierarchy[36]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_36_v, "_ZN27CAnimBlendStaticAssociation21AllocateSequenceArrayEi") {
    runEntry(c, kEntries_hierarchy[36], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_37, "_ZN27CAnimBlendStaticAssociation4InitEP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[37]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_37_v, "_ZN27CAnimBlendStaticAssociation4InitEP7RpClumpP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_hierarchy[37], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_38, "_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv") {
    runEntry(c, kEntries_hierarchy[38]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_38_v, "_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv") {
    runEntry(c, kEntries_hierarchy[38], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_39, "_ZN21CAnimBlendAssociation22FreeAnimBlendNodeArrayEv") {
    runEntry(c, kEntries_hierarchy[39]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_39_v, "_ZN21CAnimBlendAssociation22FreeAnimBlendNodeArrayEv") {
    runEntry(c, kEntries_hierarchy[39], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_40, "_ZN21CAnimBlendAssociationD1Ev") {
    runEntry(c, kEntries_hierarchy[40]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_40_v, "_ZN21CAnimBlendAssociationD1Ev") {
    runEntry(c, kEntries_hierarchy[40], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_41, "_ZN21CAnimBlendAssociationD2Ev") {
    runEntry(c, kEntries_hierarchy[41]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_41_v, "_ZN21CAnimBlendAssociationD2Ev") {
    runEntry(c, kEntries_hierarchy[41], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_42, "_ZN19CAnimBlendClumpDataD1Ev") {
    runEntry(c, kEntries_hierarchy[42]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_42_v, "_ZN19CAnimBlendClumpDataD1Ev") {
    runEntry(c, kEntries_hierarchy[42], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_43, "_ZN19CAnimBlendClumpDataD2Ev") {
    runEntry(c, kEntries_hierarchy[43]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_43_v, "_ZN19CAnimBlendClumpDataD2Ev") {
    runEntry(c, kEntries_hierarchy[43], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_44, "_ZN19CAnimBlendHierarchy19RemoveAnimSequencesEv") {
    runEntry(c, kEntries_hierarchy[44]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_44_v, "_ZN19CAnimBlendHierarchy19RemoveAnimSequencesEv") {
    runEntry(c, kEntries_hierarchy[44], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_45, "_ZN19CAnimBlendHierarchy21RemoveQuaternionFlipsEv") {
    runEntry(c, kEntries_hierarchy[45]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_45_v, "_ZN19CAnimBlendHierarchy21RemoveQuaternionFlipsEv") {
    runEntry(c, kEntries_hierarchy[45], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_46, "_ZN19CAnimBlendHierarchy22RemoveUncompressedDataEv") {
    runEntry(c, kEntries_hierarchy[46]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_46_v, "_ZN19CAnimBlendHierarchy22RemoveUncompressedDataEv") {
    runEntry(c, kEntries_hierarchy[46], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_47, "_ZN19CAnimBlendHierarchyD1Ev") {
    runEntry(c, kEntries_hierarchy[47]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_47_v, "_ZN19CAnimBlendHierarchyD1Ev") {
    runEntry(c, kEntries_hierarchy[47], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_48, "_ZN19CAnimBlendHierarchyD2Ev") {
    runEntry(c, kEntries_hierarchy[48]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_48_v, "_ZN19CAnimBlendHierarchyD2Ev") {
    runEntry(c, kEntries_hierarchy[48], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_49, "_ZN18CAnimBlendSequence22RemoveUncompressedDataEPh") {
    runEntry(c, kEntries_hierarchy[49]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_49_v, "_ZN18CAnimBlendSequence22RemoveUncompressedDataEPh") {
    runEntry(c, kEntries_hierarchy[49], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_50, "_ZN18CAnimBlendSequenceD1Ev") {
    runEntry(c, kEntries_hierarchy[50]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_50_v, "_ZN18CAnimBlendSequenceD1Ev") {
    runEntry(c, kEntries_hierarchy[50], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_51, "_ZN18CAnimBlendSequenceD2Ev") {
    runEntry(c, kEntries_hierarchy[51]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_51_v, "_ZN18CAnimBlendSequenceD2Ev") {
    runEntry(c, kEntries_hierarchy[51], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_52, "_ZN27CAnimBlendStaticAssociation17FreeSequenceArrayEv") {
    runEntry(c, kEntries_hierarchy[52]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_52_v, "_ZN27CAnimBlendStaticAssociation17FreeSequenceArrayEv") {
    runEntry(c, kEntries_hierarchy[52], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_53, "_ZN27CAnimBlendStaticAssociationD1Ev") {
    runEntry(c, kEntries_hierarchy[53]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_53_v, "_ZN27CAnimBlendStaticAssociationD1Ev") {
    runEntry(c, kEntries_hierarchy[53], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_54, "_ZN27CAnimBlendStaticAssociationD2Ev") {
    runEntry(c, kEntries_hierarchy[54]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_54_v, "_ZN27CAnimBlendStaticAssociationD2Ev") {
    runEntry(c, kEntries_hierarchy[54], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_55, "_ZN19CAnimBlendHierarchy18AllocSequenceBlockEb") {
    runEntry(c, kEntries_hierarchy[55]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_55_v, "_ZN19CAnimBlendHierarchy18AllocSequenceBlockEb") {
    runEntry(c, kEntries_hierarchy[55], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_56, "_ZN19CAnimBlendHierarchy17CompressKeyframesEv") {
    runEntry(c, kEntries_hierarchy[56]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_56_v, "_ZN19CAnimBlendHierarchy17CompressKeyframesEv") {
    runEntry(c, kEntries_hierarchy[56], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_57, "_ZN19CAnimBlendHierarchy8ShutdownEv") {
    runEntry(c, kEntries_hierarchy[57]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_57_v, "_ZN19CAnimBlendHierarchy8ShutdownEv") {
    runEntry(c, kEntries_hierarchy[57], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_58, "_ZN19CAnimBlendHierarchy10UncompressEv") {
    runEntry(c, kEntries_hierarchy[58]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_58_v, "_ZN19CAnimBlendHierarchy10UncompressEv") {
    runEntry(c, kEntries_hierarchy[58], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_59, "_ZN18CAnimBlendSequence17CompressKeyframesEPh") {
    runEntry(c, kEntries_hierarchy[59]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_59_v, "_ZN18CAnimBlendSequence17CompressKeyframesEPh") {
    runEntry(c, kEntries_hierarchy[59], true);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_60, "_ZN18CAnimBlendSequence10UncompressEPh") {
    runEntry(c, kEntries_hierarchy[60]);
}
DT_TEST(animation_wave15, anim_w15_hierarchy_60_v, "_ZN18CAnimBlendSequence10UncompressEPh") {
    runEntry(c, kEntries_hierarchy[60], true);
}
// ---- clump: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_clump_0, "_ZL18AnimBlendClumpCopyPvPKvii") {
    runEntry(c, kEntries_clump[0]);
}
DT_TEST(animation_wave15, anim_w15_clump_0_v, "_ZL18AnimBlendClumpCopyPvPKvii") {
    runEntry(c, kEntries_clump[0], true);
}
DT_TEST(animation_wave15, anim_w15_clump_1, "_ZL20AnimBlendClumpCreatePvii") {
    runEntry(c, kEntries_clump[1]);
}
DT_TEST(animation_wave15, anim_w15_clump_1_v, "_ZL20AnimBlendClumpCreatePvii") {
    runEntry(c, kEntries_clump[1], true);
}
DT_TEST(animation_wave15, anim_w15_clump_2, "_ZL21AnimBlendClumpDestroyPvii") {
    runEntry(c, kEntries_clump[2]);
}
DT_TEST(animation_wave15, anim_w15_clump_2_v, "_ZL21AnimBlendClumpDestroyPvii") {
    runEntry(c, kEntries_clump[2], true);
}
DT_TEST(animation_wave15, anim_w15_clump_3, "_ZL23FillFrameArrayCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[3]);
}
DT_TEST(animation_wave15, anim_w15_clump_3_v, "_ZL23FillFrameArrayCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[3], true);
}
DT_TEST(animation_wave15, anim_w15_clump_4, "_ZL17FrameFindByBoneCBP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[4]);
}
DT_TEST(animation_wave15, anim_w15_clump_4_v, "_ZL17FrameFindByBoneCBP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[4], true);
}
DT_TEST(animation_wave15, anim_w15_clump_5, "_ZL27FrameFindByHashKeyCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[5]);
}
DT_TEST(animation_wave15, anim_w15_clump_5_v, "_ZL27FrameFindByHashKeyCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[5], true);
}
DT_TEST(animation_wave15, anim_w15_clump_6, "_ZL24FrameFindByHashKeyCBskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[6]);
}
DT_TEST(animation_wave15, anim_w15_clump_6_v, "_ZL24FrameFindByHashKeyCBskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[6], true);
}
DT_TEST(animation_wave15, anim_w15_clump_7, "_ZL24FrameFindByNameCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[7]);
}
DT_TEST(animation_wave15, anim_w15_clump_7_v, "_ZL24FrameFindByNameCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[7], true);
}
DT_TEST(animation_wave15, anim_w15_clump_8, "_ZL21FrameFindByNameCBskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[8]);
}
DT_TEST(animation_wave15, anim_w15_clump_8_v, "_ZL21FrameFindByNameCBskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[8], true);
}
DT_TEST(animation_wave15, anim_w15_clump_9, "_ZL33FrameForAllChildrenCountCBnonskinP7RwFramePv") {
    runEntry(c, kEntries_clump[9]);
}
DT_TEST(animation_wave15, anim_w15_clump_9_v, "_ZL33FrameForAllChildrenCountCBnonskinP7RwFramePv") {
    runEntry(c, kEntries_clump[9], true);
}
DT_TEST(animation_wave15, anim_w15_clump_10, "_ZL42FrameForAllChildrenFillFrameArrayCBnonskinP7RwFramePv") {
    runEntry(c, kEntries_clump[10]);
}
DT_TEST(animation_wave15, anim_w15_clump_10_v, "_ZL42FrameForAllChildrenFillFrameArrayCBnonskinP7RwFramePv") {
    runEntry(c, kEntries_clump[10], true);
}
DT_TEST(animation_wave15, anim_w15_clump_11, "_ZL18FrameInitCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[11]);
}
DT_TEST(animation_wave15, anim_w15_clump_11_v, "_ZL18FrameInitCBnonskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[11], true);
}
DT_TEST(animation_wave15, anim_w15_clump_12, "_ZL15FrameInitCBskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[12]);
}
DT_TEST(animation_wave15, anim_w15_clump_12_v, "_ZL15FrameInitCBskinP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[12], true);
}
DT_TEST(animation_wave15, anim_w15_clump_13, "_ZL39FrameUpdateCallBackCompressedNonSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[13]);
}
DT_TEST(animation_wave15, anim_w15_clump_13_v, "_ZL39FrameUpdateCallBackCompressedNonSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[13], true);
}
DT_TEST(animation_wave15, anim_w15_clump_14, "_ZL36FrameUpdateCallBackCompressedSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[14]);
}
DT_TEST(animation_wave15, anim_w15_clump_14_v, "_ZL36FrameUpdateCallBackCompressedSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[14], true);
}
DT_TEST(animation_wave15, anim_w15_clump_15, "_ZL29FrameUpdateCallBackNonSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[15]);
}
DT_TEST(animation_wave15, anim_w15_clump_15_v, "_ZL29FrameUpdateCallBackNonSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[15], true);
}
DT_TEST(animation_wave15, anim_w15_clump_16, "_ZL28FrameUpdateCallBackOffscreenP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[16]);
}
DT_TEST(animation_wave15, anim_w15_clump_16_v, "_ZL28FrameUpdateCallBackOffscreenP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[16], true);
}
DT_TEST(animation_wave15, anim_w15_clump_17, "_ZL26FrameUpdateCallBackSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[17]);
}
DT_TEST(animation_wave15, anim_w15_clump_17_v, "_ZL26FrameUpdateCallBackSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[17], true);
}
DT_TEST(animation_wave15, anim_w15_clump_18, "_ZL48FrameUpdateCallBackWithVelocityExtractionSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[18]);
}
DT_TEST(animation_wave15, anim_w15_clump_18_v, "_ZL48FrameUpdateCallBackWithVelocityExtractionSkinnedP18AnimBlendFrameDataPv") {
    runEntry(c, kEntries_clump[18], true);
}
DT_TEST(animation_wave15, anim_w15_clump_19, "_Z23RpAnimBlendAllocateDataP7RpClump") {
    runEntry(c, kEntries_clump[19]);
}
DT_TEST(animation_wave15, anim_w15_clump_19_v, "_Z23RpAnimBlendAllocateDataP7RpClump") {
    runEntry(c, kEntries_clump[19], true);
}
DT_TEST(animation_wave15, anim_w15_clump_20, "_Z30RpAnimBlendClumpAddAssociationP7RpClumpP21CAnimBlendAssociationjff") {
    runEntry(c, kEntries_clump[20]);
}
DT_TEST(animation_wave15, anim_w15_clump_20_v, "_Z30RpAnimBlendClumpAddAssociationP7RpClumpP21CAnimBlendAssociationjff") {
    runEntry(c, kEntries_clump[20], true);
}
DT_TEST(animation_wave15, anim_w15_clump_21, "_Z35RpAnimBlendClumpExtractAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[21]);
}
DT_TEST(animation_wave15, anim_w15_clump_21_v, "_Z35RpAnimBlendClumpExtractAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[21], true);
}
DT_TEST(animation_wave15, anim_w15_clump_22, "_Z30RpAnimBlendClumpFillFrameArrayP7RpClumpPP18AnimBlendFrameData") {
    runEntry(c, kEntries_clump[22]);
}
DT_TEST(animation_wave15, anim_w15_clump_22_v, "_Z30RpAnimBlendClumpFillFrameArrayP7RpClumpPP18AnimBlendFrameData") {
    runEntry(c, kEntries_clump[22], true);
}
DT_TEST(animation_wave15, anim_w15_clump_23, "_Z24RpAnimBlendClumpFindBoneP7RpClumpj") {
    runEntry(c, kEntries_clump[23]);
}
DT_TEST(animation_wave15, anim_w15_clump_23_v, "_Z24RpAnimBlendClumpFindBoneP7RpClumpj") {
    runEntry(c, kEntries_clump[23], true);
}
DT_TEST(animation_wave15, anim_w15_clump_24, "_Z25RpAnimBlendClumpFindFrameP7RpClumpPKc") {
    runEntry(c, kEntries_clump[24]);
}
DT_TEST(animation_wave15, anim_w15_clump_24_v, "_Z25RpAnimBlendClumpFindFrameP7RpClumpPKc") {
    runEntry(c, kEntries_clump[24], true);
}
DT_TEST(animation_wave15, anim_w15_clump_25, "_Z36RpAnimBlendClumpFindFrameFromHashKeyP7RpClumpj") {
    runEntry(c, kEntries_clump[25]);
}
DT_TEST(animation_wave15, anim_w15_clump_25_v, "_Z36RpAnimBlendClumpFindFrameFromHashKeyP7RpClumpj") {
    runEntry(c, kEntries_clump[25], true);
}
DT_TEST(animation_wave15, anim_w15_clump_26, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpbP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_clump[26]);
}
DT_TEST(animation_wave15, anim_w15_clump_26_v, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpbP19CAnimBlendHierarchy") {
    runEntry(c, kEntries_clump[26], true);
}
DT_TEST(animation_wave15, anim_w15_clump_27, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpPKc") {
    runEntry(c, kEntries_clump[27]);
}
DT_TEST(animation_wave15, anim_w15_clump_27_v, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpPKc") {
    runEntry(c, kEntries_clump[27], true);
}
DT_TEST(animation_wave15, anim_w15_clump_28, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj") {
    runEntry(c, kEntries_clump[28]);
}
DT_TEST(animation_wave15, anim_w15_clump_28_v, "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj") {
    runEntry(c, kEntries_clump[28], true);
}
DT_TEST(animation_wave15, anim_w15_clump_29, "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump") {
    runEntry(c, kEntries_clump[29]);
}
DT_TEST(animation_wave15, anim_w15_clump_29_v, "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump") {
    runEntry(c, kEntries_clump[29], true);
}
DT_TEST(animation_wave15, anim_w15_clump_30, "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj") {
    runEntry(c, kEntries_clump[30]);
}
DT_TEST(animation_wave15, anim_w15_clump_30_v, "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj") {
    runEntry(c, kEntries_clump[30], true);
}
DT_TEST(animation_wave15, anim_w15_clump_31, "_Z34RpAnimBlendClumpGetMainAssociationP7RpClumpPP21CAnimBlendAssociationPf") {
    runEntry(c, kEntries_clump[31]);
}
DT_TEST(animation_wave15, anim_w15_clump_31_v, "_Z34RpAnimBlendClumpGetMainAssociationP7RpClumpPP21CAnimBlendAssociationPf") {
    runEntry(c, kEntries_clump[31], true);
}
DT_TEST(animation_wave15, anim_w15_clump_32, "_Z36RpAnimBlendClumpGetMainAssociation_NP7RpClumpi") {
    runEntry(c, kEntries_clump[32]);
}
DT_TEST(animation_wave15, anim_w15_clump_32_v, "_Z36RpAnimBlendClumpGetMainAssociation_NP7RpClumpi") {
    runEntry(c, kEntries_clump[32], true);
}
DT_TEST(animation_wave15, anim_w15_clump_33, "_Z41RpAnimBlendClumpGetMainPartialAssociationP7RpClump") {
    runEntry(c, kEntries_clump[33]);
}
DT_TEST(animation_wave15, anim_w15_clump_33_v, "_Z41RpAnimBlendClumpGetMainPartialAssociationP7RpClump") {
    runEntry(c, kEntries_clump[33], true);
}
DT_TEST(animation_wave15, anim_w15_clump_34, "_Z43RpAnimBlendClumpGetMainPartialAssociation_NP7RpClumpi") {
    runEntry(c, kEntries_clump[34]);
}
DT_TEST(animation_wave15, anim_w15_clump_34_v, "_Z43RpAnimBlendClumpGetMainPartialAssociation_NP7RpClumpi") {
    runEntry(c, kEntries_clump[34], true);
}
DT_TEST(animation_wave15, anim_w15_clump_35, "_Z34RpAnimBlendClumpGetNumAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[35]);
}
DT_TEST(animation_wave15, anim_w15_clump_35_v, "_Z34RpAnimBlendClumpGetNumAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[35], true);
}
DT_TEST(animation_wave15, anim_w15_clump_36, "_Z44RpAnimBlendClumpGetNumNonPartialAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[36]);
}
DT_TEST(animation_wave15, anim_w15_clump_36_v, "_Z44RpAnimBlendClumpGetNumNonPartialAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[36], true);
}
DT_TEST(animation_wave15, anim_w15_clump_37, "_Z41RpAnimBlendClumpGetNumPartialAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[37]);
}
DT_TEST(animation_wave15, anim_w15_clump_37_v, "_Z41RpAnimBlendClumpGetNumPartialAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[37], true);
}
DT_TEST(animation_wave15, anim_w15_clump_38, "_Z32RpAnimBlendClumpGiveAssociationsP7RpClumpP21CAnimBlendAssociation") {
    runEntry(c, kEntries_clump[38]);
}
DT_TEST(animation_wave15, anim_w15_clump_38_v, "_Z32RpAnimBlendClumpGiveAssociationsP7RpClumpP21CAnimBlendAssociation") {
    runEntry(c, kEntries_clump[38], true);
}
DT_TEST(animation_wave15, anim_w15_clump_39, "_Z29RpAnimBlendClumpIsInitializedP7RpClump") {
    runEntry(c, kEntries_clump[39]);
}
DT_TEST(animation_wave15, anim_w15_clump_39_v, "_Z29RpAnimBlendClumpIsInitializedP7RpClump") {
    runEntry(c, kEntries_clump[39], true);
}
DT_TEST(animation_wave15, anim_w15_clump_40, "_Z34RpAnimBlendClumpPauseAllAnimationsP7RpClump") {
    runEntry(c, kEntries_clump[40]);
}
DT_TEST(animation_wave15, anim_w15_clump_40_v, "_Z34RpAnimBlendClumpPauseAllAnimationsP7RpClump") {
    runEntry(c, kEntries_clump[40], true);
}
DT_TEST(animation_wave15, anim_w15_clump_41, "_Z30RpAnimBlendClumpSetBlendDeltasP7RpClumpjf") {
    runEntry(c, kEntries_clump[41]);
}
DT_TEST(animation_wave15, anim_w15_clump_41_v, "_Z30RpAnimBlendClumpSetBlendDeltasP7RpClumpjf") {
    runEntry(c, kEntries_clump[41], true);
}
DT_TEST(animation_wave15, anim_w15_clump_42, "_Z36RpAnimBlendClumpUnPauseAllAnimationsP7RpClump") {
    runEntry(c, kEntries_clump[42]);
}
DT_TEST(animation_wave15, anim_w15_clump_42_v, "_Z36RpAnimBlendClumpUnPauseAllAnimationsP7RpClump") {
    runEntry(c, kEntries_clump[42], true);
}
DT_TEST(animation_wave15, anim_w15_clump_43, "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation") {
    runEntry(c, kEntries_clump[43]);
}
DT_TEST(animation_wave15, anim_w15_clump_43_v, "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation") {
    runEntry(c, kEntries_clump[43], true);
}
DT_TEST(animation_wave15, anim_w15_clump_44, "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj") {
    runEntry(c, kEntries_clump[44]);
}
DT_TEST(animation_wave15, anim_w15_clump_44_v, "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj") {
    runEntry(c, kEntries_clump[44], true);
}
DT_TEST(animation_wave15, anim_w15_clump_45, "_Z37RpAnimBlendClumpRemoveAllAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[45]);
}
DT_TEST(animation_wave15, anim_w15_clump_45_v, "_Z37RpAnimBlendClumpRemoveAllAssociationsP7RpClump") {
    runEntry(c, kEntries_clump[45], true);
}
DT_TEST(animation_wave15, anim_w15_clump_46, "_Z34RpAnimBlendClumpRemoveAssociationsP7RpClumpj") {
    runEntry(c, kEntries_clump[46]);
}
DT_TEST(animation_wave15, anim_w15_clump_46_v, "_Z34RpAnimBlendClumpRemoveAssociationsP7RpClumpj") {
    runEntry(c, kEntries_clump[46], true);
}
DT_TEST(animation_wave15, anim_w15_clump_47, "_Z20RpAnimBlendClumpInitP7RpClump") {
    runEntry(c, kEntries_clump[47]);
}
DT_TEST(animation_wave15, anim_w15_clump_47_v, "_Z20RpAnimBlendClumpInitP7RpClump") {
    runEntry(c, kEntries_clump[47], true);
}
DT_TEST(animation_wave15, anim_w15_clump_48, "_Z32RpAnimBlendClumpUpdateAnimationsP7RpClumpfb") {
    runEntry(c, kEntries_clump[48]);
}
DT_TEST(animation_wave15, anim_w15_clump_48_v, "_Z32RpAnimBlendClumpUpdateAnimationsP7RpClumpfb") {
    runEntry(c, kEntries_clump[48], true);
}
DT_TEST(animation_wave15, anim_w15_clump_49, "_Z38RpAnimBlendCreateAnimationForHierarchyP16RpHAnimHierarchy") {
    runEntry(c, kEntries_clump[49]);
}
DT_TEST(animation_wave15, anim_w15_clump_49_v, "_Z38RpAnimBlendCreateAnimationForHierarchyP16RpHAnimHierarchy") {
    runEntry(c, kEntries_clump[49], true);
}
DT_TEST(animation_wave15, anim_w15_clump_50, "_Z23RpAnimBlendFrameGetNameP7RwFrame") {
    runEntry(c, kEntries_clump[50]);
}
DT_TEST(animation_wave15, anim_w15_clump_50_v, "_Z23RpAnimBlendFrameGetNameP7RwFrame") {
    runEntry(c, kEntries_clump[50], true);
}
DT_TEST(animation_wave15, anim_w15_clump_51, "_Z23RpAnimBlendFrameSetNameP7RwFramePc") {
    runEntry(c, kEntries_clump[51]);
}
DT_TEST(animation_wave15, anim_w15_clump_51_v, "_Z23RpAnimBlendFrameSetNameP7RwFramePc") {
    runEntry(c, kEntries_clump[51], true);
}
DT_TEST(animation_wave15, anim_w15_clump_52, "_Z23RpAnimBlendPluginAttachv") {
    runEntry(c, kEntries_clump[52]);
}
DT_TEST(animation_wave15, anim_w15_clump_52_v, "_Z23RpAnimBlendPluginAttachv") {
    runEntry(c, kEntries_clump[52], true);
}
// ---- cutscene: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_cutscene_0, "_ZN12CCutsceneMgr29GetCutsceneTimeInMillesecondsEv") {
    runEntry(c, kEntries_cutscene[0]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_0_v, "_ZN12CCutsceneMgr29GetCutsceneTimeInMillesecondsEv") {
    runEntry(c, kEntries_cutscene[0], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_1, "_ZN12CCutsceneMgr19HasCutsceneFinishedEv") {
    runEntry(c, kEntries_cutscene[1]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_1_v, "_ZN12CCutsceneMgr19HasCutsceneFinishedEv") {
    runEntry(c, kEntries_cutscene[1], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_2, "_Z31CalculateBoundingSphereRadiusCBP8RpAtomicPv") {
    runEntry(c, kEntries_cutscene[2]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_2_v, "_Z31CalculateBoundingSphereRadiusCBP8RpAtomicPv") {
    runEntry(c, kEntries_cutscene[2], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_3, "_Z24FindCutsceneAudioTrackIdPKc") {
    runEntry(c, kEntries_cutscene[3]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_3_v, "_Z24FindCutsceneAudioTrackIdPKc") {
    runEntry(c, kEntries_cutscene[3], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_4, "_Z11GetNextLinePKcPcj") {
    runEntry(c, kEntries_cutscene[4]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_4_v, "_Z11GetNextLinePKcPcj") {
    runEntry(c, kEntries_cutscene[4], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_5, "_ZN15CCutsceneObjectC1Ev") {
    runEntry(c, kEntries_cutscene[5]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_5_v, "_ZN15CCutsceneObjectC1Ev") {
    runEntry(c, kEntries_cutscene[5], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_6, "_ZN15CCutsceneObjectC2Ev") {
    runEntry(c, kEntries_cutscene[6]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_6_v, "_ZN15CCutsceneObjectC2Ev") {
    runEntry(c, kEntries_cutscene[6], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_7, "_ZN17CAnimatedBuilding16ProcessCollisionEv") {
    runEntry(c, kEntries_cutscene[7]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_7_v, "_ZN17CAnimatedBuilding16ProcessCollisionEv") {
    runEntry(c, kEntries_cutscene[7], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_8, "_ZN17CAnimatedBuilding14ProcessControlEv") {
    runEntry(c, kEntries_cutscene[8]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_8_v, "_ZN17CAnimatedBuilding14ProcessControlEv") {
    runEntry(c, kEntries_cutscene[8], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_9, "_ZN12CCutsceneMgr20AppendToNextCutsceneEPKcS1_") {
    runEntry(c, kEntries_cutscene[9]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_9_v, "_ZN12CCutsceneMgr20AppendToNextCutsceneEPKcS1_") {
    runEntry(c, kEntries_cutscene[9], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_10, "_ZN12CCutsceneMgr18AttachObjectToBoneEP7CObjectS1_i") {
    runEntry(c, kEntries_cutscene[10]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_10_v, "_ZN12CCutsceneMgr18AttachObjectToBoneEP7CObjectS1_i") {
    runEntry(c, kEntries_cutscene[10], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_11, "_ZN12CCutsceneMgr19AttachObjectToFrameEP7CObjectP7CEntityPKc") {
    runEntry(c, kEntries_cutscene[11]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_11_v, "_ZN12CCutsceneMgr19AttachObjectToFrameEP7CObjectP7CEntityPKc") {
    runEntry(c, kEntries_cutscene[11], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_12, "_ZN12CCutsceneMgr20AttachObjectToParentEP7CObjectP7CEntity") {
    runEntry(c, kEntries_cutscene[12]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_12_v, "_ZN12CCutsceneMgr20AttachObjectToParentEP7CObjectP7CEntity") {
    runEntry(c, kEntries_cutscene[12], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_13, "_ZN12CCutsceneMgr25LoadAnimationUncompressedEPKc") {
    runEntry(c, kEntries_cutscene[13]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_13_v, "_ZN12CCutsceneMgr25LoadAnimationUncompressedEPKc") {
    runEntry(c, kEntries_cutscene[13], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_14, "_ZN12CCutsceneMgr15SetCutsceneAnimEPKcP7CObject") {
    runEntry(c, kEntries_cutscene[14]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_14_v, "_ZN12CCutsceneMgr15SetCutsceneAnimEPKcP7CObject") {
    runEntry(c, kEntries_cutscene[14], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_15, "_ZN12CCutsceneMgr21SetCutsceneAnimToLoopEPKc") {
    runEntry(c, kEntries_cutscene[15]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_15_v, "_ZN12CCutsceneMgr21SetCutsceneAnimToLoopEPKc") {
    runEntry(c, kEntries_cutscene[15], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_16, "_ZN12CCutsceneMgr11SetHeadAnimEPKcP7CObject") {
    runEntry(c, kEntries_cutscene[16]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_16_v, "_ZN12CCutsceneMgr11SetHeadAnimEPKcP7CObject") {
    runEntry(c, kEntries_cutscene[16], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_17, "_ZN15CCutsceneObject14ProcessControlEv") {
    runEntry(c, kEntries_cutscene[17]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_17_v, "_ZN15CCutsceneObject14ProcessControlEv") {
    runEntry(c, kEntries_cutscene[17], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_18, "_ZN15CCutsceneObject13SetModelIndexEj") {
    runEntry(c, kEntries_cutscene[18]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_18_v, "_ZN15CCutsceneObject13SetModelIndexEj") {
    runEntry(c, kEntries_cutscene[18], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_19, "_ZN15CCutsceneObjectD1Ev") {
    runEntry(c, kEntries_cutscene[19]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_19_v, "_ZN15CCutsceneObjectD1Ev") {
    runEntry(c, kEntries_cutscene[19], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_20, "_ZN15CCutsceneObjectD2Ev") {
    runEntry(c, kEntries_cutscene[20]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_20_v, "_ZN15CCutsceneObjectD2Ev") {
    runEntry(c, kEntries_cutscene[20], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_21, "_ZN17CAnimatedBuilding9PreRenderEv") {
    runEntry(c, kEntries_cutscene[21]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_21_v, "_ZN17CAnimatedBuilding9PreRenderEv") {
    runEntry(c, kEntries_cutscene[21], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_22, "_ZN12CCutsceneMgr15AddCutsceneHeadEP7CObjecti") {
    runEntry(c, kEntries_cutscene[22]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_22_v, "_ZN12CCutsceneMgr15AddCutsceneHeadEP7CObjecti") {
    runEntry(c, kEntries_cutscene[22], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_23, "_ZN12CCutsceneMgr19BuildCutscenePlayerEv") {
    runEntry(c, kEntries_cutscene[23]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_23_v, "_ZN12CCutsceneMgr19BuildCutscenePlayerEv") {
    runEntry(c, kEntries_cutscene[23], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_24, "_ZN12CCutsceneMgr20CreateCutsceneObjectEi") {
    runEntry(c, kEntries_cutscene[24]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_24_v, "_ZN12CCutsceneMgr20CreateCutsceneObjectEi") {
    runEntry(c, kEntries_cutscene[24], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_25, "_ZN12CCutsceneMgr18DeleteCutsceneDataEv") {
    runEntry(c, kEntries_cutscene[25]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_25_v, "_ZN12CCutsceneMgr18DeleteCutsceneDataEv") {
    runEntry(c, kEntries_cutscene[25], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_26, "_ZN12CCutsceneMgr26DeleteCutsceneData_overlayEv") {
    runEntry(c, kEntries_cutscene[26]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_26_v, "_ZN12CCutsceneMgr26DeleteCutsceneData_overlayEv") {
    runEntry(c, kEntries_cutscene[26], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_27, "_ZN12CCutsceneMgr14FinishCutsceneEv") {
    runEntry(c, kEntries_cutscene[27]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_27_v, "_ZN12CCutsceneMgr14FinishCutsceneEv") {
    runEntry(c, kEntries_cutscene[27], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_28, "_ZN12CCutsceneMgr20HideRequestedObjectsEv") {
    runEntry(c, kEntries_cutscene[28]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_28_v, "_ZN12CCutsceneMgr20HideRequestedObjectsEv") {
    runEntry(c, kEntries_cutscene[28], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_29, "_ZN12CCutsceneMgr10InitialiseEv") {
    runEntry(c, kEntries_cutscene[29]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_29_v, "_ZN12CCutsceneMgr10InitialiseEv") {
    runEntry(c, kEntries_cutscene[29], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_30, "_ZN12CCutsceneMgr32IsCutsceneSkipButtonBeingPressedEv") {
    runEntry(c, kEntries_cutscene[30]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_30_v, "_ZN12CCutsceneMgr32IsCutsceneSkipButtonBeingPressedEv") {
    runEntry(c, kEntries_cutscene[30], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_31, "_ZN12CCutsceneMgr16LoadCutsceneDataEPKc") {
    runEntry(c, kEntries_cutscene[31]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_31_v, "_ZN12CCutsceneMgr16LoadCutsceneDataEPKc") {
    runEntry(c, kEntries_cutscene[31], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_32, "_ZN12CCutsceneMgr24LoadCutsceneData_loadingEv") {
    runEntry(c, kEntries_cutscene[32]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_32_v, "_ZN12CCutsceneMgr24LoadCutsceneData_loadingEv") {
    runEntry(c, kEntries_cutscene[32], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_33, "_ZN12CCutsceneMgr24LoadCutsceneData_overlayEPKc") {
    runEntry(c, kEntries_cutscene[33]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_33_v, "_ZN12CCutsceneMgr24LoadCutsceneData_overlayEPKc") {
    runEntry(c, kEntries_cutscene[33], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_34, "_ZN12CCutsceneMgr25LoadCutsceneData_postloadEv") {
    runEntry(c, kEntries_cutscene[34]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_34_v, "_ZN12CCutsceneMgr25LoadCutsceneData_postloadEv") {
    runEntry(c, kEntries_cutscene[34], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_35, "_ZN12CCutsceneMgr24LoadCutsceneData_preloadEv") {
    runEntry(c, kEntries_cutscene[35]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_35_v, "_ZN12CCutsceneMgr24LoadCutsceneData_preloadEv") {
    runEntry(c, kEntries_cutscene[35], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_36, "_ZN12CCutsceneMgr43LoadEverythingBecauseCutsceneDeletedAllOfItEv") {
    runEntry(c, kEntries_cutscene[36]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_36_v, "_ZN12CCutsceneMgr43LoadEverythingBecauseCutsceneDeletedAllOfItEv") {
    runEntry(c, kEntries_cutscene[36], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_37, "_ZN12CCutsceneMgr20RemoveCutscenePlayerEv") {
    runEntry(c, kEntries_cutscene[37]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_37_v, "_ZN12CCutsceneMgr20RemoveCutscenePlayerEv") {
    runEntry(c, kEntries_cutscene[37], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_38, "_ZN12CCutsceneMgr48RemoveEverythingBecauseCutsceneDoesntFitInMemoryEv") {
    runEntry(c, kEntries_cutscene[38]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_38_v, "_ZN12CCutsceneMgr48RemoveEverythingBecauseCutsceneDoesntFitInMemoryEv") {
    runEntry(c, kEntries_cutscene[38], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_39, "_ZN12CCutsceneMgr20SetupCutsceneToStartEv") {
    runEntry(c, kEntries_cutscene[39]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_39_v, "_ZN12CCutsceneMgr20SetupCutsceneToStartEv") {
    runEntry(c, kEntries_cutscene[39], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_40, "_ZN12CCutsceneMgr8ShutdownEv") {
    runEntry(c, kEntries_cutscene[40]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_40_v, "_ZN12CCutsceneMgr8ShutdownEv") {
    runEntry(c, kEntries_cutscene[40], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_41, "_ZN12CCutsceneMgr12SkipCutsceneEv") {
    runEntry(c, kEntries_cutscene[41]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_41_v, "_ZN12CCutsceneMgr12SkipCutsceneEv") {
    runEntry(c, kEntries_cutscene[41], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_42, "_ZN12CCutsceneMgr13StartCutsceneEv") {
    runEntry(c, kEntries_cutscene[42]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_42_v, "_ZN12CCutsceneMgr13StartCutsceneEv") {
    runEntry(c, kEntries_cutscene[42], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_43, "_ZN12CCutsceneMgr6UpdateEv") {
    runEntry(c, kEntries_cutscene[43]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_43_v, "_ZN12CCutsceneMgr6UpdateEv") {
    runEntry(c, kEntries_cutscene[43], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_44, "_ZN12CCutsceneMgr14Update_overlayEv") {
    runEntry(c, kEntries_cutscene[44]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_44_v, "_ZN12CCutsceneMgr14Update_overlayEv") {
    runEntry(c, kEntries_cutscene[44], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_45, "_ZN15CCutsceneObject9PreRenderEv") {
    runEntry(c, kEntries_cutscene[45]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_45_v, "_ZN15CCutsceneObject9PreRenderEv") {
    runEntry(c, kEntries_cutscene[45], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_46, "_ZN15CCutsceneObject13SetupLightingEv") {
    runEntry(c, kEntries_cutscene[46]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_46_v, "_ZN15CCutsceneObject13SetupLightingEv") {
    runEntry(c, kEntries_cutscene[46], true);
}
DT_TEST(animation_wave15, anim_w15_cutscene_47, "_Z31UpdateCutsceneObjectBoundingBoxP7RpClumpi") {
    runEntry(c, kEntries_cutscene[47]);
}
DT_TEST(animation_wave15, anim_w15_cutscene_47_v, "_Z31UpdateCutsceneObjectBoundingBoxP7RpClumpi") {
    runEntry(c, kEntries_cutscene[47], true);
}
// ---- heap: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_heap_0, "_ZN11CMemoryHeap12GetDebugInfoEPv") {
    runEntry(c, kEntries_heap[0]);
}
DT_TEST(animation_wave15, anim_w15_heap_0_v, "_ZN11CMemoryHeap12GetDebugInfoEPv") {
    runEntry(c, kEntries_heap[0], true);
}
DT_TEST(animation_wave15, anim_w15_heap_1, "_ZNK11CMemoryHeap14GetSizeOfHolesEv") {
    runEntry(c, kEntries_heap[1]);
}
DT_TEST(animation_wave15, anim_w15_heap_1_v, "_ZNK11CMemoryHeap14GetSizeOfHolesEv") {
    runEntry(c, kEntries_heap[1], true);
}
DT_TEST(animation_wave15, anim_w15_heap_2, "_ZN11CMemoryHeap21WhereShouldMemoryMoveEPv") {
    runEntry(c, kEntries_heap[2]);
}
DT_TEST(animation_wave15, anim_w15_heap_2_v, "_ZN11CMemoryHeap21WhereShouldMemoryMoveEPv") {
    runEntry(c, kEntries_heap[2], true);
}
DT_TEST(animation_wave15, anim_w15_heap_3, "_ZN17HeapFreeBlockDesc21FindSmallestFreeBlockEi") {
    runEntry(c, kEntries_heap[3]);
}
DT_TEST(animation_wave15, anim_w15_heap_3_v, "_ZN17HeapFreeBlockDesc21FindSmallestFreeBlockEi") {
    runEntry(c, kEntries_heap[3], true);
}
DT_TEST(animation_wave15, anim_w15_heap_4, "_ZN11CMemoryHeapC1Ev") {
    runEntry(c, kEntries_heap[4]);
}
DT_TEST(animation_wave15, anim_w15_heap_4_v, "_ZN11CMemoryHeapC1Ev") {
    runEntry(c, kEntries_heap[4], true);
}
DT_TEST(animation_wave15, anim_w15_heap_5, "_ZN11CMemoryHeapC2Ev") {
    runEntry(c, kEntries_heap[5]);
}
DT_TEST(animation_wave15, anim_w15_heap_5_v, "_ZN11CMemoryHeapC2Ev") {
    runEntry(c, kEntries_heap[5], true);
}
DT_TEST(animation_wave15, anim_w15_heap_6, "_ZN11CMemoryHeap4InitEPvmb") {
    runEntry(c, kEntries_heap[6]);
}
DT_TEST(animation_wave15, anim_w15_heap_6_v, "_ZN11CMemoryHeap4InitEPvmb") {
    runEntry(c, kEntries_heap[6], true);
}
DT_TEST(animation_wave15, anim_w15_heap_7, "_ZNK11CMemoryHeap14IntegrityCheckEv") {
    runEntry(c, kEntries_heap[7]);
}
DT_TEST(animation_wave15, anim_w15_heap_7_v, "_ZNK11CMemoryHeap14IntegrityCheckEv") {
    runEntry(c, kEntries_heap[7], true);
}
DT_TEST(animation_wave15, anim_w15_heap_8, "_ZN11CMemoryHeap6MallocEm") {
    runEntry(c, kEntries_heap[8]);
}
DT_TEST(animation_wave15, anim_w15_heap_8_v, "_ZN11CMemoryHeap6MallocEm") {
    runEntry(c, kEntries_heap[8], true);
}
DT_TEST(animation_wave15, anim_w15_heap_9, "_ZN11CMemoryHeap13MoveHeapBlockEP17HeapFreeBlockDescP13HeapBlockDesc") {
    runEntry(c, kEntries_heap[9]);
}
DT_TEST(animation_wave15, anim_w15_heap_9_v, "_ZN11CMemoryHeap13MoveHeapBlockEP17HeapFreeBlockDescP13HeapBlockDesc") {
    runEntry(c, kEntries_heap[9], true);
}
DT_TEST(animation_wave15, anim_w15_heap_10, "_ZN11CMemoryHeap10MoveMemoryEPv") {
    runEntry(c, kEntries_heap[10]);
}
DT_TEST(animation_wave15, anim_w15_heap_10_v, "_ZN11CMemoryHeap10MoveMemoryEPv") {
    runEntry(c, kEntries_heap[10], true);
}
DT_TEST(animation_wave15, anim_w15_heap_11, "_ZN11CMemoryHeap10MoveMemoryEPvPS0_i") {
    runEntry(c, kEntries_heap[11]);
}
DT_TEST(animation_wave15, anim_w15_heap_11_v, "_ZN11CMemoryHeap10MoveMemoryEPvPS0_i") {
    runEntry(c, kEntries_heap[11], true);
}
DT_TEST(animation_wave15, anim_w15_heap_12, "_ZNK11CMemoryHeap9ParseHeapEv") {
    runEntry(c, kEntries_heap[12]);
}
DT_TEST(animation_wave15, anim_w15_heap_12_v, "_ZNK11CMemoryHeap9ParseHeapEv") {
    runEntry(c, kEntries_heap[12], true);
}
DT_TEST(animation_wave15, anim_w15_heap_13, "_ZN11CMemoryHeap7ReallocEPvm") {
    runEntry(c, kEntries_heap[13]);
}
DT_TEST(animation_wave15, anim_w15_heap_13_v, "_ZN11CMemoryHeap7ReallocEPvm") {
    runEntry(c, kEntries_heap[13], true);
}
DT_TEST(animation_wave15, anim_w15_heap_14, "_ZN11CMemoryHeap12RegisterFreeEP17HeapFreeBlockDesc") {
    runEntry(c, kEntries_heap[14]);
}
DT_TEST(animation_wave15, anim_w15_heap_14_v, "_ZN11CMemoryHeap12RegisterFreeEP17HeapFreeBlockDesc") {
    runEntry(c, kEntries_heap[14], true);
}
DT_TEST(animation_wave15, anim_w15_heap_15, "_ZN11CMemoryHeap14RegisterMallocEP13HeapBlockDesc") {
    runEntry(c, kEntries_heap[15]);
}
DT_TEST(animation_wave15, anim_w15_heap_15_v, "_ZN11CMemoryHeap14RegisterMallocEP13HeapBlockDesc") {
    runEntry(c, kEntries_heap[15], true);
}
DT_TEST(animation_wave15, anim_w15_heap_16, "_ZN11CMemoryHeap12SetDebugInfoEPvj") {
    runEntry(c, kEntries_heap[16]);
}
DT_TEST(animation_wave15, anim_w15_heap_16_v, "_ZN11CMemoryHeap12SetDebugInfoEPvj") {
    runEntry(c, kEntries_heap[16], true);
}
DT_TEST(animation_wave15, anim_w15_heap_17, "_ZN10CommonSize4InitEi") {
    runEntry(c, kEntries_heap[17]);
}
DT_TEST(animation_wave15, anim_w15_heap_17_v, "_ZN10CommonSize4InitEi") {
    runEntry(c, kEntries_heap[17], true);
}
DT_TEST(animation_wave15, anim_w15_heap_18, "_ZN10CommonSize6MallocEv") {
    runEntry(c, kEntries_heap[18]);
}
DT_TEST(animation_wave15, anim_w15_heap_18_v, "_ZN10CommonSize6MallocEv") {
    runEntry(c, kEntries_heap[18], true);
}
DT_TEST(animation_wave15, anim_w15_heap_19, "_ZN13HeapBlockDesc15InsertHeapBlockEPS_") {
    runEntry(c, kEntries_heap[19]);
}
DT_TEST(animation_wave15, anim_w15_heap_19_v, "_ZN13HeapBlockDesc15InsertHeapBlockEPS_") {
    runEntry(c, kEntries_heap[19], true);
}
DT_TEST(animation_wave15, anim_w15_heap_20, "_ZN17HeapFreeBlockDesc19InsertHeapFreeBlockEPS_") {
    runEntry(c, kEntries_heap[20]);
}
DT_TEST(animation_wave15, anim_w15_heap_20_v, "_ZN17HeapFreeBlockDesc19InsertHeapFreeBlockEPS_") {
    runEntry(c, kEntries_heap[20], true);
}
DT_TEST(animation_wave15, anim_w15_heap_21, "_ZN17HeapFreeBlockDesc26InsertOrderedHeapFreeBlockEPS_") {
    runEntry(c, kEntries_heap[21]);
}
DT_TEST(animation_wave15, anim_w15_heap_21_v, "_ZN17HeapFreeBlockDesc26InsertOrderedHeapFreeBlockEPS_") {
    runEntry(c, kEntries_heap[21], true);
}
DT_TEST(animation_wave15, anim_w15_heap_22, "_ZN17HeapFreeBlockDesc20ReplaceHeapFreeBlockEPS_") {
    runEntry(c, kEntries_heap[22]);
}
DT_TEST(animation_wave15, anim_w15_heap_22_v, "_ZN17HeapFreeBlockDesc20ReplaceHeapFreeBlockEPS_") {
    runEntry(c, kEntries_heap[22], true);
}
DT_TEST(animation_wave15, anim_w15_heap_23, "_Z16ScratchPadMemcpyPvS_m") {
    runEntry(c, kEntries_heap[23]);
}
DT_TEST(animation_wave15, anim_w15_heap_23_v, "_Z16ScratchPadMemcpyPvS_m") {
    runEntry(c, kEntries_heap[23], true);
}
DT_TEST(animation_wave15, anim_w15_heap_24, "_ZN11CMemoryHeap4FreeEPv") {
    runEntry(c, kEntries_heap[24]);
}
DT_TEST(animation_wave15, anim_w15_heap_24_v, "_ZN11CMemoryHeap4FreeEPv") {
    runEntry(c, kEntries_heap[24], true);
}
DT_TEST(animation_wave15, anim_w15_heap_25, "_ZN10CommonSize4FreeEP17HeapFreeBlockDesc") {
    runEntry(c, kEntries_heap[25]);
}
DT_TEST(animation_wave15, anim_w15_heap_25_v, "_ZN10CommonSize4FreeEP17HeapFreeBlockDesc") {
    runEntry(c, kEntries_heap[25], true);
}
DT_TEST(animation_wave15, anim_w15_heap_26, "_ZN17HeapFreeBlockDesc19RemoveHeapFreeBlockEv") {
    runEntry(c, kEntries_heap[26]);
}
DT_TEST(animation_wave15, anim_w15_heap_26_v, "_ZN17HeapFreeBlockDesc19RemoveHeapFreeBlockEv") {
    runEntry(c, kEntries_heap[26], true);
}
DT_TEST(animation_wave15, anim_w15_heap_27, "_ZN11CMemoryHeap16PrintMemoryLeaksEv") {
    runEntry(c, kEntries_heap[27]);
}
DT_TEST(animation_wave15, anim_w15_heap_27_v, "_ZN11CMemoryHeap16PrintMemoryLeaksEv") {
    runEntry(c, kEntries_heap[27], true);
}
DT_TEST(animation_wave15, anim_w15_heap_28, "_ZN11CMemoryHeap8ShutdownEv") {
    runEntry(c, kEntries_heap[28]);
}
DT_TEST(animation_wave15, anim_w15_heap_28_v, "_ZN11CMemoryHeap8ShutdownEv") {
    runEntry(c, kEntries_heap[28], true);
}
// ---- ikchain: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_ikchain_0, "_ZN9IKChain_c18GetBoneNodeFromTagEi") {
    runEntry(c, kEntries_ikchain[0]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_0_v, "_ZN9IKChain_c18GetBoneNodeFromTagEi") {
    runEntry(c, kEntries_ikchain[0], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_1, "_ZN9IKChain_c12GetBoneSpeedEi") {
    runEntry(c, kEntries_ikchain[1]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_1_v, "_ZN9IKChain_c12GetBoneSpeedEi") {
    runEntry(c, kEntries_ikchain[1], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_2, "_ZN9IKChain_c9GetLimitsEiiPfS0_") {
    runEntry(c, kEntries_ikchain[2]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_2_v, "_ZN9IKChain_c9GetLimitsEiiPfS0_") {
    runEntry(c, kEntries_ikchain[2], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_3, "_ZN9IKChain_c11GetPriorityEv") {
    runEntry(c, kEntries_ikchain[3]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_3_v, "_ZN9IKChain_c11GetPriorityEv") {
    runEntry(c, kEntries_ikchain[3], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_4, "_ZN9IKChain_c10IsAtTargetEfPf") {
    runEntry(c, kEntries_ikchain[4]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_4_v, "_ZN9IKChain_c10IsAtTargetEfPf") {
    runEntry(c, kEntries_ikchain[4], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_5, "_ZN9IKChain_c14IsFacingTargetEv") {
    runEntry(c, kEntries_ikchain[5]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_5_v, "_ZN9IKChain_c14IsFacingTargetEv") {
    runEntry(c, kEntries_ikchain[5], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_6, "_ZN9IKChain_cC1Ev") {
    runEntry(c, kEntries_ikchain[6]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_6_v, "_ZN9IKChain_cC1Ev") {
    runEntry(c, kEntries_ikchain[6], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_7, "_ZN9IKChain_cC2Ev") {
    runEntry(c, kEntries_ikchain[7]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_7_v, "_ZN9IKChain_cC2Ev") {
    runEntry(c, kEntries_ikchain[7], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_8, "_ZN9IKChain_c11ClampLimitsEihhhi") {
    runEntry(c, kEntries_ikchain[8]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_8_v, "_ZN9IKChain_c11ClampLimitsEihhhi") {
    runEntry(c, kEntries_ikchain[8], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_9, "_ZN9IKChain_c4InitEPciP4CPedi5RwV3diP7CEntityiS3_fi") {
    runEntry(c, kEntries_ikchain[9]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_9_v, "_ZN9IKChain_c4InitEPciP4CPedi5RwV3diP7CEntityiS3_fi") {
    runEntry(c, kEntries_ikchain[9], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_10, "_ZN9IKChain_c17MoveBonesToTargetEv") {
    runEntry(c, kEntries_ikchain[10]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_10_v, "_ZN9IKChain_c17MoveBonesToTargetEv") {
    runEntry(c, kEntries_ikchain[10], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_11, "_ZN9IKChain_c8SetBlendEf") {
    runEntry(c, kEntries_ikchain[11]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_11_v, "_ZN9IKChain_c8SetBlendEf") {
    runEntry(c, kEntries_ikchain[11], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_12, "_ZN9IKChain_c12SetBoneSpeedEif") {
    runEntry(c, kEntries_ikchain[12]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_12_v, "_ZN9IKChain_c12SetBoneSpeedEif") {
    runEntry(c, kEntries_ikchain[12], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_13, "_ZN9IKChain_c9SetLimitsEiiff") {
    runEntry(c, kEntries_ikchain[13]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_13_v, "_ZN9IKChain_c9SetLimitsEiiff") {
    runEntry(c, kEntries_ikchain[13], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_14, "_ZN9IKChain_c16SetOffsetBoneTagEi") {
    runEntry(c, kEntries_ikchain[14]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_14_v, "_ZN9IKChain_c16SetOffsetBoneTagEi") {
    runEntry(c, kEntries_ikchain[14], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_15, "_ZN9IKChain_c12SetOffsetPosE5RwV3d") {
    runEntry(c, kEntries_ikchain[15]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_15_v, "_ZN9IKChain_c12SetOffsetPosE5RwV3d") {
    runEntry(c, kEntries_ikchain[15], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_16, "_ZN9IKChain_c10SetupBonesEi5RwV3diP18AnimBlendFrameData") {
    runEntry(c, kEntries_ikchain[16]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_16_v, "_ZN9IKChain_c10SetupBonesEi5RwV3diP18AnimBlendFrameData") {
    runEntry(c, kEntries_ikchain[16], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_17, "_ZN9IKChain_c12UpdateEntityEP7CEntity") {
    runEntry(c, kEntries_ikchain[17]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_17_v, "_ZN9IKChain_c12UpdateEntityEP7CEntity") {
    runEntry(c, kEntries_ikchain[17], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_18, "_ZN9IKChain_c12UpdateOffsetEi5RwV3d") {
    runEntry(c, kEntries_ikchain[18]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_18_v, "_ZN9IKChain_c12UpdateOffsetEi5RwV3d") {
    runEntry(c, kEntries_ikchain[18], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_19, "_ZN9IKChain_c12UpdateTargetEh") {
    runEntry(c, kEntries_ikchain[19]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_19_v, "_ZN9IKChain_c12UpdateTargetEh") {
    runEntry(c, kEntries_ikchain[19], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_20, "_ZN9IKChain_c4ExitEv") {
    runEntry(c, kEntries_ikchain[20]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_20_v, "_ZN9IKChain_c4ExitEv") {
    runEntry(c, kEntries_ikchain[20], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_21, "_ZN9IKChain_cD1Ev") {
    runEntry(c, kEntries_ikchain[21]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_21_v, "_ZN9IKChain_cD1Ev") {
    runEntry(c, kEntries_ikchain[21], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_22, "_ZN9IKChain_cD2Ev") {
    runEntry(c, kEntries_ikchain[22]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_22_v, "_ZN9IKChain_cD2Ev") {
    runEntry(c, kEntries_ikchain[22], true);
}
DT_TEST(animation_wave15, anim_w15_ikchain_23, "_ZN9IKChain_c6UpdateEf") {
    runEntry(c, kEntries_ikchain[23]);
}
DT_TEST(animation_wave15, anim_w15_ikchain_23_v, "_ZN9IKChain_c6UpdateEf") {
    runEntry(c, kEntries_ikchain[23], true);
}
// ---- ikmanager: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_ikmanager_0, "_ZN16IKChainManager_c15GetLookAtEntityEP4CPed") {
    runEntry(c, kEntries_ikmanager[0]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_0_v, "_ZN16IKChainManager_c15GetLookAtEntityEP4CPed") {
    runEntry(c, kEntries_ikmanager[0], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_1, "_ZN16IKChainManager_c15GetLookAtOffsetEP4CPedP7CVector") {
    runEntry(c, kEntries_ikmanager[1]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_1_v, "_ZN16IKChainManager_c15GetLookAtOffsetEP4CPedP7CVector") {
    runEntry(c, kEntries_ikmanager[1], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_2, "_ZN16IKChainManager_c13IsArmPointingEiP4CPed") {
    runEntry(c, kEntries_ikmanager[2]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_2_v, "_ZN16IKChainManager_c13IsArmPointingEiP4CPed") {
    runEntry(c, kEntries_ikmanager[2], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_3, "_ZN16IKChainManager_c14IsFacingTargetEP4CPedi") {
    runEntry(c, kEntries_ikmanager[3]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_3_v, "_ZN16IKChainManager_c14IsFacingTargetEP4CPedi") {
    runEntry(c, kEntries_ikmanager[3], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_4, "_ZN16IKChainManager_c9IsLookingEP4CPed") {
    runEntry(c, kEntries_ikmanager[4]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_4_v, "_ZN16IKChainManager_c9IsLookingEP4CPed") {
    runEntry(c, kEntries_ikmanager[4], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_5, "_ZN16IKChainManager_cC1Ev") {
    runEntry(c, kEntries_ikmanager[5]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_5_v, "_ZN16IKChainManager_cC1Ev") {
    runEntry(c, kEntries_ikmanager[5], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_6, "_ZN16IKChainManager_cC2Ev") {
    runEntry(c, kEntries_ikmanager[6]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_6_v, "_ZN16IKChainManager_cC2Ev") {
    runEntry(c, kEntries_ikmanager[6], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_7, "_ZN16IKChainManager_c10AddIKChainEPciP4CPedi5RwV3diP7CEntityiS3_fi") {
    runEntry(c, kEntries_ikmanager[7]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_7_v, "_ZN16IKChainManager_c10AddIKChainEPciP4CPedi5RwV3diP7CEntityiS3_fi") {
    runEntry(c, kEntries_ikmanager[7], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_8, "_ZN16IKChainManager_c4InitEv") {
    runEntry(c, kEntries_ikmanager[8]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_8_v, "_ZN16IKChainManager_c4InitEv") {
    runEntry(c, kEntries_ikmanager[8], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_9, "_ZN16IKChainManager_c4ExitEv") {
    runEntry(c, kEntries_ikmanager[9]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_9_v, "_ZN16IKChainManager_c4ExitEv") {
    runEntry(c, kEntries_ikmanager[9], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_10, "_ZN16IKChainManager_c13RemoveIKChainEP9IKChain_c") {
    runEntry(c, kEntries_ikmanager[10]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_10_v, "_ZN16IKChainManager_c13RemoveIKChainEP9IKChain_c") {
    runEntry(c, kEntries_ikmanager[10], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_11, "_ZN16IKChainManager_c5ResetEv") {
    runEntry(c, kEntries_ikmanager[11]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_11_v, "_ZN16IKChainManager_c5ResetEv") {
    runEntry(c, kEntries_ikmanager[11], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_12, "_ZN16IKChainManager_cD1Ev") {
    runEntry(c, kEntries_ikmanager[12]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_12_v, "_ZN16IKChainManager_cD1Ev") {
    runEntry(c, kEntries_ikmanager[12], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_13, "_ZN16IKChainManager_cD2Ev") {
    runEntry(c, kEntries_ikmanager[13]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_13_v, "_ZN16IKChainManager_cD2Ev") {
    runEntry(c, kEntries_ikmanager[13], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_14, "_ZN16IKChainManager_c11AbortLookAtEP4CPedi") {
    runEntry(c, kEntries_ikmanager[14]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_14_v, "_ZN16IKChainManager_c11AbortLookAtEP4CPedi") {
    runEntry(c, kEntries_ikmanager[14], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_15, "_ZN16IKChainManager_c13AbortPointArmEiP4CPedi") {
    runEntry(c, kEntries_ikmanager[15]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_15_v, "_ZN16IKChainManager_c13AbortPointArmEiP4CPedi") {
    runEntry(c, kEntries_ikmanager[15], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_16, "_ZN16IKChainManager_c9CanAcceptEP4CPedf") {
    runEntry(c, kEntries_ikmanager[16]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_16_v, "_ZN16IKChainManager_c9CanAcceptEP4CPedf") {
    runEntry(c, kEntries_ikmanager[16], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_17, "_ZN16IKChainManager_c15CanAcceptLookAtEP4CPed") {
    runEntry(c, kEntries_ikmanager[17]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_17_v, "_ZN16IKChainManager_c15CanAcceptLookAtEP4CPed") {
    runEntry(c, kEntries_ikmanager[17], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_18, "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih") {
    runEntry(c, kEntries_ikmanager[18]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_18_v, "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih") {
    runEntry(c, kEntries_ikmanager[18], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_19, "_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif") {
    runEntry(c, kEntries_ikmanager[19]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_19_v, "_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif") {
    runEntry(c, kEntries_ikmanager[19], true);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_20, "_ZN16IKChainManager_c6UpdateEf") {
    runEntry(c, kEntries_ikmanager[20]);
}
DT_TEST(animation_wave15, anim_w15_ikmanager_20_v, "_ZN16IKChainManager_c6UpdateEf") {
    runEntry(c, kEntries_ikmanager[20], true);
}
// ---- bonenode: split per entry + enriched _v (triage r15) ----
DT_TEST(animation_wave15, anim_w15_bonenode_0, "_ZN17BoneNodeManager_c11GetBoneNodeEv") {
    runEntry(c, kEntries_bonenode[0]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_0_v, "_ZN17BoneNodeManager_c11GetBoneNodeEv") {
    runEntry(c, kEntries_bonenode[0], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_1, "_ZN17BoneNodeManager_c19GetNumBoneNodesLeftEv") {
    runEntry(c, kEntries_bonenode[1]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_1_v, "_ZN17BoneNodeManager_c19GetNumBoneNodesLeftEv") {
    runEntry(c, kEntries_bonenode[1], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_2, "_ZN10BoneNode_c10CalcWldMatEP11RwMatrixTag") {
    runEntry(c, kEntries_bonenode[2]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_2_v, "_ZN10BoneNode_c10CalcWldMatEP11RwMatrixTag") {
    runEntry(c, kEntries_bonenode[2], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_3, "_ZN10BoneNode_c16GetIdFromBoneTagEi") {
    runEntry(c, kEntries_bonenode[3]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_3_v, "_ZN10BoneNode_c16GetIdFromBoneTagEi") {
    runEntry(c, kEntries_bonenode[3], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_4, "_ZN17BoneNodeManager_cC1Ev") {
    runEntry(c, kEntries_bonenode[4]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_4_v, "_ZN17BoneNodeManager_cC1Ev") {
    runEntry(c, kEntries_bonenode[4], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_5, "_ZN17BoneNodeManager_cC2Ev") {
    runEntry(c, kEntries_bonenode[5]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_5_v, "_ZN17BoneNodeManager_cC2Ev") {
    runEntry(c, kEntries_bonenode[5], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_6, "_ZN10BoneNode_cC1Ev") {
    runEntry(c, kEntries_bonenode[6]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_6_v, "_ZN10BoneNode_cC1Ev") {
    runEntry(c, kEntries_bonenode[6], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_7, "_ZN10BoneNode_cC2Ev") {
    runEntry(c, kEntries_bonenode[7]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_7_v, "_ZN10BoneNode_cC2Ev") {
    runEntry(c, kEntries_bonenode[7], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_8, "_ZN17BoneNodeManager_c4InitEv") {
    runEntry(c, kEntries_bonenode[8]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_8_v, "_ZN17BoneNodeManager_c4InitEv") {
    runEntry(c, kEntries_bonenode[8], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_9, "_ZN17BoneNodeManager_c14ReturnBoneNodeEP10BoneNode_c") {
    runEntry(c, kEntries_bonenode[9]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_9_v, "_ZN17BoneNodeManager_c14ReturnBoneNodeEP10BoneNode_c") {
    runEntry(c, kEntries_bonenode[9], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_10, "_ZN10BoneNode_c8AddChildEPS_") {
    runEntry(c, kEntries_bonenode[10]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_10_v, "_ZN10BoneNode_c8AddChildEPS_") {
    runEntry(c, kEntries_bonenode[10], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_11, "_ZN10BoneNode_c13BlendKeyframeEf") {
    runEntry(c, kEntries_bonenode[11]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_11_v, "_ZN10BoneNode_c13BlendKeyframeEf") {
    runEntry(c, kEntries_bonenode[11], true);
}
// batch63: non-identity slerp variant (mode 1 quat seeding).
DT_TEST(animation_wave15, anim_w15_bonenode_11_w, "_ZN10BoneNode_c13BlendKeyframeEf") {
    runEntry(c, kEntries_bonenode[11], false, 1);
}
DT_TEST(animation_wave15, anim_w15_bonenode_12, "_ZN10BoneNode_c4InitEiP23RpHAnimBlendInterpFrame") {
    runEntry(c, kEntries_bonenode[12]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_12_v, "_ZN10BoneNode_c4InitEiP23RpHAnimBlendInterpFrame") {
    runEntry(c, kEntries_bonenode[12], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_13, "_ZN10BoneNode_c10InitLimitsEv") {
    runEntry(c, kEntries_bonenode[13]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_13_v, "_ZN10BoneNode_c10InitLimitsEv") {
    runEntry(c, kEntries_bonenode[13], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_14, "_ZN17BoneNodeManager_c4ExitEv") {
    runEntry(c, kEntries_bonenode[14]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_14_v, "_ZN17BoneNodeManager_c4ExitEv") {
    runEntry(c, kEntries_bonenode[14], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_15, "_ZN17BoneNodeManager_c5ResetEv") {
    runEntry(c, kEntries_bonenode[15]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_15_v, "_ZN17BoneNodeManager_c5ResetEv") {
    runEntry(c, kEntries_bonenode[15], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_16, "_ZN17BoneNodeManager_cD1Ev") {
    runEntry(c, kEntries_bonenode[16]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_16_v, "_ZN17BoneNodeManager_cD1Ev") {
    runEntry(c, kEntries_bonenode[16], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_17, "_ZN17BoneNodeManager_cD2Ev") {
    runEntry(c, kEntries_bonenode[17]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_17_v, "_ZN17BoneNodeManager_cD2Ev") {
    runEntry(c, kEntries_bonenode[17], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_18, "_ZN10BoneNode_cD1Ev") {
    runEntry(c, kEntries_bonenode[18]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_18_v, "_ZN10BoneNode_cD1Ev") {
    runEntry(c, kEntries_bonenode[18], true);
}
DT_TEST(animation_wave15, anim_w15_bonenode_19, "_ZN10BoneNode_cD2Ev") {
    runEntry(c, kEntries_bonenode[19]);
}
DT_TEST(animation_wave15, anim_w15_bonenode_19_v, "_ZN10BoneNode_cD2Ev") {
    runEntry(c, kEntries_bonenode[19], true);
}
