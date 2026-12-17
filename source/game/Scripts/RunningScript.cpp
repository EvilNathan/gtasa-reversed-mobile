#include "RunningScript.h"

#include <cmath>
#include <cstddef>
#include <cstring>

#include "../Core/Vector.h"

// CRunningScript — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. 41/68 ledger symbols implemented here; the 27
// ProcessCommands<range> handlers are declared in the header only.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Quirks are kept as-is and noted where they look like original bugs.
//
// External classes not yet reversed (or owned by another worker) are
// declared minimally below with their original mangled names; raw
// offsets are TERAMATI from the disassembly. Coordinator dedupe:
// minimal CTheScripts/CPed/CPools/CTask* declarations vs the real
// headers (TheScripts.h placeholder CRunningScript first).

class CEntity;
class CVehicle;
class CObject;
class RwTexture;
enum AnimationId : int32;
enum AssocGroupId : int32;

class CTheScripts {
public:
    static uint8 DbgFlag;                            // 0x7414F0
    static uint8 ScriptSpace[];                      // 0x9A2038
    static uint8 LocalVariablesForCurrentMission[];  // 0x9F4C70
    static uint8 StreamedScripts[];                  // 0x9F6DC0
    static int32 OnAMissionFlag;                     // 0x9F83F8
    static uint16 CommandsExecuted;                  // 0x9FF05A
    static uint8 FailCurrentMission;                 // 0x9FF399
    static void ReinitialiseSwitchStatementData();
    static bool IsPedStopped(CPed* ped);
    static void ClearSpaceForMissionEntity(const CVector& pos, CEntity* entity);
    static void DrawDebugSquare(float x1, float y1, float x2, float y2);
    static void DrawDebugAngledSquare(float, float, float, float,
                                      float, float, float, float);
    static void HighlightImportantAngledArea(unsigned long long id, float, float, float,
                                             float, float, float, float,
                                             float, float);
};

extern int32 ScriptParams[];        // 0xA001AC
extern int32 AllowMissionReplay;    // 0xD2D608
extern int32 missionReplaySetting;  // 0xD2D614

class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
    static float ms_fTimeStep;
    static float ms_fOldTimeStep;
};
class CCutsceneMgr {
public:
    static bool IsCutsceneSkipButtonBeingPressed();
};
class CHud {
public:
    static uint8 m_BigMessage[];
};
class CWorld {
public:
    static float FindGroundZForCoord(float x, float y);
    static uint8 PlayerInFocus;
    static uint8 Players[];  // CPlayerInfo[2], stride 0x1D8
};
class CPlayerInfo {
public:
    bool IsRestartingAfterDeath();
    bool IsRestartingAfterArrest();
};
class CMessages {
public:
    static void ClearSmallMessagesOnly();
};
class CShadows {
public:
    static void RenderIndicatorShadow(unsigned long long id, uint8 type, RwTexture* tex,
                                      CVector* pos, float a, float b,
                                      float c, float d, int16 e);
};
class CGeneral {
public:
    static float GetRadianAngleBetweenPoints(float, float, float, float);
};
class CShotInfo {
public:
    static bool GetPositionOfPossibleFlame(uint8 index, CVector& out);
};
class CAudioEngine {
public:
    void ReportFrontendAudioEvent(int32 event, float a, float b);
};
extern CAudioEngine AudioEngine;
class CPad {
public:
    static CPad* GetPad(int32 index);
};
class CStreamedScripts {
public:
    int32 GetStreamedScriptWithThisStartAddress(uint8* address);
};
class CPools {
public:
    static void* ms_pPedPool;
    static void* ms_pVehiclePool;
    static void* ms_pObjectPool;
};
class CPed {
public:
    bool IsPlayer() const;
};
class CPedGroup {
public:
    void Teleport(const CVector& pos);
};
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed* ped);
};
class CPedGroupMembership {
public:
    bool IsLeader(const CPed* ped) const;
};
class CPedGroupIntelligence {
public:
    void SetScriptCommandTask(CPed* ped, const class CTask& task);
    CTask* GetTaskScriptCommand(CPed* ped) const;
};
class CTask {
public:
    virtual ~CTask();
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskSimple : public CTask {
public:
    CTaskSimple();
};
class CTaskSimpleFinishBrain : public CTaskSimple {};
class CScriptedBrainTaskStore {
public:
    static bool SetTask(CPed* ped, CTask* task);
};
class CTaskComplexSequence : public CTask {
public:
    void AddTask(CTask* task);
};
class CTaskSequences {
public:
    static int32 ms_iActiveSequence;
    static uint8 ms_taskSequence[];  // CTaskComplexSequence[64], stride 0x70
};
class CEvent {};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 type, CTask* task, bool a);
    ~CEventScriptCommand();
};
class CEventGroup {
public:
    CEvent* Add(CEvent& event, bool a);
};
class CPedScriptedTaskRecordData {
public:
    void Set(CPed* ped, int32 priority, const CTask* task);
    void Set(CPed* ped, int32 priority, const CEventScriptCommand* event);
    void SetAsAttractorScriptTask(CPed* ped, int32 priority, const CTask* task);
    void SetAsGroupTask(CPed* ped, int32 priority, const CTask* task);
};
class CPedScriptedTaskRecord {
public:
    static int32 GetVacantSlot();
    static uint8 ms_scriptedTasks[];  // record data, stride 40
};
class CTaskManager {
public:
    void SetTaskSecondary(CTask* task, int32 slot);
};
class CTaskSimpleHoldEntity : public CTask {
public:
    CTaskSimpleHoldEntity(CEntity* entity, const CVector* offset, uint8 a,
                          uint8 b, AnimationId anim, AssocGroupId group,
                          bool c);
    CTaskSimpleHoldEntity(CEntity* entity, const CVector* offset, uint8 a,
                          uint8 b, const char* anim, const char* group,
                          int32 c);
};
class CTaskSimpleAffectSecondaryBehaviour : public CTask {
public:
    CTaskSimpleAffectSecondaryBehaviour(bool a, int32 b, CTask* task);
};
class CTaskSimpleRunNamedAnim : public CTask {
public:
    CTaskSimpleRunNamedAnim(const char* anim, const char* group, int32 flags,
                            float speed, int32 time, bool a, bool b, bool c,
                            bool d);
};
class CEntity {
public:
    float GetDistanceFromCentreOfMassToBaseOfModel();
};

