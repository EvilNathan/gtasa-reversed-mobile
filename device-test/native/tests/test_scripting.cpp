// Differential A/B: SCRIPTING pure helpers only.
//
// Scope: CRunningScript parameter/compare helpers, CTheScripts
// stateless/table helpers, CStreamedScripts and CScriptResourceManager
// table logic. Nothing here runs an opcode, a mission, Process() or
// ProcessCommands*: bytecode buffers below are operand encodings read
// by the parameter helpers, never executed.
//
// ABI notes (layout TERAMATI in source/game/Scripts/*.h):
//  - CRunningScript is 0x130 bytes; locals at +0x6C, PC at +0x20,
//    CmpFlag +0x115, AndOrState +0x120, NotForLatestExpression +0x122,
//    ThisMustBeTheOnlyMissionRunning +0x12C. No source header is
//    included; buffers are laid out by hand.
//  - ScriptSpace / LocalVariablesForCurrentMission and the CTheScripts
//    tables exist once per side (rev_ copies), so both are seeded
//    identically and compared after each side runs.
//  - ScriptParams, AllowMissionReplay and missionReplaySetting are
//    UNDEFINED in libdtrev.so (plain unmangled globals), so the
//    reversed code binds to the original's copies: they are shared.
//    Tests therefore re-seed them before each side and snapshot the
//    result between sides instead of comparing two copies.
#include "../framework.h"

namespace {

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

constexpr int kScriptSize = 0x130;
constexpr int kLocalsOff = 0x6C;
constexpr int kPcOff = 0x20;
constexpr int kBaseOff = 0x18;
constexpr int kNameOff = 0x10;
constexpr int kCmpOff = 0x115;
constexpr int kMissionOff = 0x116;
constexpr int kAndOrOff = 0x120;
constexpr int kNotForOff = 0x122;
constexpr int kOnlyMissionOff = 0x12C;

struct alignas(16) ScriptBuf {
    u8 b[kScriptSize];
};

template <typename T> T& At(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<u8*>(base) + off);
}
template <typename T> T AtC(const void* base, int off) {
    return *reinterpret_cast<const T*>(static_cast<const u8*>(base) + off);
}
void Put32(u8* p, i32 v) { std::memcpy(p, &v, 4); }

// Deterministic non-trivial prefill so untouched bytes are compared too.
void Prefill(void* buf, int n, unsigned seed = 0) {
    auto* p = static_cast<u8*>(buf);
    for (int i = 0; i < n; ++i)
        p[i] = static_cast<u8>(i * 37 + 11 + seed * 101);
}

// Resolve a data symbol on both sides; nullptr = recorded failure.
template <typename T>
bool DataPair(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}

// Normalise a returned pointer to (region tag + offset) so pointers
// into per-side globals (ScriptSpace/mission locals) compare equal.
i64 NormPtr(const void* ptr, const void* script, const u8* space,
            const u8* mission) {
    auto p = reinterpret_cast<std::uintptr_t>(ptr);
    auto in = [p](const void* base, std::uintptr_t size) {
        auto b = reinterpret_cast<std::uintptr_t>(base);
        return p >= b && p < b + size;
    };
    if (space && in(space, 339000))
        return 2000000 + static_cast<i64>(p - reinterpret_cast<std::uintptr_t>(space));
    if (mission && in(mission, 4096))
        return 3000000 + static_cast<i64>(p - reinterpret_cast<std::uintptr_t>(mission));
    return 1000000 +
           static_cast<i64>(p - reinterpret_cast<std::uintptr_t>(script));
}

// ------------------------------------------------------------------
// Case 1: CRunningScript core helpers (no mission/opcode state).
// ------------------------------------------------------------------
using InitFn = void (*)(void*);
using ListFn = void (*)(void*, void**);
using CompareFn = void (*)(void*, u8);
using UpdatePcFn = void (*)(void*, i32);
using BoolFn = bool (*)(void*);
using IsPedDeadFn = bool (*)(void*, void*);
using CorrectModelFn = void (*)(void*, i32, i32*);
using ValidCopFn = bool (*)(void*, u32, i32, i32, i32, i32, i32);
using ValidPedFn = bool (*)(void*, u32, i32, i32, i32);

} // namespace

DT_TEST(scripting, running_script_core,
        "_ZN14CRunningScript4InitEv",
        "_ZN14CRunningScript15AddScriptToListEPPS_",
        "_ZN14CRunningScript20RemoveScriptFromListEPPS_",
        "_ZN14CRunningScript17UpdateCompareFlagEh",
        "_ZN14CRunningScript8UpdatePCEi",
        "_ZN14CRunningScript21CanAllowMissionReplayEv",
        "_ZN14CRunningScript9IsPedDeadEP4CPed",
        "_ZN14CRunningScript46GetCorrectPedModelIndexForEmergencyServiceTypeEiPi",
        "_ZN14CRunningScript21ThisIsAValidRandomCopEjiiiii",
        "_ZN14CRunningScript21ThisIsAValidRandomPedEjiii") {
    InitFn oInit, rInit;
    ListFn oAdd, rAdd, oRemove, rRemove;
    CompareFn oCmp, rCmp;
    UpdatePcFn oPc, rPc;
    BoolFn oReplay, rReplay;
    IsPedDeadFn oDead, rDead;
    CorrectModelFn oCorrect, rCorrect;
    ValidCopFn oCop, rCop;
    ValidPedFn oPed, rPed;
    if (!c.pair("_ZN14CRunningScript4InitEv", oInit, rInit)) return;
    if (!c.pair("_ZN14CRunningScript15AddScriptToListEPPS_", oAdd, rAdd)) return;
    if (!c.pair("_ZN14CRunningScript20RemoveScriptFromListEPPS_", oRemove, rRemove)) return;
    if (!c.pair("_ZN14CRunningScript17UpdateCompareFlagEh", oCmp, rCmp)) return;
    if (!c.pair("_ZN14CRunningScript8UpdatePCEi", oPc, rPc)) return;
    if (!c.pair("_ZN14CRunningScript21CanAllowMissionReplayEv", oReplay, rReplay)) return;
    if (!c.pair("_ZN14CRunningScript9IsPedDeadEP4CPed", oDead, rDead)) return;
    if (!c.pair("_ZN14CRunningScript46GetCorrectPedModelIndexForEmergencyServiceTypeEiPi",
                oCorrect, rCorrect)) return;
    if (!c.pair("_ZN14CRunningScript21ThisIsAValidRandomCopEjiiiii", oCop, rCop)) return;
    if (!c.pair("_ZN14CRunningScript21ThisIsAValidRandomPedEjiii", oPed, rPed)) return;

    ScriptBuf a, b;

    // Init: whole 0x130 compared, incl. bytes Init must leave alone
    // (ScriptName[7], pads) under several prefills.
    for (unsigned seed = 0; seed < 4; ++seed) {
        Prefill(&a, kScriptSize, seed);
        Prefill(&b, kScriptSize, seed);
        oInit(&a);
        rInit(&b);
        c.expectMem(&a, &b, kScriptSize, "CRunningScript::Init");
    }

    // Add/RemoveScriptFromList: same node buffers reused per side,
    // topology recorded as indices after every step.
    {
        ScriptBuf nodes[4];
        auto runList = [&](ListFn add, ListFn remove, i64* log) {
            for (auto& n : nodes) Prefill(&n, kScriptSize, 7);
            void* head = nullptr;
            int w = 0;
            auto snap = [&]() {
                auto idx = [&](void* p) -> i64 {
                    if (!p) return -1;
                    return (static_cast<u8*>(p) - nodes[0].b) / kScriptSize;
                };
                log[w++] = idx(head);
                for (auto& n : nodes) {
                    log[w++] = idx(At<void*>(&n, 0x00));
                    log[w++] = idx(At<void*>(&n, 0x08));
                }
            };
            snap();
            add(&nodes[0], &head); snap();
            add(&nodes[1], &head); snap();
            add(&nodes[2], &head); snap();
            add(&nodes[3], &head); snap();
            remove(&nodes[1], &head); snap(); // middle
            remove(&nodes[3], &head); snap(); // head
            remove(&nodes[0], &head); snap(); // tail
            remove(&nodes[2], &head); snap(); // last one
            add(&nodes[2], &head); snap();    // re-add after removal
            add(&nodes[0], &head); snap();
            return w;
        };
        i64 logO[128], logR[128];
        int nO = runList(oAdd, oRemove, logO);
        int nR = runList(rAdd, rRemove, logR);
        c.expectEq(nO, nR, "script list log length");
        c.expectMem(logO, logR, sizeof(i64) * nO, "Add/RemoveScriptFromList topology");
    }

    // UpdateCompareFlag: full sweep of the AndOrState bands
    // (0, 1..8 AND, 9..20 no-op, 21..28 OR, >28 no-op) x NotFor x
    // CmpFlag x result, plus random states.
    {
        const u16 states[] = {0, 1, 2, 7, 8, 9, 15, 20, 21, 22, 27, 28, 29, 100, 65535};
        const u8 bytes[] = {0, 1, 2, 0x80, 0xFF};
        for (u16 st : states)
            for (u8 notFor : bytes)
                for (u8 cmp : bytes)
                    for (u8 res : bytes) {
                        Prefill(&a, kScriptSize, 3);
                        Prefill(&b, kScriptSize, 3);
                        for (ScriptBuf* s : {&a, &b}) {
                            At<u16>(s, kAndOrOff) = st;
                            At<u8>(s, kNotForOff) = notFor;
                            At<u8>(s, kCmpOff) = cmp;
                        }
                        oCmp(&a, res);
                        rCmp(&b, res);
                        c.expectMem(&a, &b, kScriptSize, "UpdateCompareFlag sweep");
                    }
        for (int i = 0; i < 2000; ++i) {
            u16 st = static_cast<u16>(c.irand(0, 65535));
            u8 notFor = static_cast<u8>(c.irand(0, 255));
            u8 cmp = static_cast<u8>(c.irand(0, 255));
            u8 res = static_cast<u8>(c.irand(0, 255));
            Prefill(&a, kScriptSize, 3);
            Prefill(&b, kScriptSize, 3);
            for (ScriptBuf* s : {&a, &b}) {
                At<u16>(s, kAndOrOff) = st;
                At<u8>(s, kNotForOff) = notFor;
                At<u8>(s, kCmpOff) = cmp;
            }
            oCmp(&a, res);
            rCmp(&b, res);
            c.expectMem(&a, &b, kScriptSize, "UpdateCompareFlag random");
        }
    }

    // UpdatePC: >=0 is ScriptSpace-relative (per-side base), <0 is
    // BaseAddress-relative. Compare normalised, never dereferenced.
    {
        u8 *oSpace, *rSpace;
        if (!DataPair(c, "_ZN11CTheScripts11ScriptSpaceE", oSpace, rSpace)) return;
        const i32 offsets[] = {0, 1, 4, 100, 100000, 338999, -1, -4, -100, -100000};
        for (i32 off : offsets) {
            Prefill(&a, kScriptSize, 5);
            Prefill(&b, kScriptSize, 5);
            At<void*>(&a, kBaseOff) = a.b;
            At<void*>(&b, kBaseOff) = b.b;
            oPc(&a, off);
            rPc(&b, off);
            i64 na = NormPtr(At<void*>(&a, kPcOff), &a, oSpace, nullptr);
            i64 nb = NormPtr(At<void*>(&b, kPcOff), &b, rSpace, nullptr);
            c.expectEq(na, nb, "UpdatePC normalised PC");
        }
    }

    // CanAllowMissionReplay: shared globals (see header note), the
    // "desert5" name quirk, name field exactly 8 bytes (base pointer
    // bytes after it are zeroed so strcmp terminates deterministically).
    {
        i32* allow = c.orig<i32*>("AllowMissionReplay");
        i32* setting = c.orig<i32*>("missionReplaySetting");
        c.check(allow && setting, "mission replay globals resolve");
        if (!allow || !setting) return;
        const char* names[] = {"desert5", "desert", "noname", "", "DESERT5", "desert55"};
        const i32 vals[] = {0, 1, -1, 42};
        for (const char* name : names)
            for (i32 av : vals)
                for (i32 sv : vals) {
                    *allow = av;
                    *setting = sv;
                    Prefill(&a, kScriptSize, 9);
                    Prefill(&b, kScriptSize, 9);
                    for (ScriptBuf* s : {&a, &b}) {
                        std::memset(s->b + kNameOff, 0, 8);
                        std::memcpy(s->b + kNameOff, name, std::strlen(name));
                        At<void*>(s, kBaseOff) = nullptr;
                    }
                    c.expectEq(oReplay(&a) ? 1 : 0, rReplay(&b) ? 1 : 0,
                               "CanAllowMissionReplay");
                }
    }

    // IsPedDead: pure state-word test at ped+0x54C.
    {
        alignas(16) u8 ped[0x600];
        const u32 states[] = {0, 1, 0x35, 0x36, 0x37, 0x38, 0x39, 0x54,
                              0xFFFFFF36u, 0xFFFFFF38u, 0xFFFFFFFFu};
        for (u32 st : states) {
            Prefill(ped, sizeof ped, 4);
            At<u32>(ped, 0x54C) = st;
            c.expectEq(oDead(&a, ped) ? 1 : 0, rDead(&a, ped) ? 1 : 0, "IsPedDead edge");
        }
        for (int i = 0; i < 2000; ++i) {
            At<u32>(ped, 0x54C) = static_cast<u32>(c.irand(0, 0x7FFFFFFF)) |
                                  (c.irand(0, 1) ? 0x80000000u : 0u);
            c.expectEq(oDead(&a, ped) ? 1 : 0, rDead(&a, ped) ? 1 : 0, "IsPedDead random");
        }
    }

    // GetCorrectPedModelIndexForEmergencyServiceType: only type 6 acts.
    {
        const i32 types[] = {-1, 0, 5, 6, 7, 100};
        for (i32 type : types)
            for (i32 model = 275; model <= 292; ++model) {
                i32 ma = model, mb = model;
                oCorrect(&a, type, &ma);
                rCorrect(&a, type, &mb);
                c.expectEq(ma, mb, "GetCorrectPedModelIndexForEmergencyServiceType");
            }
    }

    // ThisIsAValidRandomCop / Ped: model/type dispatch over flag args.
    {
        for (u32 model = 275; model <= 292; ++model)
            for (int bits = 0; bits < 32; ++bits) {
                i32 v[5];
                for (int i = 0; i < 5; ++i) v[i] = (bits >> i) & 1 ? (i + 1) : 0;
                c.expectEq(oCop(&a, model, v[0], v[1], v[2], v[3], v[4]) ? 1 : 0,
                           rCop(&a, model, v[0], v[1], v[2], v[3], v[4]) ? 1 : 0,
                           "ThisIsAValidRandomCop");
            }
        const u32 copModels[] = {0, 283, 0xFFFFFFFFu, 1000000u};
        for (u32 model : copModels)
            c.expectEq(oCop(&a, model, 1, 1, 1, 1, 1) ? 1 : 0,
                       rCop(&a, model, 1, 1, 1, 1, 1) ? 1 : 0,
                       "ThisIsAValidRandomCop edge model");
        for (u32 type = 0; type <= 30; ++type)
            for (int bits = 0; bits < 8; ++bits) {
                i32 x = bits & 1 ? -3 : 0, y = bits & 2 ? 7 : 0, z = bits & 4 ? 1 : 0;
                c.expectEq(oPed(&a, type, x, y, z) ? 1 : 0,
                           rPed(&a, type, x, y, z) ? 1 : 0,
                           "ThisIsAValidRandomPed");
            }
        const u32 pedTypes[] = {100u, 0xFFFFFFFFu, 0x80000000u};
        for (u32 type : pedTypes)
            c.expectEq(oPed(&a, type, 1, 1, 1) ? 1 : 0, rPed(&a, type, 1, 1, 1) ? 1 : 0,
                       "ThisIsAValidRandomPed edge type");
        for (int i = 0; i < 1000; ++i) {
            u32 model = static_cast<u32>(c.irand(0, 600));
            i32 v[5];
            for (int& x : v) x = c.irand(-2, 2);
            c.expectEq(oCop(&a, model, v[0], v[1], v[2], v[3], v[4]) ? 1 : 0,
                       rCop(&a, model, v[0], v[1], v[2], v[3], v[4]) ? 1 : 0,
                       "ThisIsAValidRandomCop random");
            u32 type = static_cast<u32>(c.irand(0, 40));
            c.expectEq(oPed(&a, type, v[0], v[1], v[2]) ? 1 : 0,
                       rPed(&a, type, v[0], v[1], v[2]) ? 1 : 0,
                       "ThisIsAValidRandomPed random");
        }
    }
}

