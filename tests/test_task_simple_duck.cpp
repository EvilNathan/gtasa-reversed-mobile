// Host tests for CTaskSimpleDuck
// (source/game/Task/TaskSimpleDuck.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only
// here. No libc/libm/std::/global new/delete stubs; the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleDuck.h"

namespace {
int g_blendCalls = 0;
int g_lastBlendGroup = -1;
int g_lastBlendId = -1;
float g_lastBlendDelta = 0.0f;
int g_finishCb = 0;
int g_deleteCb = 0;
void* g_lastFinishFn = nullptr;
void* g_lastDeleteFn = nullptr;
int g_getAssocCalls = 0;
int g_lastAssocId = -1;
void* g_assocResult = nullptr;
void* g_useGunTask = nullptr;
int g_clearAnim = 0;
void* g_simplest = nullptr;
void* g_secondary = nullptr;
int g_weaponSkill = 1;
int g_inputType = 1;
int g_weaponInfoType = 0;
int g_serializeError[2] = {-1, -1};
std::vector<char> g_saved;
std::vector<char> g_load;
std::size_t g_loadPos = 0;

struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_anims[64];
int g_animCount = 0;
void* NewAnim(int id = 0) {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<float>(anim.b, 0x30, 1.0f);  // blend amount
    Put<float>(anim.b, 0x34, 0.0f);  // blend delta
    Put<int16>(anim.b, 0x44, static_cast<int16>(id));
    Put<uint16>(anim.b, 0x46, 1);    // flags
    return anim.b;
}
Raw g_intelligence;
Raw g_clump;
void MakePed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    Put<int32>(ped.b, 0x630, 7);     // anim group
    Put<float>(ped.b, 0x6AC, 100.0f); // health
}
void ResetCounts() {
    g_blendCalls = g_finishCb = g_deleteCb = 0;
    g_getAssocCalls = g_clearAnim = 0;
    g_assocResult = nullptr;
    g_useGunTask = nullptr;
    g_simplest = g_secondary = nullptr;
    g_saved.clear();
    g_loadPos = 0;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1234;
char theCamera[0x2000] asm("TheCamera");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void* StubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) {
    static Raw info;
    std::memset(info.b, 0, 0x40);
    Put<int32>(info.b, 0, g_weaponInfoType);
    return info.b;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {}
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
__attribute__((weak)) void StubDefaultCb(void*, void*) {}
__attribute__((weak)) void StubSetFinishCb(void*, void* fn, void*)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void*, void* fn, void*) {
    ++g_finishCb;
    g_lastFinishFn = fn;
}
__attribute__((weak)) void StubSetDeleteCb(void*, void* fn, void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCb(void*, void* fn, void*) {
    ++g_deleteCb;
    g_lastDeleteFn = fn;
}
__attribute__((weak)) void* StubBlendAnimation(void*, int group,
                                                int id, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void*, int group,
                                                int id,
                                                float delta) {
    ++g_blendCalls;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    return NewAnim(id);
}
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void*, uint32 id) {
    ++g_getAssocCalls;
    g_lastAssocId = static_cast<int>(id);
    return g_assocResult;
}
__attribute__((weak)) void* StubGetTaskUseGun(const void*)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
__attribute__((weak)) void* StubGetTaskUseGun(const void*) {
    return g_useGunTask;
}
__attribute__((weak)) void StubClearAnim(void*, void*)
    asm("_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed");
__attribute__((weak)) void StubClearAnim(void*, void*) {
    ++g_clearAnim;
}
__attribute__((weak)) void* StubGetSimplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) void* StubGetSimplest(const void*) {
    return g_simplest;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    return g_secondary;
}
__attribute__((weak)) int32 StubGetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int32 StubGetWeaponSkill(void*) {
    return g_weaponSkill;
}
__attribute__((weak)) int32 StubGetInputType()
    asm("_ZN4CHID12GetInputTypeEv");
__attribute__((weak)) int32 StubGetInputType() {
    return g_inputType;
}
} // extern "C"