namespace {

// Pool object lookup exactly as inlined in the original: negative
// handle or generation-byte mismatch yields nullptr (no bounds check
// on the index — quirk kept).
template <typename T>
T* PoolGet(void* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint8* objects = *reinterpret_cast<uint8**>(pool);
    uint8* flags = *reinterpret_cast<uint8**>(static_cast<uint8*>(pool) + 8);
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(objects + index * stride);
}
CPed* GetPed(int32 handle) { return PoolGet<CPed>(CPools::ms_pPedPool, handle, 0x9C8); }
CVehicle* GetVehicle(int32 handle) {
    return PoolGet<CVehicle>(CPools::ms_pVehiclePool, handle, 0xC68);
}
CObject* GetObject(int32 handle) {
    return PoolGet<CObject>(CPools::ms_pObjectPool, handle, 0x220);
}

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Local variable slot: ThisMustBeTheOnlyMissionRunning selects the
// shared mission locals instead of this script's own Locals.
int32* LocalSlot(CRunningScript* script, uint32 index) {
    if (script->ThisMustBeTheOnlyMissionRunning == 0)
        return &script->Locals[index];
    return reinterpret_cast<int32*>(CTheScripts::LocalVariablesForCurrentMission) + index;
}
int32* GlobalSlot(uint32 byteOffset) {
    return reinterpret_cast<int32*>(CTheScripts::ScriptSpace + byteOffset);
}

uint16 ReadU16(const uint8* p) {
    uint16 v;
    std::memcpy(&v, p, 2);
    return v;
}
int16 ReadS16(const uint8* p) {
    int16 v;
    std::memcpy(&v, p, 2);
    return v;
}
int32 ReadS32(const uint8* p) {
    int32 v;
    std::memcpy(&v, p, 4);
    return v;
}

// Array index variable value: size-field sign selects global (full
// int32) vs local (uint16 for local arrays, int32 for global arrays —
// the asymmetry is in the original, see CollectParameters).
int32 ArrayIndexValue(CRunningScript* script, const uint8* pc, bool localArray) {
    uint16 var = ReadU16(pc + 3);
    if (ReadS16(pc + 5) < 0)
        return *GlobalSlot(var);
    int32* slot = LocalSlot(script, var);
    return localArray ? static_cast<uint16>(*slot) : *slot;
}

// One CollectParameters-style operand at pc (pc[0] = type). Returns
// the value and operand byte length; unknown type: length 1, value 0,
// *known = false.
int32 ReadOperand(CRunningScript* script, const uint8* pc, int32& length,
                  bool& known) {
    known = true;
    switch (static_cast<int8>(pc[0])) {
    case 1:
    case 6:
        length = 5;
        return ReadS32(pc + 1);
    case 2:
        length = 3;
        return *GlobalSlot(ReadU16(pc + 1));
    case 3:
        length = 3;
        return *LocalSlot(script, ReadU16(pc + 1));
    case 4:
        length = 2;
        return static_cast<int8>(pc[1]);
    case 5:
        length = 3;
        return ReadS16(pc + 1);
    case 7: {
        length = 7;
        int32 index = ArrayIndexValue(script, pc, false);
        return *GlobalSlot(ReadU16(pc + 1) + (index << 2));
    }
    case 8: {
        length = 7;
        int32 index = ArrayIndexValue(script, pc, true);
        return *LocalSlot(script, ReadU16(pc + 1) + index);
    }
    default:
        known = false;
        length = 1;
        return 0;
    }
}

// StoreParameters-style operand; only types 2/3/7/8 store anything.
int32 StoreOperand(CRunningScript* script, const uint8* pc, int32 value) {
    switch (static_cast<int8>(pc[0])) {
    case 2:
        *GlobalSlot(ReadU16(pc + 1)) = value;
        return 3;
    case 3:
        *LocalSlot(script, ReadU16(pc + 1)) = value;
        return 3;
    case 7: {
        int32 index = ArrayIndexValue(script, pc, false);
        *GlobalSlot(ReadU16(pc + 1) + (index << 2)) = value;
        return 7;
    }
    case 8: {
        int32 index = ArrayIndexValue(script, pc, true);
        *LocalSlot(script, ReadU16(pc + 1) + index) = value;
        return 7;
    }
    default:
        return 1;
    }
}

float ParamFloat(int32 index) {
    float f;
    std::memcpy(&f, &ScriptParams[index], 4);
    return f;
}

// Entity position: matrix at +0x18 (pos at matrix+0x30) else +0x08.
CVector EntityPos(void* entity) {
    uint8* matrix = At<uint8*>(entity, 0x18);
    const float* p = reinterpret_cast<const float*>(
        matrix ? matrix + 0x30 : static_cast<uint8*>(entity) + 8);
    return {p[0], p[1], p[2]};
}
// Ped, or its vehicle when the in-vehicle bit (byte +0x585 bit 0) is
// set and the vehicle pointer (+0x708) is non-null.
void* PedOrVehicle(CPed* ped) {
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708))
        return At<void*>(ped, 0x708);
    return ped;
}
bool PedInVehicle(CPed* ped) { return At<uint8>(ped, 0x585) & 1; }

bool InBox(float v, float centre, float radius) {
    return !(v < centre - radius) && !(v > centre + radius);
}
bool InRange(float v, float lo, float hi) { return v >= lo && v <= hi; }

// Indicator shadow over an axis-aligned box (Locate/Area families).
// 3D form keeps centreZ unless <= -100; 2D form always ground+2.
void DrawIndicator(CRunningScript* script, float minX, float maxX, float minY,
                   float maxY, float centreZ, bool useZ) {
    float cx = (std::fmin(minX, maxX) + std::fmax(minX, maxX)) * 0.5f;
    float cy = (std::fmin(minY, maxY) + std::fmax(minY, maxY)) * 0.5f;
    float cz = centreZ;
    if (!useZ || !(cz > -100.0f))
        cz = CWorld::FindGroundZForCoord(cx, cy) + 2.0f;
    CVector pos{cx, cy, cz};
    // Original id: this + PCPointer as an integer (quirk kept).
    uint64 id = reinterpret_cast<uintptr_t>(script) +
                reinterpret_cast<uintptr_t>(script->PCPointer);
    CShadows::RenderIndicatorShadow(id, 2, nullptr, &pos,
                                    std::fmax(minX, maxX) - cx,
                                    cy - std::fmin(minY, maxY), 0.0f, 0.0f, 0);
}

}  // namespace

int32* CRunningScript::GetPointerToLocalVariable(uint32 index) {  // 0x3F19C8
    return LocalSlot(this, index);
}

int32* CRunningScript::GetPointerToLocalArrayElement(uint32 base, uint16 index,
                                                     uint8 size) {  // 0x3F19F4
    return LocalSlot(this, base + size * index);
}

void CRunningScript::ReadArrayInformation(int32 advancePC, uint16* outBase,
                                          int32* outIndex) {  // 0x3F1A28
    const uint8* pc = PCPointer;
    *outBase = ReadU16(pc);
    uint16 var = ReadU16(pc + 2);
    *outIndex = ReadS16(pc + 4) < 0 ? *GlobalSlot(var)
                                    : *LocalSlot(this, var);
    if (advancePC)
        PCPointer = const_cast<uint8*>(pc) + 6;
}

bool CRunningScript::CanAllowMissionReplay() {  // 0x3F1F7C
    // Quirk: script named "desert5" never allows mission replay.
    if (std::strcmp(ScriptName, "desert5") == 0)
        return false;
    return AllowMissionReplay == 0 && missionReplaySetting != 0;
}

void CRunningScript::CollectParameters(int16 count) {  // 0x3F1FCC
    // Iteration count is the uint16 value; unknown operand types
    // advance PC by 1 and leave the ScriptParams slot untouched.
    for (uint32 i = 0; i < static_cast<uint16>(count); ++i) {
        int32 length;
        bool known;
        int32 value = ReadOperand(this, PCPointer, length, known);
        PCPointer += length;
        if (known)
            ScriptParams[i] = value;
    }
}