// ------------------------------------------------------------------
// Case 2: CRunningScript parameter helpers. Operand bytecode is
// crafted per type; it is read, never executed as opcodes.
// ------------------------------------------------------------------
namespace {

using PtrLocalFn = i32* (*)(void*, u32);
using PtrLocalArrFn = i32* (*)(void*, u32, u16, u8);
using ReadArrInfoFn = void (*)(void*, i32, u16*, i32*);
using CollectFn = void (*)(void*, i16);
using CollectNextFn = i32 (*)(void*);
using ReadNewFn = void (*)(void*, void*);
using GetGlobalIdxFn = u16 (*)(void*);
using PtrScriptVarFn = i32* (*)(void*, u8);
using ReadLabelFn = void (*)(void*, char*, u8);

struct Code {
    u8 b[512];
    int n = 0;
    // r6 params_9 crash: stale bytes past the operand
    // sequence were read as the next operand type by
    // CollectNext after Collect consumed the sequence.
    void Reset() { n = 0; std::memset(b, 0, sizeof b); }
    void U8(int v) { b[n++] = static_cast<u8>(v); }
    void U16(int v) {
        u16 x = static_cast<u16>(v);
        std::memcpy(b + n, &x, 2);
        n += 2;
    }
    void I32(i32 v) {
        std::memcpy(b + n, &v, 4);
        n += 4;
    }
    void Bits(u32 v) {
        std::memcpy(b + n, &v, 4);
        n += 4;
    }
    void Bytes(const void* p, int len) {
        std::memcpy(b + n, p, len);
        n += len;
    }
};
// Operand encodings (type byte first), per RunningScript.cpp.
void OpInt(Code& c, i32 v) { c.U8(1); c.I32(v); }
void OpGlobal(Code& c, int off) { c.U8(2); c.U16(off); }
void OpLocal(Code& c, int idx) { c.U8(3); c.U16(idx); }
void OpI8(Code& c, int v) { c.U8(4); c.U8(v); }
void OpI16(Code& c, int v) { c.U8(5); c.U16(v); }
void OpFloatBits(Code& c, u32 bits) { c.U8(6); c.Bits(bits); }
// Array operand: var is a global byte offset when size < 0, else a
// local index (ArrayIndexValue asymmetry in the original).
void OpGlobalArr(Code& c, int base, int var, int size) {
    c.U8(7); c.U16(base); c.U16(var); c.U16(size);
}
void OpLocalArr(Code& c, int base, int var, int size) {
    c.U8(8); c.U16(base); c.U16(var); c.U16(size);
}

struct Seed {
    i32 locals[42];
    i32 params[16];
    i32 mission[64];
    struct G { int off; i32 v; };
    G globals[16];
    int nglobals = 0;
    u8 onlyMission = 0;
    Seed() {
        for (int i = 0; i < 42; ++i) locals[i] = 1000 + i * 7;
        for (int i = 0; i < 16; ++i) params[i] = 0x11110000 + i;
        for (int i = 0; i < 64; ++i) mission[i] = 7000 + i;
    }
    void Global(int off, i32 v) { globals[nglobals++] = {off, v}; }
};

void SeedGlobals(u8* space, u8* mission, const Seed& seed) {
    Prefill(space, 8192, 1);
    for (int k = 0; k < 512; ++k) Put32(space + k * 4, 5000 + k);
    std::memcpy(space + 3000, "GLOBAL16LABEL\0\0\0", 16);
    for (int i = 0; i < 4; ++i) {
        char s[8] = {'G', 'A', 'R', 'R', static_cast<char>('0' + i), 0, 0, 0};
        std::memcpy(space + 3100 + i * 8, s, 8);
        char t[16] = {};
        std::snprintf(t, sizeof t, "GARR16_%d", i);
        std::memcpy(space + 3200 + i * 16, t, 16);
    }
    for (int i = 0; i < seed.nglobals; ++i)
        Put32(space + seed.globals[i].off, seed.globals[i].v);
    Prefill(mission, 4096, 2);
    for (int i = 0; i < 256; ++i) Put32(mission + i * 4, 7000 + i);
    for (int i = 0; i < 64; ++i) Put32(mission + i * 4, seed.mission[i]);
    std::memcpy(mission + 160, "MISSION16LABEL\0\0", 16);
}

struct Snapshot {
    ScriptBuf script;
    ScriptBuf target;
    // 512: ReadTextLabelFromScript type 14 zero-pads up to
    // `length` (tested to 255) on both sides (quirk); a 64-byte
    // out overflowed the adapter stack and crashed the case.
    u8 out[512];
    i32 params[16];
    u8 space[8192];
    u8 mission[4096];
    i64 result = 0;
};

} // namespace

