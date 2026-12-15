// Host tests for CTaskSimpleArrestPed
// (source/game/Task/TaskSimpleArrestPed.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front, out-of-line), the
// base/unmapped ones with weak-inert entries in
// collision_stubs.cpp are strong. No libc/libm/std::
// stubs. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleArrestPed.h"

#define CHECK(x) assert(x)

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

alignas(16) char g_pedBuf[0x900];
alignas(16) char g_arrestedBuf[0x900];
alignas(16) char g_animBuf[0x60];
alignas(16) char g_holderBuf[0x20];
alignas(16) char g_matrixBuf[0x40];
alignas(16) char g_clumpBuf[0x10];
CPed* Ped() { return reinterpret_cast<CPed*>(g_pedBuf); }
CPed* Arrested() {
    return reinterpret_cast<CPed*>(g_arrestedBuf);
}
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_animBuf);
}

std::vector<std::size_t> g_allocSizes;
int g_register = 0, g_cleanup = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_cleanupNulls = false;
int g_finishCb = 0, g_deleteCb = 0;
void* g_finishCbAnim = nullptr;
void* g_finishCbFn = nullptr;
void* g_finishCbData = nullptr;
void* g_deleteCbFn = nullptr;
void* g_deleteCbData = nullptr;
int g_blend = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -1, g_blendAnim = -1;
float g_blendDelta = -1.0f;
uint32 g_isPlayerArrested = 0, g_isPlayerPed = 0;
uint32 g_canSet = 1, g_melee = 0;
struct StateCall {
    void* ped;
    int32 state;
};
std::vector<StateCall> g_states;
int g_say = 0;
void* g_sayPed = nullptr;
uint16 g_sayId = 0;
uint32 g_sayA = 0;
float g_sayB = 0.0f;
uint8 g_sayC = 0, g_sayD = 0, g_sayE = 0;
int g_bone = 0;
void* g_bonePed = nullptr;
uint32 g_boneId = 0;
bool g_boneFlag = true;
float g_bonePos[3] = {10.0f, 20.0f, 30.0f};
int g_give = 0;
int32 g_giveType = 0;
uint32 g_giveAmmo = 0;
bool g_giveFlag = true;
int g_setCurrent = 0;
int32 g_setCurrentType = 0;
const void* g_meleeWeapon = nullptr;
int g_angle = 0;
float g_angleArgs[4] = {};
float g_angleResult = 0.75f;
int g_rotate = 0;
void* g_rotateMatrix = nullptr;
float g_rotateArgs[3] = {};
int g_pointGun = 0;
void* g_pointGunIk = nullptr;
float g_pointGunPos[3] = {};
float g_pointGunArg = 0.0f;
int32 g_eventType = 9;

void ResetFakes() {
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_arrestedBuf, 0, sizeof(g_arrestedBuf));
    std::memset(g_animBuf, 0, sizeof(g_animBuf));
    std::memset(g_holderBuf, 0, sizeof(g_holderBuf));
    std::memset(g_matrixBuf, 0, sizeof(g_matrixBuf));
    Put<void*>(g_pedBuf, 0x20, g_clumpBuf);
    Put<void*>(g_arrestedBuf, 0x540, g_holderBuf);
    g_allocSizes.clear();
    g_register = g_cleanup = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_cleanupNulls = false;
    g_finishCb = g_deleteCb = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_deleteCbFn = g_deleteCbData = nullptr;
    g_blend = 0;
    g_blendClump = nullptr;
    g_blendGroup = g_blendAnim = -1;
    g_blendDelta = -1.0f;
    g_isPlayerArrested = g_isPlayerPed = 0;
    g_canSet = 1;
    g_melee = 0;
    g_states.clear();
    g_say = 0;
    g_sayPed = nullptr;
    g_bone = 0;
    g_bonePed = nullptr;
    g_give = 0;
    g_setCurrent = 0;
    g_meleeWeapon = nullptr;
    g_angle = 0;
    g_angleResult = 0.75f;
    g_rotate = 0;
    g_rotateMatrix = nullptr;
    g_pointGun = 0;
    g_pointGunIk = nullptr;
    g_eventType = 9;
}