int32 CRunningScript::CollectNextParameterWithoutIncreasingPC() {  // 0x3F2144
    uint8* saved = PCPointer;
    int32 length;
    bool known;
    int32 value = ReadOperand(this, PCPointer, length, known);
    PCPointer = saved;
    return known ? value : -1;
}

void CRunningScript::StoreParameters(int16 count) {  // 0x3F22D0
    if (count < 1)
        return;
    for (uint32 i = 0; i < static_cast<uint16>(count); ++i)
        PCPointer += StoreOperand(this, PCPointer, ScriptParams[i]);
}

void CRunningScript::ReadParametersForNewlyStartedScript(
    CRunningScript* script) {  // 0x3F2440
    // Operands terminated by a 0 type byte; values go to the new
    // script's Locals[0..] directly (not mission locals).
    for (int32 i = 0;; ++i) {
        if (static_cast<int8>(*PCPointer) == 0) {
            ++PCPointer;
            return;
        }
        int32 length;
        bool known;
        int32 value = ReadOperand(this, PCPointer, length, known);
        PCPointer += length;
        if (known)
            script->Locals[i] = value;
        // Unknown type: original writes an uninitialised register;
        // BELUM TERBUKTI what lands in Locals[i] — left untouched.
    }
}

uint16 CRunningScript::GetIndexOfGlobalVariable() {  // 0x3F25C4
    const uint8* pc = PCPointer;
    int8 type = static_cast<int8>(pc[0]);
    if (type == 2) {
        PCPointer += 3;
        return ReadU16(pc + 1);
    }
    if (type == 7) {
        int32 index = ArrayIndexValue(this, pc, false);
        PCPointer += 7;
        return static_cast<uint16>(ReadU16(pc + 1) + (index << 2));
    }
    PCPointer += 1;
    return static_cast<uint16>(type);  // quirk: returns the type byte
}

int32* CRunningScript::GetPointerToScriptVariable(uint8) {  // 0x3F2654
    // Argument is unused in the original; type comes from the PC.
    const uint8* pc = PCPointer;
    int8 type = static_cast<int8>(pc[0]);
    switch (type) {
    case 2:
    case 10:
    case 16:
        PCPointer += 3;
        return GlobalSlot(ReadU16(pc + 1));
    case 3:
    case 11:
    case 17:
        PCPointer += 3;
        return LocalSlot(this, ReadU16(pc + 1));
    case 7:
    case 12:
    case 18: {
        int32 index = ArrayIndexValue(this, pc, false);
        int32 shift = type == 18 ? 4 : type == 12 ? 3 : 2;
        PCPointer += 7;
        return GlobalSlot(ReadU16(pc + 1) + (index << shift));
    }
    case 8:
    case 13:
    case 19: {
        int32 index = ArrayIndexValue(this, pc, true);
        // TERAMATI 0x3F2750 ubfiz w9,w11,#2,#16: type19 offset
        // is (index & 0xFFFF) << 2 (18 bits), NOT truncated to
        // 16 bits (r4 orig-rev = 0x40000 at index 0x4001).
        uint32 offset = type == 19 ? ((index & 0xFFFF) << 2)
                        : type == 13 ? ((index & 0xFFFF) << 1)
                                     : (index & 0xFFFF);
        PCPointer += 7;
        return LocalSlot(this, ReadU16(pc + 1) + offset);
    }
    default:
        PCPointer += 1;
        return nullptr;  // TERAMATI @0x3F27F4: x8=0 fallback
    }
}

void CRunningScript::Init() {  // 0x3F2818
    std::memcpy(ScriptName, "noname", 7);  // byte 7 untouched (quirk)
    pNext = nullptr;
    pPrevious = nullptr;
    // +0x18..+0x69 zeroed (base, PC, stack, StackDepth).
    std::memset(&BaseAddressOfThisScript, 0, 0x52);
    ActivateTime = 0;
    std::memset(Locals, 0, sizeof(Locals));
    bActive = 0;
    CmpFlag = 0;
    IsThisAMissionScript = 0;
    bIsThisAStreamedScript = 0;
    bIsThisAMiniGameScript = 0;
    ScriptBrainType = -1;
    AndOrState = 0;
    NotForLatestExpression = 0;
    DeatharrestCheckEnabled = 1;
    DoneDeatharrest = 0;
    EndOfScriptedCutscenePC = 0;
    ThisMustBeTheOnlyMissionRunning = 0;
}

void CRunningScript::AddScriptToList(CRunningScript** list) {  // 0x3F3710
    pNext = *list;
    pPrevious = nullptr;
    if (*list)
        (*list)->pPrevious = this;
    *list = this;
}

void CRunningScript::RemoveScriptFromList(CRunningScript** list) {  // 0x3F38B4
    // Does not clear own pNext/pPrevious (quirk kept).
    if (pPrevious)
        pPrevious->pNext = pNext;
    else
        *list = pNext;
    if (pNext)
        pNext->pPrevious = pPrevious;
}

void CRunningScript::UpdatePC(int32 offset) {  // 0x3F4434
    PCPointer = offset >= 0 ? CTheScripts::ScriptSpace + offset
                            : BaseAddressOfThisScript - offset;
}

void CRunningScript::UpdateCompareFlag(uint8 result) {  // 0x416474
    uint8 value = NotForLatestExpression ? (result == 0) : result;
    if (AndOrState == 0) {
        CmpFlag = value;
    } else if (AndOrState <= 8) {
        CmpFlag = CmpFlag & value;
        --AndOrState;
    } else if (AndOrState >= 21 && AndOrState <= 28) {
        CmpFlag = CmpFlag | value;
        AndOrState = AndOrState == 21 ? 0 : AndOrState - 1;
    }
    // Other AndOrState values: no-op (quirk kept).
}

void CRunningScript::ReadTextLabelFromScript(char* out, uint8 length) {  // 0x3F1A8C
    const uint8* pc = PCPointer;
    int8 type = static_cast<int8>(pc[0]);
    auto copyFrom = [&](const void* src, uint8 len) {
        // Original tail-calls strncpy(out, src, len) with len clamped
        // to 16 unless the type forces 8.
        std::strncpy(out, static_cast<const char*>(src), len);
    };
    uint8 clamped = length > 15 ? 16 : length;
    switch (type) {
    case 9:  // 8-byte literal
        std::memcpy(out, pc + 1, 8);
        PCPointer += 9;
        return;
    case 10:  // global var, 8 bytes
        PCPointer += 3;
        copyFrom(GlobalSlot(ReadU16(pc + 1)), 8);
        return;
    case 11:  // local var, 8 bytes
        PCPointer += 3;
        copyFrom(LocalSlot(this, ReadU16(pc + 1)), 8);
        return;
    case 16:  // global var, clamped length
        PCPointer += 3;
        copyFrom(GlobalSlot(ReadU16(pc + 1)), clamped);
        return;
    case 17:  // local var, clamped length
        PCPointer += 3;
        copyFrom(LocalSlot(this, ReadU16(pc + 1)), clamped);
        return;
    case 12:
    case 18: {  // global array of 8- resp. 16-byte strings
        int32 index = ArrayIndexValue(this, pc, false);
        PCPointer += 7;
        if (type == 12)
            copyFrom(GlobalSlot(ReadU16(pc + 1) + (index << 3)), 8);
        else
            copyFrom(GlobalSlot(ReadU16(pc + 1) + (index << 4)), clamped);
        return;
    }
    case 13:
    case 19: {  // local array of 8- resp. 16-byte strings
        int32 index = ArrayIndexValue(this, pc, true);
        PCPointer += 7;
        if (type == 13)
            copyFrom(LocalSlot(this, ReadU16(pc + 1) + index * 2), 8);
        else
            copyFrom(LocalSlot(this, ReadU16(pc + 1) + index * 4), clamped);
        return;
    }
    case 14: {  // length-prefixed literal, zero-padded to length
        int8 len = static_cast<int8>(pc[1]);
        PCPointer += 2;
        if (len >= 1) {
            std::memcpy(out, PCPointer, len);
            PCPointer += len;
        }
        if (static_cast<uint8>(len) < length)
            std::memset(out + static_cast<uint8>(len), 0,
                        length - static_cast<uint8>(len));
        return;
    }
    case 15: {  // fixed 16-byte literal, copy min(length,16)
        PCPointer += 17;
        std::memcpy(out, pc + 1, length >= 16 ? 16 : length);
        return;
    }
    default:
        PCPointer += 1;  // out untouched (quirk kept)
        return;
    }
}

