// Host tests for Train.cpp (CTrain 48 ledger symbols +
// CTrainNode/free functions of the same TU). Externals are
// weak inert stubs (real reversed classes win when linked);
// only pure-logic paths are exercised. Trains are raw zeroed
// storage with the real CTrain vtable installed, so no ctor
// externals run.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/Train.h"

#define WEAK __attribute__((weak))

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

extern char TrainVtable[] asm("_ZTV6CTrain");

struct RawTrain {
    alignas(16) uint8 storage[sizeof(CTrain)];
    CTrain* train;
    RawTrain() {
        std::memset(storage, 0, sizeof(storage));
        *reinterpret_cast<void**>(storage) = TrainVtable + 0x10;
        train = reinterpret_cast<CTrain*>(storage);
    }
};

int main() {
    // Chain helpers.
    RawTrain a, b, c;
    a.train->pLinkedToBackward = b.train;
    b.train->pLinkedToForward = a.train;
    b.train->pLinkedToBackward = c.train;
    c.train->pLinkedToForward = b.train;
    CHECK(CTrain::FindEngine(c.train) == a.train);
    CHECK(CTrain::FindCaboose(a.train) == c.train);
    CHECK(CTrain::FindCarriage(a.train, 0) == a.train);
    CHECK(CTrain::FindCarriage(a.train, 2) == c.train);
    CHECK(CTrain::FindCarriage(a.train, 3) == nullptr);
    CHECK(a.train->FindNumCarriagesPulled() == 2);
    CHECK(c.train->FindNumCarriagesPulled() == 0);

    // Speed setters honour bDirection.
    a.train->m_nTrainFlags.bDirection = true;
    CTrain::SetTrainSpeed(a.train, 100.0f);
    CHECK_NEAR(a.train->LinearSpeed, 2.0f);
    a.train->m_nTrainFlags.bDirection = false;
    CTrain::SetTrainSpeed(a.train, 100.0f);
    CHECK_NEAR(a.train->LinearSpeed, -2.0f);
    CTrain::SetTrainCruiseSpeed(a.train, 42.9f);
    CHECK(a.train->AutoPilot.CruiseSpeed == 42);
    CHECK(!a.train->FindSideStationIsOn());

    // Door ratio component mapping (8->3, 9->5, 10->2, 11->4).
    for (int i = 0; i < 6; ++i) {
        a.train->Door[i].m_fOpenAngle = 1.0f;
        a.train->Door[i].m_fClosedAngle = 0.0f;
        a.train->Door[i].m_fAngle = 0.1f * (i + 1);
    }
    // CDoor::GetAngleOpenRatio is an external stub returning 0;
    // only the unknown-component path is observable here.
    CHECK_NEAR(a.train->GetDooorAngleOpenRatio(7u), 0.0f);
    CHECK(a.train->IsRoomForPedToLeaveCar(0, nullptr));

    // ReleaseOneMissionTrain clears the whole chain.
    a.train->m_nTrainFlags.bMissionTrain = true;
    b.train->m_nTrainFlags.bMissionTrain = true;
    c.train->m_nTrainFlags.bMissionTrain = true;
    CTrain::ReleaseOneMissionTrain(a.train);
    CHECK(!a.train->m_nTrainFlags.bMissionTrain);
    CHECK(!c.train->m_nTrainFlags.bMissionTrain);

    CTrain::DisableRandomTrains(true);
    CHECK(CTrain::bDisableRandomTrains);
    CTrain::DisableRandomTrains(false);
    CHECK(!CTrain::bDisableRandomTrains);

    // Fake square track on all four tracks; InitTrains with
    // preset nodes recomputes lengths + StationDist (track 0).
    static CTrainNode nodes[4][4];
    for (int t = 0; t < 4; ++t) {
        // (0,0) (100,0) (100,100) (0,100) in world units.
        const int16 xy[4][2] = {{0, 0}, {800, 0}, {800, 800},
                                {0, 800}};
        for (int i = 0; i < 4; ++i) {
            nodes[t][i].CoorX = xy[i][0];
            nodes[t][i].CoorY = xy[i][1];
            nodes[t][i].CoorZ = 0;
        }
        pTrackNodes[t] = nodes[t];
        NumTrackNodes[t] = 4;
    }
    // Preset nodes: ReadAndInterpretTrackFile skips the file
    // and only recomputes lengths (quirk under test).
    float totalLength = 0;
    for (int t = 0; t < 4; ++t)
        CTrain::ReadAndInterpretTrackFile(
            const_cast<char*>("unused"), &pTrackNodes[t],
            &NumTrackNodes[t], &totalLength, t);
    CHECK_NEAR(totalLength, 400.0f);
    CTrain::InitTrains();
    CHECK(nodes[0][0].LengthFromStart == 0);
    CHECK(nodes[0][1].LengthFromStart == 300); // 100 * 3
    CHECK(nodes[0][3].LengthFromStart == 900);

    int32 track = -1;
    int32 closest =
        CTrain::FindClosestTrackNode(CVector(90, 5, 0), &track);
    CHECK(closest == 1);
    CHECK(track == 0);

    CVector out(0, 0, 0);
    CTrain::FindCoorsFromPositionOnTrack(50.0f, 0, &out);
    CHECK_NEAR(out.x, 50.0f);
    CHECK_NEAR(out.y, 0.0f);
    CTrain::FindCoorsFromPositionOnTrack(150.0f, 0, &out);
    CHECK_NEAR(out.x, 100.0f);
    CHECK_NEAR(out.y, 50.0f);

    // Station helpers: StationDist from aStationCoors snapped
    // to the fake track; just check wrap behaviour is sane.
    float dist = -1;
    int32 station = -1;
    CTrain::FindNextStationPositionInDirection(true, 0.0f, &dist,
                                               &station);
    CHECK(station >= 0 && station < 6);
    CHECK_NEAR(dist, StationDist[station]);

    // FindMaximumSpeedToStopAtStations: non-zero track bails.
    float speed = 0;
    a.train->TrainType = 1;
    CHECK(!a.train->FindMaximumSpeedToStopAtStations(&speed));
    CHECK_NEAR(speed, 50.0f);
    // (Track-0 path needs TotalLengthOfTrack[0], set only by
    // InitTrains' file load; not exercised with preset nodes.)

    // Cached node lighting returns without a vertical line.
    CTrainNode node;
    node.lighting = 0xAB;
    node.bLightingHasBeenCalculated = true;
    CHECK(node.GetLightingFromCollision() == 0xAB);

    // TrainHitStuff flags listed entities (bTrainForceCol).
    alignas(16) static uint8 entityStorage[0x100];
    std::memset(entityStorage, 0, sizeof(entityStorage));
    struct Node {
        void* item;
        Node* next;
    };
    Node listNode{entityStorage, nullptr};
    CPtrList list;
    list.m_pHead = &listNode;
    TrainHitStuff(list, nullptr);
    CHECK((*reinterpret_cast<uint32*>(entityStorage + 0x64) &
           0x800) != 0);
    // The excluded entity is skipped.
    std::memset(entityStorage, 0, sizeof(entityStorage));
    TrainHitStuff(list,
                  reinterpret_cast<CEntity*>(entityStorage));
    CHECK((*reinterpret_cast<uint32*>(entityStorage + 0x64) &
           0x800) == 0);

    if (failures == 0)
        std::printf("test_train: all checks passed\n");
    return failures ? 1 : 0;
}

