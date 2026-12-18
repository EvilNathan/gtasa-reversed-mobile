// Host tests for CRunningScript (reversed, not verified on device).
// External symbols are stubbed here only; stubs for symbols already
// reversed elsewhere in the repo are weak.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Core/Vector.h"
#include "../source/game/Scripts/RunningScript.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak, used))
#define USED __attribute__((used))

// ---- recording state -------------------------------------------------
static int g_processCalls[27] = {};
static int g_lastCommand = -1;
static int g_indicatorCalls = 0;
static int g_highlightCalls = 0;
static int g_debugSquareCalls = 0;
static int g_audioCalls = 0;
static int g_sequenceTasks = 0;
static int g_secondarySlot = -99;
static int g_recordSets = 0;
static int g_holdAnimId = -1;
static int g_holdLast = -99;
static int g_runAnimFlags = -1;
static int g_brainSetTask = 0;
static bool g_pedStopped = true;
static bool g_cutsceneSkip = false;
static bool g_restartDeath = false;
static bool g_flameFound = false;
static CVector g_flamePos{0, 0, 0};

// ---- minimal external declarations (mirror RunningScript.cpp) -------
class CEntity {
public:
    WEAK float GetDistanceFromCentreOfMassToBaseOfModel() { return 1.5f; }
};
class CVehicle;
class CObject;
class RwTexture;
enum AnimationId : int32;
enum AssocGroupId : int32;

class CTheScripts {
public:
    static uint8 DbgFlag;
    static uint8 ScriptSpace[339000];
    static uint8 LocalVariablesForCurrentMission[4096];
    static uint8 StreamedScripts[3288];
    static int32 OnAMissionFlag;
    static uint16 CommandsExecuted;
    static uint8 FailCurrentMission;
    WEAK static void ReinitialiseSwitchStatementData() {}
    WEAK static bool IsPedStopped(CPed*) { return g_pedStopped; }
    WEAK static void ClearSpaceForMissionEntity(const CVector&, CEntity*) {}
    WEAK static void DrawDebugSquare(float, float, float, float) {
        ++g_debugSquareCalls;
    }
    WEAK static void DrawDebugAngledSquare(float, float, float, float, float,
                                           float, float, float) {}
    WEAK static void HighlightImportantAngledArea(unsigned long long, float,
                                                  float, float, float, float,
                                                  float, float, float, float) {
        ++g_highlightCalls;
    }
};
uint8 CTheScripts::DbgFlag = 0;
uint8 CTheScripts::ScriptSpace[339000];
uint8 CTheScripts::LocalVariablesForCurrentMission[4096];
uint8 CTheScripts::StreamedScripts[3288];
int32 CTheScripts::OnAMissionFlag = 0;
uint16 CTheScripts::CommandsExecuted = 0;
uint8 CTheScripts::FailCurrentMission = 0;

int32 ScriptParams[32];
int32 AllowMissionReplay = 0;
int32 missionReplaySetting = 1;