namespace {
void case_running_script_params_upto(dt::Ctx& c, int upto, int from = 1) {
    PtrLocalFn oPtrLocal, rPtrLocal;
    PtrLocalArrFn oPtrLocalArr, rPtrLocalArr;
    ReadArrInfoFn oArrInfo, rArrInfo;
    CollectFn oCollect, rCollect, oStore, rStore;
    CollectNextFn oNext, rNext;
    ReadNewFn oReadNew, rReadNew;
    GetGlobalIdxFn oGlobalIdx, rGlobalIdx;
    PtrScriptVarFn oPtrVar, rPtrVar;
    ReadLabelFn oLabel, rLabel;
    if (!c.pair("_ZN14CRunningScript25GetPointerToLocalVariableEj", oPtrLocal, rPtrLocal)) return;
    if (!c.pair("_ZN14CRunningScript29GetPointerToLocalArrayElementEjth", oPtrLocalArr, rPtrLocalArr)) return;
    if (!c.pair("_ZN14CRunningScript20ReadArrayInformationEiPtPi", oArrInfo, rArrInfo)) return;
    if (!c.pair("_ZN14CRunningScript17CollectParametersEs", oCollect, rCollect)) return;
    if (!c.pair("_ZN14CRunningScript39CollectNextParameterWithoutIncreasingPCEv", oNext, rNext)) return;
    if (!c.pair("_ZN14CRunningScript15StoreParametersEs", oStore, rStore)) return;
    if (!c.pair("_ZN14CRunningScript35ReadParametersForNewlyStartedScriptEPS_", oReadNew, rReadNew)) return;
    if (!c.pair("_ZN14CRunningScript24GetIndexOfGlobalVariableEv", oGlobalIdx, rGlobalIdx)) return;
    if (!c.pair("_ZN14CRunningScript26GetPointerToScriptVariableEh", oPtrVar, rPtrVar)) return;
    if (!c.pair("_ZN14CRunningScript23ReadTextLabelFromScriptEPch", oLabel, rLabel)) return;

    u8 *oSpace, *rSpace, *oMission, *rMission;
    if (!DataPair(c, "_ZN11CTheScripts11ScriptSpaceE", oSpace, rSpace)) return;
    if (!DataPair(c, "_ZN11CTheScripts31LocalVariablesForCurrentMissionE",
                  oMission, rMission)) return;
    i32* params = c.orig<i32*>("ScriptParams"); // shared, see header note
    c.check(params != nullptr, "ScriptParams resolves");
    if (!params) return;

    Code code;
    Seed seed;

    // Run op(side, script, target, out) on orig then rev from an
    // identical seed; compare script/target/out/params/ScriptSpace
    // head/mission locals and the normalised result.
    auto runBoth = [&](const char* what, auto&& op) {
        Snapshot snap[2];
        for (int side = 0; side < 2; ++side) {
            u8* space = side ? rSpace : oSpace;
            u8* mission = side ? rMission : oMission;
            SeedGlobals(space, mission, seed);
            ScriptBuf script, target;
            u8 out[512]; // see Snapshot::out
            Prefill(&script, kScriptSize, 6);
            Prefill(&target, kScriptSize, 8);
            Prefill(out, sizeof out, 10);
            for (int i = 0; i < 42; ++i) {
                Put32(script.b + kLocalsOff + i * 4, seed.locals[i]);
                Put32(target.b + kLocalsOff + i * 4, 2000 + i);
            }
            std::memcpy(script.b + kLocalsOff + 40, "LOCAL16LABEL\0\0\0\0", 16);
            At<void*>(&script, kBaseOff) = code.b;
            At<void*>(&script, kPcOff) = code.b;
            At<u8>(&script, kOnlyMissionOff) = seed.onlyMission;
            for (int i = 0; i < 16; ++i) params[i] = seed.params[i];
            snap[side].result = op(side, script, target, out, space, mission);
            snap[side].script = script;
            snap[side].target = target;
            std::memcpy(snap[side].out, out, sizeof out);
            std::memcpy(snap[side].params, params, sizeof snap[side].params);
            std::memcpy(snap[side].space, space, sizeof snap[side].space);
            std::memcpy(snap[side].mission, mission, sizeof snap[side].mission);
        }
        c.expectEq(snap[0].result, snap[1].result, what);
        c.expectMem(&snap[0].script, &snap[1].script, kScriptSize, what);
        c.expectMem(&snap[0].target, &snap[1].target, kScriptSize, what);
        c.expectMem(snap[0].out, snap[1].out, sizeof snap[0].out, what);
        c.expectMem(snap[0].params, snap[1].params, sizeof snap[0].params, what);
        c.expectMem(snap[0].space, snap[1].space, sizeof snap[0].space, what);
        c.expectMem(snap[0].mission, snap[1].mission, sizeof snap[0].mission, what);
    };

    // Segment-only mode (r4: params_7 crash isolated to label
    // vs random; earlier segments already pass in own cases).
    if (from == 2) goto seg2;
    if (from == 3) goto seg3;
    if (from == 4) goto seg4;
    if (from == 5) goto seg5;
    if (from == 6) goto seg6;
    if (from == 7) goto seg7;
    if (from == 8) goto seg8;
    if (upto < 1) return; // split checkpoint
    // GetPointerToLocalVariable / ArrayElement (pointer arithmetic
    // only; mission flag selects the shared mission locals).
    for (int only = 0; only <= 1; ++only) {
        seed = Seed();
        seed.onlyMission = static_cast<u8>(only);
        const u32 idxs[] = {0, 1, 41, 42, 100, 500};
        for (u32 idx : idxs)
            runBoth("GetPointerToLocalVariable",
                    [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8* space, u8* mission) {
                        i32* p = (side ? rPtrLocal : oPtrLocal)(&s, idx);
                        return NormPtr(p, &s, space, mission);
                    });
        struct Arr { u32 base; u16 index; u8 size; };
        const Arr arrs[] = {{0, 0, 1}, {10, 3, 2}, {5, 7, 4}, {40, 10, 1},
                            {0, 100, 4}, {3, 0, 0}, {3, 5, 0}};
        for (Arr a : arrs)
            runBoth("GetPointerToLocalArrayElement",
                    [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8* space, u8* mission) {
                        i32* p = (side ? rPtrLocalArr : oPtrLocalArr)(&s, a.base, a.index, a.size);
                        return NormPtr(p, &s, space, mission);
                    });
    }

    // ReadArrayInformation: PC at [u16 base][u16 var][i16 size].
    for (int advance : {0, 1, 2, -1})
        for (int size : {4, -4, 0, -32768, 32767}) {
            seed = Seed();
            seed.locals[2] = -12345;
            seed.Global(64, 6789);
            code.Reset();
            code.U16(777);
            code.U16(size < 0 ? 64 : 2);
            code.U16(size);
            runBoth("ReadArrayInformation",
                    [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                        u16 base = 0xBEEF;
                        i32 index = 0x12345678;
                        (side ? rArrInfo : oArrInfo)(&s, advance, &base, &index);
                        return (static_cast<i64>(base) << 32) |
                               static_cast<u32>(index);
                    });
        }

    // CollectNextParameterWithoutIncreasingPC: every operand type,
  seg2:
    if (upto < 2) return; // split checkpoint
    // unknown types (-1, PC restored), float bit patterns, array
    // index sources and truncations.
    {
        auto nextCase = [&](const char* what) {
            runBoth(what, [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                return (side ? rNext : oNext)(&s);
            });
        };
        seed = Seed();
        seed.locals[2] = 3;
        seed.Global(64, 2);
        code.Reset(); OpInt(code, -2147483647 - 1); nextCase("CollectNext int32 min");
        code.Reset(); OpInt(code, 2147483647); nextCase("CollectNext int32 max");
        code.Reset(); OpGlobal(code, 128); nextCase("CollectNext global");
        code.Reset(); OpLocal(code, 5); nextCase("CollectNext local");
        code.Reset(); OpLocal(code, 41); nextCase("CollectNext local timer");
        code.Reset(); OpI8(code, -128); nextCase("CollectNext int8 min");
        code.Reset(); OpI8(code, 127); nextCase("CollectNext int8 max");
        code.Reset(); OpI16(code, -32768); nextCase("CollectNext int16 min");
        code.Reset(); OpI16(code, 32767); nextCase("CollectNext int16 max");
        for (u32 bits : {0u, 0x80000000u, 0x3F800000u, 0x7F800000u,
                         0xFF800000u, 0x7FC00000u, 0x00000001u}) {
            code.Reset(); OpFloatBits(code, bits); nextCase("CollectNext float bits");
        }
        code.Reset(); OpGlobalArr(code, 200, 2, 4); nextCase("CollectNext global arr local idx");
        code.Reset(); OpGlobalArr(code, 200, 64, -4); nextCase("CollectNext global arr global idx");
        code.Reset(); OpLocalArr(code, 20, 2, 4); nextCase("CollectNext local arr local idx");
        code.Reset(); OpLocalArr(code, 20, 64, -4); nextCase("CollectNext local arr global idx");
        for (int type : {0, 9, 20, 127, 128, 255}) {
            code.Reset(); code.U8(type); code.I32(0x11223344);
            nextCase("CollectNext unknown type");
        }
        // Local-array index truncates to uint16; global-array does not.
        seed = Seed();
        seed.locals[2] = 0x10002;
        code.Reset(); OpLocalArr(code, 20, 2, 4); nextCase("CollectNext local arr idx trunc");
        seed = Seed();
        seed.Global(64, -1);
        code.Reset(); OpGlobalArr(code, 200, 64, -4); nextCase("CollectNext global arr idx -1");
        seed = Seed();
        seed.onlyMission = 1;
        seed.mission[5] = -999;
        code.Reset(); OpLocal(code, 5); nextCase("CollectNext mission local");
        code.Reset(); OpLocalArr(code, 20, 2, 4);
        seed.mission[2] = 3;
        nextCase("CollectNext mission local arr");
    }

  seg3:
    if (upto < 3) return; // split checkpoint
    // CollectParameters: mixed sequence, unknown operand leaves its
    // ScriptParams slot untouched, count 0, mission locals.
    {
        seed = Seed();
        seed.locals[2] = 3;
        seed.Global(64, 2);
        code.Reset();
        OpInt(code, 111); OpGlobal(code, 128); OpLocal(code, 5);
        OpI8(code, -7); OpFloatBits(code, 0x40490FDB); OpGlobalArr(code, 200, 2, 4);
        runBoth("CollectParameters mixed",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rCollect : oCollect)(&s, 6);
                    return 0;
                });
        code.Reset();
        OpInt(code, 1); code.U8(99); OpInt(code, 3);
        runBoth("CollectParameters unknown middle",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rCollect : oCollect)(&s, 3);
                    return 0;
                });
        runBoth("CollectParameters count 0",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rCollect : oCollect)(&s, 0);
                    return 0;
                });
        seed.onlyMission = 1;
        seed.mission[5] = 4242;
        code.Reset(); OpLocal(code, 5); OpInt(code, 9);
        runBoth("CollectParameters mission locals",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rCollect : oCollect)(&s, 2);
                    return 0;
                });
    }

    // StoreParameters: only types 2/3/7/8 store; count < 1 is a no-op.
    {
        seed = Seed();
        seed.locals[2] = 3;
        seed.Global(64, 2);
        for (int i = 0; i < 16; ++i) seed.params[i] = 9000 + i;
        code.Reset();
        OpGlobal(code, 128); OpLocal(code, 5); OpGlobalArr(code, 200, 2, 4);
        OpLocalArr(code, 20, 2, 4); code.U8(99); OpGlobal(code, 132);
        runBoth("StoreParameters mixed",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rStore : oStore)(&s, 6);
                    return 0;
                });
        for (i16 count : {static_cast<i16>(0), static_cast<i16>(-1),
                          static_cast<i16>(-32768)}) {
            code.Reset(); OpGlobal(code, 128);
            runBoth("StoreParameters count < 1",
                    [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                        (side ? rStore : oStore)(&s, count);
                        return 0;
                    });
        }
        seed.onlyMission = 1;
        code.Reset(); OpLocal(code, 5); OpLocalArr(code, 20, 2, 4);
        seed.mission[2] = 3;
        runBoth("StoreParameters mission locals",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rStore : oStore)(&s, 2);
                    return 0;
                });
    }

  seg4:
    if (upto < 4) return; // split checkpoint
    // ReadParametersForNewlyStartedScript: 0-terminated operands into
    // the target's Locals directly. Unknown types are avoided: the
    // original writes an uninitialised register there (BELUM TERBUKTI).
    {
        seed = Seed();
        seed.locals[2] = 3;
        seed.Global(64, 2);
        code.Reset(); code.U8(0);
        runBoth("ReadParametersForNewlyStartedScript empty",
                [&](int side, ScriptBuf& s, ScriptBuf& t, u8*, u8*, u8*) -> i64 {
                    (side ? rReadNew : oReadNew)(&s, &t);
                    return 0;
                });
        code.Reset();
        OpInt(code, -5); OpGlobal(code, 128); OpLocal(code, 5);
        OpFloatBits(code, 0xC0200000); OpLocalArr(code, 20, 2, 4); code.U8(0);
        runBoth("ReadParametersForNewlyStartedScript mixed",
                [&](int side, ScriptBuf& s, ScriptBuf& t, u8*, u8*, u8*) -> i64 {
                    (side ? rReadNew : oReadNew)(&s, &t);
                    return 0;
                });
        seed.onlyMission = 1;
        seed.mission[5] = 31337;
        code.Reset(); OpLocal(code, 5); code.U8(0);
        runBoth("ReadParametersForNewlyStartedScript mission source",
                [&](int side, ScriptBuf& s, ScriptBuf& t, u8*, u8*, u8*) -> i64 {
                    (side ? rReadNew : oReadNew)(&s, &t);
                    return 0;
                });
    }

    // GetIndexOfGlobalVariable: type 2, type 7, quirk return for rest.
    {
        seed = Seed();
        seed.locals[2] = 3;
        seed.Global(64, 2);
        auto idxCase = [&](const char* what) {
            runBoth(what, [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                return (side ? rGlobalIdx : oGlobalIdx)(&s);
            });
        };
        code.Reset(); OpGlobal(code, 1234); idxCase("GetIndexOfGlobalVariable global");
        code.Reset(); OpGlobalArr(code, 200, 2, 4); idxCase("GetIndexOfGlobalVariable arr local idx");
        code.Reset(); OpGlobalArr(code, 200, 64, -4); idxCase("GetIndexOfGlobalVariable arr global idx");
        code.Reset(); OpGlobalArr(code, 65000, 2, 4); idxCase("GetIndexOfGlobalVariable arr wrap");
        for (int type : {0, 1, 3, 9, 127, 128, 255}) {
            code.Reset(); code.U8(type); code.I32(0);
            idxCase("GetIndexOfGlobalVariable other type");
        }
    }

  seg5:
    if (upto < 5) return; // split checkpoint
    // GetPointerToScriptVariable: string/array type families and the
    // Locals[0] fallback; the argument is unused in the original.
    {
        seed = Seed();
        seed.locals[2] = 3;
        seed.Global(64, 2);
        auto ptrCase = [&](int type, const char* what) {
            for (u8 arg : {static_cast<u8>(0), static_cast<u8>(1),
                           static_cast<u8>(255)}) {
                runBoth(what,
                        [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8* space, u8* mission) {
                            i32* p = (side ? rPtrVar : oPtrVar)(&s, arg);
                            return NormPtr(p, &s, space, mission);
                        });
            }
            (void)type;
        };
        for (int type : {2, 10, 16}) {
            code.Reset(); code.U8(type); code.U16(3000);
            ptrCase(type, "GetPointerToScriptVariable global");
        }
        for (int type : {3, 11, 17}) {
            code.Reset(); code.U8(type); code.U16(10);
            ptrCase(type, "GetPointerToScriptVariable local");
        }
        for (int type : {7, 12, 18}) {
            code.Reset(); code.U8(type); code.U16(1000); code.U16(2); code.U16(4);
            ptrCase(type, "GetPointerToScriptVariable global arr");
            code.Reset(); code.U8(type); code.U16(1000); code.U16(64); code.U16(-4);
            ptrCase(type, "GetPointerToScriptVariable global arr global idx");
        }
        for (int type : {8, 13, 19}) {
            code.Reset(); code.U8(type); code.U16(10); code.U16(2); code.U16(4);
            ptrCase(type, "GetPointerToScriptVariable local arr");
        }
        for (int type : {0, 1, 9, 20, 255}) {
            code.Reset(); code.U8(type); code.I32(0);
            ptrCase(type, "GetPointerToScriptVariable fallback");
        }
        // Type 19 offset: (index & 0xFFFF) << 2 (ubfiz, 18 bits).
        seed = Seed();
        seed.locals[2] = 0x4001;
        code.Reset(); code.U8(19); code.U16(10); code.U16(2); code.U16(4);
        ptrCase(19, "GetPointerToScriptVariable type19 trunc");
        seed.onlyMission = 1;
        seed.mission[2] = 3;
        code.Reset(); code.U8(3); code.U16(10);
        ptrCase(3, "GetPointerToScriptVariable mission local");
    }

  seg6:
    if (upto < 6) return; // split checkpoint
    // ReadTextLabelFromScript: literal/global/local/array string
    // types, length clamping, zero padding, untouched default.
    {
        seed = Seed();
        seed.locals[2] = 2;
        seed.Global(64, 1);
        auto labelCase = [&](u8 length, const char* what) {
            runBoth(what,
                    [&](int side, ScriptBuf& s, ScriptBuf&, u8* out, u8*, u8*) -> i64 {
                        (side ? rLabel : oLabel)(&s, reinterpret_cast<char*>(out), length);
                        return 0;
                    });
        };
        const u8 lengths[] = {0, 1, 8, 15, 16, 17, 32, 255};
        for (u8 len : lengths) {
            code.Reset(); code.U8(9); code.Bytes("LITERAL8", 8);
            labelCase(len, "ReadTextLabel literal8");
            code.Reset(); code.U8(10); code.U16(3000);
            labelCase(len, "ReadTextLabel global8");
            code.Reset(); code.U8(11); code.U16(10);
            labelCase(len, "ReadTextLabel local8");
            code.Reset(); code.U8(16); code.U16(3000);
            labelCase(len, "ReadTextLabel global clamped");
            code.Reset(); code.U8(17); code.U16(10);
            labelCase(len, "ReadTextLabel local clamped");
            code.Reset(); code.U8(15); code.Bytes("FIXED16LABEL\0\0\0\0", 16);
            labelCase(len, "ReadTextLabel fixed16");
        }
    }
  seg7:
    if (upto < 7) return; // split checkpoint (label arrays)
    {
        seed = Seed();
        seed.locals[2] = 2;
        seed.Global(64, 1);
        auto labelCase = [&](u8 length, const char* what) {
            runBoth(what,
                    [&](int side, ScriptBuf& s, ScriptBuf&, u8* out, u8*, u8*) -> i64 {
                        (side ? rLabel : oLabel)(&s, reinterpret_cast<char*>(out), length);
                        return 0;
                    });
        };
        const u8 lengths[] = {0, 1, 8, 15, 16, 17, 32, 255};
        for (u8 len : lengths) {
            code.Reset(); code.U8(12); code.U16(3100); code.U16(2); code.U16(4);
            labelCase(len, "ReadTextLabel global arr8");
            code.Reset(); code.U8(18); code.U16(3200); code.U16(64); code.U16(-4);
            labelCase(len, "ReadTextLabel global arr16 global idx");
            code.Reset(); code.U8(13); code.U16(6); code.U16(2); code.U16(4);
            labelCase(len, "ReadTextLabel local arr8");
            code.Reset(); code.U8(19); code.U16(2); code.U16(2); code.U16(4);
            labelCase(len, "ReadTextLabel local arr16");
        }
        for (int litLen : {0, 1, 5, 16})
            for (u8 len : {static_cast<u8>(0), static_cast<u8>(3),
                           static_cast<u8>(8), static_cast<u8>(16),
                           static_cast<u8>(32)}) {
                code.Reset(); code.U8(14); code.U8(litLen);
                code.Bytes("ABCDEFGHIJKLMNOP", litLen);
                labelCase(len, "ReadTextLabel length-prefixed");
            }
        for (int type : {0, 1, 20, 255}) {
            code.Reset(); code.U8(type); code.I32(0);
            labelCase(16, "ReadTextLabel default untouched");
        }
        seed.onlyMission = 1;
        code.Reset(); code.U8(17); code.U16(40);
        labelCase(16, "ReadTextLabel mission local");
    }

  seg8:
    if (upto < 8) return; // split checkpoint (random operands)
    // Random operand sequences: Collect, Store (store-safe types
    // only) and CollectNext. Unknown operand types are excluded
    // from the random Collect/Store sequences (r5 params_9
    // crash); they stay covered by the directed seg2/seg3 cases.
    // r7 params_9 crash: array var/size must stay paired --
    // size<0 reads the index from global byte offset var (64),
    // size>0 from local var (2); choosing them independently
    // read locals[64]/global[2] as the index and dereferenced
    // a wild slot.
    for (int iter = 0; iter < 300; ++iter) {
        seed = Seed();
        seed.locals[2] = c.irand(0, 5);
        seed.Global(64, c.irand(0, 5));
        seed.onlyMission = static_cast<u8>(c.irand(0, 1));
        if (seed.onlyMission) seed.mission[2] = seed.locals[2];
        for (int i = 0; i < 16; ++i) seed.params[i] = c.irand(-100000, 100000);
        int count = c.irand(1, 8);
        code.Reset();
        for (int i = 0; i < count; ++i) {
            switch (c.irand(0, 7)) {
            case 0: OpInt(code, c.irand(-1000000, 1000000)); break;
            case 1: OpGlobal(code, c.irand(0, 400) * 4); break;
            case 2: OpLocal(code, c.irand(0, 41)); break;
            case 3: OpI8(code, c.irand(-128, 127)); break;
            case 4: OpI16(code, c.irand(-32768, 32767)); break;
            case 5: OpFloatBits(code, static_cast<u32>(c.irand(0, 0x7FFFFFFF))); break;
            case 6: { bool g = c.irand(0, 1) != 0;
                      OpGlobalArr(code, c.irand(0, 400) * 4,
                                  g ? 64 : 2, g ? -4 : 4); } break;
            default: { bool g = c.irand(0, 1) != 0;
                       OpLocalArr(code, c.irand(0, 30),
                                  g ? 64 : 2, g ? -4 : 4); } break;
            }
        }
        runBoth("CollectParameters random",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rCollect : oCollect)(&s, static_cast<i16>(count));
                    return 0;
                });
        runBoth("CollectNext random",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    return (side ? rNext : oNext)(&s);
                });

        // Store targets must not overwrite the array-index
        // slots (local/mission 2, global byte 64): a stored
        // random param (+-100000) there makes a later array
        // operand in the same sequence dereference a wild
        // slot (r8 params_9 crash). Keep global targets at
        // >=128 and local targets at >=8 (array bases 8..30
        // plus index 0..5 stay clear of slot 2).
        code.Reset();
        for (int i = 0; i < count; ++i) {
            switch (c.irand(0, 3)) {
            case 0: OpGlobal(code, 128 + c.irand(0, 368) * 4); break;
            case 1: OpLocal(code, c.irand(8, 41)); break;
            case 2: { bool g = c.irand(0, 1) != 0;
                      OpGlobalArr(code, 128 + c.irand(0, 368) * 4,
                                  g ? 64 : 2, g ? -4 : 4); } break;
            default: { bool g = c.irand(0, 1) != 0;
                       OpLocalArr(code, c.irand(8, 30),
                                  g ? 64 : 2, g ? -4 : 4); } break;
            }
        }
        runBoth("StoreParameters random",
                [&](int side, ScriptBuf& s, ScriptBuf&, u8*, u8*, u8*) -> i64 {
                    (side ? rStore : oStore)(&s, static_cast<i16>(count));
                    return 0;
                });
    }
}
} // namespace