namespace {
// Fake CEvent with vtable slots 2 (type) and 11 (pointer).
int32 g_eventType = 0x31;
void* g_eventPtr = nullptr;
int32 EventType(const void*) { return g_eventType; }
void* EventPtr(const void*) { return g_eventPtr; }
void* g_eventVtable[16] = {};
Raw g_event;
const CEvent* MakeEvent(uint16 field) {
    std::memset(g_event.b, 0, sizeof(g_event.b));
    g_eventVtable[2] = reinterpret_cast<void*>(&EventType);
    g_eventVtable[11] = reinterpret_cast<void*>(&EventPtr);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<uint16>(g_event.b, 0xE, field);
    return reinterpret_cast<const CEvent*>(g_event.b);
}
} // namespace

int main() {
    Raw ped;
    MakePed(ped);
    CPed* p = reinterpret_cast<CPed*>(ped.b);
    assert(CTaskSimpleDuck::ms_nLengthOfDuck == 20000);

    // Ctor defaults.
    timerMs = 5000;
    CTaskSimpleDuck duck(2, 3000, -1);
    duck.m_vecMoveCommand.x = 0.0f;
    assert(duck.m_nStartTime == 5000);
    assert(duck.m_nLengthOfDuck == 3000);
    assert(duck.m_nShotWhizzingCounter == -1);
    assert(!duck.m_pDuckAnim && !duck.m_pMoveAnim);
    assert(!duck.m_bIsFinished && !duck.m_bIsAborting);
    assert(duck.m_bNeedToSetDuckFlag && duck.m_bIsInControl);
    assert(duck.m_vecMoveCommand.y == 0.0f);
    assert(duck.m_nDuckControlType == 2);
    assert(duck.m_nCountDownFrames == 0xFF);
    assert(duck.GetTaskType() == 415);

    // Clone copies control/length/counter only.
    timerMs = 6000;
    CTask* clone = duck.Clone();
    CTaskSimpleDuck* cloneDuck =
        static_cast<CTaskSimpleDuck*>(clone);
    assert(cloneDuck->m_nDuckControlType == 2);
    assert(cloneDuck->m_nLengthOfDuck == 3000);
    assert(cloneDuck->m_nShotWhizzingCounter == -1);
    assert(cloneDuck->m_nStartTime == 6000);
    delete clone;

    // Small setters.
    duck.StartCountDown(10, false);
    assert(duck.m_nCountDownFrames == 10);
    duck.StartCountDown(20, true); // onlyIfLess keeps 10
    assert(duck.m_nCountDownFrames == 10);
    duck.StartCountDown(5, true);
    assert(duck.m_nCountDownFrames == 5);
    duck.m_vecMoveCommand.y = 0.5f;
    duck.m_bIsInControl = false;
    duck.ForceStopMove();
    assert(duck.m_bIsInControl && duck.m_vecMoveCommand.y == 0.0f);
    timerMs = 7000;
    assert(duck.SetControlType(4));
    assert(duck.m_nLengthOfDuck == 0); // type 4 zeroes length
    assert(duck.m_nStartTime == 7000);
    duck.SetDuckTimer(999); // blocked for type 4
    assert(duck.m_nLengthOfDuck == 0);
    assert(duck.SetControlType(1));
    duck.SetDuckTimer(999);
    assert(duck.m_nLengthOfDuck == 999);
    duck.m_bIsFinished = true;
    assert(!duck.SetControlType(2));
    duck.m_bIsFinished = false;

    // ControlDuckMove: y slews by timeStep*0.07, x snaps.
    timerTimeStep = 1.0f;
    duck.m_vecMoveCommand = CVector2D(0.0f, 0.0f);
    assert(duck.ControlDuckMove(CVector2D(0.0f, 1.0f)));
    assert(Near(duck.m_vecMoveCommand.y, 0.07f));
    assert(duck.ControlDuckMove(CVector2D(0.95f, 0.0f)));
    assert(duck.m_vecMoveCommand.x == 1.0f);
    assert(duck.m_vecMoveCommand.y == 0.0f);
    // x already +-1: early out, y untouched.
    assert(duck.ControlDuckMove(CVector2D(0.0f, 1.0f)));
    assert(duck.m_vecMoveCommand.y == 0.0f);

    // RestartTask: sets duck flag, reseeds counter when >= 0.
    MakePed(ped);
    duck.m_bNeedToSetDuckFlag = true;
    duck.m_nShotWhizzingCounter = 5;
    timerMs = 8000;
    std::srand(42);
    assert(duck.RestartTask(p) == &duck);
    assert(Get<uint64>(ped.b, 0x584) & (uint64(1) << 26));
    assert(!duck.m_bNeedToSetDuckFlag);
    assert(duck.m_nStartTime == 8000);
    assert(duck.m_nShotWhizzingCounter >= 1000);
    assert(duck.m_nShotWhizzingCounter < 2500);
    duck.m_nShotWhizzingCounter = -1;
    duck.RestartTask(p);
    assert(duck.m_nShotWhizzingCounter == -1);

    // MakeAbortable priority 0: blends out, aborting, false.
    ResetCounts();
    MakePed(ped);
    duck.m_bIsAborting = false;
    duck.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    Put<uint16>(duck.m_pDuckAnim, 0x46, 0x11);
    duck.m_pMoveAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x3A));
    Put<uint16>(duck.m_pMoveAnim, 0x46, 0x11);
    void* duckAnim = duck.m_pDuckAnim;
    void* moveAnim = duck.m_pMoveAnim;
    assert(!duck.MakeAbortable(p, 0, nullptr));
    assert(duck.m_bIsAborting);
    assert(Get<float>(duckAnim, 0x34) == -4.0f);
    assert(g_blendCalls == 1 && g_lastBlendId == 3);
    assert(g_lastBlendGroup == 7 && g_lastBlendDelta == 4.0f);
    assert(Get<int32>(ped.b, 0x6A4) == 1);
    assert(Get<float>(moveAnim, 0x34) == -4.0f);
    assert(!(Get<uint16>(moveAnim, 0x46) & 1));
    assert(duck.m_pDuckAnim && duck.m_pMoveAnim); // kept

    // Move anim 0x39/0x3B blocks the general path.
    Put<int16>(duck.m_pMoveAnim, 0x44, 0x39);
    duck.m_bIsAborting = false;
    assert(!duck.MakeAbortable(p, 1, nullptr));
    assert(!duck.m_bIsAborting && !duck.m_bIsFinished);
    Put<int16>(duck.m_pMoveAnim, 0x44, 0x3A);

    // Priority 1: detaches both, finished, flag cleared.
    ResetCounts();
    Put<uint64>(ped.b, 0x584, uint64(1) << 26);
    g_useGunTask = ped.b;
    assert(duck.MakeAbortable(p, 1, nullptr));
    assert(duck.m_bIsFinished && duck.m_bNeedToSetDuckFlag);
    assert(!duck.m_pDuckAnim && !duck.m_pMoveAnim);
    assert(!(Get<uint64>(ped.b, 0x584) & (uint64(1) << 26)));
    assert(g_clearAnim == 1);
    duck.m_bIsFinished = false;

    // Priority 2 without flag bit 4: blend 1000 instead.
    ResetCounts();
    duck.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    duck.m_pMoveAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x38));
    moveAnim = duck.m_pMoveAnim;
    assert(duck.MakeAbortable(p, 2, nullptr));
    assert(g_blendCalls == 1 && g_lastBlendDelta == 1000.0f);
    assert(Get<float>(moveAnim, 0x34) == -1000.0f);
    assert(!duck.m_pDuckAnim && !duck.m_pMoveAnim);
    assert(duck.m_bNeedToSetDuckFlag);

    // Event path: type 0x31, field 0x137, slot-11 non-null.
    duck.m_nShotWhizzingCounter = 0;
    g_eventType = 0x31;
    g_eventPtr = ped.b;
    Put<uint64>(ped.b, 0x584, uint64(1) << 26);
    assert(duck.MakeAbortable(p, 1, MakeEvent(0x137)));
    assert(!(Get<uint64>(ped.b, 0x584) & (uint64(1) << 26)));
    assert(!duck.m_bIsFinished);
    g_eventPtr = nullptr; // falls through to general path
    assert(duck.MakeAbortable(p, 1, MakeEvent(0x137)));
    assert(duck.m_bIsFinished);
    duck.m_bIsFinished = false;
    duck.m_nShotWhizzingCounter = -1;

    // AbortBecauseOfOtherDuck.
    ResetCounts();
    duck.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    duck.m_pMoveAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x38));
    moveAnim = duck.m_pMoveAnim;
    assert(duck.AbortBecauseOfOtherDuck(p));
    assert(!duck.m_pDuckAnim && !duck.m_pMoveAnim);
    assert(Get<float>(moveAnim, 0x34) == -8.0f);
    assert(duck.m_bIsFinished && duck.m_bNeedToSetDuckFlag);
    duck.m_bIsFinished = false;

    // DeleteDuckAnimCB via SetMoveAnim-registered callback is
    // protected; exercise it through ProcessPed anim creation
    // below and the finish-callback capture in SetMoveAnim.

    // SetMoveAnim sideways: finish callback, anim 0x3B/0x39.
    ResetCounts();
    duck.m_vecMoveCommand = CVector2D(0.5f, 0.0f);
    duck.m_pMoveAnim = nullptr;
    // SetMoveAnim is protected; go through ProcessPed instead.
    duck.m_bNeedToSetDuckFlag = false;
    duck.m_bIsInControl = true;
    duck.m_bIsAborting = false;
    duck.m_nDuckControlType = 2;
    duck.m_nLengthOfDuck = 0;
    duck.m_nShotWhizzingCounter = -1;
    duck.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    Put<float>(duck.m_pDuckAnim, 0x30, 1.0f);
    MakePed(ped);
    Put<uint8>(ped.b, 0x587, 4); // duck flag byte
    assert(!duck.ProcessPed(p));
    assert(g_blendCalls == 1 && g_lastBlendId == 0x3B);
    assert(g_finishCb == 1 && g_deleteCb == 0);
    assert(!duck.m_bIsInControl); // control type 2 clears it
    // Invoke the captured finish callback (DeleteDuckAnimCB)
    // with a 0x3B anim while aborting: finished, x zeroed.
    using Cb = void (*)(CAnimBlendAssociation*, void*);
    Cb cb = reinterpret_cast<Cb>(g_lastFinishFn);
    assert(cb != nullptr);
    duck.m_bIsAborting = true;
    void* sideAnim = duck.m_pMoveAnim;
    cb(reinterpret_cast<CAnimBlendAssociation*>(sideAnim), &duck);
    assert(!duck.m_pMoveAnim);
    assert(duck.m_vecMoveCommand.x == 0.0f);
    assert(duck.m_bIsFinished);
    duck.m_bIsFinished = false;
    duck.m_bIsAborting = false;

    // ProcessPed creates the duck anim when missing.
    ResetCounts();
    MakePed(ped);
    Put<uint8>(ped.b, 0x587, 4);
    duck.m_pDuckAnim = nullptr;
    duck.m_bNeedToSetDuckFlag = false;
    duck.m_bIsInControl = true;
    duck.m_nDuckControlType = 0; // anim 0x8D
    duck.m_vecMoveCommand = CVector2D(0.0f, 0.0f);
    assert(!duck.ProcessPed(p));
    assert(g_blendCalls == 1 && g_lastBlendId == 0x8D);
    assert(g_deleteCb == 1);
    assert(duck.m_pDuckAnim != nullptr);
    assert(duck.m_nCountDownFrames == 4);
    Cb delCb = reinterpret_cast<Cb>(g_lastDeleteFn);
    void* created = duck.m_pDuckAnim;
    delCb(reinterpret_cast<CAnimBlendAssociation*>(created),
          &duck);
    assert(!duck.m_pDuckAnim);
    assert(duck.m_bIsFinished); // no move anim, not aborting
    duck.m_bIsFinished = false;

    // Shot counter quirk: length - step stored into counter.
    ResetCounts();
    MakePed(ped);
    Put<uint8>(ped.b, 0x587, 4);
    duck.m_bNeedToSetDuckFlag = false;
    duck.m_bIsInControl = true;
    duck.m_nDuckControlType = 1;
    duck.m_nLengthOfDuck = 3000;
    duck.m_nStartTime = timerMs;
    duck.m_nShotWhizzingCounter = 100;
    duck.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    timerTimeStep = 1.0f; // step = 20
    assert(!duck.ProcessPed(p));
    assert(duck.m_nShotWhizzingCounter == 2980);

    // Not in control: countdown, then abort at zero.
    duck.m_bIsInControl = false;
    duck.m_nCountDownFrames = 2;
    assert(!duck.ProcessPed(p));
    assert(duck.m_nCountDownFrames == 1);
    duck.m_nCountDownFrames = 0;
    duck.m_pDuckAnim = nullptr;
    duck.m_pMoveAnim = nullptr;
    Put<uint64>(ped.b, 0x584, uint64(1) << 26);
    assert(duck.ProcessPed(p));
    assert(duck.m_bIsFinished);
    assert(!(Get<uint64>(ped.b, 0x584) & (uint64(1) << 26)));
    duck.m_bIsFinished = false;

    // Finished: ProcessPed returns true, clears flag if the
    // need flag is down, without MakeAbortable side effects.
    duck.m_bIsFinished = true;
    duck.m_bNeedToSetDuckFlag = false;
    Put<uint64>(ped.b, 0x584, uint64(1) << 26);
    assert(duck.ProcessPed(p));
    assert(!(Get<uint64>(ped.b, 0x584) & (uint64(1) << 26)));
    duck.m_bIsFinished = false;

    // Need-flag path: other duck in simplest slot is aborted.
    ResetCounts();
    MakePed(ped);
    CTaskSimpleDuck other(1, 1000, -1);
    other.m_vecMoveCommand.x = 0.0f;
    other.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    g_simplest = &other;
    g_secondary = &duck;
    duck.m_bNeedToSetDuckFlag = true;
    duck.m_bIsInControl = true;
    duck.m_nDuckControlType = 1;
    duck.m_nLengthOfDuck = 0;
    duck.m_nShotWhizzingCounter = -1;
    duck.m_pDuckAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(0x37));
    assert(!duck.ProcessPed(p));
    assert(other.m_bIsFinished && !other.m_pDuckAnim);
    assert(Get<uint64>(ped.b, 0x584) & (uint64(1) << 26));
    assert(!duck.m_bNeedToSetDuckFlag);

    // CanPedDuck.
    MakePed(ped);
    Put<int8>(ped.b, 0x8DC, 0);
    Put<int32>(ped.b, 0x730, 30); // weapon type
    g_inputType = 1;
    g_weaponInfoType = 0;
    assert(CTaskSimpleDuck::CanPedDuck(p));
    g_weaponInfoType = 1;
    assert(!CTaskSimpleDuck::CanPedDuck(p)); // flag bit clear
    Put<int32>(ped.b, 0x730, 0x2B); // (type|2)==0x2B
    assert(CTaskSimpleDuck::CanPedDuck(p));
    // Input type 0 + camera mode blocks 0x22/0x2B.
    g_inputType = 0;
    std::memset(theCamera, 0, sizeof(theCamera));
    Put<uint16>(theCamera, 0x186, 0x2E);
    assert(!CTaskSimpleDuck::CanPedDuck(p));
    Put<int32>(ped.b, 0x730, 0x22);
    Put<uint16>(theCamera, 0x186, 7);
    assert(!CTaskSimpleDuck::CanPedDuck(p));
    Put<uint16>(theCamera, 0x186, 8);
    g_weaponInfoType = 5;
    assert(CTaskSimpleDuck::CanPedDuck(p));

    // Serialize / CreateTask round trip.
    ResetCounts();
    duck.m_nDuckControlType = 3;
    duck.m_nLengthOfDuck = 4321;
    duck.m_nShotWhizzingCounter = -7;
    duck.Serialize();
    assert(g_saved.size() == 4 + 1 + 2 + 2);
    assert(Get<int32>(g_saved.data(), 0) == 415);
    g_load = g_saved;
    g_load.erase(g_load.begin(), g_load.begin() + 4);
    g_loadPos = 0;
    CTask* createdTask = CTaskSimpleDuck::CreateTask();
    CTaskSimpleDuck* createdDuck =
        static_cast<CTaskSimpleDuck*>(createdTask);
    assert(createdDuck->m_nDuckControlType == 3);
    assert(createdDuck->m_nLengthOfDuck == 4321);
    assert(createdDuck->m_nShotWhizzingCounter == -7);
    delete createdTask;

    // Destructor detaches anims with blend-delta -8.
    ResetCounts();
    {
        CTaskSimpleDuck scoped(1, 100, -1);
        scoped.m_vecMoveCommand.x = 0.0f;
        scoped.m_pDuckAnim =
            reinterpret_cast<CAnimBlendAssociation*>(
                NewAnim(0x37));
        Put<uint16>(scoped.m_pDuckAnim, 0x46, 0x11);
        scoped.m_pMoveAnim =
            reinterpret_cast<CAnimBlendAssociation*>(
                NewAnim(0x38));
        duckAnim = scoped.m_pDuckAnim;
        moveAnim = scoped.m_pMoveAnim;
    }
    assert(g_finishCb == 2);
    assert(Get<float>(duckAnim, 0x34) == -8.0f);
    assert(Get<float>(moveAnim, 0x34) == -8.0f);

    std::printf("test_task_simple_duck: OK\n");
    return 0;
}
