// Host tests for CCarCtrl. External classes are stubbed at their
// real mangled names (generated list); only CarCtrl.cpp is linked.
// Pure-logic functions are exercised; INFERENSI steering/generation
// paths are not covered here.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Vehicles/CarCtrl.h"

static int failures = 0;
static int g_hasCollisionCalls = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

alignas(16) char stub_data_0[0x10000] asm("EmptyNodeAddress");
alignas(16) char stub_data_1[0x10000] asm("MI_GANG_SMOKE");
alignas(16) char stub_data_2[0x10000] asm("MI_ROADBLOCKFUCKEDCAR1");
alignas(16) char stub_data_3[0x10000] asm("MI_ROADBLOCKFUCKEDCAR2");
alignas(16) char stub_data_4[0x10000] asm("MI_ROADWORKBARRIER1");
alignas(16) char stub_data_5[0x10000] asm("TheCamera");
alignas(16) char stub_data_6[0x10000] asm("ThePaths");
extern "C" void stub_fn_7() asm("_Z12CrossProductRK7CVectorS1_");
void stub_fn_7() {}
extern "C" void stub_fn_8() asm("_Z13FindPlayerPedi");
void stub_fn_8() {}
extern "C" void stub_fn_9() asm("_Z15FindPlayerCoorsi");
void stub_fn_9() {}
extern "C" void stub_fn_10() asm("_Z15FindPlayerSpeedi");
void stub_fn_10() {}
extern "C" void stub_fn_11() asm("_Z16FindFlightHeightP6CPlanef");
void stub_fn_11() {}
extern "C" void stub_fn_12() asm("_Z16FindPlayerEntityi");
void stub_fn_12() {}
extern "C" void stub_fn_13() asm("_Z16FindPlayerWantedi");
void stub_fn_13() {}
extern "C" void stub_fn_14() asm("_Z17FindPlayerVehicleib");
void stub_fn_14() {}
extern "C" void stub_fn_15() asm("_Z18GetAccidentManagerv");
void stub_fn_15() {}
extern "C" void stub_fn_16() asm("_Z23FindPlayerCentreOfWorldi");
void stub_fn_16() {}
extern "C" void stub_fn_17() asm("_ZN10CAutoPilot11ModifySpeedEf");
void stub_fn_17() {}
extern "C" void stub_fn_18() asm("_ZN10CAutoPilot17RemoveOnePathNodeEv");
void stub_fn_18() {}
extern "C" void stub_fn_19() asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
void stub_fn_19() {}
extern "C" void stub_fn_20() asm("_ZN10CCollision15DistAlongLine2DEffffff");
void stub_fn_20() {}
extern "C" __attribute__((weak)) void stub_fn_21() asm("_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf");
void stub_fn_21() {}
extern "C" __attribute__((weak)) void stub_fn_22() asm("_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfR9CColPointP15CStoredCollPoly");
void stub_fn_22() {}
extern "C" void stub_fn_23() asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
void stub_fn_23() {}
extern "C" void stub_fn_24() asm("_ZN10CModelInfo10IsCarModelEi");
void stub_fn_24() {}
extern "C" void stub_fn_25() asm("_ZN10CModelInfo11IsBoatModelEi");
void stub_fn_25() {}
alignas(16) char stub_data_26[0x10000] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern "C" void stub_fn_27() asm("_ZN10CStreaming12RequestModelEii");
void stub_fn_27() {}
alignas(16) char stub_data_28[0x10000] asm("_ZN10CStreaming16ms_aInfoForModelE");
extern "C" void stub_fn_29() asm("_ZN10CStreaming21GetDefaultCopCarModelEj");
void stub_fn_29() {}
extern "C" void stub_fn_30() asm("_ZN10CStreaming23StreamAmbulanceAndMedicEb");
void stub_fn_30() {}
extern "C" void stub_fn_31() asm("_ZN10CStreaming24GetDefaultAmbulanceModelEv");
void stub_fn_31() {}
extern "C" void stub_fn_32() asm("_ZN10CStreaming25GetDefaultFireEngineModelEv");
void stub_fn_32() {}
extern "C" void stub_fn_33() asm("_ZN10CStreaming26StreamFireEngineAndFiremanEb");
void stub_fn_33() {}
extern "C" void stub_fn_34() asm("_ZN10CStreaming33PossiblyStreamCarOutAfterCreationEi");
void stub_fn_34() {}
extern "C" void stub_fn_35() asm("_ZN11CAutomobile19PlaceOnRoadProperlyEv");
void stub_fn_35() {}
extern "C" void stub_fn_36() asm("_ZN11CAutomobileC1Eihh");
void stub_fn_36() {}
extern "C" void stub_fn_37() asm("_ZN11CEventGroup3AddER6CEventb");
void stub_fn_37() {}
extern "C" void stub_fn_38() asm("_ZN11CPopulation11PickGangCarEi");
void stub_fn_38() {}
alignas(16) char stub_data_39[0x10000] asm("_ZN11CPopulation11m_CarGroupsE");
alignas(16) char stub_data_40[0x10000] asm("_ZN11CPopulation13m_LoadedBoatsE");
alignas(16) char stub_data_41[0x10000] asm("_ZN11CPopulation16m_LoadedGangCarsE");
alignas(16) char stub_data_42[0x10000] asm("_ZN11CPopulation17m_nNumCarsInGroupE");
alignas(16) char stub_data_43[0x10000] asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
alignas(16) char stub_data_44[0x10000] asm("_ZN11CPopulation23m_bDontCreateRandomCopsE");
extern "C" void stub_fn_45() asm("_ZN11CPopulation25FindCarMultiplierMotorwayEv");
void stub_fn_45() {}
alignas(16) char stub_data_46[0x10000] asm("_ZN11CPopulation25m_InAppropriateLoadedCarsE");
alignas(16) char stub_data_47[0x10000] asm("_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
extern "C" __attribute__((weak)) void stub_fn_48() asm("_ZN11CRoadBlocks27GenerateRoadBlockPedsForCarEP8CVehiclei8ePedType");
void stub_fn_48() {}
alignas(16) char stub_data_49[0x10000] asm("_ZN11CTheScripts14MissionCleanUpE");
alignas(16) char stub_data_50[0x10000] asm("_ZN11CTheScripts19ForceRandomCarModelE");
extern "C" void stub_fn_51() asm("_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity");
void stub_fn_51() {}
alignas(16) char stub_data_52[0x10000] asm("_ZN11CTheScripts9StuckCarsE");
extern "C" void stub_fn_53() asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void stub_fn_53() {}
extern "C" void stub_fn_54() asm("_ZN12CCarPathLink16OneWayLaneOffsetEv");
void stub_fn_54() {}
alignas(16) char stub_data_55[0x10000] asm("_ZN12CCutsceneMgr10ms_runningE");
extern "C" void stub_fn_56() asm("_ZN12CFireManager15FindNearestFireERK7CVectorbb");
void stub_fn_56() {}
extern "C" void stub_fn_57() asm("_ZN12CFireManager22GetNumOfNonScriptFiresEv");
void stub_fn_57() {}
extern "C" void stub_fn_58() asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void stub_fn_58() {}
extern "C" void stub_fn_59() asm("_ZN13CMonsterTruckC1Eih");
void stub_fn_59() {}
extern "C" void stub_fn_60() asm("_ZN14CDamageManager14SetWheelStatusEij");
void stub_fn_60() {}
extern "C" void stub_fn_61() asm("_ZN14CStuckCarCheck20ClearStuckFlagForCarEi");
void stub_fn_61() {}
extern "C" void stub_fn_62() asm("_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb");
void stub_fn_62() {}
extern "C" void stub_fn_63() asm("_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle");
void stub_fn_63() {}
extern "C" void stub_fn_64() asm("_ZN15CLoadedCarGroup13PickRandomCarEbb");
void stub_fn_64() {}
extern "C" void stub_fn_65() asm("_ZN15CLoadedCarGroup18PickLeastUsedModelEi");
void stub_fn_65() {}
extern "C" void stub_fn_66() asm("_ZN15CLoadedCarGroup5ClearEv");
void stub_fn_66() {}
extern "C" void stub_fn_67() asm("_ZN15CMissionCleanup15AddEntityToListEih");
void stub_fn_67() {}
extern "C" void stub_fn_68() asm("_ZN16CAccidentManager22GetNearestFreeAccidentERK7CVectorb");
void stub_fn_68() {}
alignas(16) char stub_data_69[0x10000] asm("_ZN17CTheCarGenerators34GenerateEvenIfPlayerIsCloseCounterE");
extern "C" __attribute__((weak)) void stub_fn_70() asm("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
void stub_fn_70() {}
extern "C" void stub_fn_71() asm("_ZN21CEventAcquaintancePedC1EP4CPed");
void stub_fn_71() {}
extern "C" void stub_fn_72() asm("_ZN21CEventAcquaintancePedD1Ev");
void stub_fn_72() {}
extern "C" void stub_fn_73() asm("_ZN25CEventPotentialGetRunOverC1EP8CVehicle");
void stub_fn_73() {}
extern "C" void stub_fn_74() asm("_ZN25CEventPotentialGetRunOverD1Ev");
void stub_fn_74() {}
extern "C" void stub_fn_75() asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");
void stub_fn_75() {}
alignas(16) char stub_data_76[0x10000] asm("_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE");
extern "C" void stub_fn_77() asm("_ZN4CBmxC1Eih");
void stub_fn_77() {}
extern "C" void stub_fn_78() asm("_ZN4CPed21GiveObjectToPedToHoldEih");
void stub_fn_78() {}
extern "C" void stub_fn_79() asm("_ZN4CPed25UpdateStatEnteringVehicleEv");
void stub_fn_79() {}
extern "C" void stub_fn_80() asm("_ZN5CBike19PlaceOnRoadProperlyEv");
void stub_fn_80() {}
extern "C" void stub_fn_81() asm("_ZN5CBikeC1Eih");
void stub_fn_81() {}
extern "C" void stub_fn_82() asm("_ZN5CBoatC1Eih");
void stub_fn_82() {}
alignas(16) char stub_data_83[0x10000] asm("_ZN5CGame8currAreaE");
extern "C" void stub_fn_84() asm("_ZN5CHeliC1Eih");
void stub_fn_84() {}
extern "C" void stub_fn_85() asm("_ZN5CTasknwEm");
void stub_fn_85() {}
extern "C" void stub_fn_86() asm("_ZN6CCarAI18CarHasReasonToStopEP8CVehicle");
void stub_fn_86() {}
extern "C" void stub_fn_87() asm("_ZN6CCarAI21AddAmbulanceOccupantsEP8CVehicle");
void stub_fn_87() {}
extern "C" void stub_fn_88() asm("_ZN6CCarAI21AddFiretruckOccupantsEP8CVehicle");
void stub_fn_88() {}
extern "C" void stub_fn_89() asm("_ZN6CCarAI21AddPoliceCarOccupantsEP8CVehicleb");
void stub_fn_89() {}
extern "C" void stub_fn_90() asm("_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle");
void stub_fn_90() {}
extern "C" void stub_fn_91() asm("_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv");
void stub_fn_91() {}
alignas(16) char stub_data_92[0x10000] asm("_ZN6CCheat15m_aCheatsActiveE");
extern "C" void stub_fn_93() asm("_ZN6CDebug8DebugLogEPKcz");
void stub_fn_93() {}
extern "C" void stub_fn_94() asm("_ZN6CPlane27DoPlaneGenerationAndRemovalEv");
void stub_fn_94() {}
extern "C" void stub_fn_95() asm("_ZN6CPlane9SetGearUpEv");
void stub_fn_95() {}
extern "C" void stub_fn_96() asm("_ZN6CPlaneC1Eih");
void stub_fn_96() {}
alignas(16) char stub_data_97[0x10000] asm("_ZN6CPools15ms_pVehiclePoolE");
alignas(16) char stub_data_98[0x10000] asm("_ZN6CTimer12ms_fTimeStepE");
alignas(16) char stub_data_99[0x10000] asm("_ZN6CTimer14m_FrameCounterE");
alignas(16) char stub_data_100[0x10000] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
alignas(16) char stub_data_101[0x10000] asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
extern "C" void stub_fn_102() asm("_ZN6CTrain27DoTrainGenerationAndRemovalEv");
void stub_fn_102() {}
extern "C" void stub_fn_103() asm("_ZN6CTrainC1Eih");
void stub_fn_103() {}
alignas(16) char stub_data_104[0x10000] asm("_ZN6CWorld13PlayerInFocusE");
extern "C" void stub_fn_105() asm("_ZN6CWorld14ClearScanCodesEv");
void stub_fn_105() {}
alignas(16) char stub_data_106[0x10000] asm("_ZN6CWorld17ms_aRepeatSectorsE");
extern "C" void stub_fn_107() asm("_ZN6CWorld19FindGroundZForCoordEff");
void stub_fn_107() {}
extern "C" void stub_fn_108() asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
void stub_fn_108() {}
alignas(16) char stub_data_109[0x10000] asm("_ZN6CWorld19ms_nCurrentScanCodeE");
extern "C" void stub_fn_110() asm("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb");
void stub_fn_110() {}
extern "C" void stub_fn_111() asm("_ZN6CWorld3AddEP7CEntity");
void stub_fn_111() {}
extern "C" void stub_fn_112() asm("_ZN6CWorld6RemoveEP7CEntity");
void stub_fn_112() {}
alignas(16) char stub_data_113[0x10000] asm("_ZN6CWorld7PlayersE");
extern "C" void stub_fn_114() asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
void stub_fn_114() {}
extern "C" void stub_fn_115() asm("_ZN7CCamera16GetLookDirectionEv");
void stub_fn_115() {}
extern "C" void stub_fn_116() asm("_ZN7CCranes33IsThisCarBeingTargettedByAnyCraneEP8CVehicle");
void stub_fn_116() {}
extern "C" void stub_fn_117() asm("_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_");
void stub_fn_117() {}
extern "C" void stub_fn_118() asm("_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff");
void stub_fn_118() {}
extern "C" void stub_fn_119() asm("_ZN7CEntity13GetIsOnScreenEv");
void stub_fn_119() {}
extern "C" void stub_fn_120() asm("_ZN7CEntity17RegisterReferenceEPPS_");
void stub_fn_120() {}
extern "C" void stub_fn_121() asm("_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv");
void stub_fn_121() {}
extern "C" void stub_fn_122() asm("_ZN7CMatrixaSERKS_");
void stub_fn_122() {}
extern "C" void stub_fn_123(CVector* self)
    asm("_ZN7CVector9NormaliseEv");
void stub_fn_123(CVector* self) {
    float m = std::sqrt(self->x * self->x + self->y * self->y +
                        self->z * self->z);
    if (m > 0.0f) {
        self->x /= m;
        self->y /= m;
        self->z /= m;
    }
}
// Capture AddProjectile + DistToMathematicalLine untuk fix
// PossiblyFireHSMissile/FireHeliRocketsAtTarget (disasm
// ab39a4ce 0x3BDD08/0x3BEAE8).
static int g_projCalls = 0;
static int g_projWeapon = -1;
static float g_projSpawn[3] = {0, 0, 0};
static float g_projSpeed = 0.0f;
static const void* g_projTarget = nullptr;
extern "C" void stub_add_projectile(void*, int weapon, CVector spawn,
                                    float speed, CVector*,
                                    void* target)
    asm("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType"
        "7CVectorfPS3_S1_");
void stub_add_projectile(void*, int weapon, CVector spawn,
                         float speed, CVector*, void* target) {
    ++g_projCalls;
    g_projWeapon = weapon;
    g_projSpawn[0] = spawn.x;
    g_projSpawn[1] = spawn.y;
    g_projSpawn[2] = spawn.z;
    g_projSpeed = speed;
    g_projTarget = target;
}
static float g_distLineResult = 0.0f;
extern "C" float stub_dist_line(const CVector*, const CVector*,
                                const CVector*)
    asm("_ZN10CCollision22DistToMathematicalLineEPK7CVectorS2_S2_");
float stub_dist_line(const CVector*, const CVector*,
                     const CVector*) {
    return g_distLineResult;
}
extern "C" void stub_fn_124() asm("_ZN7CWanted14AreFbiRequiredEv");
void stub_fn_124() {}
extern "C" void stub_fn_125() asm("_ZN7CWanted15AreArmyRequiredEv");
void stub_fn_125() {}
extern "C" void stub_fn_126() asm("_ZN7CWanted15AreSwatRequiredEv");
void stub_fn_126() {}
extern "C" void stub_fn_127() asm("_ZN8CGarages26IsPointWithinHideOutGarageER7CVector");
void stub_fn_127() {}
extern "C" void stub_fn_128() asm("_ZN8CGeneral11GetATanOfXYEff");
void stub_fn_128() {}
extern "C" void stub_fn_129() asm("_ZN8CTrailerC1Eih");
void stub_fn_129() {}
extern "C" __attribute__((weak)) void stub_fn_130() asm("_ZN8CVehicle11SetUpDriverEibb");
void stub_fn_130() {}
extern "C" void stub_fn_131() asm("_ZN8CVehicle14SetupPassengerEiibb");
void stub_fn_131() {}
extern "C" void stub_fn_132() asm("_ZN8CVehicle20FireFixedMachineGunsEv");
void stub_fn_132() {}
extern "C" void stub_fn_133() asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
void stub_fn_133() {}
extern "C" void stub_fn_134() asm("_ZN8CVehicle29UpdateLightingFromStoredPolysEv");
void stub_fn_134() {}
extern "C" void stub_fn_135() asm("_ZN8CVehicledlEPv");
void stub_fn_135() {}
extern "C" void stub_fn_136() asm("_ZN8CVehiclenwEm");
void stub_fn_136() {}
extern "C" void stub_fn_137() asm("_ZN9CColStore18HasCollisionLoadedERK7CVectori");
void stub_fn_137() {
    ++g_hasCollisionCalls;
    __asm__ volatile("mov $1, %%eax" ::: "eax");  // return true
}
extern "C" void stub_fn_138() asm("_ZN9CGangWars19DontCreateCiviliansEv");
void stub_fn_138() {}
extern "C" void stub_fn_139() asm("_ZN9CGangWars22GangWarFightingGoingOnEv");
void stub_fn_139() {}
extern "C" void stub_fn_140() asm("_ZN9CPathFind12DoPathSearchEh7CVector12CNodeAddressS0_PS1_PsiPffS2_fbS1_bb");
void stub_fn_140() {}
extern "C" void stub_fn_141() asm("_ZN9CPathFind18RemoveBadStartNodeE7CVectorP12CNodeAddressPs");
void stub_fn_141() {}
extern "C" void stub_fn_142() asm("_ZN9CPathFind19FindXRegionForCoorsEf");
void stub_fn_142() {}
extern "C" void stub_fn_143() asm("_ZN9CPathFind19FindYRegionForCoorsEf");
void stub_fn_143() {}
extern "C" void stub_fn_144() asm("_ZN9CPathFind21AreNodesLoadedForAreaEffff");
void stub_fn_144() {}
extern "C" void stub_fn_145() asm("_ZN9CPathFind24Find2NodesForCarCreationE7CVectorP12CNodeAddressS2_b");
void stub_fn_145() {}
extern "C" void stub_fn_146() asm("_ZN9CPathFind37FindNodeClosestToCoorsFavourDirectionE7CVectorhff");
void stub_fn_146() {}
alignas(16) char stub_data_147[0x10000] asm("_ZN9CPopCycle14m_NumCops_CarsE");
alignas(16) char stub_data_148[0x10000] asm("_ZN9CPopCycle15m_NumGangs_CarsE");
alignas(16) char stub_data_149[0x10000] asm("_ZN9CPopCycle15m_NumOther_CarsE");
alignas(16) char stub_data_150[0x10000] asm("_ZN9CPopCycle15m_pCurrZoneInfoE");
alignas(16) char stub_data_151[0x10000] asm("_ZN9CPopCycle17m_NumDealers_CarsE");
extern "C" void stub_fn_152() asm("_ZN9CQuadBikeC1Eih");
void stub_fn_152() {}
alignas(16) char stub_data_153[0x10000] asm("_ZN9CTheZones11m_CurrLevelE");
extern "C" void stub_fn_154() asm("_ZNK16CAccidentManager24ComputeNoOfFreeAccidentsEv");
void stub_fn_154() {}
extern "C" void stub_fn_155() asm("_ZNK4CPed8IsPlayerEv");
void stub_fn_155() {}
extern "C" void stub_fn_156() asm("_ZNK7CEntity14GetBoundCentreEv");
void stub_fn_156() {}
extern "C" void stub_fn_157() asm("_ZNK8CVehicle12CanBeDeletedEv");
void stub_fn_157() {}
extern "C" void stub_fn_158() asm("_ZNK8CVehicle12IsUpsideDownEv");
void stub_fn_158() {}
extern "C" void stub_fn_159() asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
void stub_fn_159() {}
extern "C" void stub_fn_160() asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
void stub_fn_160() {}
extern "C" void stub_fn_161() asm("_ZdlPvm");
void stub_fn_161() {}
extern "C" void stub_fn_162() asm("__gxx_personality_v0");
void stub_fn_162() {}
extern "C" void stub_fn_163() asm("__stack_chk_fail");
void stub_fn_163() {}
extern "C" void stub_fn_164() asm("atanf");
void stub_fn_164() {}
extern "C" void stub_fn_165() asm("fmaxf");
void stub_fn_165() {}
extern "C" void stub_fn_166() asm("fminf");
void stub_fn_166() {}
extern "C" void stub_fn_167() asm("gFireManager");
void stub_fn_167() {}
extern "C" void stub_fn_168() asm("sincosf");
void stub_fn_168() {}

int main() {
    // Layout
    CHECK(sizeof(CCarCtrl) == 1);
    CHECK(sizeof(CNodeAddress) == 4);
    CHECK(sizeof(CLinkAddress) == 2);
    CNodeAddress empty;
    empty.SetEmpty();
    CHECK(empty.IsEmpty());
    CHECK(empty.Region == 0xFFFF && empty.Index == 0xFFFF);

    // FindSpeedMultiplierWithSpeedFromNodes table (TERAMATI)
    CHECK(CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(-1) ==
          0.5f);
    CHECK(CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(0) ==
          0.65f);
    CHECK(CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(1) ==
          1.0f);
    CHECK(CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(2) ==
          2.3f);
    CHECK(CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(7) ==
          1.0f);

    // FindSpeedMultiplier wrap/clamp
    CHECK(std::fabs(CCarCtrl::FindSpeedMultiplier(0.0f, 0.1f,
                                                  0.5f, 0.2f) -
                    1.0f) < 1e-6f);
    CHECK(std::fabs(CCarCtrl::FindSpeedMultiplier(1.0f, 0.1f,
                                                  0.5f, 0.2f) -
                    0.2f) < 1e-6f);

    // Stub-mobile functions always false (TERAMATI)
    CHECK(CCarCtrl::MapCouldMoveInThisArea(0.0f, 0.0f) == false);

    // BoatWithTallMast models 454/484 (TERAMATI)
    alignas(16) static char vehStorage[0x1000];
    std::memset(vehStorage, 0, sizeof(vehStorage));
    CVehicle* veh = reinterpret_cast<CVehicle*>(vehStorage);
    // m_nModelIndex at 0x32 (CEntity layout)
    CHECK(CCarCtrl::BoatWithTallMast(454) == true);
    CHECK(CCarCtrl::BoatWithTallMast(484) == true);
    CHECK(CCarCtrl::BoatWithTallMast(400) == false);

    // ThisVehicleShouldTryNotToTurn model list (TERAMATI)
    *reinterpret_cast<int16*>(vehStorage + 0x32) = 431;
    CHECK(CCarCtrl::ThisVehicleShouldTryNotToTurn(veh) == true);
    *reinterpret_cast<int16*>(vehStorage + 0x32) = 400;
    CHECK(CCarCtrl::ThisVehicleShouldTryNotToTurn(veh) == false);

    // FindIntersection2Lines: lines (0,0)+t(1,0) and (5,-5)+s(0,1)
    float ix = 0.0f, iy = 0.0f;
    CCarCtrl::FindIntersection2Lines(0.0f, 0.0f, 1.0f, 0.0f, 5.0f,
                                     -5.0f, 0.0f, 1.0f, &ix, &iy);
    CHECK(std::fabs(ix - 5.0f) < 1e-6f);
    CHECK(std::fabs(iy) < 1e-6f);
    // Parallel: t = 0 quirk (TERAMATI)
    CCarCtrl::FindIntersection2Lines(1.0f, 2.0f, 1.0f, 0.0f, 0.0f,
                                     0.0f, 1.0f, 0.0f, &ix, &iy);
    CHECK(ix == 1.0f && iy == 2.0f);

    // Sequence helpers
    std::srand(12345);
    CCarCtrl::InitSequence(10);
    int32 element = CCarCtrl::FindSequenceElement(0);
    CHECK(element >= -10 && element < 20);

    // Interest list
    CCarCtrl::ClearInterestingVehicleList();
    CHECK(CCarCtrl::IsThisVehicleInteresting(veh) == false);
    CCarCtrl::RegisterVehicleOfInterest(veh);
    CHECK(CCarCtrl::IsThisVehicleInteresting(veh) == true);
    int32 colour = -1;
    CHECK(CCarCtrl::IsThisVehicleOnRadar(veh, &colour) == 1);
    CHECK(colour == 1); // not law, flags zero
    CCarCtrl::RemoveFromInterestingVehicleList(veh);
    CHECK(CCarCtrl::IsThisVehicleInteresting(veh) == false);

    // UpdateCarCount createdBy=1 (random), add/remove clamp.
    // AddOrSub: 0 = add, nonzero = subtract (TERAMATI disasm
    // ab39a4ce 0x3BF8A0: cbz w9 -> tabel add 0x3BF8F8;
    // nonzero -> tabel subtract 0x3BF8B8).
    CCarCtrl::NumRandomCars = 0;
    CCarCtrl::NumLawEnforcerCars = 0;
    *reinterpret_cast<uint8*>(vehStorage + 0x610) = 1;
    *reinterpret_cast<uint64*>(vehStorage + 0x568) = 0;
    CCarCtrl::UpdateCarCount(veh, 0);
    CHECK(CCarCtrl::NumRandomCars == 1);
    CCarCtrl::UpdateCarCount(veh, 1);
    CHECK(CCarCtrl::NumRandomCars == 0);
    CCarCtrl::UpdateCarCount(veh, 1);
    CHECK(CCarCtrl::NumRandomCars == 0); // clamped

    // SwitchBetweenPhysicsAndGhost gate createdBy (disasm
    // ab39a4ce 0x3B5B60 cmp #2 / b.ne ret): hanya ==2 lanjut.
    std::memset(vehStorage, 0, sizeof(vehStorage));
    *reinterpret_cast<void**>(vehStorage + 0x18) =
        vehStorage + 0x800;  // matrix
    *reinterpret_cast<uint8*>(vehStorage + 0x65) = 0x40;
    *reinterpret_cast<uint8*>(vehStorage + 0x610) = 2;
    *reinterpret_cast<uint8*>(vehStorage + 0x5A) =
        static_cast<uint8>(3 | (12 << 3));  // status 12
    g_hasCollisionCalls = 0;
    CCarCtrl::SwitchBetweenPhysicsAndGhost(veh);
    CHECK(g_hasCollisionCalls == 1);
    CHECK((*reinterpret_cast<uint8*>(vehStorage + 0x5A) >> 3) ==
          3);
    *reinterpret_cast<uint8*>(vehStorage + 0x610) = 1;
    *reinterpret_cast<uint8*>(vehStorage + 0x5A) =
        static_cast<uint8>(3 | (12 << 3));
    CCarCtrl::SwitchBetweenPhysicsAndGhost(veh);
    CHECK(g_hasCollisionCalls == 1);  // tidak lanjut
    CHECK((*reinterpret_cast<uint8*>(vehStorage + 0x5A) >> 3) ==
          12);

    // PossiblyFireHSMissile/FireHeliRocketsAtTarget (fix disasm
    // ab39a4ce): bucket timer, dist, dot, spawn, weapon.
    {
        alignas(16) static char tgtStorage[0x800];
        std::memset(vehStorage, 0, sizeof(vehStorage));
        std::memset(tgtStorage, 0, sizeof(tgtStorage));
        char* mat = vehStorage + 0x800;
        *reinterpret_cast<void**>(vehStorage + 0x18) = mat;
        // right (1,0,0), forward (0,1,0), up (0,0,1), pos 10,20,30
        *reinterpret_cast<float*>(mat + 0x00) = 1.0f;
        *reinterpret_cast<float*>(mat + 0x14) = 1.0f;
        *reinterpret_cast<float*>(mat + 0x28) = 1.0f;
        *reinterpret_cast<float*>(mat + 0x30) = 10.0f;
        *reinterpret_cast<float*>(mat + 0x34) = 20.0f;
        *reinterpret_cast<float*>(mat + 0x38) = 30.0f;
        *reinterpret_cast<float*>(vehStorage + 0x08) = 10.0f;
        *reinterpret_cast<float*>(vehStorage + 0x0C) = 20.0f;
        *reinterpret_cast<float*>(vehStorage + 0x10) = 30.0f;
        // target 100 di depan
        *reinterpret_cast<float*>(tgtStorage + 0x08) = 10.0f;
        *reinterpret_cast<float*>(tgtStorage + 0x0C) = 120.0f;
        *reinterpret_cast<float*>(tgtStorage + 0x10) = 30.0f;
        uint32* timerNow =
            reinterpret_cast<uint32*>(stub_data_100);
        uint32* timerPrev =
            reinterpret_cast<uint32*>(stub_data_101);
        *timerNow = 10000;
        *timerPrev = 0;
        g_projCalls = 0;
        CCarCtrl::PossiblyFireHSMissile(
            veh, reinterpret_cast<CEntity*>(tgtStorage));
        CHECK(g_projCalls == 1);
        CHECK(g_projWeapon == 20);
        CHECK(std::fabs(g_projSpawn[0] - 10.0f) < 1e-6f);
        CHECK(std::fabs(g_projSpawn[1] - 24.0f) < 1e-6f);
        CHECK(std::fabs(g_projSpawn[2] - 27.0f) < 1e-6f);
        CHECK(g_projSpeed == 1.0f);
        CHECK(g_projTarget == tgtStorage);
        // bucket sama -> tidak menembak
        *timerPrev = 10500;
        CCarCtrl::PossiblyFireHSMissile(
            veh, reinterpret_cast<CEntity*>(tgtStorage));
        CHECK(g_projCalls == 1);
        // terlalu dekat (dist 20 <= 30)
        *timerPrev = 0;
        *reinterpret_cast<float*>(tgtStorage + 0x0C) = 40.0f;
        CCarCtrl::PossiblyFireHSMissile(
            veh, reinterpret_cast<CEntity*>(tgtStorage));
        CHECK(g_projCalls == 1);
        // FireHeli: byte +0x6A3, bucket 250, garis < 7
        *reinterpret_cast<float*>(tgtStorage + 0x0C) = 70.0f;
        g_distLineResult = 3.0f;
        *reinterpret_cast<uint8*>(vehStorage + 0x6A3) = 0;
        CCarCtrl::FireHeliRocketsAtTarget(
            reinterpret_cast<CAutomobile*>(veh),
            reinterpret_cast<CEntity*>(tgtStorage));
        CHECK(g_projCalls == 2);
        CHECK(g_projWeapon == 19);
        CHECK(g_projTarget == nullptr);
        float side = (((static_cast<uint64>(10000) *
                        0x10624DD3ull) >>
                       36) &
                      1)
                         ? -1.5f
                         : 1.5f;
        CHECK(std::fabs(g_projSpawn[0] - (10.0f + side)) < 1e-6f);
        CHECK(std::fabs(g_projSpawn[1] - 24.0f) < 1e-6f);
        *reinterpret_cast<uint8*>(vehStorage + 0x6A3) = 1;
        CCarCtrl::FireHeliRocketsAtTarget(
            reinterpret_cast<CAutomobile*>(veh),
            reinterpret_cast<CEntity*>(tgtStorage));
        CHECK(g_projCalls == 2);  // byte gate
        *reinterpret_cast<uint8*>(vehStorage + 0x6A3) = 4;
        g_distLineResult = 7.0f;
        CCarCtrl::FireHeliRocketsAtTarget(
            reinterpret_cast<CAutomobile*>(veh),
            reinterpret_cast<CEntity*>(tgtStorage));
        CHECK(g_projCalls == 2);  // garis >= 7
    }

    // Init statics (TERAMATI initial values)
    CCarCtrl::Init();
    CHECK(CCarCtrl::CarDensityMultiplier == 1.0f);
    CHECK(CCarCtrl::MaxNumberOfCarsInUse == 12);
    CHECK(CCarCtrl::bAllowEmergencyServicesToBeCreated == true);
    CHECK(CCarCtrl::CountDownToCarsAtStart == 2);
    CHECK(CCarCtrl::NumRandomCars == 0);

    if (failures == 0)
        std::printf("test_car_ctrl: all checks passed\n");
    return failures ? 1 : 0;
}