DT_TEST(scripting, running_script_params_2,
        "_ZN14CRunningScript25GetPointerToLocalVariableEj",
        "_ZN14CRunningScript29GetPointerToLocalArrayElementEjth",
        "_ZN14CRunningScript20ReadArrayInformationEiPtPi") {
    case_running_script_params_upto(c, 1);
}

DT_TEST(scripting, running_script_params_3,
        "_ZN14CRunningScript39CollectNextParameterWithoutIncreasingPCEv") {
    case_running_script_params_upto(c, 2, 2);
}

DT_TEST(scripting, running_script_params_4,
        "_ZN14CRunningScript17CollectParametersEs",
        "_ZN14CRunningScript15StoreParametersEs") {
    case_running_script_params_upto(c, 3, 3);
}

DT_TEST(scripting, running_script_params_5,
        "_ZN14CRunningScript35ReadParametersForNewlyStartedScriptEPS_",
        "_ZN14CRunningScript24GetIndexOfGlobalVariableEv") {
    case_running_script_params_upto(c, 4, 4);
}

DT_TEST(scripting, running_script_params_6,
        "_ZN14CRunningScript26GetPointerToScriptVariableEh") {
    case_running_script_params_upto(c, 5, 5);
}

DT_TEST(scripting, running_script_params_7,
        "_ZN14CRunningScript23ReadTextLabelFromScriptEPch") {
    case_running_script_params_upto(c, 6, 6);
}

DT_TEST(scripting, running_script_params_8,
        "_ZN14CRunningScript23ReadTextLabelFromScriptEPch") {
    case_running_script_params_upto(c, 7, 7);
}

DT_TEST(scripting, running_script_params_9,
        "_ZN14CRunningScript17CollectParametersEs",
        "_ZN14CRunningScript15StoreParametersEs",
        "_ZN14CRunningScript39CollectNextParameterWithoutIncreasingPCEv") {
    case_running_script_params_upto(c, 8, 8);
}

// ------------------------------------------------------------------
// Case 3: CTheScripts stateless helpers.
// ------------------------------------------------------------------
namespace {
using CheckVersionFn = bool (*)(unsigned long long, char*);
using CheckStreamedFn = bool (*)(void*, char*);
using VoidFn = void (*)();
using ScriptIndexFn = i32 (*)(void*);
using BoolStaticFn = bool (*)();
using MissionNameFn = char* (*)();
using VehicleStoppedFn = bool (*)(void*);
using DebugCubeFn = void (*)(float, float, float, float, float, float);
using DebugAngledCubeFn = void (*)(float, float, float, float, float,
                                    float, float, float, float, float);
using DebugLineFn = void (*)(float, float, float, float, float, float, u32, u32);
} // namespace