class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
    static float ms_fTimeStep;
    static float ms_fOldTimeStep;
};
uint32 CTimer::m_snTimeInMilliseconds = 1000;
float CTimer::ms_fTimeStep = 1.0f;
float CTimer::ms_fOldTimeStep = 1.0f;
class CCutsceneMgr {
public:
    WEAK static bool IsCutsceneSkipButtonBeingPressed() {
        return g_cutsceneSkip;
    }
};
class CHud {
public:
    static uint8 m_BigMessage[512];
};
uint8 CHud::m_BigMessage[512];
class CWorld {
public:
    WEAK static float FindGroundZForCoord(float, float) { return 10.0f; }
    static uint8 PlayerInFocus;
    static uint8 Players[0x1D8 * 2];
};
uint8 CWorld::PlayerInFocus = 0;
uint8 CWorld::Players[0x1D8 * 2];
class CPlayerInfo {
public:
    USED bool IsRestartingAfterDeath() { return g_restartDeath; }
    USED bool IsRestartingAfterArrest() { return false; }
};
class CMessages {
public:
    USED static void ClearSmallMessagesOnly() {}
};
class CShadows {
public:
    USED static void RenderIndicatorShadow(unsigned long long, uint8, RwTexture*,
                                      CVector*, float, float, float, float,
                                      int16) {
        ++g_indicatorCalls;
    }
};
class CGeneral {
public:
    WEAK static float GetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                                  float y2) {
        return std::atan2(y2 - y1, x2 - x1);
    }
};
class CShotInfo {
public:
    USED static bool GetPositionOfPossibleFlame(uint8 index, CVector& out) {
        if (!g_flameFound || index != 3)
            return false;
        out = g_flamePos;
        return true;
    }
};
class CAudioEngine {
public:
    USED void ReportFrontendAudioEvent(int32, float, float) { ++g_audioCalls; }
};
CAudioEngine AudioEngine;
class CPad {
public:
    WEAK static CPad* GetPad(int32);
};
static int16 g_padState[20];
CPad* CPad::GetPad(int32) { return reinterpret_cast<CPad*>(g_padState); }
class CStreamedScripts {
public:
    USED int32 GetStreamedScriptWithThisStartAddress(uint8*) { return 2; }
};
class CPools {
public:
    static void* ms_pPedPool;
    static void* ms_pVehiclePool;
    static void* ms_pObjectPool;
};
void* CPools::ms_pPedPool;
void* CPools::ms_pVehiclePool;
void* CPools::ms_pObjectPool;
class CPed {
public:
    USED bool IsPlayer() const { return false; }
};
class CPedGroup {
public:
    USED void Teleport(const CVector&) {}
};
class CPedGroups {
public:
    USED static CPedGroup* GetPedsGroup(const CPed*) { return nullptr; }
};
class CPedGroupMembership {
public:
    USED bool IsLeader(const CPed*) const { return false; }
};
class CTask {
public:
    USED virtual ~CTask() {}
    USED static void* operator new(std::size_t size) { return std::malloc(size); }
    USED static void* operator new(std::size_t, void* p) { return p; }
    USED static void operator delete(void* p) { std::free(p); }
};
class CPedGroupIntelligence {
public:
    USED void SetScriptCommandTask(CPed*, const CTask&) {}
    USED CTask* GetTaskScriptCommand(CPed*) const { return nullptr; }
};
class CTaskSimple : public CTask {
public:
    USED CTaskSimple() {}
};
class CScriptedBrainTaskStore {
public:
    USED static bool SetTask(CPed*, CTask*) {
        ++g_brainSetTask;
        return true;
    }
};
class CTaskComplexSequence : public CTask {
public:
    USED void AddTask(CTask*) { ++g_sequenceTasks; }
};
class CTaskSequences {
public:
    static int32 ms_iActiveSequence;
    static uint8 ms_taskSequence[0x70 * 64];
};
int32 CTaskSequences::ms_iActiveSequence = 0;
uint8 CTaskSequences::ms_taskSequence[0x70 * 64];
class CEvent {};
class CEventScriptCommand : public CEvent {
public:
    USED CEventScriptCommand(int32, CTask*, bool) {}
    USED ~CEventScriptCommand() {}
};
class CEventGroup {
public:
    USED CEvent* Add(CEvent& event, bool) { return &event; }
};
class CPedScriptedTaskRecordData {
public:
    USED void Set(CPed*, int32, const CTask*) { ++g_recordSets; }
    USED void Set(CPed*, int32, const CEventScriptCommand*) { ++g_recordSets; }
    USED void SetAsAttractorScriptTask(CPed*, int32, const CTask*) {
        ++g_recordSets;
    }
    USED void SetAsGroupTask(CPed*, int32, const CTask*) { ++g_recordSets; }
};
class CPedScriptedTaskRecord {
public:
    USED static int32 GetVacantSlot() { return 0; }
    static uint8 ms_scriptedTasks[40 * 16];
};
uint8 CPedScriptedTaskRecord::ms_scriptedTasks[40 * 16];
class CTaskManager {
public:
    USED void SetTaskSecondary(CTask*, int32 slot) { g_secondarySlot = slot; }
};
class CTaskSimpleHoldEntity : public CTask {
public:
    USED CTaskSimpleHoldEntity(CEntity*, const CVector*, uint8, uint8,
                          AnimationId anim, AssocGroupId, bool) {
        g_holdAnimId = anim;
    }
    USED CTaskSimpleHoldEntity(CEntity*, const CVector*, uint8, uint8, const char*,
                          const char*, int32 last) {
        g_holdLast = last;
    }
};
class CTaskSimpleAffectSecondaryBehaviour : public CTask {
public:
    USED CTaskSimpleAffectSecondaryBehaviour(bool, int32, CTask*) {}
};
class CTaskSimpleRunNamedAnim : public CTask {
public:
    USED CTaskSimpleRunNamedAnim(const char*, const char*, int32 flags, float,
                            int32, bool, bool, bool, bool) {
        g_runAnimFlags = flags;
    }
};