void CRunningScript::ShutdownThisScript() {  // 0x3F3734
    bActive = 0;
    if (bIsThisAStreamedScript) {
        auto* streamed = reinterpret_cast<CStreamedScripts*>(
            CTheScripts::StreamedScripts);
        int32 index = streamed->GetStreamedScriptWithThisStartAddress(
            BaseAddressOfThisScript);
        // Entry stride 40, usage count byte at +8, decremented.
        --CTheScripts::StreamedScripts[index * 40 + 8];
    }
    int8 brain = ScriptBrainType;
    if (brain < 0 || brain > 5)
        return;
    int32 handle = *LocalSlot(this, 0);
    if (handle < 0)
        return;
    if (brain == 0 || brain == 2 || brain == 3 || brain == 5) {
        CPed* ped = GetPed(handle);
        if (!ped)
            return;
        // Clear scripted-brain bit 23 in the qword at ped+0x58C.
        At<uint64>(ped, 0x58C) &= ~uint64(0x800000);
        if (brain == 5) {
            void* mem = CTask::operator new(0x10);
            auto* task = new (mem) CTaskSimpleFinishBrain();
            CScriptedBrainTaskStore::SetTask(ped, task);
        }
    } else {  // brain 1 or 4: object
        CObject* object = GetObject(handle);
        if (!object)
            return;
        uint32& flags = At<uint32>(object, 0x1A4);
        flags = (flags & 0xFFCFFFFF) | 0x100000;
    }
}

bool CRunningScript::Process() {  // 0x3F3F18
    if (EndOfScriptedCutscenePC != 0 &&
        CCutsceneMgr::IsCutsceneSkipButtonBeingPressed()) {
        At<uint16>(CHud::m_BigMessage, 0x100) = 0;
        UpdatePC(EndOfScriptedCutscenePC);
        EndOfScriptedCutscenePC = 0;
        ActivateTime = 0;
    }
    if (IsThisAMissionScript)
        DoDeatharrestCheck();
    if (ThisMustBeTheOnlyMissionRunning &&
        CTheScripts::FailCurrentMission == 1 && StackDepth >= 1) {
        StackDepth = 0;
        PCPointer = PCStack[0];
    }
    CTheScripts::ReinitialiseSwitchStatementData();
    if (CTimer::m_snTimeInMilliseconds >= ActivateTime) {
        int8 result;
        do {
            ++CTheScripts::CommandsExecuted;
            int16 opcode = ReadS16(PCPointer);
            PCPointer += 2;
            NotForLatestExpression = (opcode >> 15) & 1;
            int32 command = opcode & 0x7FFF;
            // Original dispatches via a pointer-to-member table;
            // command > 2699 falls into the last range (quirk kept).
            switch (command > 2699 ? 26 : command / 100) {
            case 0: result = ProcessCommands0To99(command); break;
            case 1: result = ProcessCommands100To199(command); break;
            case 2: result = ProcessCommands200To299(command); break;
            case 3: result = ProcessCommands300To399(command); break;
            case 4: result = ProcessCommands400To499(command); break;
            case 5: result = ProcessCommands500To599(command); break;
            case 6: result = ProcessCommands600To699(command); break;
            case 7: result = ProcessCommands700To799(command); break;
            case 8: result = ProcessCommands800To899(command); break;
            case 9: result = ProcessCommands900To999(command); break;
            case 10: result = ProcessCommands1000To1099(command); break;
            case 11: result = ProcessCommands1100To1199(command); break;
            case 12: result = ProcessCommands1200To1299(command); break;
            case 13: result = ProcessCommands1300To1399(command); break;
            case 14: result = ProcessCommands1400To1499(command); break;
            case 15: result = ProcessCommands1500To1599(command); break;
            case 16: result = ProcessCommands1600To1699(command); break;
            case 17: result = ProcessCommands1700To1799(command); break;
            case 18: result = ProcessCommands1800To1899(command); break;
            case 19: result = ProcessCommands1900To1999(command); break;
            case 20: result = ProcessCommands2000To2099(command); break;
            case 21: result = ProcessCommands2100To2199(command); break;
            case 22: result = ProcessCommands2200To2299(command); break;
            case 23: result = ProcessCommands2300To2399(command); break;
            case 24: result = ProcessCommands2400To2499(command); break;
            case 25: result = ProcessCommands2500To2599(command); break;
            default: result = ProcessCommands2600To2699(command); break;
            }
        } while (static_cast<uint8>(result) == 0);
    }
    return false;  // original always returns 0 (quirk kept)
}

int8 CRunningScript::ProcessOneCommand() {  // 0x3F445C
    ++CTheScripts::CommandsExecuted;
    int16 opcode = ReadS16(PCPointer);
    PCPointer += 2;
    NotForLatestExpression = (opcode >> 15) & 1;
    int32 command = opcode & 0x7FFF;
    switch (command > 2699 ? 26 : command / 100) {
    case 0: return ProcessCommands0To99(command);
    case 1: return ProcessCommands100To199(command);
    case 2: return ProcessCommands200To299(command);
    case 3: return ProcessCommands300To399(command);
    case 4: return ProcessCommands400To499(command);
    case 5: return ProcessCommands500To599(command);
    case 6: return ProcessCommands600To699(command);
    case 7: return ProcessCommands700To799(command);
    case 8: return ProcessCommands800To899(command);
    case 9: return ProcessCommands900To999(command);
    case 10: return ProcessCommands1000To1099(command);
    case 11: return ProcessCommands1100To1199(command);
    case 12: return ProcessCommands1200To1299(command);
    case 13: return ProcessCommands1300To1399(command);
    case 14: return ProcessCommands1400To1499(command);
    case 15: return ProcessCommands1500To1599(command);
    case 16: return ProcessCommands1600To1699(command);
    case 17: return ProcessCommands1700To1799(command);
    case 18: return ProcessCommands1800To1899(command);
    case 19: return ProcessCommands1900To1999(command);
    case 20: return ProcessCommands2000To2099(command);
    case 21: return ProcessCommands2100To2199(command);
    case 22: return ProcessCommands2200To2299(command);
    case 23: return ProcessCommands2300To2399(command);
    case 24: return ProcessCommands2400To2499(command);
    case 25: return ProcessCommands2500To2599(command);
    default: return ProcessCommands2600To2699(command);
    }
}

