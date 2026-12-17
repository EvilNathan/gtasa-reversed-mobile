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

namespace {

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
uint64_t untag(uint64_t v) { return v & 0x00FFFFFFFFFFFFFFULL; }
bool ptrLike(uint64_t v) {
    v = untag(v);
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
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

struct Side {
    alignas(1024) unsigned char selfBuf[0x10000];
    alignas(1024) unsigned char auxBuf[0x10000];
    unsigned char globSnap[0x20000];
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
    {"_ZN6CWorld7PlayersE", 0x400, 0, true},
    {"_ZN6CWorld13PlayerInFocusE", 4, 0, true},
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
};

struct Guards {
    Side o, r;
    struct GlobSlot { unsigned char* po = nullptr;
                      unsigned char* pr = nullptr; int off = 0; };
    GlobSlot globs[sizeof kGlobs / sizeof kGlobs[0]];
    int globBytes = 0;
    unsigned char globSavedO[0x20000];
    unsigned char globSavedR[0x20000];
    void installGlobals(dt::Ctx& c) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            GlobSlot& g = globs[i];
            g.po = c.orig<unsigned char*>(kGlobs[i].sym);
            g.pr = c.rev<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = g.pr;
            if (!g.pr) g.pr = g.po;
            if (!kGlobs[i].snap) continue;
            g.off = globBytes;
            globBytes += (kGlobs[i].size + 7) & ~7;
            if (g.po) std::memcpy(globSavedO + g.off, g.po, kGlobs[i].size);
            if (g.pr) std::memcpy(globSavedR + g.off, g.pr, kGlobs[i].size);
        }
    }
    void restoreGlobals() {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (!kGlobs[i].snap) continue;
            if (globs[i].po)
                std::memcpy(globs[i].po, globSavedO + globs[i].off,
                            kGlobs[i].size);
            if (globs[i].pr && globs[i].pr != globs[i].po)
                std::memcpy(globs[i].pr, globSavedR + globs[i].off,
                            kGlobs[i].size);
        }
    }
    void seedGlobals(bool origSide) {
        Side& s = origSide ? o : r;
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (!p) continue;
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
                put<void*>(p, 0, s.auxBuf + 0x4000);
                put<uint64_t>(p, 8, 0x8000);
                break;
            case 6: put<void*>(p, 0, s.auxBuf + 0x4000); break;
            case 7: put<int32_t>(p, 0, 65000); break;
            default: break;
            }
        }
    }
    void snapshotGlobals(bool origSide) {
        Side& s = origSide ? o : r;
        std::memset(s.globSnap, 0, sizeof s.globSnap);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (!kGlobs[i].snap) continue;
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (p)
                std::memcpy(s.globSnap + globs[i].off, p, kGlobs[i].size);
        }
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
        seedGlobals(origSide);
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
    static unsigned char x[0x20000], y[0x20000];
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
// register not compared), bits 2-3 = return kind (0 int/ptr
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

