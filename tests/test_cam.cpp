// Host tests for CCam (Cam.cpp). Pure-logic and quirk checks
// only; no device. Externals whose owning classes are not
// reversed yet get weak stubs below (real definitions win when
// linked into gtarev). Stub storage is padded; layout of those
// globals is BELUM TERBUKTI here.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Cam.h"

#define WEAK __attribute__((weak))

struct Vec3 { float x, y, z; };

// Functional stubs for helpers the tested paths actually call.
WEAK Vec3 stub_CrossProduct(const Vec3&, const Vec3&)
    asm("_Z12CrossProductRK7CVectorS1_");
WEAK Vec3 stub_CrossProduct(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x};
}
WEAK Vec3 stub_Multiply3x3(const float*, const Vec3&)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
WEAK Vec3 stub_Multiply3x3(const float* m, const Vec3& v) {
    // Columns: right (xx,yx,zx), forward (xy,yy,zy), up (xz,yz,zz).
    return Vec3{m[0] * v.x + m[3] * v.y + m[6] * v.z,
                m[1] * v.x + m[4] * v.y + m[7] * v.z,
                m[2] * v.x + m[5] * v.y + m[8] * v.z};
}
WEAK Vec3 stub_MatrixMul(const float*, const Vec3&)
    asm("_ZmlRK7CMatrixRK7CVector");
WEAK Vec3 stub_MatrixMul(const float* m, const Vec3& v) {
    Vec3 r = stub_Multiply3x3(m, v);
    return Vec3{r.x + m[12], r.y + m[13], r.z + m[14]};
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
    else { v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; }
}