bool CRunningScript::IsPedDead(CPed* ped) {  // 0x3F418C
    uint32 state = At<uint32>(ped, 0x54C);
    return (state & ~1u) == 0x36 || state == 0x38;
}

void CRunningScript::GivePedScriptedTask(int32 pedHandle, CTask* task,
                                         int32 priority) {  // 0x3F41B0
    if (pedHandle == -1) {
        auto* sequence = reinterpret_cast<CTaskComplexSequence*>(
            CTaskSequences::ms_taskSequence +
            CTaskSequences::ms_iActiveSequence * 0x70);
        sequence->AddTask(task);
        return;
    }
    CPed* ped = GetPed(pedHandle);
    CPedGroup* group = CPedGroups::GetPedsGroup(ped);
    CPed* brainPed = nullptr;
    int8 brain = ScriptBrainType;
    if (brain == 0 || brain == 2 || brain == 3 || brain == 5)
        brainPed = GetPed(*LocalSlot(this, 0));
    if (brainPed != ped) {
        // Attractor/brain ped already scripted: drop the new task.
        if (At<uint64>(ped, 0x58C) & 0x800000) {
            if (task)
                delete task;
            return;
        }
    }
    auto record = [] {
        return reinterpret_cast<CPedScriptedTaskRecordData*>(
            CPedScriptedTaskRecord::ms_scriptedTasks +
            CPedScriptedTaskRecord::GetVacantSlot() * 40);
    };
    if (brainPed && brain == 5) {
        if (CScriptedBrainTaskStore::SetTask(ped, task))
            record()->SetAsAttractorScriptTask(ped, priority, task);
        return;
    }
    if (group && !ped->IsPlayer()) {
        auto* intelligence = reinterpret_cast<CPedGroupIntelligence*>(
            reinterpret_cast<uint8*>(group) + 0x60);
        intelligence->SetScriptCommandTask(ped, *task);
        CTask* groupTask = intelligence->GetTaskScriptCommand(ped);
        record()->SetAsGroupTask(ped, priority, groupTask);
        return;
    }
    CEventScriptCommand event(3, task, false);
    auto* eventGroup = reinterpret_cast<CEventGroup*>(
        At<uint8*>(ped, 0x538) + 0xC8);
    CEvent* added = eventGroup->Add(event, false);
    if (added)
        record()->Set(ped, priority,
                      static_cast<const CEventScriptCommand*>(added));
}

void CRunningScript::GetCorrectPedModelIndexForEmergencyServiceType(
    int32 type, int32* model) {  // 0x3F72B8
    if (type != 6)
        return;
    switch (*model) {
    case 280:
    case 281:
    case 282:
    case 284: *model = 0; break;
    case 283: *model = 7; break;
    case 285: *model = 2; break;
    case 286: *model = 4; break;
    case 287: *model = 5; break;
    default: break;
    }
}

void CRunningScript::SetCharCoordinates(CPed* ped, float x, float y, float z,
                                        bool teleportGroup,
                                        bool addHeight) {  // 0x3F7330
    void* vehicle = (At<uint8>(ped, 0x585) & 1) ? At<void*>(ped, 0x708)
                                                 : nullptr;
    if (!(z > -100.0f))
        z = CWorld::FindGroundZForCoord(x, y);
    auto setPosn = [](void* entity, float px, float py, float pz) {
        // CPlaceable::SetPosn(float,float,float,bool) via vtable+0x78.
        using Fn = void (*)(void*, float, float, float, bool);
        Fn fn = reinterpret_cast<Fn>(At<void*>(At<void*>(entity, 0), 0x78));
        fn(entity, px, py, pz, false);
    };
    if (vehicle) {
        z += reinterpret_cast<CEntity*>(vehicle)
                 ->GetDistanceFromCentreOfMassToBaseOfModel();
        // Original compares vehicle type (+0x734) against 9 and 5 but
        // both paths converge — dead check, noted not reproduced.
        setPosn(vehicle, x, y, z);
        CVector pos{x, y, z};
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(vehicle));
        return;
    }
    if (addHeight)
        z += reinterpret_cast<CEntity*>(ped)
                 ->GetDistanceFromCentreOfMassToBaseOfModel();
    CVector pos{x, y, z};
    CTheScripts::ClearSpaceForMissionEntity(
        pos, reinterpret_cast<CEntity*>(ped));
    CPedGroup* group = CPedGroups::GetPedsGroup(ped);
    if (group && teleportGroup &&
        reinterpret_cast<CPedGroupMembership*>(
            reinterpret_cast<uint8*>(group) + 0x10)
            ->IsLeader(ped)) {
        group->Teleport(pos);
    } else {
        setPosn(ped, x, y, z);
    }
}

void CRunningScript::ScriptTaskPickUpObject(int32 commandId) {  // 0x3F8A3C
    CollectParameters(7);
    int32 pedHandle = ScriptParams[0];
    CObject* object = GetObject(ScriptParams[1]);
    CVector offset{ParamFloat(2), ParamFloat(3), ParamFloat(4)};
    uint8 a = static_cast<uint8>(ScriptParams[5]);
    uint8 b = static_cast<uint8>(ScriptParams[6]);
    char animName[24];
    char groupName[16];
    ReadTextLabelFromScript(animName, 24);
    ReadTextLabelFromScript(groupName, 16);
    bool nullAnim = std::strcmp(animName, "NULL") == 0 ||
                    std::strcmp(groupName, "NULL") == 0;
    CollectParameters(1);
    int32 last = ScriptParams[0];
    void* mem = CTask::operator new(0x58);
    CTask* task;
    if (nullAnim)
        task = new (mem) CTaskSimpleHoldEntity(
            reinterpret_cast<CEntity*>(object), &offset, a, b,
            static_cast<AnimationId>(0xBF), static_cast<AssocGroupId>(0),
            false);
    else
        task = new (mem) CTaskSimpleHoldEntity(
            reinterpret_cast<CEntity*>(object), &offset, a, b, animName,
            groupName, last == 0 ? 24 : 16);
    if (pedHandle == -1) {
        if (commandId == 0x70A) {
            void* wrapMem = CTask::operator new(0x20);
            auto* wrapped = new (wrapMem)
                CTaskSimpleAffectSecondaryBehaviour(true, 4, task);
            auto* sequence = reinterpret_cast<CTaskComplexSequence*>(
                CTaskSequences::ms_taskSequence +
                CTaskSequences::ms_iActiveSequence * 0x70);
            sequence->AddTask(wrapped);
        }
        return;  // otherwise the task leaks (quirk kept)
    }
    CPed* ped = GetPed(pedHandle);
    auto* taskManager = reinterpret_cast<CTaskManager*>(
        At<uint8*>(ped, 0x538) + 8);
    taskManager->SetTaskSecondary(task, commandId == 0x70A ? 4 : 0);
    auto* record = reinterpret_cast<CPedScriptedTaskRecordData*>(
        CPedScriptedTaskRecord::ms_scriptedTasks +
        CPedScriptedTaskRecord::GetVacantSlot() * 40);
    record->Set(ped, commandId, task);
}