// ProcessCommands stubs: not yet reversed, strong stubs only here.
#define PC_STUB(name, idx)                                            \
    int8 CRunningScript::name(int32 commandId) {                      \
        ++g_processCalls[idx];                                        \
        g_lastCommand = commandId;                                    \
        return 1;                                                     \
    }
PC_STUB(ProcessCommands0To99, 0)
PC_STUB(ProcessCommands100To199, 1)
PC_STUB(ProcessCommands200To299, 2)
PC_STUB(ProcessCommands300To399, 3)
PC_STUB(ProcessCommands400To499, 4)
PC_STUB(ProcessCommands500To599, 5)
PC_STUB(ProcessCommands600To699, 6)
PC_STUB(ProcessCommands700To799, 7)
PC_STUB(ProcessCommands800To899, 8)
PC_STUB(ProcessCommands900To999, 9)
PC_STUB(ProcessCommands1000To1099, 10)
PC_STUB(ProcessCommands1100To1199, 11)
PC_STUB(ProcessCommands1200To1299, 12)
PC_STUB(ProcessCommands1300To1399, 13)
PC_STUB(ProcessCommands1400To1499, 14)
PC_STUB(ProcessCommands1500To1599, 15)
PC_STUB(ProcessCommands1600To1699, 16)
PC_STUB(ProcessCommands2000To2099, 20)
PC_STUB(ProcessCommands2100To2199, 21)
PC_STUB(ProcessCommands2200To2299, 22)
PC_STUB(ProcessCommands2300To2399, 23)
PC_STUB(ProcessCommands2400To2499, 24)
PC_STUB(ProcessCommands2500To2599, 25)
PC_STUB(ProcessCommands2600To2699, 26)
// Indices 17-19 map to 1700/1800/1900 ranges; define in order below.
int8 CRunningScript::ProcessCommands1700To1799(int32 c) {
    ++g_processCalls[17];
    g_lastCommand = c;
    return 1;
}
int8 CRunningScript::ProcessCommands1800To1899(int32 c) {
    ++g_processCalls[18];
    g_lastCommand = c;
    return 1;
}
int8 CRunningScript::ProcessCommands1900To1999(int32 c) {
    ++g_processCalls[19];
    g_lastCommand = c;
    return 1;
}

