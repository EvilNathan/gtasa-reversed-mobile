// Host tests for CCamera (Camera.cpp). Pure-logic and quirk
// checks only; no device. Externals whose owning classes are not
// reversed yet get weak stubs below (real definitions from gtarev
// win when linked together). Stub storage is padded; layout of
// those globals is BELUM TERBUKTI here.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "../source/game/Core/Camera.h"

#define WEAK __attribute__((weak))

struct Vec3 { float x, y, z; };

// Functional stubs for helpers the tested paths actually call.
WEAK Vec3 stub_CrossProduct(const Vec3&, const Vec3&)
    asm("_Z12CrossProductRK7CVectorS1_");
WEAK Vec3 stub_CrossProduct(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x};
}
WEAK float stub_GetATanOfXY(float, float)
    asm("_ZN8CGeneral11GetATanOfXYEff");
WEAK float stub_GetATanOfXY(float x, float y) {
    return std::atan2(x, y);
}
WEAK void stub_Normalise(void*) asm("_ZN7CVector9NormaliseEv");
WEAK void stub_Normalise(void* p) {
    Vec3& v = *static_cast<Vec3*>(p);
    float mag = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (mag > 0.0f) { v.x /= mag; v.y /= mag; v.z /= mag; }
    else { v.x = 1.0f; }
}

