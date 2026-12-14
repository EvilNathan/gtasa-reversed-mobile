// Host tests for CScriptsForBrains (reversed, NOT verified on
// device). Externals stubbed here; stubs for symbols already
// reversed in other repo files are weak (attribute in front of
// the out-of-line definition), the rest are strong test doubles.
#include "../source/game/Control/ScriptsForBrains.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- recording state ----
static int requestCount, requestLastModel, requestLastFlags;
static int registerCount, cleanUpCount;
static void* registerLastRef;
static void* cleanUpLastRef;
static int startScriptCount, startScriptLastIndex;
static void* startScriptLastSelf;

// ---- fake storage ----
alignas(16) static uint8 scriptBuf[0x200];
alignas(16) static uint8 pedStorage[3 * 0x9C8];
alignas(16) static uint8 objectStorage[3 * 0x220];
static uint8 pedPoolFlags[8];
static uint8 objectPoolFlags[8];
struct PoolFake {
    void* storage;
    uint8* flags;
    int32 size;
    int32 freeIndex;
    bool owns;
    bool deal;
    uint8 pad[6];
};
static PoolFake pedPoolFake, objectPoolFake;

// ---- external variables (weak = already reversed elsewhere) ----
WEAK uint8 ext_StreamedScripts[3288]
    __asm__("_ZN11CTheScripts15StreamedScriptsE");
WEAK uint8 ext_Waiting[150 * 0x10]
    __asm__("_ZN11CTheScripts29EntitiesWaitingForScriptBrainE");
WEAK uint8 ext_InfoForModel[26316 * 0x14]
    __asm__("_ZN10CStreaming16ms_aInfoForModelE");
WEAK void* ext_PedPool __asm__("_ZN6CPools11ms_pPedPoolE");
WEAK void* ext_ObjectPool __asm__("_ZN6CPools14ms_pObjectPoolE");
// No repo definition yet: strong.
uint8 ext_IsMissionLoad __asm__("IsMissionLoad");

// ---- external functions ----
#define STUB(weak, ret, name, mangled, args)                            \
    extern "C" weak ret name args __asm__(mangled);                     \
    extern "C" weak ret name args

STUB(WEAK, void, stub_RequestModel, "_ZN10CStreaming12RequestModelEii",
     (int32 model, int32 flags)) {
    requestCount++;
    requestLastModel = model;
    requestLastFlags = flags;
}
STUB(WEAK, void, stub_RegisterReference,
     "_ZN7CEntity17RegisterReferenceEPPS_", (void*, void* ref)) {
    registerCount++;
    registerLastRef = ref;
}
STUB(WEAK, void, stub_CleanUpOldReference,
     "_ZN7CEntity19CleanUpOldReferenceEPPS_", (void*, void* ref)) {
    cleanUpCount++;
    cleanUpLastRef = ref;
}
// CStreamedScripts not yet reversed: strong.
STUB(, uint8*, stub_StartNewStreamedScript,
     "_ZN16CStreamedScripts22StartNewStreamedScriptEi",
     (void* self, int32 index)) {
    startScriptCount++;
    startScriptLastSelf = self;
    startScriptLastIndex = index;
    return scriptBuf;
}