void runEntry(dt::Ctx& c, const Entry& e, Guards& g) {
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
            const bool origSide = side == 0;
            Side& s = origSide ? g.o : g.r;
            g.resetSide(origSide, iter);
            put<void*>(s.selfBuf, 0,
                       static_cast<void*>(g_genericVtable));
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
                default: xa[xi++] = s.auxBuf + 0xA00; break;
                }
            }
            void* fn = origSide ? fnO : fnR;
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
        if (!(e.flags & 16)) {
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                c.expectF32(fretO, fretR, e.sym);
            } else if (retKind == 2) {
                c.expectF32(vretO.x, vretR.x, e.sym);
                c.expectF32(vretO.y, vretR.y, e.sym);
                c.expectF32(vretO.z, vretR.z, e.sym);
            } else {
                c.expectEq<long>(ptrClass(g, true, retO),
                                 ptrClass(g, false, retR), e.sym);
            }
        }
        if (e.win > 0)
            expectNorm(c, g, g.o.selfBuf, g.r.selfBuf,
                       static_cast<size_t>(e.win), e.sym);
        expectNorm(c, g, g.o.auxBuf, g.r.auxBuf, 0xC000, e.sym);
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
    {"_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressS0_PfPb", "IIyy", 9, 0, 0}, // CPathFind::FindNodeCoorsForScript(CNodeAddress, CNodeAddress, float*, bool*)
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
    {"_ZN19CDecisionMakerTypes4LoadEv", "", 17, 0, 0}, // CDecisionMakerTypes::Load()
    {"_ZN19CDecisionMakerTypes4SaveEv", "", 17, 0, 0}, // CDecisionMakerTypes::Save()
    {"_ZN17CEntryExitManager4LoadEv", "", 1, 0, 0}, // CEntryExitManager::Load()
    {"_ZN17CEntryExitManager4SaveEv", "", 1, 0, 0}, // CEntryExitManager::Save()
    {"_ZN13CEventHandler28ComputeScriptCommandResponseEP6CEventP5CTaskS3_", "aaa", 16, 1024, 0}, // CEventHandler::ComputeScriptCommandResponse(CEvent*, CTask*, CTask*)
    {"_ZN12CFireManager15StartScriptFireERK7CVectorP7CEntityfhai", "aaFIII", 1, 0, 0}, // CFireManager::StartScriptFire(CVector const&, CEntity*, float, unsigned char, signed char, int)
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
    {"_ZN14COnscreenTimer4LoadEv", "", 17, 0, 0}, // COnscreenTimer::Load()
    {"_ZN14COnscreenTimer4SaveEv", "", 17, 0, 0}, // COnscreenTimer::Save()
    {"_ZN4CPad14CheckPointSaveEv", "", 16, 1024, 0}, // CPad::CheckPointSave()
    {"_ZN4CPad16FixPadsAfterSaveEv", "", 16, 1024, 0}, // CPad::FixPadsAfterSave()
    {"_ZN9CPathFind4LoadEv", "", 1, 0, 0}, // CPathFind::Load()
    {"_ZN9CPathFind4SaveEv", "", 1, 0, 0}, // CPathFind::Save()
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
    {"_ZN14CRunningScript20ProcessCommands0To99Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands0To99(int)
    {"_ZN14CRunningScript25ProcessCommands1000To1099Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1000To1099(int)
    {"_ZN14CRunningScript23ProcessCommands100To199Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands100To199(int)
    {"_ZN14CRunningScript25ProcessCommands1100To1199Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1100To1199(int)
    {"_ZN14CRunningScript25ProcessCommands1200To1299Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1200To1299(int)
    {"_ZN14CRunningScript25ProcessCommands1300To1399Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1300To1399(int)
    {"_ZN14CRunningScript25ProcessCommands1400To1499Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1400To1499(int)
    {"_ZN14CRunningScript25ProcessCommands1500To1599Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1500To1599(int)
    {"_ZN14CRunningScript25ProcessCommands1600To1699Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1600To1699(int)
    {"_ZN14CRunningScript25ProcessCommands1700To1799Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1700To1799(int)
    {"_ZN14CRunningScript25ProcessCommands1800To1899Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1800To1899(int)
    {"_ZN14CRunningScript25ProcessCommands1900To1999Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands1900To1999(int)
    {"_ZN14CRunningScript25ProcessCommands2000To2099Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2000To2099(int)
    {"_ZN14CRunningScript23ProcessCommands200To299Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands200To299(int)
    {"_ZN14CRunningScript25ProcessCommands2100To2199Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2100To2199(int)
    {"_ZN14CRunningScript25ProcessCommands2200To2299Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2200To2299(int)
    {"_ZN14CRunningScript25ProcessCommands2300To2399Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2300To2399(int)
    {"_ZN14CRunningScript25ProcessCommands2400To2499Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2400To2499(int)
    {"_ZN14CRunningScript25ProcessCommands2500To2599Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2500To2599(int)
    {"_ZN14CRunningScript25ProcessCommands2600To2699Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands2600To2699(int)
    {"_ZN14CRunningScript23ProcessCommands300To399Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands300To399(int)
    {"_ZN14CRunningScript23ProcessCommands400To499Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands400To499(int)
    {"_ZN14CRunningScript23ProcessCommands500To599Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands500To599(int)
    {"_ZN14CRunningScript23ProcessCommands600To699Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands600To699(int)
    {"_ZN14CRunningScript23ProcessCommands700To799Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands700To799(int)
    {"_ZN14CRunningScript23ProcessCommands800To899Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands800To899(int)
    {"_ZN14CRunningScript23ProcessCommands900To999Ei", "I", 0, 1024, 1}, // CRunningScript::ProcessCommands900To999(int)
    {"_ZN14CRunningScript17ProcessOneCommandEv", "", 0, 1024, 1}, // CRunningScript::ProcessOneCommand()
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

void runCase(dt::Ctx& c, int first, int count) {
    static Guards g;
    g.installGlobals(c);
    for (int i = 0; i < count; ++i) runEntry(c, kEntries[first + i], g);
    g.restoreGlobals();
}

} // namespace

DT_TEST(save_wave15, save_w15_0,
    "_ZN15CMissionCleanupC1Ev",
    "_ZN15CMissionCleanupC2Ev",
    "_ZN19CScriptedEffectPairC1Ev",
    "_ZN19CScriptedEffectPairC2Ev",
    "_ZN19CScriptedEffectPairD1Ev",
    "_ZN19CScriptedEffectPairD2Ev",
    "_ZN20CScriptedEffectPairsC1Ev",
    "_ZN20CScriptedEffectPairsC2Ev") {
    runCase(c, 0, 8);
}

DT_TEST(save_wave15, save_w15_1,
    "_ZN20CScriptedEffectPairsD1Ev",
    "_ZN20CScriptedEffectPairsD2Ev",
    "_ZN17CScriptsForBrainsC1Ev",
    "_ZN17CScriptsForBrainsC2Ev",
    "_Z23GetSavedGameDateAndTimei",
    "_Z25GxtCharToAsciiForSaveLoadPt",
    "_Z14IsGameResumingb",
    "_Z10LoadBriefsv") {
    runCase(c, 8, 8);
}

DT_TEST(save_wave15, save_w15_2,
    "_Z10SaveBriefsv",
    "_ZN23CAEPedSpeechAudioEntity35GetSoundAndBankIDsForScriptedSpeechEi",
    "_ZN20CAEScriptAudioEntity28GetMissionAudioLoadingStatusEh",
    "_ZN20CAEScriptAudioEntity23GetMissionAudioPositionEh",
    "_ZN20CAEScriptAudioEntity28IsMissionAudioSampleFinishedEh",
    "_ZN19CGenericGameStorage9CloseFileEv",
    "_ZN15CMissionCleanup8FindFreeEv",
    "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressS0_PfPb") {
    runCase(c, 16, 8);
}

DT_TEST(save_wave15, save_w15_3,
    "_ZN11CRoadBlocks23RegisterScriptRoadBlockE7CVectorS0_b",
    "_ZN14CRunningScript11GetPadStateEtt",
    "_ZN14CRunningScript22ScriptTaskPickUpObjectEi",
    "_ZN18CScripted2dEffects14GetEffectPairsEPK9C2dEffect",
    "_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect",
    "_ZN18CScripted2dEffects22ReturnScripted2DEffectEi",
    "_ZN17CScriptsForBrains33GetIndexOfScriptBrainWithThisNameEPKca",
    "_ZN5CTask10CreateTaskEv") {
    runCase(c, 24, 8);
}

DT_TEST(save_wave15, save_w15_4,
    "_ZN11CTheScripts28IsEntityWithinAnySearchLightEP7CEntityPi",
    "_ZN11CTheScripts25IsEntityWithinSearchLightEiP7CEntity",
    "_ZN11CTheScripts12IsPedStoppedEP4CPed",
    "_ZN11CTheScripts24IsPointWithinSearchLightER7CVectori",
    "_ZN11CTheScripts14PrintListSizesEv",
    "_ZN11CTheScripts36ReadMultiScriptFileOffsetsFromScriptEv",
    "_ZN11CTheScripts25ReadObjectNamesFromScriptEv",
    "_ZN11CTheScripts32ScriptAttachAnimGroupToCharModelEiPc") {
    runCase(c, 32, 8);
}

DT_TEST(save_wave15, save_w15_5,
    "_ZN11CTheScripts25ScriptConnectLodsFunctionEii",
    "_ZN11CTheScripts19ScriptDebugCircle2DEffffi",
    "_ZN8C_PcSave20GenerateGameFilenameEiPc",
    "_ZN10C3dMarkers17LoadUser3dMarkersEv",
    "_ZN10C3dMarkers17SaveUser3dMarkersEv",
    "_ZN23CAEPedSpeechAudioEntity17AddScriptSayEventEiihhh",
    "_ZN23CAEPedSpeechAudioEntity31DisablePedSpeechForScriptSpeechEs",
    "_ZN20CAERadioTrackManager4LoadEv") {
    runCase(c, 40, 8);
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

DT_TEST(save_wave15, save_w15_7,
    "_ZN20CAEScriptAudioEntity7ServiceEv",
    "_ZN20CAEScriptAudioEntity16UpdateParametersEP8CAESounds",
    "_ZN12CAudioEngine4LoadEv",
    "_ZN12CAudioEngine4SaveEv",
    "_ZN11CAutomobile4LoadEv",
    "_ZN11CAutomobile4SaveEv",
    "_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh",
    "_ZN8CCarCtrl37ScriptGenerateOneEmergencyServicesCarEj7CVector") {
    runCase(c, 56, 8);
}

DT_TEST(save_wave15, save_w15_8,
    "_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh",
    "_ZN19CDecisionMakerTypes4LoadEv",
    "_ZN19CDecisionMakerTypes4SaveEv",
    "_ZN17CEntryExitManager4LoadEv",
    "_ZN17CEntryExitManager4SaveEv",
    "_ZN13CEventHandler28ComputeScriptCommandResponseEP6CEventP5CTaskS3_",
    "_ZN12CFireManager15StartScriptFireERK7CVectorP7CEntityfhai",
    "_ZN10CGameLogic4LoadEv") {
    runCase(c, 64, 8);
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

DT_TEST(save_wave15, save_w15_10,
    "_ZN8CGarages4SaveEv",
    "_ZN19CGenericGameStorage35DoAnytimeSavingStuffAfterSucessLoadEv",
    "_ZN19CGenericGameStorage34DoGameSpecificStuffAfterSucessLoadEv",
    "_ZN19CGenericGameStorage29DoGameSpecificStuffBeforeSaveEv",
    "_ZN9CIplStore4LoadEv",
    "_ZN9CIplStore4SaveEv",
    "_ZN15CMissionCleanup15AddEntityToListEih",
    "_ZN15CMissionCleanup42CheckIfCollisionHasLoadedForMissionObjectsEv") {
    runCase(c, 80, 8);
}

DT_TEST(save_wave15, save_w15_11,
    "_ZN15CMissionCleanup18DoFadeScrewUpCheckEv",
    "_ZN15CMissionCleanup4InitEv",
    "_ZN15CMissionCleanup7ProcessEv",
    "_ZN15CMissionCleanup20RemoveEntityFromListEih",
    "_ZN7CObject4LoadEv",
    "_ZN7CObject4SaveEv",
    "_ZN20CObjectSaveStructure9ConstructEP7CObject",
    "_ZN20CObjectSaveStructure7ExtractEP7CObject") {
    runCase(c, 88, 8);
}

DT_TEST(save_wave15, save_w15_12,
    "_ZN14COnscreenTimer4LoadEv",
    "_ZN14COnscreenTimer4SaveEv",
    "_ZN4CPad14CheckPointSaveEv",
    "_ZN4CPad16FixPadsAfterSaveEv",
    "_ZN9CPathFind4LoadEv",
    "_ZN9CPathFind4SaveEv",
    "_ZN4CPed4LoadEv",
    "_ZN4CPed4SaveEv") {
    runCase(c, 96, 8);
}

DT_TEST(save_wave15, save_w15_13,
    "_ZN10CPedGroups4LoadEv",
    "_ZN10CPedGroups4SaveEv",
    "_ZN16CPedIntelligence4LoadEv",
    "_ZN16CPedIntelligence4SaveEv",
    "_ZN17CPedSaveStructure9ConstructEP4CPed",
    "_ZN17CPedSaveStructure7ExtractEP4CPed",
    "_ZN22CPedScriptedTaskRecord4LoadEv",
    "_ZN22CPedScriptedTaskRecord4SaveEv") {
    runCase(c, 104, 8);
}

DT_TEST(save_wave15, save_w15_14,
    "_ZN8CPedType4LoadEv",
    "_ZN8CPedType4SaveEv",
    "_ZN8CPickups4LoadEv",
    "_ZN8CPickups4SaveEv",
    "_ZN6CPools4LoadEv",
    "_ZN6CPools14LoadObjectPoolEv",
    "_ZN6CPools11LoadPedPoolEv",
    "_ZN6CPools12LoadPedTasksEv") {
    runCase(c, 112, 8);
}

DT_TEST(save_wave15, save_w15_15,
    "_ZN6CPools15LoadVehiclePoolEv",
    "_ZN6CPools4SaveEv",
    "_ZN6CPools14SaveObjectPoolEv",
    "_ZN6CPools11SavePedPoolEv",
    "_ZN6CPools12SavePedTasksEv",
    "_ZN6CPools15SaveVehiclePoolEv",
    "_ZN12CPostEffects4LoadEv",
    "_ZN12CPostEffects4SaveEv") {
    runCase(c, 120, 8);
}

DT_TEST(save_wave15, save_w15_16,
    "_ZN6CRadar4LoadEv",
    "_ZN6CRadar4SaveEv",
    "_ZN8CRestart4LoadEv",
    "_ZN8CRestart4SaveEv",
    "_ZN11CRoadBlocks21ClearScriptRoadBlocksEv",
    "_ZN14CRunningScript21CarInAreaCheckCommandEi",
    "_ZN14CRunningScript28CharInAngledAreaCheckCommandEi",
    "_ZN14CRunningScript22CharInAreaCheckCommandEi") {
    runCase(c, 128, 8);
}

DT_TEST(save_wave15, save_w15_17,
    "_ZN14CRunningScript18DoDeatharrestCheckEv",
    "_ZN14CRunningScript29FlameInAngledAreaCheckCommandEi",
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski",
    "_ZN14CRunningScript16LocateCarCommandEi",
    "_ZN14CRunningScript20LocateCharCarCommandEi",
    "_ZN14CRunningScript21LocateCharCharCommandEi",
    "_ZN14CRunningScript17LocateCharCommandEi",
    "_ZN14CRunningScript23LocateCharObjectCommandEi") {
    runCase(c, 136, 8);
}

DT_TEST(save_wave15, save_w15_18,
    "_ZN14CRunningScript19LocateObjectCommandEi",
    "_ZN14CRunningScript30ObjectInAngledAreaCheckCommandEi",
    "_ZN14CRunningScript24ObjectInAreaCheckCommandEi",
    "_ZN14CRunningScript7ProcessEv",
    "_ZN14CRunningScript18SetCharCoordinatesEP4CPedfffbb",
    "_ZN14CRunningScript18ShutdownThisScriptEv",
    "_ZN22CScriptResourceManager4LoadEv",
    "_ZN22CScriptResourceManager4SaveEv") {
    runCase(c, 144, 8);
}

DT_TEST(save_wave15, save_w15_19,
    "_ZN18CScripted2dEffects19AddScripted2DEffectEf",
    "_ZN18CScripted2dEffects4InitEv",
    "_ZN18CScripted2dEffects4LoadEv",
    "_ZN18CScripted2dEffects4SaveEv",
    "_ZN19CScriptedEffectPair5FlushEv",
    "_ZN20CScriptedEffectPairs7AddPairERK19CScriptedEffectPair",
    "_ZN20CScriptedEffectPairs5FlushEv",
    "_ZN17CScriptsForBrains17AddNewScriptBrainEsstaaf") {
    runCase(c, 152, 8);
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

DT_TEST(save_wave15, save_w15_21,
    "_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityh",
    "_ZN17CScriptsForBrains36StartOrRequestNewStreamedScriptBrainEhP7CEntityah",
    "_ZN17CScriptsForBrains48StartOrRequestNewStreamedScriptBrainWithThisNameEPKcP7CEntitya",
    "_ZN17CScriptsForBrains31SwitchAllObjectBrainsWithThisIDEab",
    "_ZN10CSetPieces4LoadEv",
    "_ZN10CSetPieces4SaveEv",
    "_ZN9CShopping4LoadEv",
    "_ZN9CShopping4SaveEv") {
    runCase(c, 168, 8);
}

DT_TEST(save_wave15, save_w15_22,
    "_ZN6CStats4LoadEv",
    "_ZN6CStats4SaveEv",
    "_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi",
    "_ZN16CStreamedScripts22StartNewStreamedScriptEi",
    "_ZN10CStreaming4LoadEv",
    "_ZN10CStreaming4SaveEv",
    "_ZN17CStuntJumpManager4LoadEv",
    "_ZN17CStuntJumpManager4SaveEv") {
    runCase(c, 176, 8);
}

DT_TEST(save_wave15, save_w15_23,
    "_ZN11CTagManager4LoadEv",
    "_ZN11CTagManager4SaveEv",
    "_ZN5CTask9SerializeEv",
    "_ZN17CTheCarGenerators4LoadEv",
    "_ZN17CTheCarGenerators4SaveEv",
    "_ZN11CTheScripts19AddScriptCheckpointEfffffffi",
    "_ZN11CTheScripts21AddScriptEffectSystemEP10FxSystem_c",
    "_ZN11CTheScripts20AddScriptSearchLightEfffP7CEntityfffff") {
    runCase(c, 184, 8);
}

DT_TEST(save_wave15, save_w15_24,
    "_ZN11CTheScripts30AddToListOfConnectedLodObjectsEP7CObjectS1_",
    "_ZN11CTheScripts31AddToWaitingForScriptBrainArrayEP7CEntitys",
    "_ZN11CTheScripts36AttachSearchlightToSearchlightObjectEiP7CObjectS1_S1_fff",
    "_ZN11CTheScripts17CleanUpThisObjectEP7CObject",
    "_ZN11CTheScripts14CleanUpThisPedEP4CPed",
    "_ZN11CTheScripts18CleanUpThisVehicleEP8CVehicle",
    "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity",
    "_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv") {
    runCase(c, 192, 8);
}

DT_TEST(save_wave15, save_w15_25,
    "_ZN11CTheScripts28HighlightImportantAngledAreaEyfffffffff",
    "_ZN11CTheScripts22HighlightImportantAreaEyfffff",
    "_ZN11CTheScripts4InitEv",
    "_ZN11CTheScripts4LoadEv",
    "_ZN11CTheScripts9LoadAfterEv",
    "_ZN11CTheScripts31MoveSearchLightBetweenTwoPointsEifffffff",
    "_ZN11CTheScripts23MoveSearchLightToEntityEiP7CEntityf",
    "_ZN11CTheScripts29MoveSearchLightToPointAndStopEiffff") {
    runCase(c, 200, 8);
}

DT_TEST(save_wave15, save_w15_26,
    "_ZN11CTheScripts7ProcessEv",
    "_ZN11CTheScripts22ProcessAllSearchLightsEv",
    "_ZN11CTheScripts33ProcessWaitingForScriptBrainArrayEv",
    "_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys",
    "_ZN11CTheScripts22RemoveScriptCheckpointEi",
    "_ZN11CTheScripts24RemoveScriptEffectSystemEi",
    "_ZN11CTheScripts23RemoveScriptSearchLightEi",
    "_ZN11CTheScripts29RemoveScriptTextureDictionaryEv") {
    runCase(c, 208, 8);
}

DT_TEST(save_wave15, save_w15_27,
    "_ZN11CTheScripts13RemoveThisPedEP4CPed",
    "_ZN11CTheScripts4SaveEv",
    "_ZN11CTheScripts9SaveAfterEv",
    "_ZN11CTheScripts17UndoBuildingSwapsEv",
    "_ZN11CTheScripts30UndoEntityInvisibilitySettingsEv",
    "_ZN11CTheScripts19UpdateObjectIndicesEv",
    "_ZN9CTheZones4LoadEv",
    "_ZN9CTheZones4SaveEv") {
    runCase(c, 216, 8);
}

DT_TEST(save_wave15, save_w15_28,
    "_ZN8CVehicle4LoadEv",
    "_ZN8CVehicle4SaveEv",
    "_ZN17CVehicleRecording30SaveOrRetrieveDataForThisFrameEv",
    "_ZN21CVehicleSaveStructure9ConstructEP8CVehicle",
    "_ZN21CVehicleSaveStructure7ExtractEP8CVehicle",
    "_ZN8C_PcSave16SetSaveDirectoryEPKc",
    "_ZN10SaveScreen19SaveScreenSelection8SaveDoneEPv",
    "_Z18IsSaveGameForPausev") {
    runCase(c, 224, 8);
}

DT_TEST(save_wave15, save_w15_29,
    "_Z27LIB_GameServiceSaveSnapshotPKcS0_PKhii",
    "_Z26LIB_GameServiceSaveToCloudPKhm",
    "_Z17LoadMissionScripti",
    "_Z21NewCloudSaveAvailablei",
    "_Z14SaveCheckpointPKci",
    "_Z16SaveGameForPause10eSaveTypesPc",
    "_Z15SaveGameToCloudjPKcj",
    "_Z29WarGameService_SaveScreenshotPKhi") {
    runCase(c, 232, 8);
}

DT_TEST(save_wave15, save_w15_30,
    "_Z27WarGameService_SaveSnapshotPKcS0_PKhii",
    "_Z26WarGameService_SaveToCloudPKhi",
    "_ZN23CAEPedSpeechAudioEntity23CanWePlayScriptedSpeechEv",
    "_ZN20CAEScriptAudioEntity22PlayLoadedMissionAudioEh",
    "_ZN20CAEScriptAudioEntity20PlayMissionBankSoundEtR7CVectorP9CPhysicalshhfff",
    "_ZN20CAEScriptAudioEntity22PlayResidentSoundEventEssstR7CVectorP9CPhysicalffsf",
    "_ZN20CAEScriptAudioEntity19PreloadMissionAudioEhi",
    "_ZN11CFileLoader17SaveTexDictionaryEP15RwTexDictionaryPKc") {
    runCase(c, 240, 8);
}

DT_TEST(save_wave15, save_w15_31,
    "_ZN19CGenericGameStorage19CheckDataNotCorruptEiPc",
    "_ZN19CGenericGameStorage18CheckSlotDataValidEib",
    "_ZN19CGenericGameStorage11GenericLoadERb",
    "_ZN19CGenericGameStorage11GenericSaveEi",
    "_ZN19CGenericGameStorage18OpenFileForReadingEPcj",
    "_ZN19CGenericGameStorage18OpenFileForWritingEv",
    "_ZN11CPlayerInfo4LoadEv",
    "_ZN11CPlayerInfo4SaveEv") {
    runCase(c, 248, 8);
}

DT_TEST(save_wave15, save_w15_32,
    "_ZN24CPlayerInfoSaveStructure9ConstructEP11CPlayerInfo",
    "_ZN24CPlayerInfoSaveStructure7ExtractEP11CPlayerInfo",
    "_ZN10CPlayerPed4LoadEv",
    "_ZN10CPlayerPed4SaveEv",
    "_ZN27CPlayerPedDataSaveStructure9ConstructEP14CPlayerPedData",
    "_ZN27CPlayerPedDataSaveStructure7ExtractEP14CPlayerPedData",
    "_ZN14CRunningScript21PlayAnimScriptCommandEi",
    "_ZN14CRunningScript20ProcessCommands0To99Ei") {
    runCase(c, 256, 8);
}

DT_TEST(save_wave15, save_w15_33,
    "_ZN14CRunningScript25ProcessCommands1000To1099Ei",
    "_ZN14CRunningScript23ProcessCommands100To199Ei",
    "_ZN14CRunningScript25ProcessCommands1100To1199Ei",
    "_ZN14CRunningScript25ProcessCommands1200To1299Ei",
    "_ZN14CRunningScript25ProcessCommands1300To1399Ei",
    "_ZN14CRunningScript25ProcessCommands1400To1499Ei",
    "_ZN14CRunningScript25ProcessCommands1500To1599Ei",
    "_ZN14CRunningScript25ProcessCommands1600To1699Ei") {
    runCase(c, 264, 8);
}

DT_TEST(save_wave15, save_w15_34,
    "_ZN14CRunningScript25ProcessCommands1700To1799Ei",
    "_ZN14CRunningScript25ProcessCommands1800To1899Ei",
    "_ZN14CRunningScript25ProcessCommands1900To1999Ei",
    "_ZN14CRunningScript25ProcessCommands2000To2099Ei",
    "_ZN14CRunningScript23ProcessCommands200To299Ei",
    "_ZN14CRunningScript25ProcessCommands2100To2199Ei",
    "_ZN14CRunningScript25ProcessCommands2200To2299Ei",
    "_ZN14CRunningScript25ProcessCommands2300To2399Ei") {
    runCase(c, 272, 8);
}

DT_TEST(save_wave15, save_w15_35,
    "_ZN14CRunningScript25ProcessCommands2400To2499Ei",
    "_ZN14CRunningScript25ProcessCommands2500To2599Ei",
    "_ZN14CRunningScript25ProcessCommands2600To2699Ei",
    "_ZN14CRunningScript23ProcessCommands300To399Ei",
    "_ZN14CRunningScript23ProcessCommands400To499Ei",
    "_ZN14CRunningScript23ProcessCommands500To599Ei",
    "_ZN14CRunningScript23ProcessCommands600To699Ei",
    "_ZN14CRunningScript23ProcessCommands700To799Ei") {
    runCase(c, 280, 8);
}

DT_TEST(save_wave15, save_w15_36,
    "_ZN14CRunningScript23ProcessCommands800To899Ei",
    "_ZN14CRunningScript23ProcessCommands900To999Ei",
    "_ZN14CRunningScript17ProcessOneCommandEv",
    "_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami",
    "_ZN16CStreamedScripts22ReadStreamedScriptDataEv",
    "_ZN11CTheScripts21DrawDebugAngledSquareEffffffff",
    "_ZN11CTheScripts15DrawDebugSquareEffff",
    "_ZN11CTheScripts17DrawScriptSpheresEv") {
    runCase(c, 288, 8);
}

DT_TEST(save_wave15, save_w15_37,
    "_ZN11CTheScripts30DrawScriptSpritesAndRectanglesEh",
    "_ZN11CTheScripts21RenderAllSearchLightsEv",
    "_ZN11CTheScripts14StartNewScriptEPh",
    "_ZN11CTheScripts14StartNewScriptEPht",
    "_ZN11CTheScripts15StartTestScriptEv",
    "_ZN8C_PcSave10DeleteSlotEa",
    "_ZN8C_PcSave16PopulateSlotInfoEv",
    "_ZN8C_PcSave8SaveSlotEab") {
    runCase(c, 296, 8);
}

DT_TEST(save_wave15, save_w15_38,
    "_ZN15CloudWaitScreen8SaveDoneEPv") {
    runCase(c, 304, 1);
}