DT_TEST(scripting, thescripts_stateless,
        "_ZN11CTheScripts18CheckScriptVersionEyPc",
        "_ZN11CTheScripts26CheckStreamedScriptVersionEP8RwStreamPc",
        "_ZN11CTheScripts39WipeLocalVariableMemoryForMissionScriptEv",
        "_ZN11CTheScripts25GetScriptIndexFromPointerEP14CRunningScript",
        "_ZN11CTheScripts18IsPlayerOnAMissionEv",
        "_ZN11CTheScripts18CurrentMissionNameEv",
        "_ZN11CTheScripts16IsVehicleStoppedEP8CVehicle",
        "_ZN11CTheScripts13DrawDebugCubeEffffff",
        "_ZN11CTheScripts19DrawDebugAngledCubeEffffffffff",
        "_ZN11CTheScripts17ScriptDebugLine3DEffffffjj",
        "_ZN11CTheScripts25RenderTheScriptDebugLinesEv") {
    CheckVersionFn oCheck, rCheck;
    CheckStreamedFn oCheckStreamed, rCheckStreamed;
    VoidFn oWipe, rWipe, oRenderLines, rRenderLines;
    ScriptIndexFn oIndex, rIndex;
    BoolStaticFn oOnMission, rOnMission;
    MissionNameFn oMissionName, rMissionName;
    VehicleStoppedFn oVehStopped, rVehStopped;
    DebugCubeFn oCube, rCube;
    DebugAngledCubeFn oAngledCube, rAngledCube;
    DebugLineFn oLine, rLine;
    if (!c.pair("_ZN11CTheScripts18CheckScriptVersionEyPc", oCheck, rCheck)) return;
    if (!c.pair("_ZN11CTheScripts26CheckStreamedScriptVersionEP8RwStreamPc",
                oCheckStreamed, rCheckStreamed)) return;
    if (!c.pair("_ZN11CTheScripts39WipeLocalVariableMemoryForMissionScriptEv",
                oWipe, rWipe)) return;
    if (!c.pair("_ZN11CTheScripts25GetScriptIndexFromPointerEP14CRunningScript",
                oIndex, rIndex)) return;
    if (!c.pair("_ZN11CTheScripts18IsPlayerOnAMissionEv", oOnMission, rOnMission)) return;
    if (!c.pair("_ZN11CTheScripts18CurrentMissionNameEv", oMissionName, rMissionName)) return;
    if (!c.pair("_ZN11CTheScripts16IsVehicleStoppedEP8CVehicle",
                oVehStopped, rVehStopped)) return;
    if (!c.pair("_ZN11CTheScripts13DrawDebugCubeEffffff", oCube, rCube)) return;
    if (!c.pair("_ZN11CTheScripts19DrawDebugAngledCubeEffffffffff",
                oAngledCube, rAngledCube)) return;
    if (!c.pair("_ZN11CTheScripts17ScriptDebugLine3DEffffffjj", oLine, rLine)) return;
    if (!c.pair("_ZN11CTheScripts25RenderTheScriptDebugLinesEv",
                oRenderLines, rRenderLines)) return;

    // Version stubs: constant true regardless of arguments.
    {
        char name[16] = "test";
        const unsigned long long vs[] = {0, 1, 0xFFFFFFFFFFFFFFFFull};
        for (unsigned long long v : vs) {
            c.expectEq(oCheck(v, name) ? 1 : 0, rCheck(v, name) ? 1 : 0,
                       "CheckScriptVersion");
            c.expectEq(oCheck(v, nullptr) ? 1 : 0, rCheck(v, nullptr) ? 1 : 0,
                       "CheckScriptVersion null name");
            c.expectEq(oCheckStreamed(nullptr, name) ? 1 : 0,
                       rCheckStreamed(nullptr, name) ? 1 : 0,
                       "CheckStreamedScriptVersion");
            c.expectEq(oCheckStreamed(name, nullptr) ? 1 : 0,
                       rCheckStreamed(name, nullptr) ? 1 : 0,
                       "CheckStreamedScriptVersion null name");
        }
    }

    u8 *oSpace, *rSpace, *oMission, *rMission;
    if (!DataPair(c, "_ZN11CTheScripts11ScriptSpaceE", oSpace, rSpace)) return;
    if (!DataPair(c, "_ZN11CTheScripts31LocalVariablesForCurrentMissionE",
                  oMission, rMission)) return;

    // WipeLocalVariableMemoryForMissionScript: 4096 bytes zeroed.
    Prefill(oMission, 4096, 3);
    Prefill(rMission, 4096, 3);
    oWipe();
    rWipe();
    c.expectMem(oMission, rMission, 4096, "WipeLocalVariableMemoryForMissionScript");

    // GetScriptIndexFromPointer: pure pointer arithmetic vs the
    // per-side ScriptsArray base (never dereferenced).
    {
        u8 *oArray, *rArray;
        if (!DataPair(c, "_ZN11CTheScripts12ScriptsArrayE", oArray, rArray)) return;
        const int ks[] = {-2, -1, 0, 1, 50, 95, 96, 200};
        const int extras[] = {0, 16, 0x12F};
        for (int k : ks)
            for (int extra : extras) {
                i32 oi = oIndex(oArray + k * kScriptSize + extra);
                i32 ri = rIndex(rArray + k * kScriptSize + extra);
                c.expectEq(oi, ri, "GetScriptIndexFromPointer");
            }
    }

    // IsPlayerOnAMission: flag is a ScriptSpace byte offset.
    {
        i32 *oFlag, *rFlag;
        if (!DataPair(c, "_ZN11CTheScripts14OnAMissionFlagE", oFlag, rFlag)) return;
        const i32 flags[] = {0, 4, 100, 4000, 8000};
        const i32 vals[] = {0, 1, 2, -1};
        for (i32 flag : flags)
            for (i32 v : vals) {
                *oFlag = *rFlag = flag;
                Put32(oSpace + flag, v);
                Put32(rSpace + flag, v);
                c.expectEq(oOnMission() ? 1 : 0, rOnMission() ? 1 : 0,
                           "IsPlayerOnAMission");
            }
        *oFlag = *rFlag = 0;
    }

    // CurrentMissionName: walk a hand-built active list (per-side
    // pActiveScripts head, same node buffers). Compare the returned
    // string and which node it points into (-1 = empty literal).
    {
        void **oHead, **rHead;
        if (!DataPair(c, "_ZN11CTheScripts14pActiveScriptsE", oHead, rHead)) return;
        ScriptBuf nodes[3];
        auto setup = [&](int scenario) {
            for (int i = 0; i < 3; ++i) {
                Prefill(&nodes[i], kScriptSize, 12);
                At<void*>(&nodes[i], 0x00) =
                    i < 2 ? static_cast<void*>(&nodes[i + 1]) : nullptr;
                At<u8>(&nodes[i], kMissionOff) = 0;
                std::memset(nodes[i].b + kNameOff, 0, 8);
                std::memcpy(nodes[i].b + kNameOff, "noname", 7);
            }
            if (scenario == 1) { // mission but "noname"
                At<u8>(&nodes[0], kMissionOff) = 1;
            } else if (scenario == 2) { // named mission second
                At<u8>(&nodes[1], kMissionOff) = 1;
                std::memcpy(nodes[1].b + kNameOff, "main", 5);
            } else if (scenario == 3) { // named mission first wins
                At<u8>(&nodes[0], kMissionOff) = 1;
                std::memcpy(nodes[0].b + kNameOff, "first", 6);
                At<u8>(&nodes[1], kMissionOff) = 1;
                std::memcpy(nodes[1].b + kNameOff, "second", 7);
            } else if (scenario == 4) { // named but not a mission
                std::memcpy(nodes[0].b + kNameOff, "plain", 6);
            }
        };
        for (int scenario = 0; scenario <= 4; ++scenario) {
            i64 norm[2];
            char text[2][16] = {};
            for (int side = 0; side < 2; ++side) {
                setup(scenario);
                void** head = side ? rHead : oHead;
                *head = scenario == 0 ? nullptr
                                      : static_cast<void*>(&nodes[0]);
                char* name = (side ? rMissionName : oMissionName)();
                std::snprintf(text[side], sizeof text[side], "%s", name);
                norm[side] = -1;
                for (int i = 0; i < 3; ++i)
                    if (name == reinterpret_cast<char*>(nodes[i].b + kNameOff))
                        norm[side] = i;
                *head = nullptr;
            }
            c.expectEq(norm[0], norm[1], "CurrentMissionName node");
            c.expectMem(text[0], text[1], sizeof text[0], "CurrentMissionName text");
        }
    }

    // IsVehicleStopped: speed float at vehicle+0x120 vs the smaller
    // timer step (per-side CTimer globals seeded identically).
    {
        float *oStep, *rStep, *oOld, *rOld;
        if (!DataPair(c, "_ZN6CTimer12ms_fTimeStepE", oStep, rStep)) return;
        if (!DataPair(c, "_ZN6CTimer15ms_fOldTimeStepE", oOld, rOld)) return;
        alignas(16) u8 vehicle[0x200];
        const float steps[][2] = {{1.f, 1.f}, {0.5f, 2.f}, {2.f, 0.5f},
                                  {0.f, 1.f}, {-1.f, 1.f}, {100.f, 100.f}};
        const float speeds[] = {-1.f, 0.f, 0.001f, 0.01f, 0.1f, 1.f, 100.f};
        for (auto& st : steps)
            for (float speed : speeds) {
                *oStep = *rStep = st[0];
                *oOld = *rOld = st[1];
                Prefill(vehicle, sizeof vehicle, 13);
                At<float>(vehicle, 0x120) = speed;
                c.expectEq(oVehStopped(vehicle) ? 1 : 0,
                           rVehStopped(vehicle) ? 1 : 0, "IsVehicleStopped");
            }
        for (int i = 0; i < 1000; ++i) {
            float step = c.frand(-2.f, 2.f), old = c.frand(-2.f, 2.f);
            *oStep = *rStep = step;
            *oOld = *rOld = old;
            At<float>(vehicle, 0x120) = c.frand(-1.f, 1.f);
            c.expectEq(oVehStopped(vehicle) ? 1 : 0,
                       rVehStopped(vehicle) ? 1 : 0, "IsVehicleStopped random");
        }
    }

    // Stripped debug-draw helpers: 4-byte ret in the original; call
    // both sides with edge/random floats (no observable output).
    for (int i = 0; i < 100; ++i) {
        float f[10];
        for (float& x : f) x = c.frand(-1000.f, 1000.f);
        oCube(f[0], f[1], f[2], f[3], f[4], f[5]);
        rCube(f[0], f[1], f[2], f[3], f[4], f[5]);
        oAngledCube(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9]);
        rAngledCube(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9]);
        oLine(f[0], f[1], f[2], f[3], f[4], f[5],
              static_cast<u32>(c.irand(0, 0x7FFFFFFF)),
              static_cast<u32>(c.irand(0, 0x7FFFFFFF)));
        rLine(f[0], f[1], f[2], f[3], f[4], f[5],
              static_cast<u32>(c.irand(0, 0x7FFFFFFF)),
              static_cast<u32>(c.irand(0, 0x7FFFFFFF)));
        oRenderLines();
        rRenderLines();
        c.check(true, "stripped debug helpers callable");
    }
}

// ------------------------------------------------------------------
// Case 4: CTheScripts tables (suppressed/blocked models, switch
// jump table, connect-LOD, special anim groups, invisibility /
// building swaps, script-thing generation indices, script spheres).
// All tables exist per side; identical operation sequences are run
// on each and the tables + return log compared.
// ------------------------------------------------------------------
namespace {
using ClearFn = void (*)();
using ModelFn = void (*)(i32);
using HasModelFn = bool (*)(i32);
using AddSwitchFn = void (*)(i32, i32);
using UseSwitchFn = void (*)(i32*);
using InitIndexFn = void (*)(u16);
using AddAnimGroupFn = void (*)(i32, char*);
using InvisFn = void (*)(void*, bool);
using BuildingSwapFn = void (*)(void*, i32, i32);
using ThingIndexFn = i32 (*)(i32, u8);
struct Vec3 { float x, y, z; };
using AddSphereFn = u32 (*)(u32, Vec3, float);
using RemoveSphereFn = void (*)(i32);
} // namespace