void CRunningScript::PlayAnimScriptCommand(int32 commandId) {  // 0x3FF208
    CollectParameters(1);
    int32 pedHandle = ScriptParams[0];
    char animName[24];
    char groupName[16];
    ReadTextLabelFromScript(animName, 24);
    ReadTextLabelFromScript(groupName, 16);
    bool a = true;
    bool b = false;
    if (commandId == 0x812) {
        CollectParameters(6);
        a = false;
    } else if (commandId == 0x605 || commandId == 0xA1A) {
        CollectParameters(6);
    } else if (commandId == 0x88A) {
        CollectParameters(8);
        a = ScriptParams[6] != 0;
        b = ScriptParams[7] != 0;
    }
    float speed = ParamFloat(0);
    int32 flags;
    if (ScriptParams[1] != 0)
        flags = 0x12;
    else if (ScriptParams[5] < 1 || ScriptParams[4] != 0)
        flags = 0x10;
    else
        flags = 0x12;
    if (ScriptParams[2] == 0)
        flags |= 0x40;
    if (ScriptParams[3] == 0)
        flags |= 0x80;
    if (ScriptParams[4] != 0)
        flags |= 8;
    if (commandId == 0xA1A)
        flags |= 0x400;
    int32 time = ScriptParams[5] < 1 ? -1 : ScriptParams[5];
    // Quirk: last-but-one bool is !(ms_iActiveSequence sign bit).
    bool c = CTaskSequences::ms_iActiveSequence >= 0;
    void* mem = CTask::operator new(0x78);
    CTask* task = new (mem) CTaskSimpleRunNamedAnim(
        animName, groupName, flags, speed, time, !a, c, b, false);
    if (commandId == 0xA1A) {
        void* wrapMem = CTask::operator new(0x20);
        task = new (wrapMem)
            CTaskSimpleAffectSecondaryBehaviour(true, 4, task);
    }
    GivePedScriptedTask(pedHandle, task, commandId);
}

void CRunningScript::DoDeatharrestCheck() {  // 0x419800
    if (!DeatharrestCheckEnabled)
        return;
    int32 flag = CTheScripts::OnAMissionFlag;
    if (flag == 0 || *GlobalSlot(flag) != 1)
        return;
    auto* player = reinterpret_cast<CPlayerInfo*>(
        CWorld::Players + CWorld::PlayerInFocus * 0x1D8);
    if (!player->IsRestartingAfterDeath() &&
        !player->IsRestartingAfterArrest())
        return;
    if (AllowMissionReplay != 0 && AllowMissionReplay != 7)
        return;
    StackDepth = StackDepth == 0 ? 0 : StackDepth - 1;
    PCPointer = PCStack[StackDepth];
    CMessages::ClearSmallMessagesOnly();
    *GlobalSlot(CTheScripts::OnAMissionFlag) = 0;
    DoneDeatharrest = 1;
    ActivateTime = 0;
}

int16 CRunningScript::GetPadState(uint16 pad, uint16 button) {  // 0x4198EC
    if (pad != 0 || button > 19)
        return 0;
    return reinterpret_cast<const int16*>(CPad::GetPad(0))[button];
}

bool CRunningScript::ThisIsAValidRandomCop(uint32 model, int32 a, int32 b,
                                           int32 c, int32 d,
                                           int32 e) {  // 0x41A6C8
    switch (model) {
    case 280:
    case 281:
    case 282:
    case 284: return a != 0;
    case 285: return b != 0;
    case 286: return c != 0;
    case 287: return d != 0;
    default: (void)e; return false;  // 283 and others never valid
    }
}

bool CRunningScript::ThisIsAValidRandomPed(uint32 pedType, int32 a, int32 b,
                                           int32 c) {  // 0x41A720
    if (pedType > 22)
        return false;
    uint32 bit = 1u << pedType;
    if (bit & 0xFF80)
        return b != 0;
    if (bit & 0x30)
        return a != 0;
    if (bit & 0x500000)
        return c != 0;
    return false;
}

