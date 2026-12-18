// Host tests for Bmx.cpp (CBmx, 16 ledger symbols).
// Externals are weak stubs placed before the test bodies;
// symbols already reversed elsewhere are weak so the real
// TUs win when the coordinator links them. libc/libm/std::
// and the CBmx vtable/typeinfo are NOT stubbed. CBmx is
// exercised via a zeroed placement buffer with the real
// vtable installed (the ctor test uses placement new with
// the CBike ctor stubbed inert). Reversed, NOT verified.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Vehicles/Bmx.h"

#define WEAK __attribute__((weak))
#define CHECK(cond) assert(cond)
static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

// Stub configuration / recording.
static bool cfgIsPlayer = true;
static bool cfgBunnyHop = false;
static bool cfgBunnyHopDown = false;
static bool cfgAccelerateJustDown = false;
static bool cfgUseBomb = false;
static int16 cfgAccelerate = 0;
static int16 cfgSteering = 0;
static float cfgFatMuscle = 1.0f;
static float cfgControlSprint = 0.0f;
static float cfgSprintResults = 0.0f;
static float cfgWheelRotation = 0.5f;
static void* cfgAssocById[256] = {};
static void* cfgBlendAssoc = nullptr;
static void* cfgPad = nullptr;
static void* cfgPlayerPed = nullptr;
static void* cfgColModel = nullptr;
static int cntAudioTerminate = 0;
static int cntBikeCtor = 0;
static int cntBikeDtor = 0;
static int cntBikeProcessControl = 0;
static int cntVehiclePreRender = 0;
static int cntLeanMatrix = 0;
static int cntShadow = 0;
static int cntRiderAnims = 0;
static int cntSoftGround = 0;
static int cntPrune = 0;
static int cntDriveBy = 0;
static int cntStatsCycling = 0;
static bool lastStatsBoost = false;
static int cntHelp = 0;
static int cntSetMoveState = 0;
static int cntParticles = 0;
static uint32 lastParticleFlags[2] = {};
static int cntMoveForce = 0;
static CVector lastMoveForce;
static int cntTurnForce = 0;
static CVector lastTurnForce;
static CVector lastTurnPoint;
static int cntSetCurrentTime = 0;
static float lastSetCurrentTime = 0.0f;
static void* lastFinishCb = nullptr;
static void* lastFinishData = nullptr;
static int cntBlendAnim = 0;
static int lastBlendAnimId = -1;

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

WEAK alignas(16) char data_stub_0[160000] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK alignas(16) char data_stub_1[8192] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
WEAK alignas(16) char data_stub_2[256] asm("_ZN6CCheat15m_aCheatsActiveE");
WEAK alignas(16) char data_stub_3[16] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char data_stub_4[64] asm("_ZTI5CBike");