DT_TEST(scripting, thescripts_tables,
        "_ZN11CTheScripts27ClearAllSuppressedCarModelsEv",
        "_ZN11CTheScripts28AddToSuppressedCarModelArrayEi",
        "_ZN11CTheScripts25HasCarModelBeenSuppressedEi",
        "_ZN11CTheScripts33RemoveFromSuppressedCarModelArrayEi",
        "_ZN11CTheScripts36ClearAllVehicleModelsBlockedByScriptEv",
        "_ZN11CTheScripts33AddToVehicleModelsBlockedByScriptEi",
        "_ZN11CTheScripts34HasVehicleModelBeenBlockedByScriptEi",
        "_ZN11CTheScripts38RemoveFromVehicleModelsBlockedByScriptEi",
        "_ZN11CTheScripts31ReinitialiseSwitchStatementDataEv",
        "_ZN11CTheScripts20AddToSwitchJumpTableEii",
        "_ZN11CTheScripts18UseSwitchJumpTableEPi",
        "_ZN11CTheScripts27InitialiseConnectLodObjectsEt",
        "_ZN11CTheScripts30InitialiseAllConnectLodObjectsEv",
        "_ZN11CTheScripts26InitialiseSpecialAnimGroupEt",
        "_ZN11CTheScripts47InitialiseSpecialAnimGroupsAttachedToCharModelsEv",
        "_ZN11CTheScripts48AddToListOfSpecialAnimGroupsAttachedToCharModelsEiPc",
        "_ZN11CTheScripts26AddToInvisibilitySwapArrayEP7CEntityb",
        "_ZN11CTheScripts22AddToBuildingSwapArrayEP9CBuildingii",
        "_ZN11CTheScripts25GetActualScriptThingIndexEih",
        "_ZN11CTheScripts25GetUniqueScriptThingIndexEih",
        "_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih",
        "_ZN11CTheScripts15AddScriptSphereEj7CVectorf",
        "_ZN11CTheScripts18RemoveScriptSphereEi") {
    ClearFn oClearSupp, rClearSupp, oClearBlock, rClearBlock;
    ClearFn oReinitSwitch, rReinitSwitch, oInitAllLod, rInitAllLod;
    ClearFn oInitAllAnim, rInitAllAnim;
    ModelFn oAddSupp, rAddSupp, oRemoveSupp, rRemoveSupp;
    ModelFn oAddBlock, rAddBlock, oRemoveBlock, rRemoveBlock;
    HasModelFn oHasSupp, rHasSupp, oHasBlock, rHasBlock;
    AddSwitchFn oAddSwitch, rAddSwitch;
    UseSwitchFn oUseSwitch, rUseSwitch;
    InitIndexFn oInitLod, rInitLod, oInitAnim, rInitAnim;
    AddAnimGroupFn oAddAnim, rAddAnim;
    InvisFn oInvis, rInvis;
    BuildingSwapFn oBuilding, rBuilding;
    ThingIndexFn oActual, rActual, oUnique, rUnique, oNewUnique, rNewUnique;
    AddSphereFn oAddSphere, rAddSphere;
    RemoveSphereFn oRemoveSphere, rRemoveSphere;
    if (!c.pair("_ZN11CTheScripts27ClearAllSuppressedCarModelsEv", oClearSupp, rClearSupp)) return;
    if (!c.pair("_ZN11CTheScripts28AddToSuppressedCarModelArrayEi", oAddSupp, rAddSupp)) return;
    if (!c.pair("_ZN11CTheScripts25HasCarModelBeenSuppressedEi", oHasSupp, rHasSupp)) return;
    if (!c.pair("_ZN11CTheScripts33RemoveFromSuppressedCarModelArrayEi", oRemoveSupp, rRemoveSupp)) return;
    if (!c.pair("_ZN11CTheScripts36ClearAllVehicleModelsBlockedByScriptEv", oClearBlock, rClearBlock)) return;
    if (!c.pair("_ZN11CTheScripts33AddToVehicleModelsBlockedByScriptEi", oAddBlock, rAddBlock)) return;
    if (!c.pair("_ZN11CTheScripts34HasVehicleModelBeenBlockedByScriptEi", oHasBlock, rHasBlock)) return;
    if (!c.pair("_ZN11CTheScripts38RemoveFromVehicleModelsBlockedByScriptEi", oRemoveBlock, rRemoveBlock)) return;
    if (!c.pair("_ZN11CTheScripts31ReinitialiseSwitchStatementDataEv", oReinitSwitch, rReinitSwitch)) return;
    if (!c.pair("_ZN11CTheScripts20AddToSwitchJumpTableEii", oAddSwitch, rAddSwitch)) return;
    if (!c.pair("_ZN11CTheScripts18UseSwitchJumpTableEPi", oUseSwitch, rUseSwitch)) return;
    if (!c.pair("_ZN11CTheScripts27InitialiseConnectLodObjectsEt", oInitLod, rInitLod)) return;
    if (!c.pair("_ZN11CTheScripts30InitialiseAllConnectLodObjectsEv", oInitAllLod, rInitAllLod)) return;
    if (!c.pair("_ZN11CTheScripts26InitialiseSpecialAnimGroupEt", oInitAnim, rInitAnim)) return;
    if (!c.pair("_ZN11CTheScripts47InitialiseSpecialAnimGroupsAttachedToCharModelsEv", oInitAllAnim, rInitAllAnim)) return;
    if (!c.pair("_ZN11CTheScripts48AddToListOfSpecialAnimGroupsAttachedToCharModelsEiPc", oAddAnim, rAddAnim)) return;
    if (!c.pair("_ZN11CTheScripts26AddToInvisibilitySwapArrayEP7CEntityb", oInvis, rInvis)) return;
    if (!c.pair("_ZN11CTheScripts22AddToBuildingSwapArrayEP9CBuildingii", oBuilding, rBuilding)) return;
    if (!c.pair("_ZN11CTheScripts25GetActualScriptThingIndexEih", oActual, rActual)) return;
    if (!c.pair("_ZN11CTheScripts25GetUniqueScriptThingIndexEih", oUnique, rUnique)) return;
    if (!c.pair("_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih", oNewUnique, rNewUnique)) return;
    if (!c.pair("_ZN11CTheScripts15AddScriptSphereEj7CVectorf", oAddSphere, rAddSphere)) return;
    if (!c.pair("_ZN11CTheScripts18RemoveScriptSphereEi", oRemoveSphere, rRemoveSphere)) return;

    i32 *oSupp, *rSupp, *oBlock, *rBlock;
    if (!DataPair(c, "_ZN11CTheScripts23SuppressedVehicleModelsE", oSupp, rSupp)) return;
    if (!DataPair(c, "_ZN11CTheScripts28VehicleModelsBlockedByScriptE", oBlock, rBlock)) return;

    // Suppressed (40) and blocked (20) model tables. Adding a new
    // model to a FULL table writes one past the end in the original,
    // so the full-table step only re-adds a duplicate.
    auto modelTable = [&](const char* what, int capacity,
                          ClearFn oClear, ClearFn rClear,
                          ModelFn oAdd, ModelFn rAdd,
                          HasModelFn oHas, HasModelFn rHas,
                          ModelFn oRemove, ModelFn rRemove,
                          i32* oTable, i32* rTable) {
        i64 log[2][256];
        int logN[2] = {0, 0};
        // Pre-generate a random op sequence so both sides see it.
        struct Op { int kind; i32 model; };
        Op ops[300];
        for (auto& op : ops) {
            op.kind = c.irand(0, 2);
            op.model = c.irand(0, 60);
        }
        for (int side = 0; side < 2; ++side) {
            ClearFn clear = side ? rClear : oClear;
            ModelFn add = side ? rAdd : oAdd;
            HasModelFn has = side ? rHas : oHas;
            ModelFn remove = side ? rRemove : oRemove;
            int& w = logN[side];
            clear();
            log[side][w++] = has(-1) ? 1 : 0;
            add(411); add(411); add(-1); add(0); add(2147483647);
            log[side][w++] = has(411) ? 1 : 0;
            log[side][w++] = has(412) ? 1 : 0;
            remove(411);
            log[side][w++] = has(411) ? 1 : 0;
            remove(999); // absent
            clear();
            for (int i = 0; i < capacity - 1; ++i) add(1000 + i);
            add(1000); // duplicate, table not yet full
            add(2000); // fills last slot
            log[side][w++] = has(2000) ? 1 : 0;
            add(2000); // duplicate in full table: returns, no OOB write
            remove(1000 + capacity - 2);
            add(3000); // reuses the freed slot
            log[side][w++] = has(3000) ? 1 : 0;
            clear();
            for (auto& op : ops) {
                if (op.kind == 0) add(op.model);
                else if (op.kind == 1) remove(op.model);
                else log[side][w++] = has(op.model) ? 1 : 0;
            }
        }
        c.expectEq(logN[0], logN[1], what);
        c.expectMem(log[0], log[1], sizeof(i64) * logN[0], what);
        c.expectMem(oTable, rTable, sizeof(i32) * capacity, what);
    };
    modelTable("suppressed car models", 40, oClearSupp, rClearSupp,
               oAddSupp, rAddSupp, oHasSupp, rHasSupp,
               oRemoveSupp, rRemoveSupp, oSupp, rSupp);
    modelTable("blocked vehicle models", 20, oClearBlock, rClearBlock,
               oAddBlock, rAddBlock, oHasBlock, rHasBlock,
               oRemoveBlock, rRemoveBlock, oBlock, rBlock);

    // Switch jump table. UseSwitchJumpTable with 0 entries reads
    // table[255] in the original (adjacent globals differ per side),
    // so entry counts here are >= 1; Reinitialise is checked via the
    // globals after each Use.
    {
        i32 *oTable, *rTable; // 75 x {value,label}
        u16 *oCount, *rCount, *oStill, *rStill;
        i32 *oValue, *rValue, *oDefault, *rDefault;
        u8 *oDefaultExists, *rDefaultExists;
        if (!DataPair(c, "_ZN11CTheScripts15SwitchJumpTableE", oTable, rTable)) return;
        if (!DataPair(c, "_ZN11CTheScripts28NumberOfEntriesInSwitchTableE", oCount, rCount)) return;
        if (!DataPair(c, "_ZN11CTheScripts35NumberOfEntriesStillToReadForSwitchE", oStill, rStill)) return;
        if (!DataPair(c, "_ZN11CTheScripts29ValueToCheckInSwitchStatementE", oValue, rValue)) return;
        if (!DataPair(c, "_ZN11CTheScripts20SwitchDefaultAddressE", oDefault, rDefault)) return;
        if (!DataPair(c, "_ZN11CTheScripts19SwitchDefaultExistsE", oDefaultExists, rDefaultExists)) return;

        auto switchCase = [&](const i32* values, int n, i32 check,
                              i32 defaultAddr, u8 defaultExists,
                              const char* what) {
            i32 out[2];
            u16 counts[2];
            for (int side = 0; side < 2; ++side) {
                (side ? rReinitSwitch : oReinitSwitch)();
                // Dirty the table first: entries past n must not matter.
                i32* table = side ? rTable : oTable;
                for (int i = 0; i < 150; ++i) table[i] = 0x5A5A0000 + i;
                for (int i = 0; i < n; ++i)
                    (side ? rAddSwitch : oAddSwitch)(values[i], 10000 + i);
                *(side ? rValue : oValue) = check;
                *(side ? rDefault : oDefault) = defaultAddr;
                *(side ? rDefaultExists : oDefaultExists) = defaultExists;
                *(side ? rStill : oStill) = 7;
                out[side] = -777;
                (side ? rUseSwitch : oUseSwitch)(&out[side]);
                counts[side] = *(side ? rCount : oCount);
                // Reinitialise side effects of Use.
                c.expectEq<i64>(*(side ? rValue : oValue), 0, "switch value reset");
                c.expectEq<i64>(*(side ? rDefault : oDefault), 0, "switch default reset");
                c.expectEq<i64>(*(side ? rDefaultExists : oDefaultExists), 0,
                                "switch default-exists reset");
                c.expectEq<i64>(*(side ? rStill : oStill), 0, "switch still reset");
            }
            c.expectEq(out[0], out[1], what);
            c.expectEq<i64>(counts[0], counts[1], what);
            c.expectMem(oTable, rTable, sizeof(i32) * 150, what);
        };

        const i32 one[] = {42};
        switchCase(one, 1, 42, -1, 1, "switch single hit");
        switchCase(one, 1, 41, -2, 1, "switch single miss default");
        switchCase(one, 1, 43, -3, 0, "switch single miss no-default-flag");
        const i32 few[] = {-10, 0, 10, 10, 25, 100};
        for (i32 check : {-11, -10, -5, 0, 10, 24, 25, 99, 100, 101})
            switchCase(few, 6, check, -99, 1, "switch few");
        // Random sorted tables, sizes incl. the 75-entry capacity.
        for (int iter = 0; iter < 200; ++iter) {
            int n = iter == 0 ? 75 : c.irand(1, 75);
            i32 values[75];
            i32 v = c.irand(-1000, 0);
            for (int i = 0; i < n; ++i) {
                v += c.irand(0, 20);
                values[i] = v;
            }
            i32 check = c.irand(0, 1) ? values[c.irand(0, n - 1)]
                                      : c.irand(-1100, v + 100);
            switchCase(values, n, check, c.irand(-100000, 100000),
                       static_cast<u8>(c.irand(0, 1)), "switch random");
        }
    }

    // Connect-LOD table (10 x {handleA,handleB}).
    {
        i32 *oLod, *rLod;
        if (!DataPair(c, "_ZN11CTheScripts24ScriptConnectLodsObjectsE", oLod, rLod)) return;
        Prefill(oLod, 80, 21);
        Prefill(rLod, 80, 21);
        oInitLod(0); rInitLod(0);
        oInitLod(9); rInitLod(9);
        oInitLod(5); rInitLod(5);
        c.expectMem(oLod, rLod, 80, "InitialiseConnectLodObjects");
        oInitAllLod(); rInitAllLod();
        c.expectMem(oLod, rLod, 80, "InitialiseAllConnectLodObjects");
    }

    // Special anim groups (8 x {model, name[16]} = 20 bytes).
    {
        u8 *oGroups, *rGroups;
        if (!DataPair(c, "_ZN11CTheScripts24ScriptAttachedAnimGroupsE",
                      oGroups, rGroups)) return;
        Prefill(oGroups, 160, 22);
        Prefill(rGroups, 160, 22);
        oInitAnim(3); rInitAnim(3);
        oInitAnim(0); rInitAnim(0);
        c.expectMem(oGroups, rGroups, 160, "InitialiseSpecialAnimGroup");
        oInitAllAnim(); rInitAllAnim();
        c.expectMem(oGroups, rGroups, 160,
                    "InitialiseSpecialAnimGroupsAttachedToCharModels");
        char names[][16] = {"walk", "run", "123456789012345", "", "walk"};
        const i32 models[] = {7, 7, 9, 11, 7};
        for (int i = 0; i < 5; ++i) {
            oAddAnim(models[i], names[i]);
            rAddAnim(models[i], names[i]);
            c.expectMem(oGroups, rGroups, 160, "AddToListOfSpecialAnimGroups");
        }
        // Fill remaining slots, then add to a full table (dropped).
        for (int i = 0; i < 6; ++i) {
            char nm[16];
            std::snprintf(nm, sizeof nm, "grp%d", i);
            oAddAnim(100 + i, nm);
            rAddAnim(100 + i, nm);
        }
        c.expectMem(oGroups, rGroups, 160, "AddToListOfSpecialAnimGroups full");
    }

    // Invisibility swap array (20 entity pointers; entity byte +0x4A
    // gates). Same entity buffers both sides, so raw compare works.
    {
        void **oInv, **rInv;
        if (!DataPair(c, "_ZN11CTheScripts24InvisibilitySettingArrayE", oInv, rInv)) return;
        alignas(16) static u8 entities[24][0x60];
        for (auto& e : entities) {
            Prefill(e, sizeof e, 23);
            e[0x4A] = 0;
        }
        auto runInvis = [&](InvisFn fn, void** table) {
            for (int i = 0; i < 20; ++i) table[i] = nullptr;
            fn(entities[0], false);
            fn(entities[0], false); // duplicate
            fn(entities[1], false);
            fn(entities[0], true);  // visible again: removed
            fn(entities[2], true);  // visible + absent: no-op
            entities[3][0x4A] = 1;
            fn(entities[3], false); // gated by byte +0x4A
            entities[3][0x4A] = 0;
            for (int i = 4; i < 24; ++i) fn(entities[i], false); // fill + overflow
            fn(entities[1], true);
            fn(entities[3], false); // reuses freed slot
        };
        runInvis(oInvis, oInv);
        runInvis(rInvis, rInv);
        c.expectMem(oInv, rInv, sizeof(void*) * 20, "AddToInvisibilitySwapArray");
    }

    // Building swap array (25 x {building, newModel, oldModel}).
    {
        u8 *oSwap, *rSwap;
        if (!DataPair(c, "_ZN11CTheScripts17BuildingSwapArrayE", oSwap, rSwap)) return;
        alignas(16) static u8 buildings[4][0x60];
        for (auto& bld : buildings) {
            Prefill(bld, sizeof bld, 24);
            bld[0x4A] = 0;
        }
        auto runSwap = [&](BuildingSwapFn fn, u8* table) {
            Prefill(table, 25 * 16, 25);
            for (int i = 0; i < 25; ++i) {
                At<void*>(table, i * 16) = nullptr;
                At<i32>(table, i * 16 + 8) = -1;
                At<i32>(table, i * 16 + 12) = -1;
            }
            // Seed two live entries.
            At<void*>(table, 0) = buildings[0];
            At<i32>(table, 8) = 500;
            At<i32>(table, 12) = 400;
            At<void*>(table, 16) = buildings[1];
            At<i32>(table, 16 + 8) = 600;
            At<i32>(table, 16 + 12) = 700;
            // Impl: entry clears when stored oldModel == newModel arg,
            // otherwise stored newModel is overwritten with the arg.
            fn(buildings[2], 1, 2);     // absent building: no-op
            fn(buildings[0], 999, 400); // oldModel 400 == arg: cleared
            fn(buildings[1], 123, 888); // no match: newModel := 888
            buildings[1][0x4A] = 1;
            fn(buildings[1], 111, 700); // gated by byte +0x4A
            buildings[1][0x4A] = 0;
            fn(buildings[1], 222, 700); // oldModel 700 == arg: cleared
        };
        runSwap(oBuilding, oSwap);
        runSwap(rBuilding, rSwap);
        c.expectMem(oSwap, rSwap, 25 * 16, "AddToBuildingSwapArray");
    }

    // Script-thing generation indices. Types 0..4 read the
    // CTheScripts arrays, type 8 the CPedGroups reference index;
    // types 5 (fire manager), 6 and 7 (decision makers) touch
    // unrelated manager state and are only checked as invalid for
    // GetUniqueScriptThingIndex (which rejects them up front).
    {
        u8 *oSphere, *rSphere, *oEffect, *rEffect, *oSearch, *rSearch;
        u8 *oCheckpoint, *rCheckpoint, *oSequence, *rSequence;
        u8 *oPedRef, *rPedRef, *oPedActive, *rPedActive;
        if (!DataPair(c, "_ZN11CTheScripts17ScriptSphereArrayE", oSphere, rSphere)) return;
        if (!DataPair(c, "_ZN11CTheScripts23ScriptEffectSystemArrayE", oEffect, rEffect)) return;
        if (!DataPair(c, "_ZN11CTheScripts22ScriptSearchLightArrayE", oSearch, rSearch)) return;
        if (!DataPair(c, "_ZN11CTheScripts21ScriptCheckpointArrayE", oCheckpoint, rCheckpoint)) return;
        if (!DataPair(c, "_ZN11CTheScripts23ScriptSequenceTaskArrayE", oSequence, rSequence)) return;
        if (!DataPair(c, "_ZN10CPedGroups20ScriptReferenceIndexE", oPedRef, rPedRef)) return;
        if (!DataPair(c, "_ZN10CPedGroups15ms_activeGroupsE", oPedActive, rPedActive)) return;

        // {array, stride, idOffset, count} per type 0..4.
        struct ThingArray { u8* o; u8* r; int stride; int idOff; int count; };
        ThingArray arrays[5] = {
            {oSphere, rSphere, 24, 2, 16},
            {oEffect, rEffect, 16, 2, 32},
            {oSearch, rSearch, 0x98, 4, 8},
            {oCheckpoint, rCheckpoint, 16, 2, 20},
            {oSequence, rSequence, 4, 2, 64},
        };
        auto seedThings = [&]() {
            for (auto& ta : arrays) {
                Prefill(ta.o, ta.stride * ta.count, 26);
                Prefill(ta.r, ta.stride * ta.count, 26);
                for (int i = 0; i < ta.count; ++i) {
                    for (u8* base : {ta.o, ta.r}) {
                        base[i * ta.stride] = static_cast<u8>(i % 2); // used
                        At<u16>(base, i * ta.stride + ta.idOff) =
                            static_cast<u16>(100 + i);
                    }
                }
            }
            Prefill(oPedRef, 128, 27);
            Prefill(rPedRef, 128, 27);
            Prefill(oPedActive, 64, 28);
            Prefill(rPedActive, 64, 28);
            for (int i = 0; i < 64; ++i) {
                At<u16>(oPedRef, i * 2) = At<u16>(rPedRef, i * 2) =
                    static_cast<u16>(200 + i);
                oPedActive[i] = rPedActive[i] = static_cast<u8>(i % 2);
            }
        };

        seedThings();
        for (int type = 0; type <= 4; ++type) {
            int count = arrays[type].count;
            for (int index : {0, 1, 2, 3, count - 1}) {
                u16 id = static_cast<u16>(100 + index);
                i32 validRef = index | (static_cast<i32>(id) << 16);
                i32 wrongRef = index | (static_cast<i32>(id + 1) << 16);
                c.expectEq(oActual(validRef, static_cast<u8>(type)),
                           rActual(validRef, static_cast<u8>(type)),
                           "GetActualScriptThingIndex");
                c.expectEq(oActual(wrongRef, static_cast<u8>(type)),
                           rActual(wrongRef, static_cast<u8>(type)),
                           "GetActualScriptThingIndex wrong generation");
            }
        }
        for (int index : {0, 1, 2, 63}) {
            i32 ref = index | ((200 + index) << 16);
            c.expectEq(oActual(ref, 8), rActual(ref, 8),
                       "GetActualScriptThingIndex ped groups");
            c.expectEq(oUnique(index, 8), rUnique(index, 8),
                       "GetUniqueScriptThingIndex ped groups");
        }
        c.expectEq(oActual(-1, 0), rActual(-1, 0), "GetActualScriptThingIndex ref -1");
        for (int type : {9, 10, 255}) {
            c.expectEq(oActual(0, static_cast<u8>(type)),
                       rActual(0, static_cast<u8>(type)),
                       "GetActualScriptThingIndex bad type");
            c.expectEq(oNewUnique(0, static_cast<u8>(type)),
                       rNewUnique(0, static_cast<u8>(type)),
                       "GetNewUniqueScriptThingIndex bad type");
        }
        for (int type : {0, 1, 2, 3, 4, 5, 6, 9, 255})
            c.expectEq(oUnique(3, static_cast<u8>(type)),
                       rUnique(3, static_cast<u8>(type)),
                       "GetUniqueScriptThingIndex rejected type");

        // GetNewUniqueScriptThingIndex: generation bump incl. the
        // 0xFFFE -> 1 wrap; compare return and the stored id.
        for (int type = 0; type <= 4; ++type) {
            for (u16 id : {static_cast<u16>(0), static_cast<u16>(1),
                           static_cast<u16>(0xFFFD), static_cast<u16>(0xFFFE),
                           static_cast<u16>(0xFFFF)}) {
                seedThings();
                int index = 3;
                auto& ta = arrays[type];
                At<u16>(ta.o, index * ta.stride + ta.idOff) = id;
                At<u16>(ta.r, index * ta.stride + ta.idOff) = id;
                c.expectEq(oNewUnique(index, static_cast<u8>(type)),
                           rNewUnique(index, static_cast<u8>(type)),
                           "GetNewUniqueScriptThingIndex");
                c.expectMem(ta.o, ta.r, ta.stride * ta.count,
                            "GetNewUniqueScriptThingIndex stored id");
            }
        }
        seedThings();
        At<u16>(oPedRef, 6) = At<u16>(rPedRef, 6) = 0xFFFE;
        c.expectEq(oNewUnique(3, 8), rNewUnique(3, 8),
                   "GetNewUniqueScriptThingIndex ped groups wrap");
        c.expectMem(oPedRef, rPedRef, 128, "ped group reference index after bump");

        // AddScriptSphere / RemoveScriptSphere on the seeded array.
        // A full array writes entry 16 (one past) in the original,
        // so at most 15 used entries are seeded.
        seedThings();
        for (int i = 0; i < 16; ++i)
            oSphere[i * 24] = rSphere[i * 24] = i < 5 ? 1 : 0;
        Vec3 pos{1.5f, -2.5f, 3.25f};
        c.expectEq<i64>(oAddSphere(1000, pos, 4.5f), rAddSphere(1000, pos, 4.5f),
                        "AddScriptSphere");
        c.expectMem(oSphere, rSphere, 24 * 16, "AddScriptSphere array");
        for (int i = 0; i < 16; ++i)
            oSphere[i * 24] = rSphere[i * 24] = i < 15 ? 1 : 0;
        c.expectEq<i64>(oAddSphere(0, Vec3{0, 0, 0}, 0.f),
                        rAddSphere(0, Vec3{0, 0, 0}, 0.f),
                        "AddScriptSphere last slot");
        c.expectMem(oSphere, rSphere, 24 * 16, "AddScriptSphere last slot array");
        // Remove: valid ref (index 5, generation from the add above),
        // wrong generation, and -1.
        u16 gen5 = AtC<u16>(oSphere, 5 * 24 + 2);
        i32 ref5 = 5 | (static_cast<i32>(gen5) << 16);
        oRemoveSphere(ref5);
        rRemoveSphere(ref5);
        c.expectMem(oSphere, rSphere, 24 * 16, "RemoveScriptSphere");
        oRemoveSphere(ref5); // now inactive / stale
        rRemoveSphere(ref5);
        oRemoveSphere(-1);
        rRemoveSphere(-1);
        c.expectMem(oSphere, rSphere, 24 * 16, "RemoveScriptSphere stale");
        for (int i = 0; i < 200; ++i) {
            seedThings();
            for (int j = 0; j < 16; ++j)
                oSphere[j * 24] = rSphere[j * 24] =
                    static_cast<u8>(c.irand(0, 1));
            // Keep at least one free slot (full-table quirk above).
            oSphere[15 * 24] = rSphere[15 * 24] = 0;
            Vec3 p{c.frand(), c.frand(), c.frand()};
            float radius = c.frand(0.f, 100.f);
            u32 id = static_cast<u32>(c.irand(0, 100000));
            c.expectEq<i64>(oAddSphere(id, p, radius), rAddSphere(id, p, radius),
                            "AddScriptSphere random");
            c.expectMem(oSphere, rSphere, 24 * 16, "AddScriptSphere random array");
        }
    }
}