namespace {

uint8 LocateResult(int32 commandId, int32 base, CPed* ped, uint32 mask1,
                   uint32 mask2, uint32 mask3, uint32 maxOffset) {
    uint32 offset = static_cast<uint32>(commandId - base);
    if (offset > maxOffset)
        return 0;
    uint32 bit = 1u << offset;
    if (bit & mask1)
        return 1;
    if (bit & mask2)
        return PedInVehicle(ped) ? 0 : 1;
    if (bit & mask3)
        return PedInVehicle(ped) ? 1 : 0;
    return 0;
}

enum class OtherKind { Ped, Vehicle, Object };

// Entity-vs-entity locate (CharChar/CharCar/CharObject).
void LocateEntityEntity(CRunningScript* script, int32 commandId,
                        int32 collectBase, int32 resultBase,
                        OtherKind kind) {
    bool is3d = static_cast<uint32>(commandId - collectBase) <= 2;
    script->CollectParameters(is3d ? 6 : 5);
    CPed* ped = GetPed(ScriptParams[0]);
    void* other = kind == OtherKind::Ped
                      ? static_cast<void*>(GetPed(ScriptParams[1]))
                  : kind == OtherKind::Vehicle
                      ? static_cast<void*>(GetVehicle(ScriptParams[1]))
                      : static_cast<void*>(GetObject(ScriptParams[1]));
    if (kind == OtherKind::Ped)
        other = PedOrVehicle(static_cast<CPed*>(other));
    CVector pedPos = EntityPos(PedOrVehicle(ped));
    CVector otherPos = EntityPos(other);
    float dx = ParamFloat(2);
    float dy = ParamFloat(3);
    float dz = is3d ? ParamFloat(4) : 0.0f;
    int32 draw = is3d ? ScriptParams[5] : ScriptParams[4];
    uint8 result = 0;
    if (InBox(pedPos.x, otherPos.x, dx) && InBox(pedPos.y, otherPos.y, dy) &&
        (!is3d || InBox(pedPos.z, otherPos.z, dz))) {
        result = kind == OtherKind::Ped
                     ? LocateResult(commandId, resultBase, ped, 0x40001,
                                    0x80002, 0x100004, 20)
                     : LocateResult(commandId, resultBase, ped, 0x9, 0x12,
                                    0x24, 5);
    }
    script->UpdateCompareFlag(result);
    if (draw != 0)
        DrawIndicator(script, otherPos.x - dx, otherPos.x + dx,
                      otherPos.y - dy, otherPos.y + dy, otherPos.z, is3d);
    if (static_cast<uint32>(commandId - collectBase) >= 3 &&
        CTheScripts::DbgFlag)
        CTheScripts::DrawDebugSquare(otherPos.x - dx, otherPos.y - dy,
                                     otherPos.x + dx, otherPos.y + dy);
}

// Entity-vs-point locate (LocateCar/LocateObject share this shape;
// LocateChar has extra stopped/desert5 logic, written out below).
void LocateEntityPoint(CRunningScript* script, void* entity, bool is3d,
                       bool forceFail, bool debug) {
    CVector pos = EntityPos(entity);
    float x = ParamFloat(1);
    float y = ParamFloat(2);
    float z = ParamFloat(3);
    float dx = is3d ? ParamFloat(4) : z;
    float dy = is3d ? ParamFloat(5) : ParamFloat(4);
    float dz = is3d ? ParamFloat(6) : 0.0f;
    int32 draw = is3d ? ScriptParams[7] : ScriptParams[5];
    uint8 result = 0;
    if (!forceFail && InBox(pos.x, x, dx) && InBox(pos.y, y, dy) &&
        (!is3d || InBox(pos.z, z, dz)))
        result = 1;
    script->UpdateCompareFlag(result);
    if (draw != 0)
        DrawIndicator(script, x - dx, x + dx, y - dy, y + dy, z, is3d);
    if (debug && CTheScripts::DbgFlag)
        CTheScripts::DrawDebugSquare(x - dx, y - dy, x + dx, y + dy);
}

// Area check (Char/Car/Object): corner-to-corner box.
void AreaCheck(CRunningScript* script, void* entity, bool is3d,
               bool forceFail, uint8 insideResult, bool debug) {
    CVector pos = EntityPos(entity);
    float x1 = ParamFloat(1);
    float y1 = ParamFloat(2);
    float z1 = is3d ? ParamFloat(3) : 0.0f;
    float x2 = is3d ? ParamFloat(4) : ParamFloat(3);
    float y2 = is3d ? ParamFloat(5) : ParamFloat(4);
    float z2 = is3d ? ParamFloat(6) : 0.0f;
    int32 draw = is3d ? ScriptParams[7] : ScriptParams[5];
    float minX = std::fmin(x1, x2), maxX = std::fmax(x1, x2);
    float minY = std::fmin(y1, y2), maxY = std::fmax(y1, y2);
    float minZ = std::fmin(z1, z2), maxZ = std::fmax(z1, z2);
    uint8 result = 0;
    if (!forceFail && InRange(pos.x, minX, maxX) &&
        InRange(pos.y, minY, maxY) && (!is3d || InRange(pos.z, minZ, maxZ)))
        result = insideResult;
    script->UpdateCompareFlag(result);
    if (draw != 0)
        DrawIndicator(script, minX, maxX, minY, maxY, (minZ + maxZ) * 0.5f,
                      is3d);
    if (debug && CTheScripts::DbgFlag)
        CTheScripts::DrawDebugSquare(minX, minY, maxX, maxY);
}

bool VehicleTooFast(CVehicle* vehicle) {
    float limit = std::fmin(CTimer::ms_fTimeStep, CTimer::ms_fOldTimeStep) *
                  0.01f;
    return At<float>(vehicle, 0x120) > limit;
}

// Angled-area geometry shared by Char/Object/Flame variants.
// Corners (x1,y1)-(x2,y2), extruded by depth along the perpendicular.
struct AngledArea {
    float x1, y1, x2, y2, depth;
    float x3, y3, x4, y4;  // extruded corners
    bool contains(float px, float py) const {
        auto projection = [](float ax, float ay, float bx, float by,
                             float qx, float qy) {
            float ex = bx - ax, ey = by - ay;
            float len2 = ex * ex + ey * ey;
            float ux = 1.0f, uy = ey;
            if (len2 > 0.0f) {
                float inv = 1.0f / std::sqrt(len2);
                ux = ex * inv;
                uy = ey * inv;
            }
            float dot = (qx - ax) * ux + (qy - ay) * uy;
            return dot >= 0.0f && dot <= std::sqrt(len2);
        };
        return projection(x1, y1, x2, y2, px, py) &&
               projection(x1, y1, x4, y4, px, py);
    }
};

AngledArea MakeAngledArea(float x1, float y1, float x2, float y2,
                          float depth) {
    float angle = CGeneral::GetRadianAngleBetweenPoints(x1, y1, x2, y2) +
                  1.5707963705062866f;
    while (angle < 0.0f)
        angle += 6.2831854820251465f;
    while (angle > 6.2831854820251465f)
        angle -= 6.2831854820251465f;
    float dx = depth * std::sin(angle);
    float dy = depth * std::cos(angle);
    return {x1, y1, x2, y2, depth, x2 + dx, y2 - dy, x1 + dx, y1 - dy};
}

void DrawAngled(CRunningScript* script, const AngledArea& area, int32 draw,
                bool is3d, float centreZ, bool debug) {
    if (draw != 0) {
        uint64 id = reinterpret_cast<uintptr_t>(script) +
                    reinterpret_cast<uintptr_t>(script->PCPointer);
        CTheScripts::HighlightImportantAngledArea(
            id, area.x1, area.y1, area.x2, area.y2, area.x3, area.y3,
            area.x4, area.y4, is3d ? centreZ : -100.0f);
    } else if (debug && CTheScripts::DbgFlag) {
        CTheScripts::DrawDebugAngledSquare(area.x1, area.y1, area.x2,
                                            area.y2, area.x3, area.y3,
                                            area.x4, area.y4);
    }
}

}  // namespace

void CRunningScript::LocateCharCommand(int32 commandId) {  // 0x4164DC
    bool is3d = static_cast<uint32>(commandId - 254) <= 5;
    CollectParameters(is3d ? 8 : 6);
    CPed* ped = GetPed(ScriptParams[0]);
    CVector pos = EntityPos(PedOrVehicle(ped));
    bool forceFail = false;
    uint32 stoppedOffset = static_cast<uint32>(commandId - 239);
    if (stoppedOffset <= 20 && ((1u << stoppedOffset) & 0x1C0007) &&
        !CTheScripts::IsPedStopped(ped))
        forceFail = true;
    float x = ParamFloat(1);
    float y = ParamFloat(2);
    float z = ParamFloat(3);
    float dx = is3d ? ParamFloat(4) : z;
    float dy = is3d ? ParamFloat(5) : ParamFloat(4);
    float dz = is3d ? ParamFloat(6) : z;
    int32 draw = is3d ? ScriptParams[7] : ScriptParams[5];
    // Quirk: in "desert5" a 36x36x36 box is scaled by 1.2.
    bool desert = std::strcmp(ScriptName, "desert5") == 0;
    if (desert && dx == 36.0f && dy == 36.0f && dz == 36.0f) {
        dx *= 1.2f;
        dy = dx;
        dz = dx;
    }
    uint8 result = 0;
    if (!forceFail && InBox(pos.x, x, dx) && InBox(pos.y, y, dy) &&
        (!is3d || InBox(pos.z, z, dz))) {
        if (desert)
            AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        result = LocateResult(commandId, 236, ped, 0x240009, 0x480012,
                              0x900024, 23);
    }
    UpdateCompareFlag(result);
    if (draw != 0)
        DrawIndicator(this, x - dx, x + dx, y - dy, y + dy, z, is3d);
    if (static_cast<uint32>(commandId - 254) >= 6 && CTheScripts::DbgFlag)
        CTheScripts::DrawDebugSquare(x - dx, y - dy, x + dx, y + dy);
}

void CRunningScript::LocateCharCharCommand(int32 commandId) {  // 0x416C64
    LocateEntityEntity(this, commandId, 260, 242, OtherKind::Ped);
}

void CRunningScript::LocateCharCarCommand(int32 commandId) {  // 0x417054
    LocateEntityEntity(this, commandId, 517, 514, OtherKind::Vehicle);
}