WEAK alignas(16) char stub_data_1[8192] asm("AEAudioHardware");
WEAK alignas(16) char stub_data_2[8192] asm("AudioEngine");
WEAK alignas(16) char stub_data_3[8192] asm("AvoidTheWallsFraction");
WEAK alignas(16) char stub_data_4[8192] asm("AvoidTheWallsFractionSpeed");
WEAK alignas(16) char stub_data_5[8192] asm("CINCAM");
WEAK alignas(16) char stub_data_6[8192] asm("DrunkRotation");
WEAK alignas(16) char stub_data_7[8192] asm("RsGlobal");
WEAK alignas(16) char stub_data_8[8192] asm("Scene");
WEAK alignas(16) char stub_data_9[8192] asm("SequenceOfBoatCams");
WEAK alignas(16) char stub_data_10[8192] asm("SequenceOfCarCams");
WEAK alignas(16) char stub_data_11[8192] asm("SequenceOfHeliCams");
WEAK alignas(16) char stub_data_12[8192] asm("SequenceOfPlaneCams");
WEAK alignas(16) char stub_data_13[8192] asm("SequenceOfTrainCams");
WEAK alignas(16) char stub_data_14[8192] asm("StoreMatrixForMirror");
WEAK alignas(16) char stub_data_15[8192] asm("TheText");
WEAK alignas(16) char stub_data_16[8192] asm("ZOOM_ONE_DISTANCE");
WEAK alignas(16) char stub_data_17[8192] asm("ZOOM_THREE_DISTANCE");
WEAK alignas(16) char stub_data_18[8192] asm("ZOOM_TWO_DISTANCE");
WEAK long stub_fn_19(...) asm("_Z13FindPlayerPedi");
WEAK long stub_fn_19(...) { return 0; }
WEAK long stub_fn_20(...) asm("_Z14OS_MutexObtainPv");
WEAK long stub_fn_20(...) { return 0; }
WEAK long stub_fn_21(...) asm("_Z14RwMatrixUpdateP11RwMatrixTag");
WEAK long stub_fn_21(...) { return 0; }
WEAK long stub_fn_22(...) asm("_Z15FindPlayerCoorsi");
WEAK long stub_fn_22(...) { return 0; }
WEAK long stub_fn_23(...) asm("_Z15FindPlayerSpeedi");
WEAK long stub_fn_23(...) { return 0; }
WEAK long stub_fn_24(...) asm("_Z15OS_MutexReleasePv");
WEAK long stub_fn_24(...) { return 0; }
WEAK long stub_fn_25(...) asm("_Z16FindPlayerEntityi");
WEAK long stub_fn_25(...) { return 0; }
WEAK long stub_fn_26(...) asm("_Z16RwRenderStateSet13RwRenderStatePv");
WEAK long stub_fn_26(...) { return 0; }
WEAK long stub_fn_27(...) asm("_Z16TransformVectorsP5RwV3diRK7CMatrixPKS_");
WEAK long stub_fn_27(...) { return 0; }
WEAK long stub_fn_28(...) asm("_Z17FindPlayerVehicleib");
WEAK long stub_fn_28(...) { return 0; }
WEAK long stub_fn_29(...) asm("_Z20RwFrameUpdateObjectsP7RwFrame");
WEAK long stub_fn_29(...) { return 0; }
WEAK long stub_fn_30(...) asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
WEAK long stub_fn_30(...) { return 0; }
WEAK long stub_fn_31(...) asm("_Z21RwFrameOrthoNormalizeP7RwFrame");
WEAK long stub_fn_31(...) { return 0; }
WEAK long stub_fn_32(...) asm("_Z23RwCameraSetFarClipPlaneP8RwCameraf");
WEAK long stub_fn_32(...) { return 0; }
WEAK long stub_fn_33(...) asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
WEAK long stub_fn_33(...) { return 0; }
WEAK long stub_fn_34(...) asm("_Z25ResetMadeInvisibleObjectsv");
WEAK long stub_fn_34(...) { return 0; }
WEAK long stub_fn_35(...) asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
WEAK long stub_fn_35(...) { return 0; }
WEAK alignas(16) char stub_data_36[8192] asm("_ZN10CCollision19bCamCollideWithPedsE");
WEAK alignas(16) char stub_data_37[8192] asm("_ZN10CCollision22bCamCollideWithObjectsE");
WEAK alignas(16) char stub_data_38[8192] asm("_ZN10CCollision23bCamCollideWithVehiclesE");
WEAK alignas(16) char stub_data_39[8192] asm("_ZN10CCollision29relVelCamCollisionVehiclesSqrE");
WEAK long stub_fn_40(...) asm("_ZN10CCollision30CameraConeCastVsWorldCollisionEP10CColSphereS1_Pff");
WEAK long stub_fn_40(...) { return 0; }
WEAK long stub_fn_41(...) asm("_ZN10CCollision9CheckPedsEP7CVectorS1_Pf");
WEAK long stub_fn_41(...) { return 0; }
WEAK long stub_fn_42(...) asm("_ZN10CCullZones18CamStairsForPlayerEv");
WEAK long stub_fn_42(...) { return 0; }
WEAK long stub_fn_43(...) asm("_ZN10CCullZones19CamCloseInForPlayerEv");
WEAK long stub_fn_43(...) { return 0; }
WEAK long stub_fn_44(...) asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
WEAK long stub_fn_44(...) { return 0; }
WEAK alignas(16) char stub_data_45[8192] asm("_ZN10CGameLogic18n2PlayerPedInFocusE");
WEAK alignas(16) char stub_data_46[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long stub_fn_47(...) asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK long stub_fn_47(...) { return 0; }
WEAK long stub_fn_48(...) asm("_ZN10CPlaceable9SetMatrixERK7CMatrix");
WEAK long stub_fn_48(...) { return 0; }
WEAK long stub_fn_49(...) asm("_ZN10CPlaceableC2Ev");
WEAK long stub_fn_49(...) { return 0; }
WEAK long stub_fn_50(...) asm("_ZN10CPlaceableD2Ev");
WEAK long stub_fn_50(...) { return 0; }
WEAK long stub_fn_51(...) asm("_ZN11CFileLoader8LoadLineEy");
WEAK long stub_fn_51(...) { return 0; }
WEAK long stub_fn_52(...) asm("_ZN11CHandShaker7ProcessEf");
WEAK long stub_fn_52(...) { return 0; }
WEAK long stub_fn_53(...) asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
WEAK long stub_fn_53(...) { return 0; }
WEAK long stub_fn_54(...) asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
WEAK long stub_fn_54(...) { return 0; }
WEAK long stub_fn_55(...) asm("_ZN11RenderQueue5FlushEv");
WEAK long stub_fn_55(...) { return 0; }
WEAK long stub_fn_56(...) asm("_ZN11RenderQueue7ProcessEv");
WEAK long stub_fn_56(...) { return 0; }
WEAK long stub_fn_57(...) asm("_ZN12CAudioEngine19IsLoadingTuneActiveEv");
WEAK long stub_fn_57(...) { return 0; }
WEAK long stub_fn_58(...) asm("_ZN12CAudioEngine26SetMusicFaderScalingFactorEf");
WEAK long stub_fn_58(...) { return 0; }
WEAK alignas(16) char stub_data_59[8192] asm("_ZN12CCutsceneMgr10ms_runningE");
WEAK alignas(16) char stub_data_60[8192] asm("_ZN12CCutsceneMgr19ms_useLodMultiplierE");
WEAK alignas(16) char stub_data_61[8192] asm("_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump");
WEAK long stub_fn_62(...) asm("_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di");
WEAK long stub_fn_62(...) { return 0; }
WEAK long stub_fn_63(...) asm("_ZN4CCam19KeepTrackOfTheSpeedERK7CVectorS2_S2_RKfS4_S4_");
WEAK long stub_fn_63(...) { return 0; }
WEAK long stub_fn_64(...) asm("_ZN4CCam19Process_DW_BirdyCamEb");
WEAK long stub_fn_64(...) { return 0; }
WEAK long stub_fn_65(...) asm("_ZN4CCam20Process_DW_CamManCamEb");
WEAK long stub_fn_65(...) { return 0; }
WEAK long stub_fn_66(...) asm("_ZN4CCam20Process_DW_PlaneCam1Eb");
WEAK long stub_fn_66(...) { return 0; }
WEAK long stub_fn_67(...) asm("_ZN4CCam20Process_DW_PlaneCam2Eb");
WEAK long stub_fn_67(...) { return 0; }
WEAK long stub_fn_68(...) asm("_ZN4CCam20Process_DW_PlaneCam3Eb");
WEAK long stub_fn_68(...) { return 0; }
WEAK long stub_fn_69(...) asm("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector");
WEAK long stub_fn_69(...) { return 0; }
WEAK long stub_fn_70(...) asm("_ZN4CCam23Process_DW_HeliChaseCamEb");
WEAK long stub_fn_70(...) { return 0; }
WEAK long stub_fn_71(...) asm("_ZN4CCam26Process_DW_PlaneSpotterCamEb");
WEAK long stub_fn_71(...) { return 0; }
WEAK long stub_fn_72(...) asm("_ZN4CCam4InitEv");
WEAK long stub_fn_72(...) { return 0; }
WEAK long stub_fn_73(...) asm("_ZN4CCam7ProcessEv");
WEAK long stub_fn_73(...) { return 0; }
WEAK long stub_fn_74(...) asm("_ZN4CHID10ImplementsE10HIDMapping");
WEAK long stub_fn_74(...) { return 0; }
WEAK long stub_fn_75(...) asm("_ZN4CHID10IsReleasedE10HIDMapping");
WEAK long stub_fn_75(...) { return 0; }
WEAK long stub_fn_76(...) asm("_ZN4CHID12GetInputTypeEv");
WEAK long stub_fn_76(...) { return 0; }
WEAK long stub_fn_77(...) asm("_ZN4CHID16GetMappingWeightE10HIDMapping");
WEAK long stub_fn_77(...) { return 0; }
WEAK alignas(16) char stub_data_78[8192] asm("_ZN4CHID20currentInstanceIndexE");
WEAK long stub_fn_79(...) asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
WEAK long stub_fn_79(...) { return 0; }
WEAK long stub_fn_80(...) asm("_ZN4CPad12CinemaCameraEv");
WEAK long stub_fn_80(...) { return 0; }
WEAK long stub_fn_81(...) asm("_ZN4CPad17IsFlyingRCVehicleEv");
WEAK long stub_fn_81(...) { return 0; }
WEAK long stub_fn_82(...) asm("_ZN4CPad6GetPadEi");
WEAK long stub_fn_82(...) { return 0; }
WEAK long stub_fn_83(...) asm("_ZN4CPed11SetPedStateE9ePedState");
WEAK long stub_fn_83(...) { return 0; }
WEAK alignas(16) char stub_data_84[8192] asm("_ZN5CDraw12ms_fFarClipZE");
WEAK alignas(16) char stub_data_85[8192] asm("_ZN5CDraw13ms_fNearClipZE");
WEAK alignas(16) char stub_data_86[8192] asm("_ZN5CDraw15ms_fAspectRatioE");
WEAK long stub_fn_87(...) asm("_ZN5CDraw6SetFOVEfb");
WEAK long stub_fn_87(...) { return 0; }
WEAK alignas(16) char stub_data_88[8192] asm("_ZN5CDraw7FadeRedE");
WEAK alignas(16) char stub_data_89[8192] asm("_ZN5CDraw7ms_fFOVE");
WEAK alignas(16) char stub_data_90[8192] asm("_ZN5CDraw8FadeBlueE");
WEAK alignas(16) char stub_data_91[8192] asm("_ZN5CDraw9FadeGreenE");
WEAK alignas(16) char stub_data_92[8192] asm("_ZN5CDraw9FadeValueE");
WEAK long stub_fn_93(...) asm("_ZN5CRGBAC1Ehhhh");
WEAK long stub_fn_93(...) { return 0; }
WEAK long stub_fn_94(...) asm("_ZN5CText3GetEPKc");
WEAK long stub_fn_94(...) { return 0; }
WEAK long stub_fn_95(...) asm("_ZN6CMBlur14MotionBlurOpenEP8RwCamera");
WEAK long stub_fn_95(...) { return 0; }
WEAK long stub_fn_96(...) asm("_ZN6CMBlur16MotionBlurRenderEP8RwCamerajjjjij");
WEAK long stub_fn_96(...) { return 0; }
WEAK alignas(16) char stub_data_97[8192] asm("_ZN6CMBlur9DrunknessE");
WEAK alignas(16) char stub_data_98[8192] asm("_ZN6CPools15ms_pVehiclePoolE");
WEAK alignas(16) char stub_data_99[8192] asm("_ZN6CTimer11m_CodePauseE");
WEAK alignas(16) char stub_data_100[8192] asm("_ZN6CTimer11m_UserPauseE");
WEAK alignas(16) char stub_data_101[8192] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_data_102[8192] asm("_ZN6CTimer14m_FrameCounterE");
WEAK alignas(16) char stub_data_103[8192] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_data_104[8192] asm("_ZN6CWorld13PlayerInFocusE");
WEAK alignas(16) char stub_data_105[8192] asm("_ZN6CWorld13pIgnoreEntityE");
WEAK long stub_fn_106(...) asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
WEAK long stub_fn_106(...) { return 0; }
WEAK long stub_fn_107(...) asm("_ZN6CWorld19FindRoofZFor3DCoordEfffPb");
WEAK long stub_fn_107(...) { return 0; }
WEAK long stub_fn_108(...) asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
WEAK long stub_fn_108(...) { return 0; }
WEAK long stub_fn_109(...) asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
WEAK long stub_fn_109(...) { return 0; }
WEAK long stub_fn_110(...) asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
WEAK long stub_fn_110(...) { return 0; }
WEAK long stub_fn_111(...) asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
WEAK long stub_fn_111(...) { return 0; }
WEAK alignas(16) char stub_data_112[8192] asm("_ZN6CWorld7PlayersE");
WEAK long stub_fn_113(...) asm("_ZN7CEntity11GetColModelEv");
WEAK long stub_fn_113(...) { return 0; }
WEAK long stub_fn_114(...) asm("_ZN7CEntity13GetIsOnScreenEv");
WEAK long stub_fn_114(...) { return 0; }
WEAK long stub_fn_115(...) asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long stub_fn_115(...) { return 0; }
WEAK long stub_fn_116(...) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK long stub_fn_116(...) { return 0; }
WEAK long stub_fn_117(...) asm("_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag");
WEAK long stub_fn_117(...) { return 0; }
WEAK long stub_fn_118(...) asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK long stub_fn_118(...) { return 0; }
WEAK long stub_fn_119(...) asm("_ZN7CMatrix8SetScaleEf");
WEAK long stub_fn_119(...) { return 0; }
WEAK long stub_fn_120(...) asm("_ZN7CMatrixD1Ev");
WEAK long stub_fn_120(...) { return 0; }
WEAK long stub_fn_121(...) asm("_ZN7CMatrixaSERKS_");
WEAK long stub_fn_121(...) { return 0; }
WEAK long stub_fn_122(...) asm("_ZN8CGarages21CameraShouldBeOutsideEv");
WEAK long stub_fn_122(...) { return 0; }
WEAK long stub_fn_123(...) asm("_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector");
WEAK long stub_fn_123(...) { return 0; }
WEAK alignas(16) char stub_data_124[8192] asm("_ZN8CWeather10WaterDepthE");
WEAK alignas(16) char stub_data_125[8192] asm("_ZN8CWeather14UnderWaternessE");
WEAK alignas(16) char stub_data_126[8192] asm("_ZN9CRenderer15ms_lodDistScaleE");
WEAK long stub_fn_127(...) asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
WEAK long stub_fn_127(...) { return 0; }
WEAK long stub_fn_128(...) asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
WEAK long stub_fn_128(...) { return 0; }
WEAK long stub_fn_129(...) asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
WEAK long stub_fn_129(...) { return 0; }
WEAK long stub_fn_130(...) asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
WEAK long stub_fn_130(...) { return 0; }
WEAK long stub_fn_131(...) asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
WEAK long stub_fn_131(...) { return 0; }
WEAK long stub_fn_132(...) asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
WEAK long stub_fn_132(...) { return 0; }
WEAK long stub_fn_133(...) asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
WEAK long stub_fn_133(...) { return 0; }
WEAK long stub_fn_134(...) asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK long stub_fn_134(...) { return 0; }
WEAK long stub_fn_135(...) asm("_ZNK4CPed7IsAliveEv");
WEAK long stub_fn_135(...) { return 0; }
WEAK long stub_fn_136(...) asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK long stub_fn_136(...) { return 0; }
WEAK alignas(16) char stub_data_137[8192] asm("_ZTI10CPlaceable");
WEAK alignas(16) char stub_data_138[8192] asm("bAvoidTest1");
WEAK alignas(16) char stub_data_139[8192] asm("bDidWeProcessAnyCinemaCam");
WEAK alignas(16) char stub_data_140[8192] asm("currentPad");
WEAK alignas(16) char stub_data_141[8192] asm("fAvoidProbTimerDamp");
WEAK alignas(16) char stub_data_142[8192] asm("fAvoidTweakFOV");
WEAK alignas(16) char stub_data_143[8192] asm("fCloseNearClipLimit");
WEAK alignas(16) char stub_data_144[8192] asm("fHeliMinHeightAboveWater");
WEAK alignas(16) char stub_data_145[8192] asm("fRangePlayerRadius");
WEAK alignas(16) char stub_data_146[8192] asm("fSeaplaneMinHeightAboveWater");
WEAK alignas(16) char stub_data_147[8192] asm("gCamColVars");
WEAK alignas(16) char stub_data_148[8192] asm("gCinematicModeSwitchDir");
WEAK alignas(16) char stub_data_149[8192] asm("gCurCamColVars");
WEAK alignas(16) char stub_data_150[8192] asm("gCurDistForCam");
WEAK alignas(16) char stub_data_151[8192] asm("gHandShaker");
WEAK alignas(16) char stub_data_152[8192] asm("gLastRadiusUsedInCollisionPreventionOfCamera");
WEAK alignas(16) char stub_data_153[8192] asm("gMobileMenu");
WEAK alignas(16) char stub_data_154[8192] asm("gPedClipDist");
WEAK alignas(16) char stub_data_155[8192] asm("gPlayerPedVisible");
WEAK alignas(16) char stub_data_156[8192] asm("gRadiusScalarForLengthToVehicle");
WEAK alignas(16) char stub_data_157[8192] asm("gaTempSphereColPoints");
WEAK alignas(16) char stub_data_158[8192] asm("gbCineyCamMessageDisplayed");
WEAK alignas(16) char stub_data_159[8192] asm("gpCamColVars");
WEAK alignas(16) char stub_data_160[8192] asm("renderQueue");


WEAK long stub_RwMatrixDestroy(void*) asm("_Z15RwMatrixDestroyP11RwMatrixTag");
WEAK long stub_RwMatrixDestroy(void*) { return 0; }
WEAK long stub_QuatGet(const void*, void*) asm("_ZNK11CQuaternion3GetEP11RwMatrixTag");
WEAK long stub_QuatGet(const void*, void*) { return 0; }

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

int main() {
    // Layout (DWARF, TERAMATI).
    CHECK(sizeof(CCamera) == 0xDB0);
    CHECK(sizeof(CCam) == 0x228);
    CHECK(offsetof(CCamera, Cams) == 0x178);
    CHECK(offsetof(CCamera, pTargetEntity) == 0x938);

    CCamera cam;
    // Ctor quirk: m_pMat points at own camera matrix.
    CHECK(cam.m_pMat == &cam.m_cameraMatrix);
    CHECK(cam.m_CurShakeCam == 1);

    // GetFadingDirection quirk: not fading -> 2.
    cam.m_bFading = false;
    CHECK(cam.GetFadingDirection() == 2);
    cam.m_bFading = true;
    cam.m_iFadingDirection = 1; // FADE_IN
    CHECK(cam.GetFadingDirection() == 1);
    cam.m_iFadingDirection = 0; // FADE_OUT
    CHECK(cam.GetFadingDirection() == 0);

    // Screen fade status thresholds.
    cam.m_fFloatingFade = 0.0f;
    CHECK(cam.GetScreenFadeStatus() == 0);
    cam.m_fFloatingFade = 255.0f;
    CHECK(cam.GetScreenFadeStatus() == 2); // csinc eq (0x4B9D6C)
    cam.m_fFloatingFade = 100.0f;
    CHECK(cam.GetScreenFadeStatus() == 1);

    // ShouldPedControlsBeRelative: always 1 (quirk).
    CHECK(cam.ShouldPedControlsBeRelative() == 1);

    // Widescreen on/off quirk: Off copies current state.
    cam.SetWideScreenOn();
    CHECK(cam.m_WideScreenOn && !cam.m_bWantsToSwitchWidescreenOff);
    cam.SetWideScreenOff();
    CHECK(cam.m_bWantsToSwitchWidescreenOff == cam.m_WideScreenOn);

    // SetFadeColour splash sentinel (2,2,2).
    cam.SetFadeColour(2, 2, 2);
    CHECK(cam.m_FadeTargetIsSplashScreen);
    cam.SetFadeColour(10, 20, 30);
    CHECK(!cam.m_FadeTargetIsSplashScreen);

    // Zoom script table {0.25, 1.5, 2.9}; flag set even out of range.
    cam.SetZoomValueFollowPedScript(0);
    CHECK(Near(cam.m_fPedZoomValueScript, 0.25f));
    CHECK(cam.m_bUseScriptZoomValuePed);
    cam.SetZoomValueFollowPedScript(2);
    CHECK(Near(cam.m_fPedZoomValueScript, 2.9f));

    // Using1stPersonWeaponMode mask {7,8,34,45,46,51,65}.
    for (int mode : {7, 8, 34, 45, 46, 51, 65}) {
        cam.PlayerWeaponMode.Mode = static_cast<int16>(mode);
        CHECK(cam.Using1stPersonWeaponMode());
    }
    for (int mode : {0, 3, 4, 15, 16, 18, 53}) {
        cam.PlayerWeaponMode.Mode = static_cast<int16>(mode);
        CHECK(!cam.Using1stPersonWeaponMode());
    }

    // GetArrPosForVehicleType table {0,1,2,4,3} for types 1..5.
    const int expected[5] = {0, 1, 2, 4, 3};
    for (int type = 1; type <= 5; ++type) {
        int32 pos = -99;
        cam.GetArrPosForVehicleType(type, pos);
        CHECK(pos == expected[type - 1]);
    }

    // SetColVarsVehicle mapping mode->base {9,12,15,18,9,21,24}
    // (+ zoom). Observed via gCurCamColVars storage stub.
    extern unsigned char gCurCamColVarsStub asm("gCurCamColVars");
    const int bases[7] = {9, 12, 15, 18, 9, 21, 24};
    for (int mode = 0; mode < 7; ++mode) {
        gCurCamColVarsStub = 0xFF;
        CCamera::SetColVarsVehicle(mode, 1);
        CHECK(gCurCamColVarsStub ==
              static_cast<unsigned char>(bases[mode] + 1));
    }
    // SetColVarsPed: mode0 -> zoom+3, mode1 -> zoom+6.
    gCurCamColVarsStub = 0xFF;
    CCamera::SetColVarsPed(0, 2);
    CHECK(gCurCamColVarsStub == 5);
    gCurCamColVarsStub = 0xFF;
    CCamera::SetColVarsPed(1, 2);
    CHECK(gCurCamColVarsStub == 8);

    // InitCameraVehicleTweaks: entry0 model 501, rest -1.
    cam.m_bInitedVehicleCamTweaks = false;
    cam.InitCameraVehicleTweaks();
    CHECK(cam.m_VehicleTweaks[0].m_ModelId == 501);
    for (int i = 1; i < 5; ++i) {
        CHECK(cam.m_VehicleTweaks[i].m_ModelId == -1);
    }

    // Shake setters: AddShake ignores args 2..5, degree=1.
    cam.AddShake(500.0f, 9.0f, 1.0f, 2.0f, 3.0f);
    CHECK(Near(cam.m_DegreeHandShake, 1.0f));
    CHECK(cam.m_CurShakeCam == 1);
    cam.AddShakeSimple(500.0f, 3, 0.5f);
    CHECK(Near(cam.m_DegreeHandShake, 0.5f));
    CHECK(cam.m_CurShakeCam == 3);

    // SetToSphereMap stores radius squared (quirk).
    cam.SetToSphereMap(4.0f);
    CHECK(Near(cam.m_sphereMapRadius, 16.0f));

    // FindCamFOV reads active cam.
    cam.ActiveCam = 1;
    cam.Cams[1].FOV = 70.0f;
    CHECK(Near(cam.FindCamFOV(), 70.0f));

    // StoreValuesDuringInterPol copies + beta/alpha.
    CVector src(0.0f, 0.0f, 10.0f), tgt(0.0f, 10.0f, 10.0f);
    CVector up(0.0f, 0.0f, 1.0f);
    float fov = 60.0f;
    cam.StoreValuesDuringInterPol(src, tgt, up, fov);
    CHECK(Near(cam.FOVDuringInter, 60.0f));
    CHECK(Near(cam.SourceDuringInter.z, 10.0f));
    CHECK(Near(cam.TargetDuringInter.y, 10.0f));

    if (failures == 0) {
        std::printf("test_camera: all checks passed\n");
    }
    return failures ? 1 : 0;
}