WEAK CVector stub_multiply(const CMatrix&, const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
WEAK CVector stub_multiply(const CMatrix&, const CVector& v) {
    return v;
}
WEAK void* stub_find_player(int32) asm("_Z13FindPlayerPedi");
WEAK void* stub_find_player(int32) { return cfgPlayerPed; }
WEAK void* stub_rw_transform(void*, const void*, int32)
    asm("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType");
WEAK void* stub_rw_transform(void* m, const void*, int32) {
    return m;
}
WEAK void* stub_get_assoc(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
WEAK void* stub_get_assoc(void*, uint32 id) {
    return id < 256 ? cfgAssocById[id] : nullptr;
}
WEAK void* stub_get_pad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK void* stub_get_pad(void*) { return cfgPad; }
WEAK bool stub_sprint_energy(void*, bool, float)
    asm("_ZN10CPlayerPed18HandleSprintEnergyEbf");
WEAK bool stub_sprint_energy(void*, bool, float) { return true; }
WEAK float stub_control_sprint(void*, int32)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
WEAK float stub_control_sprint(void*, int32) {
    return cfgControlSprint;
}
WEAK float stub_sprint_results(void*, int32)
    asm("_ZN10CPlayerPed22GetButtonSprintResultsE11eSprintType");
WEAK float stub_sprint_results(void*, int32) {
    return cfgSprintResults;
}
WEAK void stub_quat_set(void*, void*, float)
    asm("_ZN11CQuaternion3SetEP5RwV3df");
WEAK void stub_quat_set(void*, void*, float) {}
WEAK void* stub_blend_anim(void*, int32, int32 anim, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
WEAK void* stub_blend_anim(void*, int32, int32 anim, float) {
    ++cntBlendAnim;
    lastBlendAnimId = anim;
    return cfgBlendAssoc;
}
WEAK void stub_gear(void*, float, uint8&)
    asm("_ZN13cTransmission25CalculateGearForSimpleCarEfRh");
WEAK void stub_gear(void*, float, uint8&) {}
WEAK void stub_help(uint32)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");
WEAK void stub_help(uint32) { ++cntHelp; }
WEAK void stub_audio_term(void*)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK void stub_audio_term(void*) { ++cntAudioTerminate; }
WEAK void stub_set_time(void*, float t)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
WEAK void stub_set_time(void*, float t) {
    ++cntSetCurrentTime;
    lastSetCurrentTime = t;
}
WEAK void stub_finish_cb(void*, void* cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
WEAK void stub_finish_cb(void*, void* cb, void* data) {
    lastFinishCb = cb;
    lastFinishData = data;
}
WEAK bool stub_bunny(void*) asm("_ZN4CPad11GetBunnyHopEv");
WEAK bool stub_bunny(void*) { return cfgBunnyHop; }
WEAK int16 stub_accel(void*) asm("_ZN4CPad13GetAccelerateEv");
WEAK int16 stub_accel(void*) { return cfgAccelerate; }
WEAK bool stub_bunny_down(void*)
    asm("_ZN4CPad15GetBunnyHopDownEv");
WEAK bool stub_bunny_down(void*) { return cfgBunnyHopDown; }
WEAK int16 stub_steering(void*)
    asm("_ZN4CPad20GetSteeringLeftRightEv");
WEAK int16 stub_steering(void*) { return cfgSteering; }
WEAK bool stub_accel_down(void*)
    asm("_ZN4CPad21GetAccelerateJustDownEv");
WEAK bool stub_accel_down(void*) { return cfgAccelerateJustDown; }
WEAK void* stub_pad_get(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* stub_pad_get(int32) { return cfgPad; }
WEAK bool stub_use_bomb(void*) asm("_ZN4CPad7UseBombEv");
WEAK bool stub_use_bomb(void*) { return cfgUseBomb; }
WEAK void stub_move_state(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
WEAK void stub_move_state(void*, int32) { ++cntSetMoveState; }
WEAK void stub_bike_pc(void*) asm("_ZN5CBike14ProcessControlEv");
WEAK void stub_bike_pc(void*) { ++cntBikeProcessControl; }
WEAK void stub_rider_anims(void*, void*, void*, void*, int16)
    asm("_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas");
WEAK void stub_rider_anims(void*, void*, void*, void*, int16) {
    ++cntRiderAnims;
}
WEAK void stub_reduce_horn(void*)
    asm("_ZN5CBike17ReduceHornCounterEv");
WEAK void stub_reduce_horn(void*) {}
WEAK void stub_lean_matrix(void*)
    asm("_ZN5CBike19CalculateLeanMatrixEv");
WEAK void stub_lean_matrix(void*) { ++cntLeanMatrix; }
WEAK void stub_play_horn(void*)
    asm("_ZN5CBike19PlayHornIfNecessaryEv");
WEAK void stub_play_horn(void*) {}
WEAK void stub_soft_ground(void*, uint32&)
    asm("_ZN5CBike22DoSoftGroundResistanceERj");
WEAK void stub_soft_ground(void*, uint32&) { ++cntSoftGround; }
WEAK void stub_burst_ratios(void*)
    asm("_ZN5CBike26DoBurstAndSoftGroundRatiosEv");
WEAK void stub_burst_ratios(void*) {}
WEAK void stub_bike_ctor(void*, int32, uint8)
    asm("_ZN5CBikeC2Eih");
WEAK void stub_bike_ctor(void*, int32, uint8) { ++cntBikeCtor; }
WEAK void stub_bike_dtor(void*) asm("_ZN5CBikeD2Ev");
WEAK void stub_bike_dtor(void*) { ++cntBikeDtor; }
WEAK void stub_car_ai(void*) asm("_ZN6CCarAI11UpdateCarAIEP8CVehicle");
WEAK void stub_car_ai(void*) {}
WEAK void stub_stats_cycling(bool boost, void*)
    asm("_ZN6CStats22UpdateStatsWhenCyclingEbP4CBmx");
WEAK void stub_stats_cycling(bool boost, void*) {
    ++cntStatsCycling;
    lastStatsBoost = boost;
}
WEAK float stub_fat_muscle(int32)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
WEAK float stub_fat_muscle(int32) { return cfgFatMuscle; }
WEAK void* stub_col_model(void*) asm("_ZN7CEntity11GetColModelEv");
WEAK void* stub_col_model(void*) { return cfgColModel; }
WEAK void stub_prune(void*) asm("_ZN7CEntity15PruneReferencesEv");
WEAK void stub_prune(void*) { ++cntPrune; }
WEAK void stub_mtx_rotate_x(void* m, float)
    asm("_ZN7CMatrix10SetRotateXEf");
WEAK void stub_mtx_rotate_x(void* m, float) {
    At<float>(m, 0x30) = At<float>(m, 0x34) = At<float>(m, 0x38) = 0.0f;
}
WEAK void stub_mtx_translate(void* m, float x, float y, float z)
    asm("_ZN7CMatrix12SetTranslateEfff");
WEAK void stub_mtx_translate(void* m, float x, float y, float z) {
    At<float>(m, 0x30) = x;
    At<float>(m, 0x34) = y;
    At<float>(m, 0x38) = z;
}
WEAK void stub_mtx_attach(void* m, void* rw, bool)
    asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK void stub_mtx_attach(void* m, void* rw, bool) {
    At<float>(m, 0x30) = At<float>(rw, 0x30);
    At<float>(m, 0x34) = At<float>(rw, 0x34);
    At<float>(m, 0x38) = At<float>(rw, 0x38);
    At<void*>(m, 0x40) = rw;
}
WEAK void stub_mtx_update(void*) asm("_ZN7CMatrix6UpdateEv");
WEAK void stub_mtx_update(void*) {}
WEAK void stub_mtx_rotate_y(void*, float)
    asm("_ZN7CMatrix7RotateYEf");
WEAK void stub_mtx_rotate_y(void*, float) {}
WEAK void stub_mtx_unity(void* m) asm("_ZN7CMatrix8SetUnityEv");
WEAK void stub_mtx_unity(void* m) {
    std::memset(m, 0, 0x40);
    At<float>(m, 0x00) = At<float>(m, 0x14) = At<float>(m, 0x28) = 1.0f;
}
WEAK void stub_mtx_rotate(void* m, float, float, float)
    asm("_ZN7CMatrix9SetRotateEfff");
WEAK void stub_mtx_rotate(void* m, float, float, float) {
    At<float>(m, 0x30) = At<float>(m, 0x34) = At<float>(m, 0x38) = 0.0f;
}
WEAK void stub_mtx_dtor(void*) asm("_ZN7CMatrixD1Ev");
WEAK void stub_mtx_dtor(void*) {}
WEAK void* stub_mtx_assign(void* m, const void* o)
    asm("_ZN7CMatrixaSERKS_");
WEAK void* stub_mtx_assign(void* m, const void* o) {
    std::memcpy(m, o, 0x50);
    return m;
}
WEAK void stub_vec_normalise(void* v) asm("_ZN7CVector9NormaliseEv");
WEAK void stub_vec_normalise(void* v) {
    CVector& vec = *static_cast<CVector*>(v);
    float mag = std::sqrt(vec.x * vec.x + vec.y * vec.y +
                          vec.z * vec.z);
    if (mag > 0.0f) {
        vec.x /= mag;
        vec.y /= mag;
        vec.z /= mag;
    }
}
WEAK void stub_on_rails(void*)
    asm("_ZN8CCarCtrl16UpdateCarOnRailsEP8CVehicle");
WEAK void stub_on_rails(void*) {}
WEAK void stub_steer_ai(void*)
    asm("_ZN8CCarCtrl21SteerAICarWithPhysicsEP8CVehicle");
WEAK void stub_steer_ai(void*) {}
WEAK void stub_shadow(void*, int32)
    asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE");
WEAK void stub_shadow(void*, int32) { ++cntShadow; }
WEAK void stub_bomb(void*) asm("_ZN8CVehicle12ActivateBombEv");
WEAK void stub_bomb(void*) {}
WEAK void stub_drive_by(void*)
    asm("_ZN8CVehicle18DoDriveByShootingsEv");
WEAK void stub_drive_by(void*) { ++cntDriveBy; }
WEAK float stub_wheel_rot(void*, int32, const void*, const void*,
                          float)
    asm("_ZN8CVehicle20ProcessWheelRotationE11tWheelStateRK7CVectorS3_f");
WEAK float stub_wheel_rot(void*, int32, const void*, const void*,
                          float) {
    return cfgWheelRotation;
}
WEAK uint32 stub_particles(void*, int32, uint32, float, float,
                           void*, void*, float, int32, uint32,
                           bool*, uint32 flags)
    asm("_ZN8CVehicle23AddSingleWheelParticlesE11tWheelStatejffP9CColPointP7CVectorfijPbj");
WEAK uint32 stub_particles(void*, int32, uint32, float, float,
                           void*, void*, float, int32 wheel,
                           uint32, bool*, uint32 flags) {
    if (wheel >= 0 && wheel < 2)
        lastParticleFlags[wheel] = flags;
    ++cntParticles;
    return 0;
}
WEAK void stub_vehicle_prerender(void*)
    asm("_ZN8CVehicle9PreRenderEv");
WEAK void stub_vehicle_prerender(void*) { ++cntVehiclePreRender; }
WEAK void stub_move_force(void*, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
WEAK void stub_move_force(void*, CVector force) {
    ++cntMoveForce;
    lastMoveForce = force;
}
WEAK void stub_turn_force(void*, CVector force, CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
WEAK void stub_turn_force(void*, CVector force, CVector point) {
    ++cntTurnForce;
    lastTurnForce = force;
    lastTurnPoint = point;
}
WEAK void stub_physical_pc(void*)
    asm("_ZN9CPhysical14ProcessControlEv");
WEAK void stub_physical_pc(void*) {}
WEAK CVector stub_get_speed(void*, CVector)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
WEAK CVector stub_get_speed(void*, CVector) {
    return CVector(0.0f, 1.0f, 0.0f);
}
WEAK void stub_quat_get(const void*, void*)
    asm("_ZNK11CQuaternion3GetEP11RwMatrixTag");
WEAK void stub_quat_get(const void*, void*) {}
WEAK bool stub_is_player(const void*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool stub_is_player(const void*) { return cfgIsPlayer; }
WEAK void stub_mtx_update_rw(const void*)
    asm("_ZNK7CMatrix8UpdateRWEv");
WEAK void stub_mtx_update_rw(const void*) {}
WEAK void stub_mtx_copy(void* m, const void* o)
    asm("_ZN7CMatrixC1ERKS_");
WEAK void stub_mtx_copy(void* m, const void* o) {
    std::memcpy(m, o, 0x50);
}
WEAK CMatrix stub_mtx_mul(const CMatrix& a, const CMatrix&)
    asm("_ZmlRK7CMatrixS1_");
WEAK CMatrix stub_mtx_mul(const CMatrix& a, const CMatrix&) {
    return a;
}

WEAK long inert_stub_0() asm("_ZN5CBike11PlayCarHornEv");
WEAK long inert_stub_0() { return 0; }
WEAK long inert_stub_1() asm("_ZN5CBike13SetModelIndexEj");
WEAK long inert_stub_1() { return 0; }
WEAK long inert_stub_2() asm("_ZN5CBike13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long inert_stub_2() { return 0; }
WEAK long inert_stub_3() asm("_ZN5CBike15GetRideAnimDataEv");
WEAK long inert_stub_3() { return 0; }
WEAK long inert_stub_4() asm("_ZN5CBike15ProcessOpenDoorEP4CPedjjjf");
WEAK long inert_stub_4() { return 0; }
WEAK long inert_stub_5() asm("_ZN5CBike19GetNumContactWheelsEv");
WEAK long inert_stub_5() { return 0; }
WEAK long inert_stub_6() asm("_ZN5CBike19RemoveRefsToVehicleEP7CEntity");
WEAK long inert_stub_6() { return 0; }
WEAK long inert_stub_7() asm("_ZN5CBike20ProcessControlInputsEh");
WEAK long inert_stub_7() { return 0; }
WEAK long inert_stub_8() asm("_ZN5CBike20SetupDamageAfterLoadEv");
WEAK long inert_stub_8() { return 0; }
WEAK long inert_stub_9() asm("_ZN5CBike20SetupSuspensionLinesEv");
WEAK long inert_stub_9() { return 0; }
WEAK long inert_stub_11() asm("_ZN5CBike22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long inert_stub_11() { return 0; }
WEAK long inert_stub_12() asm("_ZN5CBike22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long inert_stub_12() { return 0; }
WEAK long inert_stub_13() asm("_ZN5CBike25GetComponentWorldPositionEiR7CVector");
WEAK long inert_stub_13() { return 0; }
WEAK long inert_stub_14() asm("_ZN5CBike28ProcessControlCollisionCheckEb");
WEAK long inert_stub_14() { return 0; }
WEAK long inert_stub_15() asm("_ZN5CBike3FixEv");
WEAK long inert_stub_15() { return 0; }
WEAK long inert_stub_16() asm("_ZN5CBike6RenderEv");
WEAK long inert_stub_16() { return 0; }
WEAK long inert_stub_17() asm("_ZN5CBike8TeleportE7CVectorh");
WEAK long inert_stub_17() { return 0; }
WEAK long inert_stub_18() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long inert_stub_18() { return 0; }
WEAK long inert_stub_19() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long inert_stub_19() { return 0; }
WEAK long inert_stub_20() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long inert_stub_20() { return 0; }
WEAK long inert_stub_21() asm("_ZN7CEntity3AddERK5CRect");
WEAK long inert_stub_21() { return 0; }
WEAK long inert_stub_22() asm("_ZN8CVehicle10SetTowLinkEPS_b");
WEAK long inert_stub_22() { return 0; }
WEAK long inert_stub_23() asm("_ZN8CVehicle12BreakTowLinkEv");
WEAK long inert_stub_23() { return 0; }
WEAK long inert_stub_24() asm("_ZN8CVehicle12GetTowBarPosER7CVectorbPS_");
WEAK long inert_stub_24() { return 0; }
WEAK long inert_stub_25() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long inert_stub_25() { return 0; }
WEAK long inert_stub_26() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long inert_stub_26() { return 0; }
WEAK long inert_stub_27() asm("_ZN8CVehicle14GetTowHitchPosER7CVectorbPS_");
WEAK long inert_stub_27() { return 0; }
WEAK long inert_stub_28() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long inert_stub_28() { return 0; }
WEAK long inert_stub_29() asm("_ZN8CVehicle23AddMovingCollisionSpeedER7CVector");
WEAK long inert_stub_29() { return 0; }
WEAK long inert_stub_30() asm("_ZN8CVehicle25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long inert_stub_30() { return 0; }
WEAK long inert_stub_31() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long inert_stub_31() { return 0; }
WEAK long inert_stub_32() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long inert_stub_32() { return 0; }
WEAK long inert_stub_33() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long inert_stub_33() { return 0; }
WEAK long inert_stub_34() asm("_ZN8CVehicle4LoadEv");
WEAK long inert_stub_34() { return 0; }
WEAK long inert_stub_35() asm("_ZN8CVehicle4SaveEv");
WEAK long inert_stub_35() { return 0; }
WEAK long inert_stub_36() asm("_ZN8CVehicle8OpenDoorEP4CPedi6eDoorsfb");
WEAK long inert_stub_36() { return 0; }
WEAK long inert_stub_37() asm("_ZN8CVehicledlEPv");
WEAK long inert_stub_37() { return 0; }
WEAK long inert_stub_38() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long inert_stub_38() { return 0; }
WEAK long inert_stub_39() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long inert_stub_39() { return 0; }
WEAK long inert_stub_40() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long inert_stub_40() { return 0; }
WEAK long inert_stub_41() asm("_ZN9CPhysical3AddEv");
WEAK long inert_stub_41() { return 0; }
WEAK long inert_stub_42() asm("_ZN9CPhysical6RemoveEv");
WEAK long inert_stub_42() { return 0; }
WEAK long inert_stub_43() asm("_ZNK5CBike11IsDoorReadyE6eDoors");
WEAK long inert_stub_43() { return 0; }
WEAK long inert_stub_44() asm("_ZNK5CBike11IsDoorReadyEj");
WEAK long inert_stub_44() { return 0; }
WEAK long inert_stub_45() asm("_ZNK5CBike12IsDoorClosedE6eDoors");
WEAK long inert_stub_45() { return 0; }
WEAK long inert_stub_46() asm("_ZNK5CBike12IsDoorClosedEj");
WEAK long inert_stub_46() { return 0; }
WEAK long inert_stub_47() asm("_ZNK5CBike13IsDoorMissingE6eDoors");
WEAK long inert_stub_47() { return 0; }
WEAK long inert_stub_48() asm("_ZNK5CBike13IsDoorMissingEj");
WEAK long inert_stub_48() { return 0; }
WEAK long inert_stub_49() asm("_ZNK5CBike15IsDoorFullyOpenE6eDoors");
WEAK long inert_stub_49() { return 0; }
WEAK long inert_stub_50() asm("_ZNK5CBike15IsDoorFullyOpenEj");
WEAK long inert_stub_50() { return 0; }
WEAK long inert_stub_51() asm("_ZNK5CBike18GetHeightAboveRoadEv");
WEAK long inert_stub_51() { return 0; }
WEAK long inert_stub_52() asm("_ZNK5CBike18IsComponentPresentEi");
WEAK long inert_stub_52() { return 0; }
WEAK long inert_stub_53() asm("_ZNK8CVehicle12IsOpenTopCarEv");
WEAK long inert_stub_53() { return 0; }
WEAK long inert_stub_54() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long inert_stub_54() { return 0; }
WEAK long inert_stub_55() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long inert_stub_55() { return 0; }
WEAK long inert_stub_56() asm("_ZNK8CVehicle22GetDooorAngleOpenRatioE6eDoors");
WEAK long inert_stub_56() { return 0; }
WEAK long inert_stub_57() asm("_ZNK8CVehicle22GetDooorAngleOpenRatioEj");
WEAK long inert_stub_57() { return 0; }
WEAK long inert_stub_58() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long inert_stub_58() { return 0; }

// --- Fixture ---
extern char bmxVtable[] asm("_ZTV4CBmx");
alignas(16) static char bmxBuf[sizeof(CBmx)];
alignas(16) static char pedBuf[0x988];
alignas(16) static char playerDataBuf[0x40];
alignas(16) static char padBuf[sizeof(CPad)];
alignas(16) static char assocBuf[sizeof(CAnimBlendAssociation)];
alignas(16) static char assoc2Buf[sizeof(CAnimBlendAssociation)];
alignas(16) static char hierarchyBuf[0x40];
static CMatrix mat;
static tHandlingData handling;
static tBikeHandlingData bikeHandling;
static CBmx* bmx = reinterpret_cast<CBmx*>(bmxBuf);
static CPed* ped = reinterpret_cast<CPed*>(pedBuf);
static CAnimBlendAssociation* assoc =
    reinterpret_cast<CAnimBlendAssociation*>(assocBuf);
static CAnimBlendAssociation* assoc2 =
    reinterpret_cast<CAnimBlendAssociation*>(assoc2Buf);

static void ResetAssoc(CAnimBlendAssociation* a, float blend,
                       float currentTime, float totalTime) {
    std::memset(static_cast<void*>(a), 0, sizeof(CAnimBlendAssociation));
    std::memset(hierarchyBuf, 0, sizeof(hierarchyBuf));
    At<float>(hierarchyBuf, 0x18) = totalTime;
    a->m_pAnimBlendHierarchy =
        reinterpret_cast<CAnimBlendHierarchy*>(hierarchyBuf);
    a->m_fBlendAmount = blend;
    a->m_fCurrentTime = currentTime;
}

static void Reset() {
    std::memset(bmxBuf, 0, sizeof(bmxBuf));
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(playerDataBuf, 0, sizeof(playerDataBuf));
    std::memset(padBuf, 0, sizeof(padBuf));
    std::memset(static_cast<void*>(&handling), 0, sizeof(handling));
    std::memset(&bikeHandling, 0, sizeof(bikeHandling));
    std::memset(cfgAssocById, 0, sizeof(cfgAssocById));
    *reinterpret_cast<void**>(bmxBuf) = bmxVtable + 16;
    mat = CMatrix();
    mat.xx = mat.yy = mat.zz = 1.0f;
    bmx->m_pMat = &mat;
    bmx->pHandling = &handling;
    bmx->pBikeHandling = &bikeHandling;
    bmx->m_nModelIndex = 481;
    bmx->m_info.nType = 2;
    bmx->m_info.nStatus = 0;
    bmx->RideAnimData.m_animGroup = 7;
    bmx->m_fMass = 100.0f;
    bmx->m_fTurnMass = 50.0f;
    ped->m_pRwObject =
        reinterpret_cast<RwObject*>(pedBuf + 0x800);
    At<void*>(ped, 0x540) = playerDataBuf;
    cfgPad = padBuf;
    cfgPlayerPed = pedBuf;
    cfgBlendAssoc = assoc2Buf;
    cfgIsPlayer = true;
    cfgBunnyHop = cfgBunnyHopDown = false;
    cfgAccelerate = cfgSteering = 0;
    cfgFatMuscle = 1.0f;
    cfgControlSprint = cfgSprintResults = 0.0f;
    CTimer::ms_fTimeStep = 1.0f;
    ResetAssoc(assoc, 0.0f, 0.0f, 2.0f);
    ResetAssoc(assoc2, 0.0f, 0.0f, 2.0f);
}

int main() {
    // Small virtuals + GetFrameOffset.
    Reset();
    CHECK(bmx->FindWheelWidth(false) == 0.07f);
    CHECK(bmx->FindWheelWidth(true) == 0.07f);
    CHECK(!bmx->SetUpWheelColModel(nullptr));
    CHECK(!bmx->BurstTyre(0, true));
    bmx->BlowUpCar(nullptr, 0);
    bmx->m_aWheelSuspensionHeights[0] = 0.5f;
    bmx->m_aWheelOrigHeights[0] = 0.1f;
    bmx->m_aWheelSuspensionHeights[1] = 0.3f;
    bmx->m_aWheelOrigHeights[1] = 0.1f;
    bmx->m_fMidWheelFracY = 0.25f;
    bmx->m_fMidWheelDistY = 2.0f;
    float offset = 0.0f, angle = 0.0f;
    bmx->GetFrameOffset(offset, angle);
    CHECK(Near(offset, 0.4f - 0.1f + 0.05f));
    CHECK(Near(angle, std::atan2(0.2f, 2.0f)));

    // Ctor/dtor (CBike ctor stubbed inert, nodes preset).
    {
        Reset();
        alignas(16) static char frameFront[sizeof(RwFrame)];
        alignas(16) static char frameRear[sizeof(RwFrame)];
        alignas(16) static char modelInfoBuf[0x200];
        static void* fakeVtable[32];
        std::memset(frameFront, 0, sizeof(frameFront));
        std::memset(frameRear, 0, sizeof(frameRear));
        std::memset(modelInfoBuf, 0, sizeof(modelInfoBuf));
        auto* front = reinterpret_cast<RwFrame*>(frameFront);
        auto* rear = reinterpret_cast<RwFrame*>(frameRear);
        front->modelling.pos.y = 1.0f;
        rear->modelling.pos.y = -1.0f;
        bmx->m_aBikeNodes[BIKE_WHEEL_FRONT] = front;
        bmx->m_aBikeNodes[BIKE_WHEEL_REAR] = rear;
        auto retThree = []() -> long { return 3; };
        for (auto& slot : fakeVtable)
            slot = reinterpret_cast<void*>(+retThree);
        *reinterpret_cast<void**>(modelInfoBuf) = fakeVtable;
        CModelInfo::ms_modelInfoPtrs[481] =
            reinterpret_cast<CBaseModelInfo*>(modelInfoBuf);
        CAnimManager::ms_aAnimBlocks[3].m_firstAssocGroup = 8;
        cntBikeCtor = cntBikeDtor = cntAudioTerminate = 0;
        CBmx* made = ::new (bmxBuf) CBmx(481, 1);
        CHECK(cntBikeCtor == 1);
        CHECK(made->m_vehicleType == 10);
        CHECK(made->RideAnimData.m_animGroup == 8);
        CHECK(made->m_fControlJump == 0.0f);
        CHECK(!made->m_bIsFreewheeling);
        CHECK(Near(made->m_fMidWheelDistY, 2.0f));
        CHECK(Near(made->m_fMidWheelFracY, 0.5f));
        made->~CBmx();
        CHECK(cntAudioTerminate == 1);
        CHECK(cntBikeDtor == 1);
    }

    // LaunchBunnyHopCB.
    Reset();
    cntMoveForce = cntTurnForce = 0;
    CBmx::LaunchBunnyHopCB(nullptr, bmx);
    CHECK(cntMoveForce == 0); // no wheel contact counts
    bmx->m_aWheelCounts[0] = 1.0f;
    bmx->m_aWheelCounts[2] = 1.0f;
    bmx->m_fControlJump = 25.0f;
    cfgFatMuscle = 1.5f;
    CBmx::LaunchBunnyHopCB(nullptr, bmx);
    CHECK(cntMoveForce == 1 && cntTurnForce == 1);
    CHECK(Near(lastMoveForce.z, 2.0f * 1.5f * 0.06f * 100.0f));
    CHECK(Near(lastTurnForce.z, 2.0f * 1.5f * 0.01f * 50.0f));
    CHECK(Near(lastTurnPoint.y, 1.0f));

    // ProcessControl sprint lean.
    Reset();
    bmx->pDriver = ped;
    ResetAssoc(assoc, 0.5f, 1.0f, 2.0f);
    cfgAssocById[208] = assocBuf;
    cntBikeProcessControl = 0;
    bmx->ProcessControl();
    CHECK(cntBikeProcessControl == 1);
    CHECK(Near(bmx->m_fSprintLeanAngle, -0.5f * 0.3f));

    // ProcessBunnyHop: non-player blend-out.
    Reset();
    bmx->pDriver = ped;
    cfgIsPlayer = false;
    ResetAssoc(assoc, 0.5f, 0.0f, 2.0f);
    cfgAssocById[206] = assocBuf;
    bmx->ProcessBunnyHop();
    CHECK(assoc->m_fBlendDelta == -8.0f);
    CHECK(assoc->IsFlagSet(5));

    // ProcessBunnyHop: charging then release.
    Reset();
    bmx->pDriver = ped;
    bmx->m_fControlJump = 10.0f;
    cfgBunnyHopDown = true;
    ResetAssoc(assoc, 0.6f, 0.1f, 2.0f);
    cfgAssocById[206] = assocBuf;
    cntSetCurrentTime = 0;
    bmx->ProcessBunnyHop();
    CHECK(Near(bmx->m_fControlJump, 11.0f));
    CHECK(cntSetCurrentTime == 1);
    CHECK(Near(lastSetCurrentTime, 11.0f * 0.2f / 25.0f));
    cfgBunnyHopDown = false;
    bmx->m_fGasPedal = 1.0f;
    bmx->m_aWheelRatios[0] = 0.5f;
    At<float>(playerDataBuf, 0x28) = 3.0f;
    lastFinishCb = nullptr;
    bmx->ProcessBunnyHop();
    CHECK(assoc->m_fSpeed == 1.5f);
    CHECK(assoc->IsFlagSet(1));
    CHECK(lastFinishCb ==
          reinterpret_cast<void*>(&CBmx::LaunchBunnyHopCB));
    CHECK(lastFinishData == bmx);
    CHECK(bmx->m_fGasPedal == 0.0f);
    CHECK(At<float>(playerDataBuf, 0x28) == 0.0f);
    CHECK(bmx->m_bIsFreewheeling);

    // ProcessBunnyHop: controls disabled cancels.
    Reset();
    bmx->pDriver = ped;
    bmx->m_fControlJump = 10.0f;
    cfgBunnyHop = true;
    reinterpret_cast<CPad*>(padBuf)->DisablePlayerControls = 1;
    ResetAssoc(assoc, 0.5f, 0.0f, 2.0f);
    cfgAssocById[206] = assocBuf;
    bmx->ProcessBunnyHop();
    CHECK(bmx->m_fControlJump == 0.0f);
    CHECK(assoc->m_fBlendDelta == -8.0f);

    // ProcessAI case 5 and 9.
    Reset();
    bmx->m_info.nStatus = 5;
    uint32 extra = 0;
    CHECK(bmx->ProcessAI(extra));
    CHECK(bmx->m_fBrakePedal == 0.05f);
    CHECK(bmx->m_nVehicleFlags.bIsHandbrakeOn);
    Reset();
    bmx->m_info.nStatus = 9;
    extra = 0;
    CHECK(bmx->ProcessAI(extra));
    CHECK(extra == 2);
    CHECK(bmx->m_fBrakePedal == 1.0f); // stationary
    bmx->m_vecMoveSpeed = CVector(1.0f, 0.0f, 0.0f);
    CHECK(bmx->ProcessAI(extra));
    CHECK(bmx->m_fBrakePedal == 0.0f);
    CHECK(!bmx->m_nVehicleFlags.bIsHandbrakeOn);

    // ProcessAI case 1 tail: driver lean assoc freewheels.
    Reset();
    bmx->m_info.nStatus = 1;
    bmx->pDriver = ped;
    bmx->m_fGasPedal = 1.0f;
    bmx->m_aWheelRatios[1] = 0.5f;
    ResetAssoc(assoc, 0.6f, 0.0f, 2.0f);
    cfgAssocById[199] = assocBuf;
    extra = 0;
    CHECK(bmx->ProcessAI(extra));
    CHECK(extra == 2);
    CHECK(bmx->m_fGasPedal == 0.0f);
    CHECK(bmx->m_bIsFreewheeling);

    // ProcessAI default status, no driver: pedaling force.
    Reset();
    bmx->m_info.nStatus = 6;
    bmx->m_fControlPedaling = 6.0f;
    bmx->m_aWheelRatios[2] = 0.5f;
    At<float>(&handling, 0x88) = 1.0f;
    cntMoveForce = 0;
    extra = 0;
    CHECK(bmx->ProcessAI(extra));
    CHECK(cntMoveForce == 1);
    // force = clamp(2.4 - 0) = 2, fat/muscle 1 (status 6
    // info byte > 7, cheat flag clear): 1 * 2*0.25*100*0.008
    CHECK(Near(lastMoveForce.y, 0.4f));

    // ProcessAI case 2 (on rails).
    Reset();
    bmx->m_info.nStatus = 2;
    alignas(16) static char modelInfoBuf2[0x200];
    std::memset(modelInfoBuf2, 0, sizeof(modelInfoBuf2));
    auto* mi2 =
        reinterpret_cast<CVehicleModelInfo*>(modelInfoBuf2);
    mi2->m_wheelScale = 0.6f;
    mi2->m_wheelScaleRear = 0.8f;
    CModelInfo::ms_modelInfoPtrs[481] =
        reinterpret_cast<CBaseModelInfo*>(modelInfoBuf2);
    extra = 0;
    CHECK(bmx->ProcessAI(extra));
    CHECK(bmx->nNoOfContactWheels == 2);
    CHECK(Near(bmx->m_aWheelPitchAngles[0], 0.5f));
    CHECK(Near(bmx->m_aWheelPitchAngles[1], 0.5f));

    // ProcessAI case 0 (player, quiet path).
    Reset();
    bmx->pDriver = ped;
    for (int i = 0; i < 4; ++i)
        bmx->m_aWheelRatios[i] = 1.0f;
    cntStatsCycling = 0;
    cntPrune = cntDriveBy = cntSoftGround = 0;
    extra = 0;
    CHECK(bmx->ProcessAI(extra));
    CHECK(extra == 2);
    CHECK(cntPrune == 1 && cntDriveBy == 1 && cntSoftGround == 1);
    CHECK(cntStatsCycling == 1);
    CHECK(bmx->m_fControlPedaling == 0.0f);

    // ProcessDrivingAnims: bunny-hop assoc blends crank.
    Reset();
    bmx->m_fCrankAngle = 1.0f;
    ResetAssoc(assoc, 0.5f, 0.0f, 2.0f);
    cfgAssocById[206] = assocBuf;
    bmx->ProcessDrivingAnims(ped, 0);
    CHECK(Near(bmx->m_fCrankAngle, 0.5f + 0.5f * 1.5707964f));
    CHECK(Near(bmx->m_fPedalAngleL, -bmx->m_fCrankAngle));
    CHECK(bmx->m_nFixLeftHand == 1 && bmx->m_nFixRightHand == 1);

    // ProcessDrivingAnims: not pedaling, blend out + wheelie.
    Reset();
    ResetAssoc(assoc, 0.5f, 1.0f, 2.0f);
    cfgAssocById[207] = assocBuf;
    bmx->m_aWheelCounts[2] = 1.0f;
    mat.zy = 0.4f;
    bikeHandling.fWheelieBalancePoint = 0.5f;
    bmx->ProcessDrivingAnims(ped, 0);
    CHECK(assoc->m_fBlendDelta == -8.0f);
    CHECK(Near(bmx->m_fCrankAngle,
               -3.1415927f * std::pow(0.97f, 1.0f)));
    CHECK(bmx->m_nBikeFlags.bWheelieForCamera);

    // PreRender.
    {
        Reset();
        alignas(16) static char colModelBuf[sizeof(CColModel)];
        alignas(16) static char colDataBuf[sizeof(CCollisionData)];
        alignas(16) static char linesBuf[4 * sizeof(CColLine)];
        CColLine* lines = reinterpret_cast<CColLine*>(linesBuf);
        alignas(16) static char frames[10][sizeof(RwFrame)];
        std::memset(colModelBuf, 0, sizeof(colModelBuf));
        std::memset(colDataBuf, 0, sizeof(colDataBuf));
        std::memset(linesBuf, 0, sizeof(linesBuf));
        std::memset(frames, 0, sizeof(frames));
        auto* colModel =
            reinterpret_cast<CColModel*>(colModelBuf);
        auto* colData =
            reinterpret_cast<CCollisionData*>(colDataBuf);
        colModel->m_pColData = colData;
        colData->m_pLineArray = lines;
        lines[0].m_vecStart.z = 0.2f;
        lines[2].m_vecStart.z = 0.2f;
        cfgColModel = colModelBuf;
        alignas(16) static char modelInfoBuf3[0x200];
        std::memset(modelInfoBuf3, 0, sizeof(modelInfoBuf3));
        auto* mi3 =
            reinterpret_cast<CVehicleModelInfo*>(modelInfoBuf3);
        mi3->m_wheelScale = 0.6f;
        mi3->m_wheelScaleRear = 0.8f;
        mi3->m_steerAngle = 30.0f;
        CModelInfo::ms_modelInfoPtrs[481] =
            reinterpret_cast<CBaseModelInfo*>(modelInfoBuf3);
        for (int i = 0; i < 10; ++i)
            bmx->m_aBikeNodes[i] =
                reinterpret_cast<RwFrame*>(frames[i]);
        bmx->m_nVehicleFlags.bVehicleColProcessed = true;
        for (int i = 0; i < 4; ++i) {
            bmx->m_aWheelRatios[i] = 0.5f;
            bmx->m_aRatioHistory[i] = 0.5f;
            bmx->m_fSuspensionLength[i] = 0.4f;
            bmx->m_fLineLength[i] = 0.8f;
        }
        bmx->m_aWheelCounts[0] = 1.0f;
        cntVehiclePreRender = cntLeanMatrix = cntShadow = 0;
        cntParticles = 0;
        bmx->PreRender();
        CHECK(cntVehiclePreRender == 1);
        CHECK(cntLeanMatrix == 1);
        CHECK(cntShadow == 1);
        CHECK(cntParticles == 2);
        CHECK(lastParticleFlags[0] == 6); // 4 | skidmark bit
        CHECK(lastParticleFlags[1] == 2);
        // base=0.5, t=0, target=startZ=0.2, height 0 -> 0.15
        CHECK(Near(bmx->m_aWheelSuspensionHeights[0], 0.15f));
        CHECK(Near(bmx->m_aWheelPitchAngles[0], 0.5f));
        CHECK(!bmx->m_bLeanMatrix);
    }

    std::printf("test_bmx: all checks passed\n");
    return 0;
}