int32 FakeEventType(const void*) { return g_eventType; }
struct FakeEvent {
    const void* vptr;
    char pad[0x50];
    FakeEvent() {
        static const void* vtable[3] = {
            nullptr, nullptr,
            reinterpret_cast<const void*>(&FakeEventType)};
        vptr = vtable;
        std::memset(pad, 0, sizeof(pad));
    }
    // Absolute byte offsets into the fake event object
    // (0x0D witnessed / 0x48 killed in the real layout;
    // 0x0D lands inside the padding here).
    void PutByte(int offset, uint8 value) {
        std::memcpy(reinterpret_cast<char*>(this) + offset,
                    &value, 1);
    }
    const CEvent* AsEvent() const {
        return reinterpret_cast<const CEvent*>(this);
    }
};
} // namespace

extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
}

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_register;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref) {
    ++g_cleanup;
    if (g_cleanupNulls) {
        *ref = nullptr;
    }
    (void)entity;
}
__attribute__((weak)) void StubSetFinish(void* anim, void* cb,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_Pv"
        "ES1_");
__attribute__((weak)) void StubSetFinish(void* anim, void* cb,
                                         void* data) {
    ++g_finishCb;
    g_finishCbAnim = anim;
    g_finishCbFn = cb;
    g_finishCbData = data;
}
__attribute__((weak)) void StubSetDelete(void* anim, void* cb,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_Pv"
        "ES1_");
__attribute__((weak)) void StubSetDelete(void* anim, void* cb,
                                         void* data) {
    ++g_deleteCb;
    g_deleteCbFn = cb;
    g_deleteCbData = data;
    (void)anim;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta) {
    ++g_blend;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return g_animBuf;
}
__attribute__((weak)) uint32 StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint32 StubIsPlayer(const void* ped) {
    return ped == g_arrestedBuf ? g_isPlayerArrested
                                : g_isPlayerPed;
}
__attribute__((weak)) uint32 StubCanSet(const void*)
    asm("_ZN4CPed14CanSetPedStateEv");