WEAK alignas(16) char stub_data_1[8192] asm("Scene");
WEAK alignas(16) char stub_data_2[8192] asm("TheCamera");
WEAK alignas(16) char stub_data_3[8192] asm("TheText");
WEAK long stub_fn_4(...) asm("_Z10TestMatrixP11RwMatrixTag");
WEAK long stub_fn_4(...) { return 0; }
WEAK long stub_fn_5(...) asm("_Z11bIsLampPosti");
WEAK long stub_fn_5(...) { return 0; }
WEAK long stub_fn_6(...) asm("_Z13FindPlayerPedi");
WEAK long stub_fn_6(...) { return 0; }
WEAK long stub_fn_7(...) asm("_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType");
WEAK long stub_fn_7(...) { return 0; }
WEAK long stub_fn_8(...) asm("_Z17FindPlayerVehicleib");
WEAK long stub_fn_8(...) { return 0; }
WEAK long stub_fn_9(...) asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
WEAK long stub_fn_9(...) { return 0; }
WEAK long stub_fn_10(...) asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
WEAK long stub_fn_10(...) { return 0; }
WEAK long stub_fn_11(...) asm("_Z22ConvertPedNode2BoneTagi");
WEAK long stub_fn_11(...) { return 0; }
WEAK long stub_fn_12(...) asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
WEAK long stub_fn_12(...) { return 0; }
WEAK long stub_fn_13(...) asm("_Z27FindSplinePathPositionFloatPfS_fRj");
WEAK long stub_fn_13(...) { return 0; }
WEAK long stub_fn_14(...) asm("_Z28FindSplinePathPositionVectorP7CVectorPffRj");
WEAK long stub_fn_14(...) { return 0; }
WEAK long stub_fn_15(...) asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
WEAK long stub_fn_15(...) { return 0; }
WEAK long stub_fn_16(...) asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
WEAK long stub_fn_16(...) { return 0; }
WEAK long stub_fn_17(...) asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
WEAK long stub_fn_17(...) { return 0; }
WEAK alignas(16) char stub_data_18[8192] asm("_ZN10CCollision19bCamCollideWithPedsE");
WEAK alignas(16) char stub_data_19[8192] asm("_ZN10CCollision22bCamCollideWithObjectsE");
WEAK alignas(16) char stub_data_20[8192] asm("_ZN10CCollision23bCamCollideWithVehiclesE");
WEAK alignas(16) char stub_data_21[8192] asm("_ZN10CCollision29relVelCamCollisionVehiclesSqrE");
WEAK long stub_fn_22(...) asm("_ZN10CCullZones21Cam1stPersonForPlayerEv");
WEAK long stub_fn_22(...) { return 0; }
WEAK alignas(16) char stub_data_23[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long stub_fn_24(...) asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK long stub_fn_24(...) { return 0; }
WEAK alignas(16) char stub_data_25[8192] asm("_ZN10CTimeCycle16m_CurrentColoursE");
WEAK long stub_fn_26(...) asm("_ZN11CHandShaker7ProcessEf");
WEAK long stub_fn_26(...) { return 0; }
WEAK alignas(16) char stub_data_27[8192] asm("_ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE");
WEAK alignas(16) char stub_data_28[8192] asm("_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE");
WEAK long stub_fn_29(...) asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
WEAK long stub_fn_29(...) { return 0; }
WEAK long stub_fn_30(...) asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
WEAK long stub_fn_30(...) { return 0; }
WEAK long stub_fn_31(...) asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
WEAK long stub_fn_31(...) { return 0; }
WEAK alignas(16) char stub_data_32[8192] asm("_ZN12CPostEffects30m_bSpeedFXUserFlagCurrentFrameE");
WEAK long stub_fn_33(...) asm("_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh");
WEAK long stub_fn_33(...) { return 0; }
WEAK long stub_fn_34(...) asm("_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi");
WEAK long stub_fn_34(...) { return 0; }
WEAK alignas(16) char stub_data_35[8192] asm("_ZN14MobileSettings8settingsE");
WEAK long stub_fn_36(...) asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
WEAK long stub_fn_36(...) { return 0; }
WEAK long stub_fn_37(...) asm("_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector");
WEAK long stub_fn_37(...) { return 0; }
WEAK long stub_fn_38(...) asm("_ZN16cHandlingDataMgr14GetBoatPointerEh");
WEAK long stub_fn_38(...) { return 0; }
WEAK long stub_fn_39(...) asm("_ZN24CControllerConfigManager34GetMouseButtonAssociatedWithActionE18e_ControllerAction");
WEAK long stub_fn_39(...) { return 0; }
WEAK long stub_fn_40(...) asm("_ZN4CHID12GetInputTypeEv");
WEAK long stub_fn_40(...) { return 0; }
WEAK alignas(16) char stub_data_41[8192] asm("_ZN4CHud12m_BigMessageE");
WEAK alignas(16) char stub_data_42[8192] asm("_ZN4CHud19m_Wants_To_Draw_HudE");
WEAK long stub_fn_43(...) asm("_ZN4CPad11GetLookLeftEb");
WEAK long stub_fn_43(...) { return 0; }
WEAK long stub_fn_44(...) asm("_ZN4CPad12GetLookRightEb");
WEAK long stub_fn_44(...) { return 0; }
WEAK long stub_fn_45(...) asm("_ZN4CPad12SniperZoomInEv");
WEAK long stub_fn_45(...) { return 0; }
WEAK long stub_fn_46(...) asm("_ZN4CPad13SniperZoomOutEv");
WEAK long stub_fn_46(...) { return 0; }
WEAK long stub_fn_47(...) asm("_ZN4CPad15AimWeaponUpDownEP4CPedPb");
WEAK long stub_fn_47(...) { return 0; }
WEAK long stub_fn_48(...) asm("_ZN4CPad15GetLeftAnalogueEP9CVector2D");
WEAK long stub_fn_48(...) { return 0; }
WEAK long stub_fn_49(...) asm("_ZN4CPad16LookAroundUpDownEv");
WEAK long stub_fn_49(...) { return 0; }
WEAK long stub_fn_50(...) asm("_ZN4CPad17ClearMouseHistoryEv");
WEAK long stub_fn_50(...) { return 0; }
WEAK long stub_fn_51(...) asm("_ZN4CPad17IsFlyingRCVehicleEv");
WEAK long stub_fn_51(...) { return 0; }
WEAK long stub_fn_52(...) asm("_ZN4CPad18AimWeaponLeftRightEP4CPedPb");
WEAK long stub_fn_52(...) { return 0; }
WEAK long stub_fn_53(...) asm("_ZN4CPad19GetLookBehindForCarEv");
WEAK long stub_fn_53(...) { return 0; }
WEAK long stub_fn_54(...) asm("_ZN4CPad19GetLookBehindForPedEv");
WEAK long stub_fn_54(...) { return 0; }
WEAK long stub_fn_55(...) asm("_ZN4CPad19LookAroundLeftRightEv");
WEAK long stub_fn_55(...) { return 0; }
WEAK alignas(16) char stub_data_56[8192] asm("_ZN4CPad23NewMouseControllerStateE");
WEAK long stub_fn_57(...) asm("_ZN4CPad26GetForceCameraBehindPlayerEv");
WEAK long stub_fn_57(...) { return 0; }
WEAK void* stub_GetPad(int) asm("_ZN4CPad6GetPadEi");
WEAK void* stub_GetPad(int) {
    alignas(16) static char pad[8192];
    return pad;
}
WEAK long stub_fn_59(...) asm("_ZN4CPed14GetWeaponSkillEv");
WEAK long stub_fn_59(...) { return 0; }
WEAK long stub_fn_60(...) asm("_ZN4CPed15GetBonePositionER5RwV3djb");
WEAK long stub_fn_60(...) { return 0; }
WEAK long stub_fn_61(...) asm("_ZN4CPed19SetPedPositionInCarEv");
WEAK long stub_fn_61(...) { return 0; }
WEAK long stub_fn_62(...) asm("_ZN5CBike19CalculateLeanMatrixEv");
WEAK long stub_fn_62(...) { return 0; }
WEAK alignas(16) char stub_data_63[8192] asm("_ZN5CDraw15ms_fAspectRatioE");
WEAK alignas(16) char stub_data_64[8192] asm("_ZN5CDraw9FadeValueE");
WEAK long stub_fn_65(...) asm("_ZN5CText3GetEPKc");
WEAK long stub_fn_65(...) { return 0; }
WEAK alignas(16) char stub_data_66[8192] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_data_67[8192] asm("_ZN6CTimer14m_FrameCounterE");
WEAK alignas(16) char stub_data_68[8192] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_data_69[8192] asm("_ZN6CTimer22ms_fTimeStepNonClippedE");
WEAK alignas(16) char stub_data_70[8192] asm("_ZN6CWorld13PlayerInFocusE");
WEAK alignas(16) char stub_data_71[8192] asm("_ZN6CWorld13pIgnoreEntityE");
WEAK long stub_fn_72(...) asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
WEAK long stub_fn_72(...) { return 0; }
WEAK long stub_fn_73(...) asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
WEAK long stub_fn_73(...) { return 0; }
WEAK long stub_fn_74(...) asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
WEAK long stub_fn_74(...) { return 0; }
WEAK long stub_fn_75(...) asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
WEAK long stub_fn_75(...) { return 0; }
WEAK long stub_fn_76(...) asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
WEAK long stub_fn_76(...) { return 0; }
WEAK alignas(16) char stub_data_77[8192] asm("_ZN6CWorld7PlayersE");
WEAK long stub_fn_78(...) asm("_ZN7CCamera15ImproveNearClipEP8CVehicleP4CPedP7CVectorS5_");
WEAK long stub_fn_78(...) { return 0; }
WEAK long stub_fn_79(...) asm("_ZN7CCamera16AvoidTheGeometryERK7CVectorS2_RS0_f");
WEAK long stub_fn_79(...) { return 0; }
WEAK long stub_fn_80(...) asm("_ZN7CCamera20CameraColDetAndReactEP7CVectorS1_");
WEAK long stub_fn_80(...) { return 0; }
WEAK alignas(16) char stub_data_81[8192] asm("_ZN7CCamera22m_f3rdPersonCHairMultXE");
WEAK alignas(16) char stub_data_82[8192] asm("_ZN7CCamera22m_f3rdPersonCHairMultYE");
WEAK long stub_fn_83(...) asm("_ZN7CCamera24ApplyVehicleCameraTweaksEP8CVehicle");
WEAK long stub_fn_83(...) { return 0; }
WEAK long stub_fn_84(...) asm("_ZN7CCamera24ConeCastCollisionResolveEP7CVectorS1_S1_ffPf");
WEAK long stub_fn_84(...) { return 0; }
WEAK long stub_fn_85(...) asm("_ZN7CEntity11GetColModelEv");
WEAK long stub_fn_85(...) { return 0; }
WEAK long stub_fn_86(...) asm("_ZN7CEntity13UpdateRpHAnimEv");
WEAK long stub_fn_86(...) { return 0; }
WEAK long stub_fn_87(...) asm("_ZN7CEntity13UpdateRwFrameEv");
WEAK long stub_fn_87(...) { return 0; }
WEAK long stub_fn_88(...) asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long stub_fn_88(...) { return 0; }
WEAK long stub_fn_89(...) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK long stub_fn_89(...) { return 0; }
WEAK long stub_fn_90(...) asm("_ZN7CMatrix14SetRotateZOnlyEf");
WEAK long stub_fn_90(...) { return 0; }
WEAK long stub_fn_91(...) asm("_ZN7CWeapon31PickTargetForHeatSeekingMissileE7CVectorS0_fP7CEntitybS2_");
WEAK long stub_fn_91(...) { return 0; }
WEAK long stub_fn_92(...) asm("_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_");
WEAK long stub_fn_92(...) { return 0; }
WEAK long stub_fn_93(...) asm("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb");
WEAK long stub_fn_93(...) { return 0; }
WEAK long stub_fn_94(...) asm("_ZN8CVehicle25CanUseCameraHeightSettingEv");
WEAK long stub_fn_94(...) { return 0; }
WEAK long stub_fn_95(...) asm("_ZN9CMessages13AddBigMessageEPtjt");
WEAK long stub_fn_95(...) { return 0; }
WEAK long stub_fn_96(...) asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
WEAK long stub_fn_96(...) { return 0; }
WEAK long stub_fn_97(...) asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
WEAK long stub_fn_97(...) { return 0; }
WEAK long stub_fn_98(...) asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
WEAK long stub_fn_98(...) { return 0; }
WEAK long stub_fn_99(...) asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
WEAK long stub_fn_99(...) { return 0; }
WEAK long stub_fn_100(...) asm("_ZNK16CPedIntelligence12GetTaskClimbEv");
WEAK long stub_fn_100(...) { return 0; }
WEAK long stub_fn_101(...) asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
WEAK long stub_fn_101(...) { return 0; }
WEAK long stub_fn_102(...) asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
WEAK long stub_fn_102(...) { return 0; }
WEAK long stub_fn_103(...) asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
WEAK long stub_fn_103(...) { return 0; }
WEAK long stub_fn_104(...) asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
WEAK long stub_fn_104(...) { return 0; }
WEAK long stub_fn_105(...) asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK long stub_fn_105(...) { return 0; }
WEAK long stub_fn_106(...) asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
WEAK long stub_fn_106(...) { return 0; }
WEAK long stub_fn_107(...) asm("_ZNK4CPed8IsPlayerEv");
WEAK long stub_fn_107(...) { return 0; }
WEAK long stub_fn_108(...) asm("_ZNK7CEntity14GetBoundCentreEv");
WEAK long stub_fn_108(...) { return 0; }
WEAK long stub_fn_109(...) asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
WEAK long stub_fn_109(...) { return 0; }
WEAK long stub_fn_110(...) asm("_ZNK7CWeapon11IsTypeMeleeEv");
WEAK long stub_fn_110(...) { return 0; }
WEAK long stub_fn_111(...) asm("_ZNK8CVehicle12IsUpsideDownEv");
WEAK long stub_fn_111(...) { return 0; }
WEAK long stub_fn_112(...) asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK long stub_fn_112(...) { return 0; }
WEAK long stub_fn_113(...) asm("atan2f");
WEAK long stub_fn_113(...) { return 0; }
WEAK long stub_fn_114(...) asm("cosf");
WEAK long stub_fn_114(...) { return 0; }
WEAK long stub_fn_115(...) asm("g_InterestingEvents");
WEAK long stub_fn_115(...) { return 0; }
WEAK long stub_fn_116(...) asm("gaTempSphereColPoints");
WEAK long stub_fn_116(...) { return 0; }
WEAK long stub_fn_117(...) asm("gpShadowExplosionTex");
WEAK long stub_fn_117(...) { return 0; }
WEAK long stub_fn_118(...) asm("mod_HandlingManager");
WEAK long stub_fn_118(...) { return 0; }
WEAK long stub_fn_119(...) asm("powf");
WEAK long stub_fn_119(...) { return 0; }
WEAK long stub_fn_120(...) asm("rand");
WEAK long stub_fn_120(...) { return 0; }
WEAK long stub_fn_121(...) asm("sincosf");
WEAK long stub_fn_121(...) { return 0; }
WEAK long stub_fn_122(...) asm("sinf");
WEAK long stub_fn_122(...) { return 0; }
WEAK long stub_fn_123(...) asm("tanf");
WEAK long stub_fn_123(...) { return 0; }

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

int main() {
    // Scene.camera must point at writable storage (near-clip
    // field at +0xA8 in the original RwCamera).
    extern char Scene[] asm("Scene");
    alignas(16) static char fakeCamera[512];
    *reinterpret_cast<void**>(Scene + 8) = fakeCamera;
    extern float timerStep asm("_ZN6CTimer12ms_fTimeStepE");
    timerStep = 1.0f;

    CCam cam;
    std::memset(static_cast<void*>(&cam), 0, sizeof(cam));
    cam.Alpha = 0.123f;
    cam.Init();
    CHECK(cam.Mode == MODE_FOLLOWPED);
    CHECK(Near(cam.Front.x, 0.0f) && Near(cam.Front.y, -1.0f) &&
          Near(cam.Front.z, 0.0f));
    CHECK(Near(cam.Up.z, 1.0f));
    CHECK(Near(cam.Distance, 30.0f));
    // Quirks: bumped horz starts at 1, Alpha untouched by Init.
    CHECK(Near(cam.m_fCamBumpedHorz, 1.0f));
    CHECK(Near(cam.Alpha, 0.123f));

    // GetVectorsReadyForRW: zero Front.x/y nudged to 0.0001.
    cam.Front = CVector(0.0f, 0.0f, 1.0f);
    cam.Up = CVector(0.0f, 1.0f, 0.0f);
    cam.GetVectorsReadyForRW();
    CHECK(cam.Front.x != 0.0f || cam.Front.y != 0.0f);

    // DoCamBump records the bump.
    cam.DoCamBump(0.25f, -0.5f);
    CHECK(Near(cam.m_fCamBumpedHorz, 0.25f));
    CHECK(Near(cam.m_fCamBumpedVert, -0.5f));

    // Stub DW modes / water / average / behind-car / arrest-two.
    CHECK(cam.Process_DW_DogFightCam(false) == false);
    CHECK(cam.Process_DW_FishCam(false) == false);
    CHECK(cam.IsTargetInWater(CVector(0.0f, 0.0f, 0.0f)) == false);
    CVector avg = cam.DoAverageOnVector(CVector(1.0f, 2.0f, 3.0f));
    CHECK(Near(avg.x, 0.0f) && Near(avg.y, 0.0f) && Near(avg.z, 0.0f));
    cam.Process_BehindCar(CVector(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);
    CHECK(cam.ProcessArrestCamTwo() == true);

    // KeepTrackOfTheSpeed: first call seeds statics, no crash,
    // speeds stay finite.
    CVector source(0.0f, -5.0f, 2.0f);
    CVector target(0.0f, 0.0f, 1.0f);
    CVector up(0.0f, 0.0f, 1.0f);
    float alpha = 0.1f, beta = 0.2f, fov = 70.0f;
    cam.KeepTrackOfTheSpeed(source, target, up, alpha, beta, fov);
    source.y = -4.0f;
    cam.KeepTrackOfTheSpeed(source, target, up, alpha, beta, fov);
    CHECK(std::isfinite(cam.m_fAlphaSpeedOverOneFrame));
    CHECK(std::isfinite(cam.m_fBetaSpeedOverOneFrame));

    // Fixed cam looks from its fixed source at the target.
    cam.m_cvecCamFixedModeSource = CVector(10.0f, 0.0f, 5.0f);
    cam.m_cvecCamFixedModeVector = CVector(0.0f, 0.0f, 0.0f);
    cam.m_cvecCamFixedModeUpOffSet = CVector(0.0f, 0.0f, 1.0f);
    cam.Process_Fixed(CVector(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);
    CHECK(Near(cam.Source.x, 10.0f));
    CHECK(cam.Front.x < 0.0f);

    if (failures == 0)
        std::printf("test_cam: all checks passed\n");
    return failures == 0 ? 0 : 1;
}