// ---- fake pools --------------------------------------------------------
struct FakePool {
    uint8* objects;
    uint8* flags;
    std::vector<uint8> objMem;
    std::vector<uint8> flagMem;
    USED void init(int32 stride, int32 count) {
        objMem.assign(stride * count, 0);
        flagMem.assign(count, 0);
        objects = objMem.data();
        flags = flagMem.data();
    }
    uint8* at(int32 stride, int32 index) {
        return objMem.data() + stride * index;
    }
};
static FakePool g_pedPool, g_vehiclePool, g_objectPool;

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static void SetPos(uint8* entity, float x, float y, float z) {
    At<float>(entity, 8) = x;
    At<float>(entity, 12) = y;
    At<float>(entity, 16) = z;
}
static void PutU16(std::vector<uint8>& buf, uint16 v) {
    buf.push_back(v & 0xFF);
    buf.push_back(v >> 8);
}
static void PutS32(std::vector<uint8>& buf, int32 v) {
    for (int i = 0; i < 4; ++i)
        buf.push_back((v >> (8 * i)) & 0xFF);
}
static void PutF32(std::vector<uint8>& buf, float f) {
    int32 v;
    std::memcpy(&v, &f, 4);
    PutS32(buf, v);
}
// Literal int operand (type 1) / float operand (type 6).
static void PutInt(std::vector<uint8>& buf, int32 v) {
    buf.push_back(1);
    PutS32(buf, v);
}
static void PutFloat(std::vector<uint8>& buf, float f) {
    buf.push_back(6);
    PutF32(buf, f);
}

