// Host tests for Trailer.cpp (CTrailer, 17 ledger symbols).
// Externals are weak stubs at the front (real reversed classes
// win when linked); only pure-logic paths are exercised.
// Trailers are raw zeroed storage with the real CTrailer
// vtable installed, so no ctor externals run (except the
// explicit ctor test, whose externals are stubbed).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Vehicles/Trailer.h"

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

extern char TrailerVtable[] asm("_ZTV8CTrailer");

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// Weak definitions of globals Trailer.cpp reads (real owners
// win when linked).
WEAK float trailer_stub_towed_minratio
    asm("TRAILER_TOWED_MINRATIO") = 0.9f;
WEAK float trailer_stub_relink_xy
    asm("RELINK_TRAILER_DIFF_LIMIT_XY") = 0.48f;
WEAK float trailer_stub_relink_z
    asm("RELINK_TRAILER_DIFF_LIMIT_Z") = 1.0f;
WEAK float trailer_stub_timestep asm("_ZN6CTimer12ms_fTimeStepE") =
    1.0f;
WEAK void* trailer_stub_model_infos[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK alignas(16) char trailer_stub_auto_typeinfo[64]
    asm("_ZTI11CAutomobile");

// Recording / behavioural stubs.
static int32 autoCtorCount = 0, autoSetupLinesCount = 0;
static int32 autoProcessControlCount = 0, autoPreRenderCount = 0;
static int32 autoResetSuspCount = 0, autoProcessSuspCount = 0;
static bool autoProcessAiResult = true;
WEAK void trailer_stub_auto_ctor(void* self, int32 model, uint8,
                                 uint8)
    asm("_ZN11CAutomobileC2Eihh");
WEAK void trailer_stub_auto_ctor(void* self, int32 model, uint8,
                                 uint8) {
    ++autoCtorCount;
    At<int16>(self, 0x32) = static_cast<int16>(model);
    At<uint8>(self, 0x5A) = 2; // type vehicle, status 0
}
WEAK void trailer_stub_auto_dtor(void*) asm("_ZN11CAutomobileD2Ev");
WEAK void trailer_stub_auto_dtor(void*) {}
WEAK void trailer_stub_auto_setup(void*)
    asm("_ZN11CAutomobile20SetupSuspensionLinesEv");
WEAK void trailer_stub_auto_setup(void*) { ++autoSetupLinesCount; }
WEAK void trailer_stub_auto_pc(void*)
    asm("_ZN11CAutomobile14ProcessControlEv");
WEAK void trailer_stub_auto_pc(void*) { ++autoProcessControlCount; }
WEAK bool trailer_stub_auto_ai(void*, uint32&)
    asm("_ZN11CAutomobile9ProcessAIERj");
WEAK bool trailer_stub_auto_ai(void*, uint32&) {
    return autoProcessAiResult;
}
WEAK void trailer_stub_auto_prerender(void*)
    asm("_ZN11CAutomobile9PreRenderEv");
WEAK void trailer_stub_auto_prerender(void*) { ++autoPreRenderCount; }
WEAK void trailer_stub_auto_reset(void*)
    asm("_ZN11CAutomobile15ResetSuspensionEv");
WEAK void trailer_stub_auto_reset(void*) { ++autoResetSuspCount; }
WEAK void trailer_stub_auto_susp(void*)
    asm("_ZN11CAutomobile17ProcessSuspensionEv");
WEAK void trailer_stub_auto_susp(void*) { ++autoProcessSuspCount; }
static int32 autoCollisionResult = 7;
WEAK int32 trailer_stub_auto_collision(void*, void*, void*)
    asm("_ZN11CAutomobile22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK int32 trailer_stub_auto_collision(void*, void*, void*) {
    return autoCollisionResult;
}
static int32 placeOnRoadCount = 0;
WEAK void trailer_stub_place(void*)
    asm("_ZN11CAutomobile19PlaceOnRoadProperlyEv");
WEAK void trailer_stub_place(void*) { ++placeOnRoadCount; }
static int32 wheelPairCount = 0;
static float wheelPairSteer = 0, wheelPairTraction = 0;
static float wheelPairBrake = 0;
WEAK void trailer_stub_wheel_pair(void*, int32, int32, float steer,
                                  CVector*, CVector*, float traction,
                                  float, float brake, bool)
    asm("_ZN11CAutomobile19ProcessCarWheelPairEiifP7CVectorS1_fffb");
WEAK void trailer_stub_wheel_pair(void*, int32, int32, float steer,
                                  CVector*, CVector*, float traction,
                                  float, float brake, bool) {
    ++wheelPairCount;
    wheelPairSteer = steer;
    wheelPairTraction = traction;
    wheelPairBrake = brake;
}

static CColModel* stubColModel = nullptr;
WEAK CColModel& trailer_stub_get_col(void*)
    asm("_ZN7CEntity11GetColModelEv");
WEAK CColModel& trailer_stub_get_col(void*) { return *stubColModel; }
WEAK void trailer_stub_wheel_posn(void*, int32 i, CVector& pos, bool)
    asm("_ZN17CVehicleModelInfo12GetWheelPosnEiR7CVectorb");
WEAK void trailer_stub_wheel_posn(void*, int32 i, CVector& pos, bool) {
    pos = CVector(i % 2 ? -0.8f : 0.8f, i < 2 ? 1.5f : -1.5f, -0.5f);
}
WEAK void* trailer_stub_malloc(unsigned long size)
    asm("_ZN10CMemoryMgr6MallocEm");
WEAK void* trailer_stub_malloc(unsigned long size) {
    return std::malloc(size);
}
WEAK CVector trailer_stub_mat_mul(const CMatrix& m, const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
WEAK CVector trailer_stub_mat_mul(const CMatrix& m, const CVector& v) {
    return CVector(m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
WEAK void trailer_stub_mat_attach(void* self, void* rw, bool)
    asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK void trailer_stub_mat_attach(void* self, void* rw, bool) {
    std::memcpy(self, rw, 0x40);
    At<void*>(self, 0x40) = rw;
}
static int32 matSetTranslateCount = 0, matUpdateRwCount = 0;
static float matLastZ = 0;
WEAK void trailer_stub_mat_translate(void* self, float x, float y,
                                     float z)
    asm("_ZN7CMatrix12SetTranslateEfff");
WEAK void trailer_stub_mat_translate(void* self, float x, float y,
                                     float z) {
    ++matSetTranslateCount;
    matLastZ = z;
    At<float>(self, 0x30) = x;
    At<float>(self, 0x34) = y;
    At<float>(self, 0x38) = z;
}
WEAK void trailer_stub_mat_update_rw(const void*)
    asm("_ZNK7CMatrix8UpdateRWEv");
WEAK void trailer_stub_mat_update_rw(const void*) {
    ++matUpdateRwCount;
}
static float matRotateZ = 0;
WEAK void trailer_stub_mat_rotate_z(void*, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
WEAK void trailer_stub_mat_rotate_z(void*, float angle) {
    matRotateZ = angle;
}
WEAK void trailer_stub_mat_dtor(void*) asm("_ZN7CMatrixD1Ev");
WEAK void trailer_stub_mat_dtor(void*) {}
WEAK void* trailer_stub_rw_transform(void* m, const void*, int32)
    asm("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType");
WEAK void* trailer_stub_rw_transform(void* m, const void*, int32) {
    return m;
}

static int32 registerRefCount = 0, cleanUpRefCount = 0;
WEAK void trailer_stub_register(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void trailer_stub_register(void*, void**) { ++registerRefCount; }
WEAK void trailer_stub_cleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void trailer_stub_cleanup(void*, void**) { ++cleanUpRefCount; }
static int32 movingAddCount = 0, movingRemoveCount = 0;
WEAK void trailer_stub_moving_add(void*)
    asm("_ZN9CPhysical15AddToMovingListEv");
WEAK void trailer_stub_moving_add(void*) { ++movingAddCount; }
WEAK void trailer_stub_moving_remove(void*)
    asm("_ZN9CPhysical20RemoveFromMovingListEv");
WEAK void trailer_stub_moving_remove(void*) { ++movingRemoveCount; }
static int32 tractorLinkCount = 0;
WEAK void trailer_stub_tractor(void*, bool, bool)
    asm("_ZN8CVehicle17UpdateTractorLinkEbb");
WEAK void trailer_stub_tractor(void*, bool, bool) {
    ++tractorLinkCount;
}
static int32 audioEventCount = 0, audioLastEvent = 0;
WEAK void trailer_stub_audio(void*, int32 event, float)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
WEAK void trailer_stub_audio(void*, int32 event, float) {
    ++audioEventCount;
    audioLastEvent = event;
}
static bool playbackGoingOn = false;
WEAK bool trailer_stub_playback(void*)
    asm("_ZN17CVehicleRecording23IsPlaybackGoingOnForCarEP8CVehicle");
WEAK bool trailer_stub_playback(void*) { return playbackGoingOn; }
static CEntity* findEntities[16];
static int16 findCount = 0;
WEAK void trailer_stub_find(const CVector&, float, bool, int16* count,
                            int16, CEntity** entities, bool, bool,
                            bool, bool, bool)
    asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
WEAK void trailer_stub_find(const CVector&, float, bool, int16* count,
                            int16, CEntity** entities, bool, bool,
                            bool, bool, bool) {
    *count = findCount;
    for (int16 i = 0; i < findCount; ++i)
        entities[i] = findEntities[i];
}
static int32 springAltCount = 0, springDampCount = 0;
WEAK bool trailer_stub_spring_alt(void*, float, CVector&, CVector&,
                                  float, float, CVector&, float& impulse)
    asm("_ZN9CPhysical23ApplySpringCollisionAltEfR7CVectorS1_ffS1_Rf");
WEAK bool trailer_stub_spring_alt(void*, float, CVector&, CVector&,
                                  float, float, CVector&,
                                  float& impulse) {
    ++springAltCount;
    impulse = 2.0f;
    return true;
}
WEAK bool trailer_stub_spring_damp(void*, float, float, CVector&,
                                   CVector&, CVector&)
    asm("_ZN9CPhysical20ApplySpringDampeningEffR7CVectorS1_S1_");
WEAK bool trailer_stub_spring_damp(void*, float, float, CVector&,
                                   CVector&, CVector&) {
    ++springDampCount;
    return true;
}
WEAK CVector trailer_stub_get_speed(void*, CVector point)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
WEAK CVector trailer_stub_get_speed(void*, CVector point) {
    return point;
}
static uint32 wheelStatusStub[4] = {0, 0, 0, 0};
WEAK uint32 trailer_stub_get_wheel(const void*, int32 i)
    asm("_ZNK14CDamageManager14GetWheelStatusEi");
WEAK uint32 trailer_stub_get_wheel(const void*, int32 i) {
    return wheelStatusStub[i];
}
WEAK void trailer_stub_set_wheel(void*, int32 i, uint32 status)
    asm("_ZN14CDamageManager14SetWheelStatusEij");
WEAK void trailer_stub_set_wheel(void*, int32 i, uint32 status) {
    wheelStatusStub[i] = status;
}
static int32 componentRotationCount = 0;
WEAK void trailer_stub_component_rot(void*, void*, int32, float, bool)
    asm("_ZN8CVehicle20SetComponentRotationEP7RwFrameifb");
WEAK void trailer_stub_component_rot(void*, void*, int32, float,
                                     bool) {
    ++componentRotationCount;
}
static int32 collisionRecordCount = 0;
WEAK void trailer_stub_collision_record(void*, void*)
    asm("_ZN9CPhysical18AddCollisionRecordEP7CEntity");
WEAK void trailer_stub_collision_record(void*, void*) {
    ++collisionRecordCount;
}
static float colRatiosOut[6];
static int32 processColResult = 0;
WEAK int32 trailer_stub_process_col(const CMatrix&, CColModel&,
                                    const CMatrix&, CColModel&,
                                    CColPoint*, CColPoint* temp,
                                    float* ratios, bool)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_"
        "P9CColPointS6_Pfb");
WEAK int32 trailer_stub_process_col(const CMatrix&, CColModel&,
                                    const CMatrix&, CColModel&,
                                    CColPoint*, CColPoint* temp,
                                    float* ratios, bool) {
    for (int32 i = 0; i < 6; ++i) {
        ratios[i] = colRatiosOut[i];
        temp[i].m_vecPosition = CVector(1.0f, 2.0f, 3.0f);
        temp[i].m_dataB.m_nSurfaceType = 42;
        temp[i].m_dataB.m_lighting = 9;
    }
    return processColResult;
}
WEAK CColPoint& trailer_stub_colpoint_assign(CColPoint& self,
                                             const CColPoint& other)
    asm("_ZN9CColPointaSERKS_");
WEAK CColPoint& trailer_stub_colpoint_assign(CColPoint& self,
                                             const CColPoint& other) {
    std::memcpy(&self, &other, sizeof(CColPoint));
    return self;
}
alignas(16) static char allocMatrixStorage[sizeof(CMatrix)];
WEAK void trailer_stub_alloc_matrix(void* self)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK void trailer_stub_alloc_matrix(void* self) {
    std::memset(allocMatrixStorage, 0, sizeof(allocMatrixStorage));
    At<void*>(self, 0x18) = allocMatrixStorage;
}
WEAK void trailer_stub_update_matrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK void trailer_stub_update_matrix(const void*, void*) {}
WEAK void trailer_stub_vehicle_delete(void*) asm("_ZN8CVehicledlEPv");
WEAK void trailer_stub_vehicle_delete(void*) {}

// Generic weak stubs for the remaining vtable /
// external references (real reversed classes win).
WEAK long trailer_stub_g0() { return 0; }
WEAK long trailer_stub_g1() asm("_ZN11CAutomobile11PlayCarHornEv");
WEAK long trailer_stub_g1() { return 0; }
WEAK long trailer_stub_g2() asm("_ZN11CAutomobile13SetModelIndexEj");
WEAK long trailer_stub_g2() { return 0; }
WEAK long trailer_stub_g3() asm("_ZN11CAutomobile13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long trailer_stub_g3() { return 0; }
WEAK long trailer_stub_g4() asm("_ZN11CAutomobile14FindWheelWidthEb");
WEAK long trailer_stub_g4() { return 0; }
WEAK long trailer_stub_g5() asm("_ZN11CAutomobile18SetUpWheelColModelEP9CColModel");
WEAK long trailer_stub_g5() { return 0; }
WEAK long trailer_stub_g6() asm("_ZN11CAutomobile19GetNumContactWheelsEv");
WEAK long trailer_stub_g6() { return 0; }
WEAK long trailer_stub_g7() asm("_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity");
WEAK long trailer_stub_g7() { return 0; }
WEAK long trailer_stub_g8() asm("_ZN11CAutomobile20ProcessControlInputsEh");
WEAK long trailer_stub_g8() { return 0; }
WEAK long trailer_stub_g9() asm("_ZN11CAutomobile20SetupDamageAfterLoadEv");
WEAK long trailer_stub_g9() { return 0; }
WEAK long trailer_stub_g10() asm("_ZN11CAutomobile21ProcessFlyingCarStuffEv");
WEAK long trailer_stub_g10() { return 0; }
WEAK long trailer_stub_g11() asm("_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long trailer_stub_g11() { return 0; }
WEAK long trailer_stub_g12() asm("_ZN11CAutomobile23AddMovingCollisionSpeedER7CVector");
WEAK long trailer_stub_g12() { return 0; }
WEAK long trailer_stub_g13() asm("_ZN11CAutomobile23DoHoverSuspensionRatiosEv");
WEAK long trailer_stub_g13() { return 0; }
WEAK long trailer_stub_g14() asm("_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long trailer_stub_g14() { return 0; }
WEAK long trailer_stub_g15() asm("_ZN11CAutomobile25GetComponentWorldPositionEiR7CVector");
WEAK long trailer_stub_g15() { return 0; }
WEAK long trailer_stub_g16() asm("_ZN11CAutomobile26DoBurstAndSoftGroundRatiosEv");
WEAK long trailer_stub_g16() { return 0; }
WEAK long trailer_stub_g17() asm("_ZN11CAutomobile28ProcessControlCollisionCheckEb");
WEAK long trailer_stub_g17() { return 0; }
WEAK long trailer_stub_g18() asm("_ZN11CAutomobile3FixEv");
WEAK long trailer_stub_g18() { return 0; }
WEAK long trailer_stub_g19() asm("_ZN11CAutomobile4LoadEv");
WEAK long trailer_stub_g19() { return 0; }
WEAK long trailer_stub_g20() asm("_ZN11CAutomobile4SaveEv");
WEAK long trailer_stub_g20() { return 0; }
WEAK long trailer_stub_g21() asm("_ZN11CAutomobile6RenderEv");
WEAK long trailer_stub_g21() { return 0; }
WEAK long trailer_stub_g22() asm("_ZN11CAutomobile8OpenDoorEP4CPedi6eDoorsfb");
WEAK long trailer_stub_g22() { return 0; }
WEAK long trailer_stub_g23() asm("_ZN11CAutomobile8TeleportE7CVectorh");
WEAK long trailer_stub_g23() { return 0; }
WEAK long trailer_stub_g24() asm("_ZN11CAutomobile9BlowUpCarEP7CEntityh");
WEAK long trailer_stub_g24() { return 0; }
WEAK long trailer_stub_g25() asm("_ZN11CAutomobile9BurstTyreEhb");
WEAK long trailer_stub_g25() { return 0; }
WEAK long trailer_stub_g26() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long trailer_stub_g26() { return 0; }
WEAK long trailer_stub_g27() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long trailer_stub_g27() { return 0; }
WEAK long trailer_stub_g28() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long trailer_stub_g28() { return 0; }
WEAK long trailer_stub_g29() asm("_ZN7CEntity3AddERK5CRect");
WEAK long trailer_stub_g29() { return 0; }
WEAK long trailer_stub_g30() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long trailer_stub_g30() { return 0; }
WEAK long trailer_stub_g31() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long trailer_stub_g31() { return 0; }
WEAK long trailer_stub_g32() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long trailer_stub_g32() { return 0; }
WEAK long trailer_stub_g33() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long trailer_stub_g33() { return 0; }
WEAK long trailer_stub_g34() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long trailer_stub_g34() { return 0; }
WEAK long trailer_stub_g35() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long trailer_stub_g35() { return 0; }
WEAK long trailer_stub_g36() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long trailer_stub_g36() { return 0; }
WEAK long trailer_stub_g37() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long trailer_stub_g37() { return 0; }
WEAK long trailer_stub_g38() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long trailer_stub_g38() { return 0; }
WEAK long trailer_stub_g39() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long trailer_stub_g39() { return 0; }
WEAK long trailer_stub_g40() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long trailer_stub_g40() { return 0; }
WEAK long trailer_stub_g41() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long trailer_stub_g41() { return 0; }
WEAK long trailer_stub_g42() asm("_ZN9CPhysical3AddEv");
WEAK long trailer_stub_g42() { return 0; }
WEAK long trailer_stub_g43() asm("_ZN9CPhysical6RemoveEv");
WEAK long trailer_stub_g43() { return 0; }
WEAK long trailer_stub_g44() asm("_ZNK11CAutomobile11IsDoorReadyE6eDoors");
WEAK long trailer_stub_g44() { return 0; }
WEAK long trailer_stub_g45() asm("_ZNK11CAutomobile11IsDoorReadyEj");
WEAK long trailer_stub_g45() { return 0; }
WEAK long trailer_stub_g46() asm("_ZNK11CAutomobile12IsDoorClosedE6eDoors");
WEAK long trailer_stub_g46() { return 0; }
WEAK long trailer_stub_g47() asm("_ZNK11CAutomobile12IsDoorClosedEj");
WEAK long trailer_stub_g47() { return 0; }
WEAK long trailer_stub_g48() asm("_ZNK11CAutomobile12IsOpenTopCarEv");
WEAK long trailer_stub_g48() { return 0; }
WEAK long trailer_stub_g49() asm("_ZNK11CAutomobile13IsDoorMissingE6eDoors");
WEAK long trailer_stub_g49() { return 0; }
WEAK long trailer_stub_g50() asm("_ZNK11CAutomobile13IsDoorMissingEj");
WEAK long trailer_stub_g50() { return 0; }
WEAK long trailer_stub_g51() asm("_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors");
WEAK long trailer_stub_g51() { return 0; }
WEAK long trailer_stub_g52() asm("_ZNK11CAutomobile15IsDoorFullyOpenEj");
WEAK long trailer_stub_g52() { return 0; }
WEAK long trailer_stub_g53() asm("_ZNK11CAutomobile18GetHeightAboveRoadEv");
WEAK long trailer_stub_g53() { return 0; }
WEAK long trailer_stub_g54() asm("_ZNK11CAutomobile18IsComponentPresentEi");
WEAK long trailer_stub_g54() { return 0; }
WEAK long trailer_stub_g55() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors");
WEAK long trailer_stub_g55() { return 0; }
WEAK long trailer_stub_g56() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioEj");
WEAK long trailer_stub_g56() { return 0; }
WEAK long trailer_stub_g57() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long trailer_stub_g57() { return 0; }
WEAK long trailer_stub_g58() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long trailer_stub_g58() { return 0; }
WEAK long trailer_stub_g59() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long trailer_stub_g59() { return 0; }
WEAK long trailer_stub_g60() asm("__gxx_personality_v0");
WEAK long trailer_stub_g60() { return 0; }
WEAK long trailer_stub_g61() asm("__stack_chk_fail");
WEAK long trailer_stub_g61() { return 0; }

// --- Fixtures: raw storage, real vtable, identity matrix. ---
alignas(16) static char trailerStorage[sizeof(CTrailer)];
alignas(16) static char vehicleStorage[sizeof(CAutomobile)];
alignas(16) static char matrixStorage[sizeof(CMatrix)];
alignas(16) static char vehicleMatrixStorage[sizeof(CMatrix)];
alignas(16) static char modelInfoStorage[sizeof(CVehicleModelInfo)];
alignas(16) static char structureStorage[0x360];
alignas(16) static char colModelStorage[sizeof(CColModel)];
alignas(16) static char colDataStorage[sizeof(CCollisionData)];
alignas(16) static char lineStorage[6 * sizeof(CColLine)];
static tHandlingData handling;

static void IdentityMatrix(char* storage, float tx, float ty, float tz) {
    std::memset(storage, 0, sizeof(CMatrix));
    CMatrix* m = reinterpret_cast<CMatrix*>(storage);
    m->xx = m->yy = m->zz = 1.0f;
    m->tx = tx;
    m->ty = ty;
    m->tz = tz;
}

static CTrailer* MakeTrailer(int32 model = 606) {
    std::memset(trailerStorage, 0, sizeof(trailerStorage));
    At<void*>(trailerStorage, 0) = TrailerVtable + 0x10;
    CTrailer* trailer = reinterpret_cast<CTrailer*>(trailerStorage);
    trailer->m_nModelIndex = static_cast<int16>(model);
    trailer->SetType(2);
    trailer->SetStatus(4);
    IdentityMatrix(matrixStorage, 10.0f, 20.0f, 30.0f);
    trailer->m_pMat = reinterpret_cast<CMatrix*>(matrixStorage);
    trailer->pHandling = &handling;
    trailer->m_fHeightAboveRoad = 0.5f;
    return trailer;
}

static CVehicle* MakeVehicle(int32 model = 400) {
    std::memset(vehicleStorage, 0, sizeof(vehicleStorage));
    CVehicle* vehicle = reinterpret_cast<CVehicle*>(vehicleStorage);
    vehicle->m_nModelIndex = static_cast<int16>(model);
    vehicle->SetType(2);
    vehicle->SetStatus(4);
    IdentityMatrix(vehicleMatrixStorage, 10.0f, 24.0f, 30.0f);
    vehicle->m_pMat = reinterpret_cast<CMatrix*>(vehicleMatrixStorage);
    return vehicle;
}

static void MakeModelInfo(int32 model) {
    std::memset(modelInfoStorage, 0, sizeof(modelInfoStorage));
    std::memset(structureStorage, 0, sizeof(structureStorage));
    std::memset(colModelStorage, 0, sizeof(colModelStorage));
    std::memset(colDataStorage, 0, sizeof(colDataStorage));
    std::memset(lineStorage, 0, sizeof(lineStorage));
    CVehicleModelInfo* info =
        reinterpret_cast<CVehicleModelInfo*>(modelInfoStorage);
    CColModel* colModel =
        reinterpret_cast<CColModel*>(colModelStorage);
    CCollisionData* colData =
        reinterpret_cast<CCollisionData*>(colDataStorage);
    info->m_wheelScale = 0.8f;
    info->m_pColModel = colModel;
    info->m_pStructure = reinterpret_cast<
        CVehicleModelInfo::CVehicleStructure*>(structureStorage);
    colModel->m_boxBound.m_vecMin = CVector(-1.0f, -2.0f, -0.6f);
    colModel->m_boxBound.m_vecMax = CVector(1.0f, 2.0f, 0.6f);
    colModel->m_sphereBound.m_fRadius = 0.5f;
    colModel->m_pColData = colData;
    colData->m_pLineArray =
        reinterpret_cast<CColLine*>(lineStorage);
    colData->m_nNoOfLines = 6;
    stubColModel = colModel;
    CModelInfo::ms_modelInfoPtrs[model] =
        reinterpret_cast<CBaseModelInfo*>(info);
}

int main() {
    std::memset(&handling, 0, sizeof(handling));
    handling.fSuspensionUpperLimit = 0.2f;
    handling.fSuspensionLowerLimit = -0.3f;
    handling.fSuspensionForce = 1.0f;
    handling.fTractionMultiplier = 2.0f;
    CTimer::ms_fTimeStep = 1.0f;

    // Ctor, no-support model 606: sentinel + delegated lines.
    MakeModelInfo(606);
    {
        alignas(16) static char storage[sizeof(CTrailer)];
        std::memset(storage, 0xAB, sizeof(storage));
        CTrailer* trailer = new (storage) CTrailer(606, 1);
        CHECK(autoCtorCount == 1);
        CHECK(autoSetupLinesCount == 1);
        CHECK(trailer->m_vehicleType == 11);
        CHECK_NEAR(trailer->m_fSupportExtension, -1000.0f);
        CHECK_NEAR(trailer->m_aSupportRatios[0], 1.0f);
        CHECK(trailer->GetStatus() == 4);
        trailer->~CTrailer();
    }

    // SetupSuspensionLines with support (model 610).
    MakeModelInfo(610);
    {
        CTrailer* trailer = MakeTrailer(610);
        trailer->m_fSupportExtension = 1.0f;
        CCollisionData* colData = stubColModel->m_pColData;
        colData->m_pLineArray = nullptr; // force allocation
        trailer->SetupSuspensionLines();
        CHECK(colData->m_nNoOfLines == 6);
        CHECK(colData->m_pLineArray != nullptr);
        CColLine* lines = colData->m_pLineArray;
        CHECK_NEAR(lines[0].m_vecStart.z, -0.3f); // -0.5 + 0.2
        CHECK_NEAR(lines[0].m_vecEnd.z, -1.2f);   // -0.3-0.5-0.4
        CHECK_NEAR(trailer->m_fSuspensionLength[0], 0.5f);
        CHECK_NEAR(trailer->m_fLineLength[0], 0.9f);
        CHECK_NEAR(lines[4].m_vecStart.y, 2.0f);
        CHECK_NEAR(lines[5].m_vecStart.x, 1.0f); // -boxMin.x
        // Both support legs negate box x (batch54): line 4
        // is at -boxMax.x, end included.
        CHECK_NEAR(lines[4].m_vecEnd.x, -1.0f);
        // ratio = 2/(3*0.5+2)=0.5714, springFactor=0.8571.
        // Orig fnmsub (batch53): height = wheelScale*0.5 +
        // suspLen*springFactor - lineStart.z
        // = 0.4 + 0.5*0.8571 - (-0.3) = 1.1286.
        CHECK_NEAR(trailer->m_fHeightAboveRoad, 1.1285714f);
        CHECK_NEAR(trailer->m_fRearHeightAboveRoad, 1.1285714f);
        CHECK_NEAR(trailer->m_aWheelSuspensionHeights[3], -0.7285714f);
        std::free(lines);
        colData->m_pLineArray =
        reinterpret_cast<CColLine*>(lineStorage);
    }

    // ProcessControl extension paths.
    {
        CTrailer* trailer = MakeTrailer();
        CVehicle* vehicle = MakeVehicle();
        trailer->m_fSupportExtension = 0.5f;
        trailer->m_pTowingVehicle = vehicle;
        trailer->ProcessControl();
        CHECK_NEAR(trailer->m_fSupportExtension, 0.498f);
        CHECK_NEAR(trailer->m_fSupportMinRatio, 0.498f);
        trailer->SetStatus(10);
        trailer->ProcessControl();
        CHECK_NEAR(trailer->m_fSupportMinRatio, 0.9f); // floored
        CHECK_NEAR(trailer->m_aSupportRatios[1], 0.9f);
        trailer->SetStatus(4);
        trailer->m_pTowingVehicle = nullptr;
        trailer->m_fSupportExtension = 0.05f;
        trailer->m_nNoOfStaticFrames = 9;
        trailer->ProcessControl();
        CHECK_NEAR(trailer->m_fSupportExtension, 0.0505f);
        CHECK(trailer->m_nNoOfStaticFrames == 0);
        trailer->m_fSupportExtension = -1000.0f;
        trailer->ProcessControl();
        CHECK_NEAR(trailer->m_fSupportExtension, -1000.0f);
    }

    // ProcessAI: brake mirror, heading steer, scan gate.
    {
        CTrailer* trailer = MakeTrailer();
        CVehicle* vehicle = MakeVehicle();
        uint32 flags = 0;
        trailer->SetStatus(10);
        trailer->m_pTowingVehicle = vehicle;
        vehicle->m_fBrakePedal = 0.7f;
        trailer->m_fSupportExtension = 0.0f;
        CHECK(trailer->ProcessAI(flags));
        CHECK_NEAR(trailer->m_fBrakePedal, 0.7f);
        trailer->m_fSupportExtension = -1000.0f;
        vehicle->m_pMat->xy = -1.0f; // heading atan2(1,1)=pi/4
        trailer->ProcessAI(flags);
        CHECK_NEAR(trailer->m_fSteerAngle, 0.7853982f);
        trailer->SetStatus(4);
        trailer->m_pTowingVehicle = nullptr;
        trailer->m_fSupportExtension = 0.4f;
        playbackGoingOn = true; // scan returns early
        trailer->ProcessAI(flags);
        playbackGoingOn = false;
    }

    // GetTowBarPos / GetTowHitchPos.
    MakeModelInfo(606);
    {
        CTrailer* trailer = MakeTrailer(606);
        CVector pos;
        CHECK(trailer->GetTowBarPos(pos, false, nullptr));
        CHECK_NEAR(pos.x, 10.0f);
        CHECK_NEAR(pos.y, 20.0f - 2.0f + 0.05f);
        CHECK_NEAR(pos.z, 30.0f);
        trailer->m_nModelIndex = 610;
        CHECK(!trailer->GetTowBarPos(pos, false, nullptr));
        CHECK(trailer->GetTowBarPos(pos, true, nullptr));
        // Hitch dummy zero: checkModel fallback / rejection.
        CHECK(!trailer->GetTowHitchPos(pos, false, nullptr));
        CHECK(trailer->GetTowHitchPos(pos, true, nullptr));
        CHECK_NEAR(pos.y, 20.0f + 3.0f);
        CVehicleModelInfo* info = reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[610]);
        CModelInfo::ms_modelInfoPtrs[610] =
            reinterpret_cast<CBaseModelInfo*>(info);
        info->m_pStructure->m_positions[9] = CVector(0.0f, 2.5f, 0.0f);
        CVehicle* towTruck = MakeVehicle(525);
        CHECK(!trailer->GetTowHitchPos(pos, true, towTruck));
        CHECK_NEAR(pos.y, 2.5f); // written before rejection
        CHECK(trailer->GetTowHitchPos(pos, true, nullptr));
        CHECK_NEAR(pos.y, 22.5f);
    }

    // SetTowLink / BreakTowLink (non-align path).
    MakeModelInfo(606);
    {
        CTrailer* trailer = MakeTrailer(606);
        CVehicle* vehicle = MakeVehicle();
        CHECK(!trailer->SetTowLink(nullptr, false));
        trailer->SetStatus(5);
        CHECK(!trailer->SetTowLink(vehicle, false));
        trailer->SetStatus(4);
        int32 audioBefore = audioEventCount;
        CHECK(trailer->SetTowLink(vehicle, false));
        CHECK(trailer->GetStatus() == 10);
        CHECK(trailer->m_pTowingVehicle == vehicle);
        CHECK(vehicle->m_pVehicleBeingTowed == trailer);
        CHECK(tractorLinkCount >= 1);
        CHECK(audioEventCount == audioBefore + 1);
        CHECK(audioLastEvent == 113);
        CHECK(trailer->BreakTowLink());
        CHECK(trailer->GetStatus() == 4);
        CHECK(trailer->m_pTowingVehicle == nullptr);
        CHECK(vehicle->m_pVehicleBeingTowed == nullptr);
        CHECK(audioLastEvent == 114);
        CHECK(!trailer->BreakTowLink());
    }

    // SetTowLink align path: trailer snaps behind the hitch.
    {
        CTrailer* trailer = MakeTrailer(606);
        trailer->m_fSupportExtension = 0.8f;
        CVehicle* vehicle = MakeVehicle();
        CVehicleModelInfo* info = reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[606]);
        info->m_pStructure->m_positions[9] = CVector(0.0f, 2.5f, 0.0f);
        // vehicle hitch world = (10, 24+2.5, 30) via its own
        // GetTowHitchPos only if vehicle is a trailer; use a
        // second trailer as the towing vehicle instead.
        alignas(16) static char otherStorage[sizeof(CTrailer)];
        std::memset(otherStorage, 0, sizeof(otherStorage));
        At<void*>(otherStorage, 0) = TrailerVtable + 0x10;
        CTrailer* other = reinterpret_cast<CTrailer*>(otherStorage);
        other->m_nModelIndex = 606;
        other->SetType(2);
        other->SetStatus(4);
        IdentityMatrix(vehicleMatrixStorage, 10.0f, 24.0f, 30.0f);
        other->m_pMat =
            reinterpret_cast<CMatrix*>(vehicleMatrixStorage);
        other->m_fHeightAboveRoad = 0.5f;
        other->m_vecMoveSpeed = CVector(1.0f, 0.0f, 0.0f);
        CHECK(trailer->SetTowLink(other, true));
        CHECK_NEAR(trailer->m_fSupportExtension, 0.0f);
        // bar local y=-1.95, hitch world y=26.5, trailer y was
        // 20: new y = 26.5 - (18.05 - 20) = 28.45
        CHECK_NEAR(trailer->m_pMat->ty, 28.45f);
        CHECK_NEAR(trailer->m_vecMoveSpeed.x, 1.0f);
        CHECK(placeOnRoadCount >= 1);
        (void)vehicle;
    }

    // ScanForTowLink links the nearby trailer.
    {
        CTrailer* trailer = MakeTrailer(606);
        trailer->m_fSupportExtension = 1.0f;
        alignas(16) static char otherStorage[sizeof(CTrailer)];
        std::memset(otherStorage, 0, sizeof(otherStorage));
        At<void*>(otherStorage, 0) = TrailerVtable + 0x10;
        CTrailer* other = reinterpret_cast<CTrailer*>(otherStorage);
        other->m_nModelIndex = 606;
        other->SetType(2);
        other->SetStatus(4);
        // Hitch world must land on trailer bar world
        // (10, 18.05, 30): other at (10, 15.55, 30), dummy +2.5.
        IdentityMatrix(vehicleMatrixStorage, 10.0f, 15.55f, 30.0f);
        other->m_pMat =
            reinterpret_cast<CMatrix*>(vehicleMatrixStorage);
        other->m_fHeightAboveRoad = 0.5f;
        findEntities[0] = other;
        findCount = 1;
        trailer->ScanForTowLink();
        CHECK(trailer->m_pTowingVehicle == other);
        CHECK(trailer->GetStatus() == 10);
        findCount = 0;
    }

    // ResetSuspension incl. sentinel overwrite quirk.
    {
        CTrailer* trailer = MakeTrailer();
        trailer->m_aSupportRatios[0] = 0.3f;
        trailer->m_fSupportExtension = -1000.0f;
        trailer->ResetSuspension();
        CHECK_NEAR(trailer->m_aSupportRatios[0], 1.0f);
        CHECK_NEAR(trailer->m_fSupportExtension, 1.0f);
        trailer->m_pTowingVehicle = MakeVehicle();
        trailer->m_fSupportExtension = 0.5f;
        trailer->ResetSuspension();
        CHECK_NEAR(trailer->m_fSupportExtension, 0.0f);
    }

    // ProcessSuspension: free trailer feeds wheel pair.
    {
        CTrailer* trailer = MakeTrailer();
        trailer->m_fSupportExtension = 0.5f;
        trailer->m_fSupportMinRatio = 0.5f;
        trailer->m_aSupportRatios[0] = 0.4f;
        trailer->m_aSupportRatios[1] = 0.6f;
        wheelStatusStub[0] = 1;
        wheelStatusStub[1] = 1;
        int32 altBefore = springAltCount;
        int32 pairBefore = wheelPairCount;
        trailer->ProcessSuspension();
        CHECK(springAltCount == altBefore + 1);
        CHECK(springDampCount >= 1);
        CHECK(wheelPairCount == pairBefore + 1);
        CHECK_NEAR(wheelPairSteer, 0.008f);
        CHECK_NEAR(wheelPairTraction, 0.002f);
        CHECK_NEAR(wheelPairBrake, 1000.0f);
        CHECK(wheelStatusStub[0] == 1); // restored
        CHECK(wheelStatusStub[1] == 1);
        trailer->SetStatus(10);
        trailer->ProcessSuspension();
        CHECK(wheelPairCount == pairBefore + 1); // no pair linked
    }

    // PreRender model 610 prop spin.
    MakeModelInfo(610);
    {
        CTrailer* trailer = MakeTrailer(610);
        trailer->PropRotate = 7.0f;
        trailer->m_vecMoveSpeed = CVector(0.0f, 0.05f, 0.0f);
        int32 rotBefore = componentRotationCount;
        trailer->PreRender();
        // wrap 7-2pi=0.7168, minus clamp(0.05)*1 = 0.6668
        CHECK_NEAR(trailer->PropRotate, 0.6668147f);
        CHECK(componentRotationCount == rotBefore + 1);
    }

    // ProcessEntityCollision: sentinel delegates; support path
    // updates ratios and restores line count to 6.
    {
        CTrailer* trailer = MakeTrailer(610);
        CVehicle* vehicle = MakeVehicle();
        CColPoint colPoints[6];
        trailer->m_fSupportExtension = -1000.0f;
        CHECK(static_cast<CAutomobile*>(trailer)
                ->ProcessEntityCollision(vehicle, colPoints) ==
              autoCollisionResult);
        trailer->m_fSupportExtension = 0.5f;
        trailer->m_aWheelRatios[0] = 0.9f;
        trailer->m_aSupportRatios[0] = 0.9f;
        for (int32 i = 0; i < 6; ++i)
            colRatiosOut[i] = 1.0f;
        colRatiosOut[0] = 0.5f;
        colRatiosOut[4] = 0.4f;
        processColResult = 2;
        stubColModel->m_pColData->m_nNoOfLines = 0;
        int32 recordsBefore = collisionRecordCount;
        CHECK(static_cast<CAutomobile*>(trailer)
                ->ProcessEntityCollision(vehicle, colPoints) ==
              2);
        CHECK(stubColModel->m_pColData->m_nNoOfLines == 6);
        // Lines were 0 during the call, so ratios untouched.
        CHECK_NEAR(trailer->m_aWheelRatios[0], 0.9f);
        CHECK(collisionRecordCount > recordsBefore);
        CHECK(trailer->m_nFlags.bHasHitWall == false);
        // Now with lines present the ratios land (dummy entity
        // type 5 does not suppress the lines).
        vehicle->SetType(5);
        static_cast<CAutomobile*>(trailer)
                ->ProcessEntityCollision(vehicle, colPoints);
        CHECK_NEAR(trailer->m_aWheelRatios[0], 0.5f);
        CHECK_NEAR(trailer->m_aSupportRatios[0], 0.4f);
        CHECK(trailer->m_storedCollisionLighting[0] == 9);
        CHECK(trailer->m_LastMaterialToHaveBeenStandingOn == 42);
    }

    if (failures == 0)
        std::printf("test_trailer: all checks passed\n");
    return failures ? 1 : 0;
}