// ---- helpers ----
template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
static CScriptsForBrains brains;
static void* Ped() { return pedStorage + 2 * 0x9C8; }    // pool slot 2
static void* Object() { return objectStorage + 0x220; }  // pool slot 1
struct WaitingEntry {
    void* entity;
    int16 brainIndex;
    uint16 padA;
    uint32 padC;
};
static WaitingEntry& Waiting(int i) {
    return reinterpret_cast<WaitingEntry*>(ext_Waiting)[i];
}
static void SetStreamingStatus(int16 streamedIndex, uint8 status) {
    ext_InfoForModel[(streamedIndex + 26230) * 0x14 + 0x10] = status;
}
static void Reset() {
    std::memset(scriptBuf, 0, sizeof(scriptBuf));
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(objectStorage, 0, sizeof(objectStorage));
    std::memset(pedPoolFlags, 0, sizeof(pedPoolFlags));
    std::memset(objectPoolFlags, 0, sizeof(objectPoolFlags));
    pedPoolFlags[2] = 0x05;
    objectPoolFlags[1] = 0x07;
    pedPoolFake = {pedStorage, pedPoolFlags, 140, 0, true, false, {}};
    objectPoolFake = {objectStorage, objectPoolFlags, 350, 0, true,
                      false, {}};
    ext_PedPool = &pedPoolFake;
    ext_ObjectPool = &objectPoolFake;
    std::memset(ext_StreamedScripts, 0, sizeof(ext_StreamedScripts));
    std::memset(ext_Waiting, 0, sizeof(ext_Waiting));
    for (int i = 0; i < 150; ++i)
        Waiting(i).brainIndex = -1;
    std::memset(ext_InfoForModel, 0, sizeof(ext_InfoForModel));
    ext_IsMissionLoad = 0;
    requestCount = registerCount = cleanUpCount = startScriptCount = 0;
    requestLastModel = requestLastFlags = startScriptLastIndex = -1;
    registerLastRef = cleanUpLastRef = startScriptLastSelf = nullptr;
    brains.Init();
}
static void AddBrain(int16 streamed, int8 type, char* name) {
    brains.AddNewStreamedScriptBrainForCodeUse(streamed, name, type);
}