// Weak inert stubs for Train.cpp externals (generated from
// nm -u; libc/std/new/delete are NOT stubbed).
WEAK alignas(16) char stub_0[8192] asm("MI_OBJECTFORMAGNOCRANE1");
WEAK alignas(16) char stub_1[8192] asm("MI_OBJECTFORMAGNOCRANE2");
WEAK alignas(16) char stub_2[8192] asm("MI_OBJECTFORMAGNOCRANE3");
WEAK alignas(16) char stub_3[8192] asm("TheCamera");
WEAK long stub_4() asm("_Z12CrossProductRK7CVectorS1_");
WEAK long stub_4() { return 0; }
WEAK long stub_5() asm("_Z13FindPlayerPedi");
WEAK long stub_5() { return 0; }
WEAK long stub_6() asm("_Z15FindPlayerCoorsi");
WEAK long stub_6() { return 0; }
WEAK long stub_7() asm("_Z17FindPlayerVehicleib");
WEAK long stub_7() { return 0; }
WEAK long stub_8() asm("_Z19GetEventGlobalGroupv");
WEAK long stub_8() { return 0; }
WEAK long stub_9() asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
WEAK long stub_9() { return 0; }
WEAK long stub_10() asm("_Z6InvertRK7CMatrixRS_");
WEAK long stub_10() { return 0; }
WEAK long stub_11() asm("_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector");
WEAK long stub_11() { return 0; }
WEAK long stub_12() asm("_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_");
WEAK long stub_12() { return 0; }
WEAK long stub_13() asm("_ZN10CGameLogic8PassTimeEj");
WEAK long stub_13() { return 0; }
WEAK alignas(16) char stub_14[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long stub_15() asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
WEAK long stub_15() { return 0; }
WEAK long stub_16() asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK long stub_16() { return 0; }
WEAK long stub_17() asm("_ZN10CStreaming12RequestModelEii");
WEAK long stub_17() { return 0; }
WEAK alignas(16) char stub_18[8192] asm("_ZN10CStreaming16ms_aInfoForModelE");
WEAK long stub_19() asm("_ZN10CStreaming19SetModelIsDeletableEi");
WEAK long stub_19() { return 0; }
WEAK long stub_20() asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
WEAK long stub_20() { return 0; }
WEAK long stub_21() asm("_ZN10CStreaming22SetModelTxdIsDeletableEi");
WEAK long stub_21() { return 0; }
WEAK long stub_22() asm("_ZN10CStreaming9LoadSceneERK7CVector");
WEAK long stub_22() { return 0; }
WEAK long stub_23() asm("_ZN11CEventGroup3AddER6CEventb");
WEAK long stub_23() { return 0; }
WEAK long stub_24() asm("_ZN11CPopulation11AddPedInCarEP8CVehiclebiibb");
WEAK long stub_24() { return 0; }
WEAK long stub_25() asm("_ZN11CPopulation9RemovePedEP4CPed");
WEAK long stub_25() { return 0; }
WEAK long stub_26() asm("_ZN12CTaskComplexC2Ev");
WEAK long stub_26() { return 0; }
WEAK long stub_27() asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
WEAK long stub_27() { return 0; }
WEAK long stub_28() asm("_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi");
WEAK long stub_28() { return 0; }
WEAK long stub_29() asm("_ZN15CClumpModelInfo14FillFrameArrayEP7RpClumpPP7RwFrame");
WEAK long stub_29() { return 0; }
WEAK long stub_30() asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
WEAK long stub_30() { return 0; }
WEAK long stub_31() asm("_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv");
WEAK long stub_31() { return 0; }
WEAK long stub_32() asm("_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv");
WEAK long stub_32() { return 0; }
WEAK long stub_33() asm("_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i");
WEAK long stub_33() { return 0; }
WEAK long stub_34() asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
WEAK long stub_34() { return 0; }
WEAK long stub_35() asm("_ZN20CTaskComplexSequenceC1Ev");
WEAK long stub_35() { return 0; }
WEAK long stub_36() asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
WEAK long stub_36() { return 0; }
WEAK long stub_37() asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
WEAK long stub_37() { return 0; }
WEAK long stub_38() asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
WEAK long stub_38() { return 0; }
WEAK long stub_39() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK long stub_39() { return 0; }
WEAK long stub_40() asm("_ZN22CEventEditableResponseC2Ev");
WEAK long stub_40() { return 0; }
WEAK long stub_41() asm("_ZN22CEventEditableResponseD2Ev");
WEAK long stub_41() { return 0; }
WEAK alignas(16) char stub_42[8192] asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
WEAK long stub_43() asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
WEAK long stub_43() { return 0; }
WEAK long stub_44() asm("_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib");
WEAK long stub_44() { return 0; }
WEAK long stub_45() asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
WEAK long stub_45() { return 0; }
WEAK long stub_46() asm("_ZN4CPad10StartShakeEshj");
WEAK long stub_46() { return 0; }
WEAK long stub_47() asm("_ZN4CPad13GetAccelerateEv");
WEAK long stub_47() { return 0; }
WEAK long stub_48() asm("_ZN4CPad6GetPadEi");
WEAK long stub_48() { return 0; }
WEAK long stub_49() asm("_ZN4CPad8GetBrakeEv");
WEAK long stub_49() { return 0; }
WEAK long stub_50() asm("_ZN5CDoor4OpenEf");
WEAK long stub_50() { return 0; }
WEAK long stub_51() asm("_ZN5CTasknwEm");
WEAK long stub_51() { return 0; }
WEAK alignas(16) char stub_52[8192] asm("_ZN6CPools11ms_pPedPoolE");
WEAK alignas(16) char stub_53[8192] asm("_ZN6CPools15ms_pVehiclePoolE");
WEAK long stub_54() asm("_ZN6CStats12GetStatValueEt");
WEAK long stub_54() { return 0; }
WEAK alignas(16) char stub_55[8192] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_56[8192] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_57[8192] asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
WEAK long stub_58() asm("_ZN6CWorld14ClearScanCodesEv");
WEAK long stub_58() { return 0; }
WEAK alignas(16) char stub_59[8192] asm("_ZN6CWorld17ms_aRepeatSectorsE");
WEAK long stub_60() asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
WEAK long stub_60() { return 0; }
WEAK alignas(16) char stub_61[8192] asm("_ZN6CWorld19ms_nCurrentScanCodeE");
WEAK long stub_62() asm("_ZN6CWorld3AddEP7CEntity");
WEAK long stub_62() { return 0; }
WEAK long stub_63() asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK long stub_63() { return 0; }
WEAK long stub_64() asm("_ZN7CCamera8CamShakeEffff");
WEAK long stub_64() { return 0; }
WEAK long stub_65() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long stub_65() { return 0; }
WEAK long stub_66() asm("_ZN7CEntity13UpdateRwFrameEv");
WEAK long stub_66() { return 0; }
WEAK long stub_67() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long stub_67() { return 0; }
WEAK long stub_68() asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long stub_68() { return 0; }
WEAK long stub_69() asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK long stub_69() { return 0; }
WEAK long stub_70() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long stub_70() { return 0; }
WEAK long stub_71() asm("_ZN7CEntity3AddERK5CRect");
WEAK long stub_71() { return 0; }
WEAK long stub_72() asm("_ZN7CMatrix12SetTranslateEfff");
WEAK long stub_72() { return 0; }
WEAK long stub_73() asm("_ZN7CMatrix9SetRotateEfff");
WEAK long stub_73() { return 0; }
WEAK long stub_74() asm("_ZN7CMatrixC1EP11RwMatrixTagb");
WEAK long stub_74() { return 0; }
WEAK long stub_75() asm("_ZN7CMatrixD1Ev");
WEAK long stub_75() { return 0; }
WEAK long stub_76() asm("_ZN7CVector9NormaliseEv");
WEAK long stub_76() { return 0; }
WEAK long stub_77() asm("_ZN8CCarCtrl16ScanForPedDangerEP8CVehicle");
WEAK long stub_77() { return 0; }
WEAK long stub_78() asm("_ZN8CCarCtrl22MapCouldMoveInThisAreaEff");
WEAK long stub_78() { return 0; }
WEAK long stub_79() asm("_ZN8CFileMgr8LoadFileEPKcPhiS1_");
WEAK long stub_79() { return 0; }
WEAK long stub_80() asm("_ZN8CVehicle10SetTowLinkEPS_b");
WEAK long stub_80() { return 0; }
WEAK long stub_81() asm("_ZN8CVehicle11PlayCarHornEv");
WEAK long stub_81() { return 0; }
WEAK long stub_82() asm("_ZN8CVehicle12BreakTowLinkEv");
WEAK long stub_82() { return 0; }
WEAK long stub_83() asm("_ZN8CVehicle12GetTowBarPosER7CVectorbPS_");
WEAK long stub_83() { return 0; }
WEAK long stub_84() asm("_ZN8CVehicle13SetModelIndexEj");
WEAK long stub_84() { return 0; }
WEAK long stub_85() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long stub_85() { return 0; }
WEAK long stub_86() asm("_ZN8CVehicle13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long stub_86() { return 0; }
WEAK long stub_87() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long stub_87() { return 0; }
WEAK long stub_88() asm("_ZN8CVehicle14FindWheelWidthEb");
WEAK long stub_88() { return 0; }
WEAK long stub_89() asm("_ZN8CVehicle14GetTowHitchPosER7CVectorbPS_");
WEAK long stub_89() { return 0; }
WEAK long stub_90() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long stub_90() { return 0; }
WEAK long stub_91() asm("_ZN8CVehicle15DoVehicleLightsER7CMatrixj");
WEAK long stub_91() { return 0; }
WEAK long stub_92() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long stub_92() { return 0; }
WEAK long stub_93() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long stub_93() { return 0; }
WEAK long stub_94() asm("_ZN8CVehicle18SetUpWheelColModelEP9CColModel");
WEAK long stub_94() { return 0; }
WEAK long stub_95() asm("_ZN8CVehicle19GetNumContactWheelsEv");
WEAK long stub_95() { return 0; }
WEAK long stub_96() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long stub_96() { return 0; }
WEAK long stub_97() asm("_ZN8CVehicle19RemoveRefsToVehicleEP7CEntity");
WEAK long stub_97() { return 0; }
WEAK long stub_98() asm("_ZN8CVehicle20ProcessControlInputsEh");
WEAK long stub_98() { return 0; }
WEAK long stub_99() asm("_ZN8CVehicle20SetupDamageAfterLoadEv");
WEAK long stub_99() { return 0; }
WEAK long stub_100() asm("_ZN8CVehicle20SetupSuspensionLinesEv");
WEAK long stub_100() { return 0; }
WEAK long stub_101() asm("_ZN8CVehicle23AddMovingCollisionSpeedER7CVector");
WEAK long stub_101() { return 0; }
WEAK long stub_102() asm("_ZN8CVehicle25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long stub_102() { return 0; }
WEAK long stub_103() asm("_ZN8CVehicle25GetComponentWorldPositionEiR7CVector");
WEAK long stub_103() { return 0; }
WEAK long stub_104() asm("_ZN8CVehicle26DoBurstAndSoftGroundRatiosEv");
WEAK long stub_104() { return 0; }
WEAK long stub_105() asm("_ZN8CVehicle28ProcessControlCollisionCheckEb");
WEAK long stub_105() { return 0; }
WEAK long stub_106() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long stub_106() { return 0; }
WEAK long stub_107() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long stub_107() { return 0; }
WEAK long stub_108() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long stub_108() { return 0; }
WEAK long stub_109() asm("_ZN8CVehicle3FixEv");
WEAK long stub_109() { return 0; }
WEAK long stub_110() asm("_ZN8CVehicle4LoadEv");
WEAK long stub_110() { return 0; }
WEAK long stub_111() asm("_ZN8CVehicle4SaveEv");
WEAK long stub_111() { return 0; }
WEAK long stub_112() asm("_ZN8CVehicle6RenderEv");
WEAK long stub_112() { return 0; }
WEAK long stub_113() asm("_ZN8CVehicle9BlowUpCarEP7CEntityh");
WEAK long stub_113() { return 0; }
WEAK long stub_114() asm("_ZN8CVehicle9BurstTyreEhb");
WEAK long stub_114() { return 0; }
WEAK long stub_115() asm("_ZN8CVehicle9PreRenderEv");
WEAK long stub_115() { return 0; }
WEAK long stub_116() asm("_ZN8CVehicleC2Eh");
WEAK long stub_116() { return 0; }
WEAK long stub_117() asm("_ZN8CVehicleD2Ev");
WEAK long stub_117() { return 0; }
WEAK long stub_118() asm("_ZN8CVehicledlEPv");
WEAK long stub_118() { return 0; }
WEAK long stub_119() asm("_ZN8CVehiclenwEm");
WEAK long stub_119() { return 0; }
WEAK alignas(16) char stub_120[8192] asm("_ZN8CWeather13WeatherRegionE");
WEAK long stub_121() asm("_ZN9CPhysical11SkipPhysicsEv");
WEAK long stub_121() { return 0; }
WEAK long stub_122() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long stub_122() { return 0; }
WEAK long stub_123() asm("_ZN9CPhysical12RemoveAndAddEv");
WEAK long stub_123() { return 0; }
WEAK long stub_124() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long stub_124() { return 0; }
WEAK long stub_125() asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
WEAK long stub_125() { return 0; }
WEAK long stub_126() asm("_ZN9CPhysical14ApplyMoveSpeedEv");
WEAK long stub_126() { return 0; }
WEAK long stub_127() asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
WEAK long stub_127() { return 0; }
WEAK long stub_128() asm("_ZN9CPhysical14ProcessControlEv");
WEAK long stub_128() { return 0; }
WEAK long stub_129() asm("_ZN9CPhysical15AddToMovingListEv");
WEAK long stub_129() { return 0; }
WEAK long stub_130() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long stub_130() { return 0; }
WEAK long stub_131() asm("_ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long stub_131() { return 0; }
WEAK long stub_132() asm("_ZN9CPhysical3AddEv");
WEAK long stub_132() { return 0; }
WEAK long stub_133() asm("_ZN9CPhysical6RemoveEv");
WEAK long stub_133() { return 0; }
WEAK long stub_134() asm("_ZN9CTheZones20GetLevelFromPositionEPK7CVector");
WEAK long stub_134() { return 0; }
WEAK long stub_135() asm("_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_");
WEAK long stub_135() { return 0; }
WEAK long stub_136() asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
WEAK long stub_136() { return 0; }
WEAK long stub_137() asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
WEAK long stub_137() { return 0; }
WEAK long stub_138() asm("_ZNK4CPed8IsPlayerEv");
WEAK long stub_138() { return 0; }
WEAK long stub_139() asm("_ZNK5CDoor17GetAngleOpenRatioEv");
WEAK long stub_139() { return 0; }
WEAK long stub_140() asm("_ZNK5CDoor8IsClosedEv");
WEAK long stub_140() { return 0; }
WEAK long stub_141() asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
WEAK long stub_141() { return 0; }
WEAK long stub_142() asm("_ZNK7CMatrix8UpdateRWEv");
WEAK long stub_142() { return 0; }
WEAK long stub_143() asm("_ZNK8CVehicle11IsDoorReadyE6eDoors");
WEAK long stub_143() { return 0; }
WEAK long stub_144() asm("_ZNK8CVehicle11IsDoorReadyEj");
WEAK long stub_144() { return 0; }
WEAK long stub_145() asm("_ZNK8CVehicle12IsDoorClosedE6eDoors");
WEAK long stub_145() { return 0; }
WEAK long stub_146() asm("_ZNK8CVehicle12IsDoorClosedEj");
WEAK long stub_146() { return 0; }
WEAK long stub_147() asm("_ZNK8CVehicle12IsOpenTopCarEv");
WEAK long stub_147() { return 0; }
WEAK long stub_148() asm("_ZNK8CVehicle13IsDoorMissingE6eDoors");
WEAK long stub_148() { return 0; }
WEAK long stub_149() asm("_ZNK8CVehicle13IsDoorMissingEj");
WEAK long stub_149() { return 0; }
WEAK long stub_150() asm("_ZNK8CVehicle15IsDoorFullyOpenE6eDoors");
WEAK long stub_150() { return 0; }
WEAK long stub_151() asm("_ZNK8CVehicle15IsDoorFullyOpenEj");
WEAK long stub_151() { return 0; }
WEAK long stub_152() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long stub_152() { return 0; }
WEAK long stub_153() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long stub_153() { return 0; }
WEAK long stub_154() asm("_ZNK8CVehicle18GetHeightAboveRoadEv");
WEAK long stub_154() { return 0; }
WEAK long stub_155() asm("_ZNK8CVehicle18IsComponentPresentEi");
WEAK long stub_155() { return 0; }
WEAK long stub_156() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long stub_156() { return 0; }
WEAK alignas(16) char stub_157[8192] asm("_ZTI8CVehicle");
WEAK alignas(16) char stub_158[8192] asm("_ZTV16CEventSoundQuiet");
WEAK alignas(16) char stub_159[8192] asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE");
WEAK alignas(16) char stub_160[8192] asm("_ZTV32CEntitySeekPosCalculatorXYOffset");
WEAK long stub_161() asm("_ZmlRK7CMatrixRK7CVector");
WEAK long stub_161() { return 0; }
WEAK long stub_162() asm("__cxa_throw_bad_array_new_length");
WEAK long stub_162() { return 0; }
WEAK long stub_163() asm("__gxx_personality_v0");
WEAK long stub_163() { return 0; }
WEAK long stub_164() asm("__isoc23_sscanf");
WEAK long stub_164() { return 0; }
WEAK long stub_165() asm("__stack_chk_fail");
WEAK long stub_165() { return 0; }
WEAK alignas(16) char stub_166[8192] asm("gString");
WEAK alignas(16) char stub_167[8192] asm("gbModelViewer");
WEAK alignas(16) char stub_168[8192] asm("mod_Buoyancy");
WEAK alignas(16) char stub_169[8192] asm("mod_HandlingManager");