int main() {
    g_pedPool.init(0x9C8, 4);
    g_vehiclePool.init(0xC68, 4);
    g_objectPool.init(0x220, 4);
    CPools::ms_pPedPool = &g_pedPool;
    CPools::ms_pVehiclePool = &g_vehiclePool;
    CPools::ms_pObjectPool = &g_objectPool;
    // ped 0 handle 0x000, ped 1 handle 0x100; vehicle/object similar.
    SetPos(g_pedPool.at(0x9C8, 0), 0, 0, 0);
    SetPos(g_pedPool.at(0x9C8, 1), 5, 5, 5);
    SetPos(g_vehiclePool.at(0xC68, 0), 1, 1, 1);
    SetPos(g_objectPool.at(0x220, 0), 2, 2, 2);

    CRunningScript script;
    std::memset(&script, 0xAA, sizeof(script));
    script.Init();
    CHECK(std::strcmp(script.ScriptName, "noname") == 0);
    CHECK(script.ScriptName[7] == static_cast<char>(0xAA));  // untouched
    CHECK(script.ScriptBrainType == -1);
    CHECK(script.DeatharrestCheckEnabled == 1);
    CHECK(script.StackDepth == 0 && script.Locals[41] == 0);

    // List add/remove.
    CRunningScript a, b;
    a.Init();
    b.Init();
    CRunningScript* list = nullptr;
    a.AddScriptToList(&list);
    b.AddScriptToList(&list);
    CHECK(list == &b && b.pNext == &a && a.pPrevious == &b);
    b.RemoveScriptFromList(&list);
    CHECK(list == &a && a.pPrevious == nullptr);

    // Collect/Store parameters across operand types.
    script.Locals[3] = 77;
    *reinterpret_cast<int32*>(CTheScripts::ScriptSpace + 16) = 55;
    std::vector<uint8> code;
    PutInt(code, 42);                    // type 1
    code.push_back(2); PutU16(code, 16); // global
    code.push_back(3); PutU16(code, 3);  // local
    code.push_back(4); code.push_back(0xFE);  // int8 -2
    code.push_back(5); PutU16(code, 0xFF9C);  // int16 -100
    PutFloat(code, 2.5f);                // type 6
    code.push_back(99);                  // unknown: slot untouched
    script.PCPointer = code.data();
    ScriptParams[6] = 1234;
    script.CollectParameters(7);
    CHECK(ScriptParams[0] == 42 && ScriptParams[1] == 55 &&
          ScriptParams[2] == 77 && ScriptParams[3] == -2 &&
          ScriptParams[4] == -100 && ScriptParams[6] == 1234);
    float f;
    std::memcpy(&f, &ScriptParams[5], 4);
    CHECK(f == 2.5f);
    CHECK(script.PCPointer == code.data() + code.size());

    // CollectNext does not move PC; unknown returns -1.
    script.PCPointer = code.data();
    CHECK(script.CollectNextParameterWithoutIncreasingPC() == 42);
    CHECK(script.PCPointer == code.data());
    uint8 unknown = 99;
    script.PCPointer = &unknown;
    CHECK(script.CollectNextParameterWithoutIncreasingPC() == -1);

    // Store into local + global array (index from local var).
    script.Locals[1] = 2;
    std::vector<uint8> store;
    store.push_back(3); PutU16(store, 5);
    store.push_back(7); PutU16(store, 32); PutU16(store, 1); PutU16(store, 4);
    ScriptParams[0] = 111;
    ScriptParams[1] = 222;
    script.PCPointer = store.data();
    script.StoreParameters(2);
    CHECK(script.Locals[5] == 111);
    CHECK(*reinterpret_cast<int32*>(CTheScripts::ScriptSpace + 32 + 8) == 222);
    script.StoreParameters(0);  // no-op

    // Mission locals selection.
    script.ThisMustBeTheOnlyMissionRunning = 1;
    *script.GetPointerToLocalVariable(9) = 909;
    CHECK(*reinterpret_cast<int32*>(
              CTheScripts::LocalVariablesForCurrentMission + 36) == 909);
    CHECK(script.GetPointerToLocalArrayElement(10, 2, 3) ==
          reinterpret_cast<int32*>(
              CTheScripts::LocalVariablesForCurrentMission) + 16);
    script.ThisMustBeTheOnlyMissionRunning = 0;

    // ReadArrayInformation / GetIndexOfGlobalVariable / pointer types.
    std::vector<uint8> arr = {0x20, 0x00, 0x01, 0x00, 0x04, 0x00};
    script.PCPointer = arr.data();
    uint16 base;
    int32 index;
    script.ReadArrayInformation(1, &base, &index);
    CHECK(base == 32 && index == 2 && script.PCPointer == arr.data() + 6);
    std::vector<uint8> gv = {7, 32, 0, 1, 0, 4, 0};
    script.PCPointer = gv.data();
    CHECK(script.GetIndexOfGlobalVariable() == 40);
    std::vector<uint8> pv = {3, 5, 0};
    script.PCPointer = pv.data();
    CHECK(script.GetPointerToScriptVariable(0) == &script.Locals[5]);
    uint8 badType = 1;
    script.PCPointer = &badType;
    // Unknown type: original returns nullptr (x8 = xzr at entry,
    // b.hi to the mov x0, x8 epilogue, TERAMATI 0x3F2654).
    CHECK(script.GetPointerToScriptVariable(0) == nullptr);
    CHECK(script.PCPointer == &badType + 1);

    // ReadParametersForNewlyStartedScript.
    CRunningScript fresh;
    fresh.Init();
    std::vector<uint8> params;
    PutInt(params, 10);
    PutInt(params, 20);
    params.push_back(0);
    script.PCPointer = params.data();
    script.ReadParametersForNewlyStartedScript(&fresh);
    CHECK(fresh.Locals[0] == 10 && fresh.Locals[1] == 20);

    // Text labels: literal, length-prefixed, fixed 16.
    char label[32];
    std::vector<uint8> lit = {9, 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'};
    script.PCPointer = lit.data();
    script.ReadTextLabelFromScript(label, 8);
    CHECK(std::memcmp(label, "ABCDEFGH", 8) == 0);
    std::vector<uint8> lenPref = {14, 3, 'X', 'Y', 'Z'};
    script.PCPointer = lenPref.data();
    std::memset(label, 0xAA, sizeof(label));
    script.ReadTextLabelFromScript(label, 8);
    CHECK(std::memcmp(label, "XYZ\0\0\0\0\0", 8) == 0);
    std::vector<uint8> fixed = {15};
    for (int i = 0; i < 16; ++i)
        fixed.push_back('a' + i);
    script.PCPointer = fixed.data();
    script.ReadTextLabelFromScript(label, 4);
    CHECK(std::memcmp(label, "abcd", 4) == 0);
    CHECK(script.PCPointer == fixed.data() + 17);

    // UpdateCompareFlag AND/OR chains + Not flag.
    script.AndOrState = 0;
    script.NotForLatestExpression = 0;
    script.UpdateCompareFlag(1);
    CHECK(script.CmpFlag == 1);
    script.AndOrState = 2;
    script.UpdateCompareFlag(0);
    CHECK(script.CmpFlag == 0 && script.AndOrState == 1);
    script.AndOrState = 21;
    script.UpdateCompareFlag(1);
    CHECK(script.CmpFlag == 1 && script.AndOrState == 0);
    script.NotForLatestExpression = 1;
    script.UpdateCompareFlag(1);
    CHECK(script.CmpFlag == 0);

    // UpdatePC both signs.
    script.BaseAddressOfThisScript = code.data();
    script.UpdatePC(100);
    CHECK(script.PCPointer == CTheScripts::ScriptSpace + 100);
    script.UpdatePC(-5);
    CHECK(script.PCPointer == code.data() + 5);

    // CanAllowMissionReplay.
    std::memcpy(script.ScriptName, "desert5", 8);
    CHECK(!script.CanAllowMissionReplay());
    std::memcpy(script.ScriptName, "other\0\0\0", 8);
    CHECK(script.CanAllowMissionReplay());
    AllowMissionReplay = 3;
    CHECK(!script.CanAllowMissionReplay());
    AllowMissionReplay = 0;

    // Process dispatch + ProcessOneCommand (>2699 -> last range).
    std::vector<uint8> opcodes;
    PutU16(opcodes, 150);
    PutU16(opcodes, 0x8000 | 3000);
    script.PCPointer = opcodes.data();
    script.ActivateTime = 0;
    CHECK(script.Process() == false);
    CHECK(g_processCalls[1] == 1 && g_lastCommand == 150);
    CHECK(script.ProcessOneCommand() == 1);
    CHECK(g_processCalls[26] == 1 && g_lastCommand == 3000);
    CHECK(script.NotForLatestExpression == 1);

    // IsPedDead / emergency model / random validity / pad.
    uint8* ped0 = g_pedPool.at(0x9C8, 0);
    At<uint32>(ped0, 0x54C) = 0x37;
    CHECK(script.IsPedDead(reinterpret_cast<CPed*>(ped0)));
    At<uint32>(ped0, 0x54C) = 0x38;
    CHECK(script.IsPedDead(reinterpret_cast<CPed*>(ped0)));
    At<uint32>(ped0, 0x54C) = 0;
    CHECK(!script.IsPedDead(reinterpret_cast<CPed*>(ped0)));
    int32 model = 285;
    script.GetCorrectPedModelIndexForEmergencyServiceType(6, &model);
    CHECK(model == 2);
    model = 283;
    script.GetCorrectPedModelIndexForEmergencyServiceType(5, &model);
    CHECK(model == 283);
    CHECK(script.ThisIsAValidRandomCop(280, 1, 0, 0, 0, 0));
    CHECK(!script.ThisIsAValidRandomCop(283, 1, 1, 1, 1, 1));
    CHECK(script.ThisIsAValidRandomPed(7, 0, 1, 0));
    CHECK(!script.ThisIsAValidRandomPed(23, 1, 1, 1));
    g_padState[4] = -123;
    CHECK(script.GetPadState(0, 4) == -123);
    CHECK(script.GetPadState(1, 4) == 0);
    CHECK(script.GetPadState(0, 20) == 0);

    // GivePedScriptedTask to sequence (handle -1).
    script.GivePedScriptedTask(-1, nullptr, 0);
    CHECK(g_sequenceTasks == 1);

    // ShutdownThisScript: streamed count + brain ped bit clear.
    CTheScripts::StreamedScripts[2 * 40 + 8] = 5;
    script.bIsThisAStreamedScript = 1;
    script.ScriptBrainType = 0;
    script.Locals[0] = 0;
    At<uint64>(ped0, 0x58C) = 0x800000;
    script.ShutdownThisScript();
    CHECK(CTheScripts::StreamedScripts[2 * 40 + 8] == 4);
    CHECK(At<uint64>(ped0, 0x58C) == 0);
    script.bIsThisAStreamedScript = 0;
    script.ScriptBrainType = -1;

    // DoDeatharrestCheck.
    CTheScripts::OnAMissionFlag = 64;
    *reinterpret_cast<int32*>(CTheScripts::ScriptSpace + 64) = 1;
    g_restartDeath = true;
    script.StackDepth = 1;
    script.PCStack[0] = code.data();
    script.DoneDeatharrest = 0;
    script.DoDeatharrestCheck();
    CHECK(script.DoneDeatharrest == 1 && script.StackDepth == 0);
    CHECK(*reinterpret_cast<int32*>(CTheScripts::ScriptSpace + 64) == 0);
    g_restartDeath = false;

    // LocateCharCommand 3D inside box (opcode 254 -> result 1).
    script.AndOrState = 0;
    script.NotForLatestExpression = 0;
    std::vector<uint8> loc;
    PutInt(loc, 0);
    PutFloat(loc, 0); PutFloat(loc, 0); PutFloat(loc, 0);
    PutFloat(loc, 2); PutFloat(loc, 2); PutFloat(loc, 2);
    PutInt(loc, 1);
    script.PCPointer = loc.data();
    int indicatorsBefore = g_indicatorCalls;
    script.LocateCharCommand(254);
    CHECK(script.CmpFlag == 1);
    CHECK(g_indicatorCalls == indicatorsBefore + 1);

    // LocateCharChar 2D: ped0 at origin, ped1 at 5,5, radius 6.
    std::vector<uint8> loc2;
    PutInt(loc2, 0); PutInt(loc2, 0x100);
    PutFloat(loc2, 6); PutFloat(loc2, 6);
    PutInt(loc2, 0);
    script.PCPointer = loc2.data();
    script.LocateCharCharCommand(242);
    CHECK(script.CmpFlag == 1);

    // LocateCar / LocateObject 2D.
    std::vector<uint8> locCar;
    PutInt(locCar, 0);
    PutFloat(locCar, 1); PutFloat(locCar, 1); PutFloat(locCar, 1);
    PutFloat(locCar, 1); PutInt(locCar, 0);
    script.PCPointer = locCar.data();
    script.LocateCarCommand(429);
    CHECK(script.CmpFlag == 1);
    std::vector<uint8> locObj = locCar;
    script.PCPointer = locObj.data();
    script.LocateObjectCommand(1253);
    CHECK(script.CmpFlag == 1);  // object at 2,2 on the box edge: inside

    // Area checks.
    std::vector<uint8> area;
    PutInt(area, 0);
    PutFloat(area, -1); PutFloat(area, -1);
    PutFloat(area, 1); PutFloat(area, 1);
    PutInt(area, 0);
    script.PCPointer = area.data();
    script.CharInAreaCheckCommand(163);
    CHECK(script.CmpFlag == 1);
    script.PCPointer = area.data();
    script.CarInAreaCheckCommand(176);
    CHECK(script.CmpFlag == 1);
    script.PCPointer = area.data();
    script.ObjectInAreaCheckCommand(1257);
    CHECK(script.CmpFlag == 0);  // object 2,2 outside

    // Angled area: rectangle (0,0)-(10,0) depth 5 covers (5,2)-ish.
    std::vector<uint8> angled;
    PutInt(angled, 0);
    PutFloat(angled, -5); PutFloat(angled, -5);
    PutFloat(angled, 5); PutFloat(angled, -5);
    PutFloat(angled, 10);
    PutInt(angled, 1);
    script.PCPointer = angled.data();
    int highlightsBefore = g_highlightCalls;
    script.CharInAngledAreaCheckCommand(1526);
    CHECK(script.CmpFlag == 1);
    CHECK(g_highlightCalls == highlightsBefore + 1);
    std::vector<uint8> angledObj = angled;
    script.PCPointer = angledObj.data();
    script.ObjectInAngledAreaCheckCommand(2275);
    CHECK(script.CmpFlag == 1);

    // Flame angled (no handle operand).
    g_flameFound = true;
    g_flamePos = {0, 0, 0};
    std::vector<uint8> flame;
    PutFloat(flame, -5); PutFloat(flame, -5);
    PutFloat(flame, 5); PutFloat(flame, -5);
    PutFloat(flame, 10);
    PutInt(flame, 0);
    script.PCPointer = flame.data();
    script.FlameInAngledAreaCheckCommand(1837);
    CHECK(script.CmpFlag == 1);
    g_flameFound = false;

    // SetCharCoordinates on foot: ground z (10) + height (1.5).
    static void* vtable[32];
    static float setPosnZ = 0;
    vtable[0x78 / 8] = reinterpret_cast<void*>(
        +[](void*, float, float, float z, bool) { setPosnZ = z; });
    At<void*>(ped0, 0) = vtable;
    At<uint8>(ped0, 0x585) = 0;
    script.SetCharCoordinates(reinterpret_cast<CPed*>(ped0), 3, 4, -200,
                              false, true);
    CHECK(setPosnZ == 11.5f);

    // ScriptTaskPickUpObject with NULL anim -> anim-id ctor, secondary.
    std::vector<uint8> pickup;
    PutInt(pickup, 0); PutInt(pickup, 0);
    PutFloat(pickup, 0); PutFloat(pickup, 0); PutFloat(pickup, 0);
    PutInt(pickup, 1); PutInt(pickup, 2);
    pickup.push_back(9);
    for (char c : {'N', 'U', 'L', 'L', '\0', '\0', '\0', '\0'})
        pickup.push_back(static_cast<uint8>(c));
    pickup.push_back(9);
    for (int i = 0; i < 8; ++i)
        pickup.push_back('x');
    PutInt(pickup, 0);
    script.PCPointer = pickup.data();
    // ped intelligence pointer at +0x538 -> task manager at +8.
    static uint8 intelligence[0x100];
    At<void*>(ped0, 0x538) = intelligence;
    script.ScriptTaskPickUpObject(0x70A);
    CHECK(g_holdAnimId == 0xBF);
    CHECK(g_secondarySlot == 4);

    // PlayAnimScriptCommand opcode 0x605: flags from params.
    std::vector<uint8> play;
    PutInt(play, -1);
    play.push_back(9);
    for (int i = 0; i < 8; ++i)
        play.push_back('a');
    play.push_back(9);
    for (int i = 0; i < 8; ++i)
        play.push_back('g');
    PutFloat(play, 1.0f);  // speed
    PutInt(play, 0);       // -> flags base 0x10 (time<1)
    PutInt(play, 1);
    PutInt(play, 1);
    PutInt(play, 1);       // params[4] != 0 -> +8
    PutInt(play, 0);       // time
    script.PCPointer = play.data();
    int seqBefore = g_sequenceTasks;
    script.PlayAnimScriptCommand(0x605);
    CHECK(g_runAnimFlags == 0x18);
    CHECK(g_sequenceTasks == seqBefore + 1);

    if (failures == 0)
        std::printf("ALL PASS\n");
    return failures ? 1 : 0;
}