int main() {
    // ---- ctor / Init, incl. untouched pad quirk ----
    std::memset(static_cast<void*>(&brains), 0xAB,
                sizeof(brains));
    brains.Init();
    for (auto& b : brains.ScriptBrainArray) {
        CHECK(b.StreamedScriptIndex == -1);
        CHECK(b.TypeOfBrain == -1 && b.ObjectGroupingID == -1);
        CHECK(b.bBrainActive == 1);
        CHECK(b.ObjectBrainActivationRange == 5.0f);
        CHECK(b.RandomPedData.PedModelOrPedGeneratorIndex == 0);
        CHECK(b.RandomPedData.PercentageChance == 0);
        CHECK(b.RandomPedData.Pad == 0);
        CHECK(b._pad5[0] == 0xAB && b._pad5[1] == 0xAB &&
              b._pad5[2] == 0xAB);
    }
    {
        CScriptsForBrains fresh;
        CHECK(fresh.ScriptBrainArray[69].StreamedScriptIndex == -1);
        CHECK(fresh.ScriptBrainArray[0].bBrainActive == 1);
    }

    // ---- AddNewScriptBrain ----
    Reset();
    brains.AddNewScriptBrain(7, 123, 50, 0, 3, 12.5f);
    brains.AddNewScriptBrain(8, 124, 0, 1, 3, 0.0f);
    brains.AddNewScriptBrain(9, 125, 100, 3, 4, -2.0f);
    brains.AddNewScriptBrain(10, 126, 100, 3, 4,
                             std::nanf(""));
    CHECK(brains.ScriptBrainArray[0].StreamedScriptIndex == 7);
    CHECK(brains.ScriptBrainArray[0].RandomPedData
              .PedModelOrPedGeneratorIndex == 123);
    CHECK(brains.ScriptBrainArray[0].RandomPedData.PercentageChance ==
          50);
    CHECK(brains.ScriptBrainArray[0].TypeOfBrain == 0);
    CHECK(brains.ScriptBrainArray[0].ObjectGroupingID == 3);
    CHECK(brains.ScriptBrainArray[0].ObjectBrainActivationRange ==
          12.5f);
    CHECK(brains.ScriptBrainArray[1].ObjectBrainActivationRange ==
          5.0f);
    CHECK(brains.ScriptBrainArray[2].ObjectBrainActivationRange ==
          5.0f);
    CHECK(brains.ScriptBrainArray[3].ObjectBrainActivationRange ==
          5.0f); // NaN -> 5, like fcsel le
    for (int i = 4; i < 70; ++i)
        brains.AddNewScriptBrain(20, 1, 1, 0, 0, 1.0f);
    brains.AddNewScriptBrain(99, 1, 1, 0, 0, 1.0f); // full: dropped
    CHECK(brains.ScriptBrainArray[69].StreamedScriptIndex == 20);

    // ---- SwitchAllObjectBrainsWithThisID ----
    Reset();
    brains.AddNewScriptBrain(7, 1, 1, 1, 3, 1.0f);
    brains.AddNewScriptBrain(8, 1, 1, 1, 4, 1.0f);
    brains.AddNewScriptBrain(9, 1, 1, 1, 3, 1.0f);
    brains.SwitchAllObjectBrainsWithThisID(3, false);
    CHECK(brains.ScriptBrainArray[0].bBrainActive == 0);
    CHECK(brains.ScriptBrainArray[1].bBrainActive == 1);
    CHECK(brains.ScriptBrainArray[2].bBrainActive == 0);
    brains.SwitchAllObjectBrainsWithThisID(-1, true); // no-op
    CHECK(brains.ScriptBrainArray[0].bBrainActive == 0);
    brains.SwitchAllObjectBrainsWithThisID(3, true);
    CHECK(brains.ScriptBrainArray[0].bBrainActive == 1);

    // ---- AddNewStreamedScriptBrainForCodeUse + GetIndex ----
    Reset();
    char name1[] = "BrainA";
    char name2[] = "brainb";
    AddBrain(11, 5, name1);
    AddBrain(12, 0, name2);
    CHECK(brains.ScriptBrainArray[0].StreamedScriptIndex == 11);
    CHECK(std::strcmp(brains.ScriptBrainArray[0].ScriptName,
                      "BrainA") == 0);
    CHECK(brains.ScriptBrainArray[0].ObjectGroupingID == -1);
    CHECK(brains.ScriptBrainArray[0].bBrainActive == 1);
    CHECK(brains.ScriptBrainArray[0].ObjectBrainActivationRange ==
          5.0f);
    CHECK(brains.GetIndexOfScriptBrainWithThisName("BRAINA", 5) == 0);
    CHECK(brains.GetIndexOfScriptBrainWithThisName("BrainB", 0) == 1);
    CHECK(brains.GetIndexOfScriptBrainWithThisName("BrainA", 0) == -1);
    CHECK(brains.GetIndexOfScriptBrainWithThisName("nope", 5) == -1);

    // ---- CheckIfNewEntityNeedsScript ----
    Reset();
    At<int16>(Ped(), 0x32) = 123;
    brains.AddNewScriptBrain(7, 123, 100, 0, -1, 5.0f);
    SetStreamingStatus(7, 1); // loaded -> starts immediately
    brains.CheckIfNewEntityNeedsScript(
        static_cast<CEntity*>(Ped()), 0, nullptr);
    CHECK(startScriptCount == 1);
    CHECK(startScriptLastIndex == 7);
    CHECK(startScriptLastSelf == ext_StreamedScripts);
    CHECK(scriptBuf[0x119] == 0);
    CHECK(At<int32>(scriptBuf, 0x6C) == ((2 << 8) | 0x05));
    CHECK((At<uint64>(Ped(), 0x58C) >> 23 & 1) == 1); // has brain
    CHECK((At<uint64>(Ped(), 0x58C) >> 24 & 1) == 0); // not waiting
    CHECK(At<int16>(Ped(), 0x97C) == -1);
    // Already has a brain: no second start.
    brains.CheckIfNewEntityNeedsScript(
        static_cast<CEntity*>(Ped()), 0, nullptr);
    CHECK(startScriptCount == 1);
    // Percentage 0 never triggers; model mismatch never triggers.
    Reset();
    At<int16>(Ped(), 0x32) = 123;
    brains.AddNewScriptBrain(7, 123, 0, 0, -1, 5.0f);
    brains.AddNewScriptBrain(8, 999, 100, 0, -1, 5.0f);
    SetStreamingStatus(7, 1);
    SetStreamingStatus(8, 1);
    brains.CheckIfNewEntityNeedsScript(
        static_cast<CEntity*>(Ped()), 0, nullptr);
    CHECK(startScriptCount == 0 && requestCount == 0);
    // Object with a brain status is skipped for type != 0.
    Reset();
    At<int16>(Object(), 0x32) = 55;
    At<uint32>(Object(), 0x1A4) = 1u << 20;
    brains.AddNewScriptBrain(7, 55, 100, 1, -1, 5.0f);
    SetStreamingStatus(7, 1);
    brains.CheckIfNewEntityNeedsScript(
        static_cast<CEntity*>(Object()), 1, nullptr);
    CHECK(startScriptCount == 0);

    // ---- StartOrRequest: guards ----
    Reset();
    char nm[] = "x";
    AddBrain(7, 0, nm);
    brains.ScriptBrainArray[0].bBrainActive = 0;
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 0, 1);
    CHECK(requestCount == 0 && startScriptCount == 0);
    Reset();
    AddBrain(7, 0, nm);
    At<uint16>(Ped(), 0x58E) = 0x80; // has brain
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 0, 1);
    CHECK(requestCount == 0 && startScriptCount == 0);
    Reset();
    AddBrain(7, 1, nm);
    At<uint32>(Object(), 0x1A4) = 2u << 20; // waiting status
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Object()), 1, 1);
    CHECK(requestCount == 0 && startScriptCount == 0);

    // ---- StartOrRequest: object, not loaded, flag=1 ----
    Reset();
    AddBrain(7, 1, nm);
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Object()), 1, 1);
    CHECK((At<uint32>(Object(), 0x1A4) >> 20 & 3) == 1);
    CHECK(At<int16>(Object(), 0x1D4) == 0);
    CHECK(requestCount == 1 && requestLastModel == 26230 + 7 &&
          requestLastFlags == 4);
    // quirk: last empty waiting slot (149), not the first.
    CHECK(Waiting(149).entity == Object());
    CHECK(Waiting(149).brainIndex == 0);
    CHECK(Waiting(0).entity == nullptr);
    CHECK(registerCount == 1 &&
          registerLastRef == &Waiting(149).entity);
    // Already listed: second call does not re-register.
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Object()), 1, 0);
    CHECK(registerCount == 1);
    CHECK((At<uint32>(Object(), 0x1A4) >> 20 & 3) == 2); // flag=0

    // ---- StartOrRequest: ped, not loaded, flag=1 ----
    Reset();
    AddBrain(9, 0, nm);
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 0, 1);
    CHECK(requestCount == 1 && requestLastModel == 26230 + 9);
    CHECK(At<int16>(Ped(), 0x97C) == 0);
    CHECK((At<uint64>(Ped(), 0x58C) >> 24 & 1) == 1); // waiting
    CHECK(Waiting(149).entity == Ped());
    // flag=0: no waiting registration for peds.
    Reset();
    AddBrain(9, 0, nm);
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 0, 0);
    CHECK(requestCount == 1);
    CHECK(Waiting(149).entity == nullptr);
    CHECK(At<int16>(Ped(), 0x97C) == 0); // untouched (zeroed buf)

    // ---- StartOrRequest: type 4 quirk + type 5 no-wait ----
    Reset();
    AddBrain(9, 4, nm);
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 4, 1);
    CHECK((At<uint64>(Ped(), 0x58C) >> 24 & 1) == 1);
    CHECK(Waiting(149).entity == Ped());
    Reset();
    AddBrain(9, 5, nm);
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 5, 1);
    CHECK(requestCount == 1);
    CHECK(Waiting(149).entity == nullptr);

    // ---- StartOrRequest: loaded -> StartNew with flag 0 ----
    Reset();
    AddBrain(9, 5, nm);
    SetStreamingStatus(9, 1);
    At<int32>(scriptBuf, 0x70) = 77;
    brains.StartOrRequestNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 5, 1);
    CHECK(startScriptCount == 1 && requestCount == 0);
    CHECK(scriptBuf[0x119] == 5);
    CHECK(At<int32>(scriptBuf, 0x70) == 0); // flag forced 0

    // ---- StartNewStreamedScriptBrain: ped + waiting removal ----
    Reset();
    AddBrain(9, 3, nm);
    At<int16>(Ped(), 0x97C) = 0;
    At<uint64>(Ped(), 0x58C) = uint64(1) << 24;
    Waiting(3).entity = Ped();
    Waiting(3).brainIndex = 0;   // matches: removed
    Waiting(4).entity = Ped();
    Waiting(4).brainIndex = 5;   // other brain: kept
    brains.StartNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 1);
    CHECK(scriptBuf[0x119] == 3);
    CHECK(At<int32>(scriptBuf, 0x6C) == ((2 << 8) | 0x05));
    CHECK((At<uint64>(Ped(), 0x58C) >> 23 & 1) == 1);
    CHECK((At<uint64>(Ped(), 0x58C) >> 24 & 1) == 0);
    CHECK(Waiting(3).entity == nullptr && Waiting(3).brainIndex == -1);
    CHECK(Waiting(4).entity == Ped());
    CHECK(cleanUpCount == 1 && cleanUpLastRef == &Waiting(3).entity);
    CHECK(At<int16>(Ped(), 0x97C) == -1);
    // IsMissionLoad: brainIndex compare skipped.
    Reset();
    AddBrain(9, 0, nm);
    ext_IsMissionLoad = 1;
    Waiting(4).entity = Ped();
    Waiting(4).brainIndex = 5;
    brains.StartNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 0);
    CHECK(Waiting(4).entity == nullptr);

    // ---- StartNew: object / attractor / generator / bad type ----
    Reset();
    AddBrain(9, 4, nm);
    At<uint32>(Object(), 0x1A4) = 1u << 20;
    brains.StartNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Object()), 0);
    CHECK(At<int32>(scriptBuf, 0x6C) == ((1 << 8) | 0x07));
    CHECK((At<uint32>(Object(), 0x1A4) >> 20 & 3) == 3);
    Reset();
    AddBrain(9, 5, nm);
    brains.StartNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 1);
    CHECK(At<int32>(scriptBuf, 0x70) == 1); // attractor flag kept
    Reset();
    AddBrain(9, 2, nm); // generator: script only, nothing else
    brains.StartNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 1);
    CHECK(startScriptCount == 1 && scriptBuf[0x119] == 2);
    CHECK(At<int32>(scriptBuf, 0x6C) == 0);
    CHECK(At<uint64>(Ped(), 0x58C) == 0);
    Reset();
    AddBrain(9, 6, nm); // out of range type: same
    brains.StartNewStreamedScriptBrain(
        0, static_cast<CEntity*>(Ped()), 1);
    CHECK(startScriptCount == 1 && scriptBuf[0x119] == 6);
    CHECK(At<uint64>(Ped(), 0x58C) == 0);

    // ---- StartOrRequest...WithThisName ----
    Reset();
    char brainName[] = "MyBrain";
    AddBrain(9, 0, brainName);
    brains.StartOrRequestNewStreamedScriptBrainWithThisName(
        "mybrain", static_cast<CEntity*>(Ped()), 0);
    CHECK(requestCount == 1 && requestLastModel == 26230 + 9);
    CHECK(Waiting(149).entity == Ped());
    Reset();
    AddBrain(9, 0, brainName);
    brains.StartOrRequestNewStreamedScriptBrainWithThisName(
        "other", static_cast<CEntity*>(Ped()), 0);
    CHECK(requestCount == 0 && startScriptCount == 0);

    // ---- Attractor request / mark / has-loaded ----
    Reset();
    char attName[] = "Attract";
    AddBrain(9, 5, attName);
    brains.RequestAttractorScriptBrainWithThisName("attract");
    CHECK(requestCount == 1 && requestLastModel == 26230 + 9 &&
          requestLastFlags == 16);
    CHECK(ext_StreamedScripts[9 * 0x28 + 0x08] == 1);
    SetStreamingStatus(9, 1); // loaded: no request, still refcount++
    brains.RequestAttractorScriptBrainWithThisName("Attract");
    CHECK(requestCount == 1);
    CHECK(ext_StreamedScripts[9 * 0x28 + 0x08] == 2);
    brains.RequestAttractorScriptBrainWithThisName("nope");
    CHECK(requestCount == 1);
    brains.MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
        "Attract");
    CHECK(ext_StreamedScripts[9 * 0x28 + 0x08] == 1);
    brains.MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
        "Attract");
    brains.MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(
        "Attract"); // floor at 0
    CHECK(ext_StreamedScripts[9 * 0x28 + 0x08] == 0);
    // Status was set loaded above.
    CHECK(brains.HasAttractorScriptBrainWithThisNameLoaded(
              "Attract") == 1);
    SetStreamingStatus(9, 0);
    CHECK(brains.HasAttractorScriptBrainWithThisNameLoaded(
              "Attract") == 0);
    CHECK(brains.HasAttractorScriptBrainWithThisNameLoaded("nope") ==
          0);

    // ---- StartAttractorScriptBrainWithThisName ----
    Reset();
    AddBrain(9, 5, attName);
    brains.StartAttractorScriptBrainWithThisName(
        "attract", static_cast<CEntity*>(Ped()), 1);
    CHECK(startScriptCount == 1 && startScriptLastIndex == 9);
    CHECK(At<int32>(scriptBuf, 0x70) == 1);
    Reset();
    AddBrain(9, 5, attName);
    At<uint16>(Ped(), 0x58E) = 0x100; // waiting already
    brains.StartAttractorScriptBrainWithThisName(
        "Attract", static_cast<CEntity*>(Ped()), 1);
    CHECK(startScriptCount == 0);

    // ---- IsObjectWithinBrainActivationRange ----
    Reset();
    brains.AddNewScriptBrain(7, 55, 100, 1, -1, 5.0f);
    At<int16>(Object(), 0x1D4) = 0;
    At<CVector>(Object(), 0x08) = CVector(0.0f, 0.0f, 0.0f);
    At<void*>(Object(), 0x18) = nullptr; // simple transform
    CHECK(brains.IsObjectWithinBrainActivationRange(
              static_cast<CObject*>(Object()),
              CVector(3.0f, 4.0f, 0.0f)) == 0); // dist == range
    CHECK(brains.IsObjectWithinBrainActivationRange(
              static_cast<CObject*>(Object()),
              CVector(0.0f, 0.0f, 4.9f)) == 1);
    // Matrix position wins over simple transform.
    alignas(16) static uint8 matrixBuf[0x40];
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    At<CVector>(matrixBuf, 0x30) = CVector(10.0f, 0.0f, 0.0f);
    At<void*>(Object(), 0x18) = matrixBuf;
    CHECK(brains.IsObjectWithinBrainActivationRange(
              static_cast<CObject*>(Object()),
              CVector(10.0f, 0.0f, 1.0f)) == 1);
    CHECK(brains.IsObjectWithinBrainActivationRange(
              static_cast<CObject*>(Object()),
              CVector(0.0f, 0.0f, 0.0f)) == 0);
    // Wrong brain type.
    brains.ScriptBrainArray[0].TypeOfBrain = 0;
    CHECK(brains.IsObjectWithinBrainActivationRange(
              static_cast<CObject*>(Object()),
              CVector(10.0f, 0.0f, 0.0f)) == 0);

    if (failures == 0)
        std::printf("all CScriptsForBrains tests passed\n");
    return failures ? 1 : 0;
}