__attribute__((weak)) uint32 StubCanSet(const void*) {
    return g_canSet;
}
__attribute__((weak)) void StubSetPedState(void* ped,
                                           int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void* ped,
                                           int32 state) {
    g_states.push_back({ped, state});
}
__attribute__((weak)) int32 StubSay(void* ped, uint16 id,
                                    uint32 a, float b, uint8 c,
                                    uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int32 StubSay(void* ped, uint16 id,
                                    uint32 a, float b, uint8 c,
                                    uint8 d, uint8 e) {
    ++g_say;
    g_sayPed = ped;
    g_sayId = id;
    g_sayA = a;
    g_sayB = b;
    g_sayC = c;
    g_sayD = d;
    g_sayE = e;
    return 0;
}
__attribute__((weak)) void StubBone(void* ped, float* pos,
                                    uint32 bone, bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void StubBone(void* ped, float* pos,
                                    uint32 bone, bool flag) {
    ++g_bone;
    g_bonePed = ped;
    g_boneId = bone;
    g_boneFlag = flag;
    pos[0] = g_bonePos[0];
    pos[1] = g_bonePos[1];
    pos[2] = g_bonePos[2];
}
__attribute__((weak)) uint32 StubMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) uint32 StubMelee(const void* weapon) {
    g_meleeWeapon = weapon;
    return g_melee;
}
__attribute__((weak)) int32 StubGive(void* ped, int32 type,
                                     uint32 ammo, bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
__attribute__((weak)) int32 StubGive(void* ped, int32 type,
                                     uint32 ammo, bool flag) {
    ++g_give;
    g_giveType = type;
    g_giveAmmo = ammo;
    g_giveFlag = flag;
    (void)ped;
    return 0;
}
__attribute__((weak)) void StubSetCurrent(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetCurrent(void* ped, int32 type) {
    ++g_setCurrent;
    g_setCurrentType = type;
    (void)ped;
}
__attribute__((weak)) float StubAngle(float x1, float y1,
                                      float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float x1, float y1,
                                      float x2, float y2) {
    ++g_angle;
    g_angleArgs[0] = x1;
    g_angleArgs[1] = y1;
    g_angleArgs[2] = x2;
    g_angleArgs[3] = y2;
    return g_angleResult;
}
__attribute__((weak)) void StubRotate(void* matrix, float x,
                                      float y, float z)
    asm("_ZN7CMatrix9SetRotateEfff");
__attribute__((weak)) void StubRotate(void* matrix, float x,
                                      float y, float z) {
    ++g_rotate;
    g_rotateMatrix = matrix;
    g_rotateArgs[0] = x;
    g_rotateArgs[1] = y;
    g_rotateArgs[2] = z;
    // Like the real SetRotate, translation is zeroed; the
    // caller adds the old position back.
    Put<float>(matrix, 0x30, 0.0f);
    Put<float>(matrix, 0x34, 0.0f);
    Put<float>(matrix, 0x38, 0.0f);
}
__attribute__((weak)) void StubPointGun(void* ik,
                                        const float* pos,
                                        float arg)
    asm("_ZN6CPedIK18PointGunAtPositionERK7CVectorf");
__attribute__((weak)) void StubPointGun(void* ik,
                                        const float* pos,
                                        float arg) {
    ++g_pointGun;
    g_pointGunIk = ik;
    g_pointGunPos[0] = pos[0];
    g_pointGunPos[1] = pos[1];
    g_pointGunPos[2] = pos[2];
    g_pointGunArg = arg;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

int main() {
    using Task = CTaskSimpleArrestPed;

    // Ctor / GetTaskType / GetTargetPed / Clone.
    ResetFakes();
    Task* task = new Task(Arrested());
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
    CHECK(task->m_pArrestedPed == Arrested());
    CHECK(!task->m_bIsFinished && task->m_pAnim == nullptr);
    CHECK(g_register == 1 && g_registerEntity == g_arrestedBuf);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(&task->m_pArrestedPed));
    CHECK(task->GetTaskType() == 1100);
    CHECK(task->GetTargetPed() == Arrested());
    task->m_bIsFinished = true;
    task->m_pAnim = Anim();
    CTask* cloneBase = task->Clone();
    Task* clone = static_cast<Task*>(cloneBase);
    CHECK(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x28);
    CHECK(clone->m_pArrestedPed == Arrested());
    CHECK(!clone->m_bIsFinished && clone->m_pAnim == nullptr);
    CHECK(g_register == 2);
    delete cloneBase; // no anim: cleanup only
    CHECK(g_cleanup == 1 && g_finishCb == 0);
    CHECK(g_states.empty());
    delete task; // anim set, arrested not in vehicle/state 63
    CHECK(g_finishCb == 1 && g_finishCbAnim == g_animBuf);
    CHECK(g_finishCbFn ==
          reinterpret_cast<void*>(&StubDefaultAnimCB));
    CHECK(g_finishCbData == nullptr);
    CHECK(g_cleanup == 2 && g_states.empty());

    // Ctor with null arrested ped: no registration.
    ResetFakes();
    Task* nullTask = new Task(nullptr);
    CHECK(g_register == 0);
    delete nullTask;
    CHECK(g_cleanup == 0 && g_finishCb == 0);

    // Dtor state restore: anim + non-player + in vehicle +
    // state 63 -> SetPedState(arrested, 50).
    ResetFakes();
    Put<uint8>(g_arrestedBuf, 0x585, 1);
    Put<int32>(g_arrestedBuf, 0x54C, 63);
    Task* t2 = new Task(Arrested());
    t2->m_pAnim = Anim();
    delete t2;
    CHECK(g_states.size() == 1 &&
          g_states[0].ped == g_arrestedBuf &&
          g_states[0].state == 50);
    // Player (bit0 set, other bits too) -> no restore.
    ResetFakes();
    Put<uint8>(g_arrestedBuf, 0x585, 1);
    Put<int32>(g_arrestedBuf, 0x54C, 63);
    g_isPlayerArrested = 3;
    t2 = new Task(Arrested());
    t2->m_pAnim = Anim();
    delete t2;
    CHECK(g_states.empty());
    // IsPlayer returning 2 (bit0 clear) counts as not player.
    ResetFakes();
    Put<uint8>(g_arrestedBuf, 0x585, 1);
    Put<int32>(g_arrestedBuf, 0x54C, 63);
    g_isPlayerArrested = 2;
    t2 = new Task(Arrested());
    t2->m_pAnim = Anim();
    delete t2;
    CHECK(g_states.size() == 1 && g_states[0].state == 50);
    // Cleanup nulling the member skips the restore.
    ResetFakes();
    Put<uint8>(g_arrestedBuf, 0x585, 1);
    Put<int32>(g_arrestedBuf, 0x54C, 63);
    g_cleanupNulls = true;
    t2 = new Task(Arrested());
    t2->m_pAnim = Anim();
    delete t2;
    CHECK(g_states.empty());

    // MakeAbortable priority 2.
    ResetFakes();
    Task* t3 = new Task(Arrested());
    t3->m_pAnim = Anim();
    Put<float>(g_animBuf, 0x34, 1.0f);
    CHECK(t3->MakeAbortable(Ped(), 2, nullptr));
    CHECK(Get<float>(g_animBuf, 0x34) == -1000.0f);
    CHECK(g_finishCb == 1 && t3->m_pAnim == nullptr);
    CHECK(t3->MakeAbortable(Ped(), 2, nullptr)); // no anim
    CHECK(g_finishCb == 1);
    // Other priorities: no event / wrong type -> false.
    CHECK(!t3->MakeAbortable(Ped(), 1, nullptr));
    FakeEvent ev;
    g_eventType = 8;
    CHECK(!t3->MakeAbortable(Ped(), 1, ev.AsEvent()));
    // Damage, not killed -> true, arrested untouched.
    g_eventType = 9;
    Put<uint64>(g_arrestedBuf, 0x58C, 0x40);
    CHECK(t3->MakeAbortable(Ped(), 1, ev.AsEvent()));
    CHECK(g_states.empty());
    CHECK(Get<uint64>(g_arrestedBuf, 0x58C) == 0x40);
    // Killed but not witnessed -> true, untouched.
    ev.PutByte(0x48, 1);
    CHECK(t3->MakeAbortable(Ped(), 0, ev.AsEvent()));
    CHECK(g_states.empty());
    // Killed + witnessed, on foot -> state 0, flag cleared.
    ev.PutByte(0x0D, 1);
    CHECK(t3->MakeAbortable(Ped(), 0, ev.AsEvent()));
    CHECK(g_states.size() == 1 && g_states[0].state == 0);
    CHECK(Get<uint64>(g_arrestedBuf, 0x58C) == 0);
    // Killed + witnessed, in vehicle -> state 50.
    Put<uint8>(g_arrestedBuf, 0x585, 1);
    CHECK(t3->MakeAbortable(Ped(), 0, ev.AsEvent()));
    CHECK(g_states.size() == 2 && g_states[1].state == 50);
    delete t3;

    // FinishAnimArrestPedCB.
    ResetFakes();
    Task* t4 = new Task(Arrested());
    t4->m_pAnim = Anim();
    Task::FinishAnimArrestPedCB(Anim(), t4);
    CHECK(t4->m_bIsFinished && t4->m_pAnim == nullptr);
    delete t4;

    // StartAnim: player arrested, cop type 6, arrested
    // type 1, empty holder slot.
    ResetFakes();
    g_isPlayerArrested = 1;
    Put<int32>(g_pedBuf, 0x720, 6);
    Put<int32>(g_arrestedBuf, 0x720, 1);
    Put<uint16>(g_animBuf, 0x46, 0x8000);
    Task* t5 = new Task(Arrested());
    g_register = 0;
    t5->StartAnim(Ped());
    CHECK(g_blend == 1 && g_blendClump == g_clumpBuf);
    CHECK(g_blendGroup == 0 && g_blendAnim == 139);
    CHECK(g_blendDelta == 4.0f);
    CHECK(t5->m_pAnim == Anim());
    CHECK(Get<uint16>(g_animBuf, 0x46) == 0x8001);
    CHECK(g_deleteCb == 1);
    CHECK(g_deleteCbFn == reinterpret_cast<void*>(
                              &Task::FinishAnimArrestPedCB));
    CHECK(g_deleteCbData == t5);
    CHECK(g_say == 1 && g_sayPed == g_pedBuf && g_sayId == 13);
    CHECK(g_sayA == 0 && g_sayB == 1.0f);
    CHECK(g_sayC == 1 && g_sayD == 1 && g_sayE == 1);
    CHECK(g_states.size() == 2);
    CHECK(g_states[0].ped == g_arrestedBuf &&
          g_states[0].state == 63);
    CHECK(g_states[1].ped == g_pedBuf && g_states[1].state == 49);
    CHECK(Get<void*>(g_holderBuf, 0x10) == g_pedBuf);
    CHECK(g_register == 1 && g_registerEntity == g_pedBuf);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(g_holderBuf + 0x10));
    CHECK((Get<uint64>(g_arrestedBuf, 0x58C) & 0x40) != 0);
    delete t5;
    // StartAnim variants: non-player, CanSet bit0 clear,
    // cop type != 6 -> no say/state 63/holder fill.
    ResetFakes();
    g_canSet = 2; // bit0 clear counts as false
    Put<int32>(g_pedBuf, 0x720, 5);
    Put<int32>(g_arrestedBuf, 0x720, 0);
    Task* t6 = new Task(Arrested());
    g_register = 0;
    t6->StartAnim(Ped());
    CHECK(g_say == 0);
    CHECK(g_states.size() == 1 && g_states[0].state == 49);
    CHECK(Get<void*>(g_holderBuf, 0x10) == nullptr);
    CHECK(g_register == 0);
    delete t6;
    // Holder slot occupied / arrested type 2 -> no fill.
    ResetFakes();
    Put<int32>(g_pedBuf, 0x720, 6);
    Put<int32>(g_arrestedBuf, 0x720, 1);
    Put<void*>(g_holderBuf, 0x10, g_clumpBuf);
    Task* t7 = new Task(Arrested());
    g_register = 0;
    t7->StartAnim(Ped());
    CHECK(Get<void*>(g_holderBuf, 0x10) == g_clumpBuf);
    CHECK(g_register == 0);
    delete t7;
    ResetFakes();
    Put<int32>(g_pedBuf, 0x720, 6);
    Put<int32>(g_arrestedBuf, 0x720, 2);
    t7 = new Task(Arrested());
    g_register = 0;
    t7->StartAnim(Ped());
    CHECK(Get<void*>(g_holderBuf, 0x10) == nullptr);
    CHECK(g_register == 0);
    delete t7;

    // ProcessPed finished: immediate false, nothing called.
    ResetFakes();
    Task* t8 = new Task(Arrested());
    t8->m_bIsFinished = true;
    CHECK(!t8->ProcessPed(Ped()));
    CHECK(g_blend == 0 && g_bone == 0 && g_meleeWeapon == nullptr);
    delete t8;
    // ProcessPed without anim, melee weapon in slot 2:
    // give + set current weapon 22, then StartAnim.
    ResetFakes();
    g_melee = 1;
    Put<int8>(g_pedBuf, 0x8DC, 2);
    Task* t9 = new Task(Arrested());
    CHECK(!t9->ProcessPed(Ped()));
    CHECK(g_meleeWeapon == g_pedBuf + 2 * 0x20 + 0x730);
    CHECK(g_give == 1 && g_giveType == 22 && g_giveAmmo == 10);
    CHECK(!g_giveFlag);
    CHECK(g_setCurrent == 1 && g_setCurrentType == 22);
    CHECK(g_blend == 1 && t9->m_pAnim == Anim());
    delete t9;
    // Non-melee (bit0 clear): no weapon handout.
    ResetFakes();
    g_melee = 2;
    Task* t10 = new Task(Arrested());
    CHECK(!t10->ProcessPed(Ped()));
    CHECK(g_give == 0 && g_setCurrent == 0 && g_blend == 1);
    delete t10;
    // ProcessPed with anim + matrix: heading + gun point.
    ResetFakes();
    Put<void*>(g_pedBuf, 0x18, g_matrixBuf);
    Put<float>(g_matrixBuf, 0x30, 1.0f);
    Put<float>(g_matrixBuf, 0x34, 2.0f);
    Put<float>(g_matrixBuf, 0x38, 3.0f);
    Put<float>(g_animBuf, 0x30, 0.5f);
    Task* t11 = new Task(Arrested());
    t11->m_pAnim = Anim();
    CHECK(!t11->ProcessPed(Ped()));
    CHECK(g_bone == 1 && g_bonePed == g_arrestedBuf);
    CHECK(g_boneId == 3 && !g_boneFlag);
    CHECK(g_angle == 1);
    CHECK(g_angleArgs[0] == 10.0f && g_angleArgs[1] == 20.0f);
    CHECK(g_angleArgs[2] == 1.0f && g_angleArgs[3] == 2.0f);
    CHECK(Get<float>(g_pedBuf, 0x6C8) == 0.75f);
    CHECK(Get<float>(g_pedBuf, 0x6C4) == 0.75f);
    CHECK(g_rotate == 1 && g_rotateMatrix == g_matrixBuf);
    CHECK(g_rotateArgs[0] == 0.0f && g_rotateArgs[1] == 0.0f);
    CHECK(g_rotateArgs[2] == 0.75f);
    CHECK(Get<float>(g_matrixBuf, 0x30) == 1.0f);
    CHECK(Get<float>(g_matrixBuf, 0x34) == 2.0f);
    CHECK(Get<float>(g_matrixBuf, 0x38) == 3.0f);
    CHECK(g_pointGun == 1);
    CHECK(g_pointGunIk == g_pedBuf + 0x678);
    CHECK(g_pointGunPos[0] == 10.0f &&
          g_pointGunPos[1] == 20.0f &&
          g_pointGunPos[2] == 30.0f);
    CHECK(g_pointGunArg == 0.5f);
    delete t11;
    // ProcessPed with anim, no matrix: simple position and
    // heading written to ped+0x14.
    ResetFakes();
    Put<float>(g_pedBuf, 0x08, 4.0f);
    Put<float>(g_pedBuf, 0x0C, 5.0f);
    Task* t12 = new Task(Arrested());
    t12->m_pAnim = Anim();
    CHECK(!t12->ProcessPed(Ped()));
    CHECK(g_angleArgs[2] == 4.0f && g_angleArgs[3] == 5.0f);
    CHECK(Get<float>(g_pedBuf, 0x14) == 0.75f);
    CHECK(g_rotate == 0 && g_pointGun == 1);
    delete t12;

    std::printf("test_task_simple_arrest_ped OK\n");
    return 0;
}
