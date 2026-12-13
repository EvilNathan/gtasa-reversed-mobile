// Host tests for CTaskSimpleFight (source/game/Task/TaskAttack.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong and
// live only here. No libc/libm/std::/global new/delete/vtable
// stubs. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskAttack.h"

namespace {
int g_registerRef = 0;
int g_cleanUpRef = 0;
int g_blendAnim = 0;
int g_addAnim = 0;
int g_lastBlendGroup = -1;
int g_lastBlendId = -1;
int g_deleteCb = 0;
int g_finishCb = 0;
int g_pedAudio = 0;
int g_weaponAudio = 0;
int g_addRef = 0;
int g_removeRef = 0;
int g_requestModel = 0;
int g_eventAdd = 0;
int g_objectDamage = 0;
bool g_isPlayer = false;
bool g_isAlive = true;
bool g_kicking = true;
float g_fatModifier = 2.0f;
char g_weaponInfo[0x80];
char g_animBlock[0x20];
void* g_assocGroups[64];
void* g_modelInfos[256];
std::vector<const char*> g_lines;
std::size_t g_lineIndex = 0;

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

Raw g_hierarchy;
Raw g_anims[64];
int g_animCount = 0;
void* NewAnim() {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<void*>(anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, 10.0f);
    Put<float>(anim.b, 0x30, 1.0f);
    return anim.b;
}
void ResetCounts() {
    g_registerRef = g_cleanUpRef = g_blendAnim = g_addAnim = 0;
    g_deleteCb = g_finishCb = g_pedAudio = g_weaponAudio = 0;
    g_addRef = g_removeRef = g_requestModel = g_eventAdd = 0;
    g_objectDamage = 0;
    g_isPlayer = false;
    g_isAlive = true;
    g_kicking = true;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
int chainCountLimit asm("CHAIN_COUNT_LIMIT") = 3;
char theCamera[0x400] asm("TheCamera");
char fx[64] asm("g_fx");
void* soundQuietVTable[8] asm("_ZTV16CEventSoundQuiet");
void* vehicleDamageWeaponVTable[8] asm("_ZTV25CEventVehicleDamageWeapon");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1234;
void* animAssocGroups asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") = g_assocGroups;
char animBlocks[0x1000] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
int numAnimAssocDefs asm("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE") = 10;
void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = g_modelInfos;
char tempColPts[0x100] asm("_ZN6CWorld13m_aTempColPtsE");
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
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubRegisterRef(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void StubRegisterRef(void*, void**) { ++g_registerRef; }
void StubCleanUpRef(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void StubCleanUpRef(void*, void**) { ++g_cleanUpRef; }
CVector StubBoundCentre(const void*)
    asm("_ZNK7CEntity14GetBoundCentreEv");
CVector StubBoundCentre(const void*) { return CVector(); }
void* StubGetColModel(void*) asm("_ZN7CEntity11GetColModelEv");
void* StubGetColModel(void*) { return nullptr; }
bool StubIsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
bool StubIsPlayer(const void*) { return g_isPlayer; }
bool StubIsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
bool StubIsAlive(const void*) { return g_isAlive; }
void StubSetMoveState(void*, int) asm("_ZN4CPed12SetMoveStateE10eMoveState");
void StubSetMoveState(void*, int) {}
void StubGetBonePos(void*, CVector& out, unsigned, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void StubGetBonePos(void* ped, CVector& out, unsigned, bool) {
    out = Get<CVector>(ped, 0x8);
}
void StubSay(void*, unsigned short, unsigned, float, unsigned char,
             unsigned char, unsigned char)
    asm("_ZN4CPed3SayEtjfhhh");
void StubSay(void*, unsigned short, unsigned, float, unsigned char,
             unsigned char, unsigned char) {}
void* StubGetPad(void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* StubGetPad(void*) { return nullptr; }
bool StubPadTarget(void*, bool) asm("_ZN4CPad9GetTargetEb");
bool StubPadTarget(void*, bool) { return false; }
int StubInputType() asm("_ZN4CHID12GetInputTypeEv");
int StubInputType() { return 0; }
void* StubFindPlayerPed(int) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int) { return nullptr; }
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void StubSetDeleteCb(void*, void*, void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void StubSetDeleteCb(void*, void*, void*) { ++g_deleteCb; }
void StubSetFinishCb(void*, void*, void*)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void StubSetFinishCb(void*, void*, void*) { ++g_finishCb; }
void StubSetCurrentTime(void* anim, float t)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void StubSetCurrentTime(void* anim, float t) {
    Put<float>(anim, 0x38, t);
}
void* StubAddAnimation(void*, int, int)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
void* StubAddAnimation(void*, int, int) {
    ++g_addAnim;
    return NewAnim();
}
void* StubBlendAnimation(void*, int group, int id, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* StubBlendAnimation(void*, int group, int id, float) {
    ++g_blendAnim;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    return NewAnim();
}
const char* StubAnimBlockName(int)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
const char* StubAnimBlockName(int) { return "BLOCK"; }
const char* StubAnimGroupName(int i)
    asm("_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
const char* StubAnimGroupName(int i) {
    return i == 5 ? "GRP" : "OTHER";
}
void* StubGetAnimBlock(const char*)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void* StubGetAnimBlock(const char*) { return g_animBlock; }
void StubAddRef(int) asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void StubAddRef(int) { ++g_addRef; }
void StubRemoveRef(int)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void StubRemoveRef(int) { ++g_removeRef; }
void StubRequestModel(int, int) asm("_ZN10CStreaming12RequestModelEii");
void StubRequestModel(int, int) { ++g_requestModel; }
void* StubWeaponInfo(int, signed char)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubWeaponInfo(int, signed char) { return g_weaponInfo; }
float StubFatModifier(int)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
float StubFatModifier(int) { return g_fatModifier; }
void StubBreakGlass(CVector, float)
    asm("_ZN6CGlass20BreakGlassPhysicallyE7CVectorf");
void StubBreakGlass(CVector, float) {}
void StubFindObjects(const CVector&, float, bool, short* count,
                     short, void**, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
void StubFindObjects(const CVector&, float, bool, short* count,
                     short, void**, bool, bool, bool, bool, bool) {
    *count = 0;
}
CVector StubMatrixVec(const void*, const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector StubMatrixVec(const void*, const CVector& v) { return v; }
void StubMatrixCopy(void* self, const void* other)
    asm("_ZN7CMatrixC1ERKS_");
void StubMatrixCopy(void* self, const void* other) {
    std::memcpy(self, other, 0x48);
}
void StubMatrixDtor(void*) asm("_ZN7CMatrixD1Ev");
void StubMatrixDtor(void*) {}
void StubSetTranslate(void* m, float x, float y, float z)
    asm("_ZN7CMatrix16SetTranslateOnlyEfff");
void StubSetTranslate(void* m, float x, float y, float z) {
    Put<CVector>(m, 0x30, CVector(x, y, z));
}
void StubAllocateMatrix(void*) asm("_ZN10CPlaceable14AllocateMatrixEv");
void StubAllocateMatrix(void*) {}
void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void StubUpdateMatrix(const void*, void*) {}
void* StubAnimateCol(void*, void*)
    asm("_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump");
void* StubAnimateCol(void*, void*) { return nullptr; }
int StubProcessCol(const void*, void*, const void*, void*, void*,
                   void*, float*, bool)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
int StubProcessCol(const void*, void*, const void*, void*, void*,
                   void*, float*, bool) {
    return 0;
}
void* StubTaskDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* StubTaskDuck(const void*, bool) { return nullptr; }
void* StubTaskFighting(const void*)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* StubTaskFighting(const void*) { return nullptr; }
void* StubActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* StubActiveTask(const void*) { return nullptr; }
void* StubSimplestTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* StubSimplestTask(const void*) { return nullptr; }
void StubPedAudio(void*, int, float, float, void*, unsigned char,
                  int, unsigned)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void StubPedAudio(void*, int, float, float, void*, unsigned char,
                  int, unsigned) {
    ++g_pedAudio;
}
void StubWeaponAudio(void*, int)
    asm("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");
void StubWeaponAudio(void*, int) { ++g_weaponAudio; }
int StubShotSide(const void*, const CVector&)
    asm("_ZN20CPedGeometryAnalyser18ComputePedShotSideERK4CPedRK7CVector");
int StubShotSide(const void*, const CVector&) { return 0; }
bool StubDamageEvent(void*, void*, int, int, int, int)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");
bool StubDamageEvent(void*, void*, int, int, int, int) {
    return true;
}
void StubReportCrime(int, void*, void*)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void StubReportCrime(int, void*, void*) {}
void StubPunch(void*, CVector&, CVector&, int)
    asm("_ZN4Fx_c14AddPunchImpactER7CVectorS1_i");
void StubPunch(void*, CVector&, CVector&, int) {}
void StubBlood(void*, CVector&, CVector&, int, float)
    asm("_ZN4Fx_c8AddBloodER7CVectorS1_if");
void StubBlood(void*, CVector&, CVector&, int, float) {}
void StubSparks(void*, CVector&, CVector&, float, int, CVector,
                unsigned char, float, float)
    asm("_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff");
void StubSparks(void*, CVector&, CVector&, float, int, CVector,
                unsigned char, float, float) {}
void StubObjectDamage(void*, float, CVector*, CVector*, void*, int)
    asm("_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType");
void StubObjectDamage(void*, float, CVector*, CVector*, void*, int) {
    ++g_objectDamage;
}
void StubMovingList(void*) asm("_ZN9CPhysical15AddToMovingListEv");
void StubMovingList(void*) {}
void StubApplyForce(void*, CVector, CVector, bool)
    asm("_ZN9CPhysical10ApplyForceE7CVectorS0_b");
void StubApplyForce(void*, CVector, CVector, bool) {}
bool StubKicking() asm("_ZN13CLocalisation15KickingWhenDownEv");
bool StubKicking() { return g_kicking; }
void StubEventCtor(void*) asm("_ZN22CEventEditableResponseC2Ev");
void StubEventCtor(void*) {}
void StubEventDtor(void*) asm("_ZN22CEventEditableResponseD1Ev");
void StubEventDtor(void*) {}
void StubVehicleDamageCtor(void*, void*, void*, int)
    asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType");
void StubVehicleDamageCtor(void*, void*, void*, int) {}
void StubVehicleDamageDtor(void*)
    asm("_ZN19CEventVehicleDamageD1Ev");
void StubVehicleDamageDtor(void*) {}
void StubEventAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventAdd(void*, void*, bool) { ++g_eventAdd; }
void* StubGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGlobalGroup() { return g_animBlock; }
unsigned long StubOpenFile(const char*, const char*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
unsigned long StubOpenFile(const char*, const char*) { return 7; }
void StubCloseFile(unsigned long) asm("_ZN8CFileMgr9CloseFileEy");
void StubCloseFile(unsigned long) {}
char* StubLoadLine(unsigned long) asm("_ZN11CFileLoader8LoadLineEy");
char* StubLoadLine(unsigned long) {
    if (g_lineIndex >= g_lines.size())
        return nullptr;
    return const_cast<char*>(g_lines[g_lineIndex++]);
}
void* StubGetAssoc(void*, unsigned)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* StubGetAssoc(void*, unsigned) { return nullptr; }
void* StubHierarchy(void*) asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubHierarchy(void*) { return g_hierarchy.b; }
void* StubMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* StubMatrixArray(void*) { return g_hierarchy.b; }
int StubHAnimIndex(void*, int) asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int StubHAnimIndex(void*, int) { return 0; }
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubColSphereSet(void*, float,
                                            const CVector&,
                                            unsigned char,
                                            unsigned char,
                                            unsigned char)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
__attribute__((weak)) void StubColSphereSet(void* sphere, float r,
                                            const CVector& c,
                                            unsigned char,
                                            unsigned char,
                                            unsigned char) {
    Put<float>(sphere, 0, r);
    Put<CVector>(sphere, 4, c);
}
__attribute__((weak)) void StubCollisionDataCtor(void*)
    asm("_ZN14CCollisionDataC1Ev");
__attribute__((weak)) void StubCollisionDataCtor(void* p) {
    std::memset(p, 0, 0x58);
}
__attribute__((weak)) void StubColModelCtor(void*)
    asm("_ZN9CColModelC1Ev");
__attribute__((weak)) void StubColModelCtor(void* p) {
    std::memset(p, 0, 0x38);
}
__attribute__((weak)) void StubColModelDtor(void*)
    asm("_ZN9CColModelD1Ev");
__attribute__((weak)) void StubColModelDtor(void*) {}
__attribute__((weak)) void StubNormalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* v) {
    const float len =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0.0f) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
}
} // extern "C"

int main() {
    using Fight = CTaskSimpleFight;
    assert(sizeof(Fight) == 0x40);
    assert(sizeof(tMeleeComboSet) == 0x88);
    ResetCounts();
    Raw target;
    {
        Fight task(reinterpret_cast<CEntity*>(target.b), 11, 1000);
        assert(!task.m_bIsFinished && task.m_bIsInControl);
        assert(task.m_nComboSet == -1 && task.m_nCurrentMove == -1);
        assert(task.m_nNextCommand == 11 && task.m_nLastCommand == 0);
        assert(task.m_nIdlePeriod == 1000);
        assert(g_registerRef == 1);
        assert(task.GetTaskType() == 1016);
        // Clone quirk: last command becomes the new next command.
        task.m_nLastCommand = 12;
        CTask* clone = task.Clone();
        auto* cloneFight = static_cast<Fight*>(clone);
        assert(cloneFight->m_nNextCommand == 12);
        assert(cloneFight->m_pTargetEntity ==
               reinterpret_cast<CEntity*>(target.b));
        delete cloneFight;
        // ControlFight only raises the command.
        assert(task.ControlFight(
            reinterpret_cast<CEntity*>(target.b), 5));
        assert(task.m_nNextCommand == 11);
        assert(task.ControlFight(nullptr, 14));
        assert(task.m_nNextCommand == 14);
        assert(task.m_pTargetEntity == nullptr);
    }
    {
        Fight task(nullptr, 0, 100000);
        assert(task.m_nIdlePeriod == 0xEA60); // ctor clamp quirk
    }
    // GetRange clamp.
    Fight::m_aComboData[0].fGroupRange = 2.5f;
    Fight::m_aComboData[1].fGroupRange = 3.5f;
    {
        Fight task(nullptr, 0, 0);
        assert(task.GetRange() == 2.5f); // combo -1 -> index 0
        task.m_nComboSet = 5;
        assert(task.GetRange() == 3.5f);
    }
    // FinishMeleeAnimCB.
    {
        Fight task(nullptr, 0, 0);
        Raw anim;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim.b);
        task.m_nLastCommand = 1;
        Fight::FinishMeleeAnimCB(task.m_pAnim, &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished); // last 1, no idle anim
    }
    // Name tables incl. quirks.
    assert(Fight::GetHitLevel("B") == 3);
    assert(Fight::GetHitLevel("G") == 1);
    assert(Fight::GetHitLevel("L") == 2);
    assert(Fight::GetHitLevel("HL") == 4);
    assert(Fight::GetHitLevel("LL") == 5);
    assert(Fight::GetHitLevel("GL") == 6);
    assert(Fight::GetHitLevel("XX") == 7);
    assert(Fight::GetHitSound(1) == 0x3E);
    assert(Fight::GetHitSound(2) == 0x3D);
    assert(Fight::GetHitSound(8) == 0x44);
    assert(Fight::GetHitSound(99) == 0x3E);
    char knife[] = "KNIFE";
    char unknown[] = "???";
    assert(Fight::GetComboType(knife) == MCOMBO_KNIFE);
    assert(Fight::GetComboType(unknown) == MCOMBO_UNARMED_1);
    // LoadMeleeData: defaults + one parsed combo + levels.
    g_lines = {"# comment",
               "START_LEVELS",
               "HL 0.1 0.2 0.3",
               "END_COMBO",
               "START_COMBO",
               "GROUP GRP",
               "RANGE 1.25",
               "M1 30 60 0.5 HL 9 1 2 15",
               "M2 30 60 0.5 B 8 3 4 0",
               "M3 30 60 0.5 G 7 5 6 0",
               "M4 30 60 0.5 L 6 7 8 0",
               "M5 30 60 0.5 LL 5 9 10 0",
               "BLOCK 30 60",
               "FLAGS 1f",
               "END_COMBO",
               "END_MELEE_DATA"};
    g_lineIndex = 0;
    Fight::LoadMeleeData();
    const tMeleeComboSet& combo0 = Fight::m_aComboData[0];
    assert(combo0.nAnimGroup == 5);
    assert(combo0.fGroupRange == 1.25f);
    assert(std::fabs(combo0.aFireTime[0] - 1.0f) < 1e-5f);
    assert(std::fabs(combo0.aComboTime[0] - 2.0f) < 1e-5f);
    assert(combo0.aRadius[0] == 0.5f);
    assert(combo0.aHitLevel[0] == 4);
    assert(combo0.aDamage[0] == 9);
    assert(combo0.aHitSound[0] == 61);
    assert(combo0.aAltHitSound[0] == 62);
    assert(std::fabs(combo0.aGroundLoopStart - 0.5f) < 1e-5f);
    assert(std::fabs(combo0.aBlockLoopStart - 1.0f) < 1e-5f);
    assert(std::fabs(combo0.aBlockLoopEnd - 2.0f) < 1e-5f);
    assert(combo0.nFlags == 0x1F);
    assert(Fight::m_aHitOffset[0].x == 0.1f);
    // Untouched combo keeps defaults.
    assert(Fight::m_aComboData[1].nAnimGroup == 0x21);
    assert(Fight::m_aComboData[1].aFireTime[0] == 100.0f);
    // FightSetUpCol.
    {
        Fight task(nullptr, 0, 0);
        task.FightSetUpCol(0.75f);
        assert(Fight::m_sStrikeColModel.m_pColData ==
               &Fight::m_sStrikeColData);
        assert(Fight::m_sStrikeColData.m_nNoOfSpheres == 1);
        assert(Get<float>(&Fight::m_sStrikeColModel, 0x24) ==
               0.75f);
        assert(Get<CVector>(&Fight::m_sStrikeColModel, 0).x ==
               -0.75f);
    }
    // GetStrikeDamage branches.
    {
        Fight task(nullptr, 0, 0);
        task.m_nComboSet = 4;
        task.m_nCurrentMove = 0;
        Fight::m_aComboData[0].aDamage[0] = 10;
        Raw ped;
        Put<int>(ped.b, 0x730, 1); // weapon 1 -> x1.5
        assert(task.GetStrikeDamage(
                   reinterpret_cast<CPed*>(ped.b)) == 15.0f);
        g_isPlayer = true;
        Raw playerData;
        Put<void*>(ped.b, 0x540, playerData.b);
        assert(task.GetStrikeDamage(
                   reinterpret_cast<CPed*>(ped.b)) == 20.0f);
        Put<unsigned char>(playerData.b, 0x48, 2);
        assert(task.GetStrikeDamage(
                   reinterpret_cast<CPed*>(ped.b)) == 50.0f);
        g_isPlayer = false;
    }
    // BeHitWhileBlocking.
    {
        Fight task(nullptr, 0, 0);
        task.m_nLastCommand = 2;
        task.m_nComboSet = 4;
        Raw anim;
        Put<void*>(anim.b, 0x28, g_hierarchy.b);
        Put<float>(g_hierarchy.b, 0x18, 10.0f);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim.b);
        Raw ped, attacker, matrix;
        Put<void*>(ped.b, 0x18, matrix.b);
        Put<CVector>(matrix.b, 0x10, CVector(0, 1, 0));
        Put<CVector>(attacker.b, 0x8, CVector(0, 1, 0));
        assert(task.BeHitWhileBlocking(
            reinterpret_cast<CPed*>(ped.b),
            reinterpret_cast<CPed*>(attacker.b), 4, 0));
        assert(Get<unsigned short>(anim.b, 0x46) & 1);
        // Knife combo vs unarmed block is not absorbed.
        Put<unsigned short>(anim.b, 0x46, 0);
        assert(!task.BeHitWhileBlocking(
            reinterpret_cast<CPed*>(ped.b),
            reinterpret_cast<CPed*>(attacker.b), 9, 0));
    }
    // StartAnim attack + negative move + command-1 quirk.
    {
        ResetCounts();
        Fight task(nullptr, 11, 0);
        task.m_nComboSet = 4;
        Fight::m_aComboData[0].nAnimGroup = 0x21;
        Raw ped;
        task.StartAnim(reinterpret_cast<CPed*>(ped.b), 2);
        assert(task.m_pAnim != nullptr);
        assert(g_lastBlendId == 0xD8);
        assert(task.m_nLastCommand == 11 && task.m_nNextCommand == 0);
        assert(task.m_nContinueStrike == 1);
        task.m_nNextCommand = 11;
        task.StartAnim(reinterpret_cast<CPed*>(ped.b), -1);
        assert(task.m_nNextCommand == 0);
        assert(task.m_nLastCommand == 11); // untouched (quirk)
        Fight task2(nullptr, 1, 0);
        task2.StartAnim(reinterpret_cast<CPed*>(ped.b), 0);
        assert(task2.m_nLastCommand == 16); // quirk
        assert(task2.m_bIsFinished);
    }
    // MakeAbortable priorities.
    {
        ResetCounts();
        Fight task(nullptr, 0, 0);
        Raw ped;
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 3, nullptr));
        assert(task.m_nNextCommand == 1);
        Raw anim;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim.b);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
        assert(g_deleteCb == 1);
    }
    // GetAvailableComboSet.
    {
        Fight task(nullptr, 0, 0);
        Raw ped;
        assert(task.GetAvailableComboSet(
                   reinterpret_cast<CPed*>(ped.b), 5) == 0);
        g_weaponInfo[0x6E] = 8;
        Fight::m_aComboData[4].nFlags = 0x0400;
        Fight::m_aComboData[4].nAnimGroup = 0x21;
        assert(task.GetAvailableComboSet(
                   reinterpret_cast<CPed*>(ped.b), 0) == 8);
    }
    // ChooseAttackAI with no flags is 0 regardless of rand.
    {
        Fight task(nullptr, 11, 0);
        task.m_nComboSet = 4;
        Fight::m_aComboData[0].nFlags = 0;
        Raw ped;
        assert(task.ChooseAttackAI(
                   reinterpret_cast<CPed*>(ped.b)) == 0);
    }
    // ProcessPed finished + idle paths.
    {
        ResetCounts();
        Fight task(nullptr, 0, 0);
        Raw ped, intelligence;
        Put<void*>(ped.b, 0x538, intelligence.b);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        Fight task2(nullptr, 0, 0);
        g_weaponInfo[0x6E] = 4;
        Put<unsigned char>(ped.b, 0x8FD, 4);
        Fight::m_aComboData[0].nAnimGroup = 0x21;
        assert(!task2.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(!task2.m_bIsInControl);
        assert(task2.m_pIdleAnim != nullptr);
    }
    // FightStrike with nobody nearby.
    {
        ResetCounts();
        Fight task(nullptr, 11, 0);
        task.m_nComboSet = 4;
        task.m_nCurrentMove = 0;
        Fight::m_aComboData[0].aRadius[0] = 1.0f;
        Raw ped, intelligence, matrix;
        Put<void*>(ped.b, 0x538, intelligence.b);
        Put<void*>(ped.b, 0x18, matrix.b);
        CVector pos(1, 2, 3);
        assert(task.FightStrike(reinterpret_cast<CPed*>(ped.b),
                                pos) == 0);
        assert(Get<CVector>(ped.b, 0x8F0).x == 1.0f);
    }
    // FightHitPed damage path + FightHitObj smoke.
    {
        ResetCounts();
        Fight task(nullptr, 11, 0);
        task.m_nComboSet = 4;
        task.m_nCurrentMove = 0;
        Raw ped, attacker, intelligence;
        Put<void*>(ped.b, 0x538, intelligence.b);
        Put<int>(attacker.b, 0x730, 1); Put<int>(ped.b, 0x730, 1);
        CVector pos(0, 1, 0), hitPos(0, 1, 0);
        CPed* result = task.FightHitPed(
            reinterpret_cast<CPed*>(ped.b),
            reinterpret_cast<CPed*>(attacker.b), pos, hitPos, 3);
        assert(result == reinterpret_cast<CPed*>(ped.b));
        assert(task.m_nContinueStrike == -1);
        assert(g_eventAdd == 1);
        Raw object;
        Put<float>(object.b, 0x1C4, 0.0f);
        Raw objPtr;
        Put<void*>(object.b, 0x1C4, objPtr.b);
        Put<float>(objPtr.b, 0x18, 1.0f);
        task.FightHitObj(reinterpret_cast<CPed*>(ped.b),
                         reinterpret_cast<CObject*>(object.b), pos,
                         hitPos, 0, 0);
        assert(g_objectDamage == 1);
    }
    std::printf("test_task_simple_fight: OK\n");
    return 0;
}
