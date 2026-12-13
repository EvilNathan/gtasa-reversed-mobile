// Weak host-test stubs for externals CCollision (Collision.cpp)
// references but whose owning classes are not reversed yet. Weak so
// a test that needs real behaviour (its own strong definition, e.g.
// test_collision's surface filters or test_col_accel's TheCamera)
// wins; tests that merely link Collision.o through ColModel.o get
// inert defaults instead of copy-pasting stub blocks. Addresses of
// the originals are in Collision.h. Host only; never in gtarev.
#include <cstdint>

#define WEAK __attribute__((weak))

struct Vec3 {
    float x, y, z;
};

// Storage globals (sizes: sector arrays TERAMATI from Collision.h;
// TheCamera/g_surfaceInfos padded, real layout not yet reversed).
WEAK alignas(16) char stub_TheCamera[0x200] asm("TheCamera");
WEAK alignas(16) char stub_g_surfaceInfos[0x100] asm("g_surfaceInfos");
WEAK alignas(16) char stub_ms_aSectors[120 * 120 * 0x10]
    asm("_ZN6CWorld11ms_aSectorsE");
WEAK alignas(16) char stub_ms_aRepeatSectors[16 * 16 * 0x18]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
WEAK void* stub_pIgnoreEntity asm("_ZN6CWorld13pIgnoreEntityE");
WEAK uint16_t stub_ms_nCurrentScanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE");
WEAK void* stub_ms_modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

WEAK void* stub_FindPlayerPed(int) asm("_Z13FindPlayerPedi");
WEAK void* stub_FindPlayerPed(int) { return nullptr; }
WEAK void* stub_FindPlayerVehicle(int, bool) asm("_Z17FindPlayerVehicleib");
WEAK void* stub_FindPlayerVehicle(int, bool) { return nullptr; }
WEAK void* stub_FindPlayerSpeed(int) asm("_Z15FindPlayerSpeedi");
WEAK void* stub_FindPlayerSpeed(int) {
    static Vec3 speed{};
    return &speed;
}
WEAK float stub_GetNearestDistance(void*)
    asm("_Z45GetNearestDistanceOfPedSphereToCameraNearClipP4CPed");
WEAK float stub_GetNearestDistance(void*) { return 1.0f; }

// CrossProduct is the standard a x b (TERAMATI 0x538EC4; an earlier
// batch misread fnmsub as sign-flipped, corrected 2026-12-13).
WEAK Vec3 stub_CrossProduct(const Vec3&, const Vec3&)
    asm("_Z12CrossProductRK7CVectorS1_");
WEAK Vec3 stub_CrossProduct(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x};
}

WEAK void stub_AllocateMatrix(void*) asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK void stub_AllocateMatrix(void*) {}
WEAK void stub_LoadAllRequestedModels(bool)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
WEAK void stub_LoadAllRequestedModels(bool) {}
WEAK bool stub_IsSeeThrough(void*, unsigned)
    asm("_ZN14SurfaceInfos_c12IsSeeThroughEj");
WEAK bool stub_IsSeeThrough(void*, unsigned) { return false; }
WEAK bool stub_IsShootThrough(void*, unsigned)
    asm("_ZN14SurfaceInfos_c14IsShootThroughEj");
WEAK bool stub_IsShootThrough(void*, unsigned) { return false; }
WEAK void* stub_GetCameraAvoidVehicle(void*)
    asm("_ZN20CTaskComplexEnterCar21GetCameraAvoidVehicleEv");
WEAK void* stub_GetCameraAvoidVehicle(void*) { return nullptr; }
WEAK void stub_ClearScanCodes() asm("_ZN6CWorld14ClearScanCodesEv");
WEAK void stub_ClearScanCodes() {}
WEAK bool stub_CameraToIgnoreThisObject(void*)
    asm("_ZN6CWorld24CameraToIgnoreThisObjectEP7CEntity");
WEAK bool stub_CameraToIgnoreThisObject(void*) { return false; }
WEAK bool stub_IsExtraEntityToIgnore(void*, void*)
    asm("_ZN7CCamera21IsExtraEntityToIgnoreEP7CEntity");
WEAK bool stub_IsExtraEntityToIgnore(void*, void*) { return false; }
WEAK void* stub_GetColModel(void*) asm("_ZN7CEntity11GetColModelEv");
WEAK void* stub_GetColModel(void*) {
    alignas(16) static char model[0x100];
    return model;
}
WEAK void stub_RegisterReference(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stub_RegisterReference(void*, void**) {}
WEAK void stub_CleanUpOldReference(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void stub_CleanUpOldReference(void*, void**) {}
WEAK bool stub_DoesNotCollideWithFlyers(void*)
    asm("_ZN7CEntity24DoesNotCollideWithFlyersEv");
WEAK bool stub_DoesNotCollideWithFlyers(void*) { return false; }
WEAK Vec3 stub_GetBoundCentre(const void*)
    asm("_ZNK7CEntity14GetBoundCentreEv");
WEAK Vec3 stub_GetBoundCentre(const void*) { return Vec3{}; }
WEAK bool stub_IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool stub_IsPlayer(const void*) { return false; }
WEAK void stub_UpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK void stub_UpdateMatrix(const void*, void*) {}
WEAK void* stub_FindActiveTaskByType(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
WEAK void* stub_FindActiveTaskByType(const void*, int) { return nullptr; }
WEAK void* stub_GetTaskHold(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
WEAK void* stub_GetTaskHold(const void*, bool) { return nullptr; }
WEAK void stub_ColStoreInitialise() asm("_ZN9CColStore10InitialiseEv");
WEAK void stub_ColStoreInitialise() {}
WEAK void stub_ColStoreShutdown() asm("_ZN9CColStore8ShutdownEv");
WEAK void stub_ColStoreShutdown() {}
// CVector by value is three floats in registers on both host ABIs.
WEAK void stub_ColStoreLoadCollision(float, float, float, bool)
    asm("_ZN9CColStore13LoadCollisionE7CVectorb");
WEAK void stub_ColStoreLoadCollision(float, float, float, bool) {}
WEAK void* stub_RwMatrixUpdate(void*) asm("_Z14RwMatrixUpdateP11RwMatrixTag");
WEAK void* stub_RwMatrixUpdate(void* m) { return m; }
WEAK int stub_RwMatrixDestroy(void*) asm("_Z15RwMatrixDestroyP11RwMatrixTag");
WEAK int stub_RwMatrixDestroy(void*) { return 1; }
WEAK double stub_OS_TimeAccurate() asm("_Z15OS_TimeAccuratev");
WEAK double stub_OS_TimeAccurate() { return 0.0; }