void CRunningScript::LocateCharObjectCommand(int32 commandId) {  // 0x417418
    LocateEntityEntity(this, commandId, 1140, 1137, OtherKind::Object);
}

void CRunningScript::LocateCarCommand(int32 commandId) {  // 0x4177DC
    bool is3d = static_cast<uint32>(commandId - 431) <= 1;
    CollectParameters(is3d ? 8 : 6);
    CVehicle* vehicle = GetVehicle(ScriptParams[0]);
    bool forceFail = (commandId == 430 || commandId == 432) &&
                     VehicleTooFast(vehicle);
    LocateEntityPoint(this, vehicle, is3d, forceFail,
                      static_cast<uint32>(commandId - 431) >= 2);
}

void CRunningScript::LocateObjectCommand(int32 commandId) {  // 0x417B94
    bool is3d = commandId == 1254;
    CollectParameters(is3d ? 8 : 6);
    CObject* object = GetObject(ScriptParams[0]);
    LocateEntityPoint(this, object, is3d, false, !is3d);
}

void CRunningScript::CharInAreaCheckCommand(int32 commandId) {  // 0x418DA4
    bool is3d = static_cast<uint32>(commandId - 422) <= 5 ||
                commandId == 164;
    CollectParameters(is3d ? 8 : 6);
    CPed* ped = GetPed(ScriptParams[0]);
    bool forceFail = false;
    uint32 stoppedOffset = static_cast<uint32>(commandId - 419);
    if (stoppedOffset <= 7 && ((1u << stoppedOffset) & 0xE7) &&
        !CTheScripts::IsPedStopped(ped))
        forceFail = true;
    uint8 inside = 0;
    uint32 offset = static_cast<uint32>(commandId - 417);
    if (offset <= 9) {
        uint32 bit = 1u << offset;
        if (bit & 0x129)
            inside = PedInVehicle(ped) ? 0 : 1;
        else if (bit & 0x252)
            inside = PedInVehicle(ped) ? 1 : 0;
    } else if (commandId == 163 || commandId == 164) {
        inside = 1;
    }
    AreaCheck(this, PedOrVehicle(ped), is3d, forceFail, inside, !is3d);
}

void CRunningScript::CarInAreaCheckCommand(int32 commandId) {  // 0x419184
    bool is3d = commandId == 428 || commandId == 177;
    CollectParameters(is3d ? 8 : 6);
    CVehicle* vehicle = GetVehicle(ScriptParams[0]);
    bool forceFail = static_cast<uint32>(commandId - 427) <= 1 &&
                     VehicleTooFast(vehicle);
    AreaCheck(this, vehicle, is3d, forceFail, 1, !is3d);
}

void CRunningScript::ObjectInAreaCheckCommand(int32 commandId) {  // 0x4194F0
    bool is3d = commandId == 1258;
    CollectParameters(is3d ? 8 : 6);
    CObject* object = GetObject(ScriptParams[0]);
    AreaCheck(this, object, is3d, false, 1, !is3d);
}

void CRunningScript::CharInAngledAreaCheckCommand(int32 commandId) {  // 0x417EAC
    bool is3d = static_cast<uint32>(commandId - 1532) <= 5;
    CollectParameters(is3d ? 9 : 7);
    CPed* ped = GetPed(ScriptParams[0]);
    bool forceFail = false;
    uint32 stoppedOffset = static_cast<uint32>(commandId - 1529);
    if (stoppedOffset <= 8 && ((1u << stoppedOffset) & 0x1C7) &&
        !CTheScripts::IsPedStopped(ped))
        forceFail = true;
    float x1 = ParamFloat(1), y1 = ParamFloat(2);
    float z1 = is3d ? ParamFloat(3) : 0.0f;
    float x2 = is3d ? ParamFloat(4) : ParamFloat(3);
    float y2 = is3d ? ParamFloat(5) : ParamFloat(4);
    float z2 = is3d ? ParamFloat(6) : 0.0f;
    float depth = is3d ? ParamFloat(7) : ParamFloat(5);
    int32 draw = is3d ? ScriptParams[8] : ScriptParams[6];
    AngledArea area = MakeAngledArea(x1, y1, x2, y2, depth);
    CVector pos = EntityPos(PedOrVehicle(ped));
    uint8 result = 0;
    if (!forceFail && area.contains(pos.x, pos.y) &&
        (!is3d || InRange(pos.z, std::fmin(z1, z2), std::fmax(z1, z2))))
        result = LocateResult(commandId, 1526, ped, 0x249, 0x492, 0x924, 11);
    UpdateCompareFlag(result);
    DrawAngled(this, area, draw, is3d, (z1 + z2) * 0.5f,
               static_cast<uint32>(commandId - 1532) >= 6);
}

void CRunningScript::ObjectInAngledAreaCheckCommand(int32 commandId) {  // 0x418614
    bool is3d = commandId == 2276;
    CollectParameters(is3d ? 9 : 7);
    CObject* object = GetObject(ScriptParams[0]);
    float x1 = ParamFloat(1), y1 = ParamFloat(2);
    float z1 = is3d ? ParamFloat(3) : 0.0f;
    float x2 = is3d ? ParamFloat(4) : ParamFloat(3);
    float y2 = is3d ? ParamFloat(5) : ParamFloat(4);
    float z2 = is3d ? ParamFloat(6) : 0.0f;
    float depth = is3d ? ParamFloat(7) : ParamFloat(5);
    int32 draw = is3d ? ScriptParams[8] : ScriptParams[6];
    AngledArea area = MakeAngledArea(x1, y1, x2, y2, depth);
    CVector pos = EntityPos(object);
    uint8 result = 0;
    if (area.contains(pos.x, pos.y) &&
        (!is3d || InRange(pos.z, std::fmin(z1, z2), std::fmax(z1, z2))))
        result = 1;
    UpdateCompareFlag(result);
    DrawAngled(this, area, draw, is3d, (z1 + z2) * 0.5f, !is3d);
}

void CRunningScript::FlameInAngledAreaCheckCommand(int32 commandId) {  // 0x4189C8
    bool is3d = commandId == 1838;
    CollectParameters(is3d ? 8 : 6);
    float x1 = ParamFloat(0), y1 = ParamFloat(1);
    float z1 = is3d ? ParamFloat(2) : 0.0f;
    float x2 = is3d ? ParamFloat(3) : ParamFloat(2);
    float y2 = is3d ? ParamFloat(4) : ParamFloat(3);
    float z2 = is3d ? ParamFloat(5) : 0.0f;
    float depth = is3d ? ParamFloat(6) : ParamFloat(4);
    int32 draw = is3d ? ScriptParams[7] : ScriptParams[5];
    AngledArea area = MakeAngledArea(x1, y1, x2, y2, depth);
    uint8 result = 0;
    for (int32 i = 0; i <= 99; ++i) {
        CVector flame;
        if (!CShotInfo::GetPositionOfPossibleFlame(static_cast<uint8>(i),
                                                   flame))
            continue;
        if (area.contains(flame.x, flame.y) &&
            (!is3d ||
             InRange(flame.z, std::fmin(z1, z2), std::fmax(z1, z2)))) {
            result = 1;
            break;
        }
    }
    UpdateCompareFlag(result);
    DrawAngled(this, area, draw, is3d, (z1 + z2) * 0.5f, !is3d);
}