// ------------------------------------------------------------------
// Case 5: CStreamedScripts (0xCD8 buffer, 82 x 0x28 records) and
// CScriptResourceManager (0x708 buffer, 75 x 0x18 records) tables.
// Identical sequences on identically prefilled buffers; whole-buffer
// compare after each stage. RegisterScript strcpy has no bounds
// check in the original, so names stay < 20 chars and count < 82.
// ------------------------------------------------------------------
namespace {
using StreamedInitFn = void (*)(void*);
using RegisterFn = i32 (*)(void*, const char*);
using FindFn = i32 (*)(void*, const char*);
using ProperIndexFn = i16 (*)(void*, i16);
using FilenameFn = const char* (*)(void*, u16);
using WithAddressFn = i32 (*)(void*, u8*);
using ResourceInitFn = void (*)(void*);
using ResourceAddFn = void (*)(void*, i32, u32, void*);
using ResourceRemoveFn = bool (*)(void*, i32, u32, void*);
using ResourceHasFn = bool (*)(void*, i32, u32);
} // namespace

DT_TEST(scripting, streamed_and_resource,
        "_ZN16CStreamedScripts10InitialiseEv",
        "_ZN16CStreamedScripts12ReInitialiseEv",
        "_ZN16CStreamedScripts14RegisterScriptEPKc",
        "_ZN16CStreamedScripts23FindStreamedScriptQuietEPKc",
        "_ZN16CStreamedScripts18FindStreamedScriptEPKc",
        "_ZN16CStreamedScripts35GetProperIndexFromIndexUsedByScriptEs",
        "_ZN16CStreamedScripts25GetStreamedScriptFilenameEt",
        "_ZN16CStreamedScripts37GetStreamedScriptWithThisStartAddressEPh",
        "_ZN22CScriptResourceManager10InitialiseEv",
        "_ZN22CScriptResourceManager20AddToResourceManagerEijP14CRunningScript",
        "_ZN22CScriptResourceManager25RemoveFromResourceManagerEijP14CRunningScript",
        "_ZN22CScriptResourceManager24HasResourceBeenRequestedEij") {
    StreamedInitFn oInit, rInit, oReinit, rReinit;
    RegisterFn oRegister, rRegister;
    FindFn oFindQuiet, rFindQuiet, oFind, rFind;
    ProperIndexFn oProper, rProper;
    FilenameFn oFilename, rFilename;
    WithAddressFn oWithAddr, rWithAddr;
    ResourceInitFn oResInit, rResInit;
    ResourceAddFn oResAdd, rResAdd;
    ResourceRemoveFn oResRemove, rResRemove;
    ResourceHasFn oResHas, rResHas;
    if (!c.pair("_ZN16CStreamedScripts10InitialiseEv", oInit, rInit)) return;
    if (!c.pair("_ZN16CStreamedScripts12ReInitialiseEv", oReinit, rReinit)) return;
    if (!c.pair("_ZN16CStreamedScripts14RegisterScriptEPKc", oRegister, rRegister)) return;
    if (!c.pair("_ZN16CStreamedScripts23FindStreamedScriptQuietEPKc", oFindQuiet, rFindQuiet)) return;
    if (!c.pair("_ZN16CStreamedScripts18FindStreamedScriptEPKc", oFind, rFind)) return;
    if (!c.pair("_ZN16CStreamedScripts35GetProperIndexFromIndexUsedByScriptEs", oProper, rProper)) return;
    if (!c.pair("_ZN16CStreamedScripts25GetStreamedScriptFilenameEt", oFilename, rFilename)) return;
    if (!c.pair("_ZN16CStreamedScripts37GetStreamedScriptWithThisStartAddressEPh", oWithAddr, rWithAddr)) return;
    if (!c.pair("_ZN22CScriptResourceManager10InitialiseEv", oResInit, rResInit)) return;
    if (!c.pair("_ZN22CScriptResourceManager20AddToResourceManagerEijP14CRunningScript", oResAdd, rResAdd)) return;
    if (!c.pair("_ZN22CScriptResourceManager25RemoveFromResourceManagerEijP14CRunningScript", oResRemove, rResRemove)) return;
    if (!c.pair("_ZN22CScriptResourceManager24HasResourceBeenRequestedEij", oResHas, rResHas)) return;

    // ---- CStreamedScripts ----
    {
        constexpr int kSize = 0xCD8;
        alignas(16) static u8 bufA[kSize], bufB[kSize];
        alignas(16) static u8 memA[64], memB[64];
        struct Fns {
            StreamedInitFn init, reinit;
            RegisterFn reg;
            FindFn findQuiet, find;
            ProperIndexFn proper;
            FilenameFn filename;
            WithAddressFn withAddr;
        };
        Fns fns[2] = {{oInit, oReinit, oRegister, oFindQuiet, oFind,
                       oProper, oFilename, oWithAddr},
                      {rInit, rReinit, rRegister, rFindQuiet, rFind,
                       rProper, rFilename, rWithAddr}};
        i64 log[2][128];
        int logN[2] = {0, 0};
        u8* bufs[2] = {bufA, bufB};
        for (int side = 0; side < 2; ++side) {
            u8* buf = bufs[side];
            const Fns& f = fns[side];
            int& w = logN[side];
            Prefill(buf, kSize, 31);
            f.init(buf);
            const char* names[] = {"main.scm", "TEST", "a",
                                   "1234567890123456789", "Main.SCM"};
            for (const char* name : names) log[side][w++] = f.reg(buf, name);
            for (const char* q : {"main.scm", "MAIN.SCM", "test", "TEST",
                                  "a", "A", "", "missing",
                                  "1234567890123456789"}) {
                log[side][w++] = f.findQuiet(buf, q);
                log[side][w++] = f.find(buf, q);
            }
            // IndexUsedByScriptFile at record+0x0A, NumberOfUsers +0x08,
            // pStreamedScriptMemory +0x00, Filename +0x0C.
            for (int i = 0; i < 5; ++i) {
                At<i16>(buf, i * 0x28 + 0x0A) = static_cast<i16>(10 + i * 2);
                buf[i * 0x28 + 0x08] = static_cast<u8>(i + 1);
            }
            At<void*>(buf, 1 * 0x28) = memA;
            At<void*>(buf, 3 * 0x28) = memB;
            for (i16 q : {static_cast<i16>(10), static_cast<i16>(12),
                          static_cast<i16>(18), static_cast<i16>(11),
                          static_cast<i16>(-1), static_cast<i16>(0)})
                log[side][w++] = f.proper(buf, q);
            for (u16 i = 0; i < 6; ++i) {
                const char* name = f.filename(buf, i);
                log[side][w++] = name - reinterpret_cast<const char*>(buf);
                log[side][w++] = static_cast<i64>(std::strlen(name));
            }
            log[side][w++] = f.withAddr(buf, memA);
            log[side][w++] = f.withAddr(buf, memB);
            log[side][w++] = f.withAddr(buf, buf); // absent -> 82 quirk
            log[side][w++] = f.withAddr(buf, nullptr); // first null slot
            f.reinit(buf); // only NumberOfUsers reset
        }
        c.expectEq(logN[0], logN[1], "streamed scripts log length");
        c.expectMem(log[0], log[1], sizeof(i64) * logN[0], "streamed scripts log");
        c.expectMem(bufA, bufB, kSize, "streamed scripts buffer");

        // Random register/find round-trips on a fresh buffer.
        for (int side = 0; side < 2; ++side) {
            Prefill(bufs[side], kSize, 32);
            fns[side].init(bufs[side]);
        }
        for (int i = 0; i < 60; ++i) {
            char name[20];
            std::snprintf(name, sizeof name, "scr%d_%d", i, c.irand(0, 999));
            c.expectEq(oRegister(bufA, name), rRegister(bufB, name),
                       "RegisterScript random");
            c.expectEq(oFindQuiet(bufA, name), rFindQuiet(bufB, name),
                       "FindStreamedScriptQuiet random");
            c.expectEq(oFind(bufA, "no-such-script"), rFind(bufB, "no-such-script"),
                       "FindStreamedScript absent random");
        }
        c.expectMem(bufA, bufB, kSize, "streamed scripts random buffer");
    }

    // ---- CScriptResourceManager ----
    {
        constexpr int kSize = 0x708;
        alignas(16) static u8 bufA[kSize], bufB[kSize];
        ScriptBuf scriptA, scriptB;
        struct Op { int kind; i32 model; u32 type; int script; };
        Op ops[400];
        for (auto& op : ops) {
            op.kind = c.irand(0, 2);
            op.model = c.irand(-5, 40);
            op.type = static_cast<u32>(c.irand(0, 4));
            op.script = c.irand(0, 1);
        }
        i64 log[2][512];
        int logN[2] = {0, 0};
        u8* bufs[2] = {bufA, bufB};
        for (int side = 0; side < 2; ++side) {
            u8* buf = bufs[side];
            ResourceInitFn init = side ? rResInit : oResInit;
            ResourceAddFn add = side ? rResAdd : oResAdd;
            ResourceRemoveFn remove = side ? rResRemove : oResRemove;
            ResourceHasFn has = side ? rResHas : oResHas;
            int& w = logN[side];
            Prefill(buf, kSize, 33);
            init(buf);
            add(buf, 411, 1, &scriptA);
            add(buf, 411, 1, &scriptA); // exact duplicate
            add(buf, 411, 1, &scriptB); // same model+type, other script
            add(buf, 411, 2, &scriptA);
            add(buf, -1, 3, nullptr);
            add(buf, 500, 0x10001, &scriptA); // type truncated to uint16
            log[side][w++] = has(buf, 411, 1) ? 1 : 0;
            log[side][w++] = has(buf, 411, 3) ? 1 : 0;
            log[side][w++] = has(buf, 500, 1) ? 1 : 0;
            log[side][w++] = has(buf, 500, 0x10001) ? 1 : 0;
            log[side][w++] = remove(buf, 411, 1, &scriptA) ? 1 : 0;
            log[side][w++] = remove(buf, 411, 1, &scriptB) ? 1 : 0;
            log[side][w++] = remove(buf, 999, 1, &scriptA) ? 1 : 0;
            log[side][w++] = has(buf, 411, 1) ? 1 : 0;
            // Fill the table, then add once more (silently dropped).
            for (int i = 0; i < 80; ++i) add(buf, 1000 + i, 1, &scriptA);
            log[side][w++] = has(buf, 1079, 1) ? 1 : 0;
            init(buf);
            for (auto& op : ops) {
                void* script = op.script ? static_cast<void*>(&scriptB)
                                          : static_cast<void*>(&scriptA);
                if (op.kind == 0) add(buf, op.model, op.type, script);
                else if (op.kind == 1)
                    log[side][w++] = remove(buf, op.model, op.type, script) ? 1 : 0;
                else
                    log[side][w++] = has(buf, op.model, op.type) ? 1 : 0;
            }
        }
        c.expectEq(logN[0], logN[1], "resource manager log length");
        c.expectMem(log[0], log[1], sizeof(i64) * logN[0], "resource manager log");
        c.expectMem(bufA, bufB, kSize, "resource manager buffer");
    }
}
