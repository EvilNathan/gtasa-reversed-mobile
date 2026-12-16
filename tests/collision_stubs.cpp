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

// Externals CModelInfo (ModelInfo.cpp) references; weak for the
// same reason as above (tests with real behaviour define strong).
WEAK int stub_OS_FileRead(void*, void*, int) asm("_Z11OS_FileReadPvS_i");
WEAK int stub_OS_FileRead(void*, void*, int) { return 0; }
WEAK int stub_RwTextureDestroy(void*) asm("_Z16RwTextureDestroyP9RwTexture");
WEAK int stub_RwTextureDestroy(void*) { return 1; }
WEAK void stub_RpAtomicDestroy(void*) asm("_Z15RpAtomicDestroyP8RpAtomic");
WEAK void stub_RpAtomicDestroy(void*) {}
WEAK void* stub_RpAtomicSetFrame(void*, void*)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
WEAK void* stub_RpAtomicSetFrame(void* a, void*) { return a; }
WEAK void stub_RwFrameDestroy(void*) asm("_Z14RwFrameDestroyP7RwFrame");
WEAK void stub_RwFrameDestroy(void*) {}
WEAK unsigned long long stub_OpenFile(const char*, const char*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
WEAK unsigned long long stub_OpenFile(const char*, const char*) { return 0; }
WEAK unsigned long long stub_OpenFileForWriting(const char*)
    asm("_ZN8CFileMgr18OpenFileForWritingEPKc");
WEAK unsigned long long stub_OpenFileForWriting(const char*) { return 0; }
WEAK void stub_FileWrite(unsigned long long, char*, int)
    asm("_ZN8CFileMgr5WriteEyPci");
WEAK void stub_FileWrite(unsigned long long, char*, int) {}
WEAK void stub_CloseFile(unsigned long long)
    asm("_ZN8CFileMgr9CloseFileEy");
WEAK void stub_CloseFile(unsigned long long) {}
WEAK void* stub_MemoryMgrMalloc(unsigned long)
    asm("_ZN10CMemoryMgr6MallocEm");
WEAK void* stub_MemoryMgrMalloc(unsigned long size) {
    return __builtin_malloc(size);
}
WEAK void stub_MemoryMgrFree(void*) asm("_ZN10CMemoryMgr4FreeEPv");
WEAK void stub_MemoryMgrFree(void* ptr) { __builtin_free(ptr); }
// CTempColModels statics are CColModel objects (0x38) in ColStore.cpp;
// weak storage keeps ModelInfo.o from dragging ColStore.o into tests
// that do not exercise it.
WEAK alignas(16) char stub_ms_colModelBoot1[0x38]
    asm("_ZN14CTempColModels16ms_colModelBoot1E");
WEAK alignas(16) char stub_ms_colModelDoor1[0x38]
    asm("_ZN14CTempColModels16ms_colModelDoor1E");
WEAK alignas(16) char stub_ms_colModelPanel1[0x38]
    asm("_ZN14CTempColModels17ms_colModelPanel1E");
WEAK alignas(16) char stub_ms_colModelWheel1[0x38]
    asm("_ZN14CTempColModels17ms_colModelWheel1E");
WEAK alignas(16) char stub_ms_colModelBonnet1[0x38]
    asm("_ZN14CTempColModels18ms_colModelBonnet1E");
WEAK alignas(16) char stub_ms_colModelBumper1[0x38]
    asm("_ZN14CTempColModels18ms_colModelBumper1E");
WEAK alignas(16) char stub_ms_colModelBodyPart1[0x38]
    asm("_ZN14CTempColModels20ms_colModelBodyPart1E");
WEAK alignas(16) char stub_ms_colModelBodyPart2[0x38]
    asm("_ZN14CTempColModels20ms_colModelBodyPart2E");
WEAK void* stub_ms_pColModelPool asm("_ZN6CPools16ms_pColModelPoolE");
WEAK void* stub_MallocAlign(unsigned long, unsigned long)
    asm("_ZN10CMemoryMgr11MallocAlignEmm");
WEAK void* stub_MallocAlign(unsigned long size, unsigned long) {
    return __builtin_malloc(size);
}
WEAK void stub_FreeAlign(void*) asm("_ZN10CMemoryMgr9FreeAlignEPv");
WEAK void stub_FreeAlign(void* ptr) { __builtin_free(ptr); }
WEAK void* stub_MoveMemory(void*) asm("_ZN10CMemoryMgr10MoveMemoryEPv");
WEAK void* stub_MoveMemory(void* ptr) { return ptr; }
// Interim weak vtables/ctor for model-info classes whose workers
// are still running (CWeaponModelInfo/CPedModelInfo/
// CVehicleModelInfo); ModelInfo.cpp's static stores reference them.
// Remove when those classes land; strong definitions win meanwhile.
WEAK void stub_AtomicSetup(void*)
    asm("_ZN23CCustomBuildingRenderer11AtomicSetupEP8RpAtomic");
WEAK void stub_AtomicSetup(void*) {}
WEAK bool stub_IsCBPC(void*)
    asm("_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic");
WEAK bool stub_IsCBPC(void*) { return false; }
WEAK bool stub_IsCCPC(void*)
    asm("_ZN14CCarFXRenderer22IsCCPCPipelineAttachedEP8RpAtomic");
WEAK bool stub_IsCCPC(void*) { return false; }
WEAK void stub_SetCustomFX(void*, void*)
    asm("_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv");
WEAK void stub_SetCustomFX(void*, void*) {}
WEAK int stub_ClumpOffset asm("ClumpOffset");
WEAK void* stub_DefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
WEAK void* stub_DefaultAnimCB(void*, void*) { return nullptr; }
WEAK void stub_TxdAddRef(int) asm("_ZN9CTxdStore6AddRefEi");
WEAK void stub_TxdAddRef(int) {}
WEAK void stub_TxdRemoveRef(int) asm("_ZN9CTxdStore9RemoveRefEi");
WEAK void stub_TxdRemoveRef(int) {}
WEAK int stub_FindTxdSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
WEAK int stub_FindTxdSlot(const char*) { return -1; }
WEAK int stub_AddTxdSlot(const char*, const char*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
WEAK int stub_AddTxdSlot(const char*, const char*, bool) { return 0; }
WEAK void stub_TagSetupAtomic(void*) asm("_ZN11CTagManager11SetupAtomicEP8RpAtomic");
WEAK void stub_TagSetupAtomic(void*) {}
WEAK void stub_AddAnimBlockRef(int) asm("_ZN12CAnimManager15AddAnimBlockRefEi");
WEAK void stub_AddAnimBlockRef(int) {}
WEAK void stub_RemoveAnimBlockRef(int)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
WEAK void stub_RemoveAnimBlockRef(int) {}
WEAK int stub_g2dEffectPluginOffset asm("g2dEffectPluginOffset");
WEAK void* stub_Get2DEffectAtomic(void*) asm("_Z17Get2DEffectAtomicP7RpClump");
WEAK void* stub_Get2DEffectAtomic(void*) { return nullptr; }
WEAK void* stub_RwFrameCreate() asm("_Z13RwFrameCreatev");
WEAK void* stub_RwFrameCreate() { return nullptr; }
WEAK void* stub_RpAtomicClone(void*) asm("_Z13RpAtomicCloneP8RpAtomic");
WEAK void* stub_RpAtomicClone(void* a) { return a; }

// ---- generated weak externals -------------------------------------
// Every remaining undefined symbol of libgtarev.a (not-yet-reversed
// classes/RenderWare/platform) gets a weak inert stub so any test
// can link the whole dependency chain; a test that exercises one
// defines the strong version and wins. Regenerate by diffing
// `nm build-host/libgtarev.a` undefined vs defined when a batch
// adds new externals. Data stubs are 4 KiB zero storage.
WEAK alignas(16) char stub_ext_data_0[0x1000] asm("AudioEngine"); // AudioEngine
WEAK alignas(16) char stub_ext_data_1[0x1000] asm("FrontEndMenuManager"); // FrontEndMenuManager
WEAK alignas(16) char stub_ext_data_2[0x1000] asm("PC_Scratch"); // PC_Scratch
WEAK alignas(16) char stub_ext_data_3[0x1000] asm("RpSkinAtomicSetHAnimHierarchy"); // RpSkinAtomicSetHAnimHierarchy
WEAK alignas(16) char stub_ext_data_4[0x1000] asm("RpSkinGeometryGetSkin"); // RpSkinGeometryGetSkin
WEAK alignas(16) char stub_ext_data_5[0x1000] asm("RpSkinGetNumBones"); // RpSkinGetNumBones
WEAK alignas(16) char stub_ext_data_6[0x1000] asm("RpSkinGetVertexBoneWeights"); // RpSkinGetVertexBoneWeights
WEAK alignas(16) char stub_ext_data_7[0x1000] asm("RwEngineInstance"); // RwEngineInstance
WEAK alignas(16) char stub_ext_data_8[0x1000] asm("TheText"); // TheText
WEAK void* stub_ext_9(void*, void*, void*, void*, void*, void*) asm("_Z10TestMatrixP11RwMatrixTag"); // TestMatrix(RwMatrixTag*)
WEAK void* stub_ext_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_10(void*, void*, void*, void*, void*, void*) asm("_Z11RwV3dLengthPK5RwV3d"); // RwV3dLength(RwV3d const*)
WEAK void* stub_ext_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_11(void*, void*, void*, void*, void*, void*) asm("_Z12CheckForPumpv"); // CheckForPump()
WEAK void* stub_ext_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_12(void*, void*, void*, void*, void*, void*) asm("_Z12RpClumpCloneP7RpClump"); // RpClumpClone(RpClump*)
WEAK void* stub_ext_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_13(void*, void*, void*, void*, void*, void*) asm("_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv"); // RwStreamOpen(RwStreamType, RwStreamAccessType, void const*)
WEAK void* stub_ext_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_14(void*, void*, void*, void*, void*, void*) asm("_Z12RwStreamReadP8RwStreamPvj"); // RwStreamRead(RwStream*, void*, unsigned int)
WEAK void* stub_ext_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_15(void*, void*, void*, void*, void*, void*) asm("_Z12RwStreamSkipP8RwStreamj"); // RwStreamSkip(RwStream*, unsigned int)
WEAK void* stub_ext_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_16(void*, void*, void*, void*, void*, void*) asm("_Z13RsKeyToOSWKey10RsKeyCodes"); // RsKeyToOSWKey(RsKeyCodes)
WEAK void* stub_ext_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_17(void*, void*, void*, void*, void*, void*) asm("_Z13RwFrameGetLTMP7RwFrame"); // RwFrameGetLTM(RwFrame*)
WEAK void* stub_ext_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_18(void*, void*, void*, void*, void*, void*) asm("_Z13RwStreamCloseP8RwStreamPv"); // RwStreamClose(RwStream*, void*)
WEAK void* stub_ext_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_19(void*, void*, void*, void*, void*, void*) asm("_Z14GetFirstAtomicP7RpClump"); // GetFirstAtomic(RpClump*)
WEAK void* stub_ext_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_20(void*, void*, void*, void*, void*, void*) asm("_Z14RpClumpDestroyP7RpClump"); // RpClumpDestroy(RpClump*)
WEAK void* stub_ext_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_21(void*, void*, void*, void*, void*, void*) asm("_Z15FindPlayerCoorsi"); // FindPlayerCoors(int)
WEAK void* stub_ext_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_22(void*, void*, void*, void*, void*, void*) asm("_Z16GetFrameNodeNameP7RwFrame"); // GetFrameNodeName(RwFrame*)
WEAK void* stub_ext_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_23(void*, void*, void*, void*, void*, void*) asm("_Z16SetFrameNodeNameP7RwFramePKc"); // SetFrameNodeName(RwFrame*, char const*)
WEAK void* stub_ext_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_24(void*, void*, void*, void*, void*, void*) asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi"); // RpHAnimIDGetIndex(RpHAnimHierarchy*, int)
WEAK void* stub_ext_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_25(void*, void*, void*, void*, void*, void*) asm("_Z17RwStreamReadInt32P8RwStreamPij"); // RwStreamReadInt32(RwStream*, int*, unsigned int)
WEAK void* stub_ext_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_26(void*, void*, void*, void*, void*, void*) asm("_Z18RpHAnimKeyFrameAddPvS_S_"); // RpHAnimKeyFrameAdd(void*, void*, void*)
WEAK void* stub_ext_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_27(void*, void*, void*, void*, void*, void*) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey"); // LIB_KeyboardPressed(OSKeyboardKey)
WEAK void* stub_ext_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_28(void*, void*, void*, void*, void*, void*) asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_"); // RpClumpForAllAtomics(RpClump*, RpAtomic* (*)(RpAtomic*, void*), void*)
WEAK void* stub_ext_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_29(void*, void*, void*, void*, void*, void*) asm("_Z20RpHAnimKeyFrameBlendPvS_S_f"); // RpHAnimKeyFrameBlend(void*, void*, void*, float)
WEAK void* stub_ext_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_30(void*, void*, void*, void*, void*, void*) asm("_Z20RwFrameUpdateObjectsP7RwFrame"); // RwFrameUpdateObjects(RwFrame*)
WEAK void* stub_ext_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_31(void*, void*, void*, void*, void*, void*) asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag"); // RwV3dTransformPoints(RwV3d*, RwV3d const*, int, RwMatrixTag const*)
WEAK void* stub_ext_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_32(void*, void*, void*, void*, void*, void*) asm("_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE"); // RpClumpRegisterPlugin(int, unsigned int, void* (*)(void*, int, int), void* (*)(void*, int, int), void* (*)(void*, void const*, int, int))
WEAK void* stub_ext_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_33(void*, void*, void*, void*, void*, void*) asm("_Z21RtAnimAnimationCreateiiif"); // RtAnimAnimationCreate(int, int, int, float)
WEAK void* stub_ext_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_34(void*, void*, void*, void*, void*, void*) asm("_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_"); // RwFrameForAllChildren(RwFrame*, RwFrame* (*)(RwFrame*, void*), void*)
WEAK void* stub_ext_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_35(void*, void*, void*, void*, void*, void*) asm("_Z23RpHAnimKeyFrameMulRecipPvS_"); // RpHAnimKeyFrameMulRecip(void*, void*)
WEAK void* stub_ext_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_36(void*, void*, void*, void*, void*, void*) asm("_Z25GetAnimHierarchyFromClumpP7RpClump"); // GetAnimHierarchyFromClump(RpClump*)
WEAK void* stub_ext_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_37(void*, void*, void*, void*, void*, void*) asm("_Z25GetAnimHierarchyFromFrameP7RwFrame"); // GetAnimHierarchyFromFrame(RwFrame*)
WEAK void* stub_ext_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_38(void*, void*, void*, void*, void*, void*) asm("_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation"); // RpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*)
WEAK void* stub_ext_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_39(void*, void*, void*, void*, void*, void*) asm("_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv"); // AtomicRemoveAnimFromSkinCB(RpAtomic*, void*)
WEAK void* stub_ext_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_40(void*, void*, void*, void*, void*, void*) asm("_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream"); // RpHAnimKeyFrameStreamWrite(RtAnimAnimation const*, RwStream*)
WEAK void* stub_ext_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_41(void*, void*, void*, void*, void*, void*) asm("_Z27RpClumpRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE"); // RpClumpRegisterPluginStream(unsigned int, RwStream* (*)(RwStream*, int, void*, int, int), RwStream* (*)(RwStream*, int, void const*, int, int), int (*)(void const*, int, int))
WEAK void* stub_ext_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_42(void*, void*, void*, void*, void*, void*) asm("_Z27SkinGetBonePositionsToTableP7RpClumpP5RwV3d"); // SkinGetBonePositionsToTable(RpClump*, RwV3d*)
WEAK void* stub_ext_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_43(void*, void*, void*, void*, void*, void*) asm("_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation"); // RpHAnimKeyFrameStreamGetSize(RtAnimAnimation const*)
WEAK void* stub_ext_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_44(void*, void*, void*, void*, void*, void*) asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump"); // GetAnimHierarchyFromSkinClump(RpClump*)
WEAK void* stub_ext_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_45(void*, void*, void*, void*, void*, void*) asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy"); // RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*)
WEAK void* stub_ext_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_46(void*, void*, void*, void*, void*, void*) asm("_Z32RtAnimInterpolatorSetCurrentAnimP18RtAnimInterpolatorP15RtAnimAnimation"); // RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator*, RtAnimAnimation*)
WEAK void* stub_ext_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_47(void*, void*, void*, void*, void*, void*) asm("_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo"); // RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo*)
WEAK void* stub_ext_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_48(void*, void*, void*, void*, void*, void*) asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic"); // _rpAtomicResyncInterpolatedSphere(RpAtomic*)
WEAK void* stub_ext_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_49(void*, void*, void*, void*, void*, void*) asm("_Z9OS_TimeMSv"); // OS_TimeMS()
WEAK void* stub_ext_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_50(void*, void*, void*, void*, void*, void*) asm("_ZN10CDirectory11ReadDirFileEPKc"); // CDirectory::ReadDirFile(char const*)
WEAK void* stub_ext_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_51(void*, void*, void*, void*, void*, void*) asm("_ZN10CDirectory8FindItemEPKcRjS2_"); // CDirectory::FindItem(char const*, unsigned int&, unsigned int&)
WEAK void* stub_ext_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_52(void*, void*, void*, void*, void*, void*) asm("_ZN10CDirectoryC1Ei"); // CDirectory::CDirectory(int)
WEAK void* stub_ext_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_53(void*, void*, void*, void*, void*, void*) asm("_ZN10CDirectoryD1Ev"); // CDirectory::~CDirectory()
WEAK void* stub_ext_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_54(void*, void*, void*, void*, void*, void*) asm("_ZN10CMemoryMgr14LockScratchPadEv"); // CMemoryMgr::LockScratchPad()
WEAK void* stub_ext_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_55(void*, void*, void*, void*, void*, void*) asm("_ZN10CMemoryMgr17ReleaseScratchPadEv"); // CMemoryMgr::ReleaseScratchPad()
WEAK void* stub_ext_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_56(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed17ResetSprintEnergyEv"); // CPlayerPed::ResetSprintEnergy()
WEAK void* stub_ext_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_57(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming11RemoveModelEi"); // CStreaming::RemoveModel(int)
WEAK void* stub_ext_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_58(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming12MakeSpaceForEi"); // CStreaming::MakeSpaceFor(int)
WEAK void* stub_ext_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_59(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming12RequestModelEii"); // CStreaming::RequestModel(int, int)
WEAK void* stub_ext_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_60(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15LoadInitialPedsEv"); // CStreaming::LoadInitialPeds()
WEAK void* stub_ext_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_61(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16ForceLayerToReadEi"); // CStreaming::ForceLayerToRead(int)
WEAK void* stub_ext_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_62(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16StreamZoneModelsERK7CVector"); // CStreaming::StreamZoneModels(CVector const&)
WEAK void* stub_ext_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_63[0x1000] asm("_ZN10CStreaming16ms_aInfoForModelE"); // CStreaming::ms_aInfoForModel
WEAK void* stub_ext_64(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18LoadInitialWeaponsEv"); // CStreaming::LoadInitialWeapons()
WEAK void* stub_ext_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_65(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19RemoveLoadedVehicleEv"); // CStreaming::RemoveLoadedVehicle()
WEAK void* stub_ext_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_66(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19RequestSpecialModelEiPKci"); // CStreaming::RequestSpecialModel(int, char const*, int)
WEAK void* stub_ext_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_67(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19SetModelIsDeletableEi"); // CStreaming::SetModelIsDeletable(int)
WEAK void* stub_ext_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_68[0x1000] asm("_ZN10CStreaming19ms_disableStreamingE"); // CStreaming::ms_disableStreaming
WEAK void* stub_ext_69(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22SetModelTxdIsDeletableEi"); // CStreaming::SetModelTxdIsDeletable(int)
WEAK void* stub_ext_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_70(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24IHaveUsedStreamingMemoryEv"); // CStreaming::IHaveUsedStreamingMemory()
WEAK void* stub_ext_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_71(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24RemoveCurrentZonesModelsEv"); // CStreaming::RemoveCurrentZonesModels()
WEAK void* stub_ext_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_72(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming25ImGonnaUseStreamingMemoryEv"); // CStreaming::ImGonnaUseStreamingMemory()
WEAK void* stub_ext_72(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_73(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb"); // CStreaming::SetLoadVehiclesInLoadScene(bool)
WEAK void* stub_ext_73(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_74(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming28SetMissionDoesntRequireModelEi"); // CStreaming::SetMissionDoesntRequireModel(int)
WEAK void* stub_ext_74(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_75(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv"); // CStreaming::RemoveUnusedModelsInLoadedList()
WEAK void* stub_ext_75(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_76(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming9LoadSceneERK7CVector"); // CStreaming::LoadScene(CVector const&)
WEAK void* stub_ext_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_77[0x1000] asm("_ZN10CTimeCycle13m_ExtraColourE"); // CTimeCycle::m_ExtraColour
WEAK void* stub_ext_78(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle15StopExtraColourEb"); // CTimeCycle::StopExtraColour(bool)
WEAK void* stub_ext_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_79(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle16StartExtraColourEib"); // CTimeCycle::StartExtraColour(int, bool)
WEAK void* stub_ext_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_80[0x1000] asm("_ZN10CTimeCycle16m_bExtraColourOnE"); // CTimeCycle::m_bExtraColourOn
WEAK void* stub_ext_81(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c4PlayEv"); // FxSystem_c::Play()
WEAK void* stub_ext_81(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_82(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c4StopEv"); // FxSystem_c::Stop()
WEAK void* stub_ext_82(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_83(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader17LoadCollisionFileEPKch"); // CFileLoader::LoadCollisionFile(char const*, unsigned char)
WEAK void* stub_ext_83(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_84(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader17LoadCollisionFileEPhjh"); // CFileLoader::LoadCollisionFile(unsigned char*, unsigned int, unsigned char)
WEAK void* stub_ext_84(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_85(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc"); // CFileLoader::LoadCollisionModel(unsigned char*, CColModel&, char const*)
WEAK void* stub_ext_85(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_86(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc"); // CFileLoader::LoadCollisionModelVer2(unsigned char*, unsigned int, CColModel&, char const*)
WEAK void* stub_ext_86(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_87(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc"); // CFileLoader::LoadCollisionModelVer3(unsigned char*, unsigned int, CColModel&, char const*)
WEAK void* stub_ext_87(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_88(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader26LoadCollisionFileFirstTimeEPhjh"); // CFileLoader::LoadCollisionFileFirstTime(unsigned char*, unsigned int, unsigned char)
WEAK void* stub_ext_88(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_89(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader8LoadLineEy"); // CFileLoader::LoadLine(unsigned long long)
WEAK void* stub_ext_89(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_90(void*, void*, void*, void*, void*, void*) asm("_ZN11CPlayerInfo14MakePlayerSafeEbf"); // CPlayerInfo::MakePlayerSafe(bool, float)
WEAK void* stub_ext_90(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_91[0x1000] asm("_ZN11CPopulation20PedDensityMultiplierE"); // CPopulation::PedDensityMultiplier
WEAK alignas(16) char stub_ext_data_92[0x1000] asm("_ZN11CTheScripts14MissionCleanUpE"); // CTheScripts::MissionCleanUp
WEAK alignas(16) char stub_ext_data_93[0x1000] asm("_ZN11CTheScripts14pActiveScriptsE"); // CTheScripts::pActiveScripts
WEAK alignas(16) char stub_ext_data_94[0x1000] asm("_ZN11CTheScripts21ScriptResourceManagerE"); // CTheScripts::ScriptResourceManager
WEAK void* stub_ext_96(void*, void*, void*, void*, void*, void*) asm("_ZN11FxManager_c14CreateFxSystemEPcP11RwMatrixTagS2_h"); // FxManager_c::CreateFxSystem(char*, RwMatrixTag*, RwMatrixTag*, unsigned char)
WEAK void* stub_ext_96(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_97(void*, void*, void*, void*, void*, void*) asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c"); // FxManager_c::DestroyFxSystem(FxSystem_c*)
WEAK void* stub_ext_97(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_98(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine17StopCutsceneTrackEh"); // CAudioEngine::StopCutsceneTrack(unsigned char)
WEAK void* stub_ext_98(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_99(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine20EnableEffectsLoadingEv"); // CAudioEngine::EnableEffectsLoading()
WEAK void* stub_ext_99(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_100(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine20PreloadCutsceneTrackEsh"); // CAudioEngine::PreloadCutsceneTrack(short, unsigned char)
WEAK void* stub_ext_100(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_101(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine21DisableEffectsLoadingEv"); // CAudioEngine::DisableEffectsLoading()
WEAK void* stub_ext_101(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_102(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine26PlayPreloadedCutsceneTrackEv"); // CAudioEngine::PlayPreloadedCutsceneTrack()
WEAK void* stub_ext_102(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_103(void*, void*, void*, void*, void*, void*) asm("_ZN12CMenuManager13MessageScreenEPcbb"); // CMenuManager::MessageScreen(char*, bool, bool)
WEAK void* stub_ext_103(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_104(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNode10DeleteItemEPv"); // CQuadTreeNode::DeleteItem(void*)
WEAK void* stub_ext_104(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_105(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNode14ForAllMatchingERK9CVector2DPFvS2_PvE"); // CQuadTreeNode::ForAllMatching(CVector2D const&, void (*)(CVector2D const&, void*))
WEAK void* stub_ext_105(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_106(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNode7AddItemEPvRK5CRect"); // CQuadTreeNode::AddItem(void*, CRect const&)
WEAK void* stub_ext_106(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_107(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNodeC1ERK5CRecti"); // CQuadTreeNode::CQuadTreeNode(CRect const&, int)
WEAK void* stub_ext_107(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_108(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNodeD1Ev"); // CQuadTreeNode::~CQuadTreeNode()
WEAK void* stub_ext_108(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_109(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNodedlEPv"); // CQuadTreeNode::operator delete(void*)
WEAK void* stub_ext_109(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_110(void*, void*, void*, void*, void*, void*) asm("_ZN13CQuadTreeNodenwEm"); // CQuadTreeNode::operator new(unsigned long)
WEAK void* stub_ext_110(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_111(void*, void*, void*, void*, void*, void*) asm("_ZN14CCarFXRenderer24CustomCarPipeAtomicSetupEP8RpAtomic"); // CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic*)
WEAK void* stub_ext_111(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_112(void*, void*, void*, void*, void*, void*) asm("_ZN15CCutsceneObjectC1Ev"); // CCutsceneObject::CCutsceneObject()
WEAK void* stub_ext_112(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_113(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di"); // CTouchInterface::IsReleased(CTouchInterface::WidgetIDs, CVector2D*, int)
WEAK void* stub_ext_113(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_114[0x1000] asm("_ZN15CTouchInterface10m_pWidgetsE"); // CTouchInterface::m_pWidgets
WEAK void* stub_ext_115(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins17SetClumpModelInfoEP7RpClumpP15CClumpModelInfo"); // CVisibilityPlugins::SetClumpModelInfo(RpClump*, CClumpModelInfo*)
WEAK void* stub_ext_115(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_116(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame"); // CVisibilityPlugins::GetFrameHierarchyId(RwFrame*)
WEAK void* stub_ext_116(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_117(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey"); // CVisibilityPlugins::SetFrameHierarchyId(RwFrame*, unsigned long long)
WEAK void* stub_ext_117(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_118(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E"); // CVisibilityPlugins::SetAtomicRenderCallback(RpAtomic*, RpAtomic* (*)(RpAtomic*))
WEAK void* stub_ext_118(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_120(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity18EnableAllPedSpeechEv"); // CAEPedSpeechAudioEntity::EnableAllPedSpeech()
WEAK void* stub_ext_120(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_121(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity19DisableAllPedSpeechEv"); // CAEPedSpeechAudioEntity::DisableAllPedSpeech()
WEAK void* stub_ext_121(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_125[0x1000] asm("_ZN4CHud12m_BigMessageE"); // CHud::m_BigMessage
WEAK void* stub_ext_126(void*, void*, void*, void*, void*, void*) asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj"); // CHud::SetHelpMessage(char const*, unsigned short*, bool, bool, bool, unsigned int)
WEAK void* stub_ext_126(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_127[0x1000] asm("_ZN4CPad23NewMouseControllerStateE"); // CPad::NewMouseControllerState
WEAK alignas(16) char stub_ext_data_128[0x1000] asm("_ZN4CPad23OldMouseControllerStateE"); // CPad::OldMouseControllerState
WEAK void* stub_ext_129(void*, void*, void*, void*, void*, void*) asm("_ZN4CPad5ClearEbb"); // CPad::Clear(bool, bool)
WEAK void* stub_ext_129(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_130(void*, void*, void*, void*, void*, void*) asm("_ZN4CPad6GetPadEi"); // CPad::GetPad(int)
WEAK void* stub_ext_130(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_131(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb"); // CPed::GiveWeapon(eWeaponType, unsigned int, bool)
WEAK void* stub_ext_131(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_132(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed12ClearWeaponsEv"); // CPed::ClearWeapons()
WEAK void* stub_ext_132(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_133(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed17RemoveWeaponAnimsEif"); // CPed::RemoveWeaponAnims(int, float)
WEAK void* stub_ext_133(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_134(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_"); // Fx_c::CreateMatFromVec(RwMatrixTag*, CVector*, CVector*)
WEAK void* stub_ext_134(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_135(void*, void*, void*, void*, void*, void*) asm("_ZN5CGame19DrasticTidyUpMemoryEb"); // CGame::DrasticTidyUpMemory(bool)
WEAK void* stub_ext_135(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_136[0x1000] asm("_ZN5CGame8currAreaE"); // CGame::currArea
WEAK void* stub_ext_137(void*, void*, void*, void*, void*, void*) asm("_ZN5CText3GetEPKc"); // CText::Get(char const*)
WEAK void* stub_ext_137(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_138[0x1000] asm("_ZN6CPools11ms_pPedPoolE"); // CPools::ms_pPedPool
WEAK alignas(16) char stub_ext_data_139[0x1000] asm("_ZN6CPools15ms_pVehiclePoolE"); // CPools::ms_pVehiclePool
WEAK void* stub_ext_140(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar19RemoveRadarSectionsEv"); // CRadar::RemoveRadarSections()
WEAK void* stub_ext_140(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_141(void*, void*, void*, void*, void*, void*) asm("_ZN6CStats13IncrementStatEtf"); // CStats::IncrementStat(unsigned short, float)
WEAK void* stub_ext_141(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_142[0x1000] asm("_ZN6CWorld13PlayerInFocusE"); // CWorld::PlayerInFocus
WEAK alignas(16) char stub_ext_data_143[0x1000] asm("_ZN6CWorld20bProcessCutsceneOnlyE"); // CWorld::bProcessCutsceneOnly
WEAK void* stub_ext_144(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb"); // CWorld::FindObjectsOfTypeInRange(unsigned int, CVector const&, float, bool, short*, short, CEntity**, bool, bool, bool, bool, bool)
WEAK void* stub_ext_144(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_145(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh"); // CWorld::ClearExcitingStuffFromArea(CVector const&, float, unsigned char)
WEAK void* stub_ext_145(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_146(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld3AddEP7CEntity"); // CWorld::Add(CEntity*)
WEAK void* stub_ext_146(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_147(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld6RemoveEP7CEntity"); // CWorld::Remove(CEntity*)
WEAK void* stub_ext_147(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_148[0x1000] asm("_ZN6CWorld7PlayersE"); // CWorld::Players
WEAK void* stub_ext_149(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera14FinishCutsceneEv"); // CCamera::FinishCutscene()
WEAK void* stub_ext_149(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_150(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera15LoadPathSplinesEy"); // CCamera::LoadPathSplines(unsigned long long)
WEAK void* stub_ext_150(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_151(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera15SetWideScreenOnEv"); // CCamera::SetWideScreenOn()
WEAK void* stub_ext_151(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_152(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera16SetWideScreenOffEv"); // CCamera::SetWideScreenOff()
WEAK void* stub_ext_152(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_153(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera17SetNearClipScriptEf"); // CCamera::SetNearClipScript(float)
WEAK void* stub_ext_153(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_154(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera18RestoreWithJumpCutEv"); // CCamera::RestoreWithJumpCut()
WEAK void* stub_ext_154(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_155(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera19GetScreenFadeStatusEv"); // CCamera::GetScreenFadeStatus()
WEAK void* stub_ext_155(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_156(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera20SetCamCutSceneOffSetERK7CVector"); // CCamera::SetCamCutSceneOffSet(CVector const&)
WEAK void* stub_ext_156(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_157(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera21GetCutSceneFinishTimeEv"); // CCamera::GetCutSceneFinishTime()
WEAK void* stub_ext_157(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_158(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera21TakeControlWithSplineEs"); // CCamera::TakeControlWithSpline(short)
WEAK void* stub_ext_158(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_159(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera22GetPositionAlongSplineEv"); // CCamera::GetPositionAlongSpline()
WEAK void* stub_ext_159(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_160(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera27DeleteCutSceneCamDataMemoryEv"); // CCamera::DeleteCutSceneCamDataMemory()
WEAK void* stub_ext_160(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_161(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera4FadeEfs"); // CCamera::Fade(float, short)
WEAK void* stub_ext_161(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_162(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity13UpdateRpHAnimEv"); // CEntity::UpdateRpHAnim()
WEAK void* stub_ext_162(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_163(void*, void*, void*, void*, void*, void*) asm("_ZN7CObjectnwEm"); // CObject::operator new(unsigned long)
WEAK void* stub_ext_163(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_164(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted13ClearQdCrimesEv"); // CWanted::ClearQdCrimes()
WEAK void* stub_ext_164(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_165[0x1000] asm("_ZN8CCarCtrl20CarDensityMultiplierE"); // CCarCtrl::CarDensityMultiplier
WEAK void* stub_ext_166(void*, void*, void*, void*, void*, void*) asm("_ZN8CClothes21RebuildCutscenePlayerEP10CPlayerPedi"); // CClothes::RebuildCutscenePlayer(CPlayerPed*, int)
WEAK void* stub_ext_166(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_167(void*, void*, void*, void*, void*, void*) asm("_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed"); // CClothes::RebuildPlayerIfNeeded(CPlayerPed*)
WEAK void* stub_ext_167(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_168(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr4SeekEyii"); // CFileMgr::Seek(unsigned long long, int, int)
WEAK void* stub_ext_168(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_169(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr6SetDirEPKc"); // CFileMgr::SetDir(char const*)
WEAK void* stub_ext_169(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_170(void*, void*, void*, void*, void*, void*) asm("_ZN8CRubbish13SetVisibilityEb"); // CRubbish::SetVisibility(bool)
WEAK void* stub_ext_170(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_171(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector"); // CIplStore::AddIplsNeededAtPosn(CVector const&)
WEAK void* stub_ext_171(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_172(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore21ClearIplsNeededAtPosnEv"); // CIplStore::ClearIplsNeededAtPosn()
WEAK void* stub_ext_172(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_173(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages13ClearMessagesEh"); // CMessages::ClearMessages(unsigned char)
WEAK void* stub_ext_173(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_174(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages15AddMessageJumpQEPKcPtjtb"); // CMessages::AddMessageJumpQ(char const*, unsigned short*, unsigned int, unsigned short, bool)
WEAK void* stub_ext_174(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_175(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages20ClearThisBigPrintNowEj"); // CMessages::ClearThisBigPrintNow(unsigned int)
WEAK void* stub_ext_175(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ext_176(void*, void*, void*, void*, void*, void*) asm("_ZN9CPlantMgr28PreUpdateOnceForNewCameraPosERK7CVector"); // CPlantMgr::PreUpdateOnceForNewCameraPos(CVector const&)
WEAK void* stub_ext_176(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ext_data_179[0x1000] asm("aStdAnimDescs"); // aStdAnimDescs
WEAK alignas(16) char stub_ext_data_180[0x1000] asm("bDontBuildPaths"); // bDontBuildPaths
WEAK alignas(16) char stub_ext_data_181[0x1000] asm("gString"); // gString
WEAK alignas(16) char stub_ext_data_182[0x1000] asm("g_fx"); // g_fx
WEAK alignas(16) char stub_ext_data_183[0x1000] asm("g_fxMan"); // g_fxMan
WEAK alignas(16) char stub_ext_data_184[0x1000] asm("memMoved"); // memMoved
// CModelInfo entry points referenced by older batches: weak so
// ModelInfo.o (and its whole dependency chain) is only pulled into
// tests that exercise CModelInfo itself.
WEAK alignas(16) char stub_ms_modelInfoPtrs[20000 * 8]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK void* stub_GetModelInfo(const char*, int*)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
WEAK void* stub_GetModelInfo(const char*, int*) { return nullptr; }
WEAK void* stub_GetModelInfoFromHashKey(unsigned int, int*)
    asm("_ZN10CModelInfo23GetModelInfoFromHashKeyEjPi");
WEAK void* stub_GetModelInfoFromHashKey(unsigned int, int*) { return nullptr; }
WEAK int stub_ms_lastPositionSearched
    asm("_ZN10CModelInfo23ms_lastPositionSearchedE");
WEAK void* stub_Get2dEffectStore() asm("_ZN10CModelInfo16Get2dEffectStoreEv");
WEAK void* stub_Get2dEffectStore() {
    alignas(16) static char store[8 + 100 * 0x40];
    return store;
}

// Weak externals added with PedWeaponTimeModelInfo batch.
WEAK void* stub_pwt_0(void*, void*, void*, void*, void*, void*) asm("_Z14GetFirstObjectP7RwFrame"); // GetFirstObject(RwFrame*)
WEAK void* stub_pwt_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pwt_1(void*, void*, void*, void*, void*, void*) asm("_Z14RwMatrixInvertP11RwMatrixTagPKS_"); // RwMatrixInvert(RwMatrixTag*, RwMatrixTag const*)
WEAK void* stub_pwt_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pwt_2(void*, void*, void*, void*, void*, void*) asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic"); // RpClumpAddAtomic(RpClump*, RpAtomic*)
WEAK void* stub_pwt_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pwt_3(void*, void*, void*, void*, void*, void*) asm("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType"); // RwMatrixTransform(RwMatrixTag*, RwMatrixTag const*, RwOpCombineType)
WEAK void* stub_pwt_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pwt_4(void*, void*, void*, void*, void*, void*) asm("_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic"); // RpClumpRemoveAtomic(RpClump*, RpAtomic*)
WEAK void* stub_pwt_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pwt_5(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins11RenderPedCBEP8RpAtomic"); // CVisibilityPlugins::RenderPedCB(RpAtomic*)
WEAK void* stub_pwt_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pwt_6(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins14RenderWeaponCBEP8RpAtomic"); // CVisibilityPlugins::RenderWeaponCB(RpAtomic*)
WEAK void* stub_pwt_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pwt_data_7[0x1000] asm("_ZN5CGame17m_pWorkingMatrix1E"); // CGame::m_pWorkingMatrix1
WEAK alignas(16) char stub_pwt_data_8[0x1000] asm("_ZN5CGame17m_pWorkingMatrix2E"); // CGame::m_pWorkingMatrix2
WEAK void* stub_pwt_9(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici"); // CVehicle::SetComponentAtomicAlpha(RpAtomic*, int)
WEAK void* stub_pwt_9(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with VehicleModelInfo batch.
WEAK void* stub_vmi_0(void*, void*, void*, void*, void*, void*) asm("_Z13GetFirstChildP7RwFrame"); // GetFirstChild(RwFrame*)
WEAK void* stub_vmi_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_1(void*, void*, void*, void*, void*, void*) asm("_Z13RwTextureReadPKcS0_"); // RwTextureRead(char const*, char const*)
WEAK void* stub_vmi_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_2(void*, void*, void*, void*, void*, void*) asm("_Z14RwMatrixCreatev"); // RwMatrixCreate()
WEAK void* stub_vmi_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_3(void*, void*, void*, void*, void*, void*) asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType"); // RwMatrixRotate(RwMatrixTag*, RwV3d const*, float, RwOpCombineType)
WEAK void* stub_vmi_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_4(void*, void*, void*, void*, void*, void*) asm("_Z15GetSecondObjectP7RwFrame"); // GetSecondObject(RwFrame*)
WEAK void* stub_vmi_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_5(void*, void*, void*, void*, void*, void*) asm("_Z15RwFrameAddChildP7RwFrameS0_"); // RwFrameAddChild(RwFrame*, RwFrame*)
WEAK void* stub_vmi_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_6(void*, void*, void*, void*, void*, void*) asm("_Z16RwFrameTransformP7RwFramePK11RwMatrixTag15RwOpCombineType"); // RwFrameTransform(RwFrame*, RwMatrixTag const*, RwOpCombineType)
WEAK void* stub_vmi_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_7(void*, void*, void*, void*, void*, void*) asm("_Z18RwFrameRemoveChildP7RwFrame"); // RwFrameRemoveChild(RwFrame*)
WEAK void* stub_vmi_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_8(void*, void*, void*, void*, void*, void*) asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture"); // RpMaterialSetTexture(RpMaterial*, RwTexture*)
WEAK void* stub_vmi_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_9(void*, void*, void*, void*, void*, void*) asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_"); // RwFrameForAllObjects(RwFrame*, RwObject* (*)(RwObject*, void*), void*)
WEAK void* stub_vmi_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_10(void*, void*, void*, void*, void*, void*) asm("_Z24RwTextureGetFindCallBackv"); // RwTextureGetFindCallBack()
WEAK void* stub_vmi_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_11(void*, void*, void*, void*, void*, void*) asm("_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE"); // RwTextureSetFindCallBack(RwTexture* (*)(char const*))
WEAK void* stub_vmi_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_12(void*, void*, void*, void*, void*, void*) asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_"); // RpGeometryForAllMaterials(RpGeometry*, RpMaterial* (*)(RpMaterial*, void*), void*)
WEAK void* stub_vmi_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_13(void*, void*, void*, void*, void*, void*) asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic"); // AtomicDefaultRenderCallBack(RpAtomic*)
WEAK void* stub_vmi_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_14(void*, void*, void*, void*, void*, void*) asm("_Z27_rpMaterialListDeinitializeP14RpMaterialList"); // _rpMaterialListDeinitialize(RpMaterialList*)
WEAK void* stub_vmi_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_15(void*, void*, void*, void*, void*, void*) asm("_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial"); // _rpMaterialListAppendMaterial(RpMaterialList*, RpMaterial*)
WEAK void* stub_vmi_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_16(void*, void*, void*, void*, void*, void*) asm("_ZN10CMemoryMgr14InitScratchPadEv"); // CMemoryMgr::InitScratchPad()
WEAK void* stub_vmi_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_25(void*, void*, void*, void*, void*, void*) asm("_ZN14CCarFXRenderer21InitialiseDirtTextureEv"); // CCarFXRenderer::InitialiseDirtTexture()
WEAK void* stub_vmi_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_26(void*, void*, void*, void*, void*, void*) asm("_ZN14CCarFXRenderer23CustomCarPipeClumpSetupEP7RpClump"); // CCarFXRenderer::CustomCarPipeClumpSetup(RpClump*)
WEAK void* stub_vmi_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_27(void*, void*, void*, void*, void*, void*) asm("_ZN14CLoadingScreen14NewChunkLoadedEv"); // CLoadingScreen::NewChunkLoaded()
WEAK void* stub_vmi_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_41(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic"); // CVisibilityPlugins::GetAtomicId(RpAtomic*)
WEAK void* stub_vmi_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_42(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict"); // CVisibilityPlugins::SetAtomicFlag(RpAtomic*, unsigned short)
WEAK void* stub_vmi_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_43(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins15ClearAtomicFlagEP8RpAtomict"); // CVisibilityPlugins::ClearAtomicFlag(RpAtomic*, unsigned short)
WEAK void* stub_vmi_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_44(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins19RenderWheelAtomicCBEP8RpAtomic"); // CVisibilityPlugins::RenderWheelAtomicCB(RpAtomic*)
WEAK void* stub_vmi_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_45(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins22RenderHeliRotorAlphaCBEP8RpAtomic"); // CVisibilityPlugins::RenderHeliRotorAlphaCB(RpAtomic*)
WEAK void* stub_vmi_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vmi_data_46[0x1000] asm("_ZN18CVisibilityPlugins24RenderTrainHiDetailCBEP8RpAtomic"); // _ZN18CVisibilityPlugins24RenderTrainHiDetailCBEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_47[0x1000] asm("_ZN18CVisibilityPlugins25RenderVehicleHiDetailCBEP8RpAtomic"); // _ZN18CVisibilityPlugins25RenderVehicleHiDetailCBEP8RpAtomic
WEAK void* stub_vmi_48(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins26RenderHeliTailRotorAlphaCBEP8RpAtomic"); // CVisibilityPlugins::RenderHeliTailRotorAlphaCB(RpAtomic*)
WEAK void* stub_vmi_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_49(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpj"); // CVisibilityPlugins::ClearClumpForAllAtomicsFlag(RpClump*, unsigned int)
WEAK void* stub_vmi_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vmi_data_50[0x1000] asm("_ZN18CVisibilityPlugins29RenderTrainHiDetailAlphaCBEP8RpAtomic"); // _ZN18CVisibilityPlugins29RenderTrainHiDetailAlphaCBEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_51[0x1000] asm("_ZN18CVisibilityPlugins30RenderVehicleHiDetailAlphaCBEP8RpAtomic"); // _ZN18CVisibilityPlugins30RenderVehicleHiDetailAlphaCBEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_52[0x1000] asm("_ZN18CVisibilityPlugins31RenderVehicleHiDetailCB_BoatEP8RpAtomic"); // _ZN18CVisibilityPlugins31RenderVehicleHiDetailCB_BoatEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_53[0x1000] asm("_ZN18CVisibilityPlugins31RenderVehicleLoDetailCB_BoatEP8RpAtomic"); // _ZN18CVisibilityPlugins31RenderVehicleLoDetailCB_BoatEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_54[0x1000] asm("_ZN18CVisibilityPlugins31RenderVehicleReallyLowDetailCBEP8RpAtomic"); // _ZN18CVisibilityPlugins31RenderVehicleReallyLowDetailCBEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_55[0x1000] asm("_ZN18CVisibilityPlugins36RenderVehicleHiDetailAlphaCB_BoatEP8RpAtomic"); // _ZN18CVisibilityPlugins36RenderVehicleHiDetailAlphaCB_BoatEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_56[0x1000] asm("_ZN18CVisibilityPlugins36RenderVehicleHiDetailCB_BigVehicleEP8RpAtomic"); // _ZN18CVisibilityPlugins36RenderVehicleHiDetailCB_BigVehicleEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_57[0x1000] asm("_ZN18CVisibilityPlugins41RenderVehicleHiDetailAlphaCB_BigVehicleEP8RpAtomic"); // _ZN18CVisibilityPlugins41RenderVehicleHiDetailAlphaCB_BigVehicleEP8RpAtomic
WEAK alignas(16) char stub_vmi_data_58[0x1000] asm("_ZN18CVisibilityPlugins42RenderVehicleReallyLowDetailCB_BigVehicleEP8RpAtomic"); // _ZN18CVisibilityPlugins42RenderVehicleReallyLowDetailCB_BigVehicleEP8RpAtomic
WEAK void* stub_vmi_59(void*, void*, void*, void*, void*, void*) asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc"); // TextureDatabaseRuntime::GetTexture(char const*)
WEAK void* stub_vmi_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_60(void*, void*, void*, void*, void*, void*) asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc"); // TextureDatabaseRuntime::GetDatabase(char const*)
WEAK void* stub_vmi_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_61(void*, void*, void*, void*, void*, void*) asm("_ZN22TextureDatabaseRuntime8RegisterEPS_"); // TextureDatabaseRuntime::Register(TextureDatabaseRuntime*)
WEAK void* stub_vmi_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vmi_data_62[0x1000] asm("_ZN6CCheat14m_aCheatsActiveE"); // _ZN6CCheat14m_aCheatsActiveE
WEAK void* stub_vmi_65(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr8ReadLineEyPci"); // CFileMgr::ReadLine(unsigned long long, char*, int)
WEAK void* stub_vmi_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vmi_data_66[0x1000] asm("_ZN8CWeather14NewWeatherTypeE"); // CWeather::NewWeatherType
WEAK alignas(16) char stub_vmi_data_67[0x1000] asm("_ZN8CWeather14OldWeatherTypeE"); // CWeather::OldWeatherType
WEAK void* stub_vmi_68(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore13PopCurrentTxdEv"); // CTxdStore::PopCurrentTxd()
WEAK void* stub_vmi_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_69(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore13SetCurrentTxdEiPv"); // CTxdStore::SetCurrentTxd(int, void*)
WEAK void* stub_vmi_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_70(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore14PushCurrentTxdEv"); // CTxdStore::PushCurrentTxd()
WEAK void* stub_vmi_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vmi_71(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore7LoadTxdEiPKc"); // CTxdStore::LoadTxd(int, char const*)
WEAK void* stub_vmi_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
// Unmangled externals referenced by VehicleModelInfo.cpp.
WEAK void* stub_RpMatFXMaterialGetEffects(void*, void*, void*, void*, void*, void*) asm("RpMatFXMaterialGetEffects");
WEAK void* stub_RpMatFXMaterialGetEffects(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_RpMatFXMaterialSetEffects(void*, void*, void*, void*, void*, void*) asm("RpMatFXMaterialSetEffects");
WEAK void* stub_RpMatFXMaterialSetEffects(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_RpMatFXMaterialSetEnvMapFrame(void*, void*, void*, void*, void*, void*) asm("RpMatFXMaterialSetEnvMapFrame");
WEAK void* stub_RpMatFXMaterialSetEnvMapFrame(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_RpMatFXMaterialSetEnvMapCoefficient(void*, void*, void*, void*, void*, void*) asm("RpMatFXMaterialSetEnvMapCoefficient");
WEAK void* stub_RpMatFXMaterialSetEnvMapCoefficient(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_gpWhiteTexture[0x1000] asm("gpWhiteTexture");
WEAK alignas(16) char stub_gLightSurfProps[0x1000] asm("gLightSurfProps");
WEAK alignas(16) char stub_mod_HandlingManager[0x1000] asm("mod_HandlingManager");

// Weak externals added with Building batch.
WEAK void* stub_bld_0(void*, void*, void*, void*, void*, void*) asm("_Z17SetAmbientColoursv"); // SetAmbientColours()
WEAK void* stub_bld_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_1(void*, void*, void*, void*, void*, void*) asm("_Z19ActivateDirectionalv"); // ActivateDirectional()
WEAK void* stub_bld_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_2(void*, void*, void*, void*, void*, void*) asm("_Z21DeActivateDirectionalv"); // DeActivateDirectional()
WEAK void* stub_bld_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_3(void*, void*, void*, void*, void*, void*) asm("_Z36SetLightColoursForPedsCarsAndObjectsf"); // SetLightColoursForPedsCarsAndObjects(float)
WEAK void* stub_bld_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_4(void*, void*, void*, void*, void*, void*) asm("_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf"); // WorldReplaceNormalLightsWithScorched(RpWorld*, float)
WEAK void* stub_bld_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_5(void*, void*, void*, void*, void*, void*) asm("_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv"); // ForceVehiclePipeOnAtomicCB(RpAtomic*, void*)
WEAK void* stub_bld_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_bld_data_6[0x1000] asm("_ZN10CTimeCycle14m_fShadowSideXE"); // CTimeCycle::m_fShadowSideX
WEAK alignas(16) char stub_bld_data_7[0x1000] asm("_ZN10CTimeCycle14m_fShadowSideYE"); // CTimeCycle::m_fShadowSideY
WEAK alignas(16) char stub_bld_data_8[0x1000] asm("_ZN10CTimeCycle15m_fShadowFrontXE"); // CTimeCycle::m_fShadowFrontX
WEAK alignas(16) char stub_bld_data_9[0x1000] asm("_ZN10CTimeCycle15m_fShadowFrontYE"); // CTimeCycle::m_fShadowFrontY
WEAK alignas(16) char stub_bld_data_10[0x1000] asm("_ZN10CTimeCycle20m_CurrentStoredValueE"); // CTimeCycle::m_CurrentStoredValue
WEAK alignas(16) char stub_bld_data_11[0x1000] asm("_ZN10CTimeCycle22m_fShadowDisplacementXE"); // CTimeCycle::m_fShadowDisplacementX
WEAK alignas(16) char stub_bld_data_12[0x1000] asm("_ZN10CTimeCycle22m_fShadowDisplacementYE"); // CTimeCycle::m_fShadowDisplacementY
WEAK alignas(16) char stub_bld_data_13[0x1000] asm("_ZN11CTheScripts16ScriptsForBrainsE"); // CTheScripts::ScriptsForBrains
WEAK void* stub_bld_16(void*, void*, void*, void*, void*, void*) asm("_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf"); // CCarFXRenderer::SetFxEnvMapLightMult(float)
WEAK void* stub_bld_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_17(void*, void*, void*, void*, void*, void*) asm("_ZN17CScriptsForBrains27CheckIfNewEntityNeedsScriptEP7CEntityaP13CPedGenerator"); // CScriptsForBrains::CheckIfNewEntityNeedsScript(CEntity*, signed char, CPedGenerator*)
WEAK void* stub_bld_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_18(void*, void*, void*, void*, void*, void*) asm("_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical"); // CRealTimeShadowManager::DoShadowThisFrame(CPhysical*)
WEAK void* stub_bld_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_bld_data_19[0x1000] asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE"); // CCustomBuildingDNPipeline::m_fDNBalanceParam
WEAK void* stub_bld_20(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed20ShoulderBoneRotationEP7RpClump"); // CPed::ShoulderBoneRotation(RpClump*)
WEAK void* stub_bld_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_bld_data_24[0x1000] asm("_ZN6CPools16ms_pBuildingPoolE"); // CPools::ms_pBuildingPool
WEAK alignas(16) char stub_bld_data_25[0x1000] asm("_ZN6CTimer12ms_fTimeStepE"); // CTimer::ms_fTimeStep
WEAK void* stub_bld_26(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly"); // CWorld::ProcessVerticalLine(CVector const&, float, CColPoint&, CEntity*&, bool, bool, bool, bool, bool, bool, CStoredCollPoly*)
WEAK void* stub_bld_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_27(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity11SetIsStaticEb"); // CEntity::SetIsStatic(bool)
WEAK void* stub_bld_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_28(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity12ProcessShiftEv"); // CEntity::ProcessShift()
WEAK void* stub_bld_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_29(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity13SetModelIndexEj"); // CEntity::SetModelIndex(unsigned int)
WEAK void* stub_bld_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_30(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity13SetupLightingEv"); // CEntity::SetupLighting()
WEAK void* stub_bld_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_31(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity13TestCollisionEb"); // CEntity::TestCollision(bool)
WEAK void* stub_bld_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_32(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity13UpdateRwFrameEv"); // CEntity::UpdateRwFrame()
WEAK void* stub_bld_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_33(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity14CreateRwObjectEv"); // CEntity::CreateRwObject()
WEAK void* stub_bld_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_34(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity14DeleteRwObjectEv"); // CEntity::DeleteRwObject()
WEAK void* stub_bld_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_35(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity14ProcessControlEv"); // CEntity::ProcessControl()
WEAK void* stub_bld_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_36(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity14RemoveLightingEb"); // CEntity::RemoveLighting(bool)
WEAK void* stub_bld_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_37(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity16AttachToRwObjectEP8RwObjectb"); // CEntity::AttachToRwObject(RwObject*, bool)
WEAK void* stub_bld_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_38(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity16ProcessCollisionEv"); // CEntity::ProcessCollision()
WEAK void* stub_bld_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_39(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity18DetachFromRwObjectEv"); // CEntity::DetachFromRwObject()
WEAK void* stub_bld_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_40(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity21SetModelIndexNoCreateEj"); // CEntity::SetModelIndexNoCreate(unsigned int)
WEAK void* stub_bld_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_41(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity30FlagToDestroyWhenNextProcessedEv"); // CEntity::FlagToDestroyWhenNextProcessed()
WEAK void* stub_bld_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_42(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_"); // CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&)
WEAK void* stub_bld_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_43(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity31SpecialEntityCalcCollisionStepsERbS0_"); // CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&)
WEAK void* stub_bld_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_44(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity3AddERK5CRect"); // CEntity::Add(CRect const&)
WEAK void* stub_bld_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_45(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity3AddEv"); // CEntity::Add()
WEAK void* stub_bld_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_46(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity6RemoveEv"); // CEntity::Remove()
WEAK void* stub_bld_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_47(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity6RenderEv"); // CEntity::Render()
WEAK void* stub_bld_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_48(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity8TeleportE7CVectorh"); // CEntity::Teleport(CVector, unsigned char)
WEAK void* stub_bld_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_49(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity9PreRenderEv"); // CEntity::PreRender()
WEAK void* stub_bld_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_50(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntityC2Ev"); // CEntity::CEntity()
WEAK void* stub_bld_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_51(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntityD2Ev"); // CEntity::~CEntity()
WEAK void* stub_bld_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_52(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject11SetIsStaticEb"); // CObject::SetIsStatic(bool)
WEAK void* stub_bld_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_53(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject14CreateRwObjectEv"); // CObject::CreateRwObject()
WEAK void* stub_bld_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_54(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_"); // CObject::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&)
WEAK void* stub_bld_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_55(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject31SpecialEntityCalcCollisionStepsERbS0_"); // CObject::SpecialEntityCalcCollisionSteps(bool&, bool&)
WEAK void* stub_bld_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_56(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject6CreateEP12CDummyObject"); // CObject::Create(CDummyObject*)
WEAK void* stub_bld_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_57(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject6RenderEv"); // CObject::Render()
WEAK void* stub_bld_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_58(void*, void*, void*, void*, void*, void*) asm("_ZN7CObject8TeleportE7CVectorh"); // CObject::Teleport(CVector, unsigned char)
WEAK void* stub_bld_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_59(void*, void*, void*, void*, void*, void*) asm("_ZN7CObjectC2Ev"); // CObject::CObject()
WEAK void* stub_bld_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_60(void*, void*, void*, void*, void*, void*) asm("_ZN7CObjectD2Ev"); // CObject::~CObject()
WEAK void* stub_bld_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_61(void*, void*, void*, void*, void*, void*) asm("_ZN7CObjectdlEPv"); // CObject::operator delete(void*)
WEAK void* stub_bld_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_62(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows23StoreShadowForPedObjectEP7CEntityffffff"); // CShadows::StoreShadowForPedObject(CEntity*, float, float, float, float, float, float)
WEAK void* stub_bld_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_63(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore13IncludeEntityEiP7CEntity"); // CIplStore::IncludeEntity(int, CEntity*)
WEAK void* stub_bld_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_bld_data_64[0x1000] asm("_ZN9CIplStore8ms_pPoolE"); // CIplStore::ms_pPool
WEAK void* stub_bld_65(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical12ProcessShiftEv"); // CPhysical::ProcessShift()
WEAK void* stub_bld_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_66(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical13TestCollisionEb"); // CPhysical::TestCollision(bool)
WEAK void* stub_bld_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_67(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical14ProcessControlEv"); // CPhysical::ProcessControl()
WEAK void* stub_bld_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_68(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical16ProcessCollisionEv"); // CPhysical::ProcessCollision()
WEAK void* stub_bld_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_69(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint"); // CPhysical::ProcessEntityCollision(CEntity*, CColPoint*)
WEAK void* stub_bld_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_70(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical3AddEv"); // CPhysical::Add()
WEAK void* stub_bld_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_71(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical6RemoveEv"); // CPhysical::Remove()
WEAK void* stub_bld_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_72(void*, void*, void*, void*, void*, void*) asm("_ZNK7CEntity12GetBoundRectEv"); // CEntity::GetBoundRect() const
WEAK void* stub_bld_72(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_73(void*, void*, void*, void*, void*, void*) asm("_ZNK9CPhysical12GetBoundRectEv"); // CPhysical::GetBoundRect() const
WEAK void* stub_bld_73(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_bld_74(void*, void*, void*, void*, void*, void*) asm("_ZNK9CPhysical18GetLightingFromColEb"); // CPhysical::GetLightingFromCol(bool) const
WEAK void* stub_bld_74(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_Scene[0x1000] asm("Scene");

// Weak externals added with CObject batch.
WEAK void* stub_obj_0(void*, void*, void*, void*, void*, void*) asm("_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType"); // RwMatrixScale(RwMatrixTag*, RwV3d const*, RwOpCombineType)
WEAK void* stub_obj_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_1(void*, void*, void*, void*, void*, void*) asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh"); // CExplosion::AddExplosion(CEntity*, CEntity*, eExplosionType, CVector, unsigned int, unsigned char, float, unsigned char)
WEAK void* stub_obj_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_2[0x1000] asm("_ZN10CTimeCycle16m_CurrentColoursE"); // CTimeCycle::m_CurrentColours
WEAK void* stub_obj_3(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh"); // FxSystem_c::AddParticle(RwV3d*, RwV3d*, float, FxPrtMult_c*, float, float, float, unsigned char)
WEAK void* stub_obj_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_4(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c11PlayAndKillEv"); // FxSystem_c::PlayAndKill()
WEAK void* stub_obj_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_5(void*, void*, void*, void*, void*, void*) asm("_ZN11CObjectData13SetObjectDataEiR7CObject"); // CObjectData::SetObjectData(int, CObject&)
WEAK void* stub_obj_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_6[0x1000] asm("_ZN11CObjectData14ms_aObjectInfoE"); // CObjectData::ms_aObjectInfo
WEAK void* stub_obj_7(void*, void*, void*, void*, void*, void*) asm("_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys"); // CTheScripts::RemoveFromWaitingForScriptBrainArray(CEntity*, short)
WEAK void* stub_obj_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_8(void*, void*, void*, void*, void*, void*) asm("_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h"); // FxManager_c::CreateFxSystem(FxSystemBP_c*, RwMatrixTag*, RwMatrixTag*, unsigned char)
WEAK void* stub_obj_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_9(void*, void*, void*, void*, void*, void*) asm("_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh"); // FxManager_c::CreateFxSystem(FxSystemBP_c*, RwV3d*, RwMatrixTag*, unsigned char)
WEAK void* stub_obj_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_11(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine18ReportDoorMovementEP9CPhysical"); // CAudioEngine::ReportDoorMovement(CPhysical*)
WEAK void* stub_obj_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_12(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity"); // CAudioEngine::ReportObjectDestruction(CEntity*)
WEAK void* stub_obj_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_13(void*, void*, void*, void*, void*, void*) asm("_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi"); // BreakManager_c::Add(CObject*, RwV3d*, float, int)
WEAK void* stub_obj_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_14(void*, void*, void*, void*, void*, void*) asm("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_"); // CProjectileInfo::AddProjectile(CEntity*, eWeaponType, CVector, float, CVector*, CEntity*)
WEAK void* stub_obj_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_15[0x1000] asm("_ZN17CVehicleModelInfo16ms_pRemapTextureE"); // CVehicleModelInfo::ms_pRemapTexture
WEAK void* stub_obj_16(void*, void*, void*, void*, void*, void*) asm("_ZN18CPtrNodeDoubleLinkdlEPv"); // CPtrNodeDoubleLink::operator delete(void*)
WEAK void* stub_obj_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_17(void*, void*, void*, void*, void*, void*) asm("_ZN18CPtrNodeDoubleLinknwEm"); // CPtrNodeDoubleLink::operator new(unsigned long)
WEAK void* stub_obj_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_18(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump"); // CVisibilityPlugins::GetClumpAlpha(RpClump*)
WEAK void* stub_obj_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_19(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi"); // CVisibilityPlugins::SetClumpAlpha(RpClump*, int)
WEAK void* stub_obj_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_20(void*, void*, void*, void*, void*, void*) asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi"); // CGenericGameStorage::_SaveDataToWorkBuffer(void*, int)
WEAK void* stub_obj_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_21(void*, void*, void*, void*, void*, void*) asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi"); // CGenericGameStorage::_LoadDataFromWorkBuffer(void*, int)
WEAK void* stub_obj_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_22(void*, void*, void*, void*, void*, void*) asm("_ZN20CObjectSaveStructure7ExtractEP7CObject"); // CObjectSaveStructure::Extract(CObject*)
WEAK void* stub_obj_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_23(void*, void*, void*, void*, void*, void*) asm("_ZN20CObjectSaveStructure9ConstructEP7CObject"); // CObjectSaveStructure::Construct(CObject*)
WEAK void* stub_obj_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_24(void*, void*, void*, void*, void*, void*) asm("_ZN22WaterCreatureManager_c25TryToFreeUpWaterCreaturesEi"); // WaterCreatureManager_c::TryToFreeUpWaterCreatures(int)
WEAK void* stub_obj_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_27[0x1000] asm("_ZN6CPools14ms_pObjectPoolE"); // CPools::ms_pObjectPool
WEAK void* stub_obj_28(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei"); // CRadar::ClearBlipForEntity(eBlipType, int)
WEAK void* stub_obj_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_29(void*, void*, void*, void*, void*, void*) asm("_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali"); // CRopes::RegisterRope(unsigned long long, unsigned int, CVector, bool, unsigned char, bool, CPhysical*, int)
WEAK void* stub_obj_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_30(void*, void*, void*, void*, void*, void*) asm("_ZN6CRopes15IsCarriedByRopeEP9CPhysical"); // CRopes::IsCarriedByRope(CPhysical*)
WEAK void* stub_obj_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_31(void*, void*, void*, void*, void*, void*) asm("_ZN6CRopes16FindPickUpHeightEP7CEntity"); // CRopes::FindPickUpHeight(CEntity*)
WEAK void* stub_obj_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_32[0x1000] asm("_ZN6CRopes6aRopesE"); // CRopes::aRopes
WEAK void* stub_obj_33(void*, void*, void*, void*, void*, void*) asm("_ZN6CRopes8FindRopeEy"); // CRopes::FindRope(unsigned long long)
WEAK void* stub_obj_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_34[0x1000] asm("_ZN6CTimer14m_FrameCounterE"); // CTimer::m_FrameCounter
WEAK alignas(16) char stub_obj_data_35[0x1000] asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // CTimer::m_snTimeInMilliseconds
WEAK alignas(16) char stub_obj_data_36[0x1000] asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE"); // CTimer::m_snPreviousTimeInMilliseconds
WEAK void* stub_obj_37(void*, void*, void*, void*, void*, void*) asm("_ZN6CTrain16FindNearestTrainE7CVectorb"); // CTrain::FindNearestTrain(CVector, bool)
WEAK void* stub_obj_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_38[0x1000] asm("_ZN6CWorld29ms_listObjectsWithControlCodeE"); // CWorld::ms_listObjectsWithControlCode
WEAK void* stub_obj_39(void*, void*, void*, void*, void*, void*) asm("_ZN7CEntity9IsVisibleEv"); // CEntity::IsVisible()
WEAK void* stub_obj_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_40(void*, void*, void*, void*, void*, void*) asm("_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf"); // CGarage::BuildRotatedDoorMatrix(CEntity*, float)
WEAK void* stub_obj_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_41(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages17IsModelIndexADoorEi"); // CGarages::IsModelIndexADoor(int)
WEAK void* stub_obj_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_42(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages19FindGarageForObjectEP7CObject"); // CGarages::FindGarageForObject(CObject*)
WEAK void* stub_obj_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_obj_data_43[0x1000] asm("_ZN8CGarages8aGaragesE"); // CGarages::aGarages
WEAK void* stub_obj_44(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf"); // CShadows::AddPermanentShadow(unsigned char, RwTexture*, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, unsigned int, float)
WEAK void* stub_obj_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_45(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb"); // CShadows::StoreShadowToBeRendered(unsigned char, RwTexture*, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, bool, float, CRealTimeShadow*, bool)
WEAK void* stub_obj_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_46(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind20SetLinksBridgeLightsEffffb"); // CPathFind::SetLinksBridgeLights(float, float, float, float, bool)
WEAK void* stub_obj_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_47(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical14ApplyMoveForceE7CVector"); // CPhysical::ApplyMoveForce(CVector)
WEAK void* stub_obj_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_48(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_"); // CPhysical::ApplyTurnForce(CVector, CVector)
WEAK void* stub_obj_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_49(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical15AddToMovingListEv"); // CPhysical::AddToMovingList()
WEAK void* stub_obj_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_50(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat"); // CPhysical::AttachEntityToEntity(CEntity*, CVector*, RtQuat*)
WEAK void* stub_obj_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_51(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh"); // CPhysical::CanPhysicalBeDamaged(eWeaponType, unsigned char*)
WEAK void* stub_obj_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_52(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical20RemoveFromMovingListEv"); // CPhysical::RemoveFromMovingList()
WEAK void* stub_obj_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_53(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysical8GetSpeedE7CVector"); // CPhysical::GetSpeed(CVector)
WEAK void* stub_obj_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_54(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysicalC2Ev"); // CPhysical::CPhysical()
WEAK void* stub_obj_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_55(void*, void*, void*, void*, void*, void*) asm("_ZN9CPhysicalD2Ev"); // CPhysical::~CPhysical()
WEAK void* stub_obj_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_57(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence14GetTaskJetPackEv"); // CPedIntelligence::GetTaskJetPack() const
WEAK void* stub_obj_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_obj_58(void*, void*, void*, void*, void*, void*) asm("_ZNK8CVehicle20GetVehicleAppearanceEv"); // CVehicle::GetVehicleAppearance() const
WEAK void* stub_obj_58(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CEntity batch.
WEAK void* stub_ent_0(void*, void*, void*, void*, void*, void*) asm("_Z13RpClumpRenderP7RpClump"); // RpClumpRender(RpClump*)
WEAK void* stub_ent_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_1(void*, void*, void*, void*, void*, void*) asm("_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType"); // RwFrameRotate(RwFrame*, RwV3d const*, float, RwOpCombineType)
WEAK void* stub_ent_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_2(void*, void*, void*, void*, void*, void*) asm("_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_"); // TransformPoint(RwV3d&, CSimpleTransform const&, RwV3d const&)
WEAK void* stub_ent_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_3(void*, void*, void*, void*, void*, void*) asm("_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType"); // RwFrameTranslate(RwFrame*, RwV3d const*, RwOpCombineType)
WEAK void* stub_ent_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_4(void*, void*, void*, void*, void*, void*) asm("_Z16RwRenderStateGet13RwRenderStatePv"); // RwRenderStateGet(RwRenderState, void*)
WEAK void* stub_ent_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_5(void*, void*, void*, void*, void*, void*) asm("_Z16RwRenderStateSet13RwRenderStatePv"); // RwRenderStateSet(RwRenderState, void*)
WEAK void* stub_ent_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_6(void*, void*, void*, void*, void*, void*) asm("_Z16TransformVectorsP5RwV3diRK16CSimpleTransformPKS_"); // TransformVectors(RwV3d*, int, CSimpleTransform const&, RwV3d const*)
WEAK void* stub_ent_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_7(void*, void*, void*, void*, void*, void*) asm("_Z16TransformVectorsP5RwV3diRK7CMatrixPKS_"); // TransformVectors(RwV3d*, int, CMatrix const&, RwV3d const*)
WEAK void* stub_ent_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_8(void*, void*, void*, void*, void*, void*) asm("_Z18RwFrameSetIdentityP7RwFrame"); // RwFrameSetIdentity(RwFrame*)
WEAK void* stub_ent_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_9(void*, void*, void*, void*, void*, void*) asm("_Z22GetPedAttractorManagerv"); // GetPedAttractorManager()
WEAK void* stub_ent_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_10(void*, void*, void*, void*, void*, void*) asm("_Z22MaterialUpdateUVAnimCBP10RpMaterialPv"); // MaterialUpdateUVAnimCB(RpMaterial*, void*)
WEAK void* stub_ent_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_11(void*, void*, void*, void*, void*, void*) asm("_Z25RpMatFXAtomicQueryEffectsP8RpAtomic"); // RpMatFXAtomicQueryEffects(RpAtomic*)
WEAK void* stub_ent_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_12(void*, void*, void*, void*, void*, void*) asm("_Z30RpHAnimHierarchyUpdateMatricesP16RpHAnimHierarchy"); // RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy*)
WEAK void* stub_ent_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_13(void*, void*, void*, void*, void*, void*) asm("_ZN10CGameLogic17LaRiotsActiveHereEv"); // CGameLogic::LaRiotsActiveHere()
WEAK void* stub_ent_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_14[0x1000] asm("_ZN10COcclusion16aActiveOccludersE"); // COcclusion::aActiveOccluders
WEAK alignas(16) char stub_ent_data_15[0x1000] asm("_ZN10COcclusion18NumActiveOccludersE"); // COcclusion::NumActiveOccluders
WEAK void* stub_ent_16(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming12RemoveEntityEP5CLinkIP7CEntityE"); // CStreaming::RemoveEntity(CLink<CEntity*>*)
WEAK void* stub_ent_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_17(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming12RenderEntityEP5CLinkIP7CEntityE"); // CStreaming::RenderEntity(CLink<CEntity*>*)
WEAK void* stub_ent_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_18(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming9AddEntityEP7CEntity"); // CStreaming::AddEntity(CEntity*)
WEAK void* stub_ent_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_19[0x1000] asm("_ZN10CTimeCycle13m_VectorToSunE"); // CTimeCycle::m_VectorToSun
WEAK void* stub_ent_23(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager10ResetAlphaEP7CEntity"); // CTagManager::ResetAlpha(CEntity*)
WEAK void* stub_ent_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_24(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager14RenderTagForPCEP8RpAtomic"); // CTagManager::RenderTagForPC(RpAtomic*)
WEAK void* stub_ent_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_25(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager5IsTagEPK7CEntity"); // CTagManager::IsTag(CEntity const*)
WEAK void* stub_ent_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_26(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager6AddTagEP7CEntity"); // CTagManager::AddTag(CEntity*)
WEAK void* stub_ent_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_27(void*, void*, void*, void*, void*, void*) asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_"); // CWaterLevel::GetWaterLevelNoWaves(float, float, float, float*, float*, float*)
WEAK void* stub_ent_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_29(void*, void*, void*, void*, void*, void*) asm("_ZN14CTrafficLights16IsMITrafficLightEi"); // CTrafficLights::IsMITrafficLight(int)
WEAK void* stub_ent_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_30(void*, void*, void*, void*, void*, void*) asm("_ZN14CTrafficLights18DisplayActualLightEP7CEntity"); // CTrafficLights::DisplayActualLight(CEntity*)
WEAK void* stub_ent_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_31(void*, void*, void*, void*, void*, void*) asm("_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_"); // CWindModifiers::FindWindModifier(CVector, float*, float*)
WEAK void* stub_ent_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_32[0x1000] asm("_ZN17CEntryExitManager17mp_poolEntryExitsE"); // CEntryExitManager::mp_poolEntryExits
WEAK void* stub_ent_33(void*, void*, void*, void*, void*, void*) asm("_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi"); // CEntryExitManager::FindNearestEntryExit(CVector2D const&, float, int)
WEAK void* stub_ent_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_34(void*, void*, void*, void*, void*, void*) asm("_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc"); // CEntryExitManager::AddOne(float, float, float, float, float, float, float, float, float, float, float, int, int, int, int, int, int, char const*)
WEAK void* stub_ent_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_35(void*, void*, void*, void*, void*, void*) asm("_ZN17CEntryExitManager9DeleteOneEi"); // CEntryExitManager::DeleteOne(int)
WEAK void* stub_ent_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_36(void*, void*, void*, void*, void*, void*) asm("_ZN17CScriptsForBrains39RequestAttractorScriptBrainWithThisNameEPKc"); // CScriptsForBrains::RequestAttractorScriptBrainWithThisName(char const*)
WEAK void* stub_ent_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_37(void*, void*, void*, void*, void*, void*) asm("_ZN17CScriptsForBrains52MarkAttractorScriptBrainWithThisNameAsNoLongerNeededEPKc"); // CScriptsForBrains::MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(char const*)
WEAK void* stub_ent_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_38(void*, void*, void*, void*, void*, void*) asm("_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_it"); // CCustomRoadsignMgr::CreateRoadsignAtomic(float, float, int, char*, char*, char*, char*, int, unsigned short)
WEAK void* stub_ent_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_40(void*, void*, void*, void*, void*, void*) asm("_ZN18CMotionBlurStreaks14RegisterStreakEmhhhh7CVectorS0_"); // CMotionBlurStreaks::RegisterStreak(unsigned long, unsigned char, unsigned char, unsigned char, unsigned char, CVector, CVector)
WEAK void* stub_ent_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_41(void*, void*, void*, void*, void*, void*) asm("_ZN18CPtrNodeSingleLinkdlEPv"); // CPtrNodeSingleLink::operator delete(void*)
WEAK void* stub_ent_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_42(void*, void*, void*, void*, void*, void*) asm("_ZN18CPtrNodeSingleLinknwEm"); // CPtrNodeSingleLink::operator new(unsigned long)
WEAK void* stub_ent_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_43[0x1000] asm("_ZN22CDamageAtomicModelInfo23m_bCreateDamagedVersionE"); // CDamageAtomicModelInfo::m_bCreateDamagedVersion
WEAK void* stub_ent_44(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c14CreateEntityFxEP7CEntityPcP5RwV3dP11RwMatrixTag"); // Fx_c::CreateEntityFx(CEntity*, char*, RwV3d*, RwMatrixTag*)
WEAK void* stub_ent_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_45(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c15DestroyEntityFxEP7CEntity"); // Fx_c::DestroyEntityFx(CEntity*)
WEAK void* stub_ent_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_46[0x1000] asm("_ZN5CDraw7ms_fFOVE"); // CDraw::ms_fFOV
WEAK alignas(16) char stub_ent_data_47[0x1000] asm("_ZN6CClock17ms_nGameClockDaysE"); // CClock::ms_nGameClockDays
WEAK alignas(16) char stub_ent_data_48[0x1000] asm("_ZN6CClock18ms_nGameClockHoursE"); // CClock::ms_nGameClockHours
WEAK alignas(16) char stub_ent_data_49[0x1000] asm("_ZN6CClock20ms_nGameClockMinutesE"); // CClock::ms_nGameClockMinutes
WEAK alignas(16) char stub_ent_data_50[0x1000] asm("_ZN6CClock20ms_nGameClockSecondsE"); // CClock::ms_nGameClockSeconds
WEAK void* stub_ent_51(void*, void*, void*, void*, void*, void*) asm("_ZN6CGlass31AskForObjectToBeRenderedInGlassEP7CEntity"); // CGlass::AskForObjectToBeRenderedInGlass(CEntity*)
WEAK void* stub_ent_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_52[0x1000] asm("_ZN6CTimer11m_CodePauseE"); // CTimer::m_CodePause
WEAK alignas(16) char stub_ent_data_53[0x1000] asm("_ZN6CTimer11m_UserPauseE"); // CTimer::m_UserPause
WEAK alignas(16) char stub_ent_data_54[0x1000] asm("_ZN6CTimer22ms_fTimeStepNonClippedE"); // CTimer::ms_fTimeStepNonClipped
WEAK alignas(16) char stub_ent_data_55[0x1000] asm("_ZN6CWorld15ms_aLodPtrListsE"); // CWorld::ms_aLodPtrLists
WEAK alignas(16) char stub_ent_data_56[0x1000] asm("_ZN6CWorld23ms_listMovingEntityPtrsE"); // CWorld::ms_listMovingEntityPtrs
WEAK void* stub_ent_58(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf"); // CCamera::IsSphereVisible(CVector const&, float)
WEAK void* stub_ent_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_59[0x1000] asm("_ZN7CObject18fDistToNearestTreeE"); // CObject::fDistToNearestTree
WEAK void* stub_ent_60(void*, void*, void*, void*, void*, void*) asm("_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb"); // CCoronas::RegisterCorona(unsigned long, CEntity*, unsigned char, unsigned char, unsigned char, unsigned char, CVector const&, float, float, RwTexture*, unsigned char, unsigned char, unsigned char, unsigned char, float, bool, float, bool, float, bool, bool)
WEAK void* stub_ent_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_61[0x1000] asm("_ZN8CCoronas8aCoronasE"); // CCoronas::aCoronas
WEAK void* stub_ent_62(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups13DoMineEffectsEP7CEntity"); // CPickups::DoMineEffects(CEntity*)
WEAK void* stub_ent_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_63(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups14DoMoneyEffectsEP7CEntity"); // CPickups::DoMoneyEffects(CEntity*)
WEAK void* stub_ent_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_64(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups15DoPickUpEffectsEP7CEntity"); // CPickups::DoPickUpEffects(CEntity*)
WEAK void* stub_ent_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_65(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups20DoCollectableEffectsEP7CEntity"); // CPickups::DoCollectableEffects(CEntity*)
WEAK void* stub_ent_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ent_66(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows18StoreShadowForPoleEP7CEntityfffffj"); // CShadows::StoreShadowForPole(CEntity*, float, float, float, float, float, unsigned int)
WEAK void* stub_ent_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ent_data_67[0x1000] asm("_ZN8CVehicle18m_aSpecialColModelE"); // CVehicle::m_aSpecialColModel
WEAK alignas(16) char stub_ent_data_68[0x1000] asm("_ZN8CWeather4RainE"); // CWeather::Rain
WEAK alignas(16) char stub_ent_data_69[0x1000] asm("_ZN8CWeather4WindE"); // CWeather::Wind
WEAK alignas(16) char stub_ent_data_70[0x1000] asm("_ZN8CWeather7WindDirE"); // CWeather::WindDir
WEAK alignas(16) char stub_ent_data_71[0x1000] asm("_ZN8CWeather8SunGlareE"); // CWeather::SunGlare
WEAK alignas(16) char stub_ent_data_72[0x1000] asm("_ZN8CWeather8WetRoadsE"); // CWeather::WetRoads
WEAK void* stub_ent_76(void*, void*, void*, void*, void*, void*) asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity"); // CPedAttractorManager::HasEmptySlot(C2dEffect const*, CEntity const*) const
WEAK void* stub_ent_76(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CPhysical batch.
WEAK void* stub_phy_0(void*, void*, void*, void*, void*, void*) asm("_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag"); // RtQuatConvertFromMatrix(RtQuat*, RwMatrixTag const*)
WEAK void* stub_phy_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_1(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones29DoExtraAirResistanceForPlayerEv"); // CCullZones::DoExtraAirResistanceForPlayer()
WEAK void* stub_phy_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_2(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle30GetAmbientRed_BeforeBrightnessEv"); // CTimeCycle::GetAmbientRed_BeforeBrightness()
WEAK void* stub_phy_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_3(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle31GetAmbientBlue_BeforeBrightnessEv"); // CTimeCycle::GetAmbientBlue_BeforeBrightness()
WEAK void* stub_phy_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_4(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle32GetAmbientGreen_BeforeBrightnessEv"); // CTimeCycle::GetAmbientGreen_BeforeBrightness()
WEAK void* stub_phy_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_5(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh"); // CAudioEngine::ReportCollision(CEntity*, CEntity*, unsigned char, unsigned char, CVector&, CVector*, float, float, unsigned char, unsigned char)
WEAK void* stub_phy_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_6(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine23ReportMissionAudioEventEtP7CObject"); // CAudioEngine::ReportMissionAudioEvent(unsigned short, CObject*)
WEAK void* stub_phy_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_7(void*, void*, void*, void*, void*, void*) asm("_ZN14CEntryInfoList5FlushEv"); // CEntryInfoList::Flush()
WEAK void* stub_phy_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_8(void*, void*, void*, void*, void*, void*) asm("_ZN14CEntryInfoNodedlEPv"); // CEntryInfoNode::operator delete(void*)
WEAK void* stub_phy_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_9(void*, void*, void*, void*, void*, void*) asm("_ZN14CEntryInfoNodenwEm"); // CEntryInfoNode::operator new(unsigned long)
WEAK void* stub_phy_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_10(void*, void*, void*, void*, void*, void*) asm("_ZN22CRealTimeShadowManager20ReturnRealTimeShadowEP15CRealTimeShadow"); // CRealTimeShadowManager::ReturnRealTimeShadow(CRealTimeShadow*)
WEAK void* stub_phy_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_11(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed14KillPedWithCarEP8CVehiclefb"); // CPed::KillPedWithCar(CVehicle*, float, bool)
WEAK void* stub_phy_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_12(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c19TriggerWaterHydrantER7CVector"); // Fx_c::TriggerWaterHydrant(CVector&)
WEAK void* stub_phy_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_13(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff"); // Fx_c::AddSparks(CVector&, CVector&, float, int, CVector, unsigned char, float, float)
WEAK void* stub_phy_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_14(void*, void*, void*, void*, void*, void*) asm("_ZN5CBike19CalculateLeanMatrixEv"); // CBike::CalculateLeanMatrix()
WEAK void* stub_phy_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_phy_data_15[0x1000] asm("_ZN6CCheat15m_aCheatsActiveE"); // CCheat::m_aCheatsActive
WEAK void* stub_phy_16(void*, void*, void*, void*, void*, void*) asm("_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b"); // CGlass::WindowRespondsToCollision(CEntity*, float, CVector, CVector, bool)
WEAK void* stub_phy_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_17(void*, void*, void*, void*, void*, void*) asm("_ZN6CGlass29WindowRespondsToSoftCollisionEP7CEntityf"); // CGlass::WindowRespondsToSoftCollision(CEntity*, float)
WEAK void* stub_phy_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_phy_data_18[0x1000] asm("_ZN6CWorld12bSecondShiftE"); // CWorld::bSecondShift
WEAK alignas(16) char stub_phy_data_19[0x1000] asm("_ZN6CWorld13m_aTempColPtsE"); // CWorld::m_aTempColPts
WEAK alignas(16) char stub_phy_data_20[0x1000] asm("_ZN6CWorld15SnookerTableMaxE"); // CWorld::SnookerTableMax
WEAK alignas(16) char stub_phy_data_21[0x1000] asm("_ZN6CWorld15SnookerTableMinE"); // CWorld::SnookerTableMin
WEAK alignas(16) char stub_phy_data_22[0x1000] asm("_ZN6CWorld22bNoMoreCollisionTorqueE"); // CWorld::bNoMoreCollisionTorque
WEAK void* stub_phy_23(void*, void*, void*, void*, void*, void*) asm("_ZN8CCarCtrl19FindGhostRoadHeightEP8CVehicle"); // CCarCtrl::FindGhostRoadHeight(CVehicle*)
WEAK void* stub_phy_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_24(void*, void*, void*, void*, void*, void*) asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle"); // CCarCtrl::SwitchVehicleToRealPhysics(CVehicle*)
WEAK void* stub_phy_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_25(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups15CreateSomeMoneyE7CVectori"); // CPickups::CreateSomeMoney(CVector, int)
WEAK void* stub_phy_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_phy_data_26[0x1000] asm("_ZN8CVehicle20m_fAirResistanceMultE"); // CVehicle::m_fAirResistanceMult
WEAK void* stub_phy_27(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence12GetTaskClimbEv"); // CPedIntelligence::GetTaskClimb() const
WEAK void* stub_phy_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_phy_28(void*, void*, void*, void*, void*, void*) asm("_ZmlRK7CMatrixS1_"); // operator*(CMatrix const&, CMatrix const&)
WEAK void* stub_phy_28(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with ProcObjects batch.
WEAK void* stub_proc_0(void*, void*, void*, void*, void*, void*) asm("_Z11RenderBeginP8RwRasterP11RwMatrixTagj"); // RenderBegin(RwRaster*, RwMatrixTag*, unsigned int)
WEAK void* stub_proc_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_proc_1(void*, void*, void*, void*, void*, void*) asm("_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii"); // RenderAddTri(float, float, float, float, float, float, float, float, float, float, float, float, float, float, float, int, int, int, int, int, int, int, int, int, int, int, int)
WEAK void* stub_proc_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_proc_2(void*, void*, void*, void*, void*, void*) asm("_Z14RwV3dNormalizeP5RwV3dPKS_"); // RwV3dNormalize(RwV3d*, RwV3d const*)
WEAK void* stub_proc_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_proc_3(void*, void*, void*, void*, void*, void*) asm("_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag"); // RwV3dTransformVector(RwV3d*, RwV3d const*, RwMatrixTag const*)
WEAK void* stub_proc_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_proc_4(void*, void*, void*, void*, void*, void*) asm("_Z9RenderEndv"); // RenderEnd()
WEAK void* stub_proc_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_proc_8(void*, void*, void*, void*, void*, void*) asm("_ZN12CPostEffects16IsVisionFXActiveEv"); // CPostEffects::IsVisionFXActive()
WEAK void* stub_proc_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_proc_9(void*, void*, void*, void*, void*, void*) asm("_ZN6CDebug8DebugLogEPKcz"); // CDebug::DebugLog(char const*, ...)
WEAK void* stub_proc_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_proc_data_16[0x1000] asm("_ZN7CObject14nNoTempObjectsE"); // CObject::nNoTempObjects

// Weak externals added with CPad batch.
WEAK void* stub_pad_0(void*, void*, void*, void*, void*, void*) asm("_Z10CapturePadj"); // CapturePad(unsigned int)
WEAK void* stub_pad_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_1(void*, void*, void*, void*, void*, void*) asm("_Z14OS_PointerLockb"); // OS_PointerLock(bool)
WEAK void* stub_pad_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_2(void*, void*, void*, void*, void*, void*) asm("_Z16SaveGameForPause10eSaveTypesPc"); // SaveGameForPause(eSaveTypes, char*)
WEAK void* stub_pad_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_3(void*, void*, void*, void*, void*, void*) asm("_Z17LIB_KeyboardState13OSKeyboardKey"); // LIB_KeyboardState(OSKeyboardKey)
WEAK void* stub_pad_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_4(void*, void*, void*, void*, void*, void*) asm("_Z17Menu_SaveSettingsv"); // Menu_SaveSettings()
WEAK void* stub_pad_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_5(void*, void*, void*, void*, void*, void*) asm("_Z20LIB_PointerGetButtonii"); // LIB_PointerGetButton(int, int)
WEAK void* stub_pad_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_6(void*, void*, void*, void*, void*, void*) asm("_Z23OS_GamepadAccelerometerPfS_S_"); // OS_GamepadAccelerometer(float*, float*, float*)
WEAK void* stub_pad_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_7(void*, void*, void*, void*, void*, void*) asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf"); // LIB_PointerGetCoordinates(int, int*, int*, float*)
WEAK void* stub_pad_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_8(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed14SetWantedLevelEi"); // CPlayerPed::SetWantedLevel(int)
WEAK void* stub_pad_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_9(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed17ClearWeaponTargetEv"); // CPlayerPed::ClearWeaponTarget()
WEAK void* stub_pad_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pad_data_10[0x1000] asm("_ZN12CCutsceneMgr10ms_runningE"); // CCutsceneMgr::ms_running
WEAK void* stub_pad_11(void*, void*, void*, void*, void*, void*) asm("_ZN12CHIDJoystick11GetButtonIDE10HIDMapping"); // CHIDJoystick::GetButtonID(HIDMapping)
WEAK void* stub_pad_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pad_data_14[0x1000] asm("_ZN14MobileSettings8settingsE"); // MobileSettings::settings
WEAK void* stub_pad_15(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface10IsHeldDownENS_9WidgetIDsEi"); // CTouchInterface::IsHeldDown(CTouchInterface::WidgetIDs, int)
WEAK void* stub_pad_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_16(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface12IsSwipedLeftENS_9WidgetIDsEi"); // CTouchInterface::IsSwipedLeft(CTouchInterface::WidgetIDs, int)
WEAK void* stub_pad_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_17(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface13GetNumTouchesEv"); // CTouchInterface::GetNumTouches()
WEAK void* stub_pad_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_18(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface13IsSwipedRightENS_9WidgetIDsEi"); // CTouchInterface::IsSwipedRight(CTouchInterface::WidgetIDs, int)
WEAK void* stub_pad_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_19(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi"); // CTouchInterface::IsDoubleTapped(CTouchInterface::WidgetIDs, bool, int)
WEAK void* stub_pad_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_20(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface15ClearTapHistoryENS_9WidgetIDsE"); // CTouchInterface::ClearTapHistory(CTouchInterface::WidgetIDs)
WEAK void* stub_pad_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_21(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface22AnyWidgetsUsingAltBackEv"); // CTouchInterface::AnyWidgetsUsingAltBack()
WEAK void* stub_pad_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_22(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di"); // CTouchInterface::IsTouched(CTouchInterface::WidgetIDs, CVector2D*, int)
WEAK void* stub_pad_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_23(void*, void*, void*, void*, void*, void*) asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj"); // CWidgetHelpText::ConditionSatisfied(unsigned int)
WEAK void* stub_pad_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_24(void*, void*, void*, void*, void*, void*) asm("_ZN17CWidgetPlayerInfo23PassesDisplayConditionsEv"); // CWidgetPlayerInfo::PassesDisplayConditions()
WEAK void* stub_pad_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_26(void*, void*, void*, void*, void*, void*) asm("_ZN24CControllerConfigManager18AffectPadFromMouseEv"); // CControllerConfigManager::AffectPadFromMouse()
WEAK void* stub_pad_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_27(void*, void*, void*, void*, void*, void*) asm("_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv"); // CControllerConfigManager::AffectPadFromKeyBoard()
WEAK void* stub_pad_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_28(void*, void*, void*, void*, void*, void*) asm("_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv"); // CControllerConfigManager::ClearSimButtonPressCheckers()
WEAK void* stub_pad_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_29(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam22Using3rdPersonMouseCamEv"); // CCam::Using3rdPersonMouseCam()
WEAK void* stub_pad_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_30(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID10ImplementsE10HIDMapping"); // CHID::Implements(HIDMapping)
WEAK void* stub_pad_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_31(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID10IsReleasedE10HIDMapping"); // CHID::IsReleased(HIDMapping)
WEAK void* stub_pad_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pad_data_32[0x1000] asm("_ZN4CHID11m_pInstanceE"); // CHID::m_pInstance
WEAK void* stub_pad_33(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID12GetInputTypeEv"); // CHID::GetInputType()
WEAK void* stub_pad_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_34(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID15MappingIsAnalogE10HIDMapping"); // CHID::MappingIsAnalog(HIDMapping)
WEAK void* stub_pad_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_35(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID17IsPressedNegativeE10HIDMapping"); // CHID::IsPressedNegative(HIDMapping)
WEAK void* stub_pad_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_36(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID17IsPressedPositiveE10HIDMapping"); // CHID::IsPressedPositive(HIDMapping)
WEAK void* stub_pad_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pad_data_37[0x1000] asm("_ZN4CHID20currentInstanceIndexE"); // CHID::currentInstanceIndex
WEAK void* stub_pad_38(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID27Use360ClassicVitalStatsHackEv"); // CHID::Use360ClassicVitalStatsHack()
WEAK void* stub_pad_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_39(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID9IsPressedE10HIDMappingPf"); // CHID::IsPressed(HIDMapping, float*)
WEAK void* stub_pad_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pad_data_40[0x1000] asm("_ZN4CHud18bDrawingVitalStatsE"); // CHud::bDrawingVitalStats
WEAK void* stub_pad_41(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed14GetWeaponSkillEv"); // CPed::GetWeaponSkill()
WEAK void* stub_pad_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_42(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity"); // CPed::SetWeaponLockOnTarget(CEntity*)
WEAK void* stub_pad_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_43(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b"); // CPed::GetHeadAndFootPositions(CVector&, CVector&, bool)
WEAK void* stub_pad_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_44(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb"); // CPed::GetTransformedBonePosition(RwV3d&, unsigned int, bool)
WEAK void* stub_pad_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pad_data_45[0x1000] asm("_ZN6CRopes19PlayerControlsCraneE"); // CRopes::PlayerControlsCrane
WEAK void* stub_pad_46(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb"); // CWorld::ProcessLineOfSight(CVector const&, CVector const&, CColPoint&, CEntity*&, bool, bool, bool, bool, bool, bool, bool, bool)
WEAK void* stub_pad_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_47(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera17IsTargetingActiveEv"); // CCamera::IsTargetingActive()
WEAK void* stub_pad_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_48(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss"); // CCamera::SetNewPlayerWeaponMode(short, short, short)
WEAK void* stub_pad_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_49(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera24Using1stPersonWeaponModeEv"); // CCamera::Using1stPersonWeaponMode()
WEAK void* stub_pad_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_50(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_"); // CCamera::Find3rdPersonCamTargetVector(float, CVector, CVector&, CVector&)
WEAK void* stub_pad_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_51(void*, void*, void*, void*, void*, void*) asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb"); // CSprite::CalcScreenCoors(RwV3d const&, RwV3d*, float*, float*, bool, bool)
WEAK void* stub_pad_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_52(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted21SetMaximumWantedLevelEi"); // CWanted::SetMaximumWantedLevel(int)
WEAK void* stub_pad_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_53(void*, void*, void*, void*, void*, void*) asm("_ZN7CWidget10GetEnabledEv"); // CWidget::GetEnabled()
WEAK void* stub_pad_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_54(void*, void*, void*, void*, void*, void*) asm("_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh"); // CCarCtrl::CreateCarForScript(int, CVector, unsigned char)
WEAK void* stub_pad_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_55(void*, void*, void*, void*, void*, void*) asm("_ZN9CGangWars14GangWarGoingOnEv"); // CGangWars::GangWarGoingOn()
WEAK void* stub_pad_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_56(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_"); // CMessages::AddToPreviousBriefArray(char const*, unsigned short*, int, int, int, int, int, int, unsigned short*)
WEAK void* stub_pad_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_57(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence11GetTaskSwimEv"); // CPedIntelligence::GetTaskSwim() const
WEAK void* stub_pad_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_58(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence17GetUsingParachuteEv"); // CPedIntelligence::GetUsingParachute() const
WEAK void* stub_pad_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_59(void*, void*, void*, void*, void*, void*) asm("_ZNK8CVehicle11IsPassengerEPK4CPed"); // CVehicle::IsPassenger(CPed const*) const
WEAK void* stub_pad_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pad_60(void*, void*, void*, void*, void*, void*) asm("_ZNK8CVehicle8IsDriverEPK4CPed"); // CVehicle::IsDriver(CPed const*) const
WEAK void* stub_pad_60(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CWorld batch.
WEAK void* stub_world_0(void*, void*, void*, void*, void*, void*) asm("_Z16FindPlayerWantedi"); // FindPlayerWanted(int)
WEAK void* stub_world_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_world_data_2[0x1000] asm("_ZN10CCollision27ms_iProcessLineNumCrossingsE"); // CCollision::ms_iProcessLineNumCrossings
WEAK void* stub_world_3(void*, void*, void*, void*, void*, void*) asm("_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf"); // CExplosion::RemoveAllExplosionsInArea(CVector, float)
WEAK void* stub_world_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_4(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed"); // CPedGroups::GetPedsGroup(CPed const*)
WEAK void* stub_world_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_world_data_5[0x1000] asm("_ZN10CPedGroups15ms_activeGroupsE"); // CPedGroups::ms_activeGroups
WEAK void* stub_world_6(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups7ProcessEv"); // CPedGroups::Process()
WEAK void* stub_world_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_world_data_7[0x1000] asm("_ZN10CPedGroups9ms_groupsE"); // CPedGroups::ms_groups
WEAK void* stub_world_8(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup3AddER6CEventb"); // CEventGroup::Add(CEvent&, bool)
WEAK void* stub_world_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_9(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup5FlushEb"); // CEventGroup::Flush(bool)
WEAK void* stub_world_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_10(void*, void*, void*, void*, void*, void*) asm("_ZN11CPlayerInfo7ProcessEi"); // CPlayerInfo::Process(int)
WEAK void* stub_world_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_11(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation31ConvertAllObjectsToDummyObjectsEv"); // CPopulation::ConvertAllObjectsToDummyObjects()
WEAK void* stub_world_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_12(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation9RemovePedEP4CPed"); // CPopulation::RemovePed(CPed*)
WEAK void* stub_world_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_14(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager8GetAlphaEP7CEntity"); // CTagManager::GetAlpha(CEntity*)
WEAK void* stub_world_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_15(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager8SetAlphaEP7CEntityh"); // CTagManager::SetAlpha(CEntity*, unsigned char)
WEAK void* stub_world_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_world_data_16[0x1000] asm("_ZN12CCutsceneMgr19ms_pCutsceneObjectsE"); // CCutsceneMgr::ms_pCutsceneObjects
WEAK alignas(16) char stub_world_data_17[0x1000] asm("_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE"); // CCutsceneMgr::ms_cutsceneLoadStatus
WEAK void* stub_world_18(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb"); // CEventDamage::CEventDamage(CEntity*, unsigned int, eWeaponType, ePedPieceTypes, unsigned char, bool, bool)
WEAK void* stub_world_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_19(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDamageD1Ev"); // CEventDamage::~CEventDamage()
WEAK void* stub_world_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_20(void*, void*, void*, void*, void*, void*) asm("_ZN12CFireManager15ExtinguishPointE7CVectorf"); // CFireManager::ExtinguishPoint(CVector, float)
WEAK void* stub_world_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_21(void*, void*, void*, void*, void*, void*) asm("_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf"); // CFireManager::GetNumFiresInRange(CVector*, float)
WEAK void* stub_world_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_22(void*, void*, void*, void*, void*, void*) asm("_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah"); // CFireManager::StartFire(CVector, float, unsigned char, CEntity*, unsigned int, signed char, unsigned char)
WEAK void* stub_world_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_23(void*, void*, void*, void*, void*, void*) asm("_ZN12CFireManager9StartFireEP7CEntityS1_fhja"); // CFireManager::StartFire(CEntity*, CEntity*, float, unsigned char, unsigned int, signed char)
WEAK void* stub_world_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_26(void*, void*, void*, void*, void*, void*) asm("_ZN13CPedModelInfo25AnimatePedColModelSkinnedEPvS0_"); // CPedModelInfo::AnimatePedColModelSkinned(void*, void*)
WEAK void* stub_world_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_28(void*, void*, void*, void*, void*, void*) asm("_ZN15CProjectileInfo20RemoveAllProjectilesEv"); // CProjectileInfo::RemoveAllProjectiles()
WEAK void* stub_world_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_29(void*, void*, void*, void*, void*, void*) asm("_ZN15CProjectileInfo26RemoveDetonatorProjectilesEv"); // CProjectileInfo::RemoveDetonatorProjectiles()
WEAK void* stub_world_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_30(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence19ProcessAfterProcColEv"); // CPedIntelligence::ProcessAfterProcCol()
WEAK void* stub_world_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_31(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence21ProcessAfterPreRenderEv"); // CPedIntelligence::ProcessAfterPreRender()
WEAK void* stub_world_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_32(void*, void*, void*, void*, void*, void*) asm("_ZN16IKChainManager_c6UpdateEf"); // IKChainManager_c::Update(float)
WEAK void* stub_world_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_34(void*, void*, void*, void*, void*, void*) asm("_ZN17CEventGlobalGroup16AddEventsToGroupEPv"); // CEventGlobalGroup::AddEventsToGroup(void*)
WEAK void* stub_world_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_35(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleRecording30SaveOrRetrieveDataForThisFrameEv"); // CVehicleRecording::SaveOrRetrieveDataForThisFrame()
WEAK void* stub_world_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_36(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBikeC1EP8CVehicle7CVectorS2_ff11eWeaponTypeffPvbb"); // CEventKnockOffBike::CEventKnockOffBike(CVehicle*, CVector, CVector, float, float, eWeaponType, float, float, void*, bool, bool)
WEAK void* stub_world_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_37(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBikeD1Ev"); // CEventKnockOffBike::~CEventKnockOffBike()
WEAK void* stub_world_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_38(void*, void*, void*, void*, void*, void*) asm("_ZN18CPtrListDoubleLink5FlushEv"); // CPtrListDoubleLink::Flush()
WEAK void* stub_world_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_39(void*, void*, void*, void*, void*, void*) asm("_ZN18CPtrListSingleLink5FlushEv"); // CPtrListSingleLink::Flush()
WEAK void* stub_world_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_40(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventScriptCommandC1EiP5CTaskb"); // CEventScriptCommand::CEventScriptCommand(int, CTask*, bool)
WEAK void* stub_world_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_41(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventScriptCommandD1Ev"); // CEventScriptCommand::~CEventScriptCommand()
WEAK void* stub_world_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_46(void*, void*, void*, void*, void*, void*) asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb"); // CPedDamageResponseCalculator::ComputeDamageResponse(CPed*, CPedDamageResponse&, bool)
WEAK void* stub_world_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_47(void*, void*, void*, void*, void*, void*) asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb"); // CPedDamageResponseCalculator::CPedDamageResponseCalculator(CEntity const*, float, eWeaponType, ePedPieceTypes, bool)
WEAK void* stub_world_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_48(void*, void*, void*, void*, void*, void*) asm("_ZN28CPedDamageResponseCalculatorD1Ev"); // CPedDamageResponseCalculator::~CPedDamageResponseCalculator()
WEAK void* stub_world_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_49(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed12CanBeDeletedEv"); // CPed::CanBeDeleted()
WEAK void* stub_world_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_50(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed17GetLocalDirectionERK9CVector2D"); // CPed::GetLocalDirection(CVector2D const&)
WEAK void* stub_world_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_51(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed19PositionAttachedPedEv"); // CPed::PositionAttachedPed()
WEAK void* stub_world_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_52(void*, void*, void*, void*, void*, void*) asm("_ZN5CTaskdlEPv"); // CTask::operator delete(void*)
WEAK void* stub_world_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_53(void*, void*, void*, void*, void*, void*) asm("_ZN5CTasknwEm"); // CTask::operator new(unsigned long)
WEAK void* stub_world_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_54(void*, void*, void*, void*, void*, void*) asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed"); // CCrime::ReportCrime(eCrimeType, CEntity*, CPed*)
WEAK void* stub_world_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_55(void*, void*, void*, void*, void*, void*) asm("_ZN6CGlass25WindowRespondsToExplosionEP7CEntityRK7CVector"); // CGlass::WindowRespondsToExplosion(CEntity*, CVector const&)
WEAK void* stub_world_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_world_data_56[0x1000] asm("_ZN6CPools13ms_pDummyPoolE"); // CPools::ms_pDummyPool
WEAK void* stub_world_57(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools15CheckPoolsEmptyEv"); // CPools::CheckPoolsEmpty()
WEAK void* stub_world_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_world_data_58[0x1000] asm("_ZN6CTimer21bSkipProcessThisFrameE"); // CTimer::bSkipProcessThisFrame
WEAK void* stub_world_59(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted16RemovePursuitCopEP4CPed"); // CWanted::RemovePursuitCop(CPed*)
WEAK void* stub_world_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_60(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi"); // CWeapon::GenerateDamageEvent(CPed*, CEntity*, eWeaponType, int, ePedPieceTypes, int)
WEAK void* stub_world_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_61(void*, void*, void*, void*, void*, void*) asm("_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle"); // CCarCtrl::IsThisVehicleInteresting(CVehicle*)
WEAK void* stub_world_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_62(void*, void*, void*, void*, void*, void*) asm("_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle"); // CCarCtrl::RemoveFromInterestingVehicleList(CVehicle*)
WEAK void* stub_world_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_63(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages26IsPointWithinHideOutGarageER7CVector"); // CGarages::IsPointWithinHideOutGarage(CVector&)
WEAK void* stub_world_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_64(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages33StoreCarInNearestImpoundingGarageEP8CVehicle"); // CGarages::StoreCarInNearestImpoundingGarage(CVehicle*)
WEAK void* stub_world_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_65(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups24RemoveUnnecessaryPickupsERK7CVectorf"); // CPickups::RemoveUnnecessaryPickups(CVector const&, float)
WEAK void* stub_world_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_66(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups6ReInitEv"); // CPickups::ReInit()
WEAK void* stub_world_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_67(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows13TidyUpShadowsEv"); // CShadows::TidyUpShadows()
WEAK void* stub_world_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_68(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector"); // CVehicle::InflictDamage(CEntity*, eWeaponType, float, CVector)
WEAK void* stub_world_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_69(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle15RemovePassengerEP4CPed"); // CVehicle::RemovePassenger(CPed*)
WEAK void* stub_world_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_70(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle17ExtinguishCarFireEv"); // CVehicle::ExtinguishCarFire()
WEAK void* stub_world_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_71(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore10InitialiseEv"); // CIplStore::Initialise()
WEAK void* stub_world_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_72(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore8ShutdownEv"); // CIplStore::Shutdown()
WEAK void* stub_world_72(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_73(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages7ProcessEv"); // CMessages::Process()
WEAK void* stub_world_73(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_74(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb"); // CPathFind::FindNodeClosestToCoors(CVector, unsigned char, float, bool, bool, bool, bool, bool)
WEAK void* stub_world_74(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_75(void*, void*, void*, void*, void*, void*) asm("_ZNK12CEventDamage10AffectsPedEP4CPed"); // CEventDamage::AffectsPed(CPed*) const
WEAK void* stub_world_75(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_76(void*, void*, void*, void*, void*, void*) asm("_ZNK12CTaskManager13GetActiveTaskEv"); // CTaskManager::GetActiveTask() const
WEAK void* stub_world_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_77(void*, void*, void*, void*, void*, void*) asm("_ZNK19CPedGroupMembership10IsFollowerEPK4CPed"); // CPedGroupMembership::IsFollower(CPed const*) const
WEAK void* stub_world_77(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_78(void*, void*, void*, void*, void*, void*) asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // CPedGroupMembership::GetLeader() const
WEAK void* stub_world_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_79(void*, void*, void*, void*, void*, void*) asm("_ZNK4CPed7IsAliveEv"); // CPed::IsAlive() const
WEAK void* stub_world_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_world_80(void*, void*, void*, void*, void*, void*) asm("_ZNK8CVehicle12CanBeDeletedEv"); // CVehicle::CanBeDeleted() const
WEAK void* stub_world_80(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CStats batch.
WEAK void* stub_stats_0(void*, void*, void*, void*, void*, void*) asm("_Z12GxtCharStrcpyPtPKt"); // GxtCharStrcp(unsigned long long, unsigned short*, unsigned short const*)
WEAK void* stub_stats_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_1(void*, void*, void*, void*, void*, void*) asm("_Z14AsciiToGxtCharPKcPt"); // AsciiToGxtChar(char const*, unsigned short*)
WEAK void* stub_stats_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_2(void*, void*, void*, void*, void*, void*) asm("_Z14GxtCharToAsciiPtt"); // GxtCharToAscii(unsigned short*, unsigned short)
WEAK void* stub_stats_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stats_data_3[0x1000] asm("_ZN10CGameLogic16IsCoopGameGoingOnEv"); // _ZN10CGameLogic16IsCoopGameGoingOnEv
WEAK alignas(16) char stub_stats_data_4[0x1000] asm("_ZN11CTagManager11ms_numTagsE"); // _ZN11CTagManager11ms_numTagsE
WEAK alignas(16) char stub_stats_data_5[0x1000] asm("_ZN11CTagManager13ms_numTaggedE"); // _ZN11CTagManager13ms_numTaggedE
WEAK void* stub_stats_6(void*, void*, void*, void*, void*, void*) asm("_ZN11CTagManager19GetPercentageTaggedEv"); // CTagManager::GetPercentageTagged()
WEAK void* stub_stats_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_8(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine22GetRadioStationNameKeyEaPc"); // CAudioEngine::GetRadioStationNameKey(signed char, char*)
WEAK void* stub_stats_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_9(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine26GetRadioStationListenTimesEv"); // CAudioEngine::GetRadioStationListenTimes()
WEAK void* stub_stats_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_10(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation10GermanGameEv"); // CLocalisation::GermanGame()
WEAK void* stub_stats_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_11(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation6MetricEv"); // CLocalisation::Metric()
WEAK void* stub_stats_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stats_data_12[0x1000] asm("_ZN14CLoadingScreen9m_bActiveE"); // CLoadingScreen::m_bActive
WEAK alignas(16) char stub_stats_data_13[0x1000] asm("_ZN17CStuntJumpManager11m_iNumJumpsE"); // CStuntJumpManager::m_iNumJumps
WEAK void* stub_stats_14(void*, void*, void*, void*, void*, void*) asm("_ZN4CHud24SetHelpMessageStatUpdateEhtff"); // CHud::SetHelpMessageStatUpdate(unsigned char, unsigned short, float, float)
WEAK void* stub_stats_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stats_15(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed14GetWeaponSkillE11eWeaponType"); // CPed::GetWeaponSkill(eWeaponType)
WEAK void* stub_stats_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stats_data_16[0x1000] asm("_ZN5CFont26FilterOutTokensFromStringEPt"); // _ZN5CFont26FilterOutTokensFromStringEPt
WEAK alignas(16) char stub_stats_data_17[0x1000] asm("_ZN6CCheat19m_bHasPlayerCheatedE"); // CCheat::m_bHasPlayerCheated
WEAK alignas(16) char stub_stats_data_18[0x1000] asm("_ZN9CGangWars11GangRatingsE"); // CGangWars::GangRatings
WEAK alignas(16) char stub_stats_data_19[0x1000] asm("_ZN9CGangWars18GangRatingStrengthE"); // CGangWars::GangRatingStrength
WEAK alignas(16) char stub_stats_data_20[0x1000] asm("_ZN9CGangWars30TerritoryUnderControlPercentageE"); // _ZN9CGangWars30TerritoryUnderControlPercentageE

// Weak externals added with CStreaming batch.
WEAK void* stub_stream_0(void*, void*, void*, void*, void*, void*) asm("_Z12CdStreamOpenPKcb"); // CdStreamOpen(char const*, bool)
WEAK void* stub_stream_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_1(void*, void*, void*, void*, void*, void*) asm("_Z12CdStreamReadiPvjj"); // CdStreamRead(int, void*, unsigned int, unsigned int)
WEAK void* stub_stream_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_2(void*, void*, void*, void*, void*, void*) asm("_Z12CdStreamSynci"); // CdStreamSync(int)
WEAK void* stub_stream_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_3(void*, void*, void*, void*, void*, void*) asm("_Z13RtDictDestroyP6RtDict"); // RtDictDestroy(RtDict*)
WEAK void* stub_stream_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_4(void*, void*, void*, void*, void*, void*) asm("_Z14OS_MutexObtainPv"); // OS_MutexObtain(void*)
WEAK void* stub_stream_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_5(void*, void*, void*, void*, void*, void*) asm("_Z15IsLowSpecDevicev"); // IsLowSpecDevice()
WEAK void* stub_stream_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_6(void*, void*, void*, void*, void*, void*) asm("_Z15OS_MutexReleasePv"); // OS_MutexRelease(void*)
WEAK void* stub_stream_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_7(void*, void*, void*, void*, void*, void*) asm("_Z16Pump_SwapBuffersv"); // Pump_SwapBuffers()
WEAK void* stub_stream_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_8(void*, void*, void*, void*, void*, void*) asm("_Z17CdStreamGetStatusi"); // CdStreamGetStatus(int)
WEAK void* stub_stream_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_9(void*, void*, void*, void*, void*, void*) asm("_Z19CdStreamGetLastPosnv"); // CdStreamGetLastPosn()
WEAK void* stub_stream_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_10(void*, void*, void*, void*, void*, void*) asm("_Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv"); // _rwStreamInitialize(RwStream*, int, RwStreamType, RwStreamAccessType, void const*)
WEAK void* stub_stream_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_11(void*, void*, void*, void*, void*, void*) asm("_Z22RpClumpGtaCancelStreamv"); // RpClumpGtaCancelStream()
WEAK void* stub_stream_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_12(void*, void*, void*, void*, void*, void*) asm("_Z23emu_ArraysShareResourceh"); // emu_ArraysShareResource(unsigned char)
WEAK void* stub_stream_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_13(void*, void*, void*, void*, void*, void*) asm("_Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict"); // RtDictSchemaSetCurrentDict(RtDictSchema*, RtDict*)
WEAK void* stub_stream_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_14(void*, void*, void*, void*, void*, void*) asm("_Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream"); // RtDictSchemaStreamReadDict(RtDictSchema*, RwStream*)
WEAK void* stub_stream_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_15(void*, void*, void*, void*, void*, void*) asm("_Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo"); // RwStreamReadChunkHeaderInfo(RwStream*, RwChunkHeaderInfo*)
WEAK void* stub_stream_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_16(void*, void*, void*, void*, void*, void*) asm("_ZN10CDirectory7AddItemERKNS_13DirectoryInfoE"); // CDirectory::AddItem(CDirectory::DirectoryInfo const&)
WEAK void* stub_stream_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_17(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader13LoadClumpFileEP8RwStreamj"); // CFileLoader::LoadClumpFile(RwStream*, unsigned int)
WEAK void* stub_stream_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_18(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader14LoadAtomicFileEP8RwStreamj"); // CFileLoader::LoadAtomicFile(RwStream*, unsigned int)
WEAK void* stub_stream_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_19(void*, void*, void*, void*, void*, void*) asm("_ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj"); // CFileLoader::FinishLoadClumpFile(RwStream*, unsigned int)
WEAK void* stub_stream_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_20[0x1000] asm("_ZN11CPopulation11m_CarGroupsE"); // CPopulation::m_CarGroups
WEAK alignas(16) char stub_stream_data_21[0x1000] asm("_ZN11CPopulation11m_PedGroupsE"); // CPopulation::m_PedGroups
WEAK alignas(16) char stub_stream_data_22[0x1000] asm("_ZN11CPopulation13m_LoadedBoatsE"); // CPopulation::m_LoadedBoats
WEAK alignas(16) char stub_stream_data_23[0x1000] asm("_ZN11CPopulation16CurrentWorldZoneE"); // CPopulation::CurrentWorldZone
WEAK alignas(16) char stub_stream_data_24[0x1000] asm("_ZN11CPopulation16m_LoadedGangCarsE"); // CPopulation::m_LoadedGangCars
WEAK alignas(16) char stub_stream_data_25[0x1000] asm("_ZN11CPopulation17m_nNumCarsInGroupE"); // CPopulation::m_nNumCarsInGroup
WEAK alignas(16) char stub_stream_data_26[0x1000] asm("_ZN11CPopulation17m_nNumPedsInGroupE"); // CPopulation::m_nNumPedsInGroup
WEAK alignas(16) char stub_stream_data_27[0x1000] asm("_ZN11CPopulation18m_TranslationArrayE"); // CPopulation::m_TranslationArray
WEAK void* stub_stream_28(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation19ManageAllPopulationEv"); // CPopulation::ManageAllPopulation()
WEAK void* stub_stream_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_29[0x1000] asm("_ZN11CPopulation23m_AppropriateLoadedCarsE"); // CPopulation::m_AppropriateLoadedCars
WEAK alignas(16) char stub_stream_data_30[0x1000] asm("_ZN11CPopulation25m_InAppropriateLoadedCarsE"); // CPopulation::m_InAppropriateLoadedCars
WEAK void* stub_stream_31(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation30LoadSpecificDriverModelsForCarEi"); // CPopulation::LoadSpecificDriverModelsForCar(int)
WEAK void* stub_stream_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_32(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation32RemoveSpecificDriverModelsForCarEi"); // CPopulation::RemoveSpecificDriverModelsForCar(int)
WEAK void* stub_stream_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_33(void*, void*, void*, void*, void*, void*) asm("_ZN11CTheScripts13RemoveThisPedEP4CPed"); // CTheScripts::RemoveThisPed(CPed*)
WEAK void* stub_stream_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_34[0x1000] asm("_ZN11CTheScripts15StreamedScriptsE"); // CTheScripts::StreamedScripts
WEAK void* stub_stream_35(void*, void*, void*, void*, void*, void*) asm("_ZN11RenderQueue5FlushEv"); // RenderQueue::Flush()
WEAK void* stub_stream_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_36(void*, void*, void*, void*, void*, void*) asm("_ZN11RenderQueue7ProcessEv"); // RenderQueue::Process()
WEAK void* stub_stream_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_37[0x1000] asm("_ZN12CAnimManager14ms_aAnimBlocksE"); // CAnimManager::ms_aAnimBlocks
WEAK alignas(16) char stub_stream_data_38[0x1000] asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE"); // CCutsceneMgr::ms_cutsceneProcessing
WEAK alignas(16) char stub_stream_data_39[0x1000] asm("_ZN12CPostEffects12m_bRadiosityE"); // CPostEffects::m_bRadiosity
WEAK alignas(16) char stub_stream_data_40[0x1000] asm("_ZN12CPostEffects18m_colourTopVOffsetE"); // CPostEffects::m_colourTopVOffset
WEAK alignas(16) char stub_stream_data_41[0x1000] asm("_ZN12CPostEffects19m_colourLeftUOffsetE"); // CPostEffects::m_colourLeftUOffset
WEAK alignas(16) char stub_stream_data_42[0x1000] asm("_ZN12CPostEffects20m_colourRightUOffsetE"); // CPostEffects::m_colourRightUOffset
WEAK alignas(16) char stub_stream_data_43[0x1000] asm("_ZN12CPostEffects21m_colourBottomVOffsetE"); // CPostEffects::m_colourBottomVOffset
WEAK alignas(16) char stub_stream_data_44[0x1000] asm("_ZN12CPostEffects26SCREEN_EXTRA_MULT_BASE_CAPE"); // CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP
WEAK alignas(16) char stub_stream_data_45[0x1000] asm("_ZN12CPostEffects27SCREEN_EXTRA_MULT_BASE_MULTE"); // CPostEffects::SCREEN_EXTRA_MULT_BASE_MULT
WEAK alignas(16) char stub_stream_data_46[0x1000] asm("_ZN12CPostEffects29SCREEN_EXTRA_MULT_CHANGE_RATEE"); // CPostEffects::SCREEN_EXTRA_MULT_CHANGE_RATE
WEAK void* stub_stream_47(void*, void*, void*, void*, void*, void*) asm("_ZN14CLoadingScreen15DisplayPCScreenEv"); // CLoadingScreen::DisplayPCScreen()
WEAK void* stub_stream_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_48(void*, void*, void*, void*, void*, void*) asm("_ZN14CLoadingScreen5PauseEv"); // CLoadingScreen::Pause()
WEAK void* stub_stream_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_49(void*, void*, void*, void*, void*, void*) asm("_ZN14CLoadingScreen8ContinueEv"); // CLoadingScreen::Continue()
WEAK void* stub_stream_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_56(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts10InitialiseEv"); // CStreamedScripts::Initialise()
WEAK void* stub_stream_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_57(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts12ReInitialiseEv"); // CStreamedScripts::ReInitialise()
WEAK void* stub_stream_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_58(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts14RegisterScriptEPKc"); // CStreamedScripts::RegisterScript(char const*)
WEAK void* stub_stream_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_59(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami"); // CStreamedScripts::LoadStreamedScript(RwStream*, int)
WEAK void* stub_stream_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_60(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi"); // CStreamedScripts::RemoveStreamedScriptFromMemory(int)
WEAK void* stub_stream_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_61[0x1000] asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE"); // CVehicleModelInfo::ms_linkedUpgrades
WEAK void* stub_stream_62(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleRecording21RegisterRecordingFileEPKc"); // CVehicleRecording::RegisterRecordingFile(char const*)
WEAK void* stub_stream_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_63(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleRecording4LoadEP8RwStreamii"); // CVehicleRecording::Load(RwStream*, int, int)
WEAK void* stub_stream_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_64(void*, void*, void*, void*, void*, void*) asm("_ZN22TextureDatabaseRuntime15UpdateStreamingEfb"); // TextureDatabaseRuntime::UpdateStreaming(float, bool)
WEAK void* stub_stream_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_65(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed25CanBeDeletedEvenInVehicleEv"); // CPed::CanBeDeletedEvenInVehicle()
WEAK void* stub_stream_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_66(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar19StreamRadarSectionsERK7CVector"); // CRadar::StreamRadarSections(CVector const&)
WEAK void* stub_stream_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_67(void*, void*, void*, void*, void*, void*) asm("_ZN7CCamera21CalculateGroundHeightEj"); // CCamera::CalculateGroundHeight(unsigned int)
WEAK void* stub_stream_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_68(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted14AreFbiRequiredEv"); // CWanted::AreFbiRequired()
WEAK void* stub_stream_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_69(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted15AreArmyRequiredEv"); // CWanted::AreArmyRequired()
WEAK void* stub_stream_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_70(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted15AreSwatRequiredEv"); // CWanted::AreSwatRequired()
WEAK void* stub_stream_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_71(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted18NumOfHelisRequiredEv"); // CWanted::NumOfHelisRequired()
WEAK void* stub_stream_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_72[0x1000] asm("_ZN7CWanted30bUseNewsHeliInAdditionToPoliceE"); // CWanted::bUseNewsHeliInAdditionToPolice
WEAK void* stub_stream_73(void*, void*, void*, void*, void*, void*) asm("_ZN8CCarCtrl20ChooseCarModelToLoadEi"); // CCarCtrl::ChooseCarModelToLoad(int)
WEAK void* stub_stream_73(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_74[0x1000] asm("_ZN8CFileMgr12ms_dualLayerE"); // CFileMgr::ms_dualLayer
WEAK alignas(16) char stub_stream_data_75[0x1000] asm("_ZN8CFileMgr13ms_layerStartE"); // CFileMgr::ms_layerStart
WEAK void* stub_stream_76(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr9ReadBytesEyPci"); // CFileMgr::ReadBytes(unsigned long long, char*, int)
WEAK void* stub_stream_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_77[0x1000] asm("_ZN8CWeather13WeatherRegionE"); // CWeather::WeatherRegion
WEAK void* stub_stream_78(void*, void*, void*, void*, void*, void*) asm("_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi"); // CGangWars::TellStreamingWhichGangsAreNeeded(int*)
WEAK void* stub_stream_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_79(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore10AddIplSlotEPKc"); // CIplStore::AddIplSlot(char const*)
WEAK void* stub_stream_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_80(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore11FindIplSlotEPKc"); // CIplStore::FindIplSlot(char const*)
WEAK void* stub_stream_80(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_81(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore21EnsureIplsAreInMemoryERK7CVector"); // CIplStore::EnsureIplsAreInMemory(CVector const&)
WEAK void* stub_stream_81(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_82(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore7LoadIplEiPhi"); // CIplStore::LoadIpl(int, unsigned char*, int)
WEAK void* stub_stream_82(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_83(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore8LoadIplsE7CVectorb"); // CIplStore::LoadIpls(CVector, bool)
WEAK void* stub_stream_83(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_84(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore9RemoveIplEi"); // CIplStore::RemoveIpl(int)
WEAK void* stub_stream_84(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_85(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind16LoadPathFindDataEP8RwStreami"); // CPathFind::LoadPathFindData(RwStream*, int)
WEAK void* stub_stream_85(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_86(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf"); // CPathFind::IsWaterNodeNearby(CVector, float)
WEAK void* stub_stream_86(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_87(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind18UnLoadPathFindDataEi"); // CPathFind::UnLoadPathFindData(int)
WEAK void* stub_stream_87(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_88(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind21LoadSceneForPathNodesE7CVector"); // CPathFind::LoadSceneForPathNodes(CVector)
WEAK void* stub_stream_88(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_89[0x1000] asm("_ZN9CPopCycle15m_pCurrZoneInfoE"); // CPopCycle::m_pCurrZoneInfo
WEAK alignas(16) char stub_stream_data_90[0x1000] asm("_ZN9CPopCycle16m_nPercTypeGroupE"); // CPopCycle::m_nPercTypeGroup
WEAK alignas(16) char stub_stream_data_91[0x1000] asm("_ZN9CPopCycle17m_NumDealers_PedsE"); // CPopCycle::m_NumDealers_Peds
WEAK alignas(16) char stub_stream_data_92[0x1000] asm("_ZN9CPopCycle19m_nCurrentTimeIndexE"); // CPopCycle::m_nCurrentTimeIndex
WEAK alignas(16) char stub_stream_data_93[0x1000] asm("_ZN9CPopCycle20m_nCurrentTimeOfWeekE"); // CPopCycle::m_nCurrentTimeOfWeek
WEAK void* stub_stream_94(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle27PickARandomGroupOfOtherPedsEv"); // CPopCycle::PickARandomGroupOfOtherPeds()
WEAK void* stub_stream_94(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_95(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi"); // CPopCycle::IsPedAppropriateForCurrentZone(int)
WEAK void* stub_stream_95(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_96(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv"); // CPopCycle::PickPedMIToStreamInForCurrentZone()
WEAK void* stub_stream_96(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_97[0x1000] asm("_ZN9CRenderer16ms_fFarClipPlaneE"); // CRenderer::ms_fFarClipPlane
WEAK alignas(16) char stub_stream_data_98[0x1000] asm("_ZN9CRenderer17m_loadingPriorityE"); // CRenderer::m_loadingPriority
WEAK alignas(16) char stub_stream_data_99[0x1000] asm("_ZN9CRenderer18ms_lowLodDistScaleE"); // CRenderer::ms_lowLodDistScale
WEAK void* stub_stream_100(void*, void*, void*, void*, void*, void*) asm("_ZN9CRenderer21ShouldModelBeStreamedEP7CEntityRK7CVectorf"); // CRenderer::ShouldModelBeStreamed(CEntity*, CVector const&, float)
WEAK void* stub_stream_100(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_101[0x1000] asm("_ZN9CRenderer24ms_bRenderOutsideTunnelsE"); // CRenderer::ms_bRenderOutsideTunnels
WEAK void* stub_stream_102(void*, void*, void*, void*, void*, void*) asm("_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone"); // CTheZones::GetZoneInfo(CVector const*, CZone**)
WEAK void* stub_stream_102(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_103[0x1000] asm("_ZN9CTheZones11m_CurrLevelE"); // CTheZones::m_CurrLevel
WEAK void* stub_stream_104(void*, void*, void*, void*, void*, void*) asm("_ZN9CTheZones20GetLevelFromPositionEPK7CVector"); // CTheZones::GetLevelFromPosition(CVector const*)
WEAK void* stub_stream_104(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_stream_data_105[0x1000] asm("_ZN9CTxdStore11ms_pTxdPoolE"); // CTxdStore::ms_pTxdPool
WEAK void* stub_stream_106(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore13FinishLoadTxdEiP8RwStream"); // CTxdStore::FinishLoadTxd(int, RwStream*)
WEAK void* stub_stream_106(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_107(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore13SetCurrentTxdEiPKc"); // CTxdStore::SetCurrentTxd(int, char const*)
WEAK void* stub_stream_107(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_108(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore22RemoveRefWithoutDeleteEi"); // CTxdStore::RemoveRefWithoutDelete(int)
WEAK void* stub_stream_108(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_stream_109(void*, void*, void*, void*, void*, void*) asm("_ZN9CTxdStore9RemoveTxdEi"); // CTxdStore::RemoveTxd(int)
WEAK void* stub_stream_109(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CCamera batch.
WEAK void* stub_cam_0(void*, void*, void*, void*, void*, void*) asm("_Z16FindPlayerEntityi"); // FindPlayerEntity(int)
WEAK void* stub_cam_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_1(void*, void*, void*, void*, void*, void*) asm("_Z21RwFrameOrthoNormalizeP7RwFrame"); // RwFrameOrthoNormalize(RwFrame*)
WEAK void* stub_cam_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_2(void*, void*, void*, void*, void*, void*) asm("_Z23RwCameraSetFarClipPlaneP8RwCameraf"); // RwCameraSetFarClipPlane(RwCamera*, float)
WEAK void* stub_cam_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_3(void*, void*, void*, void*, void*, void*) asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf"); // RwCameraSetNearClipPlane(RwCamera*, float)
WEAK void* stub_cam_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_4[0x1000] asm("_ZN10CCollision19bCamCollideWithPedsE"); // CCollision::bCamCollideWithPeds
WEAK alignas(16) char stub_cam_data_5[0x1000] asm("_ZN10CCollision22bCamCollideWithObjectsE"); // CCollision::bCamCollideWithObjects
WEAK alignas(16) char stub_cam_data_6[0x1000] asm("_ZN10CCollision23bCamCollideWithVehiclesE"); // CCollision::bCamCollideWithVehicles
WEAK alignas(16) char stub_cam_data_7[0x1000] asm("_ZN10CCollision29relVelCamCollisionVehiclesSqrE"); // CCollision::relVelCamCollisionVehiclesSqr
WEAK void* stub_cam_8(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones18CamStairsForPlayerEv"); // CCullZones::CamStairsForPlayer()
WEAK void* stub_cam_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_9(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones19CamCloseInForPlayerEv"); // CCullZones::CamCloseInForPlayer()
WEAK void* stub_cam_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_10(void*, void*, void*, void*, void*, void*) asm("_ZN10CGameLogic17IsCoopGameGoingOnEv"); // CGameLogic::IsCoopGameGoingOn()
WEAK void* stub_cam_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_11[0x1000] asm("_ZN10CGameLogic18n2PlayerPedInFocusE"); // CGameLogic::n2PlayerPedInFocus
WEAK void* stub_cam_13(void*, void*, void*, void*, void*, void*) asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector"); // CWaterLevel::GetWaterLevel(float, float, float, float*, bool, CVector*)
WEAK void* stub_cam_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_14(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine19IsLoadingTuneActiveEv"); // CAudioEngine::IsLoadingTuneActive()
WEAK void* stub_cam_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_15(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine26SetMusicFaderScalingFactorEf"); // CAudioEngine::SetMusicFaderScalingFactor(float)
WEAK void* stub_cam_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_16[0x1000] asm("_ZN12CCutsceneMgr19ms_useLodMultiplierE"); // CCutsceneMgr::ms_useLodMultiplier
WEAK alignas(16) char stub_cam_data_17[0x1000] asm("_ZN13CPedModelInfo31AnimatePedColModelSkinnedWorldEP8RpClump"); // _ZN13CPedModelInfo31AnimatePedColModelSkinnedWorldEP8RpClump
WEAK void* stub_cam_18(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di"); // CTouchInterface::IsPinchZooming(CTouchInterface::WidgetIDs, CVector2D*, int)
WEAK void* stub_cam_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_19(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam19KeepTrackOfTheSpeedERK7CVectorS2_S2_RKfS4_S4_"); // CCam::KeepTrackOfTheSpeed(CVector const&, CVector const&, CVector const&, float const&, float const&, float const&)
WEAK void* stub_cam_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_20(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam19Process_DW_BirdyCamEb"); // CCam::Process_DW_BirdyCam(bool)
WEAK void* stub_cam_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_21(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam20Process_DW_CamManCamEb"); // CCam::Process_DW_CamManCam(bool)
WEAK void* stub_cam_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_22(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam20Process_DW_PlaneCam1Eb"); // CCam::Process_DW_PlaneCam1(bool)
WEAK void* stub_cam_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_23(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam20Process_DW_PlaneCam2Eb"); // CCam::Process_DW_PlaneCam2(bool)
WEAK void* stub_cam_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_24(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam20Process_DW_PlaneCam3Eb"); // CCam::Process_DW_PlaneCam3(bool)
WEAK void* stub_cam_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_25(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector"); // CCam::Get_TwoPlayer_AimVector(CVector&)
WEAK void* stub_cam_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_26(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam23Process_DW_HeliChaseCamEb"); // CCam::Process_DW_HeliChaseCam(bool)
WEAK void* stub_cam_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_27(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam26Process_DW_PlaneSpotterCamEb"); // CCam::Process_DW_PlaneSpotterCam(bool)
WEAK void* stub_cam_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_28(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam4InitEv"); // CCam::Init()
WEAK void* stub_cam_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_29(void*, void*, void*, void*, void*, void*) asm("_ZN4CCam7ProcessEv"); // CCam::Process()
WEAK void* stub_cam_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_30(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID16GetMappingWeightE10HIDMapping"); // CHID::GetMappingWeight(HIDMapping)
WEAK void* stub_cam_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_31(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed11SetPedStateE9ePedState"); // CPed::SetPedState(ePedState)
WEAK void* stub_cam_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_32[0x1000] asm("_ZN5CDraw12ms_fFarClipZE"); // CDraw::ms_fFarClipZ
WEAK alignas(16) char stub_cam_data_33[0x1000] asm("_ZN5CDraw13ms_fNearClipZE"); // CDraw::ms_fNearClipZ
WEAK alignas(16) char stub_cam_data_34[0x1000] asm("_ZN5CDraw15ms_fAspectRatioE"); // CDraw::ms_fAspectRatio
WEAK void* stub_cam_35(void*, void*, void*, void*, void*, void*) asm("_ZN5CDraw6SetFOVEfb"); // CDraw::SetFOV(float, bool)
WEAK void* stub_cam_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_36[0x1000] asm("_ZN5CDraw7FadeRedE"); // CDraw::FadeRed
WEAK alignas(16) char stub_cam_data_37[0x1000] asm("_ZN5CDraw8FadeBlueE"); // CDraw::FadeBlue
WEAK alignas(16) char stub_cam_data_38[0x1000] asm("_ZN5CDraw9FadeGreenE"); // CDraw::FadeGreen
WEAK alignas(16) char stub_cam_data_39[0x1000] asm("_ZN5CDraw9FadeValueE"); // CDraw::FadeValue
WEAK void* stub_cam_40(void*, void*, void*, void*, void*, void*) asm("_ZN5CRGBAC1Ehhhh"); // CRGBA::CRGBA(unsigned char, unsigned char, unsigned char, unsigned char)
WEAK void* stub_cam_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_41(void*, void*, void*, void*, void*, void*) asm("_ZN6CMBlur14MotionBlurOpenEP8RwCamera"); // CMBlur::MotionBlurOpen(RwCamera*)
WEAK void* stub_cam_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_42(void*, void*, void*, void*, void*, void*) asm("_ZN6CMBlur16MotionBlurRenderEP8RwCamerajjjjij"); // CMBlur::MotionBlurRender(RwCamera*, unsigned int, unsigned int, unsigned int, unsigned int, int, unsigned int)
WEAK void* stub_cam_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_43[0x1000] asm("_ZN6CMBlur9DrunknessE"); // CMBlur::Drunkness
WEAK void* stub_cam_44(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages21CameraShouldBeOutsideEv"); // CGarages::CameraShouldBeOutside()
WEAK void* stub_cam_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_45(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector"); // CGarages::IsPointInAGarageCameraZone(CVector)
WEAK void* stub_cam_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cam_data_46[0x1000] asm("_ZN8CWeather10WaterDepthE"); // CWeather::WaterDepth
WEAK alignas(16) char stub_cam_data_47[0x1000] asm("_ZN8CWeather14UnderWaternessE"); // CWeather::UnderWaterness
WEAK alignas(16) char stub_cam_data_48[0x1000] asm("_ZN9CRenderer15ms_lodDistScaleE"); // CRenderer::ms_lodDistScale
WEAK void* stub_cam_49(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA"); // CSprite2d::DrawRect(CRect const&, CRGBA const&)
WEAK void* stub_cam_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_50(void*, void*, void*, void*, void*, void*) asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv"); // CTaskManager::GetSimplestActiveTask() const
WEAK void* stub_cam_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cam_51(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence11GetTaskDuckEb"); // CPedIntelligence::GetTaskDuck(bool) const
WEAK void* stub_cam_51(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CControllerConfigManager batch.
WEAK void* stub_ctrl_0(void*, void*, void*, void*, void*, void*) asm("_Z18LIB_KeyboardIsDown13OSKeyboardKey"); // LIB_KeyboardIsDown(OSKeyboardKey)
WEAK void* stub_ctrl_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ctrl_1(void*, void*, void*, void*, void*, void*) asm("_ZN24CMousePointerStateHelper13GetMouseSetUpEv"); // CMousePointerStateHelper::GetMouseSetUp()
WEAK void* stub_ctrl_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ctrl_data_2[0x1000] asm("_ZN4CPad20m_bMapPadOneToPadTwoE"); // CPad::m_bMapPadOneToPadTwo
WEAK alignas(16) char stub_ctrl_data_3[0x1000] asm("_ZN4CPad26PCTempMouseControllerStateE"); // CPad::PCTempMouseControllerState
WEAK void* stub_ctrl_4(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont14character_codeEh"); // CFont::character_code(unsigned char)
WEAK void* stub_ctrl_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ctrl_5(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages13GxtStringCopyEPtS0_t"); // CMessages::GxtStringCopy(unsigned short*, unsigned short*, unsigned short)
WEAK void* stub_ctrl_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ctrl_6(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages18GetGxtStringLengthEPt"); // CMessages::GetGxtStringLength(unsigned short*)
WEAK void* stub_ctrl_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ctrl_7(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_"); // CMessages::InsertNumberInString(unsigned short*, int, int, int, int, int, int, unsigned short*)
WEAK void* stub_ctrl_7(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CCheat batch.
WEAK void* stub_cheat_0(void*, void*, void*, void*, void*, void*) asm("_Z14ToggleDebugFPSv"); // ToggleDebugFPS()
WEAK void* stub_cheat_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_1(void*, void*, void*, void*, void*, void*) asm("_Z15HandleSlotMeleev"); // HandleSlotMelee()
WEAK void* stub_cheat_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_2(void*, void*, void*, void*, void*, void*) asm("_Z15HandleSlotOtherv"); // HandleSlotOther()
WEAK void* stub_cheat_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_3(void*, void*, void*, void*, void*, void*) asm("_Z15HandleSlotThrowv"); // HandleSlotThrow()
WEAK void* stub_cheat_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_4(void*, void*, void*, void*, void*, void*) asm("_Z18HandleSlotHandgunsv"); // HandleSlotHandguns()
WEAK void* stub_cheat_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_5(void*, void*, void*, void*, void*, void*) asm("_Z18HandleSlotShotgunsv"); // HandleSlotShotguns()
WEAK void* stub_cheat_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_6(void*, void*, void*, void*, void*, void*) asm("_Z19HandleSlotArtilleryv"); // HandleSlotArtillery()
WEAK void* stub_cheat_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_7(void*, void*, void*, void*, void*, void*) asm("_Z19HandleSlotEquipmentv"); // HandleSlotEquipment()
WEAK void* stub_cheat_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_8(void*, void*, void*, void*, void*, void*) asm("_Z20HandleSlotLongRiflesv"); // HandleSlotLongRifles()
WEAK void* stub_cheat_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_9(void*, void*, void*, void*, void*, void*) asm("_Z23HandleSlotAssaultRiflesv"); // HandleSlotAssaultRifles()
WEAK void* stub_cheat_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_10(void*, void*, void*, void*, void*, void*) asm("_Z24HandleSlotSubmachineGunsv"); // HandleSlotSubmachineGuns()
WEAK void* stub_cheat_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_11(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed16CheatWantedLevelEi"); // CPlayerPed::CheatWantedLevel(int)
WEAK void* stub_cheat_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cheat_data_12[0x1000] asm("_ZN10CPlayerPed16bDebugTargettingE"); // CPlayerPed::bDebugTargetting
WEAK alignas(16) char stub_cheat_data_13[0x1000] asm("_ZN10CPlayerPed17bDebugTapToTargetE"); // CPlayerPed::bDebugTapToTarget
WEAK alignas(16) char stub_cheat_data_14[0x1000] asm("_ZN10CPlayerPed22bDebugPlayerInvincibleE"); // CPlayerPed::bDebugPlayerInvincible
WEAK void* stub_cheat_15(void*, void*, void*, void*, void*, void*) asm("_ZN11CAutomobile19PlaceOnRoadProperlyEv"); // CAutomobile::PlaceOnRoadProperly()
WEAK void* stub_cheat_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_16(void*, void*, void*, void*, void*, void*) asm("_ZN11CAutomobileC1Eihh"); // CAutomobile::CAutomobile(int, unsigned char, unsigned char)
WEAK void* stub_cheat_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cheat_data_17[0x1000] asm("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE"); // CPopulation::m_bOnlyCreateRandomGangMembers
WEAK void* stub_cheat_18(void*, void*, void*, void*, void*, void*) asm("_ZN11CTheScripts18IsPlayerOnAMissionEv"); // CTheScripts::IsPlayerOnAMission()
WEAK void* stub_cheat_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_19(void*, void*, void*, void*, void*, void*) asm("_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity"); // CTheScripts::ClearSpaceForMissionEntity(CVector const&, CEntity*)
WEAK void* stub_cheat_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_20(void*, void*, void*, void*, void*, void*) asm("_ZN11CWidgetList16GetSelectedEntryEPc"); // CWidgetList::GetSelectedEntry(char*)
WEAK void* stub_cheat_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cheat_data_21[0x1000] asm("_ZN12CPostEffects13m_bHeatHazeFXE"); // CPostEffects::m_bHeatHazeFX
WEAK void* stub_cheat_23(void*, void*, void*, void*, void*, void*) asm("_ZN13CMonsterTruckC1Eih"); // CMonsterTruck::CMonsterTruck(int, unsigned char)
WEAK void* stub_cheat_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_24(void*, void*, void*, void*, void*, void*) asm("_ZN15CPedClothesDesc18SetTextureAndModelEPKcS1_i"); // CPedClothesDesc::SetTextureAndModel(char const*, char const*, int)
WEAK void* stub_cheat_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_25(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE"); // CTouchInterface::DeleteWidget(CTouchInterface::WidgetIDs)
WEAK void* stub_cheat_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_26(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb"); // CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, WidgetPosition&, bool, bool, bool)
WEAK void* stub_cheat_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_27(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb"); // CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, bool, bool, bool)
WEAK void* stub_cheat_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cheat_data_28[0x1000] asm("_ZN15CWidgetListText13m_fLastScrollE"); // CWidgetListText::m_fLastScroll
WEAK void* stub_cheat_29(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity"); // CTaskSimpleJetPack::CTaskSimpleJetPack(CVector const*, float, int, CEntity*)
WEAK void* stub_cheat_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_30(void*, void*, void*, void*, void*, void*) asm("_ZN21CEventAcquaintancePedC1EP4CPed"); // CEventAcquaintancePed::CEventAcquaintancePed(CPed*)
WEAK void* stub_cheat_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_31(void*, void*, void*, void*, void*, void*) asm("_ZN21CEventAcquaintancePedD1Ev"); // CEventAcquaintancePed::~CEventAcquaintancePed()
WEAK void* stub_cheat_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_32(void*, void*, void*, void*, void*, void*) asm("_ZN4CBmxC1Eih"); // CBmx::CBmx(int, unsigned char)
WEAK void* stub_cheat_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cheat_data_33[0x1000] asm("_ZN4CPad18m_fLastCheatScrollE"); // CPad::m_fLastCheatScroll
WEAK alignas(16) char stub_cheat_data_34[0x1000] asm("_ZN4CPad21m_fLastCarCheatScrollE"); // CPad::m_fLastCarCheatScroll
WEAK alignas(16) char stub_cheat_data_35[0x1000] asm("_ZN4CPad24m_fLastMissionSkipScrollE"); // CPad::m_fLastMissionSkipScroll
WEAK void* stub_cheat_36(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType"); // CPed::SetCurrentWeapon(eWeaponType)
WEAK void* stub_cheat_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_37(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej"); // CPed::GiveDelayedWeapon(eWeaponType, unsigned int)
WEAK void* stub_cheat_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_38(void*, void*, void*, void*, void*, void*) asm("_ZN5CBike19PlaceOnRoadProperlyEv"); // CBike::PlaceOnRoadProperly()
WEAK void* stub_cheat_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_39(void*, void*, void*, void*, void*, void*) asm("_ZN5CBikeC1Eih"); // CBike::CBike(int, unsigned char)
WEAK void* stub_cheat_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_40(void*, void*, void*, void*, void*, void*) asm("_ZN5CBoatC1Eih"); // CBoat::CBoat(int, unsigned char)
WEAK void* stub_cheat_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_41(void*, void*, void*, void*, void*, void*) asm("_ZN5CHeliC1Eih"); // CHeli::CHeli(int, unsigned char)
WEAK void* stub_cheat_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_42(void*, void*, void*, void*, void*, void*) asm("_ZN6CPlaneC1Eih"); // CPlane::CPlane(int, unsigned char)
WEAK void* stub_cheat_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_cheat_data_43[0x1000] asm("_ZN6CTimer13ms_fTimeScaleE"); // CTimer::ms_fTimeScale
WEAK void* stub_cheat_44(void*, void*, void*, void*, void*, void*) asm("_ZN8CClothes13RebuildPlayerEP10CPlayerPedb"); // CClothes::RebuildPlayer(CPlayerPed*, bool)
WEAK void* stub_cheat_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_45(void*, void*, void*, void*, void*, void*) asm("_ZN8CPedType10GetPedFlagEi"); // CPedType::GetPedFlag(int)
WEAK void* stub_cheat_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_46(void*, void*, void*, void*, void*, void*) asm("_ZN8CPedType24SetPedTypeAsAcquaintanceEiij"); // CPedType::SetPedTypeAsAcquaintance(int, int, unsigned int)
WEAK void* stub_cheat_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_47(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups29GivePlayerGoodiesWithPickUpMIEti"); // CPickups::GivePlayerGoodiesWithPickUpMI(unsigned short, int)
WEAK void* stub_cheat_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_48(void*, void*, void*, void*, void*, void*) asm("_ZN8CTrailerC1Eih"); // CTrailer::CTrailer(int, unsigned char)
WEAK void* stub_cheat_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_49(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehiclenwEm"); // CVehicle::operator new(unsigned long)
WEAK void* stub_cheat_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_50(void*, void*, void*, void*, void*, void*) asm("_ZN8CWeather14ReleaseWeatherEv"); // CWeather::ReleaseWeather()
WEAK void* stub_cheat_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_51(void*, void*, void*, void*, void*, void*) asm("_ZN8CWeather15ForceWeatherNowEs"); // CWeather::ForceWeatherNow(short)
WEAK void* stub_cheat_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_52(void*, void*, void*, void*, void*, void*) asm("_ZN9CQuadBikeC1Eih"); // CQuadBike::CQuadBike(int, unsigned char)
WEAK void* stub_cheat_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_cheat_53(void*, void*, void*, void*, void*, void*) asm("_ZNK11CPedScanner20GetClosestPedInRangeEv"); // CPedScanner::GetClosestPedInRange() const
WEAK void* stub_cheat_53(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with Interior batch.
WEAK void* stub_int_0(void*, void*, void*, void*, void*, void*) asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_"); // RwMatrixMultiply(RwMatrixTag*, RwMatrixTag const*, RwMatrixTag const*)
WEAK void* stub_int_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_1(void*, void*, void*, void*, void*, void*) asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType"); // RwMatrixTranslate(RwMatrixTag*, RwV3d const*, RwOpCombineType)
WEAK void* stub_int_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_2(void*, void*, void*, void*, void*, void*) asm("_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag"); // RwV3dTransformVectors(RwV3d*, RwV3d const*, int, RwMatrixTag const*)
WEAK void* stub_int_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_3(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation20ChooseGangOccupationEi"); // CPopulation::ChooseGangOccupation(int)
WEAK void* stub_int_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_4(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb"); // CPopulation::AddPed(ePedType, unsigned int, CVector const&, bool)
WEAK void* stub_int_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_5(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager7SetTaskEP5CTaskib"); // CTaskManager::SetTask(CTask*, int, bool)
WEAK void* stub_int_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_6(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi"); // CPedIntelligence::SetPedDecisionMakerType(int)
WEAK void* stub_int_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_7(void*, void*, void*, void*, void*, void*) asm("_ZN17CScriptsForBrains48StartOrRequestNewStreamedScriptBrainWithThisNameEPKcP7CEntitya"); // CScriptsForBrains::StartOrRequestNewStreamedScriptBrainWithThisName(char const*, CEntity*, signed char)
WEAK void* stub_int_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_8(void*, void*, void*, void*, void*, void*) asm("_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c"); // InteriorManager_c::ReturnInteriorToPool(Interior_c*)
WEAK void* stub_int_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_9(void*, void*, void*, void*, void*, void*) asm("_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector"); // InteriorManager_c::FindStealableObjectId(int, int, CVector)
WEAK void* stub_int_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_10(void*, void*, void*, void*, void*, void*) asm("_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c"); // InteriorManager_c::HasInteriorHadStealDataSetup(Interior_c*)
WEAK void* stub_int_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_int_data_13[0x1000] asm("_ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE"); // CPedGeometryAnalyser::ms_fPedNominalRadius
WEAK void* stub_int_15(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskInteriorBeInHouseC1EP15InteriorGroup_c"); // CTaskInteriorBeInHouse::CTaskInteriorBeInHouse(InteriorGroup_c*)
WEAK void* stub_int_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_16(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskInteriorBeInOfficeC1EP15InteriorGroup_c"); // CTaskInteriorBeInOffice::CTaskInteriorBeInOffice(InteriorGroup_c*)
WEAK void* stub_int_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_18(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed14IsPointerValidEv"); // CPed::IsPointerValid()
WEAK void* stub_int_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_19(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed16SetCharCreatedByEh"); // CPed::SetCharCreatedBy(unsigned char)
WEAK void* stub_int_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_20(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv"); // CPed::GetEntityThatThisPedIsHolding()
WEAK void* stub_int_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_22(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc"); // CPickups::GenerateNewOne(CVector, unsigned int, unsigned char, unsigned int, unsigned int, bool, char*)
WEAK void* stub_int_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_23(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups19RemovePickUpsInAreaEffffff"); // CPickups::RemovePickUpsInArea(float, float, float, float, float, float)
WEAK void* stub_int_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_24(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups25GenerateNewOne_WeaponTypeE7CVector11eWeaponTypehjbPc"); // CPickups::GenerateNewOne_WeaponType(CVector, eWeaponType, unsigned char, unsigned int, bool, char*)
WEAK void* stub_int_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_25(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind14RemoveInteriorEj"); // CPathFind::RemoveInterior(unsigned int)
WEAK void* stub_int_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_26(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind15AddInteriorLinkEii"); // CPathFind::AddInteriorLink(int, int)
WEAK void* stub_int_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_27(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind16StartNewInteriorEj"); // CPathFind::StartNewInterior(unsigned int)
WEAK void* stub_int_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_28(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind19CompleteNewInteriorEP12CNodeAddress"); // CPathFind::CompleteNewInterior(CNodeAddress*)
WEAK void* stub_int_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_29(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind19RemoveInteriorLinksEi"); // CPathFind::RemoveInteriorLinks(int)
WEAK void* stub_int_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_30(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind20AddNodeToNewInteriorEfffbaaaaaa"); // CPathFind::AddNodeToNewInterior(float, float, float, bool, signed char, signed char, signed char, signed char, signed char, signed char)
WEAK void* stub_int_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_31(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind21AreNodesLoadedForAreaEffff"); // CPathFind::AreNodesLoadedForArea(float, float, float, float)
WEAK void* stub_int_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_32(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind29AddInteriorLinkToExternalNodeEi12CNodeAddress"); // CPathFind::AddInteriorLinkToExternalNode(int, CNodeAddress)
WEAK void* stub_int_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_33(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind37FindNearestExteriorNodeToInteriorNodeEi"); // CPathFind::FindNearestExteriorNodeToInteriorNode(int)
WEAK void* stub_int_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_int_34(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle25PickGangToCreateMembersOfEv"); // CPopCycle::PickGangToCreateMembersOf()
WEAK void* stub_int_34(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CFileLoader/CFileMgr batch.
WEAK void* stub_fl_0(void*, void*, void*, void*, void*, void*) asm("_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType"); // OS_FileOpen(OSFileDataArea, void**, char const*, OSFileAccessType)
WEAK void* stub_fl_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_1(void*, void*, void*, void*, void*, void*) asm("_Z11OS_FileSizePv"); // OS_FileSize(void*)
WEAK void* stub_fl_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_2(void*, void*, void*, void*, void*, void*) asm("_Z12OS_FileClosePv"); // OS_FileClose(void*)
WEAK void* stub_fl_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_3(void*, void*, void*, void*, void*, void*) asm("_Z12OS_FileWritePvPKvi"); // OS_FileWrite(void*, void const*, int)
WEAK void* stub_fl_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_4(void*, void*, void*, void*, void*, void*) asm("_Z13LoadingScreenPKcS0_S0_"); // LoadingScreen(char const*, char const*, char const*)
WEAK void* stub_fl_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_5(void*, void*, void*, void*, void*, void*) asm("_Z13RpClumpCreatev"); // RpClumpCreate()
WEAK void* stub_fl_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_6(void*, void*, void*, void*, void*, void*) asm("_Z14AddAmazonFilesb"); // AddAmazonFiles(bool)
WEAK void* stub_fl_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_7(void*, void*, void*, void*, void*, void*) asm("_Z14ZIP_AddStorageP7ZIPFile"); // ZIP_AddStorage(ZIPFile*)
WEAK void* stub_fl_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_8(void*, void*, void*, void*, void*, void*) asm("_Z14ZIP_FileCreatePKc"); // ZIP_FileCreate(char const*)
WEAK void* stub_fl_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_9(void*, void*, void*, void*, void*, void*) asm("_Z16GetNameAndDamagePKcPcRb"); // GetNameAndDamage(char const*, char*, bool&)
WEAK void* stub_fl_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_10(void*, void*, void*, void*, void*, void*) asm("_Z17RpClumpStreamReadP8RwStream"); // RpClumpStreamRead(RwStream*)
WEAK void* stub_fl_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_11(void*, void*, void*, void*, void*, void*) asm("_Z17RwStreamFindChunkP8RwStreamjPjS1_"); // RwStreamFindChunk(RwStream*, unsigned int, unsigned int*, unsigned int*)
WEAK void* stub_fl_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_12(void*, void*, void*, void*, void*, void*) asm("_Z18OS_FileGetPositionPv"); // OS_FileGetPosition(void*)
WEAK void* stub_fl_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_13(void*, void*, void*, void*, void*, void*) asm("_Z18OS_FileSetPositionPvi"); // OS_FileSetPosition(void*, int)
WEAK void* stub_fl_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_14(void*, void*, void*, void*, void*, void*) asm("_Z20MatchAllModelStringsv"); // MatchAllModelStrings()
WEAK void* stub_fl_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_15(void*, void*, void*, void*, void*, void*) asm("_Z20OS_ServiceAppCommandPKcS0_"); // OS_ServiceAppCommand(char const*, char const*)
WEAK void* stub_fl_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_16(void*, void*, void*, void*, void*, void*) asm("_Z21OS_FileGetArchiveName13OSFileArchive"); // OS_FileGetArchiveName(OSFileArchive)
WEAK void* stub_fl_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_17(void*, void*, void*, void*, void*, void*) asm("_Z21RpClumpGtaStreamRead1P8RwStream"); // RpClumpGtaStreamRead1(RwStream*)
WEAK void* stub_fl_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_18(void*, void*, void*, void*, void*, void*) asm("_Z21RpClumpGtaStreamRead2P8RwStream"); // RpClumpGtaStreamRead2(RwStream*)
WEAK void* stub_fl_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_19(void*, void*, void*, void*, void*, void*) asm("_Z21RwTexDictionaryCreatev"); // RwTexDictionaryCreate()
WEAK void* stub_fl_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_20(void*, void*, void*, void*, void*, void*) asm("_Z22RwTexDictionaryDestroyP15RwTexDictionary"); // RwTexDictionaryDestroy(RwTexDictionary*)
WEAK void* stub_fl_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_21(void*, void*, void*, void*, void*, void*) asm("_Z23SetAtomicModelInfoFlagsP16CAtomicModelInfoj"); // SetAtomicModelInfoFlags(CAtomicModelInfo*, unsigned int)
WEAK void* stub_fl_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_22(void*, void*, void*, void*, void*, void*) asm("_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture"); // RwTexDictionaryAddTexture(RwTexDictionary*, RwTexture*)
WEAK void* stub_fl_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_23(void*, void*, void*, void*, void*, void*) asm("_Z25RwTexDictionaryGetCurrentv"); // RwTexDictionaryGetCurrent()
WEAK void* stub_fl_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_24(void*, void*, void*, void*, void*, void*) asm("_Z25RwTexDictionarySetCurrentP15RwTexDictionary"); // RwTexDictionarySetCurrent(RwTexDictionary*)
WEAK void* stub_fl_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_25(void*, void*, void*, void*, void*, void*) asm("_Z26RwTexDictionaryStreamWriteP15RwTexDictionaryP8RwStream"); // RwTexDictionaryStreamWrite(RwTexDictionary*, RwStream*)
WEAK void* stub_fl_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_26(void*, void*, void*, void*, void*, void*) asm("_Z26_rwFrameCloneAndLinkClonesP7RwFrame"); // _rwFrameCloneAndLinkClones(RwFrame*)
WEAK void* stub_fl_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_27(void*, void*, void*, void*, void*, void*) asm("_Z28RwTexDictionaryGtaStreamReadP8RwStream"); // RwTexDictionaryGtaStreamRead(RwStream*)
WEAK void* stub_fl_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_28(void*, void*, void*, void*, void*, void*) asm("_Z29RwTexDictionaryForAllTexturesP15RwTexDictionaryPFP9RwTextureS2_PvES3_"); // RwTexDictionaryForAllTextures(RwTexDictionary*, RwTexture* (*)(RwTexture*, void*), void*)
WEAK void* stub_fl_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_29(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones11AddCullZoneERK7CVectorffffffts"); // CCullZones::AddCullZone(CVector const&, float, float, float, float, float, float, unsigned short, short)
WEAK void* stub_fl_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_30(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff"); // CCullZones::AddMirrorAttributeZone(CVector const&, float, float, float, float, float, float, unsigned short, float, float, float, float)
WEAK void* stub_fl_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_32(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle6AddOneER4CBoxsifff"); // CTimeCycle::AddOne(CBox&, short, int, float, float, float)
WEAK void* stub_fl_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_35(void*, void*, void*, void*, void*, void*) asm("_ZN11CObjectData10InitialiseEPcb"); // CObjectData::Initialise(char*, bool)
WEAK void* stub_fl_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_fl_data_36[0x1000] asm("_ZN12CAnimManager27ms_numAnimAssocDefinitionsE"); // _ZN12CAnimManager27ms_numAnimAssocDefinitionsE
WEAK alignas(16) char stub_fl_data_38[0x1000] asm("_ZN14CTempColModels15ms_colModelBBoxE"); // CTempColModels::ms_colModelBBox
WEAK alignas(16) char stub_fl_data_39[0x1000] asm("_ZN14CTempColModels15ms_colModelPed1E"); // CTempColModels::ms_colModelPed1
WEAK alignas(16) char stub_fl_data_40[0x1000] asm("_ZN14CTempColModels17ms_colModelWeaponE"); // CTempColModels::ms_colModelWeapon
WEAK void* stub_fl_41(void*, void*, void*, void*, void*, void*) asm("_ZN16cHandlingDataMgr13GetHandlingIdEPKc"); // cHandlingDataMgr::GetHandlingId(char const*)
WEAK void* stub_fl_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_fl_data_43[0x1000] asm("_ZN17CTheCarGenerators17CarGeneratorArrayE"); // CTheCarGenerators::CarGeneratorArray
WEAK void* stub_fl_45(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici"); // CVisibilityPlugins::SetModelInfoIndex(RpAtomic*, int)
WEAK void* stub_fl_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_fl_data_46[0x1000] asm("_ZN24CAEPedSpeechAudioEntity15GetAudioPedTypeEPc"); // _ZN24CAEPedSpeechAudioEntity15GetAudioPedTypeEPc
WEAK alignas(16) char stub_fl_data_47[0x1000] asm("_ZN24CAEPedSpeechAudioEntity8GetVoiceEPcs"); // _ZN24CAEPedSpeechAudioEntity8GetVoiceEPcs
WEAK void* stub_fl_49(void*, void*, void*, void*, void*, void*) asm("_ZN6CTrain10InitTrainsEv"); // CTrain::InitTrains()
WEAK void* stub_fl_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_50(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr8Read_oldEyPci"); // CFileMgr::Read_old(unsigned long long, char*, int)
WEAK void* stub_fl_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_51(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages6AddOneEffffffffhjPcj"); // CGarages::AddOne(float, float, float, float, float, float, float, float, unsigned char, unsigned int, char*, unsigned int)
WEAK void* stub_fl_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_52(void*, void*, void*, void*, void*, void*) asm("_ZN8CPedType11FindPedTypeEPc"); // CPedType::FindPedType(char*)
WEAK void* stub_fl_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_fl_data_53[0x1000] asm("_ZN9CColStore11ms_pColPoolE"); // CColStore::ms_pColPool
WEAK void* stub_fl_54(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore16SetupRelatedIplsEPKciPP7CEntity"); // CIplStore::SetupRelatedIpls(char const*, int, CEntity**)
WEAK void* stub_fl_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_55(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore17RemoveRelatedIplsEi"); // CIplStore::RemoveRelatedIpls(int)
WEAK void* stub_fl_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_56(void*, void*, void*, void*, void*, void*) asm("_ZN9CIplStore20LoadAllRemainingIplsEv"); // CIplStore::LoadAllRemainingIpls()
WEAK void* stub_fl_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_fl_data_57[0x1000] asm("_ZN9CIplStore21GetIplEntityIndexArrayEi"); // _ZN9CIplStore21GetIplEntityIndexArrayEi
WEAK alignas(16) char stub_fl_data_58[0x1000] asm("_ZN9CIplStore24GetNewIplEntityIndexArrayEi"); // _ZN9CIplStore24GetNewIplEntityIndexArrayEi
WEAK void* stub_fl_59(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh"); // CPathFind::StoreNodeInfoCar(short, short, signed char, signed char, short, short, short, float, signed char, signed char, bool, bool, unsigned char, bool, bool, unsigned char, unsigned char)
WEAK void* stub_fl_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_60(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh"); // CPathFind::StoreNodeInfoPed(short, short, signed char, signed char, short, short, short, float, bool, unsigned char, bool, unsigned char)
WEAK void* stub_fl_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_61(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind23AllocatePathFindInfoMemEv"); // CPathFind::AllocatePathFindInfoMem()
WEAK void* stub_fl_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_62(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh"); // CPathFind::StoreDetachedNodeInfoCar(int, signed char, int, float, float, float, float, signed char, signed char, bool, bool, unsigned char, bool, bool, unsigned char, bool, unsigned char)
WEAK void* stub_fl_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_fl_63(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb"); // CPathFind::StoreDetachedNodeInfoPed(int, signed char, int, float, float, float, float, bool, bool, bool, unsigned char, bool, unsigned char, bool)
WEAK void* stub_fl_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_fl_data_65[0x1000] asm("_ZN9CPlantMgr31SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo"); // _ZN9CPlantMgr31SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo
WEAK void* stub_fl_66(void*, void*, void*, void*, void*, void*) asm("_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_"); // CTheZones::CreateZone(char*, eZoneType, float, float, float, float, float, float, eLevelName, char*)
WEAK void* stub_fl_66(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak unmangled data globals (MI_*, menus, etc.).
WEAK alignas(16) char stub_gdata_0[0x1000] asm("AEAudioHardware");
WEAK alignas(16) char stub_gdata_1[0x1000] asm("AllValidWinJoys");
WEAK alignas(16) char stub_gdata_2[0x1000] asm("AllowMissionReplay");
WEAK alignas(16) char stub_gdata_3[0x1000] asm("AmbientLightColourForFrame");
WEAK alignas(16) char stub_gdata_4[0x1000] asm("AvoidTheWallsFraction");
WEAK alignas(16) char stub_gdata_5[0x1000] asm("AvoidTheWallsFractionSpeed");
WEAK alignas(16) char stub_gdata_6[0x1000] asm("BannerWindTabel");
WEAK alignas(16) char stub_gdata_7[0x1000] asm("CINCAM");
WEAK alignas(16) char stub_gdata_8[0x1000] asm("DAMPING_LIMIT_IN_FRAME");
WEAK alignas(16) char stub_gdata_9[0x1000] asm("DAMPING_LIMIT_OF_SPRING_FORCE");
WEAK alignas(16) char stub_gdata_10[0x1000] asm("DoMissionCleanup");
WEAK alignas(16) char stub_gdata_11[0x1000] asm("DrunkRotation");
WEAK alignas(16) char stub_gdata_12[0x1000] asm("FadeDistMult");
WEAK alignas(16) char stub_gdata_13[0x1000] asm("FilledColPointIndex");
WEAK alignas(16) char stub_gdata_14[0x1000] asm("HIGHSPEED_ELASTICITY_MULT_COPCAR");
WEAK alignas(16) char stub_gdata_15[0x1000] asm("MI_ATM");
WEAK alignas(16) char stub_gdata_16[0x1000] asm("MI_BARRIER1");
WEAK alignas(16) char stub_gdata_17[0x1000] asm("MI_BEACHBALL");
WEAK alignas(16) char stub_gdata_18[0x1000] asm("MI_BIN");
WEAK alignas(16) char stub_gdata_19[0x1000] asm("MI_BOLLARDLIGHT");
WEAK alignas(16) char stub_gdata_20[0x1000] asm("MI_BRIEFCASE");
WEAK alignas(16) char stub_gdata_21[0x1000] asm("MI_BUOY");
WEAK alignas(16) char stub_gdata_22[0x1000] asm("MI_BUSSIGN1");
WEAK alignas(16) char stub_gdata_23[0x1000] asm("MI_CARMINE");
WEAK alignas(16) char stub_gdata_24[0x1000] asm("MI_COLLECTABLE1");
WEAK alignas(16) char stub_gdata_25[0x1000] asm("MI_CRANETROLLEY");
WEAK alignas(16) char stub_gdata_26[0x1000] asm("MI_CRANE_HARNESS");
WEAK alignas(16) char stub_gdata_27[0x1000] asm("MI_CRANE_MAGNET");
WEAK alignas(16) char stub_gdata_28[0x1000] asm("MI_DOUBLESTREETLIGHTS");
WEAK alignas(16) char stub_gdata_29[0x1000] asm("MI_DUMP1");
WEAK alignas(16) char stub_gdata_30[0x1000] asm("MI_FENCE");
WEAK alignas(16) char stub_gdata_31[0x1000] asm("MI_FENCE2");
WEAK alignas(16) char stub_gdata_32[0x1000] asm("MI_FIRE_HYDRANT");
WEAK alignas(16) char stub_gdata_33[0x1000] asm("MI_FLARE");
WEAK alignas(16) char stub_gdata_34[0x1000] asm("MI_GRASSHOUSE");
WEAK alignas(16) char stub_gdata_35[0x1000] asm("MI_GRASSPLANT");
WEAK alignas(16) char stub_gdata_36[0x1000] asm("MI_HARVESTERBODYPART1");
WEAK alignas(16) char stub_gdata_37[0x1000] asm("MI_HARVESTERBODYPART2");
WEAK alignas(16) char stub_gdata_38[0x1000] asm("MI_HARVESTERBODYPART3");
WEAK alignas(16) char stub_gdata_39[0x1000] asm("MI_HARVESTERBODYPART4");
WEAK alignas(16) char stub_gdata_40[0x1000] asm("MI_IMY_SHASH_WALL");
WEAK alignas(16) char stub_gdata_41[0x1000] asm("MI_JELLYFISH");
WEAK alignas(16) char stub_gdata_42[0x1000] asm("MI_JELLYFISH01");
WEAK alignas(16) char stub_gdata_43[0x1000] asm("MI_MAGNOCRANE");
WEAK alignas(16) char stub_gdata_44[0x1000] asm("MI_MAGNOCRANE_HOOK");
WEAK alignas(16) char stub_gdata_45[0x1000] asm("MI_MINI_MAGNET");
WEAK alignas(16) char stub_gdata_46[0x1000] asm("MI_MLAMPPOST");
WEAK alignas(16) char stub_gdata_47[0x1000] asm("MI_MONEY");
WEAK alignas(16) char stub_gdata_48[0x1000] asm("MI_NAUTICALMINE");
WEAK alignas(16) char stub_gdata_49[0x1000] asm("MI_NEWSSTAND");
WEAK alignas(16) char stub_gdata_50[0x1000] asm("MI_NOPARKINGSIGN1");
WEAK alignas(16) char stub_gdata_51[0x1000] asm("MI_PARKBENCH");
WEAK alignas(16) char stub_gdata_52[0x1000] asm("MI_PARKINGMETER");
WEAK alignas(16) char stub_gdata_53[0x1000] asm("MI_PARKINGMETER2");
WEAK alignas(16) char stub_gdata_54[0x1000] asm("MI_PARKTABLE");
WEAK alignas(16) char stub_gdata_55[0x1000] asm("MI_PHONEBOOTH1");
WEAK alignas(16) char stub_gdata_56[0x1000] asm("MI_PHONESIGN");
WEAK alignas(16) char stub_gdata_57[0x1000] asm("MI_PICKUP_ADRENALINE");
WEAK alignas(16) char stub_gdata_58[0x1000] asm("MI_POOL_CUE_BALL");
WEAK alignas(16) char stub_gdata_59[0x1000] asm("MI_POSTBOX1");
WEAK alignas(16) char stub_gdata_60[0x1000] asm("MI_QUARRYCRANE_ARM");
WEAK alignas(16) char stub_gdata_61[0x1000] asm("MI_RCBOMB");
WEAK alignas(16) char stub_gdata_62[0x1000] asm("MI_ROADBLOCKFUCKEDCAR1");
WEAK alignas(16) char stub_gdata_63[0x1000] asm("MI_ROADBLOCKFUCKEDCAR2");
WEAK alignas(16) char stub_gdata_64[0x1000] asm("MI_ROADWORKBARRIER1");
WEAK alignas(16) char stub_gdata_65[0x1000] asm("MI_SAMSITE");
WEAK alignas(16) char stub_gdata_66[0x1000] asm("MI_SAMSITE2");
WEAK alignas(16) char stub_gdata_67[0x1000] asm("MI_SINGLESTREETLIGHTS1");
WEAK alignas(16) char stub_gdata_68[0x1000] asm("MI_SINGLESTREETLIGHTS2");
WEAK alignas(16) char stub_gdata_69[0x1000] asm("MI_SINGLESTREETLIGHTS3");
WEAK alignas(16) char stub_gdata_70[0x1000] asm("MI_STREETLAMP1");
WEAK alignas(16) char stub_gdata_71[0x1000] asm("MI_STREETLAMP2");
WEAK alignas(16) char stub_gdata_72[0x1000] asm("MI_TELPOLE02");
WEAK alignas(16) char stub_gdata_73[0x1000] asm("MI_TRAFFICCONE");
WEAK alignas(16) char stub_gdata_74[0x1000] asm("MI_TRAFFICLIGHTS");
WEAK alignas(16) char stub_gdata_75[0x1000] asm("MI_TRAFFICLIGHTS_3");
WEAK alignas(16) char stub_gdata_76[0x1000] asm("MI_TRAFFICLIGHTS_4");
WEAK alignas(16) char stub_gdata_77[0x1000] asm("MI_TRAFFICLIGHTS_5");
WEAK alignas(16) char stub_gdata_78[0x1000] asm("MI_TRAFFICLIGHTS_GAY");
WEAK alignas(16) char stub_gdata_79[0x1000] asm("MI_TRAFFICLIGHTS_MIAMI");
WEAK alignas(16) char stub_gdata_80[0x1000] asm("MI_TRAFFICLIGHTS_TWOVERTICAL");
WEAK alignas(16) char stub_gdata_81[0x1000] asm("MI_TRAFFICLIGHTS_VEGAS");
WEAK alignas(16) char stub_gdata_82[0x1000] asm("MI_TRAFFICLIGHTS_VERTICAL");
WEAK alignas(16) char stub_gdata_83[0x1000] asm("MI_TRAINCROSSING");
WEAK alignas(16) char stub_gdata_84[0x1000] asm("MI_TRAINCROSSING1");
WEAK alignas(16) char stub_gdata_85[0x1000] asm("MI_WASTEBIN");
WEAK alignas(16) char stub_gdata_86[0x1000] asm("MI_WINDSOCK");
WEAK alignas(16) char stub_gdata_87[0x1000] asm("MI_WRECKING_BALL");
WEAK alignas(16) char stub_gdata_88[0x1000] asm("MIs");
WEAK alignas(16) char stub_gdata_89[0x1000] asm("MousePointerStateHelper");
WEAK alignas(16) char stub_gdata_90[0x1000] asm("PHYSICAL_CARCAR_FRICTION_MULT");
WEAK alignas(16) char stub_gdata_91[0x1000] asm("PHYSICAL_CAR_FRICTION_MULT");
WEAK alignas(16) char stub_gdata_92[0x1000] asm("PHYSICAL_CAR_FRICTION_SPEED_LIMSQR");
WEAK alignas(16) char stub_gdata_93[0x1000] asm("PHYSICAL_CAR_FRICTION_TURN_LIMSQR");
WEAK alignas(16) char stub_gdata_94[0x1000] asm("PHYSICAL_SHIFT_SPEED_DAMP");
WEAK alignas(16) char stub_gdata_95[0x1000] asm("RsGlobal");
WEAK alignas(16) char stub_gdata_96[0x1000] asm("SOFTCOL_CARLINE_SPEED_MULT");
WEAK alignas(16) char stub_gdata_97[0x1000] asm("SOFTCOL_DEPTH_MIN");
WEAK alignas(16) char stub_gdata_98[0x1000] asm("SOFTCOL_DEPTH_MULT");
WEAK alignas(16) char stub_gdata_99[0x1000] asm("SOFTCOL_SPEED_MULT");
WEAK alignas(16) char stub_gdata_100[0x1000] asm("SOFTCOL_SPEED_MULT2");
WEAK alignas(16) char stub_gdata_101[0x1000] asm("SequenceOfBoatCams");
WEAK alignas(16) char stub_gdata_102[0x1000] asm("SequenceOfCarCams");
WEAK alignas(16) char stub_gdata_103[0x1000] asm("SequenceOfHeliCams");
WEAK alignas(16) char stub_gdata_104[0x1000] asm("SequenceOfPlaneCams");
WEAK alignas(16) char stub_gdata_105[0x1000] asm("SequenceOfTrainCams");
WEAK alignas(16) char stub_gdata_106[0x1000] asm("SkipToMissionNumber");
WEAK alignas(16) char stub_gdata_107[0x1000] asm("SkipToMissionPage");
WEAK alignas(16) char stub_gdata_108[0x1000] asm("StoreMatrixForMirror");
WEAK alignas(16) char stub_gdata_109[0x1000] asm("TEST_ADD_AMBIENT_LIGHT_FRAC");
WEAK alignas(16) char stub_gdata_110[0x1000] asm("ThePaths");
WEAK alignas(16) char stub_gdata_111[0x1000] asm("TopLineEmptyFile");
WEAK alignas(16) char stub_gdata_112[0x1000] asm("WORLD_PLAYER_SHIFT_DAMPING");
WEAK alignas(16) char stub_gdata_113[0x1000] asm("WindTabel");
WEAK alignas(16) char stub_gdata_114[0x1000] asm("ZOOM_ONE_DISTANCE");
WEAK alignas(16) char stub_gdata_115[0x1000] asm("ZOOM_THREE_DISTANCE");
WEAK alignas(16) char stub_gdata_116[0x1000] asm("ZOOM_TWO_DISTANCE");
WEAK alignas(16) char stub_gdata_117[0x1000] asm("bAvoidTest1");
WEAK alignas(16) char stub_gdata_118[0x1000] asm("bDidWeProcessAnyCinemaCam");
WEAK alignas(16) char stub_gdata_119[0x1000] asm("bLoadingScene");
WEAK alignas(16) char stub_gdata_120[0x1000] asm("currentMissionPage");
WEAK alignas(16) char stub_gdata_121[0x1000] asm("currentPad");
WEAK alignas(16) char stub_gdata_122[0x1000] asm("currentSkipToMissionNumber");
WEAK alignas(16) char stub_gdata_123[0x1000] asm("deletingEscalator");
WEAK alignas(16) char stub_gdata_124[0x1000] asm("fAvoidProbTimerDamp");
WEAK alignas(16) char stub_gdata_125[0x1000] asm("fAvoidTweakFOV");
WEAK alignas(16) char stub_gdata_126[0x1000] asm("fCloseNearClipLimit");
WEAK alignas(16) char stub_gdata_127[0x1000] asm("fHeliMinHeightAboveWater");
WEAK alignas(16) char stub_gdata_128[0x1000] asm("fRangePlayerRadius");
WEAK alignas(16) char stub_gdata_129[0x1000] asm("fSeaplaneMinHeightAboveWater");
WEAK alignas(16) char stub_gdata_130[0x1000] asm("gBuildings");
WEAK alignas(16) char stub_gdata_131[0x1000] asm("gCamColVars");
WEAK alignas(16) char stub_gdata_132[0x1000] asm("gCdImageNames");
WEAK alignas(16) char stub_gdata_133[0x1000] asm("gCinematicModeSwitchDir");
WEAK alignas(16) char stub_gdata_134[0x1000] asm("gCurCamColVars");
WEAK alignas(16) char stub_gdata_135[0x1000] asm("gCurDistForCam");
WEAK alignas(16) char stub_gdata_136[0x1000] asm("gFireManager");
WEAK alignas(16) char stub_gdata_137[0x1000] asm("gGxtString");
WEAK alignas(16) char stub_gdata_138[0x1000] asm("gGxtString2");
WEAK alignas(16) char stub_gdata_139[0x1000] asm("gHandShaker");
WEAK alignas(16) char stub_gdata_140[0x1000] asm("gMobileMenu");
WEAK alignas(16) char stub_gdata_141[0x1000] asm("gPedClipDist");
WEAK alignas(16) char stub_gdata_142[0x1000] asm("gPlayerPedVisible");
WEAK alignas(16) char stub_gdata_143[0x1000] asm("gRadiusScalarForLengthToVehicle");
WEAK alignas(16) char stub_gdata_144[0x1000] asm("gString2");
WEAK alignas(16) char stub_gdata_145[0x1000] asm("g_BreakablePlugin");
WEAK alignas(16) char stub_gdata_146[0x1000] asm("g_LoadMonitor");
WEAK alignas(16) char stub_gdata_147[0x1000] asm("g_breakMan");
WEAK alignas(16) char stub_gdata_148[0x1000] asm("g_furnitureMan");
WEAK alignas(16) char stub_gdata_149[0x1000] asm("g_ikChainMan");
WEAK alignas(16) char stub_gdata_150[0x1000] asm("g_interiorMan");
WEAK alignas(16) char stub_gdata_151[0x1000] asm("g_procObjMan");
WEAK alignas(16) char stub_gdata_152[0x1000] asm("g_realTimeShadowMan");
WEAK alignas(16) char stub_gdata_153[0x1000] asm("g_waterCreatureMan");
WEAK alignas(16) char stub_gdata_154[0x1000] asm("gaTempSphereColPoints");
WEAK alignas(16) char stub_gdata_155[0x1000] asm("gbCineyCamMessageDisplayed");
WEAK alignas(16) char stub_gdata_156[0x1000] asm("gpCamColVars");
WEAK alignas(16) char stub_gdata_157[0x1000] asm("gpCoronaTexture");
WEAK alignas(16) char stub_gdata_158[0x1000] asm("gpShadowExplosionTex");
WEAK alignas(16) char stub_gdata_159[0x1000] asm("gpShadowHeliTex");
WEAK alignas(16) char stub_gdata_160[0x1000] asm("gpShadowPedTex");
WEAK alignas(16) char stub_gdata_162[0x1000] asm("missionLabel");
WEAK alignas(16) char stub_gdata_163[0x1000] asm("missionList");
WEAK alignas(16) char stub_gdata_164[0x1000] asm("missionReplaySetting");
WEAK alignas(16) char stub_gdata_165[0x1000] asm("mod_Buoyancy");
WEAK alignas(16) char stub_gdata_166[0x1000] asm("modelForceColorAlpha");
WEAK alignas(16) char stub_gdata_167[0x1000] asm("modelNightBoost");
WEAK alignas(16) char stub_gdata_168[0x1000] asm("numBBfailed");
WEAK alignas(16) char stub_gdata_169[0x1000] asm("numMissions");
WEAK alignas(16) char stub_gdata_171[0x1000] asm("renderQueue");
WEAK alignas(16) char stub_rpUVAnimDictSchema[0x1000] asm("_rpUVAnimDictSchema");
WEAK alignas(16) char stub_ti_CDummy[0x100] asm("_ZTI6CDummy");
// Weak shadows preventing archive pull of ModelInfo/Streaming/etc.
// into tests that stub those classes strongly (stubs link first there).





// Weak shadows for whole ModelInfo/BaseModelInfo/AnimManager/Streaming TUs.

// Weak externals added with CCam batch.
WEAK void* stub_ccam_0(void*, void*, void*, void*, void*, void*) asm("_Z11bIsLampPosti"); // bIsLampPost(int)
WEAK void* stub_ccam_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_1(void*, void*, void*, void*, void*, void*) asm("_Z27FindSplinePathPositionFloatPfS_fRj"); // FindSplinePathPositionFloat(float*, float*, float, unsigned int&)
WEAK void* stub_ccam_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_2(void*, void*, void*, void*, void*, void*) asm("_Z28FindSplinePathPositionVectorP7CVectorPffRj"); // FindSplinePathPositionVector(CVector*, float*, float, unsigned int&)
WEAK void* stub_ccam_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_3(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones21Cam1stPersonForPlayerEv"); // CCullZones::Cam1stPersonForPlayer()
WEAK void* stub_ccam_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ccam_data_4[0x1000] asm("_ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE"); // CTheScripts::fCameraHeadingWhenPlayerIsAttached
WEAK alignas(16) char stub_ccam_data_5[0x1000] asm("_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE"); // CTheScripts::fCameraHeadingStepWhenPlayerIsAttached
WEAK alignas(16) char stub_ccam_data_6[0x1000] asm("_ZN12CPostEffects30m_bSpeedFXUserFlagCurrentFrameE"); // CPostEffects::m_bSpeedFXUserFlagCurrentFrame
WEAK void* stub_ccam_7(void*, void*, void*, void*, void*, void*) asm("_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh"); // CWeaponEffects::MarkTarget(int, CVector, unsigned char, unsigned char, unsigned char, unsigned char, float, unsigned char)
WEAK void* stub_ccam_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_8(void*, void*, void*, void*, void*, void*) asm("_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi"); // CWeaponEffects::ClearCrossHairImmediately(int)
WEAK void* stub_ccam_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_9(void*, void*, void*, void*, void*, void*) asm("_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector"); // CTaskSimpleClimb::GetCameraTargetPos(CPed*, CVector&)
WEAK void* stub_ccam_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_10(void*, void*, void*, void*, void*, void*) asm("_ZN16cHandlingDataMgr14GetBoatPointerEh"); // cHandlingDataMgr::GetBoatPointer(unsigned char)
WEAK void* stub_ccam_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ccam_data_11[0x1000] asm("_ZN4CHud19m_Wants_To_Draw_HudE"); // CHud::m_Wants_To_Draw_Hud
WEAK void* stub_ccam_12(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed15GetBonePositionER5RwV3djb"); // CPed::GetBonePosition(RwV3d&, unsigned int, bool)
WEAK void* stub_ccam_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_13(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed19SetPedPositionInCarEv"); // CPed::SetPedPositionInCar()
WEAK void* stub_ccam_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ccam_data_14[0x1000] asm("_ZN7CCamera22m_f3rdPersonCHairMultXE"); // CCamera::m_f3rdPersonCHairMultX
WEAK alignas(16) char stub_ccam_data_15[0x1000] asm("_ZN7CCamera22m_f3rdPersonCHairMultYE"); // CCamera::m_f3rdPersonCHairMultY
WEAK void* stub_ccam_16(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon31PickTargetForHeatSeekingMissileE7CVectorS0_fP7CEntitybS2_"); // CWeapon::PickTargetForHeatSeekingMissile(CVector, CVector, float, CEntity*, bool, CEntity*)
WEAK void* stub_ccam_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_17(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_"); // CWeapon::FindNearestTargetEntityWithScreenCoors(float, float, float, CVector, float*, float*)
WEAK void* stub_ccam_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_18(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle25CanUseCameraHeightSettingEv"); // CVehicle::CanUseCameraHeightSetting()
WEAK void* stub_ccam_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_19(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages13AddBigMessageEPtjt"); // CMessages::AddBigMessage(unsigned short*, unsigned int, unsigned short)
WEAK void* stub_ccam_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_20(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence13GetTaskUseGunEv"); // CPedIntelligence::GetTaskUseGun() const
WEAK void* stub_ccam_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_21(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence15GetTaskFightingEv"); // CPedIntelligence::GetTaskFighting() const
WEAK void* stub_ccam_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_22(void*, void*, void*, void*, void*, void*) asm("_ZNK7CWeapon11IsTypeMeleeEv"); // CWeapon::IsTypeMelee() const
WEAK void* stub_ccam_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ccam_23(void*, void*, void*, void*, void*, void*) asm("_ZNK8CVehicle12IsUpsideDownEv"); // CVehicle::IsUpsideDown() const
WEAK void* stub_ccam_23(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CVisibilityPlugins batch.
WEAK void* stub_vis_0(void*, void*, void*, void*, void*, void*) asm("_Z18_rpSkipBlendRenderb"); // _rpSkipBlendRender(bool)
WEAK void* stub_vis_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_1(void*, void*, void*, void*, void*, void*) asm("_Z21RwFrameRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE"); // RwFrameRegisterPlugin(int, unsigned int, void* (*)(void*, int, int), void* (*)(void*, int, int), void* (*)(void*, void const*, int, int))
WEAK void* stub_vis_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_2(void*, void*, void*, void*, void*, void*) asm("_Z21_rpSkipNonblendRenderb"); // _rpSkipNonblendRender(bool)
WEAK void* stub_vis_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_3(void*, void*, void*, void*, void*, void*) asm("_Z22RpAtomicRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE"); // RpAtomicRegisterPlugin(int, unsigned int, void* (*)(void*, int, int), void* (*)(void*, int, int), void* (*)(void*, void const*, int, int))
WEAK void* stub_vis_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_4(void*, void*, void*, void*, void*, void*) asm("_Z23emu_EnableAlphaModulatef"); // emu_EnableAlphaModulate(float)
WEAK void* stub_vis_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_5(void*, void*, void*, void*, void*, void*) asm("_Z24emu_DisableAlphaModulatev"); // emu_DisableAlphaModulate()
WEAK void* stub_vis_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_6(void*, void*, void*, void*, void*, void*) asm("_Z25RwCameraFrustumTestSpherePK8RwCameraPK8RwSphere"); // RwCameraFrustumTestSphere(RwCamera const*, RwSphere const*)
WEAK void* stub_vis_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_7(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed16SetGunFlashAlphaEb"); // CPed::SetGunFlashAlpha(bool)
WEAK void* stub_vis_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vis_8(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed18ResetGunFlashAlphaEv"); // CPed::ResetGunFlashAlpha()
WEAK void* stub_vis_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vis_data_9[0x1000] asm("_ZN6CPedIK7YaxisIKE"); // CPedIK::YaxisIK
WEAK void* stub_vis_10(void*, void*, void*, void*, void*, void*) asm("_ZN9CRenderer16RenderOneNonRoadEP7CEntity"); // CRenderer::RenderOneNonRoad(CEntity*)
WEAK void* stub_vis_10(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CCarCtrl batch.
WEAK void* stub_carctrl_0(void*, void*, void*, void*, void*, void*) asm("_Z16FindFlightHeightP6CPlanef"); // FindFlightHeight(CPlane*, float)
WEAK void* stub_carctrl_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_2(void*, void*, void*, void*, void*, void*) asm("_Z23FindPlayerCentreOfWorldi"); // FindPlayerCentreOfWorld(int)
WEAK void* stub_carctrl_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_3(void*, void*, void*, void*, void*, void*) asm("_ZN10CAutoPilot11ModifySpeedEf"); // CAutoPilot::ModifySpeed(float)
WEAK void* stub_carctrl_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_4(void*, void*, void*, void*, void*, void*) asm("_ZN10CAutoPilot17RemoveOnePathNodeEv"); // CAutoPilot::RemoveOnePathNode()
WEAK void* stub_carctrl_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_5(void*, void*, void*, void*, void*, void*) asm("_ZN10CCollision17ProcessLineSphereEPKvS1_PvRf"); // CCollision::ProcessLineSphere(void const*, void const*, void*, float&)
WEAK void* stub_carctrl_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_6(void*, void*, void*, void*, void*, void*) asm("_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfPvS3_"); // CCollision::IsStoredPolyStillValidVerticalLine(CVector const&, float, void*, void*)
WEAK void* stub_carctrl_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_7(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation11PickGangCarEi"); // CPopulation::PickGangCar(int)
WEAK void* stub_carctrl_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_carctrl_data_8[0x1000] asm("_ZN11CPopulation23m_bDontCreateRandomCopsE"); // CPopulation::m_bDontCreateRandomCops
WEAK void* stub_carctrl_9(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation25FindCarMultiplierMotorwayEv"); // CPopulation::FindCarMultiplierMotorway()
WEAK void* stub_carctrl_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_carctrl_data_10[0x1000] asm("_ZN11CPopulation30m_bDontCreateRandomGangMembersE"); // CPopulation::m_bDontCreateRandomGangMembers
WEAK void* stub_carctrl_11(void*, void*, void*, void*, void*, void*) asm("_ZN11CRoadBlocks27GenerateRoadBlockPedsForCarEP8CVehicleii"); // CRoadBlocks::GenerateRoadBlockPedsForCar(CVehicle*, int, int)
WEAK void* stub_carctrl_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_carctrl_data_12[0x1000] asm("_ZN11CTheScripts19ForceRandomCarModelE"); // CTheScripts::ForceRandomCarModel
WEAK alignas(16) char stub_carctrl_data_13[0x1000] asm("_ZN11CTheScripts9StuckCarsE"); // CTheScripts::StuckCars
WEAK void* stub_carctrl_14(void*, void*, void*, void*, void*, void*) asm("_ZN12CCarPathLink16OneWayLaneOffsetEv"); // CCarPathLink::OneWayLaneOffset()
WEAK void* stub_carctrl_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_15(void*, void*, void*, void*, void*, void*) asm("_ZN12CFireManager15FindNearestFireERK7CVectorbb"); // CFireManager::FindNearestFire(CVector const&, bool, bool)
WEAK void* stub_carctrl_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_16(void*, void*, void*, void*, void*, void*) asm("_ZN12CFireManager22GetNumOfNonScriptFiresEv"); // CFireManager::GetNumOfNonScriptFires()
WEAK void* stub_carctrl_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_17(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager14SetWheelStatusEij"); // CDamageManager::SetWheelStatus(int, unsigned int)
WEAK void* stub_carctrl_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_19(void*, void*, void*, void*, void*, void*) asm("_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb"); // CTrafficLights::ShouldCarStopForLight(CVehicle*, bool)
WEAK void* stub_carctrl_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_20(void*, void*, void*, void*, void*, void*) asm("_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle"); // CTrafficLights::ShouldCarStopForBridge(CVehicle*)
WEAK void* stub_carctrl_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_carctrl_data_25[0x1000] asm("_ZN17CTheCarGenerators34GenerateEvenIfPlayerIsCloseCounterE"); // CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter
WEAK void* stub_carctrl_26(void*, void*, void*, void*, void*, void*) asm("_ZN18CVisibilityPlugins13GetClumpAlphaEPv"); // CVisibilityPlugins::GetClumpAlpha(void*)
WEAK void* stub_carctrl_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_27(void*, void*, void*, void*, void*, void*) asm("_ZN25CEventPotentialGetRunOverC1EP8CVehicle"); // CEventPotentialGetRunOver::CEventPotentialGetRunOver(CVehicle*)
WEAK void* stub_carctrl_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_28(void*, void*, void*, void*, void*, void*) asm("_ZN25CEventPotentialGetRunOverD1Ev"); // CEventPotentialGetRunOver::~CEventPotentialGetRunOver()
WEAK void* stub_carctrl_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_29(void*, void*, void*, void*, void*, void*) asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif"); // CTaskComplexCarDriveWander::CTaskComplexCarDriveWander(CVehicle*, int, float)
WEAK void* stub_carctrl_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_carctrl_data_30[0x1000] asm("_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE"); // CVehiclePotentialCollisionScanner::ms_fMinAvoidSpeed
WEAK void* stub_carctrl_31(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed21GiveObjectToPedToHoldEih"); // CPed::GiveObjectToPedToHold(int, unsigned char)
WEAK void* stub_carctrl_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_32(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed25UpdateStatEnteringVehicleEv"); // CPed::UpdateStatEnteringVehicle()
WEAK void* stub_carctrl_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_33(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI18CarHasReasonToStopEP8CVehicle"); // CCarAI::CarHasReasonToStop(CVehicle*)
WEAK void* stub_carctrl_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_34(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI21AddAmbulanceOccupantsEP8CVehicle"); // CCarAI::AddAmbulanceOccupants(CVehicle*)
WEAK void* stub_carctrl_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_35(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI21AddFiretruckOccupantsEP8CVehicle"); // CCarAI::AddFiretruckOccupants(CVehicle*)
WEAK void* stub_carctrl_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_36(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI21AddPoliceCarOccupantsEP8CVehicleb"); // CCarAI::AddPoliceCarOccupants(CVehicle*, bool)
WEAK void* stub_carctrl_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_37(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle"); // CCarAI::TellOccupantsToLeaveCar(CVehicle*)
WEAK void* stub_carctrl_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_38(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv"); // CCarAI::FindPoliceCarMissionForWantedLevel()
WEAK void* stub_carctrl_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_39(void*, void*, void*, void*, void*, void*) asm("_ZN6CPlane27DoPlaneGenerationAndRemovalEv"); // CPlane::DoPlaneGenerationAndRemoval()
WEAK void* stub_carctrl_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_40(void*, void*, void*, void*, void*, void*) asm("_ZN6CPlane9SetGearUpEv"); // CPlane::SetGearUp()
WEAK void* stub_carctrl_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_41(void*, void*, void*, void*, void*, void*) asm("_ZN6CTrain27DoTrainGenerationAndRemovalEv"); // CTrain::DoTrainGenerationAndRemoval()
WEAK void* stub_carctrl_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_42(void*, void*, void*, void*, void*, void*) asm("_ZN6CTrainC1Eih"); // CTrain::CTrain(int, unsigned char)
WEAK void* stub_carctrl_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_46(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle11SetUpDriverEbbb"); // CVehicle::SetUpDriver(bool, bool, bool)
WEAK void* stub_carctrl_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_47(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle14SetupPassengerEiibb"); // CVehicle::SetupPassenger(int, int, bool, bool)
WEAK void* stub_carctrl_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_48(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle20FireFixedMachineGunsEv"); // CVehicle::FireFixedMachineGuns()
WEAK void* stub_carctrl_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_49(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle22ChangeLawEnforcerStateEh"); // CVehicle::ChangeLawEnforcerState(unsigned char)
WEAK void* stub_carctrl_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_50(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle29UpdateLightingFromStoredPolysEv"); // CVehicle::UpdateLightingFromStoredPolys()
WEAK void* stub_carctrl_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_51(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicledlEPv"); // CVehicle::operator delete(void*)
WEAK void* stub_carctrl_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_52(void*, void*, void*, void*, void*, void*) asm("_ZN9CGangWars19DontCreateCiviliansEv"); // CGangWars::DontCreateCivilians()
WEAK void* stub_carctrl_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_53(void*, void*, void*, void*, void*, void*) asm("_ZN9CGangWars22GangWarFightingGoingOnEv"); // CGangWars::GangWarFightingGoingOn()
WEAK void* stub_carctrl_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_54(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind12DoPathSearchEh7CVector12CNodeAddressS0_PS1_PsiPffS2_fbS1_bb"); // CPathFind::DoPathSearch(unsigned char, CVector, CNodeAddress, CVector, CNodeAddress*, short*, int, float*, float, CNodeAddress*, float, bool, CNodeAddress, bool, bool)
WEAK void* stub_carctrl_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_55(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind18RemoveBadStartNodeE7CVectorP12CNodeAddressPs"); // CPathFind::RemoveBadStartNode(CVector, CNodeAddress*, short*)
WEAK void* stub_carctrl_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_56(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind19FindXRegionForCoorsEf"); // CPathFind::FindXRegionForCoors(float)
WEAK void* stub_carctrl_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_57(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind19FindYRegionForCoorsEf"); // CPathFind::FindYRegionForCoors(float)
WEAK void* stub_carctrl_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_58(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind24Find2NodesForCarCreationE7CVectorP12CNodeAddressS2_b"); // CPathFind::Find2NodesForCarCreation(CVector, CNodeAddress*, CNodeAddress*, bool)
WEAK void* stub_carctrl_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_carctrl_59(void*, void*, void*, void*, void*, void*) asm("_ZN9CPathFind37FindNodeClosestToCoorsFavourDirectionE7CVectorhff"); // CPathFind::FindNodeClosestToCoorsFavourDirection(CVector, unsigned char, float, float)
WEAK void* stub_carctrl_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_carctrl_data_60[0x1000] asm("_ZN9CPopCycle14m_NumCops_CarsE"); // CPopCycle::m_NumCops_Cars
WEAK alignas(16) char stub_carctrl_data_61[0x1000] asm("_ZN9CPopCycle15m_NumGangs_CarsE"); // CPopCycle::m_NumGangs_Cars
WEAK alignas(16) char stub_carctrl_data_62[0x1000] asm("_ZN9CPopCycle15m_NumOther_CarsE"); // CPopCycle::m_NumOther_Cars
WEAK alignas(16) char stub_carctrl_data_63[0x1000] asm("_ZN9CPopCycle17m_NumDealers_CarsE"); // CPopCycle::m_NumDealers_Cars
WEAK void* stub_carctrl_65(void*, void*, void*, void*, void*, void*) asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv"); // CVehicle::IsLawEnforcementVehicle() const
WEAK void* stub_carctrl_65(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CPathFind batch.

// Weak externals added with CVehicle batch.
WEAK void* stub_vehicle_0(void*, void*, void*, void*, void*, void*) asm("_Z13CopyObjectsCBP8RwObjectPv"); // CopyObjectsCB(RwObject*, void*)
WEAK void* stub_vehicle_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_1(void*, void*, void*, void*, void*, void*) asm("_Z13FindUpgradeCBP8RpAtomicPv"); // FindUpgradeCB(RpAtomic*, void*)
WEAK void* stub_vehicle_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_2(void*, void*, void*, void*, void*, void*) asm("_Z14RwMatrixUpdatePv"); // RwMatrixUpdate(void*)
WEAK void* stub_vehicle_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_3(void*, void*, void*, void*, void*, void*) asm("_Z14SetCompAlphaCBP10RpMaterialPv"); // SetCompAlphaCB(RpMaterial*, void*)
WEAK void* stub_vehicle_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_4(void*, void*, void*, void*, void*, void*) asm("_Z15RemoveObjectsCBP7RwFramePv"); // RemoveObjectsCB(RwFrame*, void*)
WEAK void* stub_vehicle_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_5(void*, void*, void*, void*, void*, void*) asm("_Z15RemoveObjectsCBP8RwObjectPv"); // RemoveObjectsCB(RwObject*, void*)
WEAK void* stub_vehicle_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_6(void*, void*, void*, void*, void*, void*) asm("_Z15RemoveUpgradeCBP8RpAtomicPv"); // RemoveUpgradeCB(RpAtomic*, void*)
WEAK void* stub_vehicle_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_7(void*, void*, void*, void*, void*, void*) asm("_Z16RpAtomicGetFrameP8RpAtomic"); // RpAtomicGetFrame(RpAtomic*)
WEAK void* stub_vehicle_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_8(void*, void*, void*, void*, void*, void*) asm("_Z16RwFrameGetMatrixP7RwFrame"); // RwFrameGetMatrix(RwFrame*)
WEAK void* stub_vehicle_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_9(void*, void*, void*, void*, void*, void*) asm("_Z19RemoveAllUpgradesCBP8RpAtomicPv"); // RemoveAllUpgradesCB(RpAtomic*, void*)
WEAK void* stub_vehicle_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_10(void*, void*, void*, void*, void*, void*) asm("_Z24FindReplacementUpgradeCBP8RwObjectPv"); // FindReplacementUpgradeCB(RwObject*, void*)
WEAK void* stub_vehicle_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_11(void*, void*, void*, void*, void*, void*) asm("_Z28SetVehicleAtomicVisibilityCBP7RwFramePv"); // SetVehicleAtomicVisibilityCB(RwFrame*, void*)
WEAK void* stub_vehicle_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_12(void*, void*, void*, void*, void*, void*) asm("_Z28SetVehicleAtomicVisibilityCBP8RwObjectPv"); // SetVehicleAtomicVisibilityCB(RwObject*, void*)
WEAK void* stub_vehicle_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_13(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones9CamNoRainEv"); // CCullZones::CamNoRain()
WEAK void* stub_vehicle_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_14(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi"); // CPlayerPed::SetWantedLevelNoDrop(int)
WEAK void* stub_vehicle_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_15(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb"); // CPlayerPed::DoesPlayerWantNewWeapon(eWeaponType, bool)
WEAK void* stub_vehicle_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_16(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c12SetConstTimeEbf"); // FxSystem_c::SetConstTime(bool, float)
WEAK void* stub_vehicle_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_17(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c4KillEv"); // FxSystem_c::Kill()
WEAK void* stub_vehicle_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_18(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c9SetVelAddE7CVector"); // FxSystem_c::SetVelAdd(CVector)
WEAK void* stub_vehicle_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_19(void*, void*, void*, void*, void*, void*) asm("_ZN11CAutomobile14NitrousControlEa"); // CAutomobile::NitrousControl(signed char)
WEAK void* stub_vehicle_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_20(void*, void*, void*, void*, void*, void*) asm("_ZN11CAutomobile33CustomCarPlate_AfterRenderingStopEP17CVehicleModelInfo"); // CAutomobile::CustomCarPlate_AfterRenderingStop(CVehicleModelInfo*)
WEAK void* stub_vehicle_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_21(void*, void*, void*, void*, void*, void*) asm("_ZN11CAutomobile35CustomCarPlate_BeforeRenderingStartEP17CVehicleModelInfo"); // CAutomobile::CustomCarPlate_BeforeRenderingStart(CVehicleModelInfo*)
WEAK void* stub_vehicle_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_22(void*, void*, void*, void*, void*, void*) asm("_ZN11CPlayerInfo9AddHealthEi"); // CPlayerInfo::AddHealth(int)
WEAK void* stub_vehicle_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_23(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation11AddPedInCarEP8CVehiclebiibb"); // CPopulation::AddPedInCar(CVehicle*, bool, int, int, bool, bool)
WEAK void* stub_vehicle_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_24(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation6AddPedEijRK7CVectorb"); // CPopulation::AddPed(int, unsigned int, CVector const&, bool)
WEAK void* stub_vehicle_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_25(void*, void*, void*, void*, void*, void*) asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh"); // FxManager_c::CreateFxSystem(char*, RwV3d*, RwMatrixTag*, unsigned char)
WEAK void* stub_vehicle_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_26(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine17ReportWeaponEventEiiP7CEntity"); // CAudioEngine::ReportWeaponEvent(int, int, CEntity*)
WEAK void* stub_vehicle_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_27(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine19SetRadioBassSettingEa"); // CAudioEngine::SetRadioBassSetting(signed char)
WEAK void* stub_vehicle_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_28(void*, void*, void*, void*, void*, void*) asm("_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib"); // CCarEnterExit::SetPedInCarDirect(CPed*, CVehicle*, int, bool)
WEAK void* stub_vehicle_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_29(void*, void*, void*, void*, void*, void*) asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei"); // CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(CVehicle const&, int)
WEAK void* stub_vehicle_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_30(void*, void*, void*, void*, void*, void*) asm("_ZN14CCarFXRenderer9RemapDirtEP17CVehicleModelInfoj"); // CCarFXRenderer::RemapDirt(CVehicleModelInfo*, unsigned int)
WEAK void* stub_vehicle_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_31(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager15SetEngineStatusEj"); // CDamageManager::SetEngineStatus(unsigned int)
WEAK void* stub_vehicle_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_32(void*, void*, void*, void*, void*, void*) asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiPvhfiih"); // IKChainManager_c::LookAt(char*, CPed*, CEntity*, int, int, void*, unsigned char, float, int, int, unsigned char)
WEAK void* stub_vehicle_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_33(void*, void*, void*, void*, void*, void*) asm("_ZN17CEventVehicleDiedC1EP8CVehicle"); // CEventVehicleDied::CEventVehicleDied(CVehicle*)
WEAK void* stub_vehicle_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_34(void*, void*, void*, void*, void*, void*) asm("_ZN17CEventVehicleDiedD1Ev"); // CEventVehicleDied::~CEventVehicleDied()
WEAK void* stub_vehicle_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vehicle_data_35[0x1000] asm("_ZN17CVehicleModelInfo12ms_compsUsedE"); // CVehicleModelInfo::ms_compsUsed
WEAK void* stub_vehicle_36(void*, void*, void*, void*, void*, void*) asm("_ZN18CCustomCarPlateMgr18CreatePlateTextureEPca"); // CCustomCarPlateMgr::CreatePlateTexture(char*, signed char)
WEAK void* stub_vehicle_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_37(void*, void*, void*, void*, void*, void*) asm("_ZN19CCustomCarPlateMgr229SetupClumpAfterVehicleUpgradeEP7RpClumpPva"); // CCustomCarPlateMgr2::SetupClumpAfterVehicleUpgrade(RpClump*, void*, signed char)
WEAK void* stub_vehicle_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_38(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType"); // CEventVehicleDamage::CEventVehicleDamage(CVehicle*, CEntity*, eWeaponType)
WEAK void* stub_vehicle_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_39(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventVehicleDamageD1Ev"); // CEventVehicleDamage::~CEventVehicleDamage()
WEAK void* stub_vehicle_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_40(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity9TerminateEv"); // CAEVehicleAudioEntity::Terminate()
WEAK void* stub_vehicle_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_41(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntityC1Ev"); // CAEVehicleAudioEntity::CAEVehicleAudioEntity()
WEAK void* stub_vehicle_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_42(void*, void*, void*, void*, void*, void*) asm("_ZN22CAETwinLoopSoundEntityD1Ev"); // CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity()
WEAK void* stub_vehicle_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_43(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed18PreRenderAfterTestEv"); // CPed::PreRenderAfterTest()
WEAK void* stub_vehicle_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_44(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed9GrantAmmoE11eWeaponTypej"); // CPed::GrantAmmo(eWeaponType, unsigned int)
WEAK void* stub_vehicle_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_45(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c11AddWheelMudEP8CVehicle7CVectorhf"); // Fx_c::AddWheelMud(CVehicle*, CVector, unsigned char, float)
WEAK void* stub_vehicle_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_46(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c12AddWheelDustEP8CVehicle7CVectorhf"); // Fx_c::AddWheelDust(CVehicle*, CVector, unsigned char, float)
WEAK void* stub_vehicle_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_47(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c12AddWheelSandEP8CVehicle7CVectorhf"); // Fx_c::AddWheelSand(CVehicle*, CVector, unsigned char, float)
WEAK void* stub_vehicle_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_48(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c12GetFxQualityEv"); // Fx_c::GetFxQuality()
WEAK void* stub_vehicle_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_49(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c13AddWheelGrassEP8CVehicle7CVectorhf"); // Fx_c::AddWheelGrass(CVehicle*, CVector, unsigned char, float)
WEAK void* stub_vehicle_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_50(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c13AddWheelSprayEP8CVehicle7CVectorhhf"); // Fx_c::AddWheelSpray(CVehicle*, CVector, unsigned char, unsigned char, float)
WEAK void* stub_vehicle_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_51(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c14AddWheelGravelEP8CVehicle7CVectorhf"); // Fx_c::AddWheelGravel(CVehicle*, CVector, unsigned char, float)
WEAK void* stub_vehicle_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vehicle_data_53[0x1000] asm("_ZN5CRope22ReleasePickedUpObjectEv"); // _ZN5CRope22ReleasePickedUpObjectEv
WEAK void* stub_vehicle_55(void*, void*, void*, void*, void*, void*) asm("_ZN6CCrime11ReportCrimeEiP7CEntityP4CPed"); // CCrime::ReportCrime(int, CEntity*, CPed*)
WEAK void* stub_vehicle_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_56(void*, void*, void*, void*, void*, void*) asm("_ZN6CRopes12RegisterRopeEyi7CVectorbjjP7CEntityj"); // CRopes::RegisterRope(unsigned long long, int, CVector, bool, unsigned int, unsigned int, CEntity*, unsigned int)
WEAK void* stub_vehicle_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_57(void*, void*, void*, void*, void*, void*) asm("_ZN6CRopes8FindRopeEm"); // CRopes::FindRope(unsigned long)
WEAK void* stub_vehicle_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_58(void*, void*, void*, void*, void*, void*) asm("_ZN6CStats13IncrementStatEif"); // CStats::IncrementStat(int, float)
WEAK void* stub_vehicle_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_59(void*, void*, void*, void*, void*, void*) asm("_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi"); // CDarkel::RegisterKillByPlayer(CPed const*, eWeaponType, bool, int)
WEAK void* stub_vehicle_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_60(void*, void*, void*, void*, void*, void*) asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei"); // CDarkel::RegisterCarBlownUpByPlayer(CVehicle*, int)
WEAK void* stub_vehicle_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_61(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon11AddGunshellEP7CEntity7CVectorff"); // CWeapon::AddGunshell(CEntity*, CVector, float, float)
WEAK void* stub_vehicle_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_62(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_"); // CWeapon::FireInstantHit(CEntity*, CVector*, CVector*)
WEAK void* stub_vehicle_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_63(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeaponC1E11eWeaponTypej"); // CWeapon::CWeapon(eWeaponType, unsigned int)
WEAK void* stub_vehicle_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_64(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeaponD1Ev"); // CWeapon::~CWeapon()
WEAK void* stub_vehicle_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_vehicle_65(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESoundD1Ev"); // CAESound::~CAESound()
WEAK void* stub_vehicle_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vehicle_data_66[0x1000] asm("_ZN8CCarCtrl18NumLawEnforcerCarsE"); // CCarCtrl::NumLawEnforcerCars
WEAK alignas(16) char stub_vehicle_data_67[0x1000] asm("_ZN8CCarCtrl19NumAmbulancesOnDutyE"); // CCarCtrl::NumAmbulancesOnDuty
WEAK alignas(16) char stub_vehicle_data_68[0x1000] asm("_ZN8CCarCtrl19NumFireTrucksOnDutyE"); // CCarCtrl::NumFireTrucksOnDuty
WEAK void* stub_vehicle_69(void*, void*, void*, void*, void*, void*) asm("_ZN8CGarages14TriggerMessageEPKcij"); // CGarages::TriggerMessage(char const*, int, unsigned int)
WEAK void* stub_vehicle_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_vehicle_data_70[0x1000] asm("_ZN8CMirrors12TypeOfMirrorE"); // CMirrors::TypeOfMirror
WEAK alignas(16) char stub_vehicle_data_71[0x1000] asm("_ZN8CWeather9FoggynessE"); // CWeather::Foggyness
WEAK alignas(16) char stub_vehicle_data_72[0x1000] asm("_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE"); // CPopCycle::m_bCurrentZoneIsGangArea
WEAK void* stub_vehicle_73(void*, void*, void*, void*, void*, void*) asm("_ZNK14CDamageManager15GetEngineStatusEv"); // CDamageManager::GetEngineStatus() const
WEAK void* stub_vehicle_73(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CAutomobile batch.
WEAK void* stub_auto_0(void*, void*, void*, void*, void*, void*) asm("_Z16RwRenderStateGetiPv"); // RwRenderStateGet(int, void*)
WEAK void* stub_auto_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_1(void*, void*, void*, void*, void*, void*) asm("_Z16RwRenderStateSetiPv"); // RwRenderStateSet(int, void*)
WEAK void* stub_auto_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_2(void*, void*, void*, void*, void*, void*) asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3di"); // RwMatrixTranslate(RwMatrixTag*, RwV3d const*, int)
WEAK void* stub_auto_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_3(void*, void*, void*, void*, void*, void*) asm("_Z24GetCurrentAtomicObjectCBP8RwObjectPv"); // GetCurrentAtomicObjectCB(RwObject*, void*)
WEAK void* stub_auto_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_4(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones12PlayerNoRainEv"); // CCullZones::PlayerNoRain()
WEAK void* stub_auto_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_5(void*, void*, void*, void*, void*, void*) asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf"); // CGameLogic::IsPlayerAllowedToGoInThisDirection(CPlayerPed*, CVector, float)
WEAK void* stub_auto_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_6[0x1000] asm("_ZN10CGameLogic9GameStateE"); // CGameLogic::GameState
WEAK alignas(16) char stub_auto_data_7[0x1000] asm("_ZN10CGameLogic9SkipStateE"); // CGameLogic::SkipState
WEAK void* stub_auto_8(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv"); // CPlayerPed::GetPadFromPlayer()
WEAK void* stub_auto_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_9(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed17ResetPlayerBreathEv"); // CPlayerPed::ResetPlayerBreath()
WEAK void* stub_auto_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_10(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed18HandlePlayerBreathEbf"); // CPlayerPed::HandlePlayerBreath(bool, float)
WEAK void* stub_auto_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_11(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv"); // CPlayerPed::KeepAreaAroundPlayerClear()
WEAK void* stub_auto_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_12[0x1000] asm("_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE"); // CStreaming::m_bStreamHarvesterModelsThisFrame
WEAK void* stub_auto_13(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle17GetAmbientRed_ObjEv"); // CTimeCycle::GetAmbientRed_Obj()
WEAK void* stub_auto_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_14(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle18GetAmbientBlue_ObjEv"); // CTimeCycle::GetAmbientBlue_Obj()
WEAK void* stub_auto_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_15(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle19GetAmbientGreen_ObjEv"); // CTimeCycle::GetAmbientGreen_Obj()
WEAK void* stub_auto_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_16(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c10EnablePrimEih"); // FxSystem_c::EnablePrim(int, unsigned char)
WEAK void* stub_auto_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_17(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c12SetConstTimeEhf"); // FxSystem_c::SetConstTime(unsigned char, float)
WEAK void* stub_auto_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_18(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c12SetOffsetPosEP5RwV3d"); // FxSystem_c::SetOffsetPos(RwV3d*)
WEAK void* stub_auto_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_19(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c13GetPlayStatusEv"); // FxSystem_c::GetPlayStatus()
WEAK void* stub_auto_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_20(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c17SetLocalParticlesEh"); // FxSystem_c::SetLocalParticles(unsigned char)
WEAK void* stub_auto_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_21(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c9SetVelAddEP5RwV3d"); // FxSystem_c::SetVelAdd(RwV3d*)
WEAK void* stub_auto_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_22[0x1000] asm("_ZN11CAutomobile16m_sAllTaxiLightsE"); // CAutomobile::m_sAllTaxiLights
WEAK void* stub_auto_23(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical"); // CAudioEngine::ReportWeaponEvent(int, eWeaponType, CPhysical*)
WEAK void* stub_auto_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_24(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDangerC1EP7CEntityf"); // CEventDanger::CEventDanger(CEntity*, float)
WEAK void* stub_auto_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_25(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDangerD1Ev"); // CEventDanger::~CEventDanger()
WEAK void* stub_auto_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_26(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation10ShootLimbsEv"); // CLocalisation::ShootLimbs()
WEAK void* stub_auto_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_27(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation5BloodEv"); // CLocalisation::Blood()
WEAK void* stub_auto_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_28[0x1000] asm("_ZN13CMonsterTruck19DUMPER_COL_ANGLEMULTE"); // _ZN13CMonsterTruck19DUMPER_COL_ANGLEMULTE
WEAK void* stub_auto_32(void*, void*, void*, void*, void*, void*) asm("_ZN14CBouncingPanel10ResetPanelEv"); // CBouncingPanel::ResetPanel()
WEAK void* stub_auto_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_33(void*, void*, void*, void*, void*, void*) asm("_ZN14CBouncingPanel12ProcessPanelEP8CVehicleP7RwFrame7CVectorS4_ff"); // CBouncingPanel::ProcessPanel(CVehicle*, RwFrame*, CVector, CVector, float, float)
WEAK void* stub_auto_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_34(void*, void*, void*, void*, void*, void*) asm("_ZN14CBouncingPanel8SetPanelEssf"); // CBouncingPanel::SetPanel(short, short, float)
WEAK void* stub_auto_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_35(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager11ApplyDamageEP11CAutomobile10tComponentff"); // CDamageManager::ApplyDamage(CAutomobile*, tComponent, float, float)
WEAK void* stub_auto_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_36(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager13SetDoorStatusE6eDoorsj"); // CDamageManager::SetDoorStatus(eDoors, unsigned int)
WEAK void* stub_auto_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_37(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager14SetPanelStatusEij"); // CDamageManager::SetPanelStatus(int, unsigned int)
WEAK void* stub_auto_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_38(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager17FuckCarCompletelyEb"); // CDamageManager::FuckCarCompletely(bool)
WEAK void* stub_auto_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_39(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager17ResetDamageStatusEv"); // CDamageManager::ResetDamageStatus()
WEAK void* stub_auto_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_40(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors"); // CDamageManager::GetCarNodeIndexFromDoor(eDoors)
WEAK void* stub_auto_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_41(void*, void*, void*, void*, void*, void*) asm("_ZN14CDamageManager24GetCarNodeIndexFromPanelE7ePanels"); // CDamageManager::GetCarNodeIndexFromPanel(ePanels)
WEAK void* stub_auto_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_42(void*, void*, void*, void*, void*, void*) asm("_ZN16cHandlingDataMgr16GetFlyingPointerEh"); // cHandlingDataMgr::GetFlyingPointer(unsigned char)
WEAK void* stub_auto_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_43[0x1000] asm("_ZN17CVehicleModelInfo21ms_vehicleColourTableE"); // CVehicleModelInfo::ms_vehicleColourTable
WEAK alignas(16) char stub_auto_data_44[0x1000] asm("_ZN17CVehicleRecording10bUseCarAIE"); // _ZN17CVehicleRecording10bUseCarAIE
WEAK void* stub_auto_45(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb"); // CEventKnockOffBike::CEventKnockOffBike(CVehicle*, CVector const&, CVector const&, float, float, eWeaponType, signed char, int, CPed*, bool, bool)
WEAK void* stub_auto_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_47(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventVehicleOnFireC1EP8CVehicle"); // CEventVehicleOnFire::CEventVehicleOnFire(CVehicle*)
WEAK void* stub_auto_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_48(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventVehicleOnFireD1Ev"); // CEventVehicleOnFire::~CEventVehicleOnFire()
WEAK void* stub_auto_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_49(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity"); // CAEVehicleAudioEntity::Initialise(CEntity*)
WEAK void* stub_auto_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_50(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity"); // CAEVehicleAudioEntity::AddAudioEvent(int, CEntity*)
WEAK void* stub_auto_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_51(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif"); // CAEVehicleAudioEntity::AddAudioEvent(int, float)
WEAK void* stub_auto_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_52(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv"); // CAEVehicleAudioEntity::GetVehicleTypeForAudio()
WEAK void* stub_auto_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_53(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity7ServiceEv"); // CAEVehicleAudioEntity::Service()
WEAK void* stub_auto_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_54(void*, void*, void*, void*, void*, void*) asm("_ZN22CEventEditableResponseC2Ev"); // CEventEditableResponse::CEventEditableResponse()
WEAK void* stub_auto_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_55(void*, void*, void*, void*, void*, void*) asm("_ZN22CEventEditableResponseD2Ev"); // CEventEditableResponse::~CEventEditableResponse()
WEAK void* stub_auto_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_56[0x1000] asm("_ZN30CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR19CPedDamageResponseb"); // _ZN30CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR19CPedDamageResponseb
WEAK void* stub_auto_57(void*, void*, void*, void*, void*, void*) asm("_ZN30CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb"); // CPedDamageResponseCalculatorC1(CEntity const*, float, eWeaponType, ePedPieceTypes, bool)
WEAK void* stub_auto_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_58(void*, void*, void*, void*, void*, void*) asm("_ZN30CPedDamageResponseCalculatorD1Ev"); // CPedDamageResponseCalculatorD1()
WEAK void* stub_auto_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_59(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed3SayEtjfhhh"); // CPed::Say(unsigned short, unsigned int, float, unsigned char, unsigned char, unsigned char)
WEAK void* stub_auto_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_60(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c15TriggerTankFireER7CVectorS1_"); // Fx_c::TriggerTankFire(CVector&, CVector&)
WEAK void* stub_auto_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_61(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c9AddDebrisER7CVectorR6RwRGBAfi"); // Fx_c::AddDebris(CVector&, RwRGBA&, float, int)
WEAK void* stub_auto_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_62[0x1000] asm("_ZN5CBike20DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS6_"); // _ZN5CBike20DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS6_
WEAK void* stub_auto_66(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI11UpdateCarAIEP8CVehicle"); // CCarAI::UpdateCarAI(CVehicle*)
WEAK void* stub_auto_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_67(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI19GetCarToParkAtCoorsEP8CVehicleP7CVector"); // CCarAI::GetCarToParkAtCoors(CVehicle*, CVector*)
WEAK void* stub_auto_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_68(void*, void*, void*, void*, void*, void*) asm("_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle"); // CCarAI::MakeWayForCarWithSiren(CVehicle*)
WEAK void* stub_auto_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_69(void*, void*, void*, void*, void*, void*) asm("_ZN6CGlass21CarWindscreenShattersEP8CVehicleb"); // CGlass::CarWindscreenShatters(CVehicle*, bool)
WEAK void* stub_auto_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_70[0x1000] asm("_ZN6CPlane20ANDROM_COL_ANGLE_MULTE"); // _ZN6CPlane20ANDROM_COL_ANGLE_MULTE
WEAK void* stub_auto_71(void*, void*, void*, void*, void*, void*) asm("_ZN6CStats23GetFatAndMuscleModifierE16eStatModAbilities"); // CStats::GetFatAndMuscleModifier(eStatModAbilitie, short)
WEAK void* stub_auto_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_72[0x1000] asm("_ZN6CWorld20bForceProcessControlE"); // CWorld::bForceProcessControl
WEAK alignas(16) char stub_auto_data_73[0x1000] asm("_ZN7CRemote32TakeRemoteControlledCarFromPlayerEb"); // _ZN7CRemote32TakeRemoteControlledCarFromPlayerEb
WEAK alignas(16) char stub_auto_data_74[0x1000] asm("_ZN7CWanted33bUseNewsHeliInAdditionToPoliceE"); // _ZN7CWanted33bUseNewsHeliInAdditionToPoliceE
WEAK void* stub_auto_75(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df"); // CWeapon::AddGunshell(CEntity*, CVector const&, CVector2D const&, float)
WEAK void* stub_auto_75(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_76(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb"); // CWeapon::FireInstantHit(CEntity*, CVector*, CVector*, CEntity*, CVector*, CVector*, bool, bool)
WEAK void* stub_auto_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_77(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_"); // CWeapon::DoTankDoomAiming(CEntity*, CEntity*, CVector*, CVector*)
WEAK void* stub_auto_77(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_78(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeaponC1E11eWeaponTypei"); // CWeapon::CWeapon(eWeaponType, int)
WEAK void* stub_auto_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_79(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehiclei"); // CShadows::StoreShadowForVehicle(CVehicle*, int)
WEAK void* stub_auto_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_auto_data_80[0x1000] asm("_ZN8CVehicle19WHEELSPIN_FALL_RATEE"); // CVehicle::WHEELSPIN_FALL_RATE
WEAK alignas(16) char stub_auto_data_81[0x1000] asm("_ZN8CVehicle19WHEELSPIN_RISE_RATEE"); // CVehicle::WHEELSPIN_RISE_RATE
WEAK alignas(16) char stub_auto_data_82[0x1000] asm("_ZN8CVehicle21WHEELSPIN_TARGET_RATEE"); // CVehicle::WHEELSPIN_TARGET_RATE
WEAK alignas(16) char stub_auto_data_83[0x1000] asm("_ZN8CVehicle23m_aSpecialHydraulicDataE"); // CVehicle::m_aSpecialHydraulicData
WEAK alignas(16) char stub_auto_data_84[0x1000] asm("_ZN8CVehicle23ms_fRailTrackResistanceE"); // CVehicle::ms_fRailTrackResistance
WEAK alignas(16) char stub_auto_data_85[0x1000] asm("_ZN8CVehicle25bDisableRemoteDetonationE"); // _ZN8CVehicle25bDisableRemoteDetonationE
WEAK alignas(16) char stub_auto_data_86[0x1000] asm("_ZN8CVehicle27WHEELSPIN_INAIR_TARGET_RATEE"); // CVehicle::WHEELSPIN_INAIR_TARGET_RATE
WEAK alignas(16) char stub_auto_data_87[0x1000] asm("_ZN8CVehicle34bDisableRemoteDetonationOnContactE"); // _ZN8CVehicle34bDisableRemoteDetonationOnContactE
WEAK alignas(16) char stub_auto_data_88[0x1000] asm("_ZN8CWeather10EarthquakeE"); // CWeather::Earthquake
WEAK alignas(16) char stub_auto_data_89[0x1000] asm("_ZN9CPhysical16AddToMovingListEv"); // _ZN9CPhysical16AddToMovingListEv
WEAK void* stub_auto_90(void*, void*, void*, void*, void*, void*) asm("_ZNK14CDamageManager13GetDoorStatusE6eDoors"); // CDamageManager::GetDoorStatus(eDoors) const
WEAK void* stub_auto_90(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_91(void*, void*, void*, void*, void*, void*) asm("_ZNK14CDamageManager14GetLightStatusE7eLights"); // CDamageManager::GetLightStatus(eLights) const
WEAK void* stub_auto_91(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_92(void*, void*, void*, void*, void*, void*) asm("_ZNK14CDamageManager14GetPanelStatusEi"); // CDamageManager::GetPanelStatus(int) const
WEAK void* stub_auto_92(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_93(void*, void*, void*, void*, void*, void*) asm("_ZNK14CDamageManager14GetWheelStatusEi"); // CDamageManager::GetWheelStatus(int) const
WEAK void* stub_auto_93(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_97(void*, void*, void*, void*, void*, void*) asm("_ZNK5CPoolI4CPedE5GetAtEi"); // CPool<CPed>::GetAt(int) const
WEAK void* stub_auto_97(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_auto_98(void*, void*, void*, void*, void*, void*) asm("_ZNK5CPoolI7CObjectE5GetAtEi"); // CPool<CObject>::GetAt(int) const
WEAK void* stub_auto_98(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CPed batch.
WEAK void* stub_ped_0(void*, void*, void*, void*, void*, void*) asm("_Z21IsVehiclePointerValidP8CVehicle"); // IsVehiclePointerValid(CVehicle*)
WEAK void* stub_ped_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_1(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups16IsInPlayersGroupEPK4CPed"); // CPedGroups::IsInPlayersGroup(CPed const*)
WEAK void* stub_ped_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_2[0x1000] asm("_ZN10CPlayerPed17bSwipeTargetHeadsE"); // CPlayerPed::bSwipeTargetHeads
WEAK void* stub_ped_3(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType"); // CPlayerPed::MakeChangesForNewWeapon(eWeaponType)
WEAK void* stub_ped_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_4(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv"); // CPlayerPed::GetPlayerInfoForThisPlayerPed()
WEAK void* stub_ped_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_5(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle13GetAmbientRedEv"); // CTimeCycle::GetAmbientRed()
WEAK void* stub_ped_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_6(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle14GetAmbientBlueEv"); // CTimeCycle::GetAmbientBlue()
WEAK void* stub_ped_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_7(void*, void*, void*, void*, void*, void*) asm("_ZN10CTimeCycle15GetAmbientGreenEv"); // CTimeCycle::GetAmbientGreen()
WEAK void* stub_ped_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_8(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c16CopyParentMatrixEv"); // FxSystem_c::CopyParentMatrix()
WEAK void* stub_ped_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_10(void*, void*, void*, void*, void*, void*) asm("_ZN11CPopulation14UpdatePedCountEP4CPedh"); // CPopulation::UpdatePedCount(CPed*, unsigned char)
WEAK void* stub_ped_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_11[0x1000] asm("_ZN11CPopulation16NumMiamiViceCopsE"); // CPopulation::NumMiamiViceCops
WEAK void* stub_ped_12(void*, void*, void*, void*, void*, void*) asm("_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh"); // CAudioEngine::ReportWaterSplash(CPhysical*, float, unsigned char)
WEAK void* stub_ped_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_13[0x1000] asm("_ZN12CPostEffects14m_bNightVisionE"); // CPostEffects::m_bNightVision
WEAK alignas(16) char stub_ped_data_14[0x1000] asm("_ZN12CPostEffects17m_bInfraredVisionE"); // CPostEffects::m_bInfraredVision
WEAK void* stub_ped_15(void*, void*, void*, void*, void*, void*) asm("_ZN12CPostEffects20NightVisionSetLightsEv"); // CPostEffects::NightVisionSetLights()
WEAK void* stub_ped_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_16(void*, void*, void*, void*, void*, void*) asm("_ZN12CPostEffects41InfraredVisionRestoreLightsForHeatObjectsEv"); // CPostEffects::InfraredVisionRestoreLightsForHeatObjects()
WEAK void* stub_ped_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_17(void*, void*, void*, void*, void*, void*) asm("_ZN12CPostEffects45InfraredVisionStoreAndSetLightsForHeatObjectsEP4CPed"); // CPostEffects::InfraredVisionStoreAndSetLightsForHeatObjects(CPed*)
WEAK void* stub_ped_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_18(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski"); // CTaskManager::SetTaskSecondary(CTask*, int)
WEAK void* stub_ped_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_19(void*, void*, void*, void*, void*, void*) asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei"); // CCarEnterExit::GetPositionToOpenCarDoor(CVehicle const&, int)
WEAK void* stub_ped_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_20(void*, void*, void*, void*, void*, void*) asm("_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv"); // CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle()
WEAK void* stub_ped_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_21(void*, void*, void*, void*, void*, void*) asm("_ZN13CEventInWaterC1Ef"); // CEventInWater::CEventInWater(float)
WEAK void* stub_ped_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_22(void*, void*, void*, void*, void*, void*) asm("_ZN13CEventInWaterD1Ev"); // CEventInWater::~CEventInWater()
WEAK void* stub_ped_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_23(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation13KnockDownPedsEv"); // CLocalisation::KnockDownPeds()
WEAK void* stub_ped_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_24(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation16StealFromDeadPedEv"); // CLocalisation::StealFromDeadPed()
WEAK void* stub_ped_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_26(void*, void*, void*, void*, void*, void*) asm("_ZN14CConversations24RemoveConversationForPedEP4CPed"); // CConversations::RemoveConversationForPed(CPed*)
WEAK void* stub_ped_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_27[0x1000] asm("_ZN14CTempColModels15ms_colModelPed2E"); // CTempColModels::ms_colModelPed2
WEAK void* stub_ped_28(void*, void*, void*, void*, void*, void*) asm("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv"); // CPedClothesDesc::GetIsWearingBalaclava()
WEAK void* stub_ped_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_29(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskSimpleLand14LeftFootLandedEv"); // CTaskSimpleLand::LeftFootLanded()
WEAK void* stub_ped_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_30(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskSimpleLand15RightFootLandedEv"); // CTaskSimpleLand::RightFootLanded()
WEAK void* stub_ped_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_31(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed"); // CTaskSimpleSwim::ApplyRollAndPitch(CPed*)
WEAK void* stub_ped_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_32(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence12ProcessFirstEv"); // CPedIntelligence::ProcessFirst()
WEAK void* stub_ped_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_33(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence14SetSeeingRangeEf"); // CPedIntelligence::SetSeeingRange(float)
WEAK void* stub_ped_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_34(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence15SetHearingRangeEf"); // CPedIntelligence::SetHearingRange(float)
WEAK void* stub_ped_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_35(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence16FlushImmediatelyEb"); // CPedIntelligence::FlushImmediately(bool)
WEAK void* stub_ped_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_36(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence21IsInACarOrEnteringOneEv"); // CPedIntelligence::IsInACarOrEnteringOne()
WEAK void* stub_ped_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_37[0x1000] asm("_ZN16CPedIntelligence27ms_fSenseRangeOfMissionPedsE"); // CPedIntelligence::ms_fSenseRangeOfMissionPeds
WEAK void* stub_ped_38(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence7ProcessEv"); // CPedIntelligence::Process()
WEAK void* stub_ped_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_39(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligenceC1EP4CPed"); // CPedIntelligence::CPedIntelligence(CPed*)
WEAK void* stub_ped_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_40(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligenceD1Ev"); // CPedIntelligence::~CPedIntelligence()
WEAK void* stub_ped_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_41(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligencedlEPv"); // CPedIntelligence::operator delete(void*)
WEAK void* stub_ped_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_42(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligencenwEm"); // CPedIntelligence::operator new(unsigned long)
WEAK void* stub_ped_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_43(void*, void*, void*, void*, void*, void*) asm("_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed"); // CTaskSimpleInAir::ApplyRollAndPitch(CPed*)
WEAK void* stub_ped_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_44(void*, void*, void*, void*, void*, void*) asm("_ZN17CAEPedAudioEntity10InitialiseEP7CEntity"); // CAEPedAudioEntity::Initialise(CEntity*)
WEAK void* stub_ped_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_45(void*, void*, void*, void*, void*, void*) asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij"); // CAEPedAudioEntity::AddAudioEvent(int, float, float, CPhysical*, unsigned char, int, unsigned int)
WEAK void* stub_ped_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_46(void*, void*, void*, void*, void*, void*) asm("_ZN17CAEPedAudioEntity7ServiceEv"); // CAEPedAudioEntity::Service()
WEAK void* stub_ped_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_47(void*, void*, void*, void*, void*, void*) asm("_ZN17CAEPedAudioEntity9TerminateEv"); // CAEPedAudioEntity::Terminate()
WEAK void* stub_ped_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_48(void*, void*, void*, void*, void*, void*) asm("_ZN17CPedSaveStructure7ExtractEP4CPed"); // CPedSaveStructure::Extract(CPed*)
WEAK void* stub_ped_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_49(void*, void*, void*, void*, void*, void*) asm("_ZN17CPedSaveStructure9ConstructEP4CPed"); // CPedSaveStructure::Construct(CPed*)
WEAK void* stub_ped_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_50(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexFacialC1Ev"); // CTaskComplexFacial::CTaskComplexFacial()
WEAK void* stub_ped_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_51(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed"); // CTaskSimpleJetPack::RenderJetPack(CPed*)
WEAK void* stub_ped_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_52(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed"); // CTaskSimpleJetPack::ApplyRollAndPitch(CPed*)
WEAK void* stub_ped_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_53[0x1000] asm("_ZN18CVisibilityPlugins18ms_weaponPedsForPCE"); // CVisibilityPlugins::ms_weaponPedsForPC
WEAK void* stub_ped_54(void*, void*, void*, void*, void*, void*) asm("_ZN21CEventAcquaintancePedC2EP4CPed"); // CEventAcquaintancePed::CEventAcquaintancePed(CPed*)
WEAK void* stub_ped_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_55(void*, void*, void*, void*, void*, void*) asm("_ZN21CEventAcquaintancePedD2Ev"); // CEventAcquaintancePed::~CEventAcquaintancePed()
WEAK void* stub_ped_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_56(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb"); // CTaskSimpleHoldEntity::DropEntity(CPed*, bool)
WEAK void* stub_ped_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_57(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb"); // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, AnimationId, AssocGroupId, bool)
WEAK void* stub_ped_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_58(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh"); // CAEPedSpeechAudioEntity::AddSayEvent(int, short, unsigned int, float, unsigned char, unsigned char, unsigned char)
WEAK void* stub_ped_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_59(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity13GetPedTalkingEv"); // CAEPedSpeechAudioEntity::GetPedTalking()
WEAK void* stub_ped_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_60(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity15EnablePedSpeechEv"); // CAEPedSpeechAudioEntity::EnablePedSpeech()
WEAK void* stub_ped_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_61(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity16DisablePedSpeechEs"); // CAEPedSpeechAudioEntity::DisablePedSpeech(short)
WEAK void* stub_ped_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_62(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity17AddScriptSayEventEiihhh"); // CAEPedSpeechAudioEntity::AddScriptSayEvent(int, int, unsigned char, unsigned char, unsigned char)
WEAK void* stub_ped_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_63(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity22CanPedHoldConversationEv"); // CAEPedSpeechAudioEntity::CanPedHoldConversation()
WEAK void* stub_ped_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_64(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity30EnablePedSpeechForScriptSpeechEv"); // CAEPedSpeechAudioEntity::EnablePedSpeechForScriptSpeech()
WEAK void* stub_ped_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_65(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity31DisablePedSpeechForScriptSpeechEs"); // CAEPedSpeechAudioEntity::DisablePedSpeechForScriptSpeech(short)
WEAK void* stub_ped_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_66(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity9TerminateEv"); // CAEPedSpeechAudioEntity::Terminate()
WEAK void* stub_ped_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_67(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntityC1Ev"); // CAEPedSpeechAudioEntity::CAEPedSpeechAudioEntity()
WEAK void* stub_ped_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_72[0x1000] asm("_ZN25CPedToPlayerConversations6m_pPedE"); // CPedToPlayerConversations::m_pPed
WEAK void* stub_ped_73(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c17TriggerFootSplashER7CVector"); // Fx_c::TriggerFootSplash(CVector&)
WEAK void* stub_ped_73(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_74(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c18TriggerWaterSplashER7CVector"); // Fx_c::TriggerWaterSplash(CVector&)
WEAK void* stub_ped_74(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_75(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c8AddBloodER7CVectorS1_if"); // Fx_c::AddBlood(CVector&, CVector&, int, float)
WEAK void* stub_ped_75(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_76(void*, void*, void*, void*, void*, void*) asm("_ZN6CPedIK13PitchForSlopeEv"); // CPedIK::PitchForSlope()
WEAK void* stub_ped_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_77[0x1000] asm("_ZN6CPedIK7XaxisIKE"); // CPedIK::XaxisIK
WEAK void* stub_ped_78(void*, void*, void*, void*, void*, void*) asm("_ZN6CPedIKC1EP4CPed"); // CPedIK::CPedIK(CPed*)
WEAK void* stub_ped_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_79[0x1000] asm("_ZN6CTimer17bSlowMotionActiveE"); // CTimer::bSlowMotionActive
WEAK void* stub_ped_80(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon10InitialiseE11eWeaponTypeiP4CPed"); // CWeapon::Initialise(eWeaponType, int, CPed*)
WEAK void* stub_ped_80(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_81(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon6ReloadEP4CPed"); // CWeapon::Reload(CPed*)
WEAK void* stub_ped_81(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_82(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon8ShutdownEv"); // CWeapon::Shutdown()
WEAK void* stub_ped_82(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_83[0x1000] asm("_ZN8CMirrors20bRenderingReflectionE"); // CMirrors::bRenderingReflection
WEAK void* stub_ped_84(void*, void*, void*, void*, void*, void*) asm("_ZN8CPedType10InitialiseEv"); // CPedType::Initialise()
WEAK void* stub_ped_84(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_85(void*, void*, void*, void*, void*, void*) asm("_ZN8CPedType23GetPedTypeAcquaintancesEi"); // CPedType::GetPedTypeAcquaintances(int)
WEAK void* stub_ped_85(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_86(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups29CreatePickupCoorsCloseToCoorsEfffPfS0_S0_"); // CPickups::CreatePickupCoorsCloseToCoors(float, float, float, float*, float*, float*)
WEAK void* stub_ped_86(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_ped_data_87[0x1000] asm("_ZN8CPickups8aPickUpsE"); // CPickups::aPickUps
WEAK alignas(16) char stub_ped_data_88[0x1000] asm("_ZN9CPedStats13ms_apPedStatsE"); // CPedStats::ms_apPedStats
WEAK void* stub_ped_89(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle12IsPedInGroupEii"); // CPopCycle::IsPedInGroup(int, int)
WEAK void* stub_ped_89(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_90(void*, void*, void*, void*, void*, void*) asm("_ZNK11CEventGroup14GetEventOfTypeEi"); // CEventGroup::GetEventOfType(int) const
WEAK void* stub_ped_90(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_91(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence12GetTaskInAirEv"); // CPedIntelligence::GetTaskInAir() const
WEAK void* stub_ped_91(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_92(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence14FindTaskByTypeEi"); // CPedIntelligence::FindTaskByType(int) const
WEAK void* stub_ped_92(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_ped_93(void*, void*, void*, void*, void*, void*) asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed"); // CPedGroupMembership::IsMember(CPed const*) const
WEAK void* stub_ped_93(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CAudioEngine batch.
WEAK void* stub_aeeng_0(void*, void*, void*, void*, void*, void*) asm("_Z14OS_ThreadSleepi"); // OS_ThreadSleep(int)
WEAK void* stub_aeeng_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeeng_data_1[0x1000] asm("_ZN13CAEAudioEntity20m_pAudioEventVolumesE"); // _ZN13CAEAudioEntity20m_pAudioEventVolumesE
WEAK alignas(16) char stub_aeeng_data_2[0x1000] asm("_ZN14CAEAudioUtility13m_sfLogLookupE"); // _ZN14CAEAudioUtility13m_sfLogLookupE
WEAK void* stub_aeeng_3(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii"); // CAEAudioUtility::GetRandomNumberInRange(int, int)
WEAK void* stub_aeeng_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_4(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager10InitialiseEv"); // CAESoundManager::Initialise()
WEAK void* stub_aeeng_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_5(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager13PauseManuallyEh"); // CAESoundManager::PauseManually(unsigned char)
WEAK void* stub_aeeng_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_6(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager5ResetEv"); // CAESoundManager::Reset()
WEAK void* stub_aeeng_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_7(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager7ServiceEv"); // CAESoundManager::Service()
WEAK void* stub_aeeng_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_8(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager9TerminateEv"); // CAESoundManager::Terminate()
WEAK void* stub_aeeng_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_9(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware10InitialiseEv"); // CAEAudioHardware::Initialise()
WEAK void* stub_aeeng_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_10(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware11GetBeatInfoEP9tBeatInfo"); // CAEAudioHardware::GetBeatInfo(tBeatInfo*)
WEAK void* stub_aeeng_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_11(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware13LoadSoundBankEts"); // CAEAudioHardware::LoadSoundBank(unsigned short, short)
WEAK void* stub_aeeng_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_12(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware14PauseAllSoundsEv"); // CAEAudioHardware::PauseAllSounds()
WEAK void* stub_aeeng_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_13(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware15ResumeAllSoundsEv"); // CAEAudioHardware::ResumeAllSounds()
WEAK void* stub_aeeng_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_14(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware16GetTrackPlayTimeEv"); // CAEAudioHardware::GetTrackPlayTime()
WEAK void* stub_aeeng_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_15(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware17IsSoundBankLoadedEts"); // CAEAudioHardware::IsSoundBankLoaded(unsigned short, short)
WEAK void* stub_aeeng_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_16(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware19GetChannelPlayTimesEsPs"); // CAEAudioHardware::GetChannelPlayTimes(short, short*)
WEAK void* stub_aeeng_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_17(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware20EnableEffectsLoadingEv"); // CAEAudioHardware::EnableEffectsLoading()
WEAK void* stub_aeeng_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_18(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware21DisableEffectsLoadingEv"); // CAEAudioHardware::DisableEffectsLoading()
WEAK void* stub_aeeng_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_19(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware26SetMusicFaderScalingFactorEf"); // CAEAudioHardware::SetMusicFaderScalingFactor(float)
WEAK void* stub_aeeng_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_20(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware27SetMusicMasterScalingFactorEf"); // CAEAudioHardware::SetMusicMasterScalingFactor(float)
WEAK void* stub_aeeng_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_21(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware27SetStreamFaderScalingFactorEf"); // CAEAudioHardware::SetStreamFaderScalingFactor(float)
WEAK void* stub_aeeng_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_22(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware28GetEffectsFaderScalingFactorEv"); // CAEAudioHardware::GetEffectsFaderScalingFactor()
WEAK void* stub_aeeng_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_23(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware28SetEffectsFaderScalingFactorEf"); // CAEAudioHardware::SetEffectsFaderScalingFactor(float)
WEAK void* stub_aeeng_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_24(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware29SetEffectsMasterScalingFactorEf"); // CAEAudioHardware::SetEffectsMasterScalingFactor(float)
WEAK void* stub_aeeng_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_25(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware30SetNonStreamFaderScalingFactorEf"); // CAEAudioHardware::SetNonStreamFaderScalingFactor(float)
WEAK void* stub_aeeng_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_26(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware7ServiceEv"); // CAEAudioHardware::Service()
WEAK void* stub_aeeng_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_27(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware9LoadSoundEtts"); // CAEAudioHardware::LoadSound(unsigned short, unsigned short, short)
WEAK void* stub_aeeng_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_28(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware9TerminateEv"); // CAEAudioHardware::Terminate()
WEAK void* stub_aeeng_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_30(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager10InitialiseEi"); // CAERadioTrackManager::Initialise(int)
WEAK void* stub_aeeng_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_31(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager10StartRadioEP21tVehicleAudioSettings"); // CAERadioTrackManager::StartRadio(tVehicleAudioSettings*)
WEAK void* stub_aeeng_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_32(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager10StartRadioEaafh"); // CAERadioTrackManager::StartRadio(signed char, signed char, float, unsigned char)
WEAK void* stub_aeeng_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_33(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager11RetuneRadioEa"); // CAERadioTrackManager::RetuneRadio(signed char)
WEAK void* stub_aeeng_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_34(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager14SetBassSettingEaf"); // CAERadioTrackManager::SetBassSetting(signed char, float)
WEAK void* stub_aeeng_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_35(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager15ResetStatisticsEv"); // CAERadioTrackManager::ResetStatistics()
WEAK void* stub_aeeng_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_36(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager19GetRadioStationNameEa"); // CAERadioTrackManager::GetRadioStationName(signed char)
WEAK void* stub_aeeng_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_37(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager19SetBassEnhanceOnOffEh"); // CAERadioTrackManager::SetBassEnhanceOnOff(unsigned char)
WEAK void* stub_aeeng_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_38(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager20IsVehicleRadioActiveEv"); // CAERadioTrackManager::IsVehicleRadioActive()
WEAK void* stub_aeeng_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_39(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager22GetRadioStationNameKeyEaPc"); // CAERadioTrackManager::GetRadioStationNameKey(signed char, char*)
WEAK void* stub_aeeng_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_40(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager23DisplayRadioStationNameEv"); // CAERadioTrackManager::DisplayRadioStationName()
WEAK void* stub_aeeng_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_41(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager23SetRadioAutoRetuneOnOffEh"); // CAERadioTrackManager::SetRadioAutoRetuneOnOff(unsigned char)
WEAK void* stub_aeeng_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_42(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager24GetCurrentRadioStationIDEv"); // CAERadioTrackManager::GetCurrentRadioStationID()
WEAK void* stub_aeeng_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_43(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager24InitialiseRadioStationIDEa"); // CAERadioTrackManager::InitialiseRadioStationID(signed char)
WEAK void* stub_aeeng_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_44(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager25HasRadioRetuneJustStartedEv"); // CAERadioTrackManager::HasRadioRetuneJustStarted()
WEAK void* stub_aeeng_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_45(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager26GetRadioStationListenTimesEv"); // CAERadioTrackManager::GetRadioStationListenTimes()
WEAK void* stub_aeeng_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_46(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager5ResetEv"); // CAERadioTrackManager::Reset()
WEAK void* stub_aeeng_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_47(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager7ServiceEi"); // CAERadioTrackManager::Service(int)
WEAK void* stub_aeeng_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_48(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager9IsRadioOnEv"); // CAERadioTrackManager::IsRadioOn()
WEAK void* stub_aeeng_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_49(void*, void*, void*, void*, void*, void*) asm("_ZN20CAERadioTrackManager9StopRadioEP21tVehicleAudioSettingsh"); // CAERadioTrackManager::StopRadio(tVehicleAudioSettings*, unsigned char)
WEAK void* stub_aeeng_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_50(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity17ClearMissionAudioEh"); // CAEScriptAudioEntity::ClearMissionAudio(unsigned char)
WEAK void* stub_aeeng_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_51(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity19PreloadMissionAudioEhi"); // CAEScriptAudioEntity::PreloadMissionAudio(unsigned char, int)
WEAK void* stub_aeeng_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_52(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity20GetMissionAudioEventEh"); // CAEScriptAudioEntity::GetMissionAudioEvent(unsigned char)
WEAK void* stub_aeeng_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_53(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity22PlayLoadedMissionAudioEh"); // CAEScriptAudioEntity::PlayLoadedMissionAudio(unsigned char)
WEAK void* stub_aeeng_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_54(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity23GetMissionAudioPositionEh"); // CAEScriptAudioEntity::GetMissionAudioPosition(unsigned char)
WEAK void* stub_aeeng_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_55(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity23ReportMissionAudioEventEtP9CPhysicalff"); // CAEScriptAudioEntity::ReportMissionAudioEvent(unsigned short, CPhysical*, float, float)
WEAK void* stub_aeeng_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_56(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity23ReportMissionAudioEventEtR7CVector"); // CAEScriptAudioEntity::ReportMissionAudioEvent(unsigned short, CVector&)
WEAK void* stub_aeeng_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_57(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity23SetMissionAudioPositionEhR7CVector"); // CAEScriptAudioEntity::SetMissionAudioPosition(unsigned char, CVector&)
WEAK void* stub_aeeng_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_58(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity28AttachMissionAudioToPhysicalEhP9CPhysical"); // CAEScriptAudioEntity::AttachMissionAudioToPhysical(unsigned char, CPhysical*)
WEAK void* stub_aeeng_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_59(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity28GetMissionAudioLoadingStatusEh"); // CAEScriptAudioEntity::GetMissionAudioLoadingStatus(unsigned char)
WEAK void* stub_aeeng_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_60(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity28IsMissionAudioSampleFinishedEh"); // CAEScriptAudioEntity::IsMissionAudioSampleFinished(unsigned char)
WEAK void* stub_aeeng_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_61(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity5ResetEv"); // CAEScriptAudioEntity::Reset()
WEAK void* stub_aeeng_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_62(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEScriptAudioEntity7ServiceEv"); // CAEScriptAudioEntity::Service()
WEAK void* stub_aeeng_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_63(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEWeaponAudioEntity10InitialiseEv"); // CAEWeaponAudioEntity::Initialise()
WEAK void* stub_aeeng_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_64(void*, void*, void*, void*, void*, void*) asm("_ZN20CAEWeaponAudioEntity5ResetEv"); // CAEWeaponAudioEntity::Reset()
WEAK void* stub_aeeng_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeeng_data_65[0x1000] asm("_ZN21CAEVehicleAudioEntity15s_pPlayerDriverE"); // CAEVehicleAudioEntity::s_pPlayerDriver
WEAK alignas(16) char stub_aeeng_data_66[0x1000] asm("_ZN21CAEVehicleAudioEntity18s_DummyEngineSlotsE"); // CAEVehicleAudioEntity::s_DummyEngineSlots
WEAK alignas(16) char stub_aeeng_data_67[0x1000] asm("_ZN21CAEVehicleAudioEntity21s_HelicoptorsDisabledE"); // CAEVehicleAudioEntity::s_HelicoptorsDisabled
WEAK alignas(16) char stub_aeeng_data_68[0x1000] asm("_ZN21CAEVehicleAudioEntity21s_NextDummyEngineSlotE"); // CAEVehicleAudioEntity::s_NextDummyEngineSlot
WEAK alignas(16) char stub_aeeng_data_69[0x1000] asm("_ZN21CAEVehicleAudioEntity24s_pPlayerAttachedForRadioE"); // _ZN21CAEVehicleAudioEntity24s_pPlayerAttachedForRadioE
WEAK alignas(16) char stub_aeeng_data_70[0x1000] asm("_ZN21CAEVehicleAudioEntity32s_pVehicleAudioSettingsForRadioE"); // _ZN21CAEVehicleAudioEntity32s_pVehicleAudioSettingsForRadioE
WEAK void* stub_aeeng_71(void*, void*, void*, void*, void*, void*) asm("_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicleAudioSettingsForRadioEv"); // CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio()
WEAK void* stub_aeeng_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_77(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEAmbienceTrackManager17StopAmbienceTrackEv"); // CAEAmbienceTrackManager::StopAmbienceTrack()
WEAK void* stub_aeeng_77(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_78(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEAmbienceTrackManager21IsAmbienceRadioActiveEv"); // CAEAmbienceTrackManager::IsAmbienceRadioActive()
WEAK void* stub_aeeng_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_79(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEAmbienceTrackManager21IsAmbienceTrackActiveEv"); // CAEAmbienceTrackManager::IsAmbienceTrackActive()
WEAK void* stub_aeeng_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_80(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEAmbienceTrackManager31StopSpecialMissionAmbienceTrackEv"); // CAEAmbienceTrackManager::StopSpecialMissionAmbienceTrack()
WEAK void* stub_aeeng_80(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_81(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEAmbienceTrackManager5ResetEv"); // CAEAmbienceTrackManager::Reset()
WEAK void* stub_aeeng_81(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_82(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEAmbienceTrackManager7ServiceEi"); // CAEAmbienceTrackManager::Service(int)
WEAK void* stub_aeeng_82(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_83(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity15ReportBulletHitEP7CEntityhR7CVectorf"); // CAECollisionAudioEntity::ReportBulletHit(CEntity*, unsigned char, CVector&, float)
WEAK void* stub_aeeng_83(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_84(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh"); // CAECollisionAudioEntity::ReportCollision(CEntity*, CEntity*, unsigned char, unsigned char, CVector&, CVector*, float, float, unsigned char, unsigned char)
WEAK void* stub_aeeng_84(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_85(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity17ReportWaterSplashE7CVectorf"); // CAECollisionAudioEntity::ReportWaterSplash(CVector, float)
WEAK void* stub_aeeng_85(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_86(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity17ReportWaterSplashEP9CPhysicalfh"); // CAECollisionAudioEntity::ReportWaterSplash(CPhysical*, float, unsigned char)
WEAK void* stub_aeeng_86(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_87(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity21InitialisePostLoadingEv"); // CAECollisionAudioEntity::InitialisePostLoading()
WEAK void* stub_aeeng_87(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_88(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity23ReportObjectDestructionEP7CEntity"); // CAECollisionAudioEntity::ReportObjectDestruction(CEntity*)
WEAK void* stub_aeeng_88(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_89(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity25ReportGlassCollisionEventEiR7CVectorj"); // CAECollisionAudioEntity::ReportGlassCollisionEvent(int, CVector&, unsigned int)
WEAK void* stub_aeeng_89(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_90(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity5ResetEv"); // CAECollisionAudioEntity::Reset()
WEAK void* stub_aeeng_90(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_91(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECollisionAudioEntity7ServiceEv"); // CAECollisionAudioEntity::Service()
WEAK void* stub_aeeng_91(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_92(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager10PauseTrackEh"); // CAECutsceneTrackManager::PauseTrack(unsigned char)
WEAK void* stub_aeeng_92(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_93(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager16PreloadBeatTrackEsh"); // CAECutsceneTrackManager::PreloadBeatTrack(short, unsigned char)
WEAK void* stub_aeeng_93(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_94(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager17StopCutsceneTrackEv"); // CAECutsceneTrackManager::StopCutsceneTrack()
WEAK void* stub_aeeng_94(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_95(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager20PreloadCutsceneTrackEsh"); // CAECutsceneTrackManager::PreloadCutsceneTrack(short, unsigned char)
WEAK void* stub_aeeng_95(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_96(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager21IsCutsceneTrackActiveEv"); // CAECutsceneTrackManager::IsCutsceneTrackActive()
WEAK void* stub_aeeng_96(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_97(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager22GetCutsceneTrackStatusEv"); // CAECutsceneTrackManager::GetCutsceneTrackStatus()
WEAK void* stub_aeeng_97(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_98(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager26PlayPreloadedCutsceneTrackEv"); // CAECutsceneTrackManager::PlayPreloadedCutsceneTrack()
WEAK void* stub_aeeng_98(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_99(void*, void*, void*, void*, void*, void*) asm("_ZN23CAECutsceneTrackManager7ServiceEi"); // CAECutsceneTrackManager::Service(int)
WEAK void* stub_aeeng_99(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_100(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity16StaticInitialiseEv"); // CAEPedSpeechAudioEntity::StaticInitialise()
WEAK void* stub_aeeng_100(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_101(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity5ResetEv"); // CAEPedSpeechAudioEntity::Reset()
WEAK void* stub_aeeng_101(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_102(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity7ServiceEv"); // CAEPedSpeechAudioEntity::Service()
WEAK void* stub_aeeng_102(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeeng_data_103[0x1000] asm("_ZN23CAETwinLoopSoundEntityD2Ev"); // _ZN23CAETwinLoopSoundEntityD2Ev
WEAK void* stub_aeeng_106(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPedlessSpeechAudioEntity10InitialiseEv"); // CAEPedlessSpeechAudioEntity::Initialise()
WEAK void* stub_aeeng_106(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_107(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPedlessSpeechAudioEntity11AddSayEventEisP7CEntityjfhhh"); // CAEPedlessSpeechAudioEntity::AddSayEvent(int, short, CEntity*, unsigned int, float, unsigned char, unsigned char, unsigned char)
WEAK void* stub_aeeng_107(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_108(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPoliceScannerAudioEntity11StopScannerEh"); // CAEPoliceScannerAudioEntity::StopScanner(unsigned char)
WEAK void* stub_aeeng_108(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_109(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPoliceScannerAudioEntity13EnableScannerEv"); // CAEPoliceScannerAudioEntity::EnableScanner()
WEAK void* stub_aeeng_109(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_110(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPoliceScannerAudioEntity14DisableScannerEhh"); // CAEPoliceScannerAudioEntity::DisableScanner(unsigned char, unsigned char)
WEAK void* stub_aeeng_110(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeeng_data_111[0x1000] asm("_ZN27CAEPoliceScannerAudioEntity15s_fVolumeOffsetE"); // CAEPoliceScannerAudioEntity::s_fVolumeOffset
WEAK alignas(16) char stub_aeeng_data_112[0x1000] asm("_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE"); // CAEPoliceScannerAudioEntity::s_pCurrentSlots
WEAK alignas(16) char stub_aeeng_data_113[0x1000] asm("_ZN27CAEPoliceScannerAudioEntity16s_pPSControllingE"); // CAEPoliceScannerAudioEntity::s_pPSControlling
WEAK alignas(16) char stub_aeeng_data_114[0x1000] asm("_ZN27CAEPoliceScannerAudioEntity17s_bScannerDisabledE"); // _ZN27CAEPoliceScannerAudioEntity17s_bScannerDisabledE
WEAK alignas(16) char stub_aeeng_data_115[0x1000] asm("_ZN27CAEPoliceScannerAudioEntity21s_nScannerPlaybackStateE"); // _ZN27CAEPoliceScannerAudioEntity21s_nScannerPlaybackStateE
WEAK alignas(16) char stub_aeeng_data_116[0x1000] asm("_ZN27CAEPoliceScannerAudioEntity28s_NextNewScannerDialogueTimeE"); // CAEPoliceScannerAudioEntity::s_NextNewScannerDialogueTime
WEAK void* stub_aeeng_117(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPoliceScannerAudioEntity5ResetEv"); // CAEPoliceScannerAudioEntity::Reset()
WEAK void* stub_aeeng_117(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_118(void*, void*, void*, void*, void*, void*) asm("_ZN27CAEPoliceScannerAudioEntity7ServiceEv"); // CAEPoliceScannerAudioEntity::Service()
WEAK void* stub_aeeng_118(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_119(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESoundD2Ev"); // CAESound::~CAESound()
WEAK void* stub_aeeng_119(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_120(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr9CloseFileEm"); // CFileMgr::CloseFile(unsigned long)
WEAK void* stub_aeeng_120(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeeng_121(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr9ReadBytesEmPci"); // CFileMgr::ReadBytes(unsigned long, char*, int)
WEAK void* stub_aeeng_121(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CEventHandler batch.
WEAK void* stub_evh_0(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed14AnnoyPlayerPedEb"); // CPlayerPed::AnnoyPlayerPed(bool)
WEAK void* stub_evh_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_1(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup10ReorganiseEv"); // CEventGroup::Reorganise()
WEAK void* stub_evh_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_2(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup10TickEventsEv"); // CEventGroup::TickEvents()
WEAK void* stub_evh_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_3(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup19RemoveInvalidEventsEb"); // CEventGroup::RemoveInvalidEvents(bool)
WEAK void* stub_evh_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_4(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup6RemoveEP6CEvent"); // CEventGroup::Remove(CEvent*)
WEAK void* stub_evh_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_6(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDamage16ComputeDeathAnimEP4CPedb"); // CEventDamage::ComputeDeathAnim(CPed*, bool)
WEAK void* stub_evh_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_7(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDamage16IsSameEventForAIEPS_"); // CEventDamage::IsSameEventForAI(CEventDamage*)
WEAK void* stub_evh_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_8(void*, void*, void*, void*, void*, void*) asm("_ZN12CEventDamage17ComputeDamageAnimEP4CPedb"); // CEventDamage::ComputeDamageAnim(CPed*, bool)
WEAK void* stub_evh_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_10(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager10StopTimersEPK6CEvent"); // CTaskManager::StopTimers(CEvent const*)
WEAK void* stub_evh_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_11(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager22ClearTaskEventResponseEv"); // CTaskManager::ClearTaskEventResponse()
WEAK void* stub_evh_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_12(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib"); // CTaskComplexDie::CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float, float, bool, bool, int, bool)
WEAK void* stub_evh_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_13(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskSimpleDeadC1Eib"); // CTaskSimpleDead::CTaskSimpleDead(int, bool)
WEAK void* stub_evh_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_14(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskSimpleDuck11RestartTaskEP4CPed"); // CTaskSimpleDuck::RestartTask(CPed*)
WEAK void* stub_evh_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_15(void*, void*, void*, void*, void*, void*) asm("_ZN15CTaskSimpleDuckC1Ehts"); // CTaskSimpleDuck::CTaskSimpleDuck(unsigned char, unsigned short, short)
WEAK void* stub_evh_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_16(void*, void*, void*, void*, void*, void*) asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent"); // CEventGroupEvent::CEventGroupEvent(CPed*, CEvent*)
WEAK void* stub_evh_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_17(void*, void*, void*, void*, void*, void*) asm("_ZN16CEventGroupEventD1Ev"); // CEventGroupEvent::~CEventGroupEvent()
WEAK void* stub_evh_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_18(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb"); // CPedIntelligence::AddTaskPhysResponse(CTask*, bool)
WEAK void* stub_evh_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_19(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence20IsPedGoingForCarDoorEv"); // CPedIntelligence::IsPedGoingForCarDoor()
WEAK void* stub_evh_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_20(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence24AddTaskEventResponseTempEP5CTaskb"); // CPedIntelligence::AddTaskEventResponseTemp(CTask*, bool)
WEAK void* stub_evh_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_21(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence27AddTaskEventResponseNonTempEP5CTaskb"); // CPedIntelligence::AddTaskEventResponseNonTemp(CTask*, bool)
WEAK void* stub_evh_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_22(void*, void*, void*, void*, void*, void*) asm("_ZN16CTaskComplexJumpC1Ei"); // CTaskComplexJump::CTaskComplexJump(int)
WEAK void* stub_evh_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_23(void*, void*, void*, void*, void*, void*) asm("_ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii"); // CTaskSimpleBeHit::CTaskSimpleBeHit(CPed*, ePedPieceTypes, int, int)
WEAK void* stub_evh_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_24(void*, void*, void*, void*, void*, void*) asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb"); // CTaskSimpleClimb::TestForClimb(CPed*, CVector&, float&, unsigned char&, bool)
WEAK void* stub_evh_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_25[0x1000] asm("_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE"); // CTaskSimpleClimb::ms_fMinForStretchGrab
WEAK void* stub_evh_26(void*, void*, void*, void*, void*, void*) asm("_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab"); // CTaskSimpleClimb::CTaskSimpleClimb(CEntity*, CVector const&, float, unsigned char, signed char, bool)
WEAK void* stub_evh_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_27(void*, void*, void*, void*, void*, void*) asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih"); // IKChainManager_c::LookAt(char*, CPed*, CEntity*, int, int, RwV3d*, unsigned char, float, int, int, unsigned char)
WEAK void* stub_evh_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_28(void*, void*, void*, void*, void*, void*) asm("_ZN16IKChainManager_c9IsLookingEP4CPed"); // IKChainManager_c::IsLooking(CPed*)
WEAK void* stub_evh_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_29(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed"); // CEventKnockOffBike::SetPedOutCar(CPed*)
WEAK void* stub_evh_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_30(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed"); // CEventKnockOffBike::CalcForcesAndAnims(CPed*)
WEAK void* stub_evh_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_31(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed"); // CEventKnockOffBike::SetPedSafePosition(CPed*)
WEAK void* stub_evh_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_32(void*, void*, void*, void*, void*, void*) asm("_ZN18CEventKnockOffBikeC1Ev"); // CEventKnockOffBike::CEventKnockOffBike()
WEAK void* stub_evh_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_33(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexFacial10SetRequestEiiii"); // CTaskComplexFacial::SetRequest(int, int, int, int)
WEAK void* stub_evh_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_34(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexOnFireC1Ev"); // CTaskComplexOnFire::CTaskComplexOnFire()
WEAK void* stub_evh_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_35(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed"); // CTaskComplexWander::GetWanderTaskByPedType(CPed const&)
WEAK void* stub_evh_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_37(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h"); // CTaskSimpleChoking::UpdateChoke(CPed*, CPed*, unsigned char)
WEAK void* stub_evh_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_38(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskSimpleChokingC1EP4CPedh"); // CTaskSimpleChoking::CTaskSimpleChoking(CPed*, unsigned char)
WEAK void* stub_evh_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_39(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskSimpleHitHeadC1Ev"); // CTaskSimpleHitHead::CTaskSimpleHitHead()
WEAK void* stub_evh_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_41(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb"); // CEventDraggedOutCar::CEventDraggedOutCar(CVehicle const*, CPed const*, bool)
WEAK void* stub_evh_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_42(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventDraggedOutCarD1Ev"); // CEventDraggedOutCar::~CEventDraggedOutCar()
WEAK void* stub_evh_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_43(void*, void*, void*, void*, void*, void*) asm("_ZN19CTaskComplexInWaterC1Ev"); // CTaskComplexInWater::CTaskComplexInWater()
WEAK void* stub_evh_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_44(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b"); // CPedGeometryAnalyser::CanPedTargetPed(CPed&, CPed&, bool)
WEAK void* stub_evh_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_45(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector"); // CPedGeometryAnalyser::ComputePedHitSide(CPed const&, CVector const&)
WEAK void* stub_evh_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_46(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity"); // CPedGeometryAnalyser::CanPedJumpObstacle(CPed const&, CEntity const&)
WEAK void* stub_evh_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_47(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_"); // CPedGeometryAnalyser::CanPedJumpObstacle(CPed const&, CEntity const&, CVector const&, CVector const&)
WEAK void* stub_evh_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_48(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity"); // CPedGeometryAnalyser::ComputeEntityHitSide(CPed const&, CEntity&)
WEAK void* stub_evh_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_49(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector"); // CPedGeometryAnalyser::ComputeMoveDirToAvoidEntity(CPed const&, CEntity&, CVector&)
WEAK void* stub_evh_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_50(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf"); // CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(float, CEntity&, CVector*, float*)
WEAK void* stub_evh_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_51(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector"); // CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(float, CEntity&, CVector*)
WEAK void* stub_evh_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_52(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei"); // CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(CPed const&, CEntity&, CVector const&, CPointRoute&, int)
WEAK void* stub_evh_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_53(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb"); // CTaskComplexLeaveCar::CTaskComplexLeaveCar(CVehicle*, int, int, bool, bool)
WEAK void* stub_evh_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_54(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexRoadRageC1EP4CPed"); // CTaskComplexRoadRage::CTaskComplexRoadRage(CPed*)
WEAK void* stub_evh_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_55(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask"); // CTaskComplexSequence::AddTask(CTask*)
WEAK void* stub_evh_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_56(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexSequenceC1Ev"); // CTaskComplexSequence::CTaskComplexSequence()
WEAK void* stub_evh_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_57(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexStealCarC1EP8CVehicle"); // CTaskComplexStealCar::CTaskComplexStealCar(CVehicle*)
WEAK void* stub_evh_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_58(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih"); // CTaskInteriorUseInfo::CTaskInteriorUseInfo(InteriorInfo_t*, Interior_c*, int, unsigned char)
WEAK void* stub_evh_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_59(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskSimpleShakeFistC1Ev"); // CTaskSimpleShakeFist::CTaskSimpleShakeFist()
WEAK void* stub_evh_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_60(void*, void*, void*, void*, void*, void*) asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent"); // CPedGroupIntelligence::AddEvent(CEvent&)
WEAK void* stub_evh_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_61(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskComplexArrestPedC1EP4CPed"); // CTaskComplexArrestPed::CTaskComplexArrestPed(CPed*)
WEAK void* stub_evh_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_62[0x1000] asm("_ZN21CTaskComplexFleePoint12ms_iFleeTimeE"); // CTaskComplexFleePoint::ms_iFleeTime
WEAK alignas(16) char stub_evh_data_63[0x1000] asm("_ZN21CTaskComplexFleePoint16ms_fSafeDistanceE"); // CTaskComplexFleePoint::ms_fSafeDistance
WEAK void* stub_evh_64(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskComplexFleePointC1ERK7CVectorbfi"); // CTaskComplexFleePoint::CTaskComplexFleePoint(CVector const&, bool, float, int)
WEAK void* stub_evh_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_65(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity"); // CTaskComplexUseEffect::CTaskComplexUseEffect(C2dEffect*, CEntity*)
WEAK void* stub_evh_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_66(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi"); // CTaskSimpleGunControl::CTaskSimpleGunControl(CEntity*, CVector const*, CVector const*, signed char, short, int)
WEAK void* stub_evh_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_68[0x1000] asm("_ZN22CEventVehicleCollision20ms_fMaxPlayerImpulseE"); // CEventVehicleCollision::ms_fMaxPlayerImpulse
WEAK void* stub_evh_70(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj"); // CTaskComplexDestroyCar::CTaskComplexDestroyCar(CVehicle*, unsigned int, unsigned int, unsigned int)
WEAK void* stub_evh_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_71[0x1000] asm("_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE"); // CTaskComplexFleeEntity::ms_iFleeTime
WEAK alignas(16) char stub_evh_data_72[0x1000] asm("_ZN22CTaskComplexFleeEntity16ms_fSafeDistanceE"); // CTaskComplexFleeEntity::ms_fSafeDistance
WEAK alignas(16) char stub_evh_data_73[0x1000] asm("_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE"); // CTaskComplexFleeEntity::ms_iEntityPosCheckPeriod
WEAK alignas(16) char stub_evh_data_74[0x1000] asm("_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE"); // CTaskComplexFleeEntity::ms_fEntityPosChangeThreshold
WEAK void* stub_evh_75(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif"); // CTaskComplexFleeEntity::CTaskComplexFleeEntity(CEntity*, bool, float, int, int, float)
WEAK void* stub_evh_75(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_76(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskComplexPassObjectC1EP4CPedh"); // CTaskComplexPassObject::CTaskComplexPassObject(CPed*, unsigned char)
WEAK void* stub_evh_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_77(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskComplexStuckInAirC1Ev"); // CTaskComplexStuckInAir::CTaskComplexStuckInAir()
WEAK void* stub_evh_77(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_78(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab"); // CTaskSimpleGangDriveBy::CTaskSimpleGangDriveBy(CEntity*, CVector const*, float, signed char, signed char, bool)
WEAK void* stub_evh_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_79(void*, void*, void*, void*, void*, void*) asm("_ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding"); // CEventBuildingCollision::CanTreatBuildingAsObject(CBuilding const&)
WEAK void* stub_evh_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_80(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector"); // CTaskComplexEvasiveStep::CTaskComplexEvasiveStep(CEntity*, CVector const&)
WEAK void* stub_evh_80(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_81(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskComplexHitResponseC1Ei"); // CTaskComplexHitResponse::CTaskComplexHitResponse(int)
WEAK void* stub_evh_81(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_82(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector"); // CTaskComplexPartnerChat::CTaskComplexPartnerChat(char*, CPed*, unsigned char, float, int, unsigned char, unsigned char, CVector)
WEAK void* stub_evh_82(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_85(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskComplexUseSequenceC1Ei"); // CTaskComplexUseSequence::CTaskComplexUseSequence(int)
WEAK void* stub_evh_85(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_87(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb"); // CTaskSimpleRunTimedAnim::CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float, int, int, char const*, bool)
WEAK void* stub_evh_87(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_88(void*, void*, void*, void*, void*, void*) asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi"); // CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(AnimationId, AssocGroupId, int)
WEAK void* stub_evh_88(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_89(void*, void*, void*, void*, void*, void*) asm("_ZN24CTaskComplexFallAndGetUpC1Eii"); // CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(int, int)
WEAK void* stub_evh_89(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_90[0x1000] asm("_ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE"); // CTaskComplexFleeAnyMeans::ms_iShootTime
WEAK alignas(16) char stub_evh_data_91[0x1000] asm("_ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE"); // CTaskComplexFleeAnyMeans::ms_fStealCarDist
WEAK alignas(16) char stub_evh_data_92[0x1000] asm("_ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE"); // CTaskComplexFleeAnyMeans::ms_iShootRecoverTime
WEAK void* stub_evh_93(void*, void*, void*, void*, void*, void*) asm("_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif"); // CTaskComplexFleeAnyMeans::CTaskComplexFleeAnyMeans(CEntity*, bool, float, int, int, int, float, int, float)
WEAK void* stub_evh_93(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_94[0x1000] asm("_ZN24CTaskComplexGangFollower15ms_nUseClimbingE"); // CTaskComplexGangFollower::ms_nUseClimbing
WEAK void* stub_evh_95(void*, void*, void*, void*, void*, void*) asm("_ZN24CTaskComplexInAirAndLandC1Ebb"); // CTaskComplexInAirAndLand::CTaskComplexInAirAndLand(bool, bool)
WEAK void* stub_evh_95(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_96(void*, void*, void*, void*, void*, void*) asm("_ZN24CTaskComplexKillCriminalC1EP4CPedb"); // CTaskComplexKillCriminal::CTaskComplexKillCriminal(CPed*, bool)
WEAK void* stub_evh_96(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_99(void*, void*, void*, void*, void*, void*) asm("_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi"); // CTaskComplexWalkRoundCar::CTaskComplexWalkRoundCar(int, CVector const&, CVehicle const*, bool, int)
WEAK void* stub_evh_99(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_100(void*, void*, void*, void*, void*, void*) asm("_ZN25CEventGotKnockedOverByCarC1EP8CVehicle"); // CEventGotKnockedOverByCar::CEventGotKnockedOverByCar(CVehicle*)
WEAK void* stub_evh_100(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_101(void*, void*, void*, void*, void*, void*) asm("_ZN25CEventGotKnockedOverByCarD1Ev"); // CEventGotKnockedOverByCar::~CEventGotKnockedOverByCar()
WEAK void* stub_evh_101(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_102(void*, void*, void*, void*, void*, void*) asm("_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle"); // CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(CPed const&, CVehicle*)
WEAK void* stub_evh_102(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_103(void*, void*, void*, void*, void*, void*) asm("_ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef"); // CTaskComplexHitPedWithCar::CTaskComplexHitPedWithCar(CVehicle*, float)
WEAK void* stub_evh_103(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_104(void*, void*, void*, void*, void*, void*) asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji"); // CTaskComplexKillPedOnFoot::CTaskComplexKillPedOnFoot(CPed*, int, unsigned int, unsigned int, unsigned int, int)
WEAK void* stub_evh_104(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_105(void*, void*, void*, void*, void*, void*) asm("_ZN25CTaskComplexPolicePursuitC1Ev"); // CTaskComplexPolicePursuit::CTaskComplexPolicePursuit()
WEAK void* stub_evh_105(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_106(void*, void*, void*, void*, void*, void*) asm("_ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_"); // CTaskComplexWalkRoundFire::CTaskComplexWalkRoundFire(int, CVector const&, float, CVector const&)
WEAK void* stub_evh_106(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_107[0x1000] asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE"); // CTaskSimpleAchieveHeading::ms_fHeadingTolerance
WEAK alignas(16) char stub_evh_data_108[0x1000] asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE"); // CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac
WEAK void* stub_evh_109(void*, void*, void*, void*, void*, void*) asm("_ZN25CTaskSimpleAchieveHeadingC1Efff"); // CTaskSimpleAchieveHeading::CTaskSimpleAchieveHeading(float, float, float)
WEAK void* stub_evh_109(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_110(void*, void*, void*, void*, void*, void*) asm("_ZN26CTaskComplexDragPedFromCarC1EP4CPedi"); // CTaskComplexDragPedFromCar::CTaskComplexDragPedFromCar(CPed*, int)
WEAK void* stub_evh_110(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_111[0x1000] asm("_ZN26CTaskComplexSmartFleePoint12ms_iFleeTimeE"); // CTaskComplexSmartFleePoint::ms_iFleeTime
WEAK alignas(16) char stub_evh_data_112[0x1000] asm("_ZN26CTaskComplexSmartFleePoint16ms_fSafeDistanceE"); // CTaskComplexSmartFleePoint::ms_fSafeDistance
WEAK void* stub_evh_113(void*, void*, void*, void*, void*, void*) asm("_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi"); // CTaskComplexSmartFleePoint::CTaskComplexSmartFleePoint(CVector const&, bool, float, int)
WEAK void* stub_evh_113(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_114(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif"); // CTaskComplexCarDriveMission::CTaskComplexCarDriveMission(CVehicle*, CEntity*, int, int, float)
WEAK void* stub_evh_114(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_115(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexExtinguishFiresC1Ev"); // CTaskComplexExtinguishFires::CTaskComplexExtinguishFires()
WEAK void* stub_evh_115(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_116(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexGangJoinRespondC1Eh"); // CTaskComplexGangJoinRespond::CTaskComplexGangJoinRespond(unsigned char)
WEAK void* stub_evh_116(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_117(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib"); // CTaskComplexLeaveCarAndFlee::CTaskComplexLeaveCarAndFlee(CVehicle*, CVector const&, int, int, bool)
WEAK void* stub_evh_117(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_118(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexMoveBackAndJumpC1Ev"); // CTaskComplexMoveBackAndJump::CTaskComplexMoveBackAndJump()
WEAK void* stub_evh_118(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_119[0x1000] asm("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE"); // CTaskComplexSmartFleeEntity::ms_iFleeTime
WEAK alignas(16) char stub_evh_data_120[0x1000] asm("_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE"); // CTaskComplexSmartFleeEntity::ms_fSafeDistance
WEAK alignas(16) char stub_evh_data_121[0x1000] asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE"); // CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod
WEAK alignas(16) char stub_evh_data_122[0x1000] asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE"); // CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold
WEAK void* stub_evh_123(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif"); // CTaskComplexSmartFleeEntity::CTaskComplexSmartFleeEntity(CEntity*, bool, float, int, int, float)
WEAK void* stub_evh_123(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_124(void*, void*, void*, void*, void*, void*) asm("_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity"); // CTaskComplexWalkRoundObject::CTaskComplexWalkRoundObject(int, CVector const&, CEntity*)
WEAK void* stub_evh_124(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_126[0x1000] asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE"); // CTaskComplexFollowPointRoute::ms_fTargetRadius
WEAK alignas(16) char stub_evh_data_127[0x1000] asm("_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE"); // CTaskComplexFollowPointRoute::ms_fSlowDownDistance
WEAK void* stub_evh_128(void*, void*, void*, void*, void*, void*) asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb"); // CTaskComplexFollowPointRoute::CTaskComplexFollowPointRoute(int, CPointRoute const&, int, float, float, bool, bool, bool)
WEAK void* stub_evh_128(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_129(void*, void*, void*, void*, void*, void*) asm("_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff"); // CTaskComplexSeekEntityAiming::CTaskComplexSeekEntityAiming(CEntity*, float, float)
WEAK void* stub_evh_129(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_130(void*, void*, void*, void*, void*, void*) asm("_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib"); // CTaskComplexLeaveCarAndWander::CTaskComplexLeaveCarAndWander(CVehicle*, int, int, bool)
WEAK void* stub_evh_130(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_131(void*, void*, void*, void*, void*, void*) asm("_ZN29CTaskComplexProstituteSolicitC1EP4CPed"); // CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed*)
WEAK void* stub_evh_131(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_132(void*, void*, void*, void*, void*, void*) asm("_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed"); // CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(CPed*)
WEAK void* stub_evh_132(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_133(void*, void*, void*, void*, void*, void*) asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev"); // CTaskComplexGetUpAndStandStill::CTaskComplexGetUpAndStandStill()
WEAK void* stub_evh_133(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_134(void*, void*, void*, void*, void*, void*) asm("_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed"); // CTaskComplexInvestigateDeadPed::CTaskComplexInvestigateDeadPed(CPed*)
WEAK void* stub_evh_134(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_136(void*, void*, void*, void*, void*, void*) asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb"); // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
WEAK void* stub_evh_136(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_137(void*, void*, void*, void*, void*, void*) asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb"); // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
WEAK void* stub_evh_137(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_139(void*, void*, void*, void*, void*, void*) asm("_ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei"); // CTaskComplexScreamInCarThenLeave::CTaskComplexScreamInCarThenLeave(CVehicle*, int)
WEAK void* stub_evh_139(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_evh_data_140[0x1000] asm("_ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE"); // CBuildingPotentialCollisionScanner::ms_fNormalZThreshold
WEAK void* stub_evh_141(void*, void*, void*, void*, void*, void*) asm("_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity"); // CTaskComplexInvestigateDisturbance::CTaskComplexInvestigateDisturbance(CVector const&, CEntity*)
WEAK void* stub_evh_141(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_143(void*, void*, void*, void*, void*, void*) asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff"); // CTaskComplexTurnToFaceEntityOrCoord::CTaskComplexTurnToFaceEntityOrCoord(CEntity*, float, float)
WEAK void* stub_evh_143(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_144(void*, void*, void*, void*, void*, void*) asm("_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b"); // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CEntity*, CVector const&, CVector const&, CVector const&, bool)
WEAK void* stub_evh_144(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_145(void*, void*, void*, void*, void*, void*) asm("_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b"); // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CVector const&, CVector const&, CVector const&, bool)
WEAK void* stub_evh_145(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_146(void*, void*, void*, void*, void*, void*) asm("_ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori"); // CTaskComplexAvoidOtherPedWhileWandering::CTaskComplexAvoidOtherPedWhileWandering(CPed*, CVector const&, int)
WEAK void* stub_evh_146(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_147(void*, void*, void*, void*, void*, void*) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb"); // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
WEAK void* stub_evh_147(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_148(void*, void*, void*, void*, void*, void*) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb"); // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
WEAK void* stub_evh_148(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_149(void*, void*, void*, void*, void*, void*) asm("_ZN5CTask10IsGoToTaskEPKS_"); // CTask::IsGoToTask(CTask const*)
WEAK void* stub_evh_149(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_150(void*, void*, void*, void*, void*, void*) asm("_ZN6CEventnwEm"); // CEvent::operator new(unsigned long)
WEAK void* stub_evh_150(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_151(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted20SetWantedLevelNoDropEi"); // CWanted::SetWantedLevelNoDrop(int)
WEAK void* stub_evh_151(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_152(void*, void*, void*, void*, void*, void*) asm("_ZNK11CEventGroup23GetHighestPriorityEventEv"); // CEventGroup::GetHighestPriorityEvent() const
WEAK void* stub_evh_152(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_153(void*, void*, void*, void*, void*, void*) asm("_ZNK12CEventDamage13ProcessDamageEP4CPed"); // CEventDamage::ProcessDamage(CPed*) const
WEAK void* stub_evh_153(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_154(void*, void*, void*, void*, void*, void*) asm("_ZNK12CEventDamage15ComputeHeadShotERb"); // CEventDamage::ComputeHeadShot(bool&) const
WEAK void* stub_evh_154(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_155(void*, void*, void*, void*, void*, void*) asm("_ZNK12CTaskManager16GetTaskSecondaryEi"); // CTaskManager::GetTaskSecondary(int) const
WEAK void* stub_evh_155(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_156(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed"); // CPedIntelligence::IsFriendlyWith(CPed const&) const
WEAK void* stub_evh_156(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_157(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv"); // CPedIntelligence::GetMoveStateFromGoToTask() const
WEAK void* stub_evh_157(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_158(void*, void*, void*, void*, void*, void*) asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed"); // CPedGroupMembership::IsLeader(CPed const*) const
WEAK void* stub_evh_158(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_159(void*, void*, void*, void*, void*, void*) asm("_ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed"); // CEventObjectCollision::IsHeadOnCollision(CPed const&) const
WEAK void* stub_evh_159(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_evh_160(void*, void*, void*, void*, void*, void*) asm("_ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed"); // CEventBuildingCollision::IsHeadOnCollision(CPed const&) const
WEAK void* stub_evh_160(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CTheScripts batch.
WEAK void* stub_thescr_0(void*, void*, void*, void*, void*, void*) asm("_Z11Multiply3x3P7CVectorPKvPKS_"); // Multiply3x3(CVector*, void const*, CVector const*)
WEAK void* stub_thescr_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_1(void*, void*, void*, void*, void*, void*) asm("_Z21Menu_ShowMissionRetryv"); // Menu_ShowMissionRetry()
WEAK void* stub_thescr_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_2(void*, void*, void*, void*, void*, void*) asm("_Z23RwIm2DRenderLine_BUGFIXPviii"); // RwIm2DRenderLine_BUGFIX(void*, int, int, int)
WEAK void* stub_thescr_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_3(void*, void*, void*, void*, void*, void*) asm("_Z30RpAnimBlendClumpGetAssociationPvi"); // RpAnimBlendClumpGetAssociation(void*, int)
WEAK void* stub_thescr_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_4(void*, void*, void*, void*, void*, void*) asm("_ZN10C3dMarkers14PlaceMarkerSetEjtRK7CVectorfhhhhtfi"); // C3dMarkers::PlaceMarkerSet(unsigned int, unsigned short, CVector const&, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, int)
WEAK void* stub_thescr_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_5(void*, void*, void*, void*, void*, void*) asm("_ZN10CCollision16ProcessColModelsEPvS0_S0_S0_S0_S0_S0_b"); // CCollision::ProcessColModels(void*, void*, void*, void*, void*, void*, void*, bool)
WEAK void* stub_thescr_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_6(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups12GetPedsGroupEP4CPed"); // CPedGroups::GetPedsGroup(CPed*)
WEAK void* stub_thescr_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_7[0x1000] asm("_ZN10CPedGroups20ScriptReferenceIndexE"); // CPedGroups::ScriptReferenceIndex
WEAK void* stub_thescr_8(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups4InitEv"); // CPedGroups::Init()
WEAK void* stub_thescr_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_9(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup14GetEventOfTypeEi"); // CEventGroup::GetEventOfType(int)
WEAK void* stub_thescr_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_10(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroup3AddEPvb"); // CEventGroup::Add(void*, bool)
WEAK void* stub_thescr_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_11[0x1000] asm("_ZN11CPopulation20ms_nTotalMissionPedsE"); // CPopulation::ms_nTotalMissionPeds
WEAK void* stub_thescr_12(void*, void*, void*, void*, void*, void*) asm("_ZN12CCheckpoints11PlaceMarkerEjtP7CVectorS1_fhhhhtfi"); // CCheckpoints::PlaceMarker(unsigned int, unsigned short, CVector*, CVector*, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, int)
WEAK void* stub_thescr_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_14(void*, void*, void*, void*, void*, void*) asm("_ZN12CMenuManager10DrawWindowERK5CRectPci5CRGBAib"); // CMenuManager::DrawWindow(CRect const&, char*, int, CRGBA, int, bool)
WEAK void* stub_thescr_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_15(void*, void*, void*, void*, void*, void*) asm("_ZN12CMenuManager16DrawWindowedTextEfffPcS0_i"); // CMenuManager::DrawWindowedText(float, float, float, char*, char*, int)
WEAK void* stub_thescr_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_16(void*, void*, void*, void*, void*, void*) asm("_ZN12CMenuManager25CheckMissionPackValidMenuEv"); // CMenuManager::CheckMissionPackValidMenu()
WEAK void* stub_thescr_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_18[0x1000] asm("_ZN13CPedIntelligence21RecordEventForScriptEii"); // _ZN13CPedIntelligence21RecordEventForScriptEii
WEAK void* stub_thescr_19(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript7ProcessEv"); // CRunningScript::Process()
WEAK void* stub_thescr_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_23(void*, void*, void*, void*, void*, void*) asm("_ZN16CSimpleTransform12UpdateMatrixEPv"); // CSimpleTransform::UpdateMatrix(void*)
WEAK void* stub_thescr_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_24(void*, void*, void*, void*, void*, void*) asm("_ZN16CSimpleTransform14UpdateRwMatrixEPv"); // CSimpleTransform::UpdateRwMatrix(void*)
WEAK void* stub_thescr_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_25(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts22ReadStreamedScriptDataEv"); // CStreamedScripts::ReadStreamedScriptData()
WEAK void* stub_thescr_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_26(void*, void*, void*, void*, void*, void*) asm("_ZN16CStreamedScripts37GetStreamedScriptWithThisStartAddressEPh"); // CStreamedScripts::GetStreamedScriptWithThisStartAddress(unsigned char*)
WEAK void* stub_thescr_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_27(void*, void*, void*, void*, void*, void*) asm("_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityi"); // CScriptsForBrains::StartNewStreamedScriptBrain(unsigned char, CEntity*, int)
WEAK void* stub_thescr_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_28(void*, void*, void*, void*, void*, void*) asm("_ZN17CScriptsForBrains4InitEv"); // CScriptsForBrains::Init()
WEAK void* stub_thescr_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_29(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleRecording23StopPlaybackRecordedCarEP8CVehicle"); // CVehicleRecording::StopPlaybackRecordedCar(CVehicle*)
WEAK void* stub_thescr_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_30[0x1000] asm("_ZN18CScripted2dEffects12ms_activatedE"); // CScripted2dEffects::ms_activated
WEAK alignas(16) char stub_thescr_data_31[0x1000] asm("_ZN18CScripted2dEffects20ScriptReferenceIndexE"); // CScripted2dEffects::ScriptReferenceIndex
WEAK void* stub_thescr_33(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEP4CPed"); // CTaskComplexWander::GetWanderTaskByPedType(CPed*)
WEAK void* stub_thescr_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_34[0x1000] asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE"); // CDecisionMakerTypes::m_pPedDecisionTypes
WEAK alignas(16) char stub_thescr_data_35[0x1000] asm("_ZN19CDecisionMakerTypes20ScriptReferenceIndexE"); // CDecisionMakerTypes::ScriptReferenceIndex
WEAK void* stub_thescr_36(void*, void*, void*, void*, void*, void*) asm("_ZN19CDecisionMakerTypesC1Ev"); // CDecisionMakerTypes::CDecisionMakerTypes()
WEAK void* stub_thescr_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_37(void*, void*, void*, void*, void*, void*) asm("_ZN19CEventScriptCommandC1EiPvb"); // CEventScriptCommand::CEventScriptCommand(int, void*, bool)
WEAK void* stub_thescr_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_38(void*, void*, void*, void*, void*, void*) asm("_ZN19CPedGroupMembership10IsFollowerEv"); // CPedGroupMembership::IsFollower()
WEAK void* stub_thescr_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_39(void*, void*, void*, void*, void*, void*) asm("_ZN19CPedGroupMembership12RemoveMemberEP4CPed"); // CPedGroupMembership::RemoveMember(CPed*)
WEAK void* stub_thescr_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_41(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexSequence7AddTaskEPv"); // CTaskComplexSequence::AddTask(void*)
WEAK void* stub_thescr_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_47(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed16SetCharCreatedByEi"); // CPed::SetCharCreatedBy(int)
WEAK void* stub_thescr_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_48(void*, void*, void*, void*, void*, void*) asm("_ZN4CPed8IsPlayerEv"); // CPed::IsPlayer()
WEAK void* stub_thescr_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_49[0x1000] asm("_ZN5CGame16bMissionPackGameE"); // CGame::bMissionPackGame
WEAK void* stub_thescr_50(void*, void*, void*, void*, void*, void*) asm("_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff"); // CHeli::SearchLightCone(int, CVector, CVector, float, float, unsigned char, unsigned char, CVector*, CVector*, CVector*, bool, float, float, float, float)
WEAK void* stub_thescr_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_51(void*, void*, void*, void*, void*, void*) asm("_ZN5CText26GetNameOfLoadedMissionTextEPc"); // CText::GetNameOfLoadedMissionText(char*)
WEAK void* stub_thescr_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_52(void*, void*, void*, void*, void*, void*) asm("_ZN5CText4LoadEb"); // CText::Load(bool)
WEAK void* stub_thescr_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_53(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools10GetVehicleEi"); // CPools::GetVehicle(int)
WEAK void* stub_thescr_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_54(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools12GetObjectRefEP7CObject"); // CPools::GetObjectRef(CObject*)
WEAK void* stub_thescr_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_55(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools13GetVehicleRefEP8CVehicle"); // CPools::GetVehicleRef(CVehicle*)
WEAK void* stub_thescr_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_56(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools6GetPedEi"); // CPools::GetPed(int)
WEAK void* stub_thescr_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_57(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools9GetObjectEi"); // CPools::GetObject(int)
WEAK void* stub_thescr_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_58(void*, void*, void*, void*, void*, void*) asm("_ZN6CPools9GetPedRefEP4CPed"); // CPools::GetPedRef(CPed*)
WEAK void* stub_thescr_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_thescr_data_59[0x1000] asm("_ZN6CTimer15ms_fOldTimeStepE"); // CTimer::ms_fOldTimeStep
WEAK void* stub_thescr_60(void*, void*, void*, void*, void*, void*) asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfPvPP7CEntitybbbbbbS3_"); // CWorld::ProcessVerticalLine(CVector const&, float, void*, CEntity**, bool, bool, bool, bool, bool, bool, void*)
WEAK void* stub_thescr_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_61(void*, void*, void*, void*, void*, void*) asm("_ZN7CMatrix14UpdateRwMatrixEPv"); // CMatrix::UpdateRwMatrix(void*)
WEAK void* stub_thescr_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_62(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr9CloseFileEPv"); // CFileMgr::CloseFile(void*)
WEAK void* stub_thescr_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_63(void*, void*, void*, void*, void*, void*) asm("_ZN8CFileMgr9ReadBytesEPvS0_i"); // CFileMgr::ReadBytes(void*, void*, int)
WEAK void* stub_thescr_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_64(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows21RenderIndicatorShadowEyhPvP7CVectorfffff"); // CShadows::RenderIndicatorShadow(unsigned long long, unsigned char, void*, CVector*, float, float, float, float, float)
WEAK void* stub_thescr_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_65(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle12CanBeDeletedEv"); // CVehicle::CanBeDeleted()
WEAK void* stub_thescr_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_66(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle22ChangeLawEnforcerStateEi"); // CVehicle::ChangeLawEnforcerState(int)
WEAK void* stub_thescr_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_67(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicle23IsLawEnforcementVehicleEv"); // CVehicle::IsLawEnforcementVehicle()
WEAK void* stub_thescr_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_68(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // CSprite2d::Draw(CRect const&, CRGBA const&)
WEAK void* stub_thescr_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_69(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d4DrawEffffffffRK5CRGBA"); // CSprite2d::Draw(float, float, float, float, float, float, float, float, CRGBA const&)
WEAK void* stub_thescr_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_thescr_70(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d6DeleteEv"); // CSprite2d::Delete()
WEAK void* stub_thescr_70(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CPlayerPed batch.
WEAK void* stub_pped_0(void*, void*, void*, void*, void*, void*) asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj"); // RwIm3DTransform(RxObjSpace3DVertex*, unsigned int, RwMatrixTag*, unsigned int)
WEAK void* stub_pped_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_1(void*, void*, void*, void*, void*, void*) asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti"); // RwIm3DRenderIndexedPrimitive(RwPrimitiveType, unsigned short*, int)
WEAK void* stub_pped_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_2(void*, void*, void*, void*, void*, void*) asm("_Z9RwIm3DEndv"); // RwIm3DEnd()
WEAK void* stub_pped_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pped_data_3[0x1000] asm("_ZN10CGameLogic29bPlayersCannotTargetEachotherE"); // CGameLogic::bPlayersCannotTargetEachother
WEAK void* stub_pped_4(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups11RemoveGroupEi"); // CPedGroups::RemoveGroup(int)
WEAK void* stub_pped_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_5(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_"); // CPedGroups::AreInSameGroup(CPed const*, CPed const*)
WEAK void* stub_pped_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_6(void*, void*, void*, void*, void*, void*) asm("_ZN10CPedGroups8AddGroupEv"); // CPedGroups::AddGroup()
WEAK void* stub_pped_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pped_data_8[0x1000] asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE"); // CAnimManager::ms_aAnimAssocGroups
WEAK void* stub_pped_12(void*, void*, void*, void*, void*, void*) asm("_ZN14CWeaponEffects14ClearCrossHairEi"); // CWeaponEffects::ClearCrossHair(int)
WEAK void* stub_pped_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_13(void*, void*, void*, void*, void*, void*) asm("_ZN15CPedClothesDescC1Ev"); // CPedClothesDesc::CPedClothesDesc()
WEAK void* stub_pped_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_14(void*, void*, void*, void*, void*, void*) asm("_ZN16CEventGunAimedAtC1EP4CPed"); // CEventGunAimedAt::CEventGunAimedAt(CPed*)
WEAK void* stub_pped_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_15(void*, void*, void*, void*, void*, void*) asm("_ZN16CEventGunAimedAtD1Ev"); // CEventGunAimedAt::~CEventGunAimedAt()
WEAK void* stub_pped_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_16(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedIntelligence17FlushIntelligenceEv"); // CPedIntelligence::FlushIntelligence()
WEAK void* stub_pped_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pped_data_17[0x1000] asm("_ZN16CTaskSimpleFight12m_aComboDataE"); // CTaskSimpleFight::m_aComboData
WEAK void* stub_pped_18(void*, void*, void*, void*, void*, void*) asm("_ZN17CEntryExitManager25WeAreInInteriorTransitionEv"); // CEntryExitManager::WeAreInInteriorTransition()
WEAK void* stub_pped_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_19(void*, void*, void*, void*, void*, void*) asm("_ZN19CPedGroupMembership11AddFollowerEP4CPed"); // CPedGroupMembership::AddFollower(CPed*)
WEAK void* stub_pped_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_20(void*, void*, void*, void*, void*, void*) asm("_ZN19CPedGroupMembership18RemoveAllFollowersEb"); // CPedGroupMembership::RemoveAllFollowers(bool)
WEAK void* stub_pped_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pped_data_21[0x1000] asm("_ZN19CPedGroupMembership28ms_fPlayerGroupMaxSeparationE"); // CPedGroupMembership::ms_fPlayerGroupMaxSeparation
WEAK void* stub_pped_22(void*, void*, void*, void*, void*, void*) asm("_ZN19CPedGroupMembership9SetLeaderEP4CPed"); // CPedGroupMembership::SetLeader(CPed*)
WEAK void* stub_pped_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_23(void*, void*, void*, void*, void*, void*) asm("_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi"); // CPedGroupIntelligence::SetDefaultTaskAllocatorType(int)
WEAK void* stub_pped_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_24(void*, void*, void*, void*, void*, void*) asm("_ZN21CPedGroupIntelligence31ReportAllBarScriptTasksFinishedEv"); // CPedGroupIntelligence::ReportAllBarScriptTasksFinished()
WEAK void* stub_pped_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_25(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskComplexBeInGroupC1Eib"); // CTaskComplexBeInGroup::CTaskComplexBeInGroup(int, bool)
WEAK void* stub_pped_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_26(void*, void*, void*, void*, void*, void*) asm("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup"); // CEventEditableResponse::ComputeResponseTaskType(CPedGroup*)
WEAK void* stub_pped_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_27(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity"); // CAEPedSpeechAudioEntity::Initialise(CEntity*)
WEAK void* stub_pped_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_28(void*, void*, void*, void*, void*, void*) asm("_ZN23CAEPedSpeechAudioEntity9SetCJMoodEsjsss"); // CAEPedSpeechAudioEntity::SetCJMood(short, unsigned int, short, short, short)
WEAK void* stub_pped_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_29(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskSimplePlayerOnFootC1Ev"); // CTaskSimplePlayerOnFoot::CTaskSimplePlayerOnFoot()
WEAK void* stub_pped_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_32(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont11PrintStringEffPt"); // CFont::PrintString(float, float, unsigned short*)
WEAK void* stub_pped_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_33(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont12SetDropColorE5CRGBA"); // CFont::SetDropColor(CRGBA)
WEAK void* stub_pped_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_34(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont12SetFontStyleEh"); // CFont::SetFontStyle(unsigned char)
WEAK void* stub_pped_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_35(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont13SetBackgroundEhh"); // CFont::SetBackground(unsigned char, unsigned char)
WEAK void* stub_pped_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_36(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont13SetCentreSizeEf"); // CFont::SetCentreSize(float)
WEAK void* stub_pped_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_37(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont14SetOrientationEh"); // CFont::SetOrientation(unsigned char)
WEAK void* stub_pped_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_38(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont15SetProportionalEh"); // CFont::SetProportional(unsigned char)
WEAK void* stub_pped_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_39(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont7SetEdgeEa"); // CFont::SetEdge(signed char)
WEAK void* stub_pped_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_40(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont8SetColorE5CRGBA"); // CFont::SetColor(CRGBA)
WEAK void* stub_pped_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_41(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont8SetScaleEf"); // CFont::SetScale(float)
WEAK void* stub_pped_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_42(void*, void*, void*, void*, void*, void*) asm("_ZN6CEventC2Ev"); // CEvent::CEvent()
WEAK void* stub_pped_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_43(void*, void*, void*, void*, void*, void*) asm("_ZN6CEventD1Ev"); // CEvent::~CEvent()
WEAK void* stub_pped_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_44(void*, void*, void*, void*, void*, void*) asm("_ZN6CMBlur12SetDrunkBlurEf"); // CMBlur::SetDrunkBlur(float)
WEAK void* stub_pped_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_45(void*, void*, void*, void*, void*, void*) asm("_ZN6CMBlur14ClearDrunkBlurEv"); // CMBlur::ClearDrunkBlur()
WEAK void* stub_pped_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_46(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc"); // CRadar::SetEntityBlip(eBlipType, int, unsigned int, eBlipDisplay, char*)
WEAK void* stub_pped_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_47(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar15ChangeBlipScaleEii"); // CRadar::ChangeBlipScale(int, int)
WEAK void* stub_pped_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_48(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar15SetBlipFriendlyEih"); // CRadar::SetBlipFriendly(int, unsigned char)
WEAK void* stub_pped_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_49(void*, void*, void*, void*, void*, void*) asm("_ZN6CRadar16ChangeBlipColourEij"); // CRadar::ChangeBlipColour(int, unsigned int)
WEAK void* stub_pped_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pped_data_50[0x1000] asm("_ZN6CWorld14bIncludeBikersE"); // CWorld::bIncludeBikers
WEAK void* stub_pped_51(void*, void*, void*, void*, void*, void*) asm("_ZN7CDarkel13FrenzyOnGoingEv"); // CDarkel::FrenzyOnGoing()
WEAK void* stub_pped_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_52(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted14SetWantedLevelEi"); // CWanted::SetWantedLevel(int)
WEAK void* stub_pped_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_53(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted16CheatWantedLevelEi"); // CWanted::CheatWantedLevel(int)
WEAK void* stub_pped_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_54(void*, void*, void*, void*, void*, void*) asm("_ZN7CWanted6UpdateEv"); // CWanted::Update()
WEAK void* stub_pped_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_55(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon12StaticUpdateEv"); // CWeapon::StaticUpdate()
WEAK void* stub_pped_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_56(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon16StopWeaponEffectEv"); // CWeapon::StopWeaponEffect()
WEAK void* stub_pped_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_57(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon19CanBeUsedFor2PlayerEv"); // CWeapon::CanBeUsedFor2Player()
WEAK void* stub_pped_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_58(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon21HasWeaponAmmoToBeUsedEv"); // CWeapon::HasWeaponAmmoToBeUsed()
WEAK void* stub_pped_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_59(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon27TargetWeaponRangeMultiplierEP7CEntityS1_"); // CWeapon::TargetWeaponRangeMultiplier(CEntity*, CEntity*)
WEAK void* stub_pped_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_60(void*, void*, void*, void*, void*, void*) asm("_ZN7CWeapon6UpdateEP4CPed"); // CWeapon::Update(CPed*)
WEAK void* stub_pped_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_61(void*, void*, void*, void*, void*, void*) asm("_ZN8CClothes27GetDefaultPlayerMotionGroupEv"); // CClothes::GetDefaultPlayerMotionGroup()
WEAK void* stub_pped_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pped_data_62[0x1000] asm("_ZN8CVehicle23m_pTappedGasTankVehicleE"); // CVehicle::m_pTappedGasTankVehicle
WEAK void* stub_pped_63(void*, void*, void*, void*, void*, void*) asm("_ZN9CPedGroup24PlayerGaveCommand_AttackEP4CPedS1_"); // CPedGroup::PlayerGaveCommand_Attack(CPed*, CPed*)
WEAK void* stub_pped_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_64(void*, void*, void*, void*, void*, void*) asm("_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed"); // CPedGroup::FindDistanceToNearestMember(CPed**)
WEAK void* stub_pped_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_65(void*, void*, void*, void*, void*, void*) asm("_ZN9CPedGroup28FindDistanceToFurthestMemberEv"); // CPedGroup::FindDistanceToFurthestMember()
WEAK void* stub_pped_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_66(void*, void*, void*, void*, void*, void*) asm("_ZN9CPedGroup7ProcessEv"); // CPedGroup::Process()
WEAK void* stub_pped_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_67(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_"); // CSprite2d::DrawBarChart(float, float, unsigned short, unsigned char, float, signed char, unsigned char, unsigned char, CRGBA, CRGBA)
WEAK void* stub_pped_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_68(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence12GetTaskThrowEv"); // CPedIntelligence::GetTaskThrow() const
WEAK void* stub_pped_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_69(void*, void*, void*, void*, void*, void*) asm("_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector"); // CPedIntelligence::IsInSeeingRange(CVector const&) const
WEAK void* stub_pped_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_70(void*, void*, void*, void*, void*, void*) asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv"); // CPedGroupMembership::CountMembersExcludingLeader() const
WEAK void* stub_pped_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_71(void*, void*, void*, void*, void*, void*) asm("_ZNK19CPedGroupMembership9GetMemberEi"); // CPedGroupMembership::GetMember(int) const
WEAK void* stub_pped_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pped_72(void*, void*, void*, void*, void*, void*) asm("_ZNK22CEventEditableResponse11WillRespondEv"); // CEventEditableResponse::WillRespond() const
WEAK void* stub_pped_72(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CAEVehicleAudioEntity batch.
WEAK void* stub_aeveh_0(void*, void*, void*, void*, void*, void*) asm("_ZN14CAEAudioEntity16UpdateParametersEP8CAESounds"); // CAEAudioEntity::UpdateParameters(CAESound*, short)
WEAK void* stub_aeveh_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeveh_data_1[0x1000] asm("_ZN14CAEAudioEntity20m_pAudioEventVolumesE"); // CAEAudioEntity::m_pAudioEventVolumes
WEAK void* stub_aeveh_2(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility10AudioLog10Ef"); // CAEAudioUtility::AudioLog10(float)
WEAK void* stub_aeveh_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_3(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility18GetPiecewiseLinearEfsPA2_f"); // CAEAudioUtility::GetPiecewiseLinear(float, short, float (*) [2])
WEAK void* stub_aeveh_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_4(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility18ResolveProbabilityEf"); // CAEAudioUtility::ResolveProbability(float)
WEAK void* stub_aeveh_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_5(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility19FindVehicleOfPlayerEv"); // CAEAudioUtility::FindVehicleOfPlayer()
WEAK void* stub_aeveh_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_6(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEff"); // CAEAudioUtility::GetRandomNumberInRange(float, float)
WEAK void* stub_aeveh_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_7(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound"); // CAESoundManager::RequestNewSound(CAESound*)
WEAK void* stub_aeveh_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_8(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager22CancelSoundsInBankSlotEsh"); // CAESoundManager::CancelSoundsInBankSlot(short, unsigned char)
WEAK void* stub_aeveh_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_9(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs"); // CAESoundManager::AreSoundsPlayingInBankSlot(short)
WEAK void* stub_aeveh_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_10(void*, void*, void*, void*, void*, void*) asm("_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity"); // CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(short, CAEAudioEntity*)
WEAK void* stub_aeveh_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeveh_data_11[0x1000] asm("_ZN21CAEWeatherAudioEntity14m_sfRainVolumeE"); // CAEWeatherAudioEntity::m_sfRainVolume
WEAK void* stub_aeveh_12(void*, void*, void*, void*, void*, void*) asm("_ZN22CAETwinLoopSoundEntity10InitialiseEsssP14CAEAudioEntityttss"); // CAETwinLoopSoundEntity::Initialise(short, short, short, CAEAudioEntity*, unsigned short, unsigned short, short, short)
WEAK void* stub_aeveh_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_13(void*, void*, void*, void*, void*, void*) asm("_ZN22CAETwinLoopSoundEntity17PlayTwinLoopSoundE7CVectorfffft"); // CAETwinLoopSoundEntity::PlayTwinLoopSound(CVector, float, float, float, float, unsigned short)
WEAK void* stub_aeveh_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_14(void*, void*, void*, void*, void*, void*) asm("_ZN22CAETwinLoopSoundEntity18StopSoundAndForgetEv"); // CAETwinLoopSoundEntity::StopSoundAndForget()
WEAK void* stub_aeveh_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_15(void*, void*, void*, void*, void*, void*) asm("_ZN22CAETwinLoopSoundEntity19UpdateTwinLoopSoundE7CVectorff"); // CAETwinLoopSoundEntity::UpdateTwinLoopSound(CVector, float, float)
WEAK void* stub_aeveh_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_16(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs"); // CAESound::Initialise(short, short, CAEAudioEntity*, CVector, float, float, float, float, unsigned char, unsigned short, float, short)
WEAK void* stub_aeveh_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_17(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESound11SetPositionE7CVector"); // CAESound::SetPosition(CVector)
WEAK void* stub_aeveh_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_18(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESound18StopSoundAndForgetEv"); // CAESound::StopSoundAndForget()
WEAK void* stub_aeveh_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_19(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESound24SetIndividualEnvironmentEtt"); // CAESound::SetIndividualEnvironment(unsigned short, unsigned short)
WEAK void* stub_aeveh_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_20(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity"); // CAESound::RegisterWithPhysicalEntity(CEntity*)
WEAK void* stub_aeveh_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeveh_21(void*, void*, void*, void*, void*, void*) asm("_ZN8CAESound9StopSoundEv"); // CAESound::StopSound()
WEAK void* stub_aeveh_21(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CRunningScript batch (incl. 27 ProcessCommands ranges).
WEAK void* stub_runscr_0(void*, void*, void*, void*, void*, void*) asm("_ZN11CPlayerInfo22IsRestartingAfterDeathEv"); // CPlayerInfo::IsRestartingAfterDeath()
WEAK void* stub_runscr_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_1(void*, void*, void*, void*, void*, void*) asm("_ZN11CPlayerInfo23IsRestartingAfterArrestEv"); // CPlayerInfo::IsRestartingAfterArrest()
WEAK void* stub_runscr_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_runscr_data_2[0x1000] asm("_ZN11CTheScripts11ScriptSpaceE"); // CTheScripts::ScriptSpace
WEAK alignas(16) char stub_runscr_data_3[0x1000] asm("_ZN11CTheScripts14OnAMissionFlagE"); // CTheScripts::OnAMissionFlag
WEAK alignas(16) char stub_runscr_data_4[0x1000] asm("_ZN11CTheScripts16CommandsExecutedE"); // CTheScripts::CommandsExecuted
WEAK alignas(16) char stub_runscr_data_5[0x1000] asm("_ZN11CTheScripts18FailCurrentMissionE"); // CTheScripts::FailCurrentMission
WEAK alignas(16) char stub_runscr_data_6[0x1000] asm("_ZN11CTheScripts31LocalVariablesForCurrentMissionE"); // CTheScripts::LocalVariablesForCurrentMission
WEAK alignas(16) char stub_runscr_data_7[0x1000] asm("_ZN11CTheScripts7DbgFlagE"); // CTheScripts::DbgFlag
WEAK void* stub_runscr_8(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript20ProcessCommands0To99Ei"); // CRunningScript::ProcessCommands0To99(int)
WEAK void* stub_runscr_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_9(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands100To199Ei"); // CRunningScript::ProcessCommands100To199(int)
WEAK void* stub_runscr_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_10(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands200To299Ei"); // CRunningScript::ProcessCommands200To299(int)
WEAK void* stub_runscr_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_11(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands300To399Ei"); // CRunningScript::ProcessCommands300To399(int)
WEAK void* stub_runscr_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_12(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands400To499Ei"); // CRunningScript::ProcessCommands400To499(int)
WEAK void* stub_runscr_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_13(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands500To599Ei"); // CRunningScript::ProcessCommands500To599(int)
WEAK void* stub_runscr_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_14(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands600To699Ei"); // CRunningScript::ProcessCommands600To699(int)
WEAK void* stub_runscr_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_15(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands700To799Ei"); // CRunningScript::ProcessCommands700To799(int)
WEAK void* stub_runscr_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_16(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands800To899Ei"); // CRunningScript::ProcessCommands800To899(int)
WEAK void* stub_runscr_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_17(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript23ProcessCommands900To999Ei"); // CRunningScript::ProcessCommands900To999(int)
WEAK void* stub_runscr_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_18(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1000To1099Ei"); // CRunningScript::ProcessCommands1000To1099(int)
WEAK void* stub_runscr_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_19(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1100To1199Ei"); // CRunningScript::ProcessCommands1100To1199(int)
WEAK void* stub_runscr_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_20(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1200To1299Ei"); // CRunningScript::ProcessCommands1200To1299(int)
WEAK void* stub_runscr_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_21(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1300To1399Ei"); // CRunningScript::ProcessCommands1300To1399(int)
WEAK void* stub_runscr_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_22(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1400To1499Ei"); // CRunningScript::ProcessCommands1400To1499(int)
WEAK void* stub_runscr_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_23(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1500To1599Ei"); // CRunningScript::ProcessCommands1500To1599(int)
WEAK void* stub_runscr_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_24(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1600To1699Ei"); // CRunningScript::ProcessCommands1600To1699(int)
WEAK void* stub_runscr_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_25(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1700To1799Ei"); // CRunningScript::ProcessCommands1700To1799(int)
WEAK void* stub_runscr_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_26(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1800To1899Ei"); // CRunningScript::ProcessCommands1800To1899(int)
WEAK void* stub_runscr_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_27(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands1900To1999Ei"); // CRunningScript::ProcessCommands1900To1999(int)
WEAK void* stub_runscr_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_28(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2000To2099Ei"); // CRunningScript::ProcessCommands2000To2099(int)
WEAK void* stub_runscr_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_29(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2100To2199Ei"); // CRunningScript::ProcessCommands2100To2199(int)
WEAK void* stub_runscr_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_30(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2200To2299Ei"); // CRunningScript::ProcessCommands2200To2299(int)
WEAK void* stub_runscr_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_31(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2300To2399Ei"); // CRunningScript::ProcessCommands2300To2399(int)
WEAK void* stub_runscr_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_32(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2400To2499Ei"); // CRunningScript::ProcessCommands2400To2499(int)
WEAK void* stub_runscr_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_33(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2500To2599Ei"); // CRunningScript::ProcessCommands2500To2599(int)
WEAK void* stub_runscr_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_34(void*, void*, void*, void*, void*, void*) asm("_ZN14CRunningScript25ProcessCommands2600To2699Ei"); // CRunningScript::ProcessCommands2600To2699(int)
WEAK void* stub_runscr_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_runscr_data_35[0x1000] asm("_ZN14CTaskSequences15ms_taskSequenceE"); // CTaskSequences::ms_taskSequence
WEAK alignas(16) char stub_runscr_data_36[0x1000] asm("_ZN14CTaskSequences18ms_iActiveSequenceE"); // CTaskSequences::ms_iActiveSequence
WEAK void* stub_runscr_37(void*, void*, void*, void*, void*, void*) asm("_ZN21CPedGroupIntelligence20SetScriptCommandTaskEP4CPedRK5CTask"); // CPedGroupIntelligence::SetScriptCommandTask(CPed*, CTask const&)
WEAK void* stub_runscr_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_38(void*, void*, void*, void*, void*, void*) asm("_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhhPKcS6_i"); // CTaskSimpleHoldEntity::CTaskSimpleHoldEntity(CEntity*, CVector const*, unsigned char, unsigned char, char const*, char const*, int)
WEAK void* stub_runscr_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_runscr_data_40[0x1000] asm("_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE"); // CPedScriptedTaskRecord::ms_scriptedTasks
WEAK void* stub_runscr_42(void*, void*, void*, void*, void*, void*) asm("_ZN23CTaskSimpleRunNamedAnimC1EPKcS1_ifibbbb"); // CTaskSimpleRunNamedAnim::CTaskSimpleRunNamedAnim(char const*, char const*, int, float, int, bool, bool, bool, bool)
WEAK void* stub_runscr_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_48(void*, void*, void*, void*, void*, void*) asm("_ZN5CTaskD2Ev"); // CTask::~CTask()
WEAK void* stub_runscr_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_49(void*, void*, void*, void*, void*, void*) asm("_ZN8CShadows21RenderIndicatorShadowEyhP9RwTextureP7CVectorffffs"); // CShadows::RenderIndicatorShadow(unsigned long long, unsigned char, RwTexture*, CVector*, float, float, float, float, short)
WEAK void* stub_runscr_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_50(void*, void*, void*, void*, void*, void*) asm("_ZN9CMessages22ClearSmallMessagesOnlyEv"); // CMessages::ClearSmallMessagesOnly()
WEAK void* stub_runscr_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_51(void*, void*, void*, void*, void*, void*) asm("_ZN9CPedGroup8TeleportERK7CVector"); // CPedGroup::Teleport(CVector const&)
WEAK void* stub_runscr_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_runscr_53(void*, void*, void*, void*, void*, void*) asm("_ZNK21CPedGroupIntelligence20GetTaskScriptCommandEP4CPed"); // CPedGroupIntelligence::GetTaskScriptCommand(CPed*) const
WEAK void* stub_runscr_53(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CPedIntelligence batch.
WEAK void* stub_pedintel_0(void*, void*, void*, void*, void*, void*) asm("_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag"); // RwV3dTransformPoint(RwV3d*, RwV3d const*, RwMatrixTag const*)
WEAK void* stub_pedintel_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_2(void*, void*, void*, void*, void*, void*) asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag"); // FxSystem_c::SetMatrix(RwMatrixTag*)
WEAK void* stub_pedintel_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_3(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroupC1EP4CPed"); // CEventGroup::CEventGroup(CPed*)
WEAK void* stub_pedintel_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_4(void*, void*, void*, void*, void*, void*) asm("_ZN11CEventGroupD1Ev"); // CEventGroup::~CEventGroup()
WEAK void* stub_pedintel_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_5(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager11ManageTasksEv"); // CTaskManager::ManageTasks()
WEAK void* stub_pedintel_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_6(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager16FlushImmediatelyEv"); // CTaskManager::FlushImmediately()
WEAK void* stub_pedintel_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_7(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManager5FlushEv"); // CTaskManager::Flush()
WEAK void* stub_pedintel_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_8(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManagerC1EP4CPed"); // CTaskManager::CTaskManager(CPed*)
WEAK void* stub_pedintel_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_9(void*, void*, void*, void*, void*, void*) asm("_ZN12CTaskManagerD1Ev"); // CTaskManager::~CTaskManager()
WEAK void* stub_pedintel_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_12(void*, void*, void*, void*, void*, void*) asm("_ZN15CVehicleScanner22ScanForVehiclesInRangeERK4CPed"); // CVehicleScanner::ScanForVehiclesInRange(CPed const&)
WEAK void* stub_pedintel_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_13(void*, void*, void*, void*, void*, void*) asm("_ZN16CPedStuckChecker12TestPedStuckEP4CPedP11CEventGroup"); // CPedStuckChecker::TestPedStuck(CPed*, CEventGroup*)
WEAK void* stub_pedintel_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_14(void*, void*, void*, void*, void*, void*) asm("_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed"); // CTaskSimpleUseGun::ClearAnim(CPed*)
WEAK void* stub_pedintel_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_15(void*, void*, void*, void*, void*, void*) asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb"); // CTaskSimpleCarDrive::CTaskSimpleCarDrive(CVehicle*, CTaskUtilityLineUpPedWithCar*, bool)
WEAK void* stub_pedintel_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pedintel_data_16[0x1000] asm("_ZN20CPedAttractorManager18ms_fSearchDistanceE"); // CPedAttractorManager::ms_fSearchDistance
WEAK void* stub_pedintel_17(void*, void*, void*, void*, void*, void*) asm("_ZN21CPedGroupIntelligence19ComputeDefaultTasksEP4CPed"); // CPedGroupIntelligence::ComputeDefaultTasks(CPed*)
WEAK void* stub_pedintel_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_18(void*, void*, void*, void*, void*, void*) asm("_ZN22CCollisionEventScanner22ScanForCollisionEventsER4CPedP11CEventGroup"); // CCollisionEventScanner::ScanForCollisionEvents(CPed&, CEventGroup*)
WEAK void* stub_pedintel_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pedintel_data_19[0x1000] asm("_ZN23CPedAcquaintanceScanner26ms_iAcquaintanceScanPeriodE"); // CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod
WEAK void* stub_pedintel_22(void*, void*, void*, void*, void*, void*) asm("_ZN5CBike14FixHandsToBarsEP4CPed"); // CBike::FixHandsToBars(CPed*)
WEAK void* stub_pedintel_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_23(void*, void*, void*, void*, void*, void*) asm("_ZN5CTask10CreateTaskEv"); // CTask::CreateTask()
WEAK void* stub_pedintel_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pedintel_data_24[0x1000] asm("_ZN6CPools23ms_pPedIntelligencePoolE"); // CPools::ms_pPedIntelligencePool
WEAK void* stub_pedintel_25(void*, void*, void*, void*, void*, void*) asm("_ZNK11CEventGroup26HasScriptCommandOfTaskTypeEi"); // CEventGroup::HasScriptCommandOfTaskType(int) const
WEAK void* stub_pedintel_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_26(void*, void*, void*, void*, void*, void*) asm("_ZNK12CTaskManager14FindTaskByTypeEii"); // CTaskManager::FindTaskByType(int, int) const
WEAK void* stub_pedintel_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pedintel_27(void*, void*, void*, void*, void*, void*) asm("_ZNK12CTaskManager15GetSimplestTaskEi"); // CTaskManager::GetSimplestTask(int) const
WEAK void* stub_pedintel_27(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CRadar batch.
WEAK void* stub_radar_0(void*, void*, void*, void*, void*, void*) asm("_Z17FindPlayerHeadingi"); // FindPlayerHeading(int)
WEAK void* stub_radar_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_1(void*, void*, void*, void*, void*, void*) asm("_Z29FindPlayerCentreOfWorldForMapi"); // FindPlayerCentreOfWorldForMap(int)
WEAK void* stub_radar_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_2(void*, void*, void*, void*, void*, void*) asm("_ZN10C3dMarkers14PlaceMarkerSetEmtR7CVectorfhhhhtfs"); // C3dMarkers::PlaceMarkerSet(unsigned long, unsigned short, CVector&, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, short)
WEAK void* stub_radar_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_3(void*, void*, void*, void*, void*, void*) asm("_ZN10C3dMarkers15PlaceMarkerConeEmR7CVectorfhhhhtfsh"); // C3dMarkers::PlaceMarkerCone(unsigned long, CVector&, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, short, unsigned char)
WEAK void* stub_radar_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_radar_data_4[0x1000] asm("_ZN10C3dMarkers16COLMISSIONMARKERE"); // C3dMarkers::COLMISSIONMARKER
WEAK void* stub_radar_5(void*, void*, void*, void*, void*, void*) asm("_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector"); // CEntryExit::GetPositionRelativeToOutsideWorld(CVector&)
WEAK void* stub_radar_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_6(void*, void*, void*, void*, void*, void*) asm("_ZN10CPlayerPed8IsHiddenEv"); // CPlayerPed::IsHidden()
WEAK void* stub_radar_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_8(void*, void*, void*, void*, void*, void*) asm("_ZN11CPlayerInfo20IsPlayerInRemoteModeEv"); // CPlayerInfo::IsPlayerInRemoteMode()
WEAK void* stub_radar_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_radar_data_9[0x1000] asm("_ZN11CTheScripts14RadarZoomValueE"); // CTheScripts::RadarZoomValue
WEAK alignas(16) char stub_radar_data_10[0x1000] asm("_ZN11CTheScripts18bPlayerIsOffTheMapE"); // CTheScripts::bPlayerIsOffTheMap
WEAK alignas(16) char stub_radar_data_11[0x1000] asm("_ZN11CTheScripts22ScriptSearchLightArrayE"); // CTheScripts::ScriptSearchLightArray
WEAK alignas(16) char stub_radar_data_12[0x1000] asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE"); // CTheScripts::HideAllFrontEndMapBlips
WEAK alignas(16) char stub_radar_data_13[0x1000] asm("_ZN11CTheScripts24RadarShowBlipOnAllLevelsE"); // CTheScripts::RadarShowBlipOnAllLevels
WEAK alignas(16) char stub_radar_data_14[0x1000] asm("_ZN19CGenericGameStorage26m_currentSlotVersionNumberE"); // CGenericGameStorage::m_currentSlotVersionNumber
WEAK alignas(16) char stub_radar_data_15[0x1000] asm("_ZN6CTimer31m_snTimeInMillisecondsPauseModeE"); // CTimer::m_snTimeInMillisecondsPauseMode
WEAK void* stub_radar_16(void*, void*, void*, void*, void*, void*) asm("_ZN8CPickups20GetActualPickupIndexEi"); // CPickups::GetActualPickupIndex(int)
WEAK void* stub_radar_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_radar_data_17[0x1000] asm("_ZN9CGangWars15bGangWarsActiveE"); // CGangWars::bGangWarsActive
WEAK void* stub_radar_18(void*, void*, void*, void*, void*, void*) asm("_ZN9CGangWars26CanPlayerStartAGangWarHereEPv"); // CGangWars::CanPlayerStartAGangWarHere(void*)
WEAK void* stub_radar_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_19(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d10SetTextureEPc"); // CSprite2d::SetTexture(char*)
WEAK void* stub_radar_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_radar_data_20[0x1000] asm("_ZN9CSprite2d11NearScreenZE"); // CSprite2d::NearScreenZ
WEAK void* stub_radar_21(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d11SetVerticesERK5CRectRK5CRGBAS5_S5_S5_"); // CSprite2d::SetVertices(CRect const&, CRGBA const&, CRGBA const&, CRGBA const&, CRGBA const&)
WEAK void* stub_radar_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_22(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d11SetVerticesEiPfS0_RK5CRGBA"); // CSprite2d::SetVertices(int, float*, float*, CRGBA const&)
WEAK void* stub_radar_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_23(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d13Draw2DPolygonEffffffffRK5CRGBA"); // CSprite2d::Draw2DPolygon(float, float, float, float, float, float, float, float, CRGBA const&)
WEAK void* stub_radar_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_24(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d15SetMaskVerticesEiPff"); // CSprite2d::SetMaskVertices(int, float*, float)
WEAK void* stub_radar_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_radar_25(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d20DrawCircleAtNearClipERK9CVector2DfRK5CRGBAi"); // CSprite2d::DrawCircleAtNearClip(CVector2D const&, float, CRGBA const&, int)
WEAK void* stub_radar_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_radar_data_26[0x1000] asm("_ZN9CTheZones13ZoneInfoArrayE"); // CTheZones::ZoneInfoArray
WEAK alignas(16) char stub_radar_data_27[0x1000] asm("_ZN9CTheZones13ZonesRevealedE"); // CTheZones::ZonesRevealed
WEAK alignas(16) char stub_radar_data_28[0x1000] asm("_ZN9CTheZones19NavigationZoneArrayE"); // CTheZones::NavigationZoneArray
WEAK alignas(16) char stub_radar_data_29[0x1000] asm("_ZN9CTheZones28TotalNumberOfNavigationZonesE"); // CTheZones::TotalNumberOfNavigationZones
WEAK void* stub_radar_30(void*, void*, void*, void*, void*, void*) asm("_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff"); // CTheZones::GetCurrentZoneLockedOrUnlocked(float, float)
WEAK void* stub_radar_30(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CAEPedSpeechAudioEntity batch.
WEAK void* stub_aeps_0(void*, void*, void*, void*, void*, void*) asm("_ZN10CGameLogic22FindCityClosestToPointE7CVector"); // CGameLogic::FindCityClosestToPoint(CVector)
WEAK void* stub_aeps_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeps_data_1[0x1000] asm("_ZN10CStreaming21ms_numModelsRequestedE"); // CStreaming::ms_numModelsRequested
WEAK alignas(16) char stub_aeps_data_2[0x1000] asm("_ZN11CTheScripts21LastMissionPassedTimeE"); // CTheScripts::LastMissionPassedTime
WEAK void* stub_aeps_3(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioUtility39GetBankAndSoundFromScriptSlotAudioEventEPiS0_S0_i"); // CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(int*, int*, int*, int)
WEAK void* stub_aeps_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeps_4(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEAudioHardware13IsSoundLoadedEtts"); // CAEAudioHardware::IsSoundLoaded(unsigned short, unsigned short, short)
WEAK void* stub_aeps_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeps_5(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexFacial7StopAllEv"); // CTaskComplexFacial::StopAll()
WEAK void* stub_aeps_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aeps_6(void*, void*, void*, void*, void*, void*) asm("_ZN19CPedGroupMembership9GetMemberEi"); // CPedGroupMembership::GetMember(int)
WEAK void* stub_aeps_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_aeps_data_7[0x1000] asm("_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE"); // CAEVehicleAudioEntity::s_pPlayerAttachedForRadio

// Weak externals added with CAEAudioHardware batch.
WEAK void* stub_aehw_0(void*, void*, void*, void*, void*, void*) asm("_Z10OALServicev"); // OALService()
WEAK void* stub_aehw_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_1(void*, void*, void*, void*, void*, void*) asm("_Z14OS_MutexCreatePKc"); // OS_MutexCreate(char const*)
WEAK void* stub_aehw_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_2(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioChannel11SetPositionEP7CVector"); // CAEAudioChannel::SetPosition(CVector*)
WEAK void* stub_aehw_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_3(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEAudioChannel9SetVolumeEf"); // CAEAudioChannel::SetVolume(float)
WEAK void* stub_aehw_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_4(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread10InitialiseEP19CAEStreamingChannel"); // CAEStreamThread::Initialise(CAEStreamingChannel*)
WEAK void* stub_aehw_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_5(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread11WaitForExitEv"); // CAEStreamThread::WaitForExit()
WEAK void* stub_aehw_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_6(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread16GetActiveTrackIDEv"); // CAEStreamThread::GetActiveTrackID()
WEAK void* stub_aehw_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_7(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread16GetTrackLengthMsEv"); // CAEStreamThread::GetTrackLengthMs()
WEAK void* stub_aehw_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_8(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread16GetTrackPlayTimeEv"); // CAEStreamThread::GetTrackPlayTime()
WEAK void* stub_aehw_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_9(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread17GetPlayingTrackIDEv"); // CAEStreamThread::GetPlayingTrackID()
WEAK void* stub_aehw_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_10(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread4StopEv"); // CAEStreamThread::Stop()
WEAK void* stub_aehw_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_11(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread5CheckEv"); // CAEStreamThread::Check()
WEAK void* stub_aehw_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_12(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread5StartEv"); // CAEStreamThread::Start()
WEAK void* stub_aehw_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_13(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread9PlayTrackEjijcbb"); // CAEStreamThread::PlayTrack(unsigned int, int, unsigned int, char, bool, bool)
WEAK void* stub_aehw_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_14(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThread9StopTrackEv"); // CAEStreamThread::StopTrack()
WEAK void* stub_aehw_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_15(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThreadC1Ev"); // CAEStreamThread::CAEStreamThread()
WEAK void* stub_aehw_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_16(void*, void*, void*, void*, void*, void*) asm("_ZN15CAEStreamThreadD1Ev"); // CAEStreamThread::~CAEStreamThread()
WEAK void* stub_aehw_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_17(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader10InitialiseEv"); // CAEMP3BankLoader::Initialise()
WEAK void* stub_aehw_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_18(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader13GetLoopOffsetEts"); // CAEMP3BankLoader::GetLoopOffset(unsigned short, short)
WEAK void* stub_aehw_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_19(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader13IsSoundLoadedEtts"); // CAEMP3BankLoader::IsSoundLoaded(unsigned short, unsigned short, short)
WEAK void* stub_aehw_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_20(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader13LoadSoundBankEts"); // CAEMP3BankLoader::LoadSoundBank(unsigned short, short)
WEAK void* stub_aehw_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_21(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader14GetSoundBufferEtsPt"); // CAEMP3BankLoader::GetSoundBuffer(unsigned short, short, unsigned short*)
WEAK void* stub_aehw_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_22(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader16GetSoundHeadroomEts"); // CAEMP3BankLoader::GetSoundHeadroom(unsigned short, short)
WEAK void* stub_aehw_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_23(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader17IsSoundBankLoadedEts"); // CAEMP3BankLoader::IsSoundBankLoaded(unsigned short, short)
WEAK void* stub_aehw_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_24(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader21GetSoundLoadingStatusEtts"); // CAEMP3BankLoader::GetSoundLoadingStatus(unsigned short, unsigned short, short)
WEAK void* stub_aehw_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_25(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader21UpdateVirtualChannelsEP23tVirtualChannelSettingsPsS2_"); // CAEMP3BankLoader::UpdateVirtualChannels(tVirtualChannelSettings*, short*, short*)
WEAK void* stub_aehw_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_26(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader25GetSoundBankLoadingStatusEts"); // CAEMP3BankLoader::GetSoundBankLoadingStatus(unsigned short, short)
WEAK void* stub_aehw_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_27(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader7ServiceEv"); // CAEMP3BankLoader::Service()
WEAK void* stub_aehw_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_28(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoader9LoadSoundEtts"); // CAEMP3BankLoader::LoadSound(unsigned short, unsigned short, short)
WEAK void* stub_aehw_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_29(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEMP3BankLoaderC1Ev"); // CAEMP3BankLoader::CAEMP3BankLoader()
WEAK void* stub_aehw_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_30(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst"); // CAEStaticChannel::SetAudioBuffer(OALBuffer*, unsigned short, short, short, unsigned short)
WEAK void* stub_aehw_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_31(void*, void*, void*, void*, void*, void*) asm("_ZN16CAEStaticChannelC1Etjt"); // CAEStaticChannel::CAEStaticChannel(unsigned short, unsigned int, unsigned short)
WEAK void* stub_aehw_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_35(void*, void*, void*, void*, void*, void*) asm("_ZN19CAESmoothFadeThread10InitialiseEv"); // CAESmoothFadeThread::Initialise()
WEAK void* stub_aehw_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_36(void*, void*, void*, void*, void*, void*) asm("_ZN19CAESmoothFadeThread11WaitForExitEv"); // CAESmoothFadeThread::WaitForExit()
WEAK void* stub_aehw_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_37(void*, void*, void*, void*, void*, void*) asm("_ZN19CAESmoothFadeThread4StopEv"); // CAESmoothFadeThread::Stop()
WEAK void* stub_aehw_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_38(void*, void*, void*, void*, void*, void*) asm("_ZN19CAESmoothFadeThread5StartEv"); // CAESmoothFadeThread::Start()
WEAK void* stub_aehw_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_39(void*, void*, void*, void*, void*, void*) asm("_ZN19CAEStreamingChannel10InitialiseEv"); // CAEStreamingChannel::Initialise()
WEAK void* stub_aehw_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_40(void*, void*, void*, void*, void*, void*) asm("_ZN19CAEStreamingChannel9SetBassEQEaf"); // CAEStreamingChannel::SetBassEQ(signed char, float)
WEAK void* stub_aehw_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_aehw_41(void*, void*, void*, void*, void*, void*) asm("_ZN19CAEStreamingChannelC1Et"); // CAEStreamingChannel::CAEStreamingChannel(unsigned short)
WEAK void* stub_aehw_41(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CMenuManager batch.
WEAK void* stub_menumgr_0(void*, void*, void*, void*, void*, void*) asm("_Z13GxtCharStrcatPtS_"); // GxtCharStrcat(unsigned short*, unsigned short*)
WEAK void* stub_menumgr_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_1(void*, void*, void*, void*, void*, void*) asm("_Z13GxtCharStrcpyPtPKt"); // GxtCharStrcpy(unsigned short*, unsigned short const*)
WEAK void* stub_menumgr_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_2(void*, void*, void*, void*, void*, void*) asm("_Z13GxtCharStrlenPKt"); // GxtCharStrlen(unsigned short const*)
WEAK void* stub_menumgr_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_3(void*, void*, void*, void*, void*, void*) asm("_Z13IsPlayingGamev"); // IsPlayingGame()
WEAK void* stub_menumgr_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_4(void*, void*, void*, void*, void*, void*) asm("_Z14DefinedState2dv"); // DefinedState2d()
WEAK void* stub_menumgr_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_5(void*, void*, void*, void*, void*, void*) asm("_Z14GxtCharToAsciiPth"); // GxtCharToAscii(unsigned short*, unsigned char)
WEAK void* stub_menumgr_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_6(void*, void*, void*, void*, void*, void*) asm("_Z14RsEventHandler7RsEventPv"); // RsEventHandler(RsEvent, void*)
WEAK void* stub_menumgr_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_7(void*, void*, void*, void*, void*, void*) asm("_Z17Menu_LoadSettingsv"); // Menu_LoadSettings()
WEAK void* stub_menumgr_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_8(void*, void*, void*, void*, void*, void*) asm("_Z17OS_ScreenGetWidthv"); // OS_ScreenGetWidth()
WEAK void* stub_menumgr_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_9(void*, void*, void*, void*, void*, void*) asm("_Z17OS_ServiceRateAppPKc"); // OS_ServiceRateApp(char const*)
WEAK void* stub_menumgr_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_10(void*, void*, void*, void*, void*, void*) asm("_Z18IsSCCloudAvailablev"); // IsSCCloudAvailable()
WEAK void* stub_menumgr_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_11(void*, void*, void*, void*, void*, void*) asm("_Z18OS_ScreenGetHeightv"); // OS_ScreenGetHeight()
WEAK void* stub_menumgr_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_12(void*, void*, void*, void*, void*, void*) asm("_Z18OS_ServiceOpenLinkPKc"); // OS_ServiceOpenLink(char const*)
WEAK void* stub_menumgr_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_13(void*, void*, void*, void*, void*, void*) asm("_Z19DoRWStuffEndOfFrameb"); // DoRWStuffEndOfFrame(bool)
WEAK void* stub_menumgr_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_14(void*, void*, void*, void*, void*, void*) asm("_Z19RsCameraBeginUpdateP8RwCamera"); // RsCameraBeginUpdate(RwCamera*)
WEAK void* stub_menumgr_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_15(void*, void*, void*, void*, void*, void*) asm("_Z21DoRWStuffStartOfFramesssssss"); // DoRWStuffStartOfFrame(short, short, short, short, short, short, short)
WEAK void* stub_menumgr_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_16(void*, void*, void*, void*, void*, void*) asm("_Z21emu_IsAltRenderTargetv"); // emu_IsAltRenderTarget()
WEAK void* stub_menumgr_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_17(void*, void*, void*, void*, void*, void*) asm("_Z22RwTextureSetMipmappingi"); // RwTextureSetMipmapping(int)
WEAK void* stub_menumgr_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_18(void*, void*, void*, void*, void*, void*) asm("_Z22SCCloudSaveStateUpdatev"); // SCCloudSaveStateUpdate()
WEAK void* stub_menumgr_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_19(void*, void*, void*, void*, void*, void*) asm("_Z22emu_SetAltRenderTargetii"); // emu_SetAltRenderTarget(int, int)
WEAK void* stub_menumgr_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_20(void*, void*, void*, void*, void*, void*) asm("_Z23GetSavedGameDateAndTimei"); // GetSavedGameDateAndTime(int)
WEAK void* stub_menumgr_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_21(void*, void*, void*, void*, void*, void*) asm("_Z23NewSCCloudSaveAvailablei"); // NewSCCloudSaveAvailable(int)
WEAK void* stub_menumgr_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_22(void*, void*, void*, void*, void*, void*) asm("_Z24emu_FlushAltRenderTargetv"); // emu_FlushAltRenderTarget()
WEAK void* stub_menumgr_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_23(void*, void*, void*, void*, void*, void*) asm("_ZN10CMemoryMgr6CallocEmm"); // CMemoryMgr::Calloc(unsigned long, unsigned long)
WEAK void* stub_menumgr_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_25(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation13SetFrenchGameEv"); // CLocalisation::SetFrenchGame()
WEAK void* stub_menumgr_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_26(void*, void*, void*, void*, void*, void*) asm("_ZN13CLocalisation13SetNormalGameEv"); // CLocalisation::SetNormalGame()
WEAK void* stub_menumgr_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_27(void*, void*, void*, void*, void*, void*) asm("_ZN14CAdjustableHUD6ToggleEv"); // CAdjustableHUD::Toggle()
WEAK void* stub_menumgr_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_28(void*, void*, void*, void*, void*, void*) asm("_ZN19CGenericGameStorage18CheckSlotDataValidEib"); // CGenericGameStorage::CheckSlotDataValid(int, bool)
WEAK void* stub_menumgr_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_29(void*, void*, void*, void*, void*, void*) asm("_ZN19CGenericGameStorage18GetNameOfSavedGameEi"); // CGenericGameStorage::GetNameOfSavedGame(int)
WEAK void* stub_menumgr_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_menumgr_data_30[0x1000] asm("_ZN19CGenericGameStorage8ms_SlotsE"); // CGenericGameStorage::ms_Slots
WEAK void* stub_menumgr_31(void*, void*, void*, void*, void*, void*) asm("_ZN4Fx_c12SetFxQualityE11FxQuality_e"); // Fx_c::SetFxQuality(FxQuality_e)
WEAK void* stub_menumgr_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_32(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont11GetTextRectEP5CRectffPt"); // CFont::GetTextRect(CRect*, float, float, unsigned short*)
WEAK void* stub_menumgr_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_33(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont12AddEFIGSFontEv"); // CFont::AddEFIGSFont()
WEAK void* stub_menumgr_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_34(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont12InitPerFrameEv"); // CFont::InitPerFrame()
WEAK void* stub_menumgr_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_35(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont12SetAlphaFadeEf"); // CFont::SetAlphaFade(float)
WEAK void* stub_menumgr_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_36(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont14GetNumberLinesEffPt"); // CFont::GetNumberLines(float, float, unsigned short*)
WEAK void* stub_menumgr_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_37(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont14GetStringWidthEPthh"); // CFont::GetStringWidth(unsigned short*, unsigned char, unsigned char)
WEAK void* stub_menumgr_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_38(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont16RenderFontBufferEv"); // CFont::RenderFontBuffer()
WEAK void* stub_menumgr_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_39(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont17AddRussianTextureEv"); // CFont::AddRussianTexture()
WEAK void* stub_menumgr_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_40(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont18AddJapaneseTextureEv"); // CFont::AddJapaneseTexture()
WEAK void* stub_menumgr_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_41(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont19SetRightJustifyWrapEf"); // CFont::SetRightJustifyWrap(float)
WEAK void* stub_menumgr_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_42(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont21PrintStringFromBottomEffPt"); // CFont::PrintStringFromBottom(float, float, unsigned short*)
WEAK void* stub_menumgr_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_43(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont21SetDropShadowPositionEa"); // CFont::SetDropShadowPosition(signed char)
WEAK void* stub_menumgr_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_44(void*, void*, void*, void*, void*, void*) asm("_ZN5CFont8SetWrapxEf"); // CFont::SetWrapx(float)
WEAK void* stub_menumgr_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_45(void*, void*, void*, void*, void*, void*) asm("_ZN5CGame12TidyUpMemoryEbb"); // CGame::TidyUpMemory(bool, bool)
WEAK void* stub_menumgr_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_46(void*, void*, void*, void*, void*, void*) asm("_ZN5CRGBAD1Ev"); // CRGBA::~CRGBA()
WEAK void* stub_menumgr_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_47(void*, void*, void*, void*, void*, void*) asm("_ZN5CText15LoadMissionTextEPc"); // CText::LoadMissionText(char*)
WEAK void* stub_menumgr_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_48(void*, void*, void*, void*, void*, void*) asm("_ZN5CText4LoadEh"); // CText::Load(unsigned char)
WEAK void* stub_menumgr_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_menumgr_data_49[0x1000] asm("_ZN6CStats21LastMissionPassedNameE"); // CStats::LastMissionPassedName
WEAK alignas(16) char stub_menumgr_data_50[0x1000] asm("_ZN6CStats21m_ThisStatIsABarChartE"); // CStats::m_ThisStatIsABarChart
WEAK alignas(16) char stub_menumgr_data_51[0x1000] asm("_ZN7CCamera20m_fMouseAccelHorzntlE"); // CCamera::m_fMouseAccelHorzntl
WEAK alignas(16) char stub_menumgr_data_52[0x1000] asm("_ZN8CVehicle20m_bEnableMouseFlyingE"); // CVehicle::m_bEnableMouseFlying
WEAK alignas(16) char stub_menumgr_data_53[0x1000] asm("_ZN8CVehicle22m_bEnableMouseSteeringE"); // CVehicle::m_bEnableMouseSteering
WEAK alignas(16) char stub_menumgr_data_57[0x1000] asm("_ZN9CMessages14PreviousBriefsE"); // CMessages::PreviousBriefs
WEAK void* stub_menumgr_58(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d10SetTextureEPcS0_"); // CSprite2d::SetTexture(char*, char*)
WEAK void* stub_menumgr_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_59(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d12InitPerFrameEv"); // CSprite2d::InitPerFrame()
WEAK void* stub_menumgr_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_60(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d13SetAddressingE20RwTextureAddressMode"); // CSprite2d::SetAddressing(RwTextureAddressMode)
WEAK void* stub_menumgr_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_61(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d16SetRecipNearClipEv"); // CSprite2d::SetRecipNearClip()
WEAK void* stub_menumgr_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_62(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2d4DrawEffffRK5CRGBA"); // CSprite2d::Draw(float, float, float, float, CRGBA const&)
WEAK void* stub_menumgr_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_63(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2dC1Ev"); // CSprite2d::CSprite2d()
WEAK void* stub_menumgr_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_menumgr_64(void*, void*, void*, void*, void*, void*) asm("_ZN9CSprite2dD1Ev"); // CSprite2d::~CSprite2d()
WEAK void* stub_menumgr_64(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CPopulation batch.
WEAK void* stub_pop_0(void*, void*, void*, void*, void*, void*) asm("_ZN10CCullZones9FewerPedsEv"); // CCullZones::FewerPeds()
WEAK void* stub_pop_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_1[0x1000] asm("_ZN10CStreaming13ms_pedsLoadedE"); // CStreaming::ms_pedsLoaded
WEAK void* stub_pop_2(void*, void*, void*, void*, void*, void*) asm("_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy"); // CWaterLevel::CreateBeachToy(CVector const&, eBeachToy)
WEAK void* stub_pop_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_3[0x1000] asm("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE"); // CAnimManager::ms_numAnimAssocDefinitions
WEAK void* stub_pop_6(void*, void*, void*, void*, void*, void*) asm("_ZN13CEventSexyPedC1EP4CPed"); // CEventSexyPed::CEventSexyPed(CPed*)
WEAK void* stub_pop_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_7(void*, void*, void*, void*, void*, void*) asm("_ZN13CEventSexyPedD1Ev"); // CEventSexyPed::~CEventSexyPed()
WEAK void* stub_pop_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_9(void*, void*, void*, void*, void*, void*) asm("_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh"); // CEventAttractor::CEventAttractor(C2dEffect*, CEntity*, unsigned char)
WEAK void* stub_pop_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_10(void*, void*, void*, void*, void*, void*) asm("_ZN15CEventAttractorD1Ev"); // CEventAttractor::~CEventAttractor()
WEAK void* stub_pop_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_11[0x1000] asm("_ZN15CPedGroupPlacer14ms_maxGangSizeE"); // CPedGroupPlacer::ms_maxGangSize
WEAK alignas(16) char stub_pop_data_12[0x1000] asm("_ZN15CPedGroupPlacer14ms_minGangSizeE"); // CPedGroupPlacer::ms_minGangSize
WEAK alignas(16) char stub_pop_data_13[0x1000] asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE"); // CTaskComplexWander::ms_fTargetRadius
WEAK void* stub_pop_14(void*, void*, void*, void*, void*, void*) asm("_ZN18CTaskComplexWanderC2Eihbf"); // CTaskComplexWander::CTaskComplexWander(int, unsigned char, bool, float)
WEAK void* stub_pop_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_15(void*, void*, void*, void*, void*, void*) asm("_ZN20CPedAttractorManager25HasQueueTailArrivedAtSlotEPK9C2dEffectPK7CEntity"); // CPedAttractorManager::HasQueueTailArrivedAtSlot(C2dEffect const*, CEntity const*)
WEAK void* stub_pop_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_16(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexSunbathe11CanSunbatheEv"); // CTaskComplexSunbathe::CanSunbathe()
WEAK void* stub_pop_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_17(void*, void*, void*, void*, void*, void*) asm("_ZN20CTaskComplexSunbatheC1EP7CObjectb"); // CTaskComplexSunbathe::CTaskComplexSunbathe(CObject*, bool)
WEAK void* stub_pop_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_18(void*, void*, void*, void*, void*, void*) asm("_ZN22CPedAttractorPedPlacer16PlacePedAtEffectERK9C2dEffectP7CEntityP4CPedf"); // CPedAttractorPedPlacer::PlacePedAtEffect(C2dEffect const&, CEntity*, CPed*, float)
WEAK void* stub_pop_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_19(void*, void*, void*, void*, void*, void*) asm("_ZN22CTaskComplexBeInCoupleC1EP4CPedhhhf"); // CTaskComplexBeInCouple::CTaskComplexBeInCouple(CPed*, unsigned char, unsigned char, unsigned char, float)
WEAK void* stub_pop_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_20[0x1000] asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE"); // CTaskComplexFollowLeaderInFormation::ms_offsets
WEAK void* stub_pop_21(void*, void*, void*, void*, void*, void*) asm("_ZN4CPeddlEPvm"); // CPed::operator delete(void*, unsigned long)
WEAK void* stub_pop_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_22(void*, void*, void*, void*, void*, void*) asm("_ZN5CTaskdlEPvm"); // CTask::operator delete(void*, unsigned long)
WEAK void* stub_pop_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_24[0x1000] asm("_ZN6CGangs4GangE"); // CGangs::Gang
WEAK void* stub_pop_25(void*, void*, void*, void*, void*, void*) asm("_ZN7CCopPedC1E8eCopType"); // CCopPed::CCopPed(eCopType)
WEAK void* stub_pop_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_26(void*, void*, void*, void*, void*, void*) asm("_ZN7CObjectdlEPvm"); // CObject::operator delete(void*, unsigned long)
WEAK void* stub_pop_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_27[0x1000] asm("_ZN8CCarCtrl13NumParkedCarsE"); // CCarCtrl::NumParkedCars
WEAK alignas(16) char stub_pop_data_28[0x1000] asm("_ZN8CCarCtrl13NumRandomCarsE"); // CCarCtrl::NumRandomCars
WEAK alignas(16) char stub_pop_data_29[0x1000] asm("_ZN8CCarCtrl14NumMissionCarsE"); // CCarCtrl::NumMissionCars
WEAK alignas(16) char stub_pop_data_30[0x1000] asm("_ZN8CCarCtrl20MaxNumberOfCarsInUseE"); // CCarCtrl::MaxNumberOfCarsInUse
WEAK void* stub_pop_31(void*, void*, void*, void*, void*, void*) asm("_ZN8CVehicledlEPvm"); // CVehicle::operator delete(void*, unsigned long)
WEAK void* stub_pop_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_pop_32(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle14FindNewPedTypeEP8ePedTypePibb"); // CPopCycle::FindNewPedType(ePedType*, int*, bool, bool)
WEAK void* stub_pop_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK alignas(16) char stub_pop_data_33[0x1000] asm("_ZN9CPopCycle14m_NumCops_PedsE"); // CPopCycle::m_NumCops_Peds
WEAK alignas(16) char stub_pop_data_34[0x1000] asm("_ZN9CPopCycle15m_NumGangs_PedsE"); // CPopCycle::m_NumGangs_Peds
WEAK alignas(16) char stub_pop_data_35[0x1000] asm("_ZN9CPopCycle15m_NumOther_PedsE"); // CPopCycle::m_NumOther_Peds
WEAK void* stub_pop_36(void*, void*, void*, void*, void*, void*) asm("_ZN9CPopCycle28PedIsAcceptableInCurrentZoneEi"); // CPopCycle::PedIsAcceptableInCurrentZone(int)
WEAK void* stub_pop_36(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals added with CWidget batch.
WEAK void* stub_widget_0(void*, void*, void*, void*, void*, void*) asm("_Z13CorrectAspectRfS_S_S_"); // CorrectAspect(float&, float&, float&, float&)
WEAK void* stub_widget_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_3(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface11IsTouchDownEi"); // CTouchInterface::IsTouchDown(int)
WEAK void* stub_widget_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_4(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface13LoadTextureDBEv"); // CTouchInterface::LoadTextureDB()
WEAK void* stub_widget_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_5(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime"); // CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*)
WEAK void* stub_widget_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_6(void*, void*, void*, void*, void*, void*) asm("_ZN15CTouchInterface16GetTouchPositionEi"); // CTouchInterface::GetTouchPosition(int)
WEAK void* stub_widget_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_7(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID12DrawHelpIconEPKc10HIDMappingfffib"); // CHID::DrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
WEAK void* stub_widget_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_8(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID14IsDoubleTappedE10HIDMapping"); // CHID::IsDoubleTapped(HIDMapping)
WEAK void* stub_widget_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_widget_9(void*, void*, void*, void*, void*, void*) asm("_ZN4CHID8ReplacesE10HIDMapping"); // CHID::Replaces(HIDMapping)
WEAK void* stub_widget_9(void*, void*, void*, void*, void*, void*) { return nullptr; }

// Weak externals for CTouchInterface batch (subclass ctors etc., not yet reversed).
extern "C" __attribute__((weak)) void* stub_ti_0(void*,void*,void*,void*,void*,void*) asm("_Z13OS_SystemFormv");
extern "C" __attribute__((weak)) void* stub_ti_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_1(void*,void*,void*,void*,void*,void*) asm("_Z19OS_PointerGetNumberv");
extern "C" __attribute__((weak)) void* stub_ti_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_16(void*,void*,void*,void*,void*,void*) asm("_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition");
extern "C" __attribute__((weak)) void* stub_ti_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_25(void*,void*,void*,void*,void*,void*) asm("_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition");
extern "C" __attribute__((weak)) void* stub_ti_25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_47(void*,void*,void*,void*,void*,void*) asm("_ZN22TextureDatabaseRuntime10UnregisterEPS_");
extern "C" __attribute__((weak)) void* stub_ti_47(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_67(void*,void*,void*,void*,void*,void*) asm("_ZN5CFont11RenderStateE");
extern "C" __attribute__((weak)) void* stub_ti_67(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_68(void*,void*,void*,void*,void*,void*) asm("_ZN7CWeapon13ms_bTakePhotoE");
extern "C" __attribute__((weak)) void* stub_ti_68(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_69(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget14SWIPE_DISTANCEE");
extern "C" __attribute__((weak)) void* stub_ti_69(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_70(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget16m_vecTouchAnchorE");
extern "C" __attribute__((weak)) void* stub_ti_70(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ti_71(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget21m_pInitialTouchWidgetE");
extern "C" __attribute__((weak)) void* stub_ti_71(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for CBike batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_bike_0(void*,void*,void*,void*,void*,void*) asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
extern "C" __attribute__((weak)) void* stub_bike_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv");
extern "C" __attribute__((weak)) void* stub_bike_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_4(void*,void*,void*,void*,void*,void*) asm("_ZN13cTransmission29CalculateDriveAccelerationERKfRhRfS2_PfS3_hhb");
extern "C" __attribute__((weak)) void* stub_bike_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_5(void*,void*,void*,void*,void*,void*) asm("_ZN17CVehicleRecording9bUseCarAIE");
extern "C" __attribute__((weak)) void* stub_bike_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_6(void*,void*,void*,void*,void*,void*) asm("_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb");
extern "C" __attribute__((weak)) void* stub_bike_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_7(void*,void*,void*,void*,void*,void*) asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle11eVehShdType");
extern "C" __attribute__((weak)) void* stub_bike_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_8(void*,void*,void*,void*,void*,void*) asm("_ZNK5CTask11GetTaskTypeEv");
extern "C" __attribute__((weak)) void* stub_bike_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_11(void*,void*,void*,void*,void*,void*) asm("fBikeBurstFallSpeed");
extern "C" __attribute__((weak)) void* stub_bike_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_12(void*,void*,void*,void*,void*,void*) asm("fBikeBurstFallSpeedPlayer");
extern "C" __attribute__((weak)) void* stub_bike_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_13(void*,void*,void*,void*,void*,void*) asm("fBikeBurstForceMult");
extern "C" __attribute__((weak)) void* stub_bike_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_15(void*,void*,void*,void*,void*,void*) asm("vecBmxHandleBarPos");
extern "C" __attribute__((weak)) void* stub_bike_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_16(void*,void*,void*,void*,void*,void*) asm("vecChopperHandleBarPos");
extern "C" __attribute__((weak)) void* stub_bike_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_17(void*,void*,void*,void*,void*,void*) asm("vecMtbHandleBarPos");
extern "C" __attribute__((weak)) void* stub_bike_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_18(void*,void*,void*,void*,void*,void*) asm("vecTestResistance");
extern "C" __attribute__((weak)) void* stub_bike_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_bike_19(void*,void*,void*,void*,void*,void*) asm("vecTweakHandleBarPos2");
extern "C" __attribute__((weak)) void* stub_bike_19(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for CTrain batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_train_0(void*,void*,void*,void*,void*,void*) asm("MI_OBJECTFORMAGNOCRANE1");
extern "C" __attribute__((weak)) void* stub_train_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_1(void*,void*,void*,void*,void*,void*) asm("MI_OBJECTFORMAGNOCRANE2");
extern "C" __attribute__((weak)) void* stub_train_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_2(void*,void*,void*,void*,void*,void*) asm("MI_OBJECTFORMAGNOCRANE3");
extern "C" __attribute__((weak)) void* stub_train_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_3(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector");
extern "C" __attribute__((weak)) void* stub_train_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_4(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_");
extern "C" __attribute__((weak)) void* stub_train_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_5(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic8PassTimeEj");
extern "C" __attribute__((weak)) void* stub_train_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_6(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi");
extern "C" __attribute__((weak)) void* stub_train_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_train_7(void*,void*,void*,void*,void*,void*) asm("gbModelViewer");
extern "C" __attribute__((weak)) void* stub_train_7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for CWaterLevel batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wl_0(void*,void*,void*,void*,void*,void*) asm("AlphaMain");
extern "C" __attribute__((weak)) void* stub_wl_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_1(void*,void*,void*,void*,void*,void*) asm("CameraRangeMaxX");
extern "C" __attribute__((weak)) void* stub_wl_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_2(void*,void*,void*,void*,void*,void*) asm("CameraRangeMaxY");
extern "C" __attribute__((weak)) void* stub_wl_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_3(void*,void*,void*,void*,void*,void*) asm("CameraRangeMinX");
extern "C" __attribute__((weak)) void* stub_wl_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_4(void*,void*,void*,void*,void*,void*) asm("CameraRangeMinY");
extern "C" __attribute__((weak)) void* stub_wl_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_5(void*,void*,void*,void*,void*,void*) asm("CurrentTextureShiftSecondU");
extern "C" __attribute__((weak)) void* stub_wl_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_6(void*,void*,void*,void*,void*,void*) asm("CurrentTextureShiftSecondV");
extern "C" __attribute__((weak)) void* stub_wl_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_7(void*,void*,void*,void*,void*,void*) asm("CurrentTextureShiftU");
extern "C" __attribute__((weak)) void* stub_wl_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_8(void*,void*,void*,void*,void*,void*) asm("CurrentTextureShiftV");
extern "C" __attribute__((weak)) void* stub_wl_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_9(void*,void*,void*,void*,void*,void*) asm("DETAILEDWATERDIST");
extern "C" __attribute__((weak)) void* stub_wl_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_10(void*,void*,void*,void*,void*,void*) asm("MI_BEACHTOWEL01");
extern "C" __attribute__((weak)) void* stub_wl_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_11(void*,void*,void*,void*,void*,void*) asm("MI_BEACHTOWEL02");
extern "C" __attribute__((weak)) void* stub_wl_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_12(void*,void*,void*,void*,void*,void*) asm("MI_BEACHTOWEL03");
extern "C" __attribute__((weak)) void* stub_wl_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_13(void*,void*,void*,void*,void*,void*) asm("MI_BEACHTOWEL04");
extern "C" __attribute__((weak)) void* stub_wl_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_14(void*,void*,void*,void*,void*,void*) asm("MI_LOTION");
extern "C" __attribute__((weak)) void* stub_wl_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_15(void*,void*,void*,void*,void*,void*) asm("MI_LOUNGE_TOWEL_UP");
extern "C" __attribute__((weak)) void* stub_wl_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_16(void*,void*,void*,void*,void*,void*) asm("MI_LOUNGE_WOOD_DN");
extern "C" __attribute__((weak)) void* stub_wl_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_17(void*,void*,void*,void*,void*,void*) asm("MI_LOUNGE_WOOD_UP");
extern "C" __attribute__((weak)) void* stub_wl_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_18(void*,void*,void*,void*,void*,void*) asm("RwIm3DEnd");
extern "C" __attribute__((weak)) void* stub_wl_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_19(void*,void*,void*,void*,void*,void*) asm("RwIm3DRenderIndexedPrimitive");
extern "C" __attribute__((weak)) void* stub_wl_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_20(void*,void*,void*,void*,void*,void*) asm("RwIm3DRenderPrimitive");
extern "C" __attribute__((weak)) void* stub_wl_20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_21(void*,void*,void*,void*,void*,void*) asm("RwIm3DTransform");
extern "C" __attribute__((weak)) void* stub_wl_21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_22(void*,void*,void*,void*,void*,void*) asm("RwRenderStateSet");
extern "C" __attribute__((weak)) void* stub_wl_22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_23(void*,void*,void*,void*,void*,void*) asm("RwTextureDestroy");
extern "C" __attribute__((weak)) void* stub_wl_23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_24(void*,void*,void*,void*,void*,void*) asm("RwTextureRead");
extern "C" __attribute__((weak)) void* stub_wl_24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_25(void*,void*,void*,void*,void*,void*) asm("RwV3dTransformPoints");
extern "C" __attribute__((weak)) void* stub_wl_25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_26(void*,void*,void*,void*,void*,void*) asm("TempBufferIndicesStored");
extern "C" __attribute__((weak)) void* stub_wl_26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_27(void*,void*,void*,void*,void*,void*) asm("TempBufferRenderIndexList");
extern "C" __attribute__((weak)) void* stub_wl_27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_28(void*,void*,void*,void*,void*,void*) asm("TempBufferVerticesStored");
extern "C" __attribute__((weak)) void* stub_wl_28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_29(void*,void*,void*,void*,void*,void*) asm("TempColourBufferB");
extern "C" __attribute__((weak)) void* stub_wl_29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_30(void*,void*,void*,void*,void*,void*) asm("TempColourBufferG");
extern "C" __attribute__((weak)) void* stub_wl_30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_31(void*,void*,void*,void*,void*,void*) asm("TempColourBufferIndex");
extern "C" __attribute__((weak)) void* stub_wl_31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_32(void*,void*,void*,void*,void*,void*) asm("TempColourBufferR");
extern "C" __attribute__((weak)) void* stub_wl_32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_33(void*,void*,void*,void*,void*,void*) asm("TempVertexBuffer");
extern "C" __attribute__((weak)) void* stub_wl_33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_34(void*,void*,void*,void*,void*,void*) asm("TextureShiftHighLightU");
extern "C" __attribute__((weak)) void* stub_wl_34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_35(void*,void*,void*,void*,void*,void*) asm("TextureShiftHighLightV");
extern "C" __attribute__((weak)) void* stub_wl_35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_36(void*,void*,void*,void*,void*,void*) asm("TextureShiftSecondU");
extern "C" __attribute__((weak)) void* stub_wl_36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_37(void*,void*,void*,void*,void*,void*) asm("TextureShiftSecondV");
extern "C" __attribute__((weak)) void* stub_wl_37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_38(void*,void*,void*,void*,void*,void*) asm("TextureShiftU");
extern "C" __attribute__((weak)) void* stub_wl_38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_39(void*,void*,void*,void*,void*,void*) asm("TextureShiftV");
extern "C" __attribute__((weak)) void* stub_wl_39(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_40(void*,void*,void*,void*,void*,void*) asm("VecForWaterNormalCalculation");
extern "C" __attribute__((weak)) void* stub_wl_40(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_41(void*,void*,void*,void*,void*,void*) asm("WaterColor");
extern "C" __attribute__((weak)) void* stub_wl_41(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_42(void*,void*,void*,void*,void*,void*) asm("WaterColorDebug");
extern "C" __attribute__((weak)) void* stub_wl_42(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_43(void*,void*,void*,void*,void*,void*) asm("_Z10LittleTestv");
extern "C" __attribute__((weak)) void* stub_wl_43(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_44(void*,void*,void*,void*,void*,void*) asm("_Z12DefinedStatev");
extern "C" __attribute__((weak)) void* stub_wl_44(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_45(void*,void*,void*,void*,void*,void*) asm("_Z12emu_SetWaterh");
extern "C" __attribute__((weak)) void* stub_wl_45(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_46(void*,void*,void*,void*,void*,void*) asm("_Z16emu_SetWaterTimef");
extern "C" __attribute__((weak)) void* stub_wl_46(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_47(void*,void*,void*,void*,void*,void*) asm("_ZN10CWorldScan9ScanWorldEPK9CVector2DiPFviiE");
extern "C" __attribute__((weak)) void* stub_wl_47(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_48(void*,void*,void*,void*,void*,void*) asm("_ZN11CFileLoader8LoadLineEPv");
extern "C" __attribute__((weak)) void* stub_wl_48(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_49(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects28ImmediateModeRenderStatesSetEv");
extern "C" __attribute__((weak)) void* stub_wl_49(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_50(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects28m_fWaterFXStartUnderWaternessE");
extern "C" __attribute__((weak)) void* stub_wl_50(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_51(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv");
extern "C" __attribute__((weak)) void* stub_wl_51(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_52(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv");
extern "C" __attribute__((weak)) void* stub_wl_52(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_53(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects8DrawQuadEffffhhhhP8RwRaster");
extern "C" __attribute__((weak)) void* stub_wl_53(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_54(void*,void*,void*,void*,void*,void*) asm("_ZN5CBoat12FillBoatListEv");
extern "C" __attribute__((weak)) void* stub_wl_54(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_55(void*,void*,void*,void*,void*,void*) asm("_ZN5CBoat13WAKE_LIFETIMEE");
extern "C" __attribute__((weak)) void* stub_wl_55(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_56(void*,void*,void*,void*,void*,void*) asm("_ZN5CBoat27apFrameWakeGeneratingBoatsE");
extern "C" __attribute__((weak)) void* stub_wl_56(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_57(void*,void*,void*,void*,void*,void*) asm("_ZN5CGame23CanSeeWaterFromCurrAreaEv");
extern "C" __attribute__((weak)) void* stub_wl_57(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_58(void*,void*,void*,void*,void*,void*) asm("_ZN6CMaths11ms_SinTableE");
extern "C" __attribute__((weak)) void* stub_wl_58(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_59(void*,void*,void*,void*,void*,void*) asm("_ZN7CCamera9TheCameraE");
extern "C" __attribute__((weak)) void* stub_wl_59(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_60(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather11WindClippedE");
extern "C" __attribute__((weak)) void* stub_wl_60(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_61(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather13UnderWaternessE");
extern "C" __attribute__((weak)) void* stub_wl_61(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_62(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather17WaterFogFXControlE");
extern "C" __attribute__((weak)) void* stub_wl_62(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_63(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather8WavynessE");
extern "C" __attribute__((weak)) void* stub_wl_63(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_64(void*,void*,void*,void*,void*,void*) asm("_ZN9CTxdStore13SetCurrentTxdEiP14RwTexDictionary");
extern "C" __attribute__((weak)) void* stub_wl_64(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_65(void*,void*,void*,void*,void*,void*) asm("aAlphaFade");
extern "C" __attribute__((weak)) void* stub_wl_65(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_66(void*,void*,void*,void*,void*,void*) asm("bSplitBigPolys");
extern "C" __attribute__((weak)) void* stub_wl_66(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_67(void*,void*,void*,void*,void*,void*) asm("gpSeaBedTex");
extern "C" __attribute__((weak)) void* stub_wl_67(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_68(void*,void*,void*,void*,void*,void*) asm("gpWaterTex");
extern "C" __attribute__((weak)) void* stub_wl_68(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_69(void*,void*,void*,void*,void*,void*) asm("gpWaterWakeTex");
extern "C" __attribute__((weak)) void* stub_wl_69(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for CPostEffects batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pe_0(void*,void*,void*,void*,void*,void*) asm("FX_SPEED_VARS");
extern "C" __attribute__((weak)) void* stub_pe_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_1(void*,void*,void*,void*,void*,void*) asm("_Z13RwCameraClearP8RwCameraP6RwRGBAi");
extern "C" __attribute__((weak)) void* stub_pe_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_2(void*,void*,void*,void*,void*,void*) asm("_Z14RwRasterCreateiiii");
extern "C" __attribute__((weak)) void* stub_pe_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_3(void*,void*,void*,void*,void*,void*) asm("_Z15RwRasterDestroyP8RwRaster");
extern "C" __attribute__((weak)) void* stub_pe_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_4(void*,void*,void*,void*,void*,void*) asm("_Z17RwCameraEndUpdateP8RwCamera");
extern "C" __attribute__((weak)) void* stub_pe_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_5(void*,void*,void*,void*,void*,void*) asm("_Z17emu_SetAltBlurAmtf");
extern "C" __attribute__((weak)) void* stub_pe_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_6(void*,void*,void*,void*,void*,void*) asm("_Z18RwRasterPopContextv");
extern "C" __attribute__((weak)) void* stub_pe_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_7(void*,void*,void*,void*,void*,void*) asm("_Z18RwRasterRenderFastP8RwRasterii");
extern "C" __attribute__((weak)) void* stub_pe_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_8(void*,void*,void*,void*,void*,void*) asm("_Z19RwRasterPushContextP8RwRaster");
extern "C" __attribute__((weak)) void* stub_pe_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_9(void*,void*,void*,void*,void*,void*) asm("_Z19emu_SetAltRTGradingRK8RQVectorS1_S1_");
extern "C" __attribute__((weak)) void* stub_pe_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_10(void*,void*,void*,void*,void*,void*) asm("_Z20RwIm2DGetNearScreenZv");
extern "C" __attribute__((weak)) void* stub_pe_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_11(void*,void*,void*,void*,void*,void*) asm("_Z20emu_SetAltRTContrastffffff");
extern "C" __attribute__((weak)) void* stub_pe_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_12(void*,void*,void*,void*,void*,void*) asm("_Z23SetLightsForNightVisionv");
extern "C" __attribute__((weak)) void* stub_pe_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_13(void*,void*,void*,void*,void*,void*) asm("_Z24JPegCompressScreenToFileP8RwCameraPKc");
extern "C" __attribute__((weak)) void* stub_pe_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_14(void*,void*,void*,void*,void*,void*) asm("_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti");
extern "C" __attribute__((weak)) void* stub_pe_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_15(void*,void*,void*,void*,void*,void*) asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
extern "C" __attribute__((weak)) void* stub_pe_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_16(void*,void*,void*,void*,void*,void*) asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti");
extern "C" __attribute__((weak)) void* stub_pe_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_17(void*,void*,void*,void*,void*,void*) asm("_Z37SetLightsForInfraredVisionHeatObjectsv");
extern "C" __attribute__((weak)) void* stub_pe_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_18(void*,void*,void*,void*,void*,void*) asm("_Z40SetLightsForInfraredVisionDefaultObjectsv");
extern "C" __attribute__((weak)) void* stub_pe_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_19(void*,void*,void*,void*,void*,void*) asm("_Z41RestoreLightsForInfraredVisionHeatObjectsv");
extern "C" __attribute__((weak)) void* stub_pe_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_20(void*,void*,void*,void*,void*,void*) asm("_Z45StoreAndSetLightsForInfraredVisionHeatObjectsv");
extern "C" __attribute__((weak)) void* stub_pe_20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_23(void*,void*,void*,void*,void*,void*) asm("_ZN11CWaterLevel17m_bWaterFogScriptE");
extern "C" __attribute__((weak)) void* stub_pe_23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_24(void*,void*,void*,void*,void*,void*) asm("_ZN25CPostEffectsSaveStructure10CopyValuesEb");
extern "C" __attribute__((weak)) void* stub_pe_24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_25(void*,void*,void*,void*,void*,void*) asm("_ZN4Fx_c6RenderEP8RwCamerah");
extern "C" __attribute__((weak)) void* stub_pe_25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_26(void*,void*,void*,void*,void*,void*) asm("_ZN7CClouds5ms_vcE");
extern "C" __attribute__((weak)) void* stub_pe_26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_27(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather17HeatHazeFXControlE");
extern "C" __attribute__((weak)) void* stub_pe_27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_28(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather8HeatHazeE");
extern "C" __attribute__((weak)) void* stub_pe_28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_29(void*,void*,void*,void*,void*,void*) asm("gfLaRiotsLightMult");
extern "C" __attribute__((weak)) void* stub_pe_29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pe_30(void*,void*,void*,void*,void*,void*) asm("ldexpf");
extern "C" __attribute__((weak)) void* stub_pe_30(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for CFont batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_font_0(void*,void*,void*,void*,void*,void*) asm("GLOBAL_FONT_SCALE");
extern "C" __attribute__((weak)) void* stub_font_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_1(void*,void*,void*,void*,void*,void*) asm("HudColour");
extern "C" __attribute__((weak)) void* stub_font_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_2(void*,void*,void*,void*,void*,void*) asm("IsInitialized");
extern "C" __attribute__((weak)) void* stub_font_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_3(void*,void*,void*,void*,void*,void*) asm("IsJapanese");
extern "C" __attribute__((weak)) void* stub_font_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_4(void*,void*,void*,void*,void*,void*) asm("JMet");
extern "C" __attribute__((weak)) void* stub_font_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_5(void*,void*,void*,void*,void*,void*) asm("JPNIndexPunct");
extern "C" __attribute__((weak)) void* stub_font_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_6(void*,void*,void*,void*,void*,void*) asm("_Z11ReadMetFilePci");
extern "C" __attribute__((weak)) void* stub_font_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_7(void*,void*,void*,void*,void*,void*) asm("_Z16GetJapaneseWidthtb");
extern "C" __attribute__((weak)) void* stub_font_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_9(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts14IntroTextLinesE");
extern "C" __attribute__((weak)) void* stub_font_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_10(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern "C" __attribute__((weak)) void* stub_font_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_11(void*,void*,void*,void*,void*,void*) asm("_ZN5CRGBAC1Ev");
extern "C" __attribute__((weak)) void* stub_font_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_12(void*,void*,void*,void*,void*,void*) asm("_ZN7CSprite16InitSpriteBufferEv");
extern "C" __attribute__((weak)) void* stub_font_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_13(void*,void*,void*,void*,void*,void*) asm("_ZN7CSprite17FlushSpriteBufferEv");
extern "C" __attribute__((weak)) void* stub_font_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_14(void*,void*,void*,void*,void*,void*) asm("_ZN9CSprite2d11AddToBufferERK5CRectRK5CRGBAffffffff");
extern "C" __attribute__((weak)) void* stub_font_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_15(void*,void*,void*,void*,void*,void*) asm("_ZN9CSprite2d14SetRenderStateEv");
extern "C" __attribute__((weak)) void* stub_font_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_16(void*,void*,void*,void*,void*,void*) asm("_ZN9CSprite2d18RenderVertexBufferEv");
extern "C" __attribute__((weak)) void* stub_font_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_17(void*,void*,void*,void*,void*,void*) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
extern "C" __attribute__((weak)) void* stub_font_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_18(void*,void*,void*,void*,void*,void*) asm("foreign_table");
extern "C" __attribute__((weak)) void* stub_font_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_19(void*,void*,void*,void*,void*,void*) asm("jCount");
extern "C" __attribute__((weak)) void* stub_font_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_font_20(void*,void*,void*,void*,void*,void*) asm("numOfPunctIndexes");
extern "C" __attribute__((weak)) void* stub_font_20(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_spr batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_spr_0(void*,void*,void*,void*,void*,void*) asm("_Z14RtPNGImageReadPKc");
extern "C" __attribute__((weak)) void* stub_spr_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_1(void*,void*,void*,void*,void*,void*) asm("_Z14RwImageDestroyP7RwImage");
extern "C" __attribute__((weak)) void* stub_spr_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_2(void*,void*,void*,void*,void*,void*) asm("_Z15RwTextureCreateP8RwRaster");
extern "C" __attribute__((weak)) void* stub_spr_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_3(void*,void*,void*,void*,void*,void*) asm("_Z16RsPathnameCreatePKc");
extern "C" __attribute__((weak)) void* stub_spr_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_4(void*,void*,void*,void*,void*,void*) asm("_Z16RwTextureSetNameP9RwTexturePKc");
extern "C" __attribute__((weak)) void* stub_spr_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_5(void*,void*,void*,void*,void*,void*) asm("_Z17RsPathnameDestroyPc");
extern "C" __attribute__((weak)) void* stub_spr_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_6(void*,void*,void*,void*,void*,void*) asm("_Z20RwIm2DRenderTriangleP14RwOpenGLVertexiiii");
extern "C" __attribute__((weak)) void* stub_spr_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_7(void*,void*,void*,void*,void*,void*) asm("_Z20RwRasterSetFromImageP8RwRasterP7RwImage");
extern "C" __attribute__((weak)) void* stub_spr_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_spr_8(void*,void*,void*,void*,void*,void*) asm("_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_");
extern "C" __attribute__((weak)) void* stub_spr_8(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_radio batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_radio_1(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEPedSpeechAudioEntity15s_bForceAudibleE");
extern "C" __attribute__((weak)) void* stub_radio_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_2(void*,void*,void*,void*,void*,void*) asm("_ZN6CClock11daysInMonthE");
extern "C" __attribute__((weak)) void* stub_radio_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_3(void*,void*,void*,void*,void*,void*) asm("_ZN6CClock19ms_nGameClockMonthsE");
extern "C" __attribute__((weak)) void* stub_radio_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_4(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather15ForecastWeatherEii");
extern "C" __attribute__((weak)) void* stub_radio_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_5(void*,void*,void*,void*,void*,void*) asm("gRadioAdverts");
extern "C" __attribute__((weak)) void* stub_radio_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_6(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterBC");
extern "C" __attribute__((weak)) void* stub_radio_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_7(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterBO");
extern "C" __attribute__((weak)) void* stub_radio_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_8(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterGN");
extern "C" __attribute__((weak)) void* stub_radio_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_9(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterTE");
extern "C" __attribute__((weak)) void* stub_radio_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_10(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterTM");
extern "C" __attribute__((weak)) void* stub_radio_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_11(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterTN");
extern "C" __attribute__((weak)) void* stub_radio_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_12(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterWF");
extern "C" __attribute__((weak)) void* stub_radio_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_13(void*,void*,void*,void*,void*,void*) asm("gRadioDJBanterWR");
extern "C" __attribute__((weak)) void* stub_radio_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_14(void*,void*,void*,void*,void*,void*) asm("gRadioIdents");
extern "C" __attribute__((weak)) void* stub_radio_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_15(void*,void*,void*,void*,void*,void*) asm("gRadioMusicIntros");
extern "C" __attribute__((weak)) void* stub_radio_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_16(void*,void*,void*,void*,void*,void*) asm("gRadioMusicOutros");
extern "C" __attribute__((weak)) void* stub_radio_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_17(void*,void*,void*,void*,void*,void*) asm("gRadioMusicTracks");
extern "C" __attribute__((weak)) void* stub_radio_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_radio_18(void*,void*,void*,void*,void*,void*) asm("gRadioNumMusicTracksPerStation");
extern "C" __attribute__((weak)) void* stub_radio_18(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pga batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pga_0(void*,void*,void*,void*,void*,void*) asm("_ZN17InteriorManager_c14GetBoundingBoxEP7CEntityP7CVector");
extern "C" __attribute__((weak)) void* stub_pga_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pga_1(void*,void*,void*,void*,void*,void*) asm("_ZN6CWorld27ms_iProcessLineNumCrossingsE");
extern "C" __attribute__((weak)) void* stub_pga_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wpn batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wpn_0(void*,void*,void*,void*,void*,void*) asm("PELLET_COL_SCALE_RATIO_MULT");
extern "C" __attribute__((weak)) void* stub_wpn_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_1(void*,void*,void*,void*,void*,void*) asm("SHOTGUN_NUM_PELLETS");
extern "C" __attribute__((weak)) void* stub_wpn_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_2(void*,void*,void*,void*,void*,void*) asm("SHOTGUN_SPREAD_RATE");
extern "C" __attribute__((weak)) void* stub_wpn_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_3(void*,void*,void*,void*,void*,void*) asm("SPAS_NUM_PELLETS");
extern "C" __attribute__((weak)) void* stub_wpn_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_4(void*,void*,void*,void*,void*,void*) asm("_Z13CamShakeNoPosP7CCameraf");
extern "C" __attribute__((weak)) void* stub_wpn_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_8(void*,void*,void*,void*,void*,void*) asm("_ZN10FxSystem_c17SetMustCreatePrtsEh");
extern "C" __attribute__((weak)) void* stub_wpn_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_19(void*,void*,void*,void*,void*,void*) asm("_ZN13CEventGunShotC1EP7CEntity7CVectorS2_b");
extern "C" __attribute__((weak)) void* stub_wpn_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_20(void*,void*,void*,void*,void*,void*) asm("_ZN13CEventGunShotD1Ev");
extern "C" __attribute__((weak)) void* stub_wpn_20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_21(void*,void*,void*,void*,void*,void*) asm("_ZN13CLocalisation15KickingWhenDownEv");
extern "C" __attribute__((weak)) void* stub_wpn_21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_22(void*,void*,void*,void*,void*,void*) asm("_ZN14CDamageManager19ProgressPanelDamageEh");
extern "C" __attribute__((weak)) void* stub_wpn_22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_32(void*,void*,void*,void*,void*,void*) asm("_ZN4Fx_c12AddTyreBurstER7CVectorS1_");
extern "C" __attribute__((weak)) void* stub_wpn_32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_33(void*,void*,void*,void*,void*,void*) asm("_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b");
extern "C" __attribute__((weak)) void* stub_wpn_33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_34(void*,void*,void*,void*,void*,void*) asm("_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif");
extern "C" __attribute__((weak)) void* stub_wpn_34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_35(void*,void*,void*,void*,void*,void*) asm("_ZN4Fx_c19TriggerBulletSplashER7CVector");
extern "C" __attribute__((weak)) void* stub_wpn_35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_37(void*,void*,void*,void*,void*,void*) asm("_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector");
extern "C" __attribute__((weak)) void* stub_wpn_37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_38(void*,void*,void*,void*,void*,void*) asm("_ZN6CWorld16bIncludeCarTyresE");
extern "C" __attribute__((weak)) void* stub_wpn_38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_39(void*,void*,void*,void*,void*,void*) asm("_ZN6CWorld16bIncludeDeadPedsE");
extern "C" __attribute__((weak)) void* stub_wpn_39(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_40(void*,void*,void*,void*,void*,void*) asm("_ZN6CWorld17fWeaponSpreadRateE");
extern "C" __attribute__((weak)) void* stub_wpn_40(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_41(void*,void*,void*,void*,void*,void*) asm("_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed");
extern "C" __attribute__((weak)) void* stub_wpn_41(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_42(void*,void*,void*,void*,void*,void*) asm("_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle");
extern "C" __attribute__((weak)) void* stub_wpn_42(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_45(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups12PictureTakenEv");
extern "C" __attribute__((weak)) void* stub_wpn_45(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_46(void*,void*,void*,void*,void*,void*) asm("_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_");
extern "C" __attribute__((weak)) void* stub_wpn_46(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_51(void*,void*,void*,void*,void*,void*) asm("fPlayerAimRotRate");
extern "C" __attribute__((weak)) void* stub_wpn_51(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_52(void*,void*,void*,void*,void*,void*) asm("fPlayerAimScale");
extern "C" __attribute__((weak)) void* stub_wpn_52(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpn_53(void*,void*,void*,void*,void*,void*) asm("fPlayerAimScaleDist");
extern "C" __attribute__((weak)) void* stub_wpn_53(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fx batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fx_0(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c11SetWindDataEP5RwV3dPf");
extern "C" __attribute__((weak)) void* stub_fx_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_1(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c13LoadFxProjectEPc");
extern "C" __attribute__((weak)) void* stub_fx_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_2(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
extern "C" __attribute__((weak)) void* stub_fx_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_3(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");
extern "C" __attribute__((weak)) void* stub_fx_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_4(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c19DestroyAllFxSystemsEv");
extern "C" __attribute__((weak)) void* stub_fx_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_5(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_fx_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_6(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c4InitEv");
extern "C" __attribute__((weak)) void* stub_fx_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_7(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c6RenderEP8RwCamerah");
extern "C" __attribute__((weak)) void* stub_fx_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_8(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c6UpdateEP8RwCameraf");
extern "C" __attribute__((weak)) void* stub_fx_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fx_10(void*,void*,void*,void*,void*,void*) asm("gpBloodPoolTex");
extern "C" __attribute__((weak)) void* stub_fx_10(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fxs batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fxs_0(void*,void*,void*,void*,void*,void*) asm("_ZN11FxManager_c14GetFrustumInfoEv");
extern "C" __attribute__((weak)) void* stub_fxs_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fxs_1(void*,void*,void*,void*,void*,void*) asm("_ZN14CAEAudioEntityD2Ev");
extern "C" __attribute__((weak)) void* stub_fxs_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fxs_2(void*,void*,void*,void*,void*,void*) asm("_ZN15FxFrustumInfo_c11IsCollisionEP10FxSphere_c");
extern "C" __attribute__((weak)) void* stub_fxs_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pick batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pick_0(void*,void*,void*,void*,void*,void*) asm("CollectPickupBuffer");
extern "C" __attribute__((weak)) void* stub_pick_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_1(void*,void*,void*,void*,void*,void*) asm("MI_HORSESHOE");
extern "C" __attribute__((weak)) void* stub_pick_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_2(void*,void*,void*,void*,void*,void*) asm("MI_OYSTER");
extern "C" __attribute__((weak)) void* stub_pick_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_3(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_BODYARMOUR");
extern "C" __attribute__((weak)) void* stub_pick_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_4(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_BONUS");
extern "C" __attribute__((weak)) void* stub_pick_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_5(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_BRIBE");
extern "C" __attribute__((weak)) void* stub_pick_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_6(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_CAMERA");
extern "C" __attribute__((weak)) void* stub_pick_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_7(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_CLOTHES");
extern "C" __attribute__((weak)) void* stub_pick_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_8(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_HEALTH");
extern "C" __attribute__((weak)) void* stub_pick_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_9(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_INFO");
extern "C" __attribute__((weak)) void* stub_pick_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_10(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_KILLFRENZY");
extern "C" __attribute__((weak)) void* stub_pick_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_11(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_PROPERTY");
extern "C" __attribute__((weak)) void* stub_pick_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_12(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_PROPERTY_FORSALE");
extern "C" __attribute__((weak)) void* stub_pick_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_13(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_REVENUE");
extern "C" __attribute__((weak)) void* stub_pick_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_14(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_SAVEGAME");
extern "C" __attribute__((weak)) void* stub_pick_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_19(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages14TriggerMessageEPcsts");
extern "C" __attribute__((weak)) void* stub_pick_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick_20(void*,void*,void*,void*,void*,void*) asm("_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf");
extern "C" __attribute__((weak)) void* stub_pick_20(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aes batch (not yet reversed).

// Weak externals for stub_hid batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_hid_0(void*,void*,void*,void*,void*,void*) asm("_Z14OS_GamepadAxisjj");
extern "C" __attribute__((weak)) void* stub_hid_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hid_1(void*,void*,void*,void*,void*,void*) asm("_Z16LIB_GamepadStateii");
extern "C" __attribute__((weak)) void* stub_hid_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hid_2(void*,void*,void*,void*,void*,void*) asm("_Z17OS_PointerGetTypei");
extern "C" __attribute__((weak)) void* stub_hid_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hid_3(void*,void*,void*,void*,void*,void*) asm("_Z21OS_GamepadIsConnectedjP13OSGamepadType");
extern "C" __attribute__((weak)) void* stub_hid_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gar batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gar_0(void*,void*,void*,void*,void*,void*) asm("_Z36DestroyVehicleAndDriverAndPassengersP8CVehicle");
extern "C" __attribute__((weak)) void* stub_gar_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CStoredCar10RestoreCarEv");
extern "C" __attribute__((weak)) void* stub_gar_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_2(void*,void*,void*,void*,void*,void*) asm("_ZN10CStoredCar8StoreCarEP8CVehicle");
extern "C" __attribute__((weak)) void* stub_gar_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_3(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerInfo24CancelPlayerEnteringCarsEP8CVehicle");
extern "C" __attribute__((weak)) void* stub_gar_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_5(void*,void*,void*,void*,void*,void*) asm("_ZN7CWanted29ClearWantedLevelAndGoOnParoleEv");
extern "C" __attribute__((weak)) void* stub_gar_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_6(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages10NoRespraysE");
extern "C" __attribute__((weak)) void* stub_gar_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_7(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages12BombsAreFreeE");
extern "C" __attribute__((weak)) void* stub_gar_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_8(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages14MessageEndTimeE");
extern "C" __attribute__((weak)) void* stub_gar_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_9(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages15MessageIDStringE");
extern "C" __attribute__((weak)) void* stub_gar_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_10(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages15RespraysAreFreeE");
extern "C" __attribute__((weak)) void* stub_gar_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_11(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages16MessageStartTimeE");
extern "C" __attribute__((weak)) void* stub_gar_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_12(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages16aCarsInSafeHouseE");
extern "C" __attribute__((weak)) void* stub_gar_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_13(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages19LastTimeHelpMessageE");
extern "C" __attribute__((weak)) void* stub_gar_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_14(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages19bCamShouldBeOutsideE");
extern "C" __attribute__((weak)) void* stub_gar_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_15(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages21LastGaragePlayerWasInE");
extern "C" __attribute__((weak)) void* stub_gar_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_16(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages21MessageNumberInStringE");
extern "C" __attribute__((weak)) void* stub_gar_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_17(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages22MessageNumberInString2E");
extern "C" __attribute__((weak)) void* stub_gar_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gar_18(void*,void*,void*,void*,void*,void*) asm("_ZN8CGarages24CountCarsInHideoutGarageEh");
extern "C" __attribute__((weak)) void* stub_gar_18(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gars batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gars_1(void*,void*,void*,void*,void*,void*) asm("pOldToGarageWeAreIn");
extern "C" __attribute__((weak)) void* stub_gars_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pgi batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pgi_0(void*,void*,void*,void*,void*,void*) asm("_ZN12CPedTaskPair5FlushEv");
extern "C" __attribute__((weak)) void* stub_pgi_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_1(void*,void*,void*,void*,void*,void*) asm("_ZN18CGroupEventHandler25ComputeEventResponseTasksERK16CEventGroupEventP9CPedGroup");
extern "C" __attribute__((weak)) void* stub_pgi_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_2(void*,void*,void*,void*,void*,void*) asm("_ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE");
extern "C" __attribute__((weak)) void* stub_pgi_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_3(void*,void*,void*,void*,void*,void*) asm("_ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE");
extern "C" __attribute__((weak)) void* stub_pgi_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_4(void*,void*,void*,void*,void*,void*) asm("_ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE");
extern "C" __attribute__((weak)) void* stub_pgi_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_5(void*,void*,void*,void*,void*,void*) asm("_ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE");
extern "C" __attribute__((weak)) void* stub_pgi_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_6(void*,void*,void*,void*,void*,void*) asm("_ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE");
extern "C" __attribute__((weak)) void* stub_pgi_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgi_7(void*,void*,void*,void*,void*,void*) asm("_ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE");
extern "C" __attribute__((weak)) void* stub_pgi_7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gw batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gw_1(void*,void*,void*,void*,void*,void*) asm("_ZN9CMessages10AddMessageEPKcPtjtb");
extern "C" __attribute__((weak)) void* stub_gw_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_2(void*,void*,void*,void*,void*,void*) asm("_ZN9CTheZones22TotalNumberOfZoneInfosE");
extern "C" __attribute__((weak)) void* stub_gw_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_3(void*,void*,void*,void*,void*,void*) asm("_ZN9CTheZones24FillZonesWithGangColoursEb");
extern "C" __attribute__((weak)) void* stub_gw_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_4(void*,void*,void*,void*,void*,void*) asm("_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_");
extern "C" __attribute__((weak)) void* stub_gw_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_5(void*,void*,void*,void*,void*,void*) asm("gaGangColoursB");
extern "C" __attribute__((weak)) void* stub_gw_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_6(void*,void*,void*,void*,void*,void*) asm("gaGangColoursG");
extern "C" __attribute__((weak)) void* stub_gw_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_7(void*,void*,void*,void*,void*,void*) asm("gaGangColoursR");
extern "C" __attribute__((weak)) void* stub_gw_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gw_8(void*,void*,void*,void*,void*,void*) asm("pDriveByCar");
extern "C" __attribute__((weak)) void* stub_gw_8(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_shop batch (not yet reversed).

// Weak externals for stub_shop batch (not yet reversed).

// Weak externals for stub_rend batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_rend_0(void*,void*,void*,void*,void*,void*) asm("RQCaps");
extern "C" __attribute__((weak)) void* stub_rend_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_1(void*,void*,void*,void*,void*,void*) asm("_Z19IsPlayerRemotePlanev");
extern "C" __attribute__((weak)) void* stub_rend_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_2(void*,void*,void*,void*,void*,void*) asm("_Z19RwCameraBeginUpdateP8RwCamera");
extern "C" __attribute__((weak)) void* stub_rend_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_3(void*,void*,void*,void*,void*,void*) asm("_Z8sortLODsPKvS0_");
extern "C" __attribute__((weak)) void* stub_rend_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_5(void*,void*,void*,void*,void*,void*) asm("_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE");
extern "C" __attribute__((weak)) void* stub_rend_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_6(void*,void*,void*,void*,void*,void*) asm("_ZN18CVisibilityPlugins17m_alphaEntityListE");
extern "C" __attribute__((weak)) void* stub_rend_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_7(void*,void*,void*,void*,void*,void*) asm("_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE");
extern "C" __attribute__((weak)) void* stub_rend_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_9(void*,void*,void*,void*,void*,void*) asm("_ZN8CShadows24RenderExtraPlayerShadowsEv");
extern "C" __attribute__((weak)) void* stub_rend_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rend_10(void*,void*,void*,void*,void*,void*) asm("gbFirstPersonRunThisFrame");
extern "C" __attribute__((weak)) void* stub_rend_10(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cee batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cee_0(void*,void*,void*,void*,void*,void*) asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");
extern "C" __attribute__((weak)) void* stub_cee_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cee_2(void*,void*,void*,void*,void*,void*) asm("_ZN20CTaskComplexCarDriveC1EP8CVehicle");
extern "C" __attribute__((weak)) void* stub_cee_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cee_3(void*,void*,void*,void*,void*,void*) asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
extern "C" __attribute__((weak)) void* stub_cee_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_mm batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_mm_0(void*,void*,void*,void*,void*,void*) asm("GameToSKip");
extern "C" __attribute__((weak)) void* stub_mm_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_1(void*,void*,void*,void*,void*,void*) asm("_Z11BackPressedv");
extern "C" __attribute__((weak)) void* stub_mm_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_2(void*,void*,void*,void*,void*,void*) asm("_Z11DownPressedv");
extern "C" __attribute__((weak)) void* stub_mm_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_3(void*,void*,void*,void*,void*,void*) asm("_Z11LeftPressedv");
extern "C" __attribute__((weak)) void* stub_mm_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_4(void*,void*,void*,void*,void*,void*) asm("_Z12RightPressedv");
extern "C" __attribute__((weak)) void* stub_mm_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_5(void*,void*,void*,void*,void*,void*) asm("_Z13Menu_RateGamePv");
extern "C" __attribute__((weak)) void* stub_mm_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_6(void*,void*,void*,void*,void*,void*) asm("_Z14Menu_MapRenderv");
extern "C" __attribute__((weak)) void* stub_mm_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_7(void*,void*,void*,void*,void*,void*) asm("_Z14Menu_MapUpdatef");
extern "C" __attribute__((weak)) void* stub_mm_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_8(void*,void*,void*,void*,void*,void*) asm("_Z17Menu_LoadFailedOKPv");
extern "C" __attribute__((weak)) void* stub_mm_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_9(void*,void*,void*,void*,void*,void*) asm("_Z17Menu_MapInitPausev");
extern "C" __attribute__((weak)) void* stub_mm_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_10(void*,void*,void*,void*,void*,void*) asm("_Z17Menu_SaveFailedOKPv");
extern "C" __attribute__((weak)) void* stub_mm_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_11(void*,void*,void*,void*,void*,void*) asm("_Z18Menu_IsPlayingGameb");
extern "C" __attribute__((weak)) void* stub_mm_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_12(void*,void*,void*,void*,void*,void*) asm("_Z18Menu_PopulateSavesb");
extern "C" __attribute__((weak)) void* stub_mm_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_13(void*,void*,void*,void*,void*,void*) asm("_Z19CachePlayerControlsv");
extern "C" __attribute__((weak)) void* stub_mm_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_14(void*,void*,void*,void*,void*,void*) asm("_Z19NeedsAmazonDownloadv");
extern "C" __attribute__((weak)) void* stub_mm_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_15(void*,void*,void*,void*,void*,void*) asm("_Z20Menu_SwitchOffToGamev");
extern "C" __attribute__((weak)) void* stub_mm_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_16(void*,void*,void*,void*,void*,void*) asm("_Z21Menu_DontRetryMissionPv");
extern "C" __attribute__((weak)) void* stub_mm_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_17(void*,void*,void*,void*,void*,void*) asm("_Z21Menu_SwitchOnFromGamev");
extern "C" __attribute__((weak)) void* stub_mm_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_18(void*,void*,void*,void*,void*,void*) asm("_Z24Menu_RetryMissionWrappedPv");
extern "C" __attribute__((weak)) void* stub_mm_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_19(void*,void*,void*,void*,void*,void*) asm("_Z9UpPressedv");
extern "C" __attribute__((weak)) void* stub_mm_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_23(void*,void*,void*,void*,void*,void*) asm("_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE");
extern "C" __attribute__((weak)) void* stub_mm_23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_24(void*,void*,void*,void*,void*,void*) asm("_ZN14CAdjustableHUD11m_pInstanceE");
extern "C" __attribute__((weak)) void* stub_mm_24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_25(void*,void*,void*,void*,void*,void*) asm("_ZN14CAdjustableHUD16GetTopAreaHeightEv");
extern "C" __attribute__((weak)) void* stub_mm_25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_26(void*,void*,void*,void*,void*,void*) asm("_ZN14CAdjustableHUD4DrawEv");
extern "C" __attribute__((weak)) void* stub_mm_26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_27(void*,void*,void*,void*,void*,void*) asm("_ZN14CAdjustableHUD6UpdateEv");
extern "C" __attribute__((weak)) void* stub_mm_27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_31(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager17ms_exitEnterStateE");
extern "C" __attribute__((weak)) void* stub_mm_31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_32(void*,void*,void*,void*,void*,void*) asm("_ZN8OkScreen6OkFuncEP12SelectScreeni");
extern "C" __attribute__((weak)) void* stub_mm_32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_33(void*,void*,void*,void*,void*,void*) asm("lastDevice");
extern "C" __attribute__((weak)) void* stub_mm_33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_34(void*,void*,void*,void*,void*,void*) asm("maVertices");
extern "C" __attribute__((weak)) void* stub_mm_34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_35(void*,void*,void*,void*,void*,void*) asm("mapModeOpacity");
extern "C" __attribute__((weak)) void* stub_mm_35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mm_36(void*,void*,void*,void*,void*,void*) asm("skipFrame");
extern "C" __attribute__((weak)) void* stub_mm_36(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_want batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_want_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic43SetPlayerWantedLevelForForbiddenTerritoriesEb");
extern "C" __attribute__((weak)) void* stub_want_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_want_1(void*,void*,void*,void*,void*,void*) asm("_ZN27CAEPoliceScannerAudioEntity13AddAudioEventEi10eCrimeTypeRK7CVector");
extern "C" __attribute__((weak)) void* stub_want_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_want_2(void*,void*,void*,void*,void*,void*) asm("_ZN7CDarkel6StatusE");
extern "C" __attribute__((weak)) void* stub_want_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ipl batch (not yet reversed).

// Weak externals for stub_geh batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_geh_4(void*,void*,void*,void*,void*,void*) asm("_ZN20CTaskComplexLeaveCarD1Ev");
extern "C" __attribute__((weak)) void* stub_geh_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_geh_5(void*,void*,void*,void*,void*,void*) asm("_ZN20CTaskComplexSequenceD1Ev");
extern "C" __attribute__((weak)) void* stub_geh_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_geh_8(void*,void*,void*,void*,void*,void*) asm("_ZN22CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib");
extern "C" __attribute__((weak)) void* stub_geh_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_geh_18(void*,void*,void*,void*,void*,void*) asm("_ZN25CTaskComplexKillPedOnFootD1Ev");
extern "C" __attribute__((weak)) void* stub_geh_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_geh_33(void*,void*,void*,void*,void*,void*) asm("_ZN6CEventD2Ev");
extern "C" __attribute__((weak)) void* stub_geh_33(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_sel batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_sel_0(void*,void*,void*,void*,void*,void*) asm("SigningOutfromApp");
extern "C" __attribute__((weak)) void* stub_sel_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_1(void*,void*,void*,void*,void*,void*) asm("_Z11AddMenuStat8MenuStati");
extern "C" __attribute__((weak)) void* stub_sel_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_2(void*,void*,void*,void*,void*,void*) asm("_Z15EnterSocialCLubv");
extern "C" __attribute__((weak)) void* stub_sel_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_3(void*,void*,void*,void*,void*,void*) asm("_Z16SetAndroidPausedi");
extern "C" __attribute__((weak)) void* stub_sel_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_4(void*,void*,void*,void*,void*,void*) asm("_Z23Menu_ApplyAudioSettingsv");
extern "C" __attribute__((weak)) void* stub_sel_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_5(void*,void*,void*,void*,void*,void*) asm("_ZL18bInputDialogActive");
extern "C" __attribute__((weak)) void* stub_sel_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_6(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb");
extern "C" __attribute__((weak)) void* stub_sel_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_7(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen11GainedFocusEv");
extern "C" __attribute__((weak)) void* stub_sel_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_8(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen12IsFlowScreenEv");
extern "C" __attribute__((weak)) void* stub_sel_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_9(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen13IsPauseScreenEv");
extern "C" __attribute__((weak)) void* stub_sel_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_10(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi");
extern "C" __attribute__((weak)) void* stub_sel_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_11(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen17SetPreviousScreenEPS_");
extern "C" __attribute__((weak)) void* stub_sel_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_12(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen22IsSaveLoadDeleteScreenEv");
extern "C" __attribute__((weak)) void* stub_sel_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_13(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen6IsFlowEv");
extern "C" __attribute__((weak)) void* stub_sel_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_14(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen6OnBackEv");
extern "C" __attribute__((weak)) void* stub_sel_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_15(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreen8DrawBackEb");
extern "C" __attribute__((weak)) void* stub_sel_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sel_16(void*,void*,void*,void*,void*,void*) asm("_ZN10MenuScreenD2Ev");
extern "C" __attribute__((weak)) void* stub_sel_16(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_shad batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_shad_0(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs");
extern "C" __attribute__((weak)) void* stub_shad_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_9(void*,void*,void*,void*,void*,void*) asm("_ZN7CMatrix12CopyToRwMatrixEP11RwMatrixTag");
extern "C" __attribute__((weak)) void* stub_shad_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_10(void*,void*,void*,void*,void*,void*) asm("gpCrackedGlassTex");
extern "C" __attribute__((weak)) void* stub_shad_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_11(void*,void*,void*,void*,void*,void*) asm("gpHandManTex");
extern "C" __attribute__((weak)) void* stub_shad_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_12(void*,void*,void*,void*,void*,void*) asm("gpPostShadowTex");
extern "C" __attribute__((weak)) void* stub_shad_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_13(void*,void*,void*,void*,void*,void*) asm("gpShadowBaronTex");
extern "C" __attribute__((weak)) void* stub_shad_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_14(void*,void*,void*,void*,void*,void*) asm("gpShadowBikeTex");
extern "C" __attribute__((weak)) void* stub_shad_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_15(void*,void*,void*,void*,void*,void*) asm("gpShadowCarTex");
extern "C" __attribute__((weak)) void* stub_shad_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_16(void*,void*,void*,void*,void*,void*) asm("gpShadowHeadLightsTex");
extern "C" __attribute__((weak)) void* stub_shad_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shad_17(void*,void*,void*,void*,void*,void*) asm("gpShadowHeadLightsTex2");
extern "C" __attribute__((weak)) void* stub_shad_17(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gl batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gl_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle19FindFarClipForCoorsE7CVector");
extern "C" __attribute__((weak)) void* stub_gl_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerInfo10KillPlayerEv");
extern "C" __attribute__((weak)) void* stub_gl_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_3(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerInfo12ArrestPlayerEv");
extern "C" __attribute__((weak)) void* stub_gl_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_4(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerInfo6GetPosEv");
extern "C" __attribute__((weak)) void* stub_gl_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_5(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation12m_bIsHospitalE");
extern "C" __attribute__((weak)) void* stub_gl_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_6(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation16bInPoliceStationE");
extern "C" __attribute__((weak)) void* stub_gl_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_7(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation23m_CountDownToPedsAtStartE");
extern "C" __attribute__((weak)) void* stub_gl_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_9(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects13m_waterEnableE");
extern "C" __attribute__((weak)) void* stub_gl_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_11(void*,void*,void*,void*,void*,void*) asm("_ZN17CAEPedAudioEntity14TurnOffJetPackEv");
extern "C" __attribute__((weak)) void* stub_gl_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_12(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager20ms_entryExitStackPosnE");
extern "C" __attribute__((weak)) void* stub_gl_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_13(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud10SetMessageEPt");
extern "C" __attribute__((weak)) void* stub_gl_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_14(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud15ResetWastedTextEv");
extern "C" __attribute__((weak)) void* stub_gl_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_15(void*,void*,void*,void*,void*,void*) asm("_ZN6CClock10CurrentDayE");
extern "C" __attribute__((weak)) void* stub_gl_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_16(void*,void*,void*,void*,void*,void*) asm("_ZN8CCarCtrl22CountDownToCarsAtStartE");
extern "C" __attribute__((weak)) void* stub_gl_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gl_21(void*,void*,void*,void*,void*,void*) asm("gbLARiots");
extern "C" __attribute__((weak)) void* stub_gl_21(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_tdb batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_tdb_0(void*,void*,void*,void*,void*,void*) asm("RasterExtOffset");
extern "C" __attribute__((weak)) void* stub_tdb_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tdb_1(void*,void*,void*,void*,void*,void*) asm("_Z10HashStringPKc");
extern "C" __attribute__((weak)) void* stub_tdb_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tdb_2(void*,void*,void*,void*,void*,void*) asm("_Z13RLEDecompressPhjPKhjj");
extern "C" __attribute__((weak)) void* stub_tdb_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tdb_3(void*,void*,void*,void*,void*,void*) asm("_Z17TextureAnnihilateP9RwTexture");
extern "C" __attribute__((weak)) void* stub_tdb_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tdb_4(void*,void*,void*,void*,void*,void*) asm("_Z17UseHiDetailPlayerv");
extern "C" __attribute__((weak)) void* stub_tdb_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tdb_5(void*,void*,void*,void*,void*,void*) asm("_ZN10EntryIndex4sortEPKvS1_");
extern "C" __attribute__((weak)) void* stub_tdb_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tdb_15(void*,void*,void*,void*,void*,void*) asm("pumpHack");
extern "C" __attribute__((weak)) void* stub_tdb_15(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cbdn batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cbdn_0(void*,void*,void*,void*,void*,void*) asm("MatFXMaterialDataOffset");
extern "C" __attribute__((weak)) void* stub_cbdn_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_1(void*,void*,void*,void*,void*,void*) asm("RwHackNoCompressedTexCoords");
extern "C" __attribute__((weak)) void* stub_cbdn_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_2(void*,void*,void*,void*,void*,void*) asm("_Z13RwStreamWriteP8RwStreamPKvj");
extern "C" __attribute__((weak)) void* stub_cbdn_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_3(void*,void*,void*,void*,void*,void*) asm("_Z13SetPipelineIDP8RpAtomicj");
extern "C" __attribute__((weak)) void* stub_cbdn_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_4(void*,void*,void*,void*,void*,void*) asm("_Z13emu_SetEnvMapPvfi");
extern "C" __attribute__((weak)) void* stub_cbdn_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_5(void*,void*,void*,void*,void*,void*) asm("_Z13emu_glDisablej");
extern "C" __attribute__((weak)) void* stub_cbdn_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_6(void*,void*,void*,void*,void*,void*) asm("_Z14RxPipelineLockP10RxPipeline");
extern "C" __attribute__((weak)) void* stub_cbdn_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_7(void*,void*,void*,void*,void*,void*) asm("_Z14emu_glColor4fvPKf");
extern "C" __attribute__((weak)) void* stub_cbdn_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_8(void*,void*,void*,void*,void*,void*) asm("_Z15emu_ArraysResetv");
extern "C" __attribute__((weak)) void* stub_cbdn_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_9(void*,void*,void*,void*,void*,void*) asm("_Z15emu_ArraysStorehh");
extern "C" __attribute__((weak)) void* stub_cbdn_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_10(void*,void*,void*,void*,void*,void*) asm("_Z15emu_ResetEnvMapv");
extern "C" __attribute__((weak)) void* stub_cbdn_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_11(void*,void*,void*,void*,void*,void*) asm("_Z15emu_glPopMatrixv");
extern "C" __attribute__((weak)) void* stub_cbdn_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_12(void*,void*,void*,void*,void*,void*) asm("_Z16RxPipelineCreatev");
extern "C" __attribute__((weak)) void* stub_cbdn_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_13(void*,void*,void*,void*,void*,void*) asm("_Z16emu_ArraysDeletey");
extern "C" __attribute__((weak)) void* stub_cbdn_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_14(void*,void*,void*,void*,void*,void*) asm("_Z16emu_ArraysVertexPvjjj");
extern "C" __attribute__((weak)) void* stub_cbdn_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_15(void*,void*,void*,void*,void*,void*) asm("_Z16emu_glMatrixModej");
extern "C" __attribute__((weak)) void* stub_cbdn_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_16(void*,void*,void*,void*,void*,void*) asm("_Z16emu_glPushMatrixv");
extern "C" __attribute__((weak)) void* stub_cbdn_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_17(void*,void*,void*,void*,void*,void*) asm("_Z17emu_ArraysIndicesPvjj");
extern "C" __attribute__((weak)) void* stub_cbdn_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_18(void*,void*,void*,void*,void*,void*) asm("_Z18RxLockedPipeUnlockP10RxPipeline");
extern "C" __attribute__((weak)) void* stub_cbdn_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_19(void*,void*,void*,void*,void*,void*) asm("_Z18_rxPipelineDestroyP10RxPipeline");
extern "C" __attribute__((weak)) void* stub_cbdn_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_20(void*,void*,void*,void*,void*,void*) asm("_Z18emu_glLoadIdentityv");
extern "C" __attribute__((weak)) void* stub_cbdn_20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_21(void*,void*,void*,void*,void*,void*) asm("_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag");
extern "C" __attribute__((weak)) void* stub_cbdn_21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_22(void*,void*,void*,void*,void*,void*) asm("_Z22emu_ArraysVertexAttribjijhi");
extern "C" __attribute__((weak)) void* stub_cbdn_22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_23(void*,void*,void*,void*,void*,void*) asm("_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
extern "C" __attribute__((weak)) void* stub_cbdn_23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_24(void*,void*,void*,void*,void*,void*) asm("_Z23_rwOpenGLSetRenderState13RwRenderStatePv");
extern "C" __attribute__((weak)) void* stub_cbdn_24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_25(void*,void*,void*,void*,void*,void*) asm("_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
extern "C" __attribute__((weak)) void* stub_cbdn_25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_26(void*,void*,void*,void*,void*,void*) asm("_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi");
extern "C" __attribute__((weak)) void* stub_cbdn_26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_27(void*,void*,void*,void*,void*,void*) asm("_Z24emu_SetSecondVertexColorhf");
extern "C" __attribute__((weak)) void* stub_cbdn_27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_28(void*,void*,void*,void*,void*,void*) asm("_Z25RpMatFXMaterialGetEffectsPK10RpMaterial");
extern "C" __attribute__((weak)) void* stub_cbdn_28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_29(void*,void*,void*,void*,void*,void*) asm("_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
extern "C" __attribute__((weak)) void* stub_cbdn_29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_30(void*,void*,void*,void*,void*,void*) asm("_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv");
extern "C" __attribute__((weak)) void* stub_cbdn_30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_31(void*,void*,void*,void*,void*,void*) asm("_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE");
extern "C" __attribute__((weak)) void* stub_cbdn_31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_32(void*,void*,void*,void*,void*,void*) asm("_Z35RxOpenGLAllInOneSetInstanceCallBackP14RxPipelineNodePFiPvP24RxOpenGLMeshInstanceDataiiE");
extern "C" __attribute__((weak)) void* stub_cbdn_32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_33(void*,void*,void*,void*,void*,void*) asm("_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj");
extern "C" __attribute__((weak)) void* stub_cbdn_33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_34(void*,void*,void*,void*,void*,void*) asm("_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev");
extern "C" __attribute__((weak)) void* stub_cbdn_34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_35(void*,void*,void*,void*,void*,void*) asm("_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_");
extern "C" __attribute__((weak)) void* stub_cbdn_35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_36(void*,void*,void*,void*,void*,void*) asm("_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE");
extern "C" __attribute__((weak)) void* stub_cbdn_36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_37(void*,void*,void*,void*,void*,void*) asm("_ZN24CCustomCarEnvMapPipeline37DuplicateCustomEnvMapPipeMaterialDataEPP28CustomEnvMapPipeMaterialData");
extern "C" __attribute__((weak)) void* stub_cbdn_37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cbdn_38(void*,void*,void*,void*,void*,void*) asm("_ZN24RxOpenGLMeshInstanceData10DrawStoredEv");
extern "C" __attribute__((weak)) void* stub_cbdn_38(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_msys batch (not yet reversed).

// Weak externals for stub_pinfo batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pinfo_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones17PoliceAbandonCarsEv");
extern "C" __attribute__((weak)) void* stub_pinfo_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones8NoPoliceEv");
extern "C" __attribute__((weak)) void* stub_pinfo_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_2(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic15TimeOfLastEventE");
extern "C" __attribute__((weak)) void* stub_pinfo_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_3(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic27bPlayersCanBeInSeparateCarsE");
extern "C" __attribute__((weak)) void* stub_pinfo_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_4(void*,void*,void*,void*,void*,void*) asm("_ZN11CMenuSystem16num_menus_in_useE");
extern "C" __attribute__((weak)) void* stub_pinfo_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_6(void*,void*,void*,void*,void*,void*) asm("_ZN16CPlayerCrossHair6UpdateEiP4CPad");
extern "C" __attribute__((weak)) void* stub_pinfo_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_7(void*,void*,void*,void*,void*,void*) asm("_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed");
extern "C" __attribute__((weak)) void* stub_pinfo_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_8(void*,void*,void*,void*,void*,void*) asm("_ZN21CTaskSimpleHoldEntity15m_nPutDownTimerE");
extern "C" __attribute__((weak)) void* stub_pinfo_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pinfo_12(void*,void*,void*,void*,void*,void*) asm("_ZN7CDarkel18ResetOnPlayerDeathEv");
extern "C" __attribute__((weak)) void* stub_pinfo_12(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_rec batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_rec_0(void*,void*,void*,void*,void*,void*) asm("_ZN6CTimer33m_snPPPPreviousTimeInMillisecondsE");
extern "C" __attribute__((weak)) void* stub_rec_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rec_1(void*,void*,void*,void*,void*,void*) asm("_ZplRK7CMatrixS1_");
extern "C" __attribute__((weak)) void* stub_rec_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ccep batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ccep_0(void*,void*,void*,void*,void*,void*) asm("_Z24RpMaterialRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
extern "C" __attribute__((weak)) void* stub_ccep_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ccep_1(void*,void*,void*,void*,void*,void*) asm("_Z30RpMaterialRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
extern "C" __attribute__((weak)) void* stub_ccep_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ccep_2(void*,void*,void*,void*,void*,void*) asm("carLodLerp");
extern "C" __attribute__((weak)) void* stub_ccep_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ccep_3(void*,void*,void*,void*,void*,void*) asm("pDirect");
extern "C" __attribute__((weak)) void* stub_ccep_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fight_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fight__0(void*,void*,void*,void*,void*,void*) asm("CHAIN_COUNT_LIMIT");
extern "C" __attribute__((weak)) void* stub_fight__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fight__5(void*,void*,void*,void*,void*,void*) asm("_ZN6CGlass20BreakGlassPhysicallyE7CVectorf");
extern "C" __attribute__((weak)) void* stub_fight__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_evd_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_evd__1(void*,void*,void*,void*,void*,void*) asm("_ZN6CEventdlEPv");
extern "C" __attribute__((weak)) void* stub_evd__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_evd__5(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent7IsValidEP4CPed");
extern "C" __attribute__((weak)) void* stub_evd__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_hud_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_hud__0(void*,void*,void*,void*,void*,void*) asm("_Z12emu_GammaSeth");
extern "C" __attribute__((weak)) void* stub_hud__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__2(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts11bDisplayHudE");
extern "C" __attribute__((weak)) void* stub_hud__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__3(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts12MessageWidthE");
extern "C" __attribute__((weak)) void* stub_hud__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__4(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts13MessageCentreE");
extern "C" __attribute__((weak)) void* stub_hud__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__5(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts14bDrawCrossHairE");
extern "C" __attribute__((weak)) void* stub_hud__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__6(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts21bUseMessageFormattingE");
extern "C" __attribute__((weak)) void* stub_hud__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__7(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE");
extern "C" __attribute__((weak)) void* stub_hud__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__8(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts26bDrawOddJobTitleBeforeFadeE");
extern "C" __attribute__((weak)) void* stub_hud__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__9(void*,void*,void*,void*,void*,void*) asm("_ZN12CUserDisplay10OnscnTimerE");
extern "C" __attribute__((weak)) void* stub_hud__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__11(void*,void*,void*,void*,void*,void*) asm("_ZN15CWidgetHelpText10ClearQueueEb");
extern "C" __attribute__((weak)) void* stub_hud__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__12(void*,void*,void*,void*,void*,void*) asm("_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj");
extern "C" __attribute__((weak)) void* stub_hud__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__13(void*,void*,void*,void*,void*,void*) asm("_ZN15CWidgetHelpText7ProcessEv");
extern "C" __attribute__((weak)) void* stub_hud__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__14(void*,void*,void*,void*,void*,void*) asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
extern "C" __attribute__((weak)) void* stub_hud__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hud__15(void*,void*,void*,void*,void*,void*) asm("gbCineyCamProcessedOnFrame");
extern "C" __attribute__((weak)) void* stub_hud__15(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_msg_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_msg__0(void*,void*,void*,void*,void*,void*) asm("BigMessageInUse");
extern "C" __attribute__((weak)) void* stub_msg__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cloth_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cloth__0(void*,void*,void*,void*,void*,void*) asm("RpAtomicCreate");
extern "C" __attribute__((weak)) void* stub_cloth__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__1(void*,void*,void*,void*,void*,void*) asm("RpAtomicSetFrame");
extern "C" __attribute__((weak)) void* stub_cloth__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__2(void*,void*,void*,void*,void*,void*) asm("RpAtomicSetGeometry");
extern "C" __attribute__((weak)) void* stub_cloth__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__3(void*,void*,void*,void*,void*,void*) asm("RpClumpAddAtomic");
extern "C" __attribute__((weak)) void* stub_cloth__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__4(void*,void*,void*,void*,void*,void*) asm("RpClumpCreate");
extern "C" __attribute__((weak)) void* stub_cloth__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__5(void*,void*,void*,void*,void*,void*) asm("RpClumpForAllAtomics");
extern "C" __attribute__((weak)) void* stub_cloth__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__6(void*,void*,void*,void*,void*,void*) asm("RpGeometryCreate");
extern "C" __attribute__((weak)) void* stub_cloth__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__7(void*,void*,void*,void*,void*,void*) asm("RpGeometryDestroy");
extern "C" __attribute__((weak)) void* stub_cloth__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__8(void*,void*,void*,void*,void*,void*) asm("RpGeometryLock");
extern "C" __attribute__((weak)) void* stub_cloth__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__9(void*,void*,void*,void*,void*,void*) asm("RpGeometryTriangleSetMaterial");
extern "C" __attribute__((weak)) void* stub_cloth__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__10(void*,void*,void*,void*,void*,void*) asm("RpGeometryTriangleSetVertexIndices");
extern "C" __attribute__((weak)) void* stub_cloth__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__11(void*,void*,void*,void*,void*,void*) asm("RpGeometryUnlock");
extern "C" __attribute__((weak)) void* stub_cloth__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__12(void*,void*,void*,void*,void*,void*) asm("RpHAnimFrameSetHierarchy");
extern "C" __attribute__((weak)) void* stub_cloth__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__13(void*,void*,void*,void*,void*,void*) asm("RpHAnimHierarchyCreateFromHierarchy");
extern "C" __attribute__((weak)) void* stub_cloth__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__14(void*,void*,void*,void*,void*,void*) asm("RpHAnimIDGetIndex");
extern "C" __attribute__((weak)) void* stub_cloth__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__15(void*,void*,void*,void*,void*,void*) asm("RpMaterialCreate");
extern "C" __attribute__((weak)) void* stub_cloth__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__16(void*,void*,void*,void*,void*,void*) asm("RpMaterialDestroy");
extern "C" __attribute__((weak)) void* stub_cloth__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__17(void*,void*,void*,void*,void*,void*) asm("RpMaterialSetTexture");
extern "C" __attribute__((weak)) void* stub_cloth__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__18(void*,void*,void*,void*,void*,void*) asm("RpMorphTargetCalcBoundingSphere");
extern "C" __attribute__((weak)) void* stub_cloth__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__19(void*,void*,void*,void*,void*,void*) asm("RpSkinAtomicGetHAnimHierarchy");
extern "C" __attribute__((weak)) void* stub_cloth__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__20(void*,void*,void*,void*,void*,void*) asm("RpSkinAtomicSetType");
extern "C" __attribute__((weak)) void* stub_cloth__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__21(void*,void*,void*,void*,void*,void*) asm("RpSkinCreate");
extern "C" __attribute__((weak)) void* stub_cloth__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__22(void*,void*,void*,void*,void*,void*) asm("RpSkinGeometrySetSkin");
extern "C" __attribute__((weak)) void* stub_cloth__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__23(void*,void*,void*,void*,void*,void*) asm("RpSkinGetSkinToBoneMatrices");
extern "C" __attribute__((weak)) void* stub_cloth__23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__24(void*,void*,void*,void*,void*,void*) asm("RpSkinGetVertexBoneIndices");
extern "C" __attribute__((weak)) void* stub_cloth__24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__25(void*,void*,void*,void*,void*,void*) asm("RwFrameAddChild");
extern "C" __attribute__((weak)) void* stub_cloth__25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__26(void*,void*,void*,void*,void*,void*) asm("RwFrameCreate");
extern "C" __attribute__((weak)) void* stub_cloth__26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__27(void*,void*,void*,void*,void*,void*) asm("RwRasterCreate");
extern "C" __attribute__((weak)) void* stub_cloth__27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__28(void*,void*,void*,void*,void*,void*) asm("RwRasterLock");
extern "C" __attribute__((weak)) void* stub_cloth__28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__29(void*,void*,void*,void*,void*,void*) asm("RwRasterLockPalette");
extern "C" __attribute__((weak)) void* stub_cloth__29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__30(void*,void*,void*,void*,void*,void*) asm("RwRasterSetKeepCPU");
extern "C" __attribute__((weak)) void* stub_cloth__30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__31(void*,void*,void*,void*,void*,void*) asm("RwRasterUnlock");
extern "C" __attribute__((weak)) void* stub_cloth__31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__32(void*,void*,void*,void*,void*,void*) asm("RwRasterUnlockPalette");
extern "C" __attribute__((weak)) void* stub_cloth__32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__33(void*,void*,void*,void*,void*,void*) asm("RwTexDictionaryAddTexture");
extern "C" __attribute__((weak)) void* stub_cloth__33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__34(void*,void*,void*,void*,void*,void*) asm("RwTexDictionaryFindNamedTexture");
extern "C" __attribute__((weak)) void* stub_cloth__34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__35(void*,void*,void*,void*,void*,void*) asm("RwTexDictionaryForAllTextures");
extern "C" __attribute__((weak)) void* stub_cloth__35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__36(void*,void*,void*,void*,void*,void*) asm("RwTexDictionaryRemoveTexture");
extern "C" __attribute__((weak)) void* stub_cloth__36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__37(void*,void*,void*,void*,void*,void*) asm("RwTexDictionarySetCurrent");
extern "C" __attribute__((weak)) void* stub_cloth__37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__38(void*,void*,void*,void*,void*,void*) asm("RwTextureCreate");
extern "C" __attribute__((weak)) void* stub_cloth__38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__39(void*,void*,void*,void*,void*,void*) asm("RwTextureSetName");
extern "C" __attribute__((weak)) void* stub_cloth__39(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__40(void*,void*,void*,void*,void*,void*) asm("RwV3dNormalize");
extern "C" __attribute__((weak)) void* stub_cloth__40(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__53(void*,void*,void*,void*,void*,void*) asm("_ZN8COctTree12ShutdownPoolEv");
extern "C" __attribute__((weak)) void* stub_cloth__53(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__54(void*,void*,void*,void*,void*,void*) asm("_ZN8COctTree17FindNearestColourEhhh");
extern "C" __attribute__((weak)) void* stub_cloth__54(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__55(void*,void*,void*,void*,void*,void*) asm("_ZN8COctTree8InitPoolEPvi");
extern "C" __attribute__((weak)) void* stub_cloth__55(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__56(void*,void*,void*,void*,void*,void*) asm("clothesIDs");
extern "C" __attribute__((weak)) void* stub_cloth__56(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__57(void*,void*,void*,void*,void*,void*) asm("clothesTextureNames");
extern "C" __attribute__((weak)) void* stub_cloth__57(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__58(void*,void*,void*,void*,void*,void*) asm("faceTex");
extern "C" __attribute__((weak)) void* stub_cloth__58(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__59(void*,void*,void*,void*,void*,void*) asm("faceTxdName");
extern "C" __attribute__((weak)) void* stub_cloth__59(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__60(void*,void*,void*,void*,void*,void*) asm("fatFaceTex");
extern "C" __attribute__((weak)) void* stub_cloth__60(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__61(void*,void*,void*,void*,void*,void*) asm("fatLegsTex");
extern "C" __attribute__((weak)) void* stub_cloth__61(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__62(void*,void*,void*,void*,void*,void*) asm("fatTorsoTex");
extern "C" __attribute__((weak)) void* stub_cloth__62(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__63(void*,void*,void*,void*,void*,void*) asm("feetDffName");
extern "C" __attribute__((weak)) void* stub_cloth__63(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__64(void*,void*,void*,void*,void*,void*) asm("feetTxdName");
extern "C" __attribute__((weak)) void* stub_cloth__64(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__65(void*,void*,void*,void*,void*,void*) asm("handsDffName");
extern "C" __attribute__((weak)) void* stub_cloth__65(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__66(void*,void*,void*,void*,void*,void*) asm("headDffName");
extern "C" __attribute__((weak)) void* stub_cloth__66(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__67(void*,void*,void*,void*,void*,void*) asm("legsDffName");
extern "C" __attribute__((weak)) void* stub_cloth__67(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__68(void*,void*,void*,void*,void*,void*) asm("legsTex");
extern "C" __attribute__((weak)) void* stub_cloth__68(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__69(void*,void*,void*,void*,void*,void*) asm("legsTxdName");
extern "C" __attribute__((weak)) void* stub_cloth__69(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__70(void*,void*,void*,void*,void*,void*) asm("rippedLegsTex");
extern "C" __attribute__((weak)) void* stub_cloth__70(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__71(void*,void*,void*,void*,void*,void*) asm("rippedTorsoTex");
extern "C" __attribute__((weak)) void* stub_cloth__71(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__72(void*,void*,void*,void*,void*,void*) asm("torsoDffName");
extern "C" __attribute__((weak)) void* stub_cloth__72(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__73(void*,void*,void*,void*,void*,void*) asm("torsoTex");
extern "C" __attribute__((weak)) void* stub_cloth__73(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cloth__74(void*,void*,void*,void*,void*,void*) asm("torsoTxdName");
extern "C" __attribute__((weak)) void* stub_cloth__74(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_mmgr_ batch (not yet reversed).

// Weak externals for stub_mmgr_ batch (not yet reversed).

// Weak externals for stub_plant_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_plant__0(void*,void*,void*,void*,void*,void*) asm("_Z15TransformPointsP5RwV3diRK7CMatrixPKS_");
extern "C" __attribute__((weak)) void* stub_plant__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__1(void*,void*,void*,void*,void*,void*) asm("_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh");
extern "C" __attribute__((weak)) void* stub_plant__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__2(void*,void*,void*,void*,void*,void*) asm("_ZN12CPlantLocTri7ReleaseEv");
extern "C" __attribute__((weak)) void* stub_plant__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__3(void*,void*,void*,void*,void*,void*) asm("_ZN14CGrassRenderer18SetCurrentScanCodeEt");
extern "C" __attribute__((weak)) void* stub_plant__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__4(void*,void*,void*,void*,void*,void*) asm("_ZN14CGrassRenderer18SetGlobalCameraPosERK7CVector");
extern "C" __attribute__((weak)) void* stub_plant__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__5(void*,void*,void*,void*,void*,void*) asm("_ZN14CGrassRenderer20SetGlobalWindBendingEf");
extern "C" __attribute__((weak)) void* stub_plant__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__6(void*,void*,void*,void*,void*,void*) asm("_ZN17CPlantColEntEntry12ReleaseEntryEv");
extern "C" __attribute__((weak)) void* stub_plant__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plant__7(void*,void*,void*,void*,void*,void*) asm("_ZN17CPlantColEntEntry8AddEntryEP7CEntity");
extern "C" __attribute__((weak)) void* stub_plant__7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ee_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ee__0(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers15PlaceMarkerConeEyR7CVectorfhhhhtfsh");
extern "C" __attribute__((weak)) void* stub_ee__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ee__7(void*,void*,void*,void*,void*,void*) asm("_ZN13CQuadTreeNode14GetAllMatchingERK5CRectR18CPtrListSingleLink");
extern "C" __attribute__((weak)) void* stub_ee__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ee__8(void*,void*,void*,void*,void*,void*) asm("_ZN13CQuadTreeNode14GetAllMatchingERK9CVector2DR18CPtrListSingleLink");
extern "C" __attribute__((weak)) void* stub_ee__8(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fxm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fxm__0(void*,void*,void*,void*,void*,void*) asm("_Z8OpenFilePKcS0_");
extern "C" __attribute__((weak)) void* stub_fxm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fxm__1(void*,void*,void*,void*,void*,void*) asm("_Z8ReadLineyPci");
extern "C" __attribute__((weak)) void* stub_fxm__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fxm__2(void*,void*,void*,void*,void*,void*) asm("_Z9CloseFiley");
extern "C" __attribute__((weak)) void* stub_fxm__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fxm__10(void*,void*,void*,void*,void*,void*) asm("_ZN14FxEmitterPrt_cnaEm");
extern "C" __attribute__((weak)) void* stub_fxm__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fxm__17(void*,void*,void*,void*,void*,void*) asm("_ZN15FxFrustumInfo_cC1Ev");
extern "C" __attribute__((weak)) void* stub_fxm__17(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pam_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pam__0(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedAttractor11RegisterPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_pam__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pam__1(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedAttractor16BroadcastArrivalEP4CPed");
extern "C" __attribute__((weak)) void* stub_pam__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pam__2(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff");
extern "C" __attribute__((weak)) void* stub_pam__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pam__3(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedAttractornwEm");
extern "C" __attribute__((weak)) void* stub_pam__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pam__6(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools20ms_pPedAttractorPoolE");
extern "C" __attribute__((weak)) void* stub_pam__6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_heli_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_heli__0(void*,void*,void*,void*,void*,void*) asm("_Z22FireOneInstantHitRoundP7CVectorS0_i");
extern "C" __attribute__((weak)) void* stub_heli__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_heli__1(void*,void*,void*,void*,void*,void*) asm("_ZN14CWindModifiers11RegisterOneE7CVectorif");
extern "C" __attribute__((weak)) void* stub_heli__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_heli__2(void*,void*,void*,void*,void*,void*) asm("_ZN18CTaskComplexWanderC1Eihbf");
extern "C" __attribute__((weak)) void* stub_heli__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_heli__3(void*,void*,void*,void*,void*,void*) asm("_ZN23CTaskComplexUseSwatRopeC1EiP5CHeli");
extern "C" __attribute__((weak)) void* stub_heli__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_heli__4(void*,void*,void*,void*,void*,void*) asm("_ZN6CRopes12RegisterRopeEmj7CVectorbhbP9CPhysicali");
extern "C" __attribute__((weak)) void* stub_heli__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_heli__6(void*,void*,void*,void*,void*,void*) asm("gVehicleDistanceFromCamera");
extern "C" __attribute__((weak)) void* stub_heli__6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_plane_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_plane__0(void*,void*,void*,void*,void*,void*) asm("_ZN14CDamageManager13SetDoorStatusEij");
extern "C" __attribute__((weak)) void* stub_plane__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plane__1(void*,void*,void*,void*,void*,void*) asm("_ZN14CDamageManager22SetAeroplaneCompStatusEij");
extern "C" __attribute__((weak)) void* stub_plane__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plane__2(void*,void*,void*,void*,void*,void*) asm("_ZN14CDamageManager23ProgressAeroplaneDamageEh");
extern "C" __attribute__((weak)) void* stub_plane__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_plane__4(void*,void*,void*,void*,void*,void*) asm("_ZNK14CDamageManager22GetAeroplaneCompStatusEi");
extern "C" __attribute__((weak)) void* stub_plane__4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ms_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ms__0(void*,void*,void*,void*,void*,void*) asm("IsDownloadBack");
extern "C" __attribute__((weak)) void* stub_ms__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ug_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ug__0(void*,void*,void*,void*,void*,void*) asm("ARM_IK_AIM_BLEND_TIME");
extern "C" __attribute__((weak)) void* stub_ug__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__1(void*,void*,void*,void*,void*,void*) asm("ARM_IK_AIM_RATE");
extern "C" __attribute__((weak)) void* stub_ug__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__2(void*,void*,void*,void*,void*,void*) asm("USE_GUN_REQ_PISTOL_WHIP_ANGLE_TAN");
extern "C" __attribute__((weak)) void* stub_ug__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__3(void*,void*,void*,void*,void*,void*) asm("USE_GUN_REQ_PISTOL_WHIP_RANGE");
extern "C" __attribute__((weak)) void* stub_ug__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__4(void*,void*,void*,void*,void*,void*) asm("UseDataFence");
extern "C" __attribute__((weak)) void* stub_ug__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__5(void*,void*,void*,void*,void*,void*) asm("_Z12AddDataFencev");
extern "C" __attribute__((weak)) void* stub_ug__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__6(void*,void*,void*,void*,void*,void*) asm("_Z14GettPoolObjRefP7CObject");
extern "C" __attribute__((weak)) void* stub_ug__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__7(void*,void*,void*,void*,void*,void*) asm("_Z14GettPoolPedRefP4CPed");
extern "C" __attribute__((weak)) void* stub_ug__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__8(void*,void*,void*,void*,void*,void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
extern "C" __attribute__((weak)) void* stub_ug__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__9(void*,void*,void*,void*,void*,void*) asm("_Z19ClassSerializeErrorii");
extern "C" __attribute__((weak)) void* stub_ug__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__10(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleDuck13ForceStopMoveEv");
extern "C" __attribute__((weak)) void* stub_ug__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__11(void*,void*,void*,void*,void*,void*) asm("_ZN16CTaskSimpleFight12m_aHitOffsetE");
extern "C" __attribute__((weak)) void* stub_ug__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__12(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
extern "C" __attribute__((weak)) void* stub_ug__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__13(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
extern "C" __attribute__((weak)) void* stub_ug__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__14(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
extern "C" __attribute__((weak)) void* stub_ug__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__15(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c14IsFacingTargetEP4CPedi");
extern "C" __attribute__((weak)) void* stub_ug__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ug__16(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif");
extern "C" __attribute__((weak)) void* stub_ug__16(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_txd_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_txd__0(void*,void*,void*,void*,void*,void*) asm("_Z24RwTextureSetReadCallBackPFP9RwTexturePKcS2_E");
extern "C" __attribute__((weak)) void* stub_txd__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_txd__1(void*,void*,void*,void*,void*,void*) asm("_Z28RwTexDictionaryRemoveTextureP9RwTexture");
extern "C" __attribute__((weak)) void* stub_txd__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_txd__2(void*,void*,void*,void*,void*,void*) asm("_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_");
extern "C" __attribute__((weak)) void* stub_txd__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_txd__3(void*,void*,void*,void*,void*,void*) asm("_Z29RwTexDictionaryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
extern "C" __attribute__((weak)) void* stub_txd__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_txd__4(void*,void*,void*,void*,void*,void*) asm("_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc");
extern "C" __attribute__((weak)) void* stub_txd__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_txd__5(void*,void*,void*,void*,void*,void*) asm("_ZN22TextureDatabaseRuntime10registeredE");
extern "C" __attribute__((weak)) void* stub_txd__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_txd__6(void*,void*,void*,void*,void*,void*) asm("_ZN22TextureDatabaseRuntime13curParentNameE");
extern "C" __attribute__((weak)) void* stub_txd__6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_carai_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_carai__0(void*,void*,void*,void*,void*,void*) asm("_ZN19CTaskSimpleCarDriveC1EP8CVehiclePvb");
extern "C" __attribute__((weak)) void* stub_carai__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_carai__2(void*,void*,void*,void*,void*,void*) asm("_ZN20CTaskComplexSequence8ContainsEi");
extern "C" __attribute__((weak)) void* stub_carai__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_carai__5(void*,void*,void*,void*,void*,void*) asm("_ZN32CTaskComplexMedicTreatInjuredPedC1EP8CVehicleP4CPedb");
extern "C" __attribute__((weak)) void* stub_carai__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_carai__6(void*,void*,void*,void*,void*,void*) asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortfi");
extern "C" __attribute__((weak)) void* stub_carai__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_carai__7(void*,void*,void*,void*,void*,void*) asm("_ZN4CPed17GiveDelayedWeaponEij");
extern "C" __attribute__((weak)) void* stub_carai__7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aesc_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aesc__1(void*,void*,void*,void*,void*,void*) asm("_ZN15CAEAudioChannel12SetFrequencyEj");
extern "C" __attribute__((weak)) void* stub_aesc__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__2(void*,void*,void*,void*,void*,void*) asm("_ZN15CAEAudioChannel12UpdateStatusEv");
extern "C" __attribute__((weak)) void* stub_aesc__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__3(void*,void*,void*,void*,void*,void*) asm("_ZN15CAEAudioChannel15IsBufferPlayingEv");
extern "C" __attribute__((weak)) void* stub_aesc__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__4(void*,void*,void*,void*,void*,void*) asm("_ZN15CAEAudioChannel20SetOriginalFrequencyEj");
extern "C" __attribute__((weak)) void* stub_aesc__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__5(void*,void*,void*,void*,void*,void*) asm("_ZN15CAEAudioChannelC2Etjt");
extern "C" __attribute__((weak)) void* stub_aesc__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__6(void*,void*,void*,void*,void*,void*) asm("_ZN15CAEAudioChannelD2Ev");
extern "C" __attribute__((weak)) void* stub_aesc__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__12(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource11QueueBufferEP9OALBuffer");
extern "C" __attribute__((weak)) void* stub_aesc__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__13(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource12ObtainSourceEv");
extern "C" __attribute__((weak)) void* stub_aesc__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__14(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource14UnqueueBuffersEv");
extern "C" __attribute__((weak)) void* stub_aesc__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__15(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource4PlayEv");
extern "C" __attribute__((weak)) void* stub_aesc__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__16(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource5PauseEv");
extern "C" __attribute__((weak)) void* stub_aesc__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__17(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource9SetStreamEv");
extern "C" __attribute__((weak)) void* stub_aesc__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__18(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSource9SetVolumeEf");
extern "C" __attribute__((weak)) void* stub_aesc__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__19(void*,void*,void*,void*,void*,void*) asm("_ZN9OALSourceC1Ev");
extern "C" __attribute__((weak)) void* stub_aesc__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__20(void*,void*,void*,void*,void*,void*) asm("alGetSourcei");
extern "C" __attribute__((weak)) void* stub_aesc__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__21(void*,void*,void*,void*,void*,void*) asm("alSourceStop");
extern "C" __attribute__((weak)) void* stub_aesc__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__22(void*,void*,void*,void*,void*,void*) asm("alSourcei");
extern "C" __attribute__((weak)) void* stub_aesc__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aesc__23(void*,void*,void*,void*,void*,void*) asm("wasPlaylistPlaying");
extern "C" __attribute__((weak)) void* stub_aesc__23(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_im_ batch (not yet reversed).

// Weak externals for stub_fnr_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fnr__0(void*,void*,void*,void*,void*,void*) asm("EmptyNodeAddress");
extern "C" __attribute__((weak)) void* stub_fnr__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fnr__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CNodeRoutedlEPv");
extern "C" __attribute__((weak)) void* stub_fnr__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fnr__2(void*,void*,void*,void*,void*,void*) asm("_ZN10CNodeRoutenwEm");
extern "C" __attribute__((weak)) void* stub_fnr__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fnr__3(void*,void*,void*,void*,void*,void*) asm("_ZN11CPointRoutedlEPv");
extern "C" __attribute__((weak)) void* stub_fnr__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fnr__4(void*,void*,void*,void*,void*,void*) asm("_ZN11CPointRoutenwEm");
extern "C" __attribute__((weak)) void* stub_fnr__4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pgm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pgm__0(void*,void*,void*,void*,void*,void*) asm("MI_GANG_DRINK");
extern "C" __attribute__((weak)) void* stub_pgm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pgm__1(void*,void*,void*,void*,void*,void*) asm("MI_GANG_SMOKE");
extern "C" __attribute__((weak)) void* stub_pgm__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_boat_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_boat__0(void*,void*,void*,void*,void*,void*) asm("_Z21GetBoatAtomicObjectCBP8RwObjectPv");
extern "C" __attribute__((weak)) void* stub_boat__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__1(void*,void*,void*,void*,void*,void*) asm("_Z37FindPlayerCentreOfWorld_NoSniperShifti");
extern "C" __attribute__((weak)) void* stub_boat__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__2(void*,void*,void*,void*,void*,void*) asm("_ZN6CPlane20PLANE_MAX_PROP_SPEEDE");
extern "C" __attribute__((weak)) void* stub_boat__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__3(void*,void*,void*,void*,void*,void*) asm("_ZN6CPlane20PLANE_MIN_PROP_SPEEDE");
extern "C" __attribute__((weak)) void* stub_boat__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__4(void*,void*,void*,void*,void*,void*) asm("_ZN6CPlane20PLANE_ROC_PROP_SPEEDE");
extern "C" __attribute__((weak)) void* stub_boat__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__5(void*,void*,void*,void*,void*,void*) asm("_ZN6CPlane20PLANE_STD_PROP_SPEEDE");
extern "C" __attribute__((weak)) void* stub_boat__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__6(void*,void*,void*,void*,void*,void*) asm("fRangeMult");
extern "C" __attribute__((weak)) void* stub_boat__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__7(void*,void*,void*,void*,void*,void*) asm("fShapeLength");
extern "C" __attribute__((weak)) void* stub_boat__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__8(void*,void*,void*,void*,void*,void*) asm("fShapeTime");
extern "C" __attribute__((weak)) void* stub_boat__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_boat__9(void*,void*,void*,void*,void*,void*) asm("fTimeMult");
extern "C" __attribute__((weak)) void* stub_boat__9(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_dm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_dm__0(void*,void*,void*,void*,void*,void*) asm("G_aComponentDamage");
extern "C" __attribute__((weak)) void* stub_dm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_kcs_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_kcs__0(void*,void*,void*,void*,void*,void*) asm("_Z19LIB_PointerGetWheeli");
extern "C" __attribute__((weak)) void* stub_kcs__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kcs__1(void*,void*,void*,void*,void*,void*) asm("_ZN12CHIDKeyboard14ReplaceMappingE10HIDMapping13OSKeyboardKeyb12MouseButtons");
extern "C" __attribute__((weak)) void* stub_kcs__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kcs__2(void*,void*,void*,void*,void*,void*) asm("_ZN12CHIDKeyboard16GetMappingStringE10HIDMappingb");
extern "C" __attribute__((weak)) void* stub_kcs__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kcs__3(void*,void*,void*,void*,void*,void*) asm("_ZN12CHIDKeyboard16GetMappingStringE13OSKeyboardKey");
extern "C" __attribute__((weak)) void* stub_kcs__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kcs__4(void*,void*,void*,void*,void*,void*) asm("_ZN12CHIDKeyboard18SaveMappingsToDiskEv");
extern "C" __attribute__((weak)) void* stub_kcs__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kcs__5(void*,void*,void*,void*,void*,void*) asm("_ZN12CHIDKeyboard22RestoreDefaultMappingsEv");
extern "C" __attribute__((weak)) void* stub_kcs__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fire_ batch (not yet reversed).

// Weak externals for stub_zones_ batch (not yet reversed).

// Weak externals for stub_pa_ batch (not yet reversed).

// Weak externals for stub_ik_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ik__0(void*,void*,void*,void*,void*,void*) asm("_Z22RtQuatTransformVectorsP5RwV3dPKS_iPK6RtQuat");
extern "C" __attribute__((weak)) void* stub_ik__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__1(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c10CalcWldMatEP11RwMatrixTag");
extern "C" __attribute__((weak)) void* stub_ik__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__2(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c13BlendKeyframeEf");
extern "C" __attribute__((weak)) void* stub_ik__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__3(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c16GetIdFromBoneTagEi");
extern "C" __attribute__((weak)) void* stub_ik__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__4(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c18ClampLimitsCurrentEhhh");
extern "C" __attribute__((weak)) void* stub_ik__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__5(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c18ClampLimitsDefaultEhhh");
extern "C" __attribute__((weak)) void* stub_ik__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__6(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c4InitEiP23RpHAnimBlendInterpFrame");
extern "C" __attribute__((weak)) void* stub_ik__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__7(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c5LimitEf");
extern "C" __attribute__((weak)) void* stub_ik__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__8(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c8AddChildEPS_");
extern "C" __attribute__((weak)) void* stub_ik__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__9(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c8GetSpeedEv");
extern "C" __attribute__((weak)) void* stub_ik__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__10(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c8SetSpeedEf");
extern "C" __attribute__((weak)) void* stub_ik__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__11(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c9GetLimitsEiPfS0_");
extern "C" __attribute__((weak)) void* stub_ik__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__12(void*,void*,void*,void*,void*,void*) asm("_ZN10BoneNode_c9SetLimitsEiff");
extern "C" __attribute__((weak)) void* stub_ik__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__14(void*,void*,void*,void*,void*,void*) asm("_ZN17BoneNodeManager_c12ms_boneInfosE");
extern "C" __attribute__((weak)) void* stub_ik__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ik__16(void*,void*,void*,void*,void*,void*) asm("g_boneNodeMan");
extern "C" __attribute__((weak)) void* stub_ik__16(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pop_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pop__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CStreaming25ms_NextPedToLoadFromGroupE");
extern "C" __attribute__((weak)) void* stub_pop__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pop__1(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation10ms_nNumCopE");
extern "C" __attribute__((weak)) void* stub_pop__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pop__2(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation11ms_nNumGangE");
extern "C" __attribute__((weak)) void* stub_pop__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pop__3(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation14ms_nNumCivMaleE");
extern "C" __attribute__((weak)) void* stub_pop__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pop__4(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation14ms_nNumDealersE");
extern "C" __attribute__((weak)) void* stub_pop__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pop__5(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation16ms_nNumCivFemaleE");
extern "C" __attribute__((weak)) void* stub_pop__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ggs_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ggs__1(void*,void*,void*,void*,void*,void*) asm("GetRockstarID");
extern "C" __attribute__((weak)) void* stub_ggs__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__2(void*,void*,void*,void*,void*,void*) asm("IsMissionSave");
extern "C" __attribute__((weak)) void* stub_ggs__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__3(void*,void*,void*,void*,void*,void*) asm("JustLoadedDontFadeInYet");
extern "C" __attribute__((weak)) void* stub_ggs__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__6(void*,void*,void*,void*,void*,void*) asm("SkipBriefsClear");
extern "C" __attribute__((weak)) void* stub_ggs__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__7(void*,void*,void*,void*,void*,void*) asm("StillToFadeOut");
extern "C" __attribute__((weak)) void* stub_ggs__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__8(void*,void*,void*,void*,void*,void*) asm("TotalLoadSize");
extern "C" __attribute__((weak)) void* stub_ggs__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__9(void*,void*,void*,void*,void*,void*) asm("_Z10LoadBriefsv");
extern "C" __attribute__((weak)) void* stub_ggs__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__10(void*,void*,void*,void*,void*,void*) asm("_Z10SaveBriefsv");
extern "C" __attribute__((weak)) void* stub_ggs__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__11(void*,void*,void*,void*,void*,void*) asm("_Z11IsCloudSloti");
extern "C" __attribute__((weak)) void* stub_ggs__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__12(void*,void*,void*,void*,void*,void*) asm("_Z13ReadDataFencev");
extern "C" __attribute__((weak)) void* stub_ggs__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__13(void*,void*,void*,void*,void*,void*) asm("_Z15ResetFenceCountv");
extern "C" __attribute__((weak)) void* stub_ggs__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__14(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers17LoadUser3dMarkersEv");
extern "C" __attribute__((weak)) void* stub_ggs__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__15(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers17SaveUser3dMarkersEv");
extern "C" __attribute__((weak)) void* stub_ggs__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__18(void*,void*,void*,void*,void*,void*) asm("_ZN11CTagManager15UpdateNumTaggedEv");
extern "C" __attribute__((weak)) void* stub_ggs__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__19(void*,void*,void*,void*,void*,void*) asm("_ZN11CTagManager4LoadEv");
extern "C" __attribute__((weak)) void* stub_ggs__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__20(void*,void*,void*,void*,void*,void*) asm("_ZN11CTagManager4SaveEv");
extern "C" __attribute__((weak)) void* stub_ggs__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__21(void*,void*,void*,void*,void*,void*) asm("_ZN14CLoadingScreen8ShutdownEb");
extern "C" __attribute__((weak)) void* stub_ggs__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__22(void*,void*,void*,void*,void*,void*) asm("_ZN17CStuntJumpManager4LoadEv");
extern "C" __attribute__((weak)) void* stub_ggs__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__23(void*,void*,void*,void*,void*,void*) asm("_ZN17CStuntJumpManager4SaveEv");
extern "C" __attribute__((weak)) void* stub_ggs__23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__26(void*,void*,void*,void*,void*,void*) asm("_ZN29CSimpleVariablesSaveStructure7ExtractERj");
extern "C" __attribute__((weak)) void* stub_ggs__26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__27(void*,void*,void*,void*,void*,void*) asm("_ZN29CSimpleVariablesSaveStructure9ConstructEv");
extern "C" __attribute__((weak)) void* stub_ggs__27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__30(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools4LoadEv");
extern "C" __attribute__((weak)) void* stub_ggs__30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__31(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools4SaveEv");
extern "C" __attribute__((weak)) void* stub_ggs__31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__38(void*,void*,void*,void*,void*,void*) asm("_ZN9CGangWars16bTrainingMissionE");
extern "C" __attribute__((weak)) void* stub_ggs__38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ggs__39(void*,void*,void*,void*,void*,void*) asm("anytimeMissionScript");
extern "C" __attribute__((weak)) void* stub_ggs__39(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_climb_ batch (not yet reversed).

// Weak externals for stub_cd_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cd__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts14UpsideDownCarsE");
extern "C" __attribute__((weak)) void* stub_cd__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cd__1(void*,void*,void*,void*,void*,void*) asm("_ZN17CVehicleAnimGroup8GetGroupEi");
extern "C" __attribute__((weak)) void* stub_cd__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cd__4(void*,void*,void*,void*,void*,void*) asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");
extern "C" __attribute__((weak)) void* stub_cd__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cd__10(void*,void*,void*,void*,void*,void*) asm("aTestAnimList");
extern "C" __attribute__((weak)) void* stub_cd__10(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_kob_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_kob__0(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent15AffectsPedGroupEP9CPedGroup");
extern "C" __attribute__((weak)) void* stub_kob__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kob__1(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent15GetSourceEntityEv");
extern "C" __attribute__((weak)) void* stub_kob__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kob__2(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent17TakesPriorityOverERKS_");
extern "C" __attribute__((weak)) void* stub_kob__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kob__3(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent19HasEditableResponseEv");
extern "C" __attribute__((weak)) void* stub_kob__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kob__4(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent24DoInformVehicleOccupantsEP4CPed");
extern "C" __attribute__((weak)) void* stub_kob__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kob__5(void*,void*,void*,void*,void*,void*) asm("_ZNK6CEvent27CanBeInterruptedBySameEventEv");
extern "C" __attribute__((weak)) void* stub_kob__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_game_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_game__0(void*,void*,void*,void*,void*,void*) asm("_Z10CameraSizeP8RwCameraP6RwRectff");
extern "C" __attribute__((weak)) void* stub_game__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__1(void*,void*,void*,void*,void*,void*) asm("_Z12CameraCreateiii");
extern "C" __attribute__((weak)) void* stub_game__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__2(void*,void*,void*,void*,void*,void*) asm("_Z12CdStreamIniti");
extern "C" __attribute__((weak)) void* stub_game__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__3(void*,void*,void*,void*,void*,void*) asm("_Z12LightsCreateP7RpWorld");
extern "C" __attribute__((weak)) void* stub_game__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__4(void*,void*,void*,void*,void*,void*) asm("_Z13CameraDestroyP8RwCamera");
extern "C" __attribute__((weak)) void* stub_game__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__5(void*,void*,void*,void*,void*,void*) asm("_Z13LightsDestroyP7RpWorld");
extern "C" __attribute__((weak)) void* stub_game__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__6(void*,void*,void*,void*,void*,void*) asm("_Z13RpWorldCreateP6RwBBox");
extern "C" __attribute__((weak)) void* stub_game__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__7(void*,void*,void*,void*,void*,void*) asm("_Z14RpWorldDestroyP7RpWorld");
extern "C" __attribute__((weak)) void* stub_game__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__8(void*,void*,void*,void*,void*,void*) asm("_Z15CreateDebugFontv");
extern "C" __attribute__((weak)) void* stub_game__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__9(void*,void*,void*,void*,void*,void*) asm("_Z15ValidateVersionv");
extern "C" __attribute__((weak)) void* stub_game__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__10(void*,void*,void*,void*,void*,void*) asm("_Z16CdStreamShutdownv");
extern "C" __attribute__((weak)) void* stub_game__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__11(void*,void*,void*,void*,void*,void*) asm("_Z16DestroyDebugFontv");
extern "C" __attribute__((weak)) void* stub_game__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__12(void*,void*,void*,void*,void*,void*) asm("_Z16InitModelIndicesv");
extern "C" __attribute__((weak)) void* stub_game__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__13(void*,void*,void*,void*,void*,void*) asm("_Z16RpWorldAddCameraP7RpWorldP8RwCamera");
extern "C" __attribute__((weak)) void* stub_game__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__14(void*,void*,void*,void*,void*,void*) asm("_Z16TestModelIndicesv");
extern "C" __attribute__((weak)) void* stub_game__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__15(void*,void*,void*,void*,void*,void*) asm("_Z16TidyUpModelInfo2P7CEntityb");
extern "C" __attribute__((weak)) void* stub_game__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__16(void*,void*,void*,void*,void*,void*) asm("_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera");
extern "C" __attribute__((weak)) void* stub_game__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__17(void*,void*,void*,void*,void*,void*) asm("_Z20CdStreamRemoveImagesv");
extern "C" __attribute__((weak)) void* stub_game__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__18(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones4InitEv");
extern "C" __attribute__((weak)) void* stub_game__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__19(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__31(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle10InitialiseEb");
extern "C" __attribute__((weak)) void* stub_game__31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__32(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle14InitForRestartEv");
extern "C" __attribute__((weak)) void* stub_game__32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__33(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__34(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_game__34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__41(void*,void*,void*,void*,void*,void*) asm("_ZN11CTagManager18ShutdownForRestartEv");
extern "C" __attribute__((weak)) void* stub_game__41(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__42(void*,void*,void*,void*,void*,void*) asm("_ZN11CTagManager4InitEv");
extern "C" __attribute__((weak)) void* stub_game__42(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__43(void*,void*,void*,void*,void*,void*) asm("_ZN12CAnimManager14ms_aAnimationsE");
extern "C" __attribute__((weak)) void* stub_game__43(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__46(void*,void*,void*,void*,void*,void*) asm("_ZN12CUserDisplay4InitEv");
extern "C" __attribute__((weak)) void* stub_game__46(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__47(void*,void*,void*,void*,void*,void*) asm("_ZN12CUserDisplay7ProcessEv");
extern "C" __attribute__((weak)) void* stub_game__47(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__50(void*,void*,void*,void*,void*,void*) asm("_ZN13CLocalisation10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_game__50(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__54(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedAttractor8ms_tasksE");
extern "C" __attribute__((weak)) void* stub_game__54(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__55(void*,void*,void*,void*,void*,void*) asm("_ZN13CQuadTreeNode8InitPoolEv");
extern "C" __attribute__((weak)) void* stub_game__55(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__60(void*,void*,void*,void*,void*,void*) asm("_ZN14CConversations5ClearEv");
extern "C" __attribute__((weak)) void* stub_game__60(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__61(void*,void*,void*,void*,void*,void*) asm("_ZN14CConversations6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__61(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__62(void*,void*,void*,void*,void*,void*) asm("_ZN14CGrassRenderer10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_game__62(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__63(void*,void*,void*,void*,void*,void*) asm("_ZN14CGrassRenderer8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_game__63(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__67(void*,void*,void*,void*,void*,void*) asm("_ZN14CWindModifiers6NumberE");
extern "C" __attribute__((weak)) void* stub_game__67(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__69(void*,void*,void*,void*,void*,void*) asm("_ZN16CTaskSimpleFight16m_sStrikeColDataE");
extern "C" __attribute__((weak)) void* stub_game__69(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__70(void*,void*,void*,void*,void*,void*) asm("_ZN16CTaskSimpleFight17m_sStrikeColModelE");
extern "C" __attribute__((weak)) void* stub_game__70(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__71(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_game__71(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__72(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c4InitEv");
extern "C" __attribute__((weak)) void* stub_game__72(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__73(void*,void*,void*,void*,void*,void*) asm("_ZN16IKChainManager_c5ResetEv");
extern "C" __attribute__((weak)) void* stub_game__73(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__89(void*,void*,void*,void*,void*,void*) asm("_ZN19CGenericGameStorage10ms_bFailedE");
extern "C" __attribute__((weak)) void* stub_game__89(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__93(void*,void*,void*,void*,void*,void*) asm("_ZN22TextureDatabaseRuntime6loadedE");
extern "C" __attribute__((weak)) void* stub_game__93(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__105(void*,void*,void*,void*,void*,void*) asm("_ZN5CDraw15ms_fLODDistanceE");
extern "C" __attribute__((weak)) void* stub_game__105(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__110(void*,void*,void*,void*,void*,void*) asm("_ZN6CCover26m_ListOfProcessedBuildingsE");
extern "C" __attribute__((weak)) void* stub_game__110(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__111(void*,void*,void*,void*,void*,void*) asm("_ZN6CCover4InitEv");
extern "C" __attribute__((weak)) void* stub_game__111(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__112(void*,void*,void*,void*,void*,void*) asm("_ZN6CCover6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__112(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__115(void*,void*,void*,void*,void*,void*) asm("_ZN6CGlass4InitEv");
extern "C" __attribute__((weak)) void* stub_game__115(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__116(void*,void*,void*,void*,void*,void*) asm("_ZN6CGlass6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__116(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__118(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_game__118(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__119(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools8ShutDownEv");
extern "C" __attribute__((weak)) void* stub_game__119(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__122(void*,void*,void*,void*,void*,void*) asm("_ZN6CWorld19bDoingCarCollisionsE");
extern "C" __attribute__((weak)) void* stub_game__122(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__125(void*,void*,void*,void*,void*,void*) asm("_ZN7CClouds4InitEv");
extern "C" __attribute__((weak)) void* stub_game__125(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__126(void*,void*,void*,void*,void*,void*) asm("_ZN7CClouds6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__126(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__127(void*,void*,void*,void*,void*,void*) asm("_ZN7CClouds8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_game__127(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__130(void*,void*,void*,void*,void*,void*) asm("_ZN7CDarkel4InitEv");
extern "C" __attribute__((weak)) void* stub_game__130(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__131(void*,void*,void*,void*,void*,void*) asm("_ZN7CDarkel6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__131(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__139(void*,void*,void*,void*,void*,void*) asm("_ZN8CIniFile11LoadIniFileEv");
extern "C" __attribute__((weak)) void* stub_game__139(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__142(void*,void*,void*,void*,void*,void*) asm("_ZN8CVehicle24ms_forceVehicleLightsOffE");
extern "C" __attribute__((weak)) void* stub_game__142(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__143(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather4InitEv");
extern "C" __attribute__((weak)) void* stub_game__143(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__144(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather6UpdateEv");
extern "C" __attribute__((weak)) void* stub_game__144(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__147(void*,void*,void*,void*,void*,void*) asm("_ZN9CTheZones12ZonesVisitedE");
extern "C" __attribute__((weak)) void* stub_game__147(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__148(void*,void*,void*,void*,void*,void*) asm("gameTxdSlot");
extern "C" __attribute__((weak)) void* stub_game__148(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__149(void*,void*,void*,void*,void*,void*) asm("gbLARiots_NoPoliceCars");
extern "C" __attribute__((weak)) void* stub_game__149(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_game__150(void*,void*,void*,void*,void*,void*) asm("skipFirstMissionSave");
extern "C" __attribute__((weak)) void* stub_game__150(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_game_ batch (not yet reversed).

// Weak externals for stub_tm_ batch (not yet reversed).

// Weak externals for stub_shc_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_shc__0(void*,void*,void*,void*,void*,void*) asm("_Z13RwImageCreateiii");
extern "C" __attribute__((weak)) void* stub_shc__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__1(void*,void*,void*,void*,void*,void*) asm("_Z14RwCameraCreatev");
extern "C" __attribute__((weak)) void* stub_shc__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__2(void*,void*,void*,void*,void*,void*) asm("_Z15RwCameraDestroyP8RwCamera");
extern "C" __attribute__((weak)) void* stub_shc__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__3(void*,void*,void*,void*,void*,void*) asm("_Z15RwImageMakeMaskP7RwImage");
extern "C" __attribute__((weak)) void* stub_shc__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__4(void*,void*,void*,void*,void*,void*) asm("_Z18RwTextureSetRasterP9RwTextureP8RwRaster");
extern "C" __attribute__((weak)) void* stub_shc__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__5(void*,void*,void*,void*,void*,void*) asm("_Z20RwImageSetFromRasterP7RwImageP8RwRaster");
extern "C" __attribute__((weak)) void* stub_shc__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__6(void*,void*,void*,void*,void*,void*) asm("_Z21RwCameraSetProjectionP8RwCamera18RwCameraProjection");
extern "C" __attribute__((weak)) void* stub_shc__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__7(void*,void*,void*,void*,void*,void*) asm("_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d");
extern "C" __attribute__((weak)) void* stub_shc__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__8(void*,void*,void*,void*,void*,void*) asm("_Z21RwImageAllocatePixelsP7RwImage");
extern "C" __attribute__((weak)) void* stub_shc__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__9(void*,void*,void*,void*,void*,void*) asm("_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii");
extern "C" __attribute__((weak)) void* stub_shc__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_shc__10(void*,void*,void*,void*,void*,void*) asm("_Z25_rwObjectHasFrameSetFramePvP7RwFrame");
extern "C" __attribute__((weak)) void* stub_shc__10(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_sprite_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_sprite__0(void*,void*,void*,void*,void*,void*) asm("_Z19RwIm2DGetFarScreenZv");
extern "C" __attribute__((weak)) void* stub_sprite__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wht_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wht__2(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget14m_fElapsedTimeE");
extern "C" __attribute__((weak)) void* stub_wht__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pools_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pools__0(void*,void*,void*,void*,void*,void*) asm("DataFence");
extern "C" __attribute__((weak)) void* stub_pools__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pools__1(void*,void*,void*,void*,void*,void*) asm("DoingCheckpointLoad");
extern "C" __attribute__((weak)) void* stub_pools__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pools__13(void*,void*,void*,void*,void*,void*) asm("_ZN6CTrain20bDisableRandomTrainsE");
extern "C" __attribute__((weak)) void* stub_pools__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pools__14(void*,void*,void*,void*,void*,void*) asm("_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE");
extern "C" __attribute__((weak)) void* stub_pools__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pools__15(void*,void*,void*,void*,void*,void*) asm("currentSaveFenceCount");
extern "C" __attribute__((weak)) void* stub_pools__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pools__16(void*,void*,void*,void*,void*,void*) asm("loadingPed");
extern "C" __attribute__((weak)) void* stub_pools__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pools__17(void*,void*,void*,void*,void*,void*) asm("missionScript");
extern "C" __attribute__((weak)) void* stub_pools__17(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_3dm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_3dm__0(void*,void*,void*,void*,void*,void*) asm("_Z12RemoveRefsCBP8RpAtomicPv");
extern "C" __attribute__((weak)) void* stub_3dm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_3dm__1(void*,void*,void*,void*,void*,void*) asm("_Z17SetAmbientColoursP10RwRGBAReal");
extern "C" __attribute__((weak)) void* stub_3dm__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_3dm__2(void*,void*,void*,void*,void*,void*) asm("_Z21SetDirectionalColoursP10RwRGBAReal");
extern "C" __attribute__((weak)) void* stub_3dm__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_3dm__3(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects6ms_imfE");
extern "C" __attribute__((weak)) void* stub_3dm__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_duck_ batch (not yet reversed).

// Weak externals for stub_duck_ batch (not yet reversed).

// Weak externals for stub_ikm_ batch (not yet reversed).

// Weak externals for stub_wander_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wander__1(void*,void*,void*,void*,void*,void*) asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
extern "C" __attribute__((weak)) void* stub_wander__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wander__5(void*,void*,void*,void*,void*,void*) asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
extern "C" __attribute__((weak)) void* stub_wander__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_he_ batch (not yet reversed).

// Weak externals for stub_clouds_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_clouds__0(void*,void*,void*,void*,void*,void*) asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
extern "C" __attribute__((weak)) void* stub_clouds__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle18m_BelowHorizonGreyE");
extern "C" __attribute__((weak)) void* stub_clouds__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__2(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE");
extern "C" __attribute__((weak)) void* stub_clouds__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__5(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather12Foggyness_SFE");
extern "C" __attribute__((weak)) void* stub_clouds__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__6(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather13CloudCoverageE");
extern "C" __attribute__((weak)) void* stub_clouds__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__7(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather14ExtraSunnynessE");
extern "C" __attribute__((weak)) void* stub_clouds__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__8(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather7RainbowE");
extern "C" __attribute__((weak)) void* stub_clouds__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__9(void*,void*,void*,void*,void*,void*) asm("gpCloudTex");
extern "C" __attribute__((weak)) void* stub_clouds__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clouds__10(void*,void*,void*,void*,void*,void*) asm("gpMoonMask");
extern "C" __attribute__((weak)) void* stub_clouds__10(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cz_ batch (not yet reversed).

// Weak externals for stub_hidk_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_hidk__0(void*,void*,void*,void*,void*,void*) asm("_ZN4CHID14m_MappingPairsE");
extern "C" __attribute__((weak)) void* stub_hidk__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_hidk__1(void*,void*,void*,void*,void*,void*) asm("_ZN6CCheat15m_bShowMappingsE");
extern "C" __attribute__((weak)) void* stub_hidk__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl2_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wl2__0(void*,void*,void*,void*,void*,void*) asm("_Z15IsCheatMenuOpenv");
extern "C" __attribute__((weak)) void* stub_wl2__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl2__1(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget7m_fTimeE");
extern "C" __attribute__((weak)) void* stub_wl2__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cbp_ batch (not yet reversed).

// Weak externals for stub_tag_ batch (not yet reversed).

// Weak externals for stub_aec_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aec__0(void*,void*,void*,void*,void*,void*) asm("AESoundManager");
extern "C" __attribute__((weak)) void* stub_aec__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aec__1(void*,void*,void*,void*,void*,void*) asm("MI_BASKETBALL");
extern "C" __attribute__((weak)) void* stub_aec__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aec__2(void*,void*,void*,void*,void*,void*) asm("MI_IMY_GRAY_CRATE");
extern "C" __attribute__((weak)) void* stub_aec__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aec__3(void*,void*,void*,void*,void*,void*) asm("MI_PUNCHBAG");
extern "C" __attribute__((weak)) void* stub_aec__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aec__4(void*,void*,void*,void*,void*,void*) asm("_ZN15CAESoundManager51AreSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical");
extern "C" __attribute__((weak)) void* stub_aec__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aec__5(void*,void*,void*,void*,void*,void*) asm("gCollisionLookup");
extern "C" __attribute__((weak)) void* stub_aec__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aep_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aep__0(void*,void*,void*,void*,void*,void*) asm("_ZN15CAESoundManager30CancelSoundsOwnedByAudioEntityEP14CAEAudioEntityh");
extern "C" __attribute__((weak)) void* stub_aep__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aest_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aest__0(void*,void*,void*,void*,void*,void*) asm("_Z13OS_ThreadWaitPv");
extern "C" __attribute__((weak)) void* stub_aest__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__1(void*,void*,void*,void*,void*,void*) asm("_Z14IsRemovedTracki");
extern "C" __attribute__((weak)) void* stub_aest__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__2(void*,void*,void*,void*,void*,void*) asm("_Z14OS_MutexDeletePv");
extern "C" __attribute__((weak)) void* stub_aest__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__3(void*,void*,void*,void*,void*,void*) asm("_Z14OS_ThreadClosePv");
extern "C" __attribute__((weak)) void* stub_aest__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__4(void*,void*,void*,void*,void*,void*) asm("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority");
extern "C" __attribute__((weak)) void* stub_aest__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__5(void*,void*,void*,void*,void*,void*) asm("_Z16OS_SemaphorePostPv");
extern "C" __attribute__((weak)) void* stub_aest__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__6(void*,void*,void*,void*,void*,void*) asm("_Z16OS_SemaphoreWaitPv");
extern "C" __attribute__((weak)) void* stub_aest__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__7(void*,void*,void*,void*,void*,void*) asm("_Z18OS_SemaphoreCreatev");
extern "C" __attribute__((weak)) void* stub_aest__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__8(void*,void*,void*,void*,void*,void*) asm("_Z18OS_SemaphoreDeletePv");
extern "C" __attribute__((weak)) void* stub_aest__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__9(void*,void*,void*,void*,void*,void*) asm("_ZN13CAEMP3Decoder10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_aest__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aest__10(void*,void*,void*,void*,void*,void*) asm("_ZN13CAEMP3DecoderC1EP13CAEDataStreamb");
extern "C" __attribute__((weak)) void* stub_aest__10(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_tc_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_tc__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CColourSet11InterpolateEPS_S0_ffb");
extern "C" __attribute__((weak)) void* stub_tc__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tc__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CColourSetC1Eii");
extern "C" __attribute__((weak)) void* stub_tc__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tc__3(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather12InTunnelnessE");
extern "C" __attribute__((weak)) void* stub_tc__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tc__4(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather17bScriptsForceRainE");
extern "C" __attribute__((weak)) void* stub_tc__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tc__5(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather18InterpolationValueE");
extern "C" __attribute__((weak)) void* stub_tc__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_ batch (not yet reversed).

// Weak externals for stub_wr_ batch (not yet reversed).

// Weak externals for stub_fpr_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fpr__1(void*,void*,void*,void*,void*,void*) asm("_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv");
extern "C" __attribute__((weak)) void* stub_fpr__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aop_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aop__0(void*,void*,void*,void*,void*,void*) asm("_ZL14g_PedIkDiffDot");
extern "C" __attribute__((weak)) void* stub_aop__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aop__2(void*,void*,void*,void*,void*,void*) asm("_ZN29CPedPotentialCollisionScanner20ms_fPedAvoidDistanceE");
extern "C" __attribute__((weak)) void* stub_aop__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_jp_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_jp__0(void*,void*,void*,void*,void*,void*) asm("JETPACK_POS_OFFSET");
extern "C" __attribute__((weak)) void* stub_jp__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_jp__1(void*,void*,void*,void*,void*,void*) asm("JETPACK_ROT_AXIS");
extern "C" __attribute__((weak)) void* stub_jp__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_jp__2(void*,void*,void*,void*,void*,void*) asm("_ZN23CTaskSimplePlayerOnFoot19ProcessPlayerWeaponEP10CPlayerPed");
extern "C" __attribute__((weak)) void* stub_jp__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wpi_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wpi__0(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud13m_ItemToFlashE");
extern "C" __attribute__((weak)) void* stub_wpi__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpi__1(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud7SpritesE");
extern "C" __attribute__((weak)) void* stub_wpi__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wpi__2(void*,void*,void*,void*,void*,void*) asm("_ZN5CFont18UsingEFIGSLanguageE");
extern "C" __attribute__((weak)) void* stub_wpi__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ev_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ev__0(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools13ms_pEventPoolE");
extern "C" __attribute__((weak)) void* stub_ev__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_dk_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_dk__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation23m_AllRandomPedsThisTypeE");
extern "C" __attribute__((weak)) void* stub_dk__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_dk__1(void*,void*,void*,void*,void*,void*) asm("_ZN6CStats20PedsKilledOfThisTypeE");
extern "C" __attribute__((weak)) void* stub_dk__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aescr_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aescr__1(void*,void*,void*,void*,void*,void*) asm("_ZN15CAESoundManager43CancelSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity");
extern "C" __attribute__((weak)) void* stub_aescr__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aescr__2(void*,void*,void*,void*,void*,void*) asm("_ZN15CAESoundManager54CancelSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical");
extern "C" __attribute__((weak)) void* stub_aescr__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ls_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ls__0(void*,void*,void*,void*,void*,void*) asm("_Z18RsCameraShowRasterP8RwCamera");
extern "C" __attribute__((weak)) void* stub_ls__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ls__1(void*,void*,void*,void*,void*,void*) asm("_Z23emu_DropAltRenderTargetv");
extern "C" __attribute__((weak)) void* stub_ls__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ls__2(void*,void*,void*,void*,void*,void*) asm("_Z7RsTimerv");
extern "C" __attribute__((weak)) void* stub_ls__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ls_ batch (not yet reversed).

// Weak externals for stub_swim_ batch (not yet reversed).

// Weak externals for stub_bn_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_bn__0(void*,void*,void*,void*,void*,void*) asm("_Z21RtQuatSetupSlerpCacheP6RtQuatS0_P16RtQuatSlerpCache");
extern "C" __attribute__((weak)) void* stub_bn__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gl_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gl__3(void*,void*,void*,void*,void*,void*) asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
extern "C" __attribute__((weak)) void* stub_gl__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aew_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aew__1(void*,void*,void*,void*,void*,void*) asm("gfWeaponPlaneFrequencyVariations");
extern "C" __attribute__((weak)) void* stub_aew__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_loc_ batch (not yet reversed).

// Weak externals for stub_qt_ batch (not yet reversed).

// Weak externals for stub_fagu_ batch (not yet reversed).

// Weak externals for stub_wrc_ batch (not yet reversed).

// Weak externals for stub_lc_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_lc__0(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSimpleDieC1E12AssocGroupId11AnimationIdff");
extern "C" __attribute__((weak)) void* stub_lc__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_lc__5(void*,void*,void*,void*,void*,void*) asm("_ZN31CTaskComplexCarSlowBeDraggedOutC1EP8CVehicleib");
extern "C" __attribute__((weak)) void* stub_lc__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cd2_ batch (not yet reversed).

// Weak externals for stub_gdb_ batch (not yet reversed).

// Weak externals for stub_ec_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ec__0(void*,void*,void*,void*,void*,void*) asm("Pads");
extern "C" __attribute__((weak)) void* stub_ec__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__1(void*,void*,void*,void*,void*,void*) asm("_ZL14MOVEMENT_RATES");
extern "C" __attribute__((weak)) void* stub_ec__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__3(void*,void*,void*,void*,void*,void*) asm("_ZN10CPlayerPed39bHasDisplayedPlayerQuitEnterCarHelpTextE");
extern "C" __attribute__((weak)) void* stub_ec__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__4(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit26ms_fMaxSpeed_CanDragPedOutE");
extern "C" __attribute__((weak)) void* stub_ec__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__5(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit32ms_fMaxSpeed_PlayerCanDragPedOutE");
extern "C" __attribute__((weak)) void* stub_ec__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__16(void*,void*,void*,void*,void*,void*) asm("_ZN36CTaskComplexGoToCarDoorAndStandStill15ms_iMaxSeekTimeE");
extern "C" __attribute__((weak)) void* stub_ec__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__17(void*,void*,void*,void*,void*,void*) asm("_ZN36CTaskComplexGoToCarDoorAndStandStill16ms_fTargetRadiusE");
extern "C" __attribute__((weak)) void* stub_ec__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__18(void*,void*,void*,void*,void*,void*) asm("_ZN36CTaskComplexGoToCarDoorAndStandStill19ms_fMaxSeekDistanceE");
extern "C" __attribute__((weak)) void* stub_ec__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__19(void*,void*,void*,void*,void*,void*) asm("_ZN36CTaskComplexGoToCarDoorAndStandStill20ms_fSlowDownDistanceE");
extern "C" __attribute__((weak)) void* stub_ec__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__20(void*,void*,void*,void*,void*,void*) asm("_ZN36CTaskComplexGoToCarDoorAndStandStillC1EP8CVehicleibifffi");
extern "C" __attribute__((weak)) void* stub_ec__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ec__23(void*,void*,void*,void*,void*,void*) asm("_ZNK5CTask5CloneEv");
extern "C" __attribute__((weak)) void* stub_ec__23(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ae2_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ae2__0(void*,void*,void*,void*,void*,void*) asm("_ZN32CObjectPotentialCollisionScanner23ms_fObjectAvoidDistanceE");
extern "C" __attribute__((weak)) void* stub_ae2__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gls_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gls__0(void*,void*,void*,void*,void*,void*) asm("_ZN17CFallingGlassPane6RenderEv");
extern "C" __attribute__((weak)) void* stub_gls__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_gls__1(void*,void*,void*,void*,void*,void*) asm("_ZN17CFallingGlassPane6UpdateEv");
extern "C" __attribute__((weak)) void* stub_gls__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gls_ batch (not yet reversed).

// Weak externals for stub_mp3_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_mp3__0(void*,void*,void*,void*,void*,void*) asm("_Z13AddLoaderTaskP8LoadTask");
extern "C" __attribute__((weak)) void* stub_mp3__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3__1(void*,void*,void*,void*,void*,void*) asm("_Z17BankLoadingThreadPv");
extern "C" __attribute__((weak)) void* stub_mp3__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3__8(void*,void*,void*,void*,void*,void*) asm("_ZN7ZIPFileD1Ev");
extern "C" __attribute__((weak)) void* stub_mp3__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3__9(void*,void*,void*,void*,void*,void*) asm("trashMutex");
extern "C" __attribute__((weak)) void* stub_mp3__9(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_oal_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_oal__2(void*,void*,void*,void*,void*,void*) asm("alDeleteSources");
extern "C" __attribute__((weak)) void* stub_oal__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_oal__3(void*,void*,void*,void*,void*,void*) asm("alGenSources");
extern "C" __attribute__((weak)) void* stub_oal__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_oal__4(void*,void*,void*,void*,void*,void*) asm("alSourcePause");
extern "C" __attribute__((weak)) void* stub_oal__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_oal__5(void*,void*,void*,void*,void*,void*) asm("alSourcePlay");
extern "C" __attribute__((weak)) void* stub_oal__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_oal__6(void*,void*,void*,void*,void*,void*) asm("alSourceQueueBuffers");
extern "C" __attribute__((weak)) void* stub_oal__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_oal__7(void*,void*,void*,void*,void*,void*) asm("alSourceUnqueueBuffers");
extern "C" __attribute__((weak)) void* stub_oal__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_oal__8(void*,void*,void*,void*,void*,void*) asm("alSourcef");
extern "C" __attribute__((weak)) void* stub_oal__8(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_oal_ batch (not yet reversed).

// Weak externals for stub_seq_ batch (not yet reversed).

// Weak externals for stub_ps_ batch (not yet reversed).

// Weak externals for stub_bug_ batch (not yet reversed).

// Weak externals for stub_med_ batch (not yet reversed).

// Weak externals for stub_tr_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_tr__0(void*,void*,void*,void*,void*,void*) asm("RELINK_TRAILER_DIFF_LIMIT_XY");
extern "C" __attribute__((weak)) void* stub_tr__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tr__1(void*,void*,void*,void*,void*,void*) asm("RELINK_TRAILER_DIFF_LIMIT_Z");
extern "C" __attribute__((weak)) void* stub_tr__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tr__2(void*,void*,void*,void*,void*,void*) asm("TRAILER_TOWED_MINRATIO");
extern "C" __attribute__((weak)) void* stub_tr__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_tr_ batch (not yet reversed).

// Weak externals for stub_tr_ batch (not yet reversed).

// Weak externals for stub_sfb_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_sfb__0(void*,void*,void*,void*,void*,void*) asm("IsMissionLoad");
extern "C" __attribute__((weak)) void* stub_sfb__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_sfb__1(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts29EntitiesWaitingForScriptBrainE");
extern "C" __attribute__((weak)) void* stub_sfb__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fxl_ batch (not yet reversed).

// Weak externals for stub_eg_ batch (not yet reversed).

// Weak externals for stub_fasd_ batch (not yet reversed).

// Weak externals for stub_hpc_ batch (not yet reversed).

// Weak externals for stub_egs_ batch (not yet reversed).

// Weak externals for stub_ic_ batch (not yet reversed).

// Weak externals for stub_gcd_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_gcd__0(void*,void*,void*,void*,void*,void*) asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiiffbbb");
extern "C" __attribute__((weak)) void* stub_gcd__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fpr2_ batch (not yet reversed).

// Weak externals for stub_cov_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cov__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CPointList5EmptyEv");
extern "C" __attribute__((weak)) void* stub_cov__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cov__2(void*,void*,void*,void*,void*,void*) asm("_ZN8CPtrList14IsMemberOfListEPv");
extern "C" __attribute__((weak)) void* stub_cov__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_swr_ batch (not yet reversed).

// Weak externals for stub_pof_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pof__0(void*,void*,void*,void*,void*,void*) asm("_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed");
extern "C" __attribute__((weak)) void* stub_pof__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pof__8(void*,void*,void*,void*,void*,void*) asm("_ZN7CWeapon24ms_fExtinguisherAimAngleE");
extern "C" __attribute__((weak)) void* stub_pof__8(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pof_ batch (not yet reversed).

// Weak externals for stub_pp_ batch (not yet reversed).

// Weak externals for stub_bmx_ batch (not yet reversed).

// Weak externals for stub_qb_ batch (not yet reversed).

// Weak externals for stub_hj_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_hj__0(void*,void*,void*,void*,void*,void*) asm("_Z16OS_GetDeviceInfoi");
extern "C" __attribute__((weak)) void* stub_hj__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_conv_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_conv__0(void*,void*,void*,void*,void*,void*) asm("_Z13MakeUpperCasePc");
extern "C" __attribute__((weak)) void* stub_conv__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_conv__1(void*,void*,void*,void*,void*,void*) asm("_ZN17CConversationNode16ClearRecursivelyEv");
extern "C" __attribute__((weak)) void* stub_conv__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gr_ batch (not yet reversed).

// Weak externals for stub_ah_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ah__0(void*,void*,void*,void*,void*,void*) asm("_Z12PlayNavSoundv");
extern "C" __attribute__((weak)) void* stub_ah__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ah__1(void*,void*,void*,void*,void*,void*) asm("_Z13PlayBackSoundv");
extern "C" __attribute__((weak)) void* stub_ah__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ah__2(void*,void*,void*,void*,void*,void*) asm("_Z14PlayErrorSoundv");
extern "C" __attribute__((weak)) void* stub_ah__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ah__3(void*,void*,void*,void*,void*,void*) asm("_Z15PlaySelectSoundv");
extern "C" __attribute__((weak)) void* stub_ah__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ah__4(void*,void*,void*,void*,void*,void*) asm("_ZN15CTouchInterface19m_pszWidgetTexturesE");
extern "C" __attribute__((weak)) void* stub_ah__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ah__5(void*,void*,void*,void*,void*,void*) asm("_ZN15CTouchInterface24m_pszWidgetPositionNamesE");
extern "C" __attribute__((weak)) void* stub_ah__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fxe_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fxe__7(void*,void*,void*,void*,void*,void*) asm("g_blendFunctions");
extern "C" __attribute__((weak)) void* stub_fxe__7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_gaa_ batch (not yet reversed).

// Weak externals for stub_aac_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aac__2(void*,void*,void*,void*,void*,void*) asm("alSource3f");
extern "C" __attribute__((weak)) void* stub_aac__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aac__3(void*,void*,void*,void*,void*,void*) asm("g_numSoundChannelsUsed");
extern "C" __attribute__((weak)) void* stub_aac__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_asm_ batch (not yet reversed).

// Weak externals for stub_tl_ batch (not yet reversed).

// Weak externals for stub_ot_ batch (not yet reversed).

// Weak externals for stub_big_ batch (not yet reversed).

// Weak externals for stub_phs_ batch (not yet reversed).

// Weak externals for stub_ed_ batch (not yet reversed).

// Weak externals for stub_wro_ batch (not yet reversed).

// Weak externals for stub_gpa_ batch (not yet reversed).

// Weak externals for stub_ttf_ batch (not yet reversed).

// Weak externals for stub_kp_ batch (not yet reversed).

// Weak externals for stub_pdv_ batch (not yet reversed).

// Weak externals for stub_die_ batch (not yet reversed).

// Weak externals for stub_csd_ batch (not yet reversed).

// Weak externals for stub_sf_ batch (not yet reversed).

// Weak externals for stub_te_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_te__1(void*,void*,void*,void*,void*,void*) asm("_ZN27CTaskComplexFollowNodeRoute35ms_fFollowNodeThresholdHeightChangeE");
extern "C" __attribute__((weak)) void* stub_te__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_prs_ batch (not yet reversed).

// Weak externals for stub_par_ batch (not yet reversed).

// Weak externals for stub_mt_ batch (not yet reversed).

// Weak externals for stub_wea_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wea__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones19CurrentFlags_CameraE");
extern "C" __attribute__((weak)) void* stub_wea__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wea__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CTimeCycle14m_FogReductionE");
extern "C" __attribute__((weak)) void* stub_wea__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wea__2(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects22m_fHeatHazeFXFadeSpeedE");
extern "C" __attribute__((weak)) void* stub_wea__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wea__3(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects24m_HeatHazeFXHourOfDayEndE");
extern "C" __attribute__((weak)) void* stub_wea__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wea__4(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects26m_HeatHazeFXHourOfDayStartE");
extern "C" __attribute__((weak)) void* stub_wea__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wea__5(void*,void*,void*,void*,void*,void*) asm("_ZN12CPostEffects36m_fHeatHazeFXInsideBuildingFadeSpeedE");
extern "C" __attribute__((weak)) void* stub_wea__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_rq_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_rq__0(void*,void*,void*,void*,void*,void*) asm("_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj");
extern "C" __attribute__((weak)) void* stub_rq__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rq__1(void*,void*,void*,void*,void*,void*) asm("_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj");
extern "C" __attribute__((weak)) void* stub_rq__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_mp3d_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_mp3d__4(void*,void*,void*,void*,void*,void*) asm("mpg123_delete");
extern "C" __attribute__((weak)) void* stub_mp3d__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__5(void*,void*,void*,void*,void*,void*) asm("mpg123_feed");
extern "C" __attribute__((weak)) void* stub_mp3d__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__6(void*,void*,void*,void*,void*,void*) asm("mpg123_feedseek");
extern "C" __attribute__((weak)) void* stub_mp3d__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__7(void*,void*,void*,void*,void*,void*) asm("mpg123_format_all");
extern "C" __attribute__((weak)) void* stub_mp3d__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__8(void*,void*,void*,void*,void*,void*) asm("mpg123_getformat");
extern "C" __attribute__((weak)) void* stub_mp3d__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__9(void*,void*,void*,void*,void*,void*) asm("mpg123_info");
extern "C" __attribute__((weak)) void* stub_mp3d__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__10(void*,void*,void*,void*,void*,void*) asm("mpg123_length");
extern "C" __attribute__((weak)) void* stub_mp3d__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__11(void*,void*,void*,void*,void*,void*) asm("mpg123_new");
extern "C" __attribute__((weak)) void* stub_mp3d__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__12(void*,void*,void*,void*,void*,void*) asm("mpg123_open_feed");
extern "C" __attribute__((weak)) void* stub_mp3d__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__13(void*,void*,void*,void*,void*,void*) asm("mpg123_outblock");
extern "C" __attribute__((weak)) void* stub_mp3d__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__14(void*,void*,void*,void*,void*,void*) asm("mpg123_param");
extern "C" __attribute__((weak)) void* stub_mp3d__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__15(void*,void*,void*,void*,void*,void*) asm("mpg123_read");
extern "C" __attribute__((weak)) void* stub_mp3d__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mp3d__16(void*,void*,void*,void*,void*,void*) asm("mpg123_set_filesize");
extern "C" __attribute__((weak)) void* stub_mp3d__16(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wrl_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wrl__4(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget18m_pPinchZoomWidgetE");
extern "C" __attribute__((weak)) void* stub_wrl__4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wrl_ batch (not yet reversed).

// Weak externals for stub_wrl_ batch (not yet reversed).

// Weak externals for stub_cfx_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cfx__0(void*,void*,void*,void*,void*,void*) asm("_Z12RwRasterLockP8RwRasterhi");
extern "C" __attribute__((weak)) void* stub_cfx__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cfx__1(void*,void*,void*,void*,void*,void*) asm("_Z13GetPipelineIDP8RpAtomic");
extern "C" __attribute__((weak)) void* stub_cfx__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cfx__2(void*,void*,void*,void*,void*,void*) asm("_Z14RwRasterUnlockP8RwRaster");
extern "C" __attribute__((weak)) void* stub_cfx__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cfx__3(void*,void*,void*,void*,void*,void*) asm("_ZN24CCustomCarEnvMapPipeline20m_EnvMapLightingMultE");
extern "C" __attribute__((weak)) void* stub_cfx__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_eer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_eer__0(void*,void*,void*,void*,void*,void*) asm("_ZN12CEventSource22ComputeEventSourceTypeERK6CEventRK4CPed");
extern "C" __attribute__((weak)) void* stub_eer__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ph_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ph__0(void*,void*,void*,void*,void*,void*) asm("_Z13PhonePickUpCBP21CAnimBlendAssociationPv");
extern "C" __attribute__((weak)) void* stub_ph__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ph__1(void*,void*,void*,void*,void*,void*) asm("_Z14PhonePutDownCBP21CAnimBlendAssociationPv");
extern "C" __attribute__((weak)) void* stub_ph__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_ph__2(void*,void*,void*,void*,void*,void*) asm("gPhoneInfo");
extern "C" __attribute__((weak)) void* stub_ph__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ebc_ batch (not yet reversed).

// Weak externals for stub_sft_ batch (not yet reversed).

// Weak externals for stub_stc_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_stc__0(void*,void*,void*,void*,void*,void*) asm("AESmoothFadeThread");
extern "C" __attribute__((weak)) void* stub_stc__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_npc_ batch (not yet reversed).

// Weak externals for stub_pg_ batch (not yet reversed).

// Weak externals for stub_ta_ batch (not yet reversed).

// Weak externals for stub_cpr_ batch (not yet reversed).

// Weak externals for stub_cdie_ batch (not yet reversed).

// Weak externals for stub_sd_ batch (not yet reversed).

// Weak externals for stub_otl_ batch (not yet reversed).

// Weak externals for stub_cr_ batch (not yet reversed).

// Weak externals for stub_cr2_ batch (not yet reversed).

// Weak externals for stub_ftd_ batch (not yet reversed).

// Weak externals for stub_es_ batch (not yet reversed).

// Weak externals for stub_ecw_ batch (not yet reversed).

// Weak externals for stub_scr_ batch (not yet reversed).

// Weak externals for stub_dtp_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_dtp__0(void*,void*,void*,void*,void*,void*) asm("_ZN29CTaskComplexGoToPointAnyMeans16ms_fTargetRadiusE");
extern "C" __attribute__((weak)) void* stub_dtp__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ecpt_ batch (not yet reversed).

// Weak externals for stub_gtss_ batch (not yet reversed).

// Weak externals for stub_dc_ batch (not yet reversed).

// Weak externals for stub_pgrp_ batch (not yet reversed).

// Weak externals for stub_kpa_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_kpa__0(void*,void*,void*,void*,void*,void*) asm("_ZN21CTaskSimpleGoToPointC1EiRK7CVectorfbb");
extern "C" __attribute__((weak)) void* stub_kpa__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kpa__1(void*,void*,void*,void*,void*,void*) asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE");
extern "C" __attribute__((weak)) void* stub_kpa__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kpa__2(void*,void*,void*,void*,void*,void*) asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE");
extern "C" __attribute__((weak)) void* stub_kpa__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kpa__3(void*,void*,void*,void*,void*,void*) asm("_ZN6CCover23FindAndReserveCoverPointEP4CPedR7CVectorb");
extern "C" __attribute__((weak)) void* stub_kpa__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_kpa__4(void*,void*,void*,void*,void*,void*) asm("_ZNK16CPedIntelligence12GetTaskUseGunEv");
extern "C" __attribute__((weak)) void* stub_kpa__4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_scu_ batch (not yet reversed).

// Weak externals for stub_dic_ batch (not yet reversed).

// Weak externals for stub_sun_ batch (not yet reversed).

// Weak externals for stub_upa_ batch (not yet reversed).

// Weak externals for stub_ikm_ batch (not yet reversed).

// Weak externals for stub_ump_ batch (not yet reversed).

// Weak externals for stub_lcpw_ batch (not yet reversed).

// Weak externals for stub_ss_ batch (not yet reversed).

// Weak externals for stub_fp_ batch (not yet reversed).

// Weak externals for stub_gpf_ batch (not yet reversed).

// Weak externals for stub_jmp_ batch (not yet reversed).

// Weak externals for stub_kcr_ batch (not yet reversed).

// Weak externals for stub_fac_ batch (not yet reversed).

// Weak externals for stub_es2_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_es2__0(void*,void*,void*,void*,void*,void*) asm("_Z11OS_DebugOutPKc");
extern "C" __attribute__((weak)) void* stub_es2__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__1(void*,void*,void*,void*,void*,void*) asm("_Z14RQ_CheckThreadv");
extern "C" __attribute__((weak)) void* stub_es2__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__2(void*,void*,void*,void*,void*,void*) asm("_ZN16ES2VectorBinding5ApplyEj");
extern "C" __attribute__((weak)) void* stub_es2__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__3(void*,void*,void*,void*,void*,void*) asm("_ZneRK8RQMatrixS1_");
extern "C" __attribute__((weak)) void* stub_es2__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__4(void*,void*,void*,void*,void*,void*) asm("glAttachShader");
extern "C" __attribute__((weak)) void* stub_es2__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__5(void*,void*,void*,void*,void*,void*) asm("glBindAttribLocation");
extern "C" __attribute__((weak)) void* stub_es2__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__6(void*,void*,void*,void*,void*,void*) asm("glCompileShader");
extern "C" __attribute__((weak)) void* stub_es2__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__7(void*,void*,void*,void*,void*,void*) asm("glCreateProgram");
extern "C" __attribute__((weak)) void* stub_es2__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__8(void*,void*,void*,void*,void*,void*) asm("glCreateShader");
extern "C" __attribute__((weak)) void* stub_es2__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__9(void*,void*,void*,void*,void*,void*) asm("glDeleteProgram");
extern "C" __attribute__((weak)) void* stub_es2__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__10(void*,void*,void*,void*,void*,void*) asm("glDeleteShader");
extern "C" __attribute__((weak)) void* stub_es2__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__11(void*,void*,void*,void*,void*,void*) asm("glGetProgramiv");
extern "C" __attribute__((weak)) void* stub_es2__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__12(void*,void*,void*,void*,void*,void*) asm("glGetShaderInfoLog");
extern "C" __attribute__((weak)) void* stub_es2__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__13(void*,void*,void*,void*,void*,void*) asm("glGetShaderiv");
extern "C" __attribute__((weak)) void* stub_es2__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__14(void*,void*,void*,void*,void*,void*) asm("glGetUniformLocation");
extern "C" __attribute__((weak)) void* stub_es2__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__15(void*,void*,void*,void*,void*,void*) asm("glLinkProgram");
extern "C" __attribute__((weak)) void* stub_es2__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__16(void*,void*,void*,void*,void*,void*) asm("glShaderSource");
extern "C" __attribute__((weak)) void* stub_es2__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__17(void*,void*,void*,void*,void*,void*) asm("glUniform1i");
extern "C" __attribute__((weak)) void* stub_es2__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__18(void*,void*,void*,void*,void*,void*) asm("glUseProgram");
extern "C" __attribute__((weak)) void* stub_es2__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__19(void*,void*,void*,void*,void*,void*) asm("pixelShaders");
extern "C" __attribute__((weak)) void* stub_es2__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_es2__20(void*,void*,void*,void*,void*,void*) asm("vertexShaders");
extern "C" __attribute__((weak)) void* stub_es2__20(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_es2b_ batch (not yet reversed).

// Weak externals for stub_fls_ batch (not yet reversed).

// Weak externals for stub_wrm_ batch (not yet reversed).

// Weak externals for stub_ws_ batch (not yet reversed).

// Weak externals for stub_mb_ batch (not yet reversed).

// Weak externals for stub_otm_ batch (not yet reversed).

// Weak externals for stub_dmt_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_dmt__0(void*,void*,void*,void*,void*,void*) asm("_ZN14CDecisionMakerC1Ev");
extern "C" __attribute__((weak)) void* stub_dmt__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_edoc_ batch (not yet reversed).

// Weak externals for stub_ege_ batch (not yet reversed).

// Weak externals for stub_evh_ batch (not yet reversed).

// Weak externals for stub_evhb_ batch (not yet reversed).

// Weak externals for stub_esc_ batch (not yet reversed).

// Weak externals for stub_aepl_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aepl__0(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEPedSpeechAudioEntity16s_PedSpeechSlotsE");
extern "C" __attribute__((weak)) void* stub_aepl__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aepl__1(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEPedSpeechAudioEntity18s_bAPlayerSpeakingE");
extern "C" __attribute__((weak)) void* stub_aepl__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_aepl__2(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEPedSpeechAudioEntity20s_bAllSpeechDisabledE");
extern "C" __attribute__((weak)) void* stub_aepl__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aepl2_ batch (not yet reversed).

// Weak externals for stub_dir_ batch (not yet reversed).

// Weak externals for stub_ptyp_ batch (not yet reversed).

// Weak externals for stub_usq_ batch (not yet reversed).

// Weak externals for stub_sit_ batch (not yet reversed).

// Weak externals for stub_ina_ batch (not yet reversed).

// Weak externals for stub_chk_ batch (not yet reversed).

// Weak externals for stub_evs_ batch (not yet reversed).

// Weak externals for stub_kpc_ batch (not yet reversed).

// Weak externals for stub_wrf_ batch (not yet reversed).

// Weak externals for stub_wfb_ batch (not yet reversed).

// Weak externals for stub_lcf_ batch (not yet reversed).

// Weak externals for stub_lcf2_ batch (not yet reversed).

// Weak externals for stub_lcw_ batch (not yet reversed).

// Weak externals for stub_lb_ batch (not yet reversed).

// Weak externals for stub_ecpw_ batch (not yet reversed).

// Weak externals for stub_ah_ batch (not yet reversed).

// Weak externals for stub_gssah_ batch (not yet reversed).

// Weak externals for stub_sfe_ batch (not yet reversed).

// Weak externals for stub_gpa_ batch (not yet reversed).

// Weak externals for stub_fam_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fam__0(void*,void*,void*,void*,void*,void*) asm("_ZN27CTaskComplexGoToPointAiming20ms_fSlowDownDistanceE");
extern "C" __attribute__((weak)) void* stub_fam__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_kpfm_ batch (not yet reversed).

// Weak externals for stub_dcm_ batch (not yet reversed).

// Weak externals for stub_dca_ batch (not yet reversed).

// Weak externals for stub_onf_ batch (not yet reversed).

// Weak externals for stub_ecdt_ batch (not yet reversed).

// Weak externals for stub_cal_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cal__0(void*,void*,void*,void*,void*,void*) asm("_ZN19CTaskSimpleCarAlign20ms_fMinHeightForJumpE");
extern "C" __attribute__((weak)) void* stub_cal__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_codo_ batch (not yet reversed).

// Weak externals for stub_ccdi_ batch (not yet reversed).

// Weak externals for stub_ccdo_ batch (not yet reversed).

// Weak externals for stub_cgi_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cgi__0(void*,void*,void*,void*,void*,void*) asm("BMX_PUSHOFF_FORCE_MULT");
extern "C" __attribute__((weak)) void* stub_cgi__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cgi__1(void*,void*,void*,void*,void*,void*) asm("BMX_PUSHOFF_START_FRAME");
extern "C" __attribute__((weak)) void* stub_cgi__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_cgi2_ batch (not yet reversed).

// Weak externals for stub_cgo_ batch (not yet reversed).

// Weak externals for stub_cjo_ batch (not yet reversed).

// Weak externals for stub_csdpo_ batch (not yet reversed).

// Weak externals for stub_csbdo_ batch (not yet reversed).

// Weak externals for stub_cfo_ batch (not yet reversed).

// Weak externals for stub_gf_ batch (not yet reversed).

// Weak externals for stub_gvl_ batch (not yet reversed).

// Weak externals for stub_gdo_ batch (not yet reversed).

// Weak externals for stub_land_ batch (not yet reversed).

// Weak externals for stub_cjmp_ batch (not yet reversed).

// Weak externals for stub_bic_ batch (not yet reversed).

// Weak externals for stub_flif_ batch (not yet reversed).

// Weak externals for stub_idp_ batch (not yet reversed).

// Weak externals for stub_rts_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_rts__0(void*,void*,void*,void*,void*,void*) asm("_Z13RpLightCreatei");
extern "C" __attribute__((weak)) void* stub_rts__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rts__1(void*,void*,void*,void*,void*,void*) asm("_Z14RpLightDestroyP7RpLight");
extern "C" __attribute__((weak)) void* stub_rts__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rts__2(void*,void*,void*,void*,void*,void*) asm("_Z15RpLightSetColorP7RpLightPK10RwRGBAReal");
extern "C" __attribute__((weak)) void* stub_rts__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rts__3(void*,void*,void*,void*,void*,void*) asm("_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb");
extern "C" __attribute__((weak)) void* stub_rts__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we__0(void*,void*,void*,void*,void*,void*) asm("_ZN16CPlayerCrossHair6RenderEi");
extern "C" __attribute__((weak)) void* stub_we__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_emu_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_emu__0(void*,void*,void*,void*,void*,void*) asm("DirectionalLightColourFromDay");
extern "C" __attribute__((weak)) void* stub_emu__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__1(void*,void*,void*,void*,void*,void*) asm("ShaderClosetInitialized");
extern "C" __attribute__((weak)) void* stub_emu__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__2(void*,void*,void*,void*,void*,void*) asm("_Z14GetGlobalColorv");
extern "C" __attribute__((weak)) void* stub_emu__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__3(void*,void*,void*,void*,void*,void*) asm("_Z14GetLightByType12EmuLightTypej");
extern "C" __attribute__((weak)) void* stub_emu__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__4(void*,void*,void*,void*,void*,void*) asm("_Z14RQCreateShaderPKcS0_j");
extern "C" __attribute__((weak)) void* stub_emu__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__5(void*,void*,void*,void*,void*,void*) asm("_Z14RQDeleteShaderP8RQShader");
extern "C" __attribute__((weak)) void* stub_emu__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__6(void*,void*,void*,void*,void*,void*) asm("_Z14RegisterShaderj");
extern "C" __attribute__((weak)) void* stub_emu__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__7(void*,void*,void*,void*,void*,void*) asm("_Z15InitShaderCachev");
extern "C" __attribute__((weak)) void* stub_emu__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__8(void*,void*,void*,void*,void*,void*) asm("_Z16GetAlphaModulatev");
extern "C" __attribute__((weak)) void* stub_emu__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__9(void*,void*,void*,void*,void*,void*) asm("_Z16GetMaterialDirtyv");
extern "C" __attribute__((weak)) void* stub_emu__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__10(void*,void*,void*,void*,void*,void*) asm("_Z16SetMaterialDirtyb");
extern "C" __attribute__((weak)) void* stub_emu__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__11(void*,void*,void*,void*,void*,void*) asm("_Z16emu_IsAltDrawingv");
extern "C" __attribute__((weak)) void* stub_emu__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__12(void*,void*,void*,void*,void*,void*) asm("_Z16rwIsDepthWriteOnv");
extern "C" __attribute__((weak)) void* stub_emu__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__13(void*,void*,void*,void*,void*,void*) asm("_Z19GetGlobalColorDirtyv");
extern "C" __attribute__((weak)) void* stub_emu__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__14(void*,void*,void*,void*,void*,void*) asm("_Z19SetLightToTypeIndexP8EmuLightj");
extern "C" __attribute__((weak)) void* stub_emu__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__15(void*,void*,void*,void*,void*,void*) asm("_Z20GetAmbientLightColorv");
extern "C" __attribute__((weak)) void* stub_emu__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__16(void*,void*,void*,void*,void*,void*) asm("_Z20GetAmbientLightDirtyv");
extern "C" __attribute__((weak)) void* stub_emu__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__17(void*,void*,void*,void*,void*,void*) asm("_Z20GetCurrentViewMatrixv");
extern "C" __attribute__((weak)) void* stub_emu__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__18(void*,void*,void*,void*,void*,void*) asm("_Z20GetMaterialParameterj");
extern "C" __attribute__((weak)) void* stub_emu__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__19(void*,void*,void*,void*,void*,void*) asm("_Z21emu_GetCameraPositionv");
extern "C" __attribute__((weak)) void* stub_emu__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__20(void*,void*,void*,void*,void*,void*) asm("_Z22GetCurrentObjectMatrixv");
extern "C" __attribute__((weak)) void* stub_emu__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__21(void*,void*,void*,void*,void*,void*) asm("_Z22GetMobileEffectSettingv");
extern "C" __attribute__((weak)) void* stub_emu__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__22(void*,void*,void*,void*,void*,void*) asm("_Z22emu_DistanceFogIsDirtyv");
extern "C" __attribute__((weak)) void* stub_emu__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__23(void*,void*,void*,void*,void*,void*) asm("_Z23GetCurrentTextureMatrixv");
extern "C" __attribute__((weak)) void* stub_emu__23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__24(void*,void*,void*,void*,void*,void*) asm("_Z23emu_DistanceFogGetColorv");
extern "C" __attribute__((weak)) void* stub_emu__24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__25(void*,void*,void*,void*,void*,void*) asm("_Z23emu_DistanceFogSetDirtyh");
extern "C" __attribute__((weak)) void* stub_emu__25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__26(void*,void*,void*,void*,void*,void*) asm("_Z24emu_GetEnvMapCoefficientv");
extern "C" __attribute__((weak)) void* stub_emu__26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__27(void*,void*,void*,void*,void*,void*) asm("_Z25emu_CameraPositionIsDirtyv");
extern "C" __attribute__((weak)) void* stub_emu__27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__28(void*,void*,void*,void*,void*,void*) asm("_Z26GetCurrentProjectionMatrixv");
extern "C" __attribute__((weak)) void* stub_emu__28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__29(void*,void*,void*,void*,void*,void*) asm("_Z26emu_CameraPositionSetDirtyh");
extern "C" __attribute__((weak)) void* stub_emu__29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__30(void*,void*,void*,void*,void*,void*) asm("_Z27emu_InternalSkinGetMatricesv");
extern "C" __attribute__((weak)) void* stub_emu__30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__31(void*,void*,void*,void*,void*,void*) asm("_Z28emu_DistanceFogGetParametersv");
extern "C" __attribute__((weak)) void* stub_emu__31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__32(void*,void*,void*,void*,void*,void*) asm("_Z29emu_InternalSkinMatricesDirtyv");
extern "C" __attribute__((weak)) void* stub_emu__32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__33(void*,void*,void*,void*,void*,void*) asm("_Z30emu_InternalSkinGetVectorCountv");
extern "C" __attribute__((weak)) void* stub_emu__33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__34(void*,void*,void*,void*,void*,void*) asm("_Z8GetLightj");
extern "C" __attribute__((weak)) void* stub_emu__34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__35(void*,void*,void*,void*,void*,void*) asm("_ZN8RQShader11BuildSourceEjPPKcS2_");
extern "C" __attribute__((weak)) void* stub_emu__35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__36(void*,void*,void*,void*,void*,void*) asm("colorInterp");
extern "C" __attribute__((weak)) void* stub_emu__36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__37(void*,void*,void*,void*,void*,void*) asm("curAssignedShader");
extern "C" __attribute__((weak)) void* stub_emu__37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__38(void*,void*,void*,void*,void*,void*) asm("curEmulatorStateFlags");
extern "C" __attribute__((weak)) void* stub_emu__38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__39(void*,void*,void*,void*,void*,void*) asm("curShaderStateFlags");
extern "C" __attribute__((weak)) void* stub_emu__39(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__40(void*,void*,void*,void*,void*,void*) asm("detailTilingFactor");
extern "C" __attribute__((weak)) void* stub_emu__40(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__41(void*,void*,void*,void*,void*,void*) asm("emu_InternalBlendEnabled");
extern "C" __attribute__((weak)) void* stub_emu__41(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_emu__42(void*,void*,void*,void*,void*,void*) asm("waterVars");
extern "C" __attribute__((weak)) void* stub_emu__42(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wbtn_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wbtn__0(void*,void*,void*,void*,void*,void*) asm("_ZN13CWidgetButton14m_StaticSpriteE");
extern "C" __attribute__((weak)) void* stub_wbtn__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wba_ batch (not yet reversed).

// Weak externals for stub_wrt_ batch (not yet reversed).

// Weak externals for stub_strs_ batch (not yet reversed).

// Weak externals for stub_wcop_ batch (not yet reversed).

// Weak externals for stub_tl_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_tl__2(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather23TrafficLightsBrightnessE");
extern "C" __attribute__((weak)) void* stub_tl__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tl__3(void*,void*,void*,void*,void*,void*) asm("aTrafficLightColoursB");
extern "C" __attribute__((weak)) void* stub_tl__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tl__4(void*,void*,void*,void*,void*,void*) asm("aTrafficLightColoursG");
extern "C" __attribute__((weak)) void* stub_tl__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tl__5(void*,void*,void*,void*,void*,void*) asm("aTrafficLightColoursR");
extern "C" __attribute__((weak)) void* stub_tl__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_fsbp_ batch (not yet reversed).

// Weak externals for stub_eoc_ batch (not yet reversed).

// Weak externals for stub_eoc2_ batch (not yet reversed).

// Weak externals for stub_edth_ batch (not yet reversed).

// Weak externals for stub_edp_ batch (not yet reversed).

// Weak externals for stub_epgro_ batch (not yet reversed).

// Weak externals for stub_epwip_ batch (not yet reversed).

// Weak externals for stub_epemv_ batch (not yet reversed).

// Weak externals for stub_esia_ batch (not yet reversed).

// Weak externals for stub_egkobc_ batch (not yet reversed).

// Weak externals for stub_edng_ batch (not yet reversed).

// Weak externals for stub_aeatm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aeatm__6(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather9SandstormE");
extern "C" __attribute__((weak)) void* stub_aeatm__6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aewd_ batch (not yet reversed).

// Weak externals for stub_hdm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_hdm__0(void*,void*,void*,void*,void*,void*) asm("VehicleNames");
extern "C" __attribute__((weak)) void* stub_hdm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_hdm2_ batch (not yet reversed).

// Weak externals for stub_ial_ batch (not yet reversed).

// Weak externals for stub_tsf_ batch (not yet reversed).

// Weak externals for stub_gpe_ batch (not yet reversed).

// Weak externals for stub_phsa_ batch (not yet reversed).

// Weak externals for stub_dpr_ batch (not yet reversed).

// Weak externals for stub_sea_ batch (not yet reversed).

// Weak externals for stub_sgc_ batch (not yet reversed).

// Weak externals for stub_stp_ batch (not yet reversed).

// Weak externals for stub_rta_ batch (not yet reversed).

// Weak externals for stub_rrg_ batch (not yet reversed).

// Weak externals for stub_kpg_ batch (not yet reversed).

// Weak externals for stub_ssd_ batch (not yet reversed).

// Weak externals for stub_su_ batch (not yet reversed).

// Weak externals for stub_otl_ batch (not yet reversed).

// Weak externals for stub_t180_ batch (not yet reversed).

// Weak externals for stub_hbgr_ batch (not yet reversed).

// Weak externals for stub_ikc_ batch (not yet reversed).

// Weak externals for stub_ucfsa_ batch (not yet reversed).

// Weak externals for stub_ugog_ batch (not yet reversed).

// Weak externals for stub_usb_ batch (not yet reversed).

// Weak externals for stub_ebd_ batch (not yet reversed).

// Weak externals for stub_stl_ batch (not yet reversed).

// Weak externals for stub_cold_ batch (not yet reversed).

// Weak externals for stub_pub_ batch (not yet reversed).

// Weak externals for stub_pub2_ batch (not yet reversed).

// Weak externals for stub_csh_ batch (not yet reversed).

// Weak externals for stub_wfd_ batch (not yet reversed).

// Weak externals for stub_csbdosu_ batch (not yet reversed).

// Weak externals for stub_gtbsw_ batch (not yet reversed).

// Weak externals for stub_hhd_ batch (not yet reversed).

// Weak externals for stub_evd_ batch (not yet reversed).

// Weak externals for stub_mbj_ batch (not yet reversed).

// Weak externals for stub_pidc_ batch (not yet reversed).

// Weak externals for stub_efof_ batch (not yet reversed).

// Weak externals for stub_ghv_ batch (not yet reversed).

// Weak externals for stub_pso_ batch (not yet reversed).

// Weak externals for stub_gjr_ batch (not yet reversed).

// Weak externals for stub_gjr2_ batch (not yet reversed).

// Weak externals for stub_isd_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_isd__0(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit23ms_vecPedDeskAnimOffsetE");
extern "C" __attribute__((weak)) void* stub_isd__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_sgu_ batch (not yet reversed).

// Weak externals for stub_guass_ batch (not yet reversed).

// Weak externals for stub_sfal_ batch (not yet reversed).

// Weak externals for stub_csia_ batch (not yet reversed).

// Weak externals for stub_wap_ batch (not yet reversed).

// Weak externals for stub_arp_ batch (not yet reversed).

// Weak externals for stub_cic_ batch (not yet reversed).

// Weak externals for stub_shf_ batch (not yet reversed).

// Weak externals for stub_fpf_ batch (not yet reversed).

// Weak externals for stub_rtga_ batch (not yet reversed).

// Weak externals for stub_exf_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_exf__0(void*,void*,void*,void*,void*,void*) asm("_ZN18CNearbyFireScanner19ms_fNearbyFireRangeE");
extern "C" __attribute__((weak)) void* stub_exf__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_txt_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_txt__0(void*,void*,void*,void*,void*,void*) asm("_ZZ14GxtCharToAsciiPthE4aStr");
extern "C" __attribute__((weak)) void* stub_txt__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_rtsm_ batch (not yet reversed).

// Weak externals for stub_rtsm2_ batch (not yet reversed).

// Weak externals for stub_expl_ batch (not yet reversed).

// Weak typeinfo stub for CAEAudioEntity (base of CAEExplosionAudioEntity in
// Explosion.cpp; real typeinfo arrives with its owning TU dedupe).
extern "C" __attribute__((weak)) char stub_expl_ti_ae_audio_entity[64]
    asm("_ZTI14CAEAudioEntity");
extern "C" __attribute__((weak)) char stub_expl_ti_ae_audio_entity[64] = {};

// Weak externals for stub_expl2_ batch (not yet reversed).

// Weak externals for stub_pinf_ batch (not yet reversed).

// Weak externals for stub_rqu_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_rqu__0(void*,void*,void*,void*,void*,void*) asm("GraphicsFinishSemaphore");
extern "C" __attribute__((weak)) void* stub_rqu__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__1(void*,void*,void*,void*,void*,void*) asm("GraphicsFlushSemaphore");
extern "C" __attribute__((weak)) void* stub_rqu__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__2(void*,void*,void*,void*,void*,void*) asm("GraphicsThreadHandle");
extern "C" __attribute__((weak)) void* stub_rqu__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__3(void*,void*,void*,void*,void*,void*) asm("KillGraphicsThread");
extern "C" __attribute__((weak)) void* stub_rqu__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__4(void*,void*,void*,void*,void*,void*) asm("_Z14GraphicsThreadPv");
extern "C" __attribute__((weak)) void* stub_rqu__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__5(void*,void*,void*,void*,void*,void*) asm("_Z17RQ_Command_rqCopyRPc");
extern "C" __attribute__((weak)) void* stub_rqu__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__6(void*,void*,void*,void*,void*,void*) asm("_Z17RQ_Command_rqFreeRPc");
extern "C" __attribute__((weak)) void* stub_rqu__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__7(void*,void*,void*,void*,void*,void*) asm("_Z17RQ_Command_rqInitRPc");
extern "C" __attribute__((weak)) void* stub_rqu__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__8(void*,void*,void*,void*,void*,void*) asm("_Z20RQ_Command_rqCleanupRPc");
extern "C" __attribute__((weak)) void* stub_rqu__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__9(void*,void*,void*,void*,void*,void*) asm("_Z20RQ_Command_rqSetCullRPc");
extern "C" __attribute__((weak)) void* stub_rqu__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__10(void*,void*,void*,void*,void*,void*) asm("_Z21RQ_Command_rqSetZBiasRPc");
extern "C" __attribute__((weak)) void* stub_rqu__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__11(void*,void*,void*,void*,void*,void*) asm("_Z21RQ_Command_rqShutdownRPc");
extern "C" __attribute__((weak)) void* stub_rqu__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__12(void*,void*,void*,void*,void*,void*) asm("_Z22OS_ThreadUnmakeCurrentv");
extern "C" __attribute__((weak)) void* stub_rqu__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__13(void*,void*,void*,void*,void*,void*) asm("_Z22RQ_Command_rqBlendFuncRPc");
extern "C" __attribute__((weak)) void* stub_rqu__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__14(void*,void*,void*,void*,void*,void*) asm("_Z22RQ_Command_rqDepthFuncRPc");
extern "C" __attribute__((weak)) void* stub_rqu__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__15(void*,void*,void*,void*,void*,void*) asm("_Z23RQ_Command_rqReadPixelsRPc");
extern "C" __attribute__((weak)) void* stub_rqu__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__16(void*,void*,void*,void*,void*,void*) asm("_Z23RQ_Command_rqTextureMipRPc");
extern "C" __attribute__((weak)) void* stub_rqu__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__17(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqBuildShaderRPc");
extern "C" __attribute__((weak)) void* stub_rqu__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__18(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqDebugMarkerRPc");
extern "C" __attribute__((weak)) void* stub_rqu__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__19(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqDisableCullRPc");
extern "C" __attribute__((weak)) void* stub_rqu__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__20(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqDrawIndexedRPc");
extern "C" __attribute__((weak)) void* stub_rqu__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__21(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqEnableBlendRPc");
extern "C" __attribute__((weak)) void* stub_rqu__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__22(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqInitTextureRPc");
extern "C" __attribute__((weak)) void* stub_rqu__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__23(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqSwapBuffersRPc");
extern "C" __attribute__((weak)) void* stub_rqu__23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__24(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqTargetClearRPc");
extern "C" __attribute__((weak)) void* stub_rqu__24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__25(void*,void*,void*,void*,void*,void*) asm("_Z24RQ_Command_rqTextureWrapRPc");
extern "C" __attribute__((weak)) void* stub_rqu__25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__26(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqDeleteShaderRPc");
extern "C" __attribute__((weak)) void* stub_rqu__26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__27(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqSelectShaderRPc");
extern "C" __attribute__((weak)) void* stub_rqu__27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__28(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqSetAlphaTestRPc");
extern "C" __attribute__((weak)) void* stub_rqu__28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__29(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqTargetCreateRPc");
extern "C" __attribute__((weak)) void* stub_rqu__29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__30(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqTargetDeleteRPc");
extern "C" __attribute__((weak)) void* stub_rqu__30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__31(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqTargetSelectRPc");
extern "C" __attribute__((weak)) void* stub_rqu__31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__32(void*,void*,void*,void*,void*,void*) asm("_Z25RQ_Command_rqTextureAnisoRPc");
extern "C" __attribute__((weak)) void* stub_rqu__32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__33(void*,void*,void*,void*,void*,void*) asm("_Z26RQ_Command_rqDeleteTextureRPc");
extern "C" __attribute__((weak)) void* stub_rqu__33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__34(void*,void*,void*,void*,void*,void*) asm("_Z26RQ_Command_rqSelectTextureRPc");
extern "C" __attribute__((weak)) void* stub_rqu__34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__35(void*,void*,void*,void*,void*,void*) asm("_Z26RQ_Command_rqTargetScissorRPc");
extern "C" __attribute__((weak)) void* stub_rqu__35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__36(void*,void*,void*,void*,void*,void*) asm("_Z27RQ_Command_rqDrawNonIndexedRPc");
extern "C" __attribute__((weak)) void* stub_rqu__36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__37(void*,void*,void*,void*,void*,void*) asm("_Z27RQ_Command_rqIndexBufferCPURPc");
extern "C" __attribute__((weak)) void* stub_rqu__37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__38(void*,void*,void*,void*,void*,void*) asm("_Z27RQ_Command_rqTargetViewportRPc");
extern "C" __attribute__((weak)) void* stub_rqu__38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__39(void*,void*,void*,void*,void*,void*) asm("_Z27RQ_Command_rqTextureMipModeRPc");
extern "C" __attribute__((weak)) void* stub_rqu__39(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__40(void*,void*,void*,void*,void*,void*) asm("_Z28RQ_Command_rqEnableDepthReadRPc");
extern "C" __attribute__((weak)) void* stub_rqu__40(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__41(void*,void*,void*,void*,void*,void*) asm("_Z28RQ_Command_rqSetWindingOrderRPc");
extern "C" __attribute__((weak)) void* stub_rqu__41(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__42(void*,void*,void*,void*,void*,void*) asm("_Z28RQ_Command_rqVertexBufferCPURPc");
extern "C" __attribute__((weak)) void* stub_rqu__42(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__43(void*,void*,void*,void*,void*,void*) asm("_Z29RQ_Command_rqEnableDepthWriteRPc");
extern "C" __attribute__((weak)) void* stub_rqu__43(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__44(void*,void*,void*,void*,void*,void*) asm("_Z29RQ_Command_rqVertexStateApplyRPc");
extern "C" __attribute__((weak)) void* stub_rqu__44(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__45(void*,void*,void*,void*,void*,void*) asm("_Z30RQ_Command_rqIndexBufferCreateRPc");
extern "C" __attribute__((weak)) void* stub_rqu__45(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__46(void*,void*,void*,void*,void*,void*) asm("_Z30RQ_Command_rqIndexBufferDeleteRPc");
extern "C" __attribute__((weak)) void* stub_rqu__46(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__47(void*,void*,void*,void*,void*,void*) asm("_Z30RQ_Command_rqIndexBufferSelectRPc");
extern "C" __attribute__((weak)) void* stub_rqu__47(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__48(void*,void*,void*,void*,void*,void*) asm("_Z30RQ_Command_rqIndexBufferUpdateRPc");
extern "C" __attribute__((weak)) void* stub_rqu__48(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__49(void*,void*,void*,void*,void*,void*) asm("_Z30RQ_Command_rqVertexStateCreateRPc");
extern "C" __attribute__((weak)) void* stub_rqu__49(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__50(void*,void*,void*,void*,void*,void*) asm("_Z30RQ_Command_rqVertexStateDeleteRPc");
extern "C" __attribute__((weak)) void* stub_rqu__50(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__51(void*,void*,void*,void*,void*,void*) asm("_Z31RQ_Command_rqVertexBufferCreateRPc");
extern "C" __attribute__((weak)) void* stub_rqu__51(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__52(void*,void*,void*,void*,void*,void*) asm("_Z31RQ_Command_rqVertexBufferDeleteRPc");
extern "C" __attribute__((weak)) void* stub_rqu__52(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__53(void*,void*,void*,void*,void*,void*) asm("_Z31RQ_Command_rqVertexBufferSelectRPc");
extern "C" __attribute__((weak)) void* stub_rqu__53(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__54(void*,void*,void*,void*,void*,void*) asm("_Z31RQ_Command_rqVertexBufferUpdateRPc");
extern "C" __attribute__((weak)) void* stub_rqu__54(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_rqu__55(void*,void*,void*,void*,void*,void*) asm("_Z33RQ_Command_rqSetVertexDescriptionRPc");
extern "C" __attribute__((weak)) void* stub_rqu__55(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ausc_ batch (not yet reversed).

// Weak externals for stub_wif_ batch (not yet reversed).

// Weak externals for stub_wrss_ batch (not yet reversed).

// Weak externals for stub_cbr_ batch (not yet reversed).

// Weak externals for stub_eex_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_eex__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CPopulation25NumberOfPedsInUseInteriorE");
extern "C" __attribute__((weak)) void* stub_eex__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_eex__2(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager11mp_QuadTreeE");
extern "C" __attribute__((weak)) void* stub_eex__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_eex__3(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager14ms_oldAreaCodeE");
extern "C" __attribute__((weak)) void* stub_eex__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_eex__4(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager17ms_entryExitStackE");
extern "C" __attribute__((weak)) void* stub_eex__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_eex__5(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager20ms_visibleEntityListE");
extern "C" __attribute__((weak)) void* stub_eex__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_eex__6(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager21ms_entryExitStackPosnE");
extern "C" __attribute__((weak)) void* stub_eex__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_eex__7(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager21ms_numVisibleEntitiesE");
extern "C" __attribute__((weak)) void* stub_eex__7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_tsk_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_tsk__2(void*,void*,void*,void*,void*,void*) asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE");
extern "C" __attribute__((weak)) void* stub_tsk__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__8(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__9(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__10(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__11(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__12(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__13(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__14(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__15(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_tsk__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__36(void*,void*,void*,void*,void*,void*) asm("_ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE");
extern "C" __attribute__((weak)) void* stub_tsk__36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_tsk__43(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools12ms_pTaskPoolE");
extern "C" __attribute__((weak)) void* stub_tsk__43(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_rst_ batch (not yet reversed).

// Weak externals for stub_gswb_ batch (not yet reversed).

// Weak externals for stub_evc_ batch (not yet reversed).

// Weak externals for stub_epcwp_ batch (not yet reversed).

// Weak externals for stub_pdrc_ batch (not yet reversed).

// Weak externals for stub_pwiv_ batch (not yet reversed).

// Weak externals for stub_pwiv2_ batch (not yet reversed).

// Weak externals for stub_pwio_ batch (not yet reversed).

// Weak externals for stub_esp_ batch (not yet reversed).

// Weak externals for stub_eat_ batch (not yet reversed).

// Weak externals for stub_evof_ batch (not yet reversed).

// Weak externals for stub_espp_ batch (not yet reversed).

// Weak externals for stub_ehbwc_ batch (not yet reversed).

// Weak externals for stub_eiw_ batch (not yet reversed).

// Weak externals for stub_evdmg_ batch (not yet reversed).

// Weak externals for stub_evdmg2_ batch (not yet reversed).

// Weak externals for stub_efn_ batch (not yet reversed).

// Weak externals for stub_eac_ batch (not yet reversed).

// Weak externals for stub_aeau_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aeau__0(void*,void*,void*,void*,void*,void*) asm("gScriptBanksLookup");
extern "C" __attribute__((weak)) void* stub_aeau__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_aectm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_aectm__0(void*,void*,void*,void*,void*,void*) asm("gBeatTrackLookup");
extern "C" __attribute__((weak)) void* stub_aectm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_bugi_ batch (not yet reversed).

// Weak externals for stub_rop_ batch (not yet reversed).

// Weak externals for stub_clo_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_clo__0(void*,void*,void*,void*,void*,void*) asm("RwTexDictionaryCreate");
extern "C" __attribute__((weak)) void* stub_clo__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_clo__1(void*,void*,void*,void*,void*,void*) asm("_Z23GetClothesModelFromNamePKc");
extern "C" __attribute__((weak)) void* stub_clo__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_tsd_ batch (not yet reversed).

// Weak externals for stub_tla_ batch (not yet reversed).

// Weak externals for stub_rna_ batch (not yet reversed).

// Weak externals for stub_hpwc_ batch (not yet reversed).

// Weak externals for stub_dpfc_ batch (not yet reversed).

// Weak externals for stub_cdw_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cdw__0(void*,void*,void*,void*,void*,void*) asm("_ZN8CCarCtrl18bCarIsBeingCreatedE");
extern "C" __attribute__((weak)) void* stub_cdw__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_csta_ batch (not yet reversed).

// Weak externals for stub_csta2_ batch (not yet reversed).

// Weak externals for stub_pchat_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pchat__0(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEPedSpeechAudioEntity14s_ConversationE");
extern "C" __attribute__((weak)) void* stub_pchat__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat__1(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEPedSpeechAudioEntity20s_ConversationLengthE");
extern "C" __attribute__((weak)) void* stub_pchat__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pchat2_ batch (transitive archive pulls via
// CTaskComplexPartnerChat test; not yet reversed).
extern "C" __attribute__((weak)) void* stub_pchat2__0(void*,void*,void*,void*,void*,void*) asm("AmmoForWeapon_OnStreet");
extern "C" __attribute__((weak)) void* stub_pchat2__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__1(void*,void*,void*,void*,void*,void*) asm("AudioSetHRTF");
extern "C" __attribute__((weak)) void* stub_pchat2__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__2(void*,void*,void*,void*,void*,void*) asm("CAR_BALANCE_MULT");
extern "C" __attribute__((weak)) void* stub_pchat2__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__3(void*,void*,void*,void*,void*,void*) asm("COLMISSIONMARKER");
extern "C" __attribute__((weak)) void* stub_pchat2__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__4(void*,void*,void*,void*,void*,void*) asm("COLMISSIONTORUS");
extern "C" __attribute__((weak)) void* stub_pchat2__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__5(void*,void*,void*,void*,void*,void*) asm("COLMISSIONTUBE");
extern "C" __attribute__((weak)) void* stub_pchat2__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__6(void*,void*,void*,void*,void*,void*) asm("CloudColor");
extern "C" __attribute__((weak)) void* stub_pchat2__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__7(void*,void*,void*,void*,void*,void*) asm("CurrentScriptName");
extern "C" __attribute__((weak)) void* stub_pchat2__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__8(void*,void*,void*,void*,void*,void*) asm("DEFAULT_COLLISION_EXTENDLIMIT");
extern "C" __attribute__((weak)) void* stub_pchat2__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__9(void*,void*,void*,void*,void*,void*) asm("FrontEndFilenames");
extern "C" __attribute__((weak)) void* stub_pchat2__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__10(void*,void*,void*,void*,void*,void*) asm("IsOddJob");
extern "C" __attribute__((weak)) void* stub_pchat2__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__11(void*,void*,void*,void*,void*,void*) asm("LIGHT_AI_LEVEL_MAX");
extern "C" __attribute__((weak)) void* stub_pchat2__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__12(void*,void*,void*,void*,void*,void*) asm("LIGHT_AI_SCALE_RANGE");
extern "C" __attribute__((weak)) void* stub_pchat2__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__13(void*,void*,void*,void*,void*,void*) asm("LIGHT_AI_SCALE_RANGE2");
extern "C" __attribute__((weak)) void* stub_pchat2__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__14(void*,void*,void*,void*,void*,void*) asm("MAX_DISTANCE_PED_SHADOWS_SQR");
extern "C" __attribute__((weak)) void* stub_pchat2__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__15(void*,void*,void*,void*,void*,void*) asm("MI_GASSTATION");
extern "C" __attribute__((weak)) void* stub_pchat2__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__16(void*,void*,void*,void*,void*,void*) asm("MI_HYDRAULICS");
extern "C" __attribute__((weak)) void* stub_pchat2__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__17(void*,void*,void*,void*,void*,void*) asm("MI_NITRO_BOTTLE_DOUBLE");
extern "C" __attribute__((weak)) void* stub_pchat2__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__18(void*,void*,void*,void*,void*,void*) asm("MI_NITRO_BOTTLE_LARGE");
extern "C" __attribute__((weak)) void* stub_pchat2__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__19(void*,void*,void*,void*,void*,void*) asm("MI_NITRO_BOTTLE_SMALL");
extern "C" __attribute__((weak)) void* stub_pchat2__19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__20(void*,void*,void*,void*,void*,void*) asm("MI_OFFROAD_WHEEL");
extern "C" __attribute__((weak)) void* stub_pchat2__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__21(void*,void*,void*,void*,void*,void*) asm("MI_STEREO_UPGRADE");
extern "C" __attribute__((weak)) void* stub_pchat2__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__22(void*,void*,void*,void*,void*,void*) asm("PACKER_COL_PIVOT");
extern "C" __attribute__((weak)) void* stub_pchat2__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__23(void*,void*,void*,void*,void*,void*) asm("PLAYER_SPRINT_SET");
extern "C" __attribute__((weak)) void* stub_pchat2__23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__24(void*,void*,void*,void*,void*,void*) asm("PLAYER_SPRINT_THRESHOLD");
extern "C" __attribute__((weak)) void* stub_pchat2__24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__25(void*,void*,void*,void*,void*,void*) asm("PauseOpenSLES");
extern "C" __attribute__((weak)) void* stub_pchat2__25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__26(void*,void*,void*,void*,void*,void*) asm("PostLoadingTimer");
extern "C" __attribute__((weak)) void* stub_pchat2__26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__27(void*,void*,void*,void*,void*,void*) asm("ROLL_ONTO_WHEELS_FORCE");
extern "C" __attribute__((weak)) void* stub_pchat2__27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__28(void*,void*,void*,void*,void*,void*) asm("RadarBlipSpriteFilenames");
extern "C" __attribute__((weak)) void* stub_pchat2__28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__29(void*,void*,void*,void*,void*,void*) asm("RwIm2DGetFarScreenZ");
extern "C" __attribute__((weak)) void* stub_pchat2__29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__30(void*,void*,void*,void*,void*,void*) asm("RwIm2DRenderIndexedPrimitive_BUGFIX");
extern "C" __attribute__((weak)) void* stub_pchat2__30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__31(void*,void*,void*,void*,void*,void*) asm("RwIm2DRenderPrimitive_BUGFIX");
extern "C" __attribute__((weak)) void* stub_pchat2__31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__32(void*,void*,void*,void*,void*,void*) asm("STEALTH_KILL_RANGE");
extern "C" __attribute__((weak)) void* stub_pchat2__32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__33(void*,void*,void*,void*,void*,void*) asm("SaveGameFromMenu");
extern "C" __attribute__((weak)) void* stub_pchat2__33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__34(void*,void*,void*,void*,void*,void*) asm("SaveGameStateType");
extern "C" __attribute__((weak)) void* stub_pchat2__34(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__35(void*,void*,void*,void*,void*,void*) asm("SaveStreamedScripts");
extern "C" __attribute__((weak)) void* stub_pchat2__35(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__36(void*,void*,void*,void*,void*,void*) asm("ScriptParams");
extern "C" __attribute__((weak)) void* stub_pchat2__36(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__37(void*,void*,void*,void*,void*,void*) asm("TIGER_GUNFIRE_RATE");
extern "C" __attribute__((weak)) void* stub_pchat2__37(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__38(void*,void*,void*,void*,void*,void*) asm("TIGER_GUN_POS");
extern "C" __attribute__((weak)) void* stub_pchat2__38(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__39(void*,void*,void*,void*,void*,void*) asm("TOWTRUCK_HOIST_DOWN_LIMIT");
extern "C" __attribute__((weak)) void* stub_pchat2__39(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__40(void*,void*,void*,void*,void*,void*) asm("TOWTRUCK_HOIST_UP_LIMIT");
extern "C" __attribute__((weak)) void* stub_pchat2__40(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__41(void*,void*,void*,void*,void*,void*) asm("WS_ALREADY_SPINNING_LOSS");
extern "C" __attribute__((weak)) void* stub_pchat2__41(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__42(void*,void*,void*,void*,void*,void*) asm("WS_TRAC_FRAC_LIMIT");
extern "C" __attribute__((weak)) void* stub_pchat2__42(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__43(void*,void*,void*,void*,void*,void*) asm("WasDoingResumeBeforeRate");
extern "C" __attribute__((weak)) void* stub_pchat2__43(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__44(void*,void*,void*,void*,void*,void*) asm("_ZTV13CAEAudioEntity");
extern "C" __attribute__((weak)) void* stub_pchat2__44(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__45(void*,void*,void*,void*,void*,void*) asm("_ZTV21CAEScriptAudioEntity");
extern "C" __attribute__((weak)) void* stub_pchat2__45(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__46(void*,void*,void*,void*,void*,void*) asm("_ZTV23CAEFrontendAudioEntity");
extern "C" __attribute__((weak)) void* stub_pchat2__46(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__47(void*,void*,void*,void*,void*,void*) asm("_ZTV24CTaskComplexLeaveAnyCar");
extern "C" __attribute__((weak)) void* stub_pchat2__47(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__48(void*,void*,void*,void*,void*,void*) asm("_ZTV30CEventVehicleDamageCollision");
extern "C" __attribute__((weak)) void* stub_pchat2__48(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__49(void*,void*,void*,void*,void*,void*) asm("_rpGeometryAddRef");
extern "C" __attribute__((weak)) void* stub_pchat2__49(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__50(void*,void*,void*,void*,void*,void*) asm("aAutomobileColPoints");
extern "C" __attribute__((weak)) void* stub_pchat2__50(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__51(void*,void*,void*,void*,void*,void*) asm("aScreens");
extern "C" __attribute__((weak)) void* stub_pchat2__51(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__52(void*,void*,void*,void*,void*,void*) asm("aStdBonePosisions");
extern "C" __attribute__((weak)) void* stub_pchat2__52(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__53(void*,void*,void*,void*,void*,void*) asm("abTempNeverLeavesGroup");
extern "C" __attribute__((weak)) void* stub_pchat2__53(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__54(void*,void*,void*,void*,void*,void*) asm("airstrip_table");
extern "C" __attribute__((weak)) void* stub_pchat2__54(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__55(void*,void*,void*,void*,void*,void*) asm("alDistanceModel");
extern "C" __attribute__((weak)) void* stub_pchat2__55(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__56(void*,void*,void*,void*,void*,void*) asm("alListener3f");
extern "C" __attribute__((weak)) void* stub_pchat2__56(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__57(void*,void*,void*,void*,void*,void*) asm("alListenerf");
extern "C" __attribute__((weak)) void* stub_pchat2__57(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__58(void*,void*,void*,void*,void*,void*) asm("alListenerfv");
extern "C" __attribute__((weak)) void* stub_pchat2__58(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__59(void*,void*,void*,void*,void*,void*) asm("alcCloseDevice");
extern "C" __attribute__((weak)) void* stub_pchat2__59(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__60(void*,void*,void*,void*,void*,void*) asm("alcCreateContext");
extern "C" __attribute__((weak)) void* stub_pchat2__60(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__61(void*,void*,void*,void*,void*,void*) asm("alcDestroyContext");
extern "C" __attribute__((weak)) void* stub_pchat2__61(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__62(void*,void*,void*,void*,void*,void*) asm("alcMakeContextCurrent");
extern "C" __attribute__((weak)) void* stub_pchat2__62(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__63(void*,void*,void*,void*,void*,void*) asm("alcOpenDevice");
extern "C" __attribute__((weak)) void* stub_pchat2__63(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__64(void*,void*,void*,void*,void*,void*) asm("bSaveSettings");
extern "C" __attribute__((weak)) void* stub_pchat2__64(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__65(void*,void*,void*,void*,void*,void*) asm("circleTex");
extern "C" __attribute__((weak)) void* stub_pchat2__65(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__66(void*,void*,void*,void*,void*,void*) asm("fBurstBikeSpeedMax");
extern "C" __attribute__((weak)) void* stub_pchat2__66(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__67(void*,void*,void*,void*,void*,void*) asm("fBurstBikeTyreMod");
extern "C" __attribute__((weak)) void* stub_pchat2__67(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__68(void*,void*,void*,void*,void*,void*) asm("fBurstForceMult");
extern "C" __attribute__((weak)) void* stub_pchat2__68(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__69(void*,void*,void*,void*,void*,void*) asm("fBurstSpeedMax");
extern "C" __attribute__((weak)) void* stub_pchat2__69(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__70(void*,void*,void*,void*,void*,void*) asm("fBurstTyreMod");
extern "C" __attribute__((weak)) void* stub_pchat2__70(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__71(void*,void*,void*,void*,void*,void*) asm("fTweakBikeWheelTurnForce");
extern "C" __attribute__((weak)) void* stub_pchat2__71(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__72(void*,void*,void*,void*,void*,void*) asm("fanIndices");
extern "C" __attribute__((weak)) void* stub_pchat2__72(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__73(void*,void*,void*,void*,void*,void*) asm("gEmgSpeechLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__73(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__74(void*,void*,void*,void*,void*,void*) asm("gEmgSpeechVoiceLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__74(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__75(void*,void*,void*,void*,void*,void*) asm("gEmgSpeechVoiceToBankLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__75(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__76(void*,void*,void*,void*,void*,void*) asm("gGenSpeechLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__76(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__77(void*,void*,void*,void*,void*,void*) asm("gGenSpeechVoiceLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__77(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__78(void*,void*,void*,void*,void*,void*) asm("gGenSpeechVoiceToBankLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__78(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__79(void*,void*,void*,void*,void*,void*) asm("gGfdSpeechLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__79(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__80(void*,void*,void*,void*,void*,void*) asm("gGfdSpeechVoiceLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__80(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__81(void*,void*,void*,void*,void*,void*) asm("gGfdSpeechVoiceToBankLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__81(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__82(void*,void*,void*,void*,void*,void*) asm("gGngSpeechLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__82(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__83(void*,void*,void*,void*,void*,void*) asm("gGngSpeechVoiceLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__83(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__84(void*,void*,void*,void*,void*,void*) asm("gGngSpeechVoiceToBankLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__84(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__85(void*,void*,void*,void*,void*,void*) asm("gPainLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__85(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__86(void*,void*,void*,void*,void*,void*) asm("gPainVoiceToBankLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__86(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__87(void*,void*,void*,void*,void*,void*) asm("gPlySpeechLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__87(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__88(void*,void*,void*,void*,void*,void*) asm("gPlySpeechVoiceLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__88(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__89(void*,void*,void*,void*,void*,void*) asm("gPlySpeechVoiceToBankLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__89(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__90(void*,void*,void*,void*,void*,void*) asm("gRadarTextures");
extern "C" __attribute__((weak)) void* stub_pchat2__90(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__91(void*,void*,void*,void*,void*,void*) asm("gSpecialPedVoiceLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__91(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__92(void*,void*,void*,void*,void*,void*) asm("gSpecialPedVoiceNameLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__92(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__93(void*,void*,void*,void*,void*,void*) asm("gSpeechContextLookup");
extern "C" __attribute__((weak)) void* stub_pchat2__93(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__94(void*,void*,void*,void*,void*,void*) asm("g_bUsingAnimViewer");
extern "C" __attribute__((weak)) void* stub_pchat2__94(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__95(void*,void*,void*,void*,void*,void*) asm("isPostLoading");
extern "C" __attribute__((weak)) void* stub_pchat2__95(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__96(void*,void*,void*,void*,void*,void*) asm("pOldMatTexture");
extern "C" __attribute__((weak)) void* stub_pchat2__96(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__97(void*,void*,void*,void*,void*,void*) asm("skipMissionStartCount");
extern "C" __attribute__((weak)) void* stub_pchat2__97(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__98(void*,void*,void*,void*,void*,void*) asm("tempTimeOffset");
extern "C" __attribute__((weak)) void* stub_pchat2__98(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__103(void*,void*,void*,void*,void*,void*) asm("_ZTV14CAEAudioEntity");
extern "C" __attribute__((weak)) void* stub_pchat2__103(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__106(void*,void*,void*,void*,void*,void*) asm("_ZTV23CAEPedWeaponAudioEntity");
extern "C" __attribute__((weak)) void* stub_pchat2__106(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__108(void*,void*,void*,void*,void*,void*) asm("_ZTV32CEntitySeekPosCalculatorStandard");
extern "C" __attribute__((weak)) void* stub_pchat2__108(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__117(void*,void*,void*,void*,void*,void*) asm("_ZTV11CPedScanner");
extern "C" __attribute__((weak)) void* stub_pchat2__117(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__123(void*,void*,void*,void*,void*,void*) asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
extern "C" __attribute__((weak)) void* stub_pchat2__123(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pchat2__153(void*,void*,void*,void*,void*,void*) asm("_ZTV15CVehicleScanner");
extern "C" __attribute__((weak)) void* stub_pchat2__153(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pchat3_ batch (not yet reversed).

// Weak stub: CMenuManager::DrawWindow(CRect const&, char*, unsigned char,
// CRGBA, unsigned char, unsigned char) — prevents Font.o pulling
// MenuManager.o (whose FrontEndMenuManager static ctor crashes host tests
// via Fx_c::SetFxQuality on stub data) into PartnerChat test link.
extern "C" __attribute__((weak)) void* stub_pchat_draw_window(void*,void*,void*,void*,void*,void*)
    asm("_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh");
extern "C" __attribute__((weak)) void* stub_pchat_draw_window(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak typeinfo stub: prevents PartnerChat.o pulling TaskComplexPartner.o
// (real base ctor crashes host test on fake ped via RegisterReference).
extern "C" __attribute__((weak)) char stub_pchat_ti_partner[64]
    asm("_ZTI19CTaskComplexPartner");
extern "C" __attribute__((weak)) char stub_pchat_ti_partner[64] = {};

// Weak externals for stub_pik_ batch (not yet reversed).

// Weak externals for stub_ats_ batch (not yet reversed).

// Weak externals for stub_bkog_ batch (not yet reversed).

// Weak externals for stub_bhwm_ batch (not yet reversed).

// Weak externals for stub_bhit_ batch (not yet reversed).

// Weak externals for stub_kat_ batch (not yet reversed).

// Weak externals for stub_stk_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_stk__0(void*,void*,void*,void*,void*,void*) asm("_ZN28CPedDamageResponseCalculator21ms_fStealthKillDamageE");
extern "C" __attribute__((weak)) void* stub_stk__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_tir_ batch (not yet reversed).

// Weak externals for stub_chr_ batch (not yet reversed).

// Weak externals for stub_cue_ batch (not yet reversed).

// Weak externals for stub_cue2_ batch (not yet reversed).

// Weak externals for stub_wfdw_ batch (not yet reversed).

// Weak externals for stub_wfbus_ batch (not yet reversed).

// Weak externals for stub_ikla_ batch (not yet reversed).

// Weak externals for stub_ciw_ batch (not yet reversed).

// Weak externals for stub_gobs_ batch (not yet reversed).

// Weak externals for stub_bjk_ batch (not yet reversed).

// Weak externals for stub_dft_ batch (not yet reversed).

// Weak externals for stub_uwc_ batch (not yet reversed).

// Weak externals for stub_fle_ batch (not yet reversed).

// Weak externals for stub_fls_ batch (not yet reversed).

// Weak externals for stub_eacad_ batch (not yet reversed).

// Weak externals for stub_wstd_ batch (not yet reversed).

// Weak externals for stub_wstd2_ batch (not yet reversed).

// Weak externals for stub_gta_ batch (not yet reversed).

// Weak externals for stub_stc_ batch (not yet reversed).

// Weak externals for stub_invdis_ batch (not yet reversed).

// Weak externals for stub_tibh_ batch (not yet reversed).

// Weak externals for stub_tibo_ batch (not yet reversed).

// Weak externals for stub_tiui_ batch (not yet reversed).

// Weak externals for stub_wfp_ batch (not yet reversed).

// Weak externals for stub_arped_ batch (not yet reversed).

// Weak externals for stub_pde_ batch (not yet reversed).

// Weak externals for stub_flam_ batch (not yet reversed).

// Weak externals for stub_wcm_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wcm__0(void*,void*,void*,void*,void*,void*) asm("MI_DOLPHIN");
extern "C" __attribute__((weak)) void* stub_wcm__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wcm__1(void*,void*,void*,void*,void*,void*) asm("MI_FISH1SINGLE");
extern "C" __attribute__((weak)) void* stub_wcm__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wcm__2(void*,void*,void*,void*,void*,void*) asm("MI_FISH2SINGLE");
extern "C" __attribute__((weak)) void* stub_wcm__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wcm__3(void*,void*,void*,void*,void*,void*) asm("MI_FISH3SINGLE");
extern "C" __attribute__((weak)) void* stub_wcm__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wcm__4(void*,void*,void*,void*,void*,void*) asm("MI_TURTLE");
extern "C" __attribute__((weak)) void* stub_wcm__4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wcm2_ batch (not yet reversed).

// Weak externals for stub_wcm3_ batch (not yet reversed).

// Weak externals for stub_cor_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_cor__0(void*,void*,void*,void*,void*,void*) asm("_ZN17CRegisteredCorona6UpdateEv");
extern "C" __attribute__((weak)) void* stub_cor__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_cor__1(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather18HeadLightsSpectrumE");
extern "C" __attribute__((weak)) void* stub_cor__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wls_ batch (not yet reversed).

// Weak externals for stub_wreg_ batch (not yet reversed).

// Weak externals for stub_wrspr_ batch (not yet reversed).

// Weak externals for stub_wrsteer_ batch (not yet reversed).

// Weak externals for stub_wtc_ batch (not yet reversed).

// Weak externals for stub_wwag_ batch (not yet reversed).

// Weak externals for stub_pptpb_ batch (not yet reversed).

// Weak externals for stub_eap_ batch (not yet reversed).

// Weak externals for stub_pick_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_pick__0(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_2P_COOP");
extern "C" __attribute__((weak)) void* stub_pick__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__1(void*,void*,void*,void*,void*,void*) asm("MI_PICKUP_2P_KILLFRENZY");
extern "C" __attribute__((weak)) void* stub_pick__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__2(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic20f2PlayerStartHeadingE");
extern "C" __attribute__((weak)) void* stub_pick__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__3(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic23vec2PlayerStartLocationE");
extern "C" __attribute__((weak)) void* stub_pick__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__4(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups14StaticCamCoorsE");
extern "C" __attribute__((weak)) void* stub_pick__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__5(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups14pPlayerVehicleE");
extern "C" __attribute__((weak)) void* stub_pick__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__6(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups18DisplayHelpMessageE");
extern "C" __attribute__((weak)) void* stub_pick__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__7(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups18StaticCamStartTimeE");
extern "C" __attribute__((weak)) void* stub_pick__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__8(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups19bPickUpcamActivatedE");
extern "C" __attribute__((weak)) void* stub_pick__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_pick__9(void*,void*,void*,void*,void*,void*) asm("_ZN8CPickups20PlayerOnWeaponPickupE");
extern "C" __attribute__((weak)) void* stub_pick__9(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_elecad_ batch (not yet reversed).

// Weak externals for stub_rta_ batch (not yet reversed).

// Weak externals for stub_erev_ batch (not yet reversed).

// Weak externals for stub_erev2_ batch (not yet reversed).

// Weak externals for stub_echat_ batch (not yet reversed).

// Weak externals for stub_esveh_ batch (not yet reversed).

// Weak externals for stub_echase_ batch (not yet reversed).

// Weak externals for stub_eflee_ batch (not yet reversed).

// Weak externals for stub_evsteal_ batch (not yet reversed).

// Weak externals for stub_evthreat_ batch (not yet reversed).

// Weak externals for stub_einair_ batch (not yet reversed).

// Weak externals for stub_evdied_ batch (not yet reversed).

// Weak externals for stub_ecopcar_ batch (not yet reversed).

// Weak externals for stub_especial_ batch (not yet reversed).

// Weak externals for stub_eupside_ batch (not yet reversed).

// Weak externals for stub_eupside2_ batch (not yet reversed).

// Weak externals for stub_epwfire_ batch (not yet reversed).

// Weak externals for stub_esquiet_ batch (not yet reversed).

// Weak externals for stub_pclothes_ batch (not yet reversed).

// Weak externals for stub_diecar_ batch (not yet reversed).

// Weak externals for stub_cdmission_ batch (not yet reversed).

// Weak externals for stub_copped_ batch (not yet reversed).

// Weak externals for stub_bonemgr_ batch (not yet reversed).

// Weak externals for stub_fightctl_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_fightctl__0(void*,void*,void*,void*,void*,void*) asm("FIGHTING_MAX_HEADING_DIFF");
extern "C" __attribute__((weak)) void* stub_fightctl__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fightctl__1(void*,void*,void*,void*,void*,void*) asm("FIGHT_CONTROL_BLOCK_CHANCE");
extern "C" __attribute__((weak)) void* stub_fightctl__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fightctl__2(void*,void*,void*,void*,void*,void*) asm("FIGHT_CONTROL_BLOCK_MAXTIME");
extern "C" __attribute__((weak)) void* stub_fightctl__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fightctl__3(void*,void*,void*,void*,void*,void*) asm("FIGHT_CONTROL_BLOCK_MINTIME");
extern "C" __attribute__((weak)) void* stub_fightctl__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_fightctl__4(void*,void*,void*,void*,void*,void*) asm("FIGHT_CONTROL_TIME_TO_IDLE");
extern "C" __attribute__((weak)) void* stub_fightctl__4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_stealth_ batch (not yet reversed).

// Weak externals for stub_stealth2_ batch (not yet reversed).

// Weak externals for stub_kboat_ batch (not yet reversed).

// Weak externals for stub_standstill_ batch (not yet reversed).

// Weak externals for stub_stayplace_ batch (not yet reversed).

// Weak externals for stub_kinda_ batch (not yet reversed).

// Weak externals for stub_ducktog_ batch (not yet reversed).

// Weak externals for stub_drowncar_ batch (not yet reversed).

// Weak externals for stub_drowncar2_ batch (not yet reversed).

// Weak externals for stub_waitattr_ batch (not yet reversed).

// Weak externals for stub_useattr_ batch (not yet reversed).

// Weak externals for stub_waitbus_ batch (not yet reversed).

// Weak externals for stub_waitpizza_ batch (not yet reversed).

// Weak externals for stub_attrpwait_ batch (not yet reversed).

// Weak externals for stub_useattrp_ batch (not yet reversed).

// Weak externals for stub_usescrattr_ batch (not yet reversed).

// Weak externals for stub_ponfire_ batch (not yet reversed).

// Weak externals for stub_ikpoint_ batch (not yet reversed).

// Weak externals for stub_clearlook_ batch (not yet reversed).

// Weak externals for stub_waitarea_ batch (not yet reversed).

// Weak externals for stub_carwait_ batch (not yet reversed).

// Weak externals for stub_cargodoor_ batch (not yet reversed).

// Weak externals for stub_carsetout_ batch (not yet reversed).

// Weak externals for stub_ganghassle_ batch (not yet reversed).

// Weak externals for stub_ganghassle2_ batch (not yet reversed).

// Weak externals for stub_stareped_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_stareped__0(void*,void*,void*,void*,void*,void*) asm("_Z20IsEntityPointerValidP7CEntity");
extern "C" __attribute__((weak)) void* stub_stareped__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_signalped_ batch (not yet reversed).

// Weak externals for stub_leanveh_ batch (not yet reversed).

// Weak externals for stub_leanveh2_ batch (not yet reversed).

// Weak externals for stub_gototimed_ batch (not yet reversed).

// Weak externals for stub_shopkeeper_ batch (not yet reversed).

// Weak externals for stub_intgoto_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_intgoto__0(void*,void*,void*,void*,void*,void*) asm("_ZN27CTaskComplexFollowNodeRoute20ms_fSlowDownDistanceE");
extern "C" __attribute__((weak)) void* stub_intgoto__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_sitchair_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_sitchair__0(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit24ms_vecPedChairAnimOffsetE");
extern "C" __attribute__((weak)) void* stub_sitchair__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_liebed_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_liebed__0(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit23ms_vecPedBedLAnimOffsetE");
extern "C" __attribute__((weak)) void* stub_liebed__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_liebed__1(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit23ms_vecPedBedRAnimOffsetE");
extern "C" __attribute__((weak)) void* stub_liebed__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_pdeal_ batch (not yet reversed).

// Weak externals for stub_pdeal2_ batch (not yet reversed).

// Weak externals for stub_pgreet_ batch (not yet reversed).

// Weak externals for stub_cchat_ batch (not yet reversed).

// Weak externals for stub_duckshots_ batch (not yet reversed).

// Weak externals for stub_formation_ batch (not yet reversed).

// Weak externals for stub_aebank_ batch (not yet reversed).

// Weak externals for stub_buoy_ batch (not yet reversed).

// Weak externals for stub_carplate_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_carplate__0(void*,void*,void*,void*,void*,void*) asm("_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_");
extern "C" __attribute__((weak)) void* stub_carplate__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_roadsign_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_roadsign__0(void*,void*,void*,void*,void*,void*) asm("_Z14RpAtomicCreatev");
extern "C" __attribute__((weak)) void* stub_roadsign__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__1(void*,void*,void*,void*,void*,void*) asm("_Z16RpGeometryCreateiij");
extern "C" __attribute__((weak)) void* stub_roadsign__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__2(void*,void*,void*,void*,void*,void*) asm("_Z16RpGeometryUnlockP10RpGeometry");
extern "C" __attribute__((weak)) void* stub_roadsign__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__3(void*,void*,void*,void*,void*,void*) asm("_Z16RpMaterialCreatev");
extern "C" __attribute__((weak)) void* stub_roadsign__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__4(void*,void*,void*,void*,void*,void*) asm("_Z17RpGeometryDestroyP10RpGeometry");
extern "C" __attribute__((weak)) void* stub_roadsign__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__5(void*,void*,void*,void*,void*,void*) asm("_Z17RpMaterialDestroyP10RpMaterial");
extern "C" __attribute__((weak)) void* stub_roadsign__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__6(void*,void*,void*,void*,void*,void*) asm("_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj");
extern "C" __attribute__((weak)) void* stub_roadsign__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__7(void*,void*,void*,void*,void*,void*) asm("_Z29RpGeometryTriangleSetMaterialP10RpGeometryP10RpTriangleP10RpMaterial");
extern "C" __attribute__((weak)) void* stub_roadsign__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__8(void*,void*,void*,void*,void*,void*) asm("_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere");
extern "C" __attribute__((weak)) void* stub_roadsign__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_roadsign__9(void*,void*,void*,void*,void*,void*) asm("_Z34RpGeometryTriangleSetVertexIndicesPK10RpGeometryP10RpTrianglettt");
extern "C" __attribute__((weak)) void* stub_roadsign__9(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_mirrors_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_mirrors__0(void*,void*,void*,void*,void*,void*) asm("_Z11RenderSceneb");
extern "C" __attribute__((weak)) void* stub_mirrors__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mirrors__1(void*,void*,void*,void*,void*,void*) asm("_Z14Im2DRenderQuadfffffff");
extern "C" __attribute__((weak)) void* stub_mirrors__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mirrors__2(void*,void*,void*,void*,void*,void*) asm("_Z21emu_SetCameraPositionPf");
extern "C" __attribute__((weak)) void* stub_mirrors__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mirrors__3(void*,void*,void*,void*,void*,void*) asm("_Z22emu_SetRenderingSpherePfh");
extern "C" __attribute__((weak)) void* stub_mirrors__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_mirrors2_ batch (not yet reversed).

// Weak externals for stub_mainmenu_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_mainmenu__0(void*,void*,void*,void*,void*,void*) asm("_Z12Menu_NewGamev");
extern "C" __attribute__((weak)) void* stub_mainmenu__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mainmenu__1(void*,void*,void*,void*,void*,void*) asm("_Z13Menu_LoadSloti");
extern "C" __attribute__((weak)) void* stub_mainmenu__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mainmenu__2(void*,void*,void*,void*,void*,void*) asm("_Z14OS_FileGetDate14OSFileDataAreaPKc");
extern "C" __attribute__((weak)) void* stub_mainmenu__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_mainmenu__7(void*,void*,void*,void*,void*,void*) asm("lastSaveForResume");
extern "C" __attribute__((weak)) void* stub_mainmenu__7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wa_languagescreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wa_languagescreen__0(void*,void*,void*,void*,void*,void*) asm("ForceGermanBuild");
extern "C" __attribute__((weak)) void* stub_wa_languagescreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_languagescreen__1(void*,void*,void*,void*,void*,void*) asm("_Z18Menu_ApplyLanguagev");
extern "C" __attribute__((weak)) void* stub_wa_languagescreen__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wa_widgetracing_ batch (not yet reversed).

// Weak externals for stub_wa_widgetreplay_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wa_widgetreplay__0(void*,void*,void*,void*,void*,void*) asm("isRecording");
extern "C" __attribute__((weak)) void* stub_wa_widgetreplay__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wa_widgettapmeter_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wa_widgettapmeter__0(void*,void*,void*,void*,void*,void*) asm("_ZN7CWidget17m_pReleasedWidgetE");
extern "C" __attribute__((weak)) void* stub_wa_widgettapmeter__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wa_plantsurfpropmgr_ batch (not yet reversed).

// Weak externals for stub_wa_missioncleanup_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CCullZones22bMilitaryZonesDisabledE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CGameLogic22bScriptCoopGameGoingOnE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__5(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts13RiotIntensityE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__6(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts13ScriptSpritesE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__7(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts17StoreVehicleIndexE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__8(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts17bEnableCraneLowerE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__9(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts17bEnableCraneRaiseE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__10(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts18bScriptHasFadedOutE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__11(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts19bEnableCraneReleaseE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__12(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts19bMiniGameInProgressE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__13(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts21StoreVehicleWasRandomE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__14(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts23ScriptEffectSystemArrayE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__15(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts23ScriptSequenceTaskArrayE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__16(void*,void*,void*,void*,void*,void*) asm("_ZN13CEventGunShot29ms_fGunShotSenseRangeForRiot2E");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__18(void*,void*,void*,void*,void*,void*) asm("_ZN17CEntryExitManager12ms_bDisabledE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__20(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud23bScriptDontDisplayRadarE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__21(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud26bScriptDontDisplayAreaNameE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__22(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud29bScriptDontDisplayVehicleNameE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__23(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud31bScriptForceDisplayWithCountersE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__24(void*,void*,void*,void*,void*,void*) asm("_ZN6CStats16bShowUpdateStatsE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__25(void*,void*,void*,void*,void*,void*) asm("_ZN7CObject22bArea51SamSiteDisabledE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__26(void*,void*,void*,void*,void*,void*) asm("_ZN7CObject31bAircraftCarrierSamSiteDisabledE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__27(void*,void*,void*,void*,void*,void*) asm("_ZN8CVehicle24bDisableRemoteDetonationE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__28(void*,void*,void*,void*,void*,void*) asm("_ZN8CVehicle33bDisableRemoteDetonationOnContactE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__29(void*,void*,void*,void*,void*,void*) asm("_ZN9CGangWars32bCanTriggerGangWarWhenOnAMissionE");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__30(void*,void*,void*,void*,void*,void*) asm("gAllowScriptedFixedCameraCollision");
extern "C" __attribute__((weak)) void* stub_wa_missioncleanup__30(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wa_stuckcarcheck_ batch (not yet reversed).

// Weak externals for stub_wa_tasksimplerunanim_ batch (not yet reversed).

// Weak externals for stub_wa_stuntjumpmanager_ batch (not yet reversed).

// Weak stub restored wave A: FileLoader.o references AddOne; without it
// test_file_loader pulls StuntJumpManager.o -> Messages -> Hud -> ...
// -> Pickups.o, colliding with file_loader_shadows strong definitions.
// test_stunt_jump_manager still pulls the real TU via Init/Shutdown.

// Weak externals for stub_wa2_languagescreen_ batch (not yet reversed).

// Weak externals for stub_wa2_widgetracing_ batch (not yet reversed).

// Weak externals for stub_wa2_widgetreplay_ batch (not yet reversed).

// Weak externals for stub_wa2_widgettapmeter_ batch (not yet reversed).

// Weak externals for stub_wa2_plantsurfpropmgr_ batch (not yet reversed).

// Weak externals for stub_wa2_missioncleanup_ batch (not yet reversed).

// Weak externals for stub_wa2_stuckcarcheck_ batch (not yet reversed).

// Weak externals for stub_wa2_tasksimplerunanim_ batch (not yet reversed).

// Weak externals for stub_wa2_stuntjumpmanager_ batch (not yet reversed).

// Weak stub restored wave A: FileLoader.o references AddOne; without it
// test_file_loader pulls StuntJumpManager.o -> Messages -> Hud -> ...
// -> Pickups.o, colliding with file_loader_shadows strong definitions.
// test_stunt_jump_manager still pulls the real TU via Init/Shutdown.
extern "C" __attribute__((weak)) void* stub_wa_stunt_addone(void*,void*,void*,void*,void*,void*) asm("_ZN17CStuntJumpManager6AddOneERK9CBoundBoxS2_RK7CVectori");
extern "C" __attribute__((weak)) void* stub_wa_stunt_addone(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wb_aedatastream_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wb_aedatastream__0(void*,void*,void*,void*,void*,void*) asm("AEStreamTransformer");
extern "C" __attribute__((weak)) void* stub_wb_aedatastream__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_aedatastream__1(void*,void*,void*,void*,void*,void*) asm("_ZN20CAEStreamTransformer15TransformBufferEPvmm");
extern "C" __attribute__((weak)) void* stub_wb_aedatastream__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wb_aemp3trackloader_ batch (not yet reversed).

// Weak externals for stub_wb_aewatercannonaudioentity_ batch (not yet reversed).

// Weak externals for stub_wb_furnituremanager_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wb_furnituremanager__5(void*,void*,void*,void*,void*,void*) asm("g_currFurnitureId");
extern "C" __attribute__((weak)) void* stub_wb_furnituremanager__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_furnituremanager__6(void*,void*,void*,void*,void*,void*) asm("g_currSubGroupId");
extern "C" __attribute__((weak)) void* stub_wb_furnituremanager__6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wb_cargenerator_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wb_cargenerator__3(void*,void*,void*,void*,void*,void*) asm("_ZN21CVehicleModelInfo21SetCustomCarPlateTextEPc");
extern "C" __attribute__((weak)) void* stub_wb_cargenerator__3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wb_checkpoints_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wb_checkpoints__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CCheckpoint6RenderEv");
extern "C" __attribute__((weak)) void* stub_wb_checkpoints__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wb_roadblocks_ batch (not yet reversed).

// Weak externals for stub_wb_upsidedowncarcheck_ batch (not yet reversed).

// Weak externals for stub_wb_accidentmanager_ batch (not yet reversed).

// Weak externals for stub_wb_fire_ batch (not yet reversed).

// Weak externals for stub_wb_loadmonitor_ batch (not yet reversed).

// Weak externals for stub_wb_rope_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wb_rope__0(void*,void*,void*,void*,void*,void*) asm("MI_DEAD_TIED_COP");
extern "C" __attribute__((weak)) void* stub_wb_rope__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__1(void*,void*,void*,void*,void*,void*) asm("MI_KMB_BOMB");
extern "C" __attribute__((weak)) void* stub_wb_rope__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__2(void*,void*,void*,void*,void*,void*) asm("MI_KMB_PLANK");
extern "C" __attribute__((weak)) void* stub_wb_rope__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__3(void*,void*,void*,void*,void*,void*) asm("MI_KMB_ROCK");
extern "C" __attribute__((weak)) void* stub_wb_rope__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__4(void*,void*,void*,void*,void*,void*) asm("MI_OBJECTFORBUILDINGSITECRANE1");
extern "C" __attribute__((weak)) void* stub_wb_rope__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__5(void*,void*,void*,void*,void*,void*) asm("MI_OBJECTFORMAGNOCRANE4");
extern "C" __attribute__((weak)) void* stub_wb_rope__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__6(void*,void*,void*,void*,void*,void*) asm("MI_OBJECTFORMAGNOCRANE5");
extern "C" __attribute__((weak)) void* stub_wb_rope__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__7(void*,void*,void*,void*,void*,void*) asm("MI_QUARY_ROCK1");
extern "C" __attribute__((weak)) void* stub_wb_rope__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__8(void*,void*,void*,void*,void*,void*) asm("MI_QUARY_ROCK2");
extern "C" __attribute__((weak)) void* stub_wb_rope__8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__9(void*,void*,void*,void*,void*,void*) asm("MI_QUARY_ROCK3");
extern "C" __attribute__((weak)) void* stub_wb_rope__9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__10(void*,void*,void*,void*,void*,void*) asm("MI_WONG_DISH");
extern "C" __attribute__((weak)) void* stub_wb_rope__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_rope__11(void*,void*,void*,void*,void*,void*) asm("RopeIndices");
extern "C" __attribute__((weak)) void* stub_wb_rope__11(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak stubs restored wave B: entry symbols referenced by already-pulled
// TUs; without them test_file_loader pulls wave TUs -> Game/Hud/Pickups
// chain colliding with file_loader_shadows. Own tests pull real TUs via
// other symbols.
extern "C" __attribute__((weak)) void* stub_wb_restore_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CAEDataStream10FillBufferEPvm");
extern "C" __attribute__((weak)) void* stub_wb_restore_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CAEDataStream18GetCurrentPositionEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CAEDataStream4SeekEli");
extern "C" __attribute__((weak)) void* stub_wb_restore_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_3(void*,void*,void*,void*,void*,void*) asm("_ZN17CAEMP3TrackLoader10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_4(void*,void*,void*,void*,void*,void*) asm("_ZN17CAEMP3TrackLoader13GetDataStreamEj");
extern "C" __attribute__((weak)) void* stub_wb_restore_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_5(void*,void*,void*,void*,void*,void*) asm("_ZN17CAEMP3TrackLoaderC1Ev");
extern "C" __attribute__((weak)) void* stub_wb_restore_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_6(void*,void*,void*,void*,void*,void*) asm("_ZN17CAEMP3TrackLoaderD1Ev");
extern "C" __attribute__((weak)) void* stub_wb_restore_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_7(void*,void*,void*,void*,void*,void*) asm("_ZN18FurnitureManager_c11GetRandomIdEiih");
extern "C" __attribute__((weak)) void* stub_wb_restore_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_8(void*,void*,void*,void*,void*,void*) asm("_ZN18FurnitureManager_c12GetFurnitureEiish");
extern "C" __attribute__((weak)) void* stub_wb_restore_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_9(void*,void*,void*,void*,void*,void*) asm("_ZN18FurnitureManager_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_9(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_10(void*,void*,void*,void*,void*,void*) asm("_ZN18FurnitureManager_c4InitEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_11(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarGenerator8SwitchOnEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_12(void*,void*,void*,void*,void*,void*) asm("_ZN12CCheckpoints8DeleteCPEjt");
extern "C" __attribute__((weak)) void* stub_wb_restore_12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_13(void*,void*,void*,void*,void*,void*) asm("_ZN11CRoadBlocks18GenerateRoadBlocksEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_14(void*,void*,void*,void*,void*,void*) asm("_ZN11CRoadBlocks21ClearScriptRoadBlocksEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_15(void*,void*,void*,void*,void*,void*) asm("_ZN11CRoadBlocks4InitEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_16(void*,void*,void*,void*,void*,void*) asm("_ZN19CUpsideDownCarCheck12UpdateTimersEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_17(void*,void*,void*,void*,void*,void*) asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
extern "C" __attribute__((weak)) void* stub_wb_restore_17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_18(void*,void*,void*,void*,void*,void*) asm("_Z18GetAccidentManagerv");
extern "C" __attribute__((weak)) void* stub_wb_restore_18(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_19(void*,void*,void*,void*,void*,void*) asm("_ZN16CAccidentManager14ReportAccidentEP4CPed");
extern "C" __attribute__((weak)) void* stub_wb_restore_19(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_20(void*,void*,void*,void*,void*,void*) asm("_ZN16CAccidentManager22GetNearestFreeAccidentERK7CVectorb");
extern "C" __attribute__((weak)) void* stub_wb_restore_20(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_21(void*,void*,void*,void*,void*,void*) asm("_ZN16CAccidentManager35GetNearestFreeAccidentExceptThisOneERK7CVectorP9CAccidentb");
extern "C" __attribute__((weak)) void* stub_wb_restore_21(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_22(void*,void*,void*,void*,void*,void*) asm("_ZNK16CAccidentManager24ComputeNoOfFreeAccidentsEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_22(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_23(void*,void*,void*,void*,void*,void*) asm("_ZN5CFire10ExtinguishEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_23(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_24(void*,void*,void*,void*,void*,void*) asm("_ZN5CFire11ProcessFireEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_24(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_25(void*,void*,void*,void*,void*,void*) asm("_ZN12CLoadMonitor10BeginFrameEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_25(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_26(void*,void*,void*,void*,void*,void*) asm("_ZN12CLoadMonitor10StartTimerE9ELoadType");
extern "C" __attribute__((weak)) void* stub_wb_restore_26(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_27(void*,void*,void*,void*,void*,void*) asm("_ZN12CLoadMonitor8EndFrameEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_27(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_28(void*,void*,void*,void*,void*,void*) asm("_ZN12CLoadMonitor8EndTimerE9ELoadType");
extern "C" __attribute__((weak)) void* stub_wb_restore_28(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_29(void*,void*,void*,void*,void*,void*) asm("_ZN5CRope12PickUpObjectEP7CEntity");
extern "C" __attribute__((weak)) void* stub_wb_restore_29(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_30(void*,void*,void*,void*,void*,void*) asm("_ZN5CRope21ReleasePickedUpObjectEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_30(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_31(void*,void*,void*,void*,void*,void*) asm("_ZN5CRope23CreateHookObjectForRopeEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_31(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_32(void*,void*,void*,void*,void*,void*) asm("_ZN5CRope6RemoveEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_32(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_33(void*,void*,void*,void*,void*,void*) asm("_ZN5CRope6RenderEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_33(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wb_restore_34(void*,void*,void*,void*,void*,void*) asm("_ZN5CRope6UpdateEv");
extern "C" __attribute__((weak)) void* stub_wb_restore_34(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_eventglobalgroup_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_c_eventglobalgroup_0(void*,void*,void*,void*,void*,void*) asm("_Z19GetEventGlobalGroupv");
extern "C" __attribute__((weak)) void* stub_restore_c_eventglobalgroup_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_eventglobalgroup_1(void*,void*,void*,void*,void*,void*) asm("_ZN17CEventGlobalGroup14AddEventsToPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_c_eventglobalgroup_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_eventleaderexitedcarasdriver_ batch (not yet reversed).

// Weak externals for stub_wc_eventleaderquitenteringcarasdriver_ batch (not yet reversed).

// Weak externals for stub_wc_eventleanonvehicle_ batch (not yet reversed).

// Weak externals for stub_wc_eventpassobject_ batch (not yet reversed).

// Weak externals for stub_wc_eventplayercommandtogroup_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_c_eventplayercommandtogroup_0(void*,void*,void*,void*,void*,void*) asm("_ZN26CEventPlayerCommandToGroupC2EiP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_c_eventplayercommandtogroup_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_eventplayercommandtogroup_1(void*,void*,void*,void*,void*,void*) asm("_ZN26CEventPlayerCommandToGroupD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_c_eventplayercommandtogroup_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_informfriendseventqueue_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_0(void*,void*,void*,void*,void*,void*) asm("_ZN24CInformFriendsEventQueue3AddEP4CPedP6CEvent");
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_1(void*,void*,void*,void*,void*,void*) asm("_ZN24CInformFriendsEventQueue4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_2(void*,void*,void*,void*,void*,void*) asm("_ZN24CInformFriendsEventQueue5FlushEv");
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_3(void*,void*,void*,void*,void*,void*) asm("_ZN24CInformFriendsEventQueue7ProcessEv");
extern "C" __attribute__((weak)) void* stub_restore_c_informfriendseventqueue_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_informgroupeventqueue_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_0(void*,void*,void*,void*,void*,void*) asm("_ZN22CInformGroupEventQueue3AddEP4CPedP9CPedGroupP6CEvent");
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_1(void*,void*,void*,void*,void*,void*) asm("_ZN22CInformGroupEventQueue4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_2(void*,void*,void*,void*,void*,void*) asm("_ZN22CInformGroupEventQueue5FlushEv");
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_3(void*,void*,void*,void*,void*,void*) asm("_ZN22CInformGroupEventQueue7ProcessEv");
extern "C" __attribute__((weak)) void* stub_restore_c_informgroupeventqueue_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_fxemitterc_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wc_fxemitterc__0(void*,void*,void*,void*,void*,void*) asm("_Z16RotateVecIntoVecP5RwV3dS0_S0_");
extern "C" __attribute__((weak)) void* stub_wc_fxemitterc__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_fxinterpinfofloat_ batch (not yet reversed).

// Weak externals for stub_wc_fxmemorypool_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_0(void*,void*,void*,void*,void*,void*) asm("_ZN14FxMemoryPool_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_1(void*,void*,void*,void*,void*,void*) asm("_ZN14FxMemoryPool_c4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_2(void*,void*,void*,void*,void*,void*) asm("_ZN14FxMemoryPool_c5ResetEv");
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_3(void*,void*,void*,void*,void*,void*) asm("_ZN14FxMemoryPool_c6GetMemEii");
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_4(void*,void*,void*,void*,void*,void*) asm("_ZN14FxMemoryPool_c8OptimiseEv");
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_5(void*,void*,void*,void*,void*,void*) asm("_ZN14FxMemoryPool_cC1Ev");
extern "C" __attribute__((weak)) void* stub_restore_c_fxmemorypool_5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wc_holdeffect_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wc_holdeffect__0(void*,void*,void*,void*,void*,void*) asm("_ZN9CSprite2d13RecipNearClipE");
extern "C" __attribute__((weak)) void* stub_wc_holdeffect__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CHoldEffect4DrawEv");
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CHoldEffect7DrawAllEv");
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CHoldEffect9UpdateAllEv");
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_3(void*,void*,void*,void*,void*,void*) asm("_ZN11CHoldEffectC1EPKcb5CRGBAb");
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_4(void*,void*,void*,void*,void*,void*) asm("_ZN11CHoldEffectD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_c_holdeffect_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_settingsscreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wd_settingsscreen__0(void*,void*,void*,void*,void*,void*) asm("_ZN10GameScreenC2Ev");
extern "C" __attribute__((weak)) void* stub_wd_settingsscreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wd_settingsscreen__1(void*,void*,void*,void*,void*,void*) asm("_ZN13DisplayScreenC2Ev");
extern "C" __attribute__((weak)) void* stub_wd_settingsscreen__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_settingsscreen_0(void*,void*,void*,void*,void*,void*) asm("_ZN14SettingsScreenC2Ev");
extern "C" __attribute__((weak)) void* stub_restore_d_settingsscreen_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_tapeffect_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_d_tapeffect_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CTapEffect7DrawAllEv");
extern "C" __attribute__((weak)) void* stub_restore_d_tapeffect_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_tapeffect_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CTapEffect9UpdateAllEv");
extern "C" __attribute__((weak)) void* stub_restore_d_tapeffect_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_tapeffect_2(void*,void*,void*,void*,void*,void*) asm("_ZN10CTapEffectC1EPKc9CVector2D");
extern "C" __attribute__((weak)) void* stub_restore_d_tapeffect_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_widgetbuttonvehicleshoot_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_d_widgetbuttonvehicleshoot_0(void*,void*,void*,void*,void*,void*) asm("_ZN25CWidgetButtonVehicleShootC1EPKcRK14WidgetPosition10HIDMapping");
extern "C" __attribute__((weak)) void* stub_restore_d_widgetbuttonvehicleshoot_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_widgetraceresults_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_d_widgetraceresults_0(void*,void*,void*,void*,void*,void*) asm("_ZN18CWidgetRaceResultsC1EPKcRK14WidgetPosition");
extern "C" __attribute__((weak)) void* stub_restore_d_widgetraceresults_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_widgetregionarcadestick_ batch (not yet reversed).

// Weak externals for stub_wd_widgetregiondrivehybrid_ batch (not yet reversed).

// Weak externals for stub_wd_widgetregionflick_ batch (not yet reversed).

// Weak externals for stub_wd_widgetregionhydraulics_ batch (not yet reversed).

// Weak externals for stub_wd_widgetroulettespin_ batch (not yet reversed).

// Weak externals for stub_wd_decision_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_d_decision_0(void*,void*,void*,void*,void*,void*) asm("_ZN9CDecision3AddEiPfPi");
extern "C" __attribute__((weak)) void* stub_restore_d_decision_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_decision_1(void*,void*,void*,void*,void*,void*) asm("_ZN9CDecisionaSERKS_");
extern "C" __attribute__((weak)) void* stub_restore_d_decision_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_decision_2(void*,void*,void*,void*,void*,void*) asm("_ZNK9CDecision12MakeDecisionEibiiiiRsS0_");
extern "C" __attribute__((weak)) void* stub_restore_d_decision_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_interestingevents_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_0(void*,void*,void*,void*,void*,void*) asm("_ZN18CInterestingEvents15InvalidateEventEPK17TInterestingEvent");
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_1(void*,void*,void*,void*,void*,void*) asm("_ZN18CInterestingEvents19GetInterestingEventEv");
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_2(void*,void*,void*,void*,void*,void*) asm("_ZN18CInterestingEvents21ScanForNearbyEntitiesEv");
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_3(void*,void*,void*,void*,void*,void*) asm("_ZN18CInterestingEvents26InvalidateNonVisibleEventsEv");
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_4(void*,void*,void*,void*,void*,void*) asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_5(void*,void*,void*,void*,void*,void*) asm("g_InterestingEvents");
extern "C" __attribute__((weak)) void* stub_restore_d_interestingevents_5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wd_loadedcargroup_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_0(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup12CountMembersEv");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_1(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup12RemoveMemberEi");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_3(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup16SortBasedOnUsageEv");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_4(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup18PickLeastUsedModelEi");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_5(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup5ClearEv");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_6(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup9AddMemberEi");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_7(void*,void*,void*,void*,void*,void*) asm("_ZN15CLoadedCarGroup9GetMemberEi");
extern "C" __attribute__((weak)) void* stub_restore_d_loadedcargroup_7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_pedscriptedtaskrecord_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_0(void*,void*,void*,void*,void*,void*) asm("_ZN22CPedScriptedTaskRecord13GetVacantSlotEv");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_1(void*,void*,void*,void*,void*,void*) asm("_ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_2(void*,void*,void*,void*,void*,void*) asm("_ZN22CPedScriptedTaskRecord4LoadEv");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_3(void*,void*,void*,void*,void*,void*) asm("_ZN22CPedScriptedTaskRecord4SaveEv");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_4(void*,void*,void*,void*,void*,void*) asm("_ZN22CPedScriptedTaskRecord7ProcessEv");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecord_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_pedscriptedtaskrecorddata_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_0(void*,void*,void*,void*,void*,void*) asm("_ZN26CPedScriptedTaskRecordData14SetAsGroupTaskEP4CPediPK5CTask");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_1(void*,void*,void*,void*,void*,void*) asm("_ZN26CPedScriptedTaskRecordData24SetAsAttractorScriptTaskEP4CPediPK5CTask");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_2(void*,void*,void*,void*,void*,void*) asm("_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK19CEventScriptCommand");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_3(void*,void*,void*,void*,void*,void*) asm("_ZN26CPedScriptedTaskRecordData3SetEP4CPediPK5CTask");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_4(void*,void*,void*,void*,void*,void*) asm("_ZN26CPedScriptedTaskRecordData5FlushEv");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_5(void*,void*,void*,void*,void*,void*) asm("_ZN26CPedScriptedTaskRecordDataC1Ev");
extern "C" __attribute__((weak)) void* stub_restore_e_pedscriptedtaskrecorddata_5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_arraystate_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we_arraystate__0(void*,void*,void*,void*,void*,void*) asm("_Z13RQDrawIndexedP8RQShader10RQDrawModejPv");
extern "C" __attribute__((weak)) void* stub_we_arraystate__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__1(void*,void*,void*,void*,void*,void*) asm("_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj");
extern "C" __attribute__((weak)) void* stub_we_arraystate__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__2(void*,void*,void*,void*,void*,void*) asm("_Z16RQSetDescriptionRK25RQVertexBufferDescription");
extern "C" __attribute__((weak)) void* stub_we_arraystate__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__10(void*,void*,void*,void*,void*,void*) asm("_ZN19PreallocatedBuffers15ForceDeallocateEP13RQIndexBufferP14RQVertexBuffer");
extern "C" __attribute__((weak)) void* stub_we_arraystate__10(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__11(void*,void*,void*,void*,void*,void*) asm("_ZN9EmuShader17curSelectedShaderE");
extern "C" __attribute__((weak)) void* stub_we_arraystate__11(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__12(void*,void*,void*,void*,void*,void*) asm("curGPUResource");
extern "C" __attribute__((weak)) void* stub_we_arraystate__12(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__13(void*,void*,void*,void*,void*,void*) asm("curPreallocSource");
extern "C" __attribute__((weak)) void* stub_we_arraystate__13(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_arraystate__14(void*,void*,void*,void*,void*,void*) asm("sharingGPUResource");
extern "C" __attribute__((weak)) void* stub_we_arraystate__14(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_rqindexbuffer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__2(void*,void*,void*,void*,void*,void*) asm("_ZN14ES2IndexBuffer10curCPUSizeE");
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__3(void*,void*,void*,void*,void*,void*) asm("_ZN14ES2IndexBuffer11safeCPUSizeE");
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__4(void*,void*,void*,void*,void*,void*) asm("_ZN14ES2IndexBuffer12curCPUBufferE");
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__5(void*,void*,void*,void*,void*,void*) asm("_ZN14ES2IndexBuffer13safeCPUBufferE");
extern "C" __attribute__((weak)) void* stub_we_rqindexbuffer__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_rqindexbuffer_0(void*,void*,void*,void*,void*,void*) asm("_ZN13RQIndexBuffer3SetEPKvj");
extern "C" __attribute__((weak)) void* stub_restore_e_rqindexbuffer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_rqindexbuffer_1(void*,void*,void*,void*,void*,void*) asm("_ZN13RQIndexBuffer3SetEPS_");
extern "C" __attribute__((weak)) void* stub_restore_e_rqindexbuffer_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_rqvertexbuffer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we_rqvertexbuffer__0(void*,void*,void*,void*,void*,void*) asm("bufferChanged");
extern "C" __attribute__((weak)) void* stub_we_rqvertexbuffer__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_rqvertexbuffer_0(void*,void*,void*,void*,void*,void*) asm("_ZN14RQVertexBuffer3SetEPKvjPFvvE");
extern "C" __attribute__((weak)) void* stub_restore_e_rqvertexbuffer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_rqvertexbuffer_1(void*,void*,void*,void*,void*,void*) asm("_ZN14RQVertexBuffer3SetEPS_");
extern "C" __attribute__((weak)) void* stub_restore_e_rqvertexbuffer_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_weaponinfo_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo14FindWeaponTypeEPKc");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_3(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_4(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo18GetTargetHeadRangeEv");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_5(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo19GetWeaponReloadTimeEv");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_6(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_7(void*,void*,void*,void*,void*,void*) asm("_ZN11CWeaponInfo8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_e_weaponinfo_7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_oalbuffer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we_oalbuffer__0(void*,void*,void*,void*,void*,void*) asm("alBufferData");
extern "C" __attribute__((weak)) void* stub_we_oalbuffer__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_oalbuffer__1(void*,void*,void*,void*,void*,void*) asm("alDeleteBuffers");
extern "C" __attribute__((weak)) void* stub_we_oalbuffer__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_oalbuffer__2(void*,void*,void*,void*,void*,void*) asm("alGenBuffers");
extern "C" __attribute__((weak)) void* stub_we_oalbuffer__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_oalbuffer_0(void*,void*,void*,void*,void*,void*) asm("_ZN9OALBufferC1EPvjjj");
extern "C" __attribute__((weak)) void* stub_restore_e_oalbuffer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_loadscreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we_loadscreen__0(void*,void*,void*,void*,void*,void*) asm("_Z19Menu_DrawLoadScreenbi");
extern "C" __attribute__((weak)) void* stub_we_loadscreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_loadscreen__6(void*,void*,void*,void*,void*,void*) asm("_ZN18ConfirmationScreenD2Ev");
extern "C" __attribute__((weak)) void* stub_we_loadscreen__6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_mobilesettings_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_we_mobilesettings__0(void*,void*,void*,void*,void*,void*) asm("_Z13OS_SystemChipv");
extern "C" __attribute__((weak)) void* stub_we_mobilesettings__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_we_mobilesettings__1(void*,void*,void*,void*,void*,void*) asm("_Z15OS_SystemDevicev");
extern "C" __attribute__((weak)) void* stub_we_mobilesettings__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_mobilesettings_0(void*,void*,void*,void*,void*,void*) asm("_ZN14MobileSettings10InitializeEv");
extern "C" __attribute__((weak)) void* stub_restore_e_mobilesettings_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_mobilesettings_1(void*,void*,void*,void*,void*,void*) asm("_ZN14MobileSettings12IsLockOnModeEv");
extern "C" __attribute__((weak)) void* stub_restore_e_mobilesettings_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_mobilesettings_2(void*,void*,void*,void*,void*,void*) asm("_ZN14MobileSettings13IsFreeAimModeEv");
extern "C" __attribute__((weak)) void* stub_restore_e_mobilesettings_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_widgetbuttonentercar_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonentercar_0(void*,void*,void*,void*,void*,void*) asm("_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori");
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonentercar_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonentercar_1(void*,void*,void*,void*,void*,void*) asm("_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition");
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonentercar_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_widgetbuttonhydraulics_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonhydraulics_0(void*,void*,void*,void*,void*,void*) asm("_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition");
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonhydraulics_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_we_widgetbuttonsprint_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonsprint_0(void*,void*,void*,void*,void*,void*) asm("_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition");
extern "C" __attribute__((weak)) void* stub_restore_e_widgetbuttonsprint_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_pedlist_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_pedlist_0(void*,void*,void*,void*,void*,void*) asm("_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership");
extern "C" __attribute__((weak)) void* stub_restore_f_pedlist_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_f_pedlist_1(void*,void*,void*,void*,void*,void*) asm("_ZN8CPedList5EmptyEv");
extern "C" __attribute__((weak)) void* stub_restore_f_pedlist_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_playerrelationshiprecorder_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_playerrelationshiprecorder_0(void*,void*,void*,void*,void*,void*) asm("_Z29GetPlayerRelationshipRecorderv");
extern "C" __attribute__((weak)) void* stub_restore_f_playerrelationshiprecorder_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_f_playerrelationshiprecorder_1(void*,void*,void*,void*,void*,void*) asm("_ZN27CPlayerRelationshipRecorder27ClearRelationshipWithPlayerEPK4CPed");
extern "C" __attribute__((weak)) void* stub_restore_f_playerrelationshiprecorder_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_f_playerrelationshiprecorder_2(void*,void*,void*,void*,void*,void*) asm("_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed");
extern "C" __attribute__((weak)) void* stub_restore_f_playerrelationshiprecorder_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_taskallocatorattack_ batch (not yet reversed).

// Weak externals for stub_wf_taskallocatorkillthreatsbasic_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_taskallocatorkillthreatsbasic_0(void*,void*,void*,void*,void*,void*) asm("_ZN30CTaskAllocatorKillThreatsBasicC1EP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_f_taskallocatorkillthreatsbasic_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_f_taskallocatorkillthreatsbasic_1(void*,void*,void*,void*,void*,void*) asm("_ZN30CTaskAllocatorKillThreatsBasicC2EP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_f_taskallocatorkillthreatsbasic_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_taskallocatorkillthreatsdriveby_ batch (not yet reversed).

// Weak externals for stub_wf_taskcomplex_ batch (not yet reversed).

// Weak externals for stub_wf_taskcomplexentercarasdriver_ batch (not yet reversed).

// Weak externals for stub_wf_taskcomplexentercaraspassenger_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexentercaraspassenger_0(void*,void*,void*,void*,void*,void*) asm("_ZN31CTaskComplexEnterCarAsPassenger10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexentercaraspassenger_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexentercaraspassenger_1(void*,void*,void*,void*,void*,void*) asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexentercaraspassenger_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_taskcomplexleaveanycar_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexleaveanycar_0(void*,void*,void*,void*,void*,void*) asm("_ZN23CTaskComplexLeaveAnyCar10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexleaveanycar_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_taskcomplexopendriverdoor_ batch (not yet reversed).

// Weak externals for stub_wf_taskcomplexopenpassengerdoor_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexopenpassengerdoor_0(void*,void*,void*,void*,void*,void*) asm("_ZN29CTaskComplexOpenPassengerDoor10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexopenpassengerdoor_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wf_taskcomplexpartnershove_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexpartnershove_0(void*,void*,void*,void*,void*,void*) asm("_ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector");
extern "C" __attribute__((weak)) void* stub_restore_f_taskcomplexpartnershove_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Wave F: weak typeinfo storage for bases whose key-function TU is not
// pulled into every test link (CTaskAllocator not yet reversed as its
// own class; CTaskComplexEnterCar TU pulled only via ctor symbols).
extern "C" __attribute__((weak)) char stub_wf_ti_task_allocator[64] asm("_ZTI14CTaskAllocator");
extern "C" __attribute__((weak)) char stub_wf_ti_task_allocator[64] = {};
extern "C" __attribute__((weak)) char stub_wf_ti_enter_car[64] asm("_ZTI20CTaskComplexEnterCar");
extern "C" __attribute__((weak)) char stub_wf_ti_enter_car[64] = {};

// Wave F: weak vtable/typeinfo storage for CTaskComplex so older tests
// with strong recording stubs for its ctor/dtor/SetSubTask do not pull
// the real TU (multiple definition + transitive vtable chain).
extern "C" __attribute__((weak)) char stub_wf_vt_task_complex[256] asm("_ZTV12CTaskComplex");
extern "C" __attribute__((weak)) char stub_wf_vt_task_complex[256] = {};
extern "C" __attribute__((weak)) char stub_wf_ti_task_complex[64] asm("_ZTI12CTaskComplex");
extern "C" __attribute__((weak)) char stub_wf_ti_task_complex[64] = {};

// Weak externals for stub_wg_taskcomplexuseentryexit_ batch (not yet reversed).

// Weak externals for stub_wg_taskcomplexwanderflee_ batch (not yet reversed).

// Weak externals for stub_wg_taskcomplexwandergang_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_taskcomplexwandergang_0(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexWanderGang11CanJoinGangEv");
extern "C" __attribute__((weak)) void* stub_restore_g_taskcomplexwandergang_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_g_taskcomplexwandergang_1(void*,void*,void*,void*,void*,void*) asm("_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_g_taskcomplexwandergang_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_taskinteriorbeinshop_ batch (not yet reversed).

// Weak externals for stub_wg_tasksimpleaffectsecondarybehaviour_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimpleaffectsecondarybehaviour_0(void*,void*,void*,void*,void*,void*) asm("_ZN35CTaskSimpleAffectSecondaryBehaviourC1EbiP5CTask");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimpleaffectsecondarybehaviour_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_tasksimplecarforcepedout_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarforcepedout_0(void*,void*,void*,void*,void*,void*) asm("_ZN25CTaskSimpleCarForcePedOutC1EP8CVehiclei");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarforcepedout_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_tasksimplecarsetpedinasdriver_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinasdriver_0(void*,void*,void*,void*,void*,void*) asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinasdriver_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinasdriver_1(void*,void*,void*,void*,void*,void*) asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinasdriver_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinasdriver_2(void*,void*,void*,void*,void*,void*) asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinasdriver_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_tasksimplecarsetpedinaspassenger_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinaspassenger_0(void*,void*,void*,void*,void*,void*) asm("_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinaspassenger_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinaspassenger_1(void*,void*,void*,void*,void*,void*) asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinaspassenger_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinaspassenger_2(void*,void*,void*,void*,void*,void*) asm("_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedinaspassenger_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_tasksimplecarsetpedslowdraggedout_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wg_tasksimplecarsetpedslowdraggedout__0(void*,void*,void*,void*,void*,void*) asm("_ZN13CCarEnterExit24ms_vecPedGetUpAnimOffsetE");
extern "C" __attribute__((weak)) void* stub_wg_tasksimplecarsetpedslowdraggedout__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedslowdraggedout_0(void*,void*,void*,void*,void*,void*) asm("_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecarsetpedslowdraggedout_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_tasksimplecreatecarandgetin_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecreatecarandgetin_0(void*,void*,void*,void*,void*,void*) asm("_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimplecreatecarandgetin_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wg_tasksimpledohandsignal_ batch (not yet reversed).

// Weak externals for stub_wg_tasksimpledrown_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimpledrown_0(void*,void*,void*,void*,void*,void*) asm("_ZN16CTaskSimpleDrownC1Ev");
extern "C" __attribute__((weak)) void* stub_restore_g_tasksimpledrown_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Wave G: weak typeinfo storage for CTaskSimple (key-function TU not
// pulled into every test link).
extern "C" __attribute__((weak)) char stub_wg_ti_task_simple[64] asm("_ZTI11CTaskSimple");
extern "C" __attribute__((weak)) char stub_wg_ti_task_simple[64] = {};

// Weak externals for stub_wh_tasksimplegotopoint_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_h_tasksimplegotopoint_0(void*,void*,void*,void*,void*,void*) asm("_ZN20CTaskSimpleGoToPointD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_h_tasksimplegotopoint_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wh_tasksimplepickupentity_ batch (not yet reversed).

// Weak externals for stub_wh_tasksimplerunanimloopedmiddle_ batch (not yet reversed).

// Weak externals for stub_wh_tasksimplesetpedasautodriver_ batch (not yet reversed).

// Weak externals for stub_wh_tasksimplethrowcontrol_ batch (not yet reversed).

// Weak externals for stub_wh_tasksimplewaituntilpedisincar_ batch (not yet reversed).

// Weak externals for stub_wh_tasksimplewaituntilpedisoutcar_ batch (not yet reversed).

// Weak externals for stub_wh_widgethorseresults_ batch (not yet reversed).

// Weak externals for stub_wh_widgetpool_ batch (not yet reversed).

// Weak externals for stub_wh_gangs_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_0(void*,void*,void*,void*,void*,void*) asm("_ZN6CGangs10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_1(void*,void*,void*,void*,void*,void*) asm("_ZN6CGangs18ChooseGangPedModelEs");
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_2(void*,void*,void*,void*,void*,void*) asm("_ZN6CGangs4LoadEv");
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_3(void*,void*,void*,void*,void*,void*) asm("_ZN6CGangs4SaveEv");
extern "C" __attribute__((weak)) void* stub_restore_h_gangs_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wh_widgetregiongang_ batch (not yet reversed).

// Weak externals for stub_wh_tasksimple_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wh_tasksimple__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CTaskSimple10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_wh_tasksimple__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wh_tasksimple__1(void*,void*,void*,void*,void*,void*) asm("_ZN5CTask13MakeAbortableEP4CPediPK6CEvent");
extern "C" __attribute__((weak)) void* stub_wh_tasksimple__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_aefireaudioentity_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wi_aefireaudioentity__0(void*,void*,void*,void*,void*,void*) asm("gfFireFrequencyVariations");
extern "C" __attribute__((weak)) void* stub_wi_aefireaudioentity__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_aefireaudioentity_0(void*,void*,void*,void*,void*,void*) asm("_ZN18CAEFireAudioEntity10InitialiseEP10FxSystem_c");
extern "C" __attribute__((weak)) void* stub_restore_i_aefireaudioentity_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_aefireaudioentity_1(void*,void*,void*,void*,void*,void*) asm("_ZN18CAEFireAudioEntity13AddAudioEventEiR7CVector");
extern "C" __attribute__((weak)) void* stub_restore_i_aefireaudioentity_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_aefireaudioentity_2(void*,void*,void*,void*,void*,void*) asm("_ZN18CAEFireAudioEntity9TerminateEv");
extern "C" __attribute__((weak)) void* stub_restore_i_aefireaudioentity_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_aefrontendaudioentity_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_0(void*,void*,void*,void*,void*,void*) asm("_ZN22CAEFrontendAudioEntity13AddAudioEventEiff");
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_1(void*,void*,void*,void*,void*,void*) asm("_ZN22CAEFrontendAudioEntity19IsLoadingTuneActiveEv");
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_2(void*,void*,void*,void*,void*,void*) asm("_ZN22CAEFrontendAudioEntity22IsRadioTuneSoundActiveEv");
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_3(void*,void*,void*,void*,void*,void*) asm("_ZN22CAEFrontendAudioEntity5ResetEv");
extern "C" __attribute__((weak)) void* stub_restore_i_aefrontendaudioentity_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_dummy_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_i_dummy_0(void*,void*,void*,void*,void*,void*) asm("_ZN6CDummyD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_i_dummy_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_dummy_1(void*,void*,void*,void*,void*,void*) asm("_ZN6CDummydlEPv");
extern "C" __attribute__((weak)) void* stub_restore_i_dummy_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_dummy_2(void*,void*,void*,void*,void*,void*) asm("_ZN6CDummynwEm");
extern "C" __attribute__((weak)) void* stub_restore_i_dummy_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_placename_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wi_placename__0(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud11m_ZoneStateE");
extern "C" __attribute__((weak)) void* stub_wi_placename__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wi_placename__1(void*,void*,void*,void*,void*,void*) asm("_ZN4CHud15m_pLastZoneNameE");
extern "C" __attribute__((weak)) void* stub_wi_placename__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wi_placename__2(void*,void*,void*,void*,void*,void*) asm("_ZN5CZone17GetTranslatedNameEv");
extern "C" __attribute__((weak)) void* stub_wi_placename__2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_playerpeddata_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_i_playerpeddata_0(void*,void*,void*,void*,void*,void*) asm("_ZN14CPlayerPedData12AllocateDataEv");
extern "C" __attribute__((weak)) void* stub_restore_i_playerpeddata_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_playerpeddata_1(void*,void*,void*,void*,void*,void*) asm("_ZN14CPlayerPedData14DeAllocateDataEv");
extern "C" __attribute__((weak)) void* stub_restore_i_playerpeddata_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_playerpeddata_2(void*,void*,void*,void*,void*,void*) asm("_ZN14CPlayerPedData15SetInitialStateEv");
extern "C" __attribute__((weak)) void* stub_restore_i_playerpeddata_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_eventescalator_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wi_eventescalator__0(void*,void*,void*,void*,void*,void*) asm("MI_ESCALATORSTEP");
extern "C" __attribute__((weak)) void* stub_wi_eventescalator__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wi_eventescalator__1(void*,void*,void*,void*,void*,void*) asm("MI_ESCALATORSTEP8");
extern "C" __attribute__((weak)) void* stub_wi_eventescalator__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_eventinterioruseinfo_ batch (not yet reversed).

// Weak externals for stub_wi_eventleaderentryexit_ batch (not yet reversed).

// Weak externals for stub_wi_eventonfire_ batch (not yet reversed).

// Weak externals for stub_wi_informfriendsevent_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_i_informfriendsevent_0(void*,void*,void*,void*,void*,void*) asm("_ZN19CInformFriendsEventD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_i_informfriendsevent_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_informgroupevent_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_i_informgroupevent_0(void*,void*,void*,void*,void*,void*) asm("_ZN17CInformGroupEvent7ProcessEv");
extern "C" __attribute__((weak)) void* stub_restore_i_informgroupevent_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_informgroupevent_1(void*,void*,void*,void*,void*,void*) asm("_ZN17CInformGroupEventD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_i_informgroupevent_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wi_fxinfomanager_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_i_fxinfomanager_0(void*,void*,void*,void*,void*,void*) asm("_ZN15FxInfoManager_c17ProcessRenderInfoEffffhP12RenderInfo_t");
extern "C" __attribute__((weak)) void* stub_restore_i_fxinfomanager_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_fxinfomanager_1(void*,void*,void*,void*,void*,void*) asm("_ZN15FxInfoManager_c19ProcessEmissionInfoEfffhP14EmissionInfo_t");
extern "C" __attribute__((weak)) void* stub_restore_i_fxinfomanager_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_i_fxinfomanager_2(void*,void*,void*,void*,void*,void*) asm("_ZN15FxInfoManager_c19ProcessMovementInfoEffffhP14MovementInfo_t");
extern "C" __attribute__((weak)) void* stub_restore_i_fxinfomanager_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wj_fxinterpinfo255_ batch (not yet reversed).

// Weak externals for stub_wj_fxinterpinfo32_ batch (not yet reversed).

// Weak externals for stub_wj_fxinterpinfou255_ batch (not yet reversed).

// Weak externals for stub_wj_hudcolours_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_j_hudcolours_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CHudColours12GetIntColourEh");
extern "C" __attribute__((weak)) void* stub_restore_j_hudcolours_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_j_hudcolours_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CHudColours6GetRGBEhh");
extern "C" __attribute__((weak)) void* stub_restore_j_hudcolours_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_j_hudcolours_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CHudColours7GetRGBAEh");
extern "C" __attribute__((weak)) void* stub_restore_j_hudcolours_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wj_widgetradar_ batch (not yet reversed).

// Weak externals for stub_wj_widgetregionbasketballjump_ batch (not yet reversed).

// Weak externals for stub_wj_widgetregionpoolballinhand_ batch (not yet reversed).

// Weak externals for stub_wj_widgetregionrhythmselect_ batch (not yet reversed).

// Weak externals for stub_wj_widgetregionswiperadio_ batch (not yet reversed).

// Weak externals for stub_wj_widgetsavenotification_ batch (not yet reversed).

// Weak externals for stub_wj_tasksimplesay_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_j_tasksimplesay_0(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSimpleSay10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_j_tasksimplesay_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wj_octtreebase_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wj_octtreebase__0(void*,void*,void*,void*,void*,void*) asm("_ZL12octReducible");
extern "C" __attribute__((weak)) void* stub_wj_octtreebase__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wj_octtreebase__1(void*,void*,void*,void*,void*,void*) asm("_ZN8COctTree10ms_bFailedE");
extern "C" __attribute__((weak)) void* stub_wj_octtreebase__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wj_octtreebase__2(void*,void*,void*,void*,void*,void*) asm("_ZN8COctTree8ms_levelE");
extern "C" __attribute__((weak)) void* stub_wj_octtreebase__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_0(void*,void*,void*,void*,void*,void*) asm("_ZN12COctTreeBase11FillPaletteEPh");
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_1(void*,void*,void*,void*,void*,void*) asm("_ZN12COctTreeBase14ReduceBranchesEi");
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_2(void*,void*,void*,void*,void*,void*) asm("_ZN12COctTreeBase4InitEi");
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_3(void*,void*,void*,void*,void*,void*) asm("_ZN12COctTreeBase6InsertEhhh");
extern "C" __attribute__((weak)) void* stub_restore_j_octtreebase_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_credits_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wk_credits__0(void*,void*,void*,void*,void*,void*) asm("printingCredits");
extern "C" __attribute__((weak)) void* stub_wk_credits__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_credits_0(void*,void*,void*,void*,void*,void*) asm("_ZN8CCredits13bCreditsGoingE");
extern "C" __attribute__((weak)) void* stub_restore_k_credits_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_decisionmakertypesfileloader_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_0(void*,void*,void*,void*,void*,void*) asm("_ZN29CDecisionMakerTypesFileLoader12GetPedDMNameEiPc");
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_1(void*,void*,void*,void*,void*,void*) asm("_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi");
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_2(void*,void*,void*,void*,void*,void*) asm("_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi");
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_3(void*,void*,void*,void*,void*,void*) asm("_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv");
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_4(void*,void*,void*,void*,void*,void*) asm("_ZN29CDecisionMakerTypesFileLoader7ReStartEv");
extern "C" __attribute__((weak)) void* stub_restore_k_decisionmakertypesfileloader_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_eventcreatepartnertask_ batch (not yet reversed).

// Weak externals for stub_wk_eventdontjoinplayergroup_ batch (not yet reversed).

// Weak externals for stub_wk_eventnewgangmember_ batch (not yet reversed).

// Weak externals for stub_wk_eventscanner_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__0(void*,void*,void*,void*,void*,void*) asm("_ZN12CMentalState7ProcessERK4CPed");
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__1(void*,void*,void*,void*,void*,void*) asm("_ZN15CSexyPedScanner20ScanForSexyPedEventsERK4CPedPP7CEntityi");
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__2(void*,void*,void*,void*,void*,void*) asm("_ZN18CNearbyFireScanner18ScanForNearbyFiresERK4CPed");
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__3(void*,void*,void*,void*,void*,void*) asm("_ZN32CObjectPotentialCollisionScanner37ScanForObjectPotentialCollisionEventsERK4CPed");
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__4(void*,void*,void*,void*,void*,void*) asm("_ZN33CVehiclePotentialCollisionScanner38ScanForVehiclePotentialCollisionEventsERK4CPedPP7CEntityi");
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__6(void*,void*,void*,void*,void*,void*) asm("_ZNK29CPedPotentialCollisionScanner34ScanForPedPotentialCollisionEventsERK4CPedPS0_");
extern "C" __attribute__((weak)) void* stub_wk_eventscanner__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_eventscanner_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CEventScanner13ScanForEventsER4CPed");
extern "C" __attribute__((weak)) void* stub_restore_k_eventscanner_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_eventscanner_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CEventScanner16ScanForEventsNowERK4CPedi");
extern "C" __attribute__((weak)) void* stub_restore_k_eventscanner_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_eventscanner_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CEventScanner22m_sDeadPedWalkingTimerE");
extern "C" __attribute__((weak)) void* stub_restore_k_eventscanner_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_pedacquaintancescanner_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_k_pedacquaintancescanner_0(void*,void*,void*,void*,void*,void*) asm("_ZN23CPedAcquaintanceScanner23FindClosestAcquaintanceER4CPediPP7CEntityiRPS0_Ri");
extern "C" __attribute__((weak)) void* stub_restore_k_pedacquaintancescanner_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pedacquaintancescanner_1(void*,void*,void*,void*,void*,void*) asm("_ZN23CPedAcquaintanceScanner23ms_fThresholdDotProductE");
extern "C" __attribute__((weak)) void* stub_restore_k_pedacquaintancescanner_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pedacquaintancescanner_2(void*,void*,void*,void*,void*,void*) asm("_ZNK23CPedAcquaintanceScanner15IsScanPermittedERK4CPed");
extern "C" __attribute__((weak)) void* stub_restore_k_pedacquaintancescanner_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_pedshelterattractor_ batch (not yet reversed).

// Weak externals for stub_wk_pointlights_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wk_pointlights__0(void*,void*,void*,void*,void*,void*) asm("_Z26AddAnExtraDirectionalLightP7RpWorldffffff");
extern "C" __attribute__((weak)) void* stub_wk_pointlights__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wk_pointlights__1(void*,void*,void*,void*,void*,void*) asm("_Z28RemoveExtraDirectionalLightsP7RpWorld");
extern "C" __attribute__((weak)) void* stub_wk_pointlights__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_0(void*,void*,void*,void*,void*,void*) asm("_ZN12CPointLights27RemoveLightsAffectingObjectEv");
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_1(void*,void*,void*,void*,void*,void*) asm("_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity");
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_2(void*,void*,void*,void*,void*,void*) asm("_ZN12CPointLights7aLightsE");
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_3(void*,void*,void*,void*,void*,void*) asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_4(void*,void*,void*,void*,void*,void*) asm("_ZN12CPointLights9NumLightsE");
extern "C" __attribute__((weak)) void* stub_restore_k_pointlights_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_scripted2deffects_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_0(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects10ms_effectsE");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_1(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects12ms_userListsE");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_2(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects14GetEffectPairsEPK9C2dEffect");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_3(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects16ms_useAgainFlagsE");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_4(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_5(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_6(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_7(void*,void*,void*,void*,void*,void*) asm("_ZN18CScripted2dEffects8ms_radiiE");
extern "C" __attribute__((weak)) void* stub_restore_k_scripted2deffects_7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_skidmarks_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CSkidmarks4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CSkidmarks5ClearEv");
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_2(void*,void*,void*,void*,void*,void*) asm("_ZN10CSkidmarks6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_3(void*,void*,void*,void*,void*,void*) asm("_ZN10CSkidmarks8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_k_skidmarks_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wk_taskallocator_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wk_taskallocator__0(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools21ms_pTaskAllocatorPoolE");
extern "C" __attribute__((weak)) void* stub_wk_taskallocator__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_0(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_1(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskAllocator5AbortEv");
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_2(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskAllocatorD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_3(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskAllocatordlEPv");
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_4(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskAllocatornwEm");
extern "C" __attribute__((weak)) void* stub_restore_k_taskallocator_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_taskallocatorkillonfoot_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_l_taskallocatorkillonfoot_0(void*,void*,void*,void*,void*,void*) asm("_ZN24CTaskAllocatorKillOnFoot13AllocateTasksEP21CPedGroupIntelligence");
extern "C" __attribute__((weak)) void* stub_restore_l_taskallocatorkillonfoot_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_taskcomplexbestill_ batch (not yet reversed).

// Weak externals for stub_wl_taskcomplexdivefromattachedentityandgetup_ batch (not yet reversed).

// Weak externals for stub_wl_taskcomplexfollownoderouteshooting_ batch (not yet reversed).

// Weak externals for stub_wl_taskcomplexgotopointshooting_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_l_taskcomplexgotopointshooting_0(void*,void*,void*,void*,void*,void*) asm("_ZN29CTaskComplexGoToPointShooting10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_l_taskcomplexgotopointshooting_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_taskcomplexwanderprostitute_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wl_taskcomplexwanderprostitute__0(void*,void*,void*,void*,void*,void*) asm("_ZN26CTaskComplexWanderStandardD2Ev");
extern "C" __attribute__((weak)) void* stub_wl_taskcomplexwanderprostitute__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wl_taskcomplexwanderprostitute__1(void*,void*,void*,void*,void*,void*) asm("_ZN29CTaskComplexProstituteSolicit22ms_fMaxSolicitSpeedSqrE");
extern "C" __attribute__((weak)) void* stub_wl_taskcomplexwanderprostitute__1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_tasksimplegoto_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_0(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleGoTo16HasCircledTargetEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_1(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_2(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleGoTo6QuitIKEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_3(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleGoTo7SetUpIKEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_4(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleGoToD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplegoto_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_tasksimpletogglepedthreatscanner_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimpletogglepedthreatscanner_0(void*,void*,void*,void*,void*,void*) asm("_ZN33CTaskSimpleTogglePedThreatScanner10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimpletogglepedthreatscanner_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_tasksimplewaituntilleaderareacodesmatch_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplewaituntilleaderareacodesmatch_0(void*,void*,void*,void*,void*,void*) asm("_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10CreateTaskEv");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplewaituntilleaderareacodesmatch_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplewaituntilleaderareacodesmatch_1(void*,void*,void*,void*,void*,void*) asm("_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_l_tasksimplewaituntilleaderareacodesmatch_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_taskutilitylineuppedwithcar_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wl_taskutilitylineuppedwithcar__0(void*,void*,void*,void*,void*,void*) asm("_ZN17CVehicleAnimGroup24ComputeCriticalBlendTimeEi");
extern "C" __attribute__((weak)) void* stub_wl_taskutilitylineuppedwithcar__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_taskutilitylineuppedwithcar_0(void*,void*,void*,void*,void*,void*) asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation");
extern "C" __attribute__((weak)) void* stub_restore_l_taskutilitylineuppedwithcar_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_taskutilitylineuppedwithcar_1(void*,void*,void*,void*,void*,void*) asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_l_taskutilitylineuppedwithcar_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_watercreature_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wl_watercreature__0(void*,void*,void*,void*,void*,void*) asm("_ZN22WaterCreatureManager_c21ms_waterCreatureInfosE");
extern "C" __attribute__((weak)) void* stub_wl_watercreature__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_watercreature_0(void*,void*,void*,void*,void*,void*) asm("_ZN15WaterCreature_c4InitEiP7CVectorPS_ff");
extern "C" __attribute__((weak)) void* stub_restore_l_watercreature_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_watercreature_1(void*,void*,void*,void*,void*,void*) asm("_ZN15WaterCreature_c6UpdateEf");
extern "C" __attribute__((weak)) void* stub_restore_l_watercreature_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wl_curves_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_l_curves_0(void*,void*,void*,void*,void*,void*) asm("_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_");
extern "C" __attribute__((weak)) void* stub_restore_l_curves_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_l_curves_1(void*,void*,void*,void*,void*,void*) asm("_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff");
extern "C" __attribute__((weak)) void* stub_restore_l_curves_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wm_fxinfoemangle_ batch (not yet reversed).

// Weak externals for stub_wm_fxinfoemdir_ batch (not yet reversed).

// Weak externals for stub_wm_fxinfoemlife_ batch (not yet reversed).

// Weak externals for stub_wm_fxinfoemrate_ batch (not yet reversed).

// Weak externals for stub_wm_fxinfoemsize_ batch (not yet reversed).

// Weak externals for stub_wm_fxinfoemspeed_ batch (not yet reversed).

// Weak externals for stub_wm_briefscreen_ batch (not yet reversed).

// Weak externals for stub_wm_downloadscreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__0(void*,void*,void*,void*,void*,void*) asm("AmazonDownloadFilenames");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__1(void*,void*,void*,void*,void*,void*) asm("CurrentDownloadingError");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__2(void*,void*,void*,void*,void*,void*) asm("DownloadFileCount");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__3(void*,void*,void*,void*,void*,void*) asm("TotalDownloadPayloadMB");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__4(void*,void*,void*,void*,void*,void*) asm("TotalDownloadSizeMB");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__5(void*,void*,void*,void*,void*,void*) asm("TotalSizeDownloadedMB");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__6(void*,void*,void*,void*,void*,void*) asm("needsAmazonDownload");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__7(void*,void*,void*,void*,void*,void*) asm("startDownloadTime");
extern "C" __attribute__((weak)) void* stub_wm_downloadscreen__7(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wm_savescreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wm_savescreen__0(void*,void*,void*,void*,void*,void*) asm("UseCloudSaves");
extern "C" __attribute__((weak)) void* stub_wm_savescreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wm_statsscreen_ batch (not yet reversed).

// Weak externals for stub_wm_widgetbuttonattack_ batch (not yet reversed).

// Weak externals for stub_wm_widgetbuttonhorn_ batch (not yet reversed).

// Weak externals for stub_wn_widgetbuttonskipcutscene_ batch (not yet reversed).

// Weak externals for stub_wn_widgetlisttext_ batch (not yet reversed).

// Weak externals for stub_wn_widgetmissiontimers_ batch (not yet reversed).

// Weak externals for stub_wn_widgetregionpoolenglish_ batch (not yet reversed).

// Weak externals for stub_wn_widgetregionresponse_ batch (not yet reversed).

// Weak externals for stub_wn_widgetvitalstats_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wn_widgetvitalstats__0(void*,void*,void*,void*,void*,void*) asm("_ZN6CStats17StatReactionValueE");
extern "C" __attribute__((weak)) void* stub_wn_widgetvitalstats__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wn_rqrendertarget_ batch (not yet reversed).

// Weak externals for stub_wn_texturedatabase_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_0(void*,void*,void*,void*,void*,void*) asm("_ZN15TextureDatabase10LoadThumbsE21TextureDatabaseFormatb");
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_1(void*,void*,void*,void*,void*,void*) asm("_ZN15TextureDatabase11LoadEntriesEbb");
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_2(void*,void*,void*,void*,void*,void*) asm("_ZN15TextureDatabase14GetPNGFilenameEPcPKc");
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_3(void*,void*,void*,void*,void*,void*) asm("_ZN15TextureDatabase15LoadDataOffsetsE21TextureDatabaseFormatR8TDBArrayIjERPvb");
extern "C" __attribute__((weak)) void* stub_restore_n_texturedatabase_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wn_scriptresourcemanager_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wn_scriptresourcemanager__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CTheScripts12ScriptsArrayE");
extern "C" __attribute__((weak)) void* stub_wn_scriptresourcemanager__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_0(void*,void*,void*,void*,void*,void*) asm("_ZN22CScriptResourceManager10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_1(void*,void*,void*,void*,void*,void*) asm("_ZN22CScriptResourceManager20AddToResourceManagerEijP14CRunningScript");
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_2(void*,void*,void*,void*,void*,void*) asm("_ZN22CScriptResourceManager24HasResourceBeenRequestedEij");
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_3(void*,void*,void*,void*,void*,void*) asm("_ZN22CScriptResourceManager4LoadEv");
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_4(void*,void*,void*,void*,void*,void*) asm("_ZN22CScriptResourceManager4SaveEv");
extern "C" __attribute__((weak)) void* stub_restore_n_scriptresourcemanager_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wn_tasksimplecardrivetimed_ batch (not yet reversed).

// Weak externals for stub_wn_tasksimplepause_ batch (not yet reversed).

// Weak externals for stub_wn_fxinfoempos_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfoemrotation_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfoemweather_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfoattractline_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfoattractpt_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfocolour_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfocolourrange_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfodir_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfoflat_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfofloat_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfoforce_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfofriction_ batch (not yet reversed).

// Weak externals for stub_wo_fxinfogroundcollide_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfoheathaze_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfojitter_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfonoise_ batch (not yet reversed).

// Weak externals for stub_wp_fxinforotspeed_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfoselflit_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfosize_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfospriterect_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfotrail_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfounderwater_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfowind_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfoanimtexture_ batch (not yet reversed).

// Weak externals for stub_wp_fxinfocolourbright_ batch (not yet reversed).

// Weak externals for stub_wq_fxinfosmoke_ batch (not yet reversed).

// Weak externals for stub_wq_fxprimbp_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__0(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c12LoadTexturesEP10FxName32_ti");
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__1(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c14CreateInstanceEv");
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__2(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c15FreePrtFromPrimEP10FxSystem_c");
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__3(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c6RenderEP8RwCamerajfh");
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__4(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c6UpdateEf");
extern "C" __attribute__((weak)) void* stub_wq_fxprimbp__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_fxprimbp_0(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c11GetRWMatrixEP11RwMatrixTag");
extern "C" __attribute__((weak)) void* stub_restore_q_fxprimbp_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_fxprimbp_1(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_c4LoadEyiP10FxName32_t");
extern "C" __attribute__((weak)) void* stub_restore_q_fxprimbp_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_fxprimbp_2(void*,void*,void*,void*,void*,void*) asm("_ZN10FxPrimBP_cD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_q_fxprimbp_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wq_fxsphere_ batch (not yet reversed).

// Weak externals for stub_wq_eventacquaintancepedhatebadlylit_ batch (not yet reversed).

// Weak externals for stub_wq_eventhealthlow_ batch (not yet reversed).

// Weak externals for stub_wq_eventhealthreallylow_ batch (not yet reversed).

// Weak externals for stub_wq_eventlowangeratplayer_ batch (not yet reversed).

// Weak externals for stub_wq_eventhighangeratplayer_ batch (not yet reversed).

// Weak externals for stub_wq_aeaudioenvironment_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_0(void*,void*,void*,void*,void*,void*) asm("_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf");
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_1(void*,void*,void*,void*,void*,void*) asm("_ZN19CAEAudioEnvironment27GetDopplerRelativeFrequencyEffjjf");
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_2(void*,void*,void*,void*,void*,void*) asm("_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorP10CPlaceable");
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_3(void*,void*,void*,void*,void*,void*) asm("_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_");
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_4(void*,void*,void*,void*,void*,void*) asm("_ZN19CAEAudioEnvironment29GetDirectionalMikeAttenuationERK7CVector");
extern "C" __attribute__((weak)) void* stub_restore_q_aeaudioenvironment_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wq_aedooraudioentity_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_q_aedooraudioentity_0(void*,void*,void*,void*,void*,void*) asm("_ZN18CAEDoorAudioEntity13AddAudioEventEiP9CPhysical");
extern "C" __attribute__((weak)) void* stub_restore_q_aedooraudioentity_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_aedooraudioentity_1(void*,void*,void*,void*,void*,void*) asm("_ZN18CAEDoorAudioEntity13AddAudioEventEiR7CVectorff");
extern "C" __attribute__((weak)) void* stub_restore_q_aedooraudioentity_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_aedooraudioentity_2(void*,void*,void*,void*,void*,void*) asm("_ZN18CAEDoorAudioEntity5ResetEv");
extern "C" __attribute__((weak)) void* stub_restore_q_aedooraudioentity_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wq_furnituregroup_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wq_furnituregroup__0(void*,void*,void*,void*,void*,void*) asm("g_subGroupStore");
extern "C" __attribute__((weak)) void* stub_wq_furnituregroup__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_furnituregroup_0(void*,void*,void*,void*,void*,void*) asm("_ZN16FurnitureGroup_c11AddSubGroupEiiiiihhh");
extern "C" __attribute__((weak)) void* stub_restore_q_furnituregroup_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_q_furnituregroup_1(void*,void*,void*,void*,void*,void*) asm("_ZN16FurnitureGroup_c4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_q_furnituregroup_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wq_traindoor_ batch (not yet reversed).

// Weak externals for stub_wr_transmission_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_r_transmission_0(void*,void*,void*,void*,void*,void*) asm("_ZN13cTransmission14InitGearRatiosEv");
extern "C" __attribute__((weak)) void* stub_restore_r_transmission_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_transmission_1(void*,void*,void*,void*,void*,void*) asm("_ZN13cTransmission25CalculateGearForSimpleCarEfRh");
extern "C" __attribute__((weak)) void* stub_restore_r_transmission_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_transmission_2(void*,void*,void*,void*,void*,void*) asm("_ZN13cTransmission26CalculateDriveAccelerationERKfRhRfS1_PfS4_hh");
extern "C" __attribute__((weak)) void* stub_restore_r_transmission_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_scriptedeffectpairs_ batch (not yet reversed).

// Weak externals for stub_wr_birds_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_r_birds_0(void*,void*,void*,void*,void*,void*) asm("_ZN6CBirds13HandleGunShotEPK7CVectorS2_");
extern "C" __attribute__((weak)) void* stub_restore_r_birds_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_birds_1(void*,void*,void*,void*,void*,void*) asm("_ZN6CBirds4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_r_birds_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_birds_2(void*,void*,void*,void*,void*,void*) asm("_ZN6CBirds6RenderEv");
extern "C" __attribute__((weak)) void* stub_restore_r_birds_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_birds_3(void*,void*,void*,void*,void*,void*) asm("_ZN6CBirds6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_r_birds_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_birds_4(void*,void*,void*,void*,void*,void*) asm("_ZN6CBirds8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_r_birds_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_playerskin_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_r_playerskin_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerSkin10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_restore_r_playerskin_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_playerskin_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerSkin14GetSkinTextureEPKc");
extern "C" __attribute__((weak)) void* stub_restore_r_playerskin_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_playerskin_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlayerSkin8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_r_playerskin_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_specialfx_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wr_specialfx__0(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers14m_aMarkerArrayE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__1(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers14m_angleDiamondE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__2(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers16ms_user3dMarkersE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__3(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers18ms_directionArrowsE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__6(void*,void*,void*,void*,void*,void*) asm("_ZN12CCheckpoints13NumActiveCPtsE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__7(void*,void*,void*,void*,void*,void*) asm("_ZN12CCheckpoints15m_aCheckPtArrayE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__14(void*,void*,void*,void*,void*,void*) asm("_ZN8CMirrors11MirrorFlagsE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__14(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__15(void*,void*,void*,void*,void*,void*) asm("_ZN8CMirrors7pBufferE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__15(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__16(void*,void*,void*,void*,void*,void*) asm("_ZN8CMirrors8pZBufferE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__16(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_specialfx__17(void*,void*,void*,void*,void*,void*) asm("_ZN9CLightFxs15m_aLightFxArrayE");
extern "C" __attribute__((weak)) void* stub_wr_specialfx__17(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX14SnapShotFramesE");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX15bSnapShotActiveE");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_2(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_3(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_4(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_5(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX8bLiftCamE");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_6(void*,void*,void*,void*,void*,void*) asm("_ZN10CSpecialFX9bVideoCamE");
extern "C" __attribute__((weak)) void* stub_restore_r_specialfx_6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_marker3d_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wr_marker3d__0(void*,void*,void*,void*,void*,void*) asm("_Z14MarkerAtomicCBP8RpAtomicPv");
extern "C" __attribute__((weak)) void* stub_wr_marker3d__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_marker3d__1(void*,void*,void*,void*,void*,void*) asm("_Z22SetBrightMarkerColoursf");
extern "C" __attribute__((weak)) void* stub_wr_marker3d__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_marker3d__2(void*,void*,void*,void*,void*,void*) asm("_Z33ReSetAmbientAndDirectionalColoursv");
extern "C" __attribute__((weak)) void* stub_wr_marker3d__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_marker3d__3(void*,void*,void*,void*,void*,void*) asm("_ZN10C3dMarkers15m_pRpClumpArrayE");
extern "C" __attribute__((weak)) void* stub_wr_marker3d__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_marker3d_0(void*,void*,void*,void*,void*,void*) asm("_ZN9C3dMarker17UpdateZCoordinateE7CVectorf");
extern "C" __attribute__((weak)) void* stub_restore_r_marker3d_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_marker3d_1(void*,void*,void*,void*,void*,void*) asm("_ZN9C3dMarker6RenderEv");
extern "C" __attribute__((weak)) void* stub_restore_r_marker3d_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_marker3d_2(void*,void*,void*,void*,void*,void*) asm("_ZN9C3dMarker9AddMarkerEytfhhhhtfs");
extern "C" __attribute__((weak)) void* stub_restore_r_marker3d_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_es2texture_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wr_es2texture__1(void*,void*,void*,void*,void*,void*) asm("_ZN9RQTexture8selectedE");
extern "C" __attribute__((weak)) void* stub_wr_es2texture__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_es2texture__2(void*,void*,void*,void*,void*,void*) asm("es2TexPool");
extern "C" __attribute__((weak)) void* stub_wr_es2texture__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_es2texture__3(void*,void*,void*,void*,void*,void*) asm("glActiveTexture");
extern "C" __attribute__((weak)) void* stub_wr_es2texture__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_es2texture__4(void*,void*,void*,void*,void*,void*) asm("glBindTexture");
extern "C" __attribute__((weak)) void* stub_wr_es2texture__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wr_es2texture__5(void*,void*,void*,void*,void*,void*) asm("glDeleteTextures");
extern "C" __attribute__((weak)) void* stub_wr_es2texture__5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_texturelisting_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_r_texturelisting_0(void*,void*,void*,void*,void*,void*) asm("_ZNK14TextureListing12GetTotalSizeEv");
extern "C" __attribute__((weak)) void* stub_restore_r_texturelisting_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_texturelisting_1(void*,void*,void*,void*,void*,void*) asm("_ZNK14TextureListing13GetRLESegSizeEv");
extern "C" __attribute__((weak)) void* stub_restore_r_texturelisting_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_aestreamingdecoder_ batch (not yet reversed).

// Weak externals for stub_wr_charselectscreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_0(void*,void*,void*,void*,void*,void*) asm("_ZN16CharSelectScreen11GetMenuLeftEv");
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_1(void*,void*,void*,void*,void*,void*) asm("_ZN16CharSelectScreen6RenderEi");
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_2(void*,void*,void*,void*,void*,void*) asm("_ZN16CharSelectScreen6UpdateEf");
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_3(void*,void*,void*,void*,void*,void*) asm("_ZN16CharSelectScreenD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_r_charselectscreen_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_saveselectscreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wr_saveselectscreen__0(void*,void*,void*,void*,void*,void*) asm("_ZN19CGenericGameStorage15ms_SlotFileNameE");
extern "C" __attribute__((weak)) void* stub_wr_saveselectscreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_0(void*,void*,void*,void*,void*,void*) asm("_ZN16SaveSelectScreen13SaveSelection8GetColorEv");
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_1(void*,void*,void*,void*,void*,void*) asm("_ZN16SaveSelectScreen13SaveSelection8GetTitleEv");
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_2(void*,void*,void*,void*,void*,void*) asm("_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv");
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_3(void*,void*,void*,void*,void*,void*) asm("_ZN16SaveSelectScreen6RenderEi");
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_4(void*,void*,void*,void*,void*,void*) asm("_ZN16SaveSelectScreenD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_r_saveselectscreen_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wr_widgetbuttonbasketballshoot_ batch (not yet reversed).

// Weak externals for stub_ws_bridge_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_0(void*,void*,void*,void*,void*,void*) asm("_ZN7CBridge22ShouldLightsBeFlashingEv");
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_1(void*,void*,void*,void*,void*,void*) asm("_ZN7CBridge27ThisIsABridgeObjectMovingUpEj");
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_2(void*,void*,void*,void*,void*,void*) asm("_ZN7CBridge4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_3(void*,void*,void*,void*,void*,void*) asm("_ZN7CBridge6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_s_bridge_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ws_pedpath_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ws_pedpath__0(void*,void*,void*,void*,void*,void*) asm("_ZN6CWorld22AdvanceCurrentScanCodeEv");
extern "C" __attribute__((weak)) void* stub_ws_pedpath__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ws_setpieces_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_0(void*,void*,void*,void*,void*,void*) asm("_ZN10CSetPieces4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_1(void*,void*,void*,void*,void*,void*) asm("_ZN10CSetPieces4LoadEv");
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_2(void*,void*,void*,void*,void*,void*) asm("_ZN10CSetPieces4SaveEv");
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_3(void*,void*,void*,void*,void*,void*) asm("_ZN10CSetPieces6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_s_setpieces_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ws_eventplayercommandtogroupattack_ batch (not yet reversed).

// Weak externals for stub_ws_eventseencop_ batch (not yet reversed).

// Weak externals for stub_ws_fxprim_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_s_fxprim_0(void*,void*,void*,void*,void*,void*) asm("_ZN8FxPrim_c6EnableEh");
extern "C" __attribute__((weak)) void* stub_restore_s_fxprim_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_s_fxprim_1(void*,void*,void*,void*,void*,void*) asm("_ZN8FxPrim_cD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_s_fxprim_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ws_fxprtmult_ batch (not yet reversed).

// Weak externals for stub_ws_widgetbuttonautohydraulics_ batch (not yet reversed).

// Weak externals for stub_ws_widgetbuttonhelptext_ batch (not yet reversed).

// Weak externals for stub_ws_widgetbuttonmissioncancel_ batch (not yet reversed).

// Weak externals for stub_ws_widgetbuttonmissionstart_ batch (not yet reversed).

// Weak externals for stub_ws_widgetbuttonrocket_ batch (not yet reversed).

// Weak externals for stub_wt_widgetbuttonschool_ batch (not yet reversed).

// Weak externals for stub_wt_widgetbuttonswapweapons_ batch (not yet reversed).

// Weak externals for stub_wt_widgetbuttonswim_ batch (not yet reversed).

// Weak externals for stub_wt_widgetbuttontargeting_ batch (not yet reversed).

// Weak externals for stub_wt_widgetbuttonvcshoot_ batch (not yet reversed).

// Weak externals for stub_wt_widgetbuttonzoom_ batch (not yet reversed).

// Weak externals for stub_wt_widgetmap_ batch (not yet reversed).

// Weak externals for stub_wt_widgetregioncolorpicker_ batch (not yet reversed).

// Weak externals for stub_wt_projectile_ batch (not yet reversed).

// Weak externals for stub_wt_acquaintance_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CAcquaintance16SetAcquaintancesEij");
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CAcquaintance17SetAsAcquaintanceEij");
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CAcquaintance19ClearAsAcquaintanceEij");
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_3(void*,void*,void*,void*,void*,void*) asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
extern "C" __attribute__((weak)) void* stub_restore_t_acquaintance_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wt_es2resourcecontainer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_t_es2resourcecontainer_0(void*,void*,void*,void*,void*,void*) asm("_ZN20ES2ResourceContainer11PutResourceEjj");
extern "C" __attribute__((weak)) void* stub_restore_t_es2resourcecontainer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wt_gridref_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_t_gridref_0(void*,void*,void*,void*,void*,void*) asm("_ZN8CGridRef4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_t_gridref_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_aeglobalweaponaudioentity_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wu_aeglobalweaponaudioentity__0(void*,void*,void*,void*,void*,void*) asm("gfRocketFrequencyVariations");
extern "C" __attribute__((weak)) void* stub_wu_aeglobalweaponaudioentity__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_aeglobalweaponaudioentity__1(void*,void*,void*,void*,void*,void*) asm("pFogHorn");
extern "C" __attribute__((weak)) void* stub_wu_aeglobalweaponaudioentity__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_aeglobalweaponaudioentity__2(void*,void*,void*,void*,void*,void*) asm("pWaterfall");
extern "C" __attribute__((weak)) void* stub_wu_aeglobalweaponaudioentity__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_aeglobalweaponaudioentity_0(void*,void*,void*,void*,void*,void*) asm("_ZN26CAEGlobalWeaponAudioEntity13AddAudioEventEi11eWeaponTypeP9CPhysical");
extern "C" __attribute__((weak)) void* stub_restore_u_aeglobalweaponaudioentity_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_aeglobalweaponaudioentity_1(void*,void*,void*,void*,void*,void*) asm("_ZN26CAEGlobalWeaponAudioEntity21ServiceAmbientGunFireEv");
extern "C" __attribute__((weak)) void* stub_restore_u_aeglobalweaponaudioentity_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_aeweatheraudioentity_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wu_aeweatheraudioentity__0(void*,void*,void*,void*,void*,void*) asm("_ZN8CWeather17LightningDurationE");
extern "C" __attribute__((weak)) void* stub_wu_aeweatheraudioentity__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_aeweatheraudioentity__1(void*,void*,void*,void*,void*,void*) asm("gfThunderFrequencyVariations");
extern "C" __attribute__((weak)) void* stub_wu_aeweatheraudioentity__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_aeweatheraudioentity_0(void*,void*,void*,void*,void*,void*) asm("_ZN21CAEWeatherAudioEntity11StaticResetEv");
extern "C" __attribute__((weak)) void* stub_restore_u_aeweatheraudioentity_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_aeweatheraudioentity_1(void*,void*,void*,void*,void*,void*) asm("_ZN21CAEWeatherAudioEntity13AddAudioEventEi");
extern "C" __attribute__((weak)) void* stub_restore_u_aeweatheraudioentity_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_aeweatheraudioentity_2(void*,void*,void*,void*,void*,void*) asm("_ZN21CAEWeatherAudioEntity7ServiceEv");
extern "C" __attribute__((weak)) void* stub_restore_u_aeweatheraudioentity_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_audiozones_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones10m_aSpheresE");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones14m_aActiveBoxesE");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones16RegisterAudioBoxEPcibffffff");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_3(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones16m_NumActiveBoxesE");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_4(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones16m_aActiveSpheresE");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_5(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones18m_NumActiveSpheresE");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_6(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones19RegisterAudioSphereEPcibffff");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_6(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_7(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_7(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_8(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones6UpdateEb7CVector");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_8(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_9(void*,void*,void*,void*,void*,void*) asm("_ZN11CAudioZones8m_aBoxesE");
extern "C" __attribute__((weak)) void* stub_restore_u_audiozones_9(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_currentvehicle_ batch (not yet reversed).

// Weak externals for stub_wu_keyarray_ batch (not yet reversed).

// Weak externals for stub_wu_pcsave_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wu_pcsave__0(void*,void*,void*,void*,void*,void*) asm("_Z13OS_FileDelete14OSFileDataAreaPKc");
extern "C" __attribute__((weak)) void* stub_wu_pcsave__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_pcsave__1(void*,void*,void*,void*,void*,void*) asm("_Z17SaveGameToSCCloudiPKci");
extern "C" __attribute__((weak)) void* stub_wu_pcsave__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_pcsave__2(void*,void*,void*,void*,void*,void*) asm("_ZN19CGenericGameStorage15ms_SlotSaveDateE");
extern "C" __attribute__((weak)) void* stub_wu_pcsave__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_pcsave__3(void*,void*,void*,void*,void*,void*) asm("_ZN19CGenericGameStorage16ms_ValidSaveNameE");
extern "C" __attribute__((weak)) void* stub_wu_pcsave__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_0(void*,void*,void*,void*,void*,void*) asm("DefaultPCSaveFileName");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_1(void*,void*,void*,void*,void*,void*) asm("MarketingPCSaveFileName");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_2(void*,void*,void*,void*,void*,void*) asm("PcSaveHelper");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_3(void*,void*,void*,void*,void*,void*) asm("_ZN8C_PcSave10DeleteSlotEa");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_4(void*,void*,void*,void*,void*,void*) asm("_ZN8C_PcSave16PopulateSlotInfoEv");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_5(void*,void*,void*,void*,void*,void*) asm("_ZN8C_PcSave20GenerateGameFilenameEiPc");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_6(void*,void*,void*,void*,void*,void*) asm("_ZN8C_PcSave8SaveSlotEab");
extern "C" __attribute__((weak)) void* stub_restore_u_pcsave_6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_emergencyped_ batch (not yet reversed).

// Weak externals for stub_wu_bullettraces_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_u_bullettraces_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CBulletTraces6RenderEv");
extern "C" __attribute__((weak)) void* stub_restore_u_bullettraces_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_bullettraces_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CBulletTraces7aTracesE");
extern "C" __attribute__((weak)) void* stub_restore_u_bullettraces_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_bullettraces_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity");
extern "C" __attribute__((weak)) void* stub_restore_u_bullettraces_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_movingthings_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wu_movingthings__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CEscalator6UpdateEv");
extern "C" __attribute__((weak)) void* stub_wu_movingthings__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_movingthings_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CMovingThings4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_u_movingthings_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_movingthings_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CMovingThings6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_u_movingthings_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_movingthings_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CMovingThings8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_u_movingthings_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_occlusion_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wu_occlusion__0(void*,void*,void*,void*,void*,void*) asm("_ZN9COccluder18ProcessOneOccluderEP15CActiveOccluder");
extern "C" __attribute__((weak)) void* stub_wu_occlusion__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_0(void*,void*,void*,void*,void*,void*) asm("_ZN10COcclusion18IsPositionOccludedE7CVectorf");
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_1(void*,void*,void*,void*,void*,void*) asm("_ZN10COcclusion22ProcessBeforeRenderingEv");
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_2(void*,void*,void*,void*,void*,void*) asm("_ZN10COcclusion4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_3(void*,void*,void*,void*,void*,void*) asm("_ZN10COcclusion6AddOneEfffffffffjb");
extern "C" __attribute__((weak)) void* stub_restore_u_occlusion_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_rqvertexstate_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wu_rqvertexstate__0(void*,void*,void*,void*,void*,void*) asm("_ZN13RQIndexBuffer9curBufferE");
extern "C" __attribute__((weak)) void* stub_wu_rqvertexstate__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_rqvertexstate__1(void*,void*,void*,void*,void*,void*) asm("_ZN14RQVertexBuffer9curBufferE");
extern "C" __attribute__((weak)) void* stub_wu_rqvertexstate__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wu_rqvertexstate__2(void*,void*,void*,void*,void*,void*) asm("cachedDescription");
extern "C" __attribute__((weak)) void* stub_wu_rqvertexstate__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_rqvertexstate_0(void*,void*,void*,void*,void*,void*) asm("_ZN13RQVertexState5ApplyEPS_");
extern "C" __attribute__((weak)) void* stub_restore_u_rqvertexstate_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_rqvertexstate_1(void*,void*,void*,void*,void*,void*) asm("_ZN13RQVertexState6DeleteEPS_");
extern "C" __attribute__((weak)) void* stub_restore_u_rqvertexstate_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_u_rqvertexstate_2(void*,void*,void*,void*,void*,void*) asm("_ZN13RQVertexState8curStateE");
extern "C" __attribute__((weak)) void* stub_restore_u_rqvertexstate_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wu_scriptedeffectpair_ batch (not yet reversed).

// Weak externals for stub_wv_texturedatabaseentry_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_v_texturedatabaseentry_0(void*,void*,void*,void*,void*,void*) asm("_ZN20TextureDatabaseEntry12LoadInstanceERK23TextureListingContainer");
extern "C" __attribute__((weak)) void* stub_restore_v_texturedatabaseentry_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_texturedatabaseentry_1(void*,void*,void*,void*,void*,void*) asm("_ZN20TextureDatabaseEntry7LoadPNGEPKc");
extern "C" __attribute__((weak)) void* stub_restore_v_texturedatabaseentry_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wv_watercannon_ batch (not yet reversed).

// Weak externals for stub_wv_shotinfo_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_0(void*,void*,void*,void*,void*,void*) asm("_ZN9CShotInfo10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_1(void*,void*,void*,void*,void*,void*) asm("_ZN9CShotInfo26GetPositionOfPossibleFlameEhR7CVector");
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_2(void*,void*,void*,void*,void*,void*) asm("_ZN9CShotInfo6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_3(void*,void*,void*,void*,void*,void*) asm("_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_");
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_4(void*,void*,void*,void*,void*,void*) asm("_ZN9CShotInfo8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_v_shotinfo_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wv_taskcomplexcardrivemissionfleescene_ batch (not yet reversed).

// Weak externals for stub_wv_taskcomplexcardrivemissionkillped_ batch (not yet reversed).

// Weak externals for stub_wv_taskcomplexwandercriminal_ batch (not yet reversed).

// Weak externals for stub_wv_tasksequences_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_0(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSequences12ms_bIsOpenedE");
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_1(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSequences18CleanUpForShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_2(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSequences4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_3(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSequences4LoadEv");
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_4(void*,void*,void*,void*,void*,void*) asm("_ZN14CTaskSequences4SaveEv");
extern "C" __attribute__((weak)) void* stub_restore_v_tasksequences_4(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wv_tasksimplenone_ batch (not yet reversed).

// Weak externals for stub_wv_tasksimpleonescalator_ batch (not yet reversed).

// Weak externals for stub_wv_tasksimplesetcharignoreweaponrangeflag_ batch (not yet reversed).

// Weak externals for stub_wv_tasksimpleuninterruptable_ batch (not yet reversed).

// Weak externals for stub_wv_date_ batch (not yet reversed).

// Weak data stubs for RenderWare OpenGL globals pulled transitively
// by pipeline TUs (Wave V); real definitions not yet reversed.
extern "C" __attribute__((weak)) char stub_wv_rw_opaque_black[64] asm("_rwOpenGLOpaqueBlack");
extern "C" __attribute__((weak)) char stub_wv_rw_opaque_black[64] = {};
extern "C" __attribute__((weak)) char stub_wv_rw_lighting_enabled[64] asm("_rwOpenGLLightingEnabled");
extern "C" __attribute__((weak)) char stub_wv_rw_lighting_enabled[64] = {};
extern "C" __attribute__((weak)) char stub_wv_rw_color_material_enabled[64] asm("_rwOpenGLColorMaterialEnabled");
extern "C" __attribute__((weak)) char stub_wv_rw_color_material_enabled[64] = {};

// Weak vtable storage for screens not yet reversed, referenced by
// already-reversed screen TUs pulled transitively (Wave V).
extern "C" __attribute__((weak)) char stub_wv_vt_ok[256] asm("_ZTV8OkScreen");
extern "C" __attribute__((weak)) char stub_wv_vt_ok[256] = {};
extern "C" __attribute__((weak)) char stub_wv_vt_cloud_wait[256] asm("_ZTV15CloudWaitScreen");
extern "C" __attribute__((weak)) char stub_wv_vt_cloud_wait[256] = {};

// Weak storage/stubs for symbols referenced by TUs pulled
// transitively into small task tests (Wave V); strong definitions
// win when the owning class is reversed.
extern "C" __attribute__((weak)) char stub_wv_vt_seek_entity[512] asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE");
extern "C" __attribute__((weak)) char stub_wv_vt_seek_entity[512] = {};
extern "C" __attribute__((weak)) char stub_wv_vt_seek_calc[256] asm("_ZTV32CEntitySeekPosCalculatorXYOffset");
extern "C" __attribute__((weak)) char stub_wv_vt_seek_calc[256] = {};
extern "C" __attribute__((weak)) char stub_wv_vt_save_screen[256] asm("_ZTV10SaveScreen");
extern "C" __attribute__((weak)) char stub_wv_vt_save_screen[256] = {};
extern "C" __attribute__((weak)) char stub_wv_vt_event_hate[256] asm("_ZTV27CEventAcquaintancePedHate");
extern "C" __attribute__((weak)) char stub_wv_vt_event_hate[256] = {};
extern "C" __attribute__((weak)) char stub_wv_mi_telly[64] asm("MI_TELLY");
extern "C" __attribute__((weak)) char stub_wv_mi_telly[64] = {};
extern "C" __attribute__((weak)) void* stub_wv_event_vehicle_steal_c(void*,void*,void*,void*,void*,void*) asm("_ZN19CEventVehicleToStealC1EP8CVehicle");
extern "C" __attribute__((weak)) void* stub_wv_event_vehicle_steal_c(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wv_event_vehicle_steal_d(void*,void*,void*,void*,void*,void*) asm("_ZN19CEventVehicleToStealD1Ev");
extern "C" __attribute__((weak)) void* stub_wv_event_vehicle_steal_d(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wv_game_can_see(void*,void*,void*,void*,void*,void*) asm("_ZN5CGame24CanSeeOutSideFromCurrAreaEv");
extern "C" __attribute__((weak)) void* stub_wv_game_can_see(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wv_menu_unload(void*,void*,void*,void*,void*,void*) asm("_ZN12CMenuManager14UnloadTexturesEv");
extern "C" __attribute__((weak)) void* stub_wv_menu_unload(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wv_mobile_menu_update(void*,void*,void*,void*,void*,void*) asm("_ZN10MobileMenu6UpdateEv");
extern "C" __attribute__((weak)) void* stub_wv_mobile_menu_update(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak typeinfo storage only (NOT vtable) for
// CTaskComplexCarDriveMission: blocks archive pull of its TU into
// subclass tests; strong typeinfo wins in its own test/full lib.
extern "C" __attribute__((weak)) char stub_wv_ti_car_drive_mission[64] asm("_ZTI27CTaskComplexCarDriveMission");
extern "C" __attribute__((weak)) char stub_wv_ti_car_drive_mission[64] = {};

// Weak externals for stub_ww_dummyped_ batch (not yet reversed).

// Weak externals for stub_ww_pedstats_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_w_pedstats_0(void*,void*,void*,void*,void*,void*) asm("_ZN9CPedStats12LoadPedStatsEv");
extern "C" __attribute__((weak)) void* stub_restore_w_pedstats_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_pedstats_1(void*,void*,void*,void*,void*,void*) asm("_ZN9CPedStats14GetPedStatTypeEPc");
extern "C" __attribute__((weak)) void* stub_restore_w_pedstats_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_pedstats_2(void*,void*,void*,void*,void*,void*) asm("_ZN9CPedStats8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_w_pedstats_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ww_tasksimpleanim_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_w_tasksimpleanim_0(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
extern "C" __attribute__((weak)) void* stub_restore_w_tasksimpleanim_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_tasksimpleanim_1(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
extern "C" __attribute__((weak)) void* stub_restore_w_tasksimpleanim_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ww_cranes_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_0(void*,void*,void*,void*,void*,void*) asm("_ZN7CCranes10InitCranesEv");
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_1(void*,void*,void*,void*,void*,void*) asm("_ZN7CCranes12UpdateCranesEv");
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_2(void*,void*,void*,void*,void*,void*) asm("_ZN7CCranes31IsThisCarBeingCarriedByAnyCraneEP8CVehicle");
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_3(void*,void*,void*,void*,void*,void*) asm("_ZN7CCranes33IsThisCarBeingTargettedByAnyCraneEP8CVehicle");
extern "C" __attribute__((weak)) void* stub_restore_w_cranes_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ww_hidkeyboardpc_ batch (not yet reversed).

// Weak externals for stub_ww_taskallocatorplayercommandattack_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ww_taskallocatorplayercommandattack__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CFormation17m_DestinationPedsE");
extern "C" __attribute__((weak)) void* stub_ww_taskallocatorplayercommandattack__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ww_taskcomplexleavecaranddie_ batch (not yet reversed).

// Weak externals for stub_ww_tasksimpletriggerevent_ batch (not yet reversed).

// Weak externals for stub_ww_thecargenerators_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_ww_thecargenerators__0(void*,void*,void*,void*,void*,void*) asm("_Z15FindPlayerTraini");
extern "C" __attribute__((weak)) void* stub_ww_thecargenerators__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_0(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators18CreateCarGeneratorEffffisshhhtthh");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_1(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators19RemoveCarGeneratorsEh");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_2(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators21m_SpecialPlateHandlerE");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_3(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_4(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators4LoadEv");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_5(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators4SaveEv");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_6(void*,void*,void*,void*,void*,void*) asm("_ZN17CTheCarGenerators7ProcessEv");
extern "C" __attribute__((weak)) void* stub_restore_w_thecargenerators_6(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_ww_civilianped_ batch (not yet reversed).

// Weak externals for stub_ww_tasksimplesetchardecisionmaker_ batch (not yet reversed).

// Weak externals for stub_ww_entityscanner_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_w_entityscanner_0(void*,void*,void*,void*,void*,void*) asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
extern "C" __attribute__((weak)) void* stub_restore_w_entityscanner_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak typeinfo storage for CTaskAllocatorAttack: blocks archive
// pull of its TU into subclass test (Wave W).
extern "C" __attribute__((weak)) char stub_ww_ti_task_allocator_attack[64] asm("_ZTI20CTaskAllocatorAttack");
extern "C" __attribute__((weak)) char stub_ww_ti_task_allocator_attack[64] = {};

// Weak externals for stub_wx_door_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_x_door_0(void*,void*,void*,void*,void*,void*) asm("_ZN5CDoor13ProcessImpactEP8CVehicleR7CVectorS3_S3_");
extern "C" __attribute__((weak)) void* stub_restore_x_door_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_x_door_1(void*,void*,void*,void*,void*,void*) asm("_ZN5CDoor4OpenEf");
extern "C" __attribute__((weak)) void* stub_restore_x_door_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_x_door_2(void*,void*,void*,void*,void*,void*) asm("_ZN5CDoor7ProcessEP8CVehicleR7CVectorS3_S3_");
extern "C" __attribute__((weak)) void* stub_restore_x_door_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_x_door_3(void*,void*,void*,void*,void*,void*) asm("_ZNK5CDoor11IsFullyOpenEv");
extern "C" __attribute__((weak)) void* stub_restore_x_door_3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_x_door_4(void*,void*,void*,void*,void*,void*) asm("_ZNK5CDoor17GetAngleOpenRatioEv");
extern "C" __attribute__((weak)) void* stub_restore_x_door_4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_x_door_5(void*,void*,void*,void*,void*,void*) asm("_ZNK5CDoor8IsClosedEv");
extern "C" __attribute__((weak)) void* stub_restore_x_door_5(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wx_handobject_ batch (not yet reversed).

// Weak externals for stub_wx_widgetbuttondrop_ batch (not yet reversed).

// Weak externals for stub_wx_hidjoystickamazon_ batch (not yet reversed).

// Weak externals for stub_wx_hidjoystickandroidtv_ batch (not yet reversed).

// Weak externals for stub_wx_hidjoystickmogapro_ batch (not yet reversed).

// Weak externals for stub_wx_widgetbuttonanimatedarcade_ batch (not yet reversed).

// Weak externals for stub_wx_controlsscreen_ batch (not yet reversed).

// Weak externals for stub_wx_deletescreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wx_deletescreen__0(void*,void*,void*,void*,void*,void*) asm("_Z15Menu_DeleteSloti");
extern "C" __attribute__((weak)) void* stub_wx_deletescreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wx_hidjoystickps3_ batch (not yet reversed).

// Weak externals for stub_wx_hidjoystickxbox360_ batch (not yet reversed).

// Weak externals for stub_wx_hidjoystickxbox360standard_ batch (not yet reversed).

// Weak externals for stub_wy_yesnoscreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wy_yesnoscreen__0(void*,void*,void*,void*,void*,void*) asm("_ZN18ConfirmationScreen9GetStartYEv");
extern "C" __attribute__((weak)) void* stub_wy_yesnoscreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_yesnoscreen_0(void*,void*,void*,void*,void*,void*) asm("_ZN11YesNoScreen6NoFuncEP12SelectScreeni");
extern "C" __attribute__((weak)) void* stub_restore_y_yesnoscreen_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_yesnoscreen_1(void*,void*,void*,void*,void*,void*) asm("_ZN11YesNoScreen7YesFuncEP12SelectScreeni");
extern "C" __attribute__((weak)) void* stub_restore_y_yesnoscreen_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wy_startgamescreen_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wy_startgamescreen__0(void*,void*,void*,void*,void*,void*) asm("_Z16UpdateCloudSavesv");
extern "C" __attribute__((weak)) void* stub_wy_startgamescreen__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_startgamescreen_0(void*,void*,void*,void*,void*,void*) asm("_ZN15StartGameScreen10OnLoadGameEv");
extern "C" __attribute__((weak)) void* stub_restore_y_startgamescreen_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_startgamescreen_1(void*,void*,void*,void*,void*,void*) asm("_ZN15StartGameScreen12OnDeleteGameEv");
extern "C" __attribute__((weak)) void* stub_restore_y_startgamescreen_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_startgamescreen_2(void*,void*,void*,void*,void*,void*) asm("_ZN15StartGameScreen14OnNewGameCheckEv");
extern "C" __attribute__((weak)) void* stub_restore_y_startgamescreen_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wy_phone_ batch (not yet reversed).

// Weak externals for stub_wy_eventacquaintancepedhate_ batch (not yet reversed).

// Weak externals for stub_wy_debug_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_y_debug_0(void*,void*,void*,void*,void*,void*) asm("_ZN6CDebug19DebugInitTextBufferEv");
extern "C" __attribute__((weak)) void* stub_restore_y_debug_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wy_patrolroute_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wy_patrolroute__0(void*,void*,void*,void*,void*,void*) asm("_ZN6CPools19ms_pPatrolRoutePoolE");
extern "C" __attribute__((weak)) void* stub_wy_patrolroute__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_patrolroute_0(void*,void*,void*,void*,void*,void*) asm("_ZN12CPatrolRoute7ReverseEv");
extern "C" __attribute__((weak)) void* stub_restore_y_patrolroute_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_patrolroute_1(void*,void*,void*,void*,void*,void*) asm("_ZN12CPatrolRoutedlEPv");
extern "C" __attribute__((weak)) void* stub_restore_y_patrolroute_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_y_patrolroute_2(void*,void*,void*,void*,void*,void*) asm("_ZN12CPatrolRoutenwEm");
extern "C" __attribute__((weak)) void* stub_restore_y_patrolroute_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wy_fxinterpinfo_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_y_fxinterpinfo_0(void*,void*,void*,void*,void*,void*) asm("_ZN14FxInterpInfo_cD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_y_fxinterpinfo_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wy_taskcomplexclimb_ batch (not yet reversed).

// Weak externals for stub_wy_tasksimplecower_ batch (not yet reversed).

// Weak externals for stub_wy_tasksimplelookabout_ batch (not yet reversed).

// Weak externals for stub_wy_tasksimplefinishbrain_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wy_tasksimplefinishbrain__0(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskSimpleNoneD2Ev");
extern "C" __attribute__((weak)) void* stub_wy_tasksimplefinishbrain__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wy_tasksimplehandsup_ batch (not yet reversed).

// Weak typeinfo storage for bases of Wave Y classes pulled
// transitively (ConfirmationScreen, CEventAcquaintancePed).
extern "C" __attribute__((weak)) char stub_wy_ti_confirmation[64] asm("_ZTI18ConfirmationScreen");
extern "C" __attribute__((weak)) char stub_wy_ti_confirmation[64] = {};
extern "C" __attribute__((weak)) char stub_wy_ti_event_acq_ped[64] asm("_ZTI21CEventAcquaintancePed");
extern "C" __attribute__((weak)) char stub_wy_ti_event_acq_ped[64] = {};
extern "C" __attribute__((weak)) void* stub_wy_event_acq_lifetime(void*,void*,void*,void*,void*,void*) asm("_ZNK21CEventAcquaintancePed11GetLifeTimeEv");
extern "C" __attribute__((weak)) void* stub_wy_event_acq_lifetime(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) char stub_wy_vt_delete_screen[256] asm("_ZTV12DeleteScreen");
extern "C" __attribute__((weak)) char stub_wy_vt_delete_screen[256] = {};
extern "C" __attribute__((weak)) char stub_wy_ti_task_simple_none[64] asm("_ZTI15CTaskSimpleNone");
extern "C" __attribute__((weak)) char stub_wy_ti_task_simple_none[64] = {};

// Weak externals for stub_wz_tasksimplescratchhead_ batch (not yet reversed).

// Weak externals for stub_wz_tasksimpleuseatm_ batch (not yet reversed).

// Weak externals for stub_wz_listitem_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_z_listitem_0(void*,void*,void*,void*,void*,void*) asm("_ZN10ListItem_cD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_z_listitem_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_z_listitem_1(void*,void*,void*,void*,void*,void*) asm("_ZN10ListItem_cD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_z_listitem_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wz_mousecontrollerstate_ batch (not yet reversed).

// Weak externals for stub_wz_taskcomplexuseclosestfreescriptedattractorrun_ batch (not yet reversed).

// Weak externals for stub_wz_tasksimplehitfromfront_ batch (not yet reversed).

// Weak externals for stub_wz_tasksimplehitfromleft_ batch (not yet reversed).

// Weak externals for stub_wz_aepedweaponaudioentity_ batch (not yet reversed).

// Weak externals for stub_wz_references_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_z_references_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CReferences24RemoveReferencesToPlayerEv");
extern "C" __attribute__((weak)) void* stub_restore_z_references_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_z_references_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CReferences25PruneAllReferencesInWorldEv");
extern "C" __attribute__((weak)) void* stub_restore_z_references_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_z_references_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CReferences4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_z_references_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wz_pckeyboard_ batch (not yet reversed).

// Weak externals for stub_wz_taskcomplexuseclosestfreescriptedattractorsprint_ batch (not yet reversed).

// Weak externals for stub_wz_tasksimplehailtaxi_ batch (not yet reversed).
extern "C" __attribute__((weak)) char stub_wz_ti_ae_weapon[64] asm("_ZTI20CAEWeaponAudioEntity");
extern "C" __attribute__((weak)) char stub_wz_ti_ae_weapon[64] = {};

// Weak externals for stub_waa_tasksimplehitfromback_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehailtaxiandpause_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitfromright_ batch (not yet reversed).

// Weak externals for stub_waa_eventacquaintancepedrespect_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitbygunfromfront_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitbygunfromleft_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitbygunfromrear_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitwall_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimpledetonate_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitfrombehind_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimpleabseil_ batch (not yet reversed).

// Weak externals for stub_waa_tasksimplehitbygunfromright_ batch (not yet reversed).

// Weak externals for stub_wab_tasksimplechat_ batch (not yet reversed).

// Weak externals for stub_wab_pedgroupplacer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ab_pedgroupplacer_0(void*,void*,void*,void*,void*,void*) asm("_ZNK15CPedGroupPlacer10PlaceGroupE8ePedTypeiRK7CVectori");
extern "C" __attribute__((weak)) void* stub_restore_ab_pedgroupplacer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_eventacquaintancepeddislike_ batch (not yet reversed).

// Weak externals for stub_wab_eventacquaintancepedlike_ batch (not yet reversed).

// Weak externals for stub_wab_eventplayercommandtogroupgather_ batch (not yet reversed).

// Weak externals for stub_wab_specialplatehandler_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ab_specialplatehandler_0(void*,void*,void*,void*,void*,void*) asm("_ZN20CSpecialPlateHandler4FindEiPc");
extern "C" __attribute__((weak)) void* stub_restore_ab_specialplatehandler_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_rideanimdata_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ab_rideanimdata_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CRideAnimDataD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_ab_rideanimdata_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_escalators_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wab_escalators__0(void*,void*,void*,void*,void*,void*) asm("_ZN10CEscalator10AddThisOneERK7CVectorS2_S2_S2_bP7CEntity");
extern "C" __attribute__((weak)) void* stub_wab_escalators__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_escalators__1(void*,void*,void*,void*,void*,void*) asm("_ZN10CEscalator9SwitchOffEv");
extern "C" __attribute__((weak)) void* stub_wab_escalators__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_escalators_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CEscalators4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_ab_escalators_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_escalators_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity");
extern "C" __attribute__((weak)) void* stub_restore_ab_escalators_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_2deffect_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wab_2deffect__0(void*,void*,void*,void*,void*,void*) asm("_ZL22RpGeometry2dEffectCopyPvPKvii");
extern "C" __attribute__((weak)) void* stub_wab_2deffect__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_2deffect__1(void*,void*,void*,void*,void*,void*) asm("_ZL28RpGeometry2dEffectDestructorPvii");
extern "C" __attribute__((weak)) void* stub_wab_2deffect__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_2deffect__2(void*,void*,void*,void*,void*,void*) asm("_ZL28RpGeometry2dEffectStreamReadP8RwStreamiPvii");
extern "C" __attribute__((weak)) void* stub_wab_2deffect__2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_2deffect__3(void*,void*,void*,void*,void*,void*) asm("_ZL29RpGeometry2dEffectConstructorPvii");
extern "C" __attribute__((weak)) void* stub_wab_2deffect__3(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_2deffect__4(void*,void*,void*,void*,void*,void*) asm("_ZL29RpGeometry2dEffectStreamWriteP8RwStreamiPKvii");
extern "C" __attribute__((weak)) void* stub_wab_2deffect__4(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_2deffect__5(void*,void*,void*,void*,void*,void*) asm("_ZL31RpGeometry2dEffectStreamGetSizePKvii");
extern "C" __attribute__((weak)) void* stub_wab_2deffect__5(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_2deffect_0(void*,void*,void*,void*,void*,void*) asm("_ZN9C2dEffect29Roadsign_GetNumLinesFromFlagsE18CRoadsignAttrFlags");
extern "C" __attribute__((weak)) void* stub_restore_ab_2deffect_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_2deffect_1(void*,void*,void*,void*,void*,void*) asm("_ZN9C2dEffect30Roadsign_GetPaletteIDFromFlagsE18CRoadsignAttrFlags");
extern "C" __attribute__((weak)) void* stub_restore_ab_2deffect_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_2deffect_2(void*,void*,void*,void*,void*,void*) asm("_ZN9C2dEffect31Roadsign_GetNumLettersFromFlagsE18CRoadsignAttrFlags");
extern "C" __attribute__((weak)) void* stub_restore_ab_2deffect_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_pedplacement_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ab_pedplacement_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
extern "C" __attribute__((weak)) void* stub_restore_ab_pedplacement_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_pedplacement_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh");
extern "C" __attribute__((weak)) void* stub_restore_ab_pedplacement_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_pedplacement_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CPedPlacement21IsPositionClearOfCarsEPK4CPed");
extern "C" __attribute__((weak)) void* stub_restore_ab_pedplacement_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_planetrails_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wab_planetrails__0(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlaneTrail13RegisterPointE7CVector");
extern "C" __attribute__((weak)) void* stub_wab_planetrails__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wab_planetrails__1(void*,void*,void*,void*,void*,void*) asm("_ZN11CPlaneTrail6RenderEf");
extern "C" __attribute__((weak)) void* stub_wab_planetrails__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_planetrails_0(void*,void*,void*,void*,void*,void*) asm("_ZN12CPlaneTrails6RenderEv");
extern "C" __attribute__((weak)) void* stub_restore_ab_planetrails_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_planetrails_1(void*,void*,void*,void*,void*,void*) asm("_ZN12CPlaneTrails6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ab_planetrails_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wab_scriptedbraintaskstore_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ab_scriptedbraintaskstore_0(void*,void*,void*,void*,void*,void*) asm("_ZN23CScriptedBrainTaskStore10ms_entriesE");
extern "C" __attribute__((weak)) void* stub_restore_ab_scriptedbraintaskstore_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_scriptedbraintaskstore_1(void*,void*,void*,void*,void*,void*) asm("_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed");
extern "C" __attribute__((weak)) void* stub_restore_ab_scriptedbraintaskstore_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ab_scriptedbraintaskstore_2(void*,void*,void*,void*,void*,void*) asm("_ZN23CScriptedBrainTaskStore7SetTaskEP4CPedP5CTask");
extern "C" __attribute__((weak)) void* stub_restore_ab_scriptedbraintaskstore_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak correctly-sized storage for aArray statics: blocks archive
// pull of Escalators/PlaneTrails TUs into test_moving_things
// (its weak recording stubs must win); strong definitions win
// in their own tests (Wave AB).
extern "C" __attribute__((weak)) alignas(16) char stub_wab_escalators_aarray[0x208 * 32] asm("_ZN11CEscalators6aArrayE");
extern "C" __attribute__((weak)) alignas(16) char stub_wab_escalators_aarray[0x208 * 32] = {};
extern "C" __attribute__((weak)) alignas(16) char stub_wab_plane_trails_aarray[0x100 * 3] asm("_ZN12CPlaneTrails6aArrayE");
extern "C" __attribute__((weak)) alignas(16) char stub_wab_plane_trails_aarray[0x100 * 3] = {};

// Weak externals for stub_wac_taskcomplexwandermedic_ batch (not yet reversed).

// Weak externals for stub_wac_taskcategories_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_taskcategories_0(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskCategories13IsKillPedTaskEPK5CTaskRbS3_");
extern "C" __attribute__((weak)) void* stub_restore_ac_taskcategories_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_taskcategories_1(void*,void*,void*,void*,void*,void*) asm("_ZN15CTaskCategories15IsFollowPedTaskEPK5CTaskRbS3_");
extern "C" __attribute__((weak)) void* stub_restore_ac_taskcategories_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_hidjoystickiosextended_ batch (not yet reversed).

// Weak externals for stub_wac_watercannons_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_watercannons_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CWaterCannons4InitEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_watercannons_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_watercannons_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CWaterCannons6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_watercannons_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_watercannons_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CWaterCannons9UpdateOneEjP7CVectorS1_");
extern "C" __attribute__((weak)) void* stub_restore_ac_watercannons_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_oalbase_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_0(void*,void*,void*,void*,void*,void*) asm("_ZN7OALBase11livingCountE");
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_1(void*,void*,void*,void*,void*,void*) asm("_ZN7OALBase7ReleaseEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_2(void*,void*,void*,void*,void*,void*) asm("_ZN7OALBase8trashCanE");
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_3(void*,void*,void*,void*,void*,void*) asm("_ZN7OALBaseD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_ac_oalbase_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_planebanner_ batch (not yet reversed).

// Weak externals for stub_wac_planebanners_ batch (not yet reversed).

// Weak externals for stub_wac_renderbuffer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_renderbuffer_0(void*,void*,void*,void*,void*,void*) asm("_ZN12RenderBuffer17IndicesToBeStoredE");
extern "C" __attribute__((weak)) void* stub_restore_ac_renderbuffer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_renderbuffer_1(void*,void*,void*,void*,void*,void*) asm("_ZN12RenderBuffer18VerticesToBeStoredE");
extern "C" __attribute__((weak)) void* stub_restore_ac_renderbuffer_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_renderbuffer_2(void*,void*,void*,void*,void*,void*) asm("_ZN12RenderBuffer19RenderStuffInBufferEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_renderbuffer_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_motionblurstreaks_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wac_motionblurstreaks__0(void*,void*,void*,void*,void*,void*) asm("_ZN27CRegisteredMotionBlurStreak6RenderEv");
extern "C" __attribute__((weak)) void* stub_wac_motionblurstreaks__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_0(void*,void*,void*,void*,void*,void*) asm("_ZN18CMotionBlurStreaks14RegisterStreakEyhhhh7CVectorS0_");
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_1(void*,void*,void*,void*,void*,void*) asm("_ZN18CMotionBlurStreaks6RenderEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_2(void*,void*,void*,void*,void*,void*) asm("_ZN18CMotionBlurStreaks6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_3(void*,void*,void*,void*,void*,void*) asm("_ZN18CMotionBlurStreaks8aStreaksE");
extern "C" __attribute__((weak)) void* stub_restore_ac_motionblurstreaks_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_sharedgpuresource_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_sharedgpuresource_0(void*,void*,void*,void*,void*,void*) asm("_ZN17SharedGPUResource9ConstructEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_sharedgpuresource_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_shinytexts_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_shinytexts_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CShinyTexts11RegisterOneE7CVectorS0_S0_S0_ffffffffhhhhf");
extern "C" __attribute__((weak)) void* stub_restore_ac_shinytexts_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_shinytexts_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CShinyTexts13NumShinyTextsE");
extern "C" __attribute__((weak)) void* stub_restore_ac_shinytexts_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ac_shinytexts_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CShinyTexts6RenderEv");
extern "C" __attribute__((weak)) void* stub_restore_ac_shinytexts_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wac_texturelistingcontainer_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ac_texturelistingcontainer_0(void*,void*,void*,void*,void*,void*) asm("_ZN23TextureListingContainerD1Ev");
extern "C" __attribute__((weak)) void* stub_restore_ac_texturelistingcontainer_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_bulletinfo_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wad_bulletinfo__0(void*,void*,void*,void*,void*,void*) asm("PlayerSniperBulletEnd");
extern "C" __attribute__((weak)) void* stub_wad_bulletinfo__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wad_bulletinfo__1(void*,void*,void*,void*,void*,void*) asm("PlayerSniperBulletStart");
extern "C" __attribute__((weak)) void* stub_wad_bulletinfo__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CBulletInfo10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_1(void*,void*,void*,void*,void*,void*) asm("_ZN11CBulletInfo6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_2(void*,void*,void*,void*,void*,void*) asm("_ZN11CBulletInfo8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_2(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_3(void*,void*,void*,void*,void*,void*) asm("_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_");
extern "C" __attribute__((weak)) void* stub_restore_ad_bulletinfo_3(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_brightlights_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ad_brightlights_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CBrightLights11RegisterOneE7CVectorS0_S0_S0_hhhh");
extern "C" __attribute__((weak)) void* stub_restore_ad_brightlights_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_brightlights_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CBrightLights15NumBrightLightsE");
extern "C" __attribute__((weak)) void* stub_restore_ad_brightlights_1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_brightlights_2(void*,void*,void*,void*,void*,void*) asm("_ZN13CBrightLights23RenderOutGeometryBufferEv");
extern "C" __attribute__((weak)) void* stub_restore_ad_brightlights_2(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_hidjoystickmogapocket_ batch (not yet reversed).

// Weak externals for stub_wad_aeexplosionaudioentity_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ad_aeexplosionaudioentity_0(void*,void*,void*,void*,void*,void*) asm("_ZN23CAEExplosionAudioEntity13AddAudioEventEiR7CVectorf");
extern "C" __attribute__((weak)) void* stub_restore_ad_aeexplosionaudioentity_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_bugstarpc_ batch (not yet reversed).

// Weak externals for stub_wad_fxinfo_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ad_fxinfo_0(void*,void*,void*,void*,void*,void*) asm("_ZN8FxInfo_cD2Ev");
extern "C" __attribute__((weak)) void* stub_restore_ad_fxinfo_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_handshaker_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ad_handshaker_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CHandShaker7ProcessEf");
extern "C" __attribute__((weak)) void* stub_restore_ad_handshaker_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_hidjoystickiossimple_ batch (not yet reversed).

// Weak externals for stub_wad_taskcomplexbecop_ batch (not yet reversed).

// Weak externals for stub_wad_helicamsettings_ batch (not yet reversed).

// Weak externals for stub_wad_remote_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ad_remote_0(void*,void*,void*,void*,void*,void*) asm("_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb");
extern "C" __attribute__((weak)) void* stub_restore_ad_remote_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wad_conversationforped_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wad_conversationforped__0(void*,void*,void*,void*,void*,void*) asm("_ZN14CConversations18m_AwkwardSayStatusE");
extern "C" __attribute__((weak)) void* stub_wad_conversationforped__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_wad_conversationforped__1(void*,void*,void*,void*,void*,void*) asm("_ZN14CConversations8m_aNodesE");
extern "C" __attribute__((weak)) void* stub_wad_conversationforped__1(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_conversationforped_0(void*,void*,void*,void*,void*,void*) asm("_ZN19CConversationForPed33IsPlayerInPositionForConversationEb");
extern "C" __attribute__((weak)) void* stub_restore_ad_conversationforped_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ad_conversationforped_1(void*,void*,void*,void*,void*,void*) asm("_ZN19CConversationForPed6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ad_conversationforped_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wae_setpiece_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ae_setpiece_0(void*,void*,void*,void*,void*,void*) asm("_ZN9CSetPiece6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ae_setpiece_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wae_pedtoplayerconversations_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wae_pedtoplayerconversations__0(void*,void*,void*,void*,void*,void*) asm("_ZN14CConversations16m_aConversationsE");
extern "C" __attribute__((weak)) void* stub_wae_pedtoplayerconversations__0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ae_pedtoplayerconversations_0(void*,void*,void*,void*,void*,void*) asm("_ZN25CPedToPlayerConversations5ClearEv");
extern "C" __attribute__((weak)) void* stub_restore_ae_pedtoplayerconversations_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ae_pedtoplayerconversations_1(void*,void*,void*,void*,void*,void*) asm("_ZN25CPedToPlayerConversations6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ae_pedtoplayerconversations_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wae_eventscriptedattractor_ batch (not yet reversed).

// Weak externals for stub_wae_furnituresubgroup_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_wae_furnituresubgroup__0(void*,void*,void*,void*,void*,void*) asm("g_furnitureStore");
extern "C" __attribute__((weak)) void* stub_wae_furnituresubgroup__0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wae_coverpoint_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ae_coverpoint_0(void*,void*,void*,void*,void*,void*) asm("_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed");
extern "C" __attribute__((weak)) void* stub_restore_ae_coverpoint_0(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wae_creepingfire_ batch (not yet reversed).
extern "C" __attribute__((weak)) void* stub_restore_ae_creepingfire_0(void*,void*,void*,void*,void*,void*) asm("_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf");
extern "C" __attribute__((weak)) void* stub_restore_ae_creepingfire_0(void*,void*,void*,void*,void*,void*) { return nullptr; }
extern "C" __attribute__((weak)) void* stub_restore_ae_creepingfire_1(void*,void*,void*,void*,void*,void*) asm("_ZN13CCreepingFire6UpdateEv");
extern "C" __attribute__((weak)) void* stub_restore_ae_creepingfire_1(void*,void*,void*,void*,void*,void*) { return nullptr; }

// Weak externals for stub_wae_profile_ batch (not yet reversed).

// Weak externals for stub_wae_eventpedcollisionwithplayer_ batch (not yet reversed).

// Weak externals for stub_wae_eventplayercollisionwithped_ batch (not yet reversed).

// Weak externals for stub_wae_eventvehicledamageweapon_ batch (not yet reversed).

// Weak externals for stub_wae_decisionsimple_ batch (not yet reversed).

// Weak externals for stub_wae_pedpizzaattractor_ batch (not yet reversed).
