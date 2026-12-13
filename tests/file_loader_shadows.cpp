// Weak shadows preventing archive pull of ModelInfo/BaseModelInfo/
// AnimManager/Streaming TUs into test_file_loader, which stubs those
// classes strongly. Linked only into test_file_loader.
#define WEAK __attribute__((weak))
WEAK void* stub_shadow_AddImageToList(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming14AddImageToListEPKcb");
WEAK void* stub_shadow_AddImageToList(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_GetModelInfo3(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo12GetModelInfoEPKcii");
WEAK void* stub_shadow_GetModelInfo3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_AsAtomic(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo20AsAtomicModelInfoPtrEv");
WEAK void* stub_shadow_AsAtomic(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_Uncompress(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
WEAK void* stub_shadow_Uncompress(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow0_0(void*, void*, void*, void*, void*, void*) asm("_ZN14CTempColModels17ms_colModelCutObjE"); // CTempColModels::ms_colModelCutObj
WEAK void* stub_shadow0_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow0_1(void*, void*, void*, void*, void*, void*) asm("_ZTV13CPedModelInfo"); // vtable for CPedModelInfo
WEAK void* stub_shadow0_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow1_0(void*, void*, void*, void*, void*, void*) asm("_ZTV16CWeaponModelInfo"); // vtable for CWeaponModelInfo
WEAK void* stub_shadow1_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow2_0(void*, void*, void*, void*, void*, void*) asm("_ZTV14CTimeModelInfo"); // vtable for CTimeModelInfo
WEAK void* stub_shadow2_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow3_0(void*, void*, void*, void*, void*, void*) asm("_ZTV17CLodTimeModelInfo"); // vtable for CLodTimeModelInfo
WEAK void* stub_shadow3_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_Init2(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming5Init2Ev");
WEAK void* stub_shadow_Init2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_AddWeapon(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo14AddWeaponModelEi");
WEAK void* stub_shadow_AddWeapon(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_GetTimeInfo(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo11GetTimeInfoEv");
WEAK void* stub_shadow_GetTimeInfo(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_GetAnimBlockIdx(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
WEAK void* stub_shadow_GetAnimBlockIdx(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_0(void*, void*, void*, void*, void*, void*) asm("_Z12SortRequestsPP14CStreamingInfoS1_");
WEAK void* stub_shadow_all_0(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_1(void*, void*, void*, void*, void*, void*) asm("_Z14CompareRequestPKvS0_");
WEAK void* stub_shadow_all_1(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_2(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI14CompressedQuatEvPT_");
WEAK void* stub_shadow_all_2(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_3(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI14QuaternionDataEvPT_");
WEAK void* stub_shadow_all_3(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_4(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI16CompressedVectorEvPT_");
WEAK void* stub_shadow_all_4(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_5(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI18CAnimBlendKeyFrameEvPT_");
WEAK void* stub_shadow_all_5(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_6(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI25CAnimBlendKeyFrameNoTransEvPT_");
WEAK void* stub_shadow_all_6(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_7(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI28CCompressedAnimBlendKeyFrameEvPT_");
WEAK void* stub_shadow_all_7(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_8(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessI35CCompressedAnimBlendKeyFrameNoTransEvPT_");
WEAK void* stub_shadow_all_8(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_9(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessIN12CAnimManager10CIFFRTSKeyEEvPT_");
WEAK void* stub_shadow_all_9(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_10(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessIN12CAnimManager12CIFFAnimDataEEvPT_");
WEAK void* stub_shadow_all_10(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_11(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessIN12CAnimManager8CIFFRKeyEEvPT_");
WEAK void* stub_shadow_all_11(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_12(void*, void*, void*, void*, void*, void*) asm("_Z14SwapEndiannessIN12CAnimManager9CIFFRTKeyEEvPT_");
WEAK void* stub_shadow_all_12(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_13(void*, void*, void*, void*, void*, void*) asm("_Z22ConvertPedNode2BoneTagi");
WEAK void* stub_shadow_all_13(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_14(void*, void*, void*, void*, void*, void*) asm("_Z23ConvertBoneTag2BoneNamei");
WEAK void* stub_shadow_all_14(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_15(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo10InitialiseEv");
WEAK void* stub_shadow_all_15(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_16(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo10IsBmxModelEi");
WEAK void* stub_shadow_all_16(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_17(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo10IsCarModelEi");
WEAK void* stub_shadow_all_17(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_18(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo11AddPedModelEi");
WEAK void* stub_shadow_all_18(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_19(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo11IsBikeModelEi");
WEAK void* stub_shadow_all_19(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_20(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo11IsBoatModelEi");
WEAK void* stub_shadow_all_20(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_21(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo11IsHeliModelEi");
WEAK void* stub_shadow_all_21(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_22(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo12AddTimeModelEi");
WEAK void* stub_shadow_all_22(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_23(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo12IsPlaneModelEi");
WEAK void* stub_shadow_all_23(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_24(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo12IsTrainModelEi");
WEAK void* stub_shadow_all_24(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_25(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo13AddClumpModelEi");
WEAK void* stub_shadow_all_25(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_26(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo14AddAtomicModelEi");
WEAK void* stub_shadow_all_26(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_27(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo14IsTrailerModelEi");
WEAK void* stub_shadow_all_27(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_28(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo15AddLodTimeModelEi");
WEAK void* stub_shadow_all_28(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_29(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo15AddVehicleModelEi");
WEAK void* stub_shadow_all_29(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_30(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo15IsQuadBikeModelEi");
WEAK void* stub_shadow_all_30(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_31(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo15ReInit2dEffectsEv");
WEAK void* stub_shadow_all_31(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_32(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo16GetModelInfoFastEP21CModelInfoAcceleratorPKcPi");
WEAK void* stub_shadow_all_32(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_33(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo16IsFakePlaneModelEi");
WEAK void* stub_shadow_all_33(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_34(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo17AddLodAtomicModelEi");
WEAK void* stub_shadow_all_34(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_35(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo18GetModelInfoUInt16EPKcPt");
WEAK void* stub_shadow_all_35(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_36(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo18IsVehicleModelTypeEi");
WEAK void* stub_shadow_all_36(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_37(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo19IsMonsterTruckModelEi");
WEAK void* stub_shadow_all_37(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_38(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo20AddDamageAtomicModelEi");
WEAK void* stub_shadow_all_38(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_39(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo24PrintModelInfoStoreUsageEv");
WEAK void* stub_shadow_all_39(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_40(void*, void*, void*, void*, void*, void*) asm("_ZN10CModelInfo8ShutDownEv");
WEAK void* stub_shadow_all_40(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_41(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming10ClearSlotsEi");
WEAK void* stub_shadow_all_41(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_42(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming10IsVeryBusyEv");
WEAK void* stub_shadow_all_42(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_43(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming10ms_channelE");
WEAK void* stub_shadow_all_43(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_44(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming11ReadIniFileEv");
WEAK void* stub_shadow_all_44(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_45(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming11RequestFileEiiiii");
WEAK void* stub_shadow_all_45(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_46(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming12ms_imageSizeE");
WEAK void* stub_shadow_all_46(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_47(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13FlushChannelsEv");
WEAK void* stub_shadow_all_47(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_48(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13InitImageListEv");
WEAK void* stub_shadow_all_48(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_49(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13IsInitialisedEv");
WEAK void* stub_shadow_all_49(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_50(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13RetryLoadFileEi");
WEAK void* stub_shadow_all_50(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_51(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13ms_imageSizesE");
WEAK void* stub_shadow_all_51(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_52(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13ms_memoryUsedE");
WEAK void* stub_shadow_all_52(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_53(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13ms_oldSectorXE");
WEAK void* stub_shadow_all_53(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_54(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13ms_oldSectorYE");
WEAK void* stub_shadow_all_54(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_55(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming13ms_pedsLoadedE");
WEAK void* stub_shadow_all_55(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_56(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming14GetDiscInDriveEv");
WEAK void* stub_shadow_all_56(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_57(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming14GetModelCDNameEi");
WEAK void* stub_shadow_all_57(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_58(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming14RemoveCarModelEi");
WEAK void* stub_shadow_all_58(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_59(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming14m_bBoatsNeededE");
WEAK void* stub_shadow_all_59(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_60(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming14ms_loadedGangsE");
WEAK void* stub_shadow_all_60(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_61(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15ClearFlagForAllEj");
WEAK void* stub_shadow_all_61(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_62(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15DisableCopBikesEb");
WEAK void* stub_shadow_all_62(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_63(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15GetNextFileOnCdEib");
WEAK void* stub_shadow_all_63(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_64(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15LoadCdDirectoryEPKci");
WEAK void* stub_shadow_all_64(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_65(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15LoadCdDirectoryEv");
WEAK void* stub_shadow_all_65(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_66(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15LoadZoneVehicleERK7CVector");
WEAK void* stub_shadow_all_66(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_67(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15StreamCopModelsEi");
WEAK void* stub_shadow_all_67(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_68(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15StreamOneNewCarEv");
WEAK void* stub_shadow_all_68(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_69(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15ms_channelErrorE");
WEAK void* stub_shadow_all_69(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_70(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15ms_imageOffsetsE");
WEAK void* stub_shadow_all_70(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_71(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming15ms_lastCullZoneE");
WEAK void* stub_shadow_all_71(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_72(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16FlushRequestListEv");
WEAK void* stub_shadow_all_72(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_73(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16GetCdImageOffsetEi");
WEAK void* stub_shadow_all_73(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_74(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16PurgeRequestListEv");
WEAK void* stub_shadow_all_74(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_75(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16RequestAllModelsEv");
WEAK void* stub_shadow_all_75(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_76(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16UpdateMemoryUsedEv");
WEAK void* stub_shadow_all_76(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_77(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16ms_lastImageReadE");
WEAK void* stub_shadow_all_77(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_78(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming16ms_numPedsLoadedE");
WEAK void* stub_shadow_all_78(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_79(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming17GetGta3ImageIndexEv");
WEAK void* stub_shadow_all_79(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_80(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming17IsObjectInCdImageEi");
WEAK void* stub_shadow_all_80(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_81(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming17ms_bIsInitialisedE");
WEAK void* stub_shadow_all_81(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_82(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming17ms_loadedGangCarsE");
WEAK void* stub_shadow_all_82(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_83(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming17ms_pEndLoadedListE");
WEAK void* stub_shadow_all_83(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_84(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming17ms_vehiclesLoadedE");
WEAK void* stub_shadow_all_84(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_85(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18DeleteAllRwObjectsEv");
WEAK void* stub_shadow_all_85(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_86(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18GetDefaultCopModelEv");
WEAK void* stub_shadow_all_86(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_87(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18LoadSceneCollisionERK7CVector");
WEAK void* stub_shadow_all_87(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_88(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18PlayerIsFlyingFastEv");
WEAK void* stub_shadow_all_88(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_89(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18RemoveBigBuildingsEv");
WEAK void* stub_shadow_all_89(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_90(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18RequestModelStreamEi");
WEAK void* stub_shadow_all_90(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_91(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18RequestSpecialCharEiPKci");
WEAK void* stub_shadow_all_91(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_92(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18ms_currentZoneTypeE");
WEAK void* stub_shadow_all_92(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_93(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming18ms_memoryAvailableE");
WEAK void* stub_shadow_all_93(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_94(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19LoadInitialVehiclesEv");
WEAK void* stub_shadow_all_94(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_95(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19LoadRequestedModelsEv");
WEAK void* stub_shadow_all_95(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_96(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19RequestBigBuildingsERK7CVector");
WEAK void* stub_shadow_all_96(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_97(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19StartRenderEntitiesEv");
WEAK void* stub_shadow_all_97(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_98(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19UpdateForAnimViewerEv");
WEAK void* stub_shadow_all_98(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_99(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19ms_bLoadingBigModelE");
WEAK void* stub_shadow_all_99(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_100(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19ms_pExtraObjectsDirE");
WEAK void* stub_shadow_all_100(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_101(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19ms_pStartLoadedListE");
WEAK void* stub_shadow_all_101(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_102(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming19ms_pStreamingBufferE");
WEAK void* stub_shadow_all_102(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_103(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20AddLodsToRequestListERK7CVectorj");
WEAK void* stub_shadow_all_103(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_104(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20GetDefaultMedicModelEv");
WEAK void* stub_shadow_all_104(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_105(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20HasSpecialCharLoadedEi");
WEAK void* stub_shadow_all_105(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_106(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20InstanceLoadedModelsERK7CVector");
WEAK void* stub_shadow_all_106(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_107(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20ReclassifyLoadedCarsEv");
WEAK void* stub_shadow_all_107(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_108(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20RemoveLeastUsedModelEj");
WEAK void* stub_shadow_all_108(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_109(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20RequestPlayerSectionEiPKci");
WEAK void* stub_shadow_all_109(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_110(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20ms_pEndRequestedListE");
WEAK void* stub_shadow_all_110(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_111(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming20ms_rwObjectInstancesE");
WEAK void* stub_shadow_all_111(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_112(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21ConvertBufferToObjectEPcii");
WEAK void* stub_shadow_all_112(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_113(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21GetDefaultCopCarModelEj");
WEAK void* stub_shadow_all_113(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_114(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21ProcessLoadingChannelEi");
WEAK void* stub_shadow_all_114(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_115(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21RemoveAllUnusedModelsEv");
WEAK void* stub_shadow_all_115(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_116(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21RemoveLoadedZoneModelEv");
WEAK void* stub_shadow_all_116(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_117(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21RequestFilesInChannelEi");
WEAK void* stub_shadow_all_117(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_118(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21RequestVehicleUpgradeEii");
WEAK void* stub_shadow_all_118(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_119(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21StreamPedsForInteriorEi");
WEAK void* stub_shadow_all_119(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_120(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21StreamVehiclesAndPedsEv");
WEAK void* stub_shadow_all_120(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_121(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming21ms_numModelsRequestedE");
WEAK void* stub_shadow_all_121(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_122(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22AddModelsToRequestListERK7CVectorj");
WEAK void* stub_shadow_all_122(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_123(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22CarIsCandateForRemovalEi");
WEAK void* stub_shadow_all_123(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_124(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22DeleteFarAwayRwObjectsERK7CVector");
WEAK void* stub_shadow_all_124(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_125(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22FinishLoadingLargeFileEPci");
WEAK void* stub_shadow_all_125(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_126(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22GetDefaultFiremanModelEv");
WEAK void* stub_shadow_all_126(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_127(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22StreamZoneModels_GangsERK7CVector");
WEAK void* stub_shadow_all_127(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_128(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22ms_numPriorityRequestsE");
WEAK void* stub_shadow_all_128(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_129(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22ms_pStartRequestedListE");
WEAK void* stub_shadow_all_129(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_130(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming22ms_streamingBufferSizeE");
WEAK void* stub_shadow_all_130(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_131(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming23AddToLoadedVehiclesListEi");
WEAK void* stub_shadow_all_131(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_132(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming23HasVehicleUpgradeLoadedEi");
WEAK void* stub_shadow_all_132(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_133(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming23StreamAmbulanceAndMedicEb");
WEAK void* stub_shadow_all_133(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_134(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming23ms_interiorImageOffsetsE");
WEAK void* stub_shadow_all_134(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_135(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24FindMIPedSlotForInteriorEi");
WEAK void* stub_shadow_all_135(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_136(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24GetDefaultAmbulanceModelEv");
WEAK void* stub_shadow_all_136(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_137(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24GetDefaultCabDriverModelEv");
WEAK void* stub_shadow_all_137(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_138(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24RemoveBuildingsNotInAreaEi");
WEAK void* stub_shadow_all_138(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_139(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming24desiredNumVehiclesLoadedE");
WEAK void* stub_shadow_all_139(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_140(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming25DeleteRwObjectsAfterDeathERK7CVector");
WEAK void* stub_shadow_all_140(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_141(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming25GetDefaultFireEngineModelEv");
WEAK void* stub_shadow_all_141(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_142(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming25SetSpecialCharIsDeletableEi");
WEAK void* stub_shadow_all_142(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_143(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming25StreamPedsIntoRandomSlotsEPi");
WEAK void* stub_shadow_all_143(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_144(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming25ms_NextPedToLoadFromGroupE");
WEAK void* stub_shadow_all_144(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_145(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming26StreamFireEngineAndFiremanEb");
WEAK void* stub_shadow_all_145(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_146(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming26ms_bEnableRequestListPurgeE");
WEAK void* stub_shadow_all_146(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_147(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming27DeleteRwObjectsBehindCameraEi");
WEAK void* stub_shadow_all_147(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_148(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming27DeleteRwObjectsInSectorListER8CPtrListii");
WEAK void* stub_shadow_all_148(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_149(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListfffffffj");
WEAK void* stub_shadow_all_149(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_150(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListj");
WEAK void* stub_shadow_all_150(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_151(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming27m_bHarvesterModelsRequestedE");
WEAK void* stub_shadow_all_151(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_152(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming28RemoveInappropriatePedModelsEv");
WEAK void* stub_shadow_all_152(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_153(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming28StreamVehiclesAndPeds_AlwaysERK7CVector");
WEAK void* stub_shadow_all_153(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_154(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming28WeAreTryingToPhaseVehicleOutEi");
WEAK void* stub_shadow_all_154(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_155(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming29AreAnimsUsedByRequestedModelsEi");
WEAK void* stub_shadow_all_155(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_156(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming29DeleteLeastUsedEntityRwObjectEbj");
WEAK void* stub_shadow_all_156(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_157(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming29IsCarModelNeededInCurrentZoneEi");
WEAK void* stub_shadow_all_157(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_158(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming30RemoveDodgyPedsFromRandomSlotsEv");
WEAK void* stub_shadow_all_158(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_159(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming32InstanceLoadedModelsInSectorListER8CPtrList");
WEAK void* stub_shadow_all_159(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_160(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming33PossiblyStreamCarOutAfterCreationEi");
WEAK void* stub_shadow_all_160(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_161(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE");
WEAK void* stub_shadow_all_161(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_162(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming34RemoveModelsNotVisibleFromCullzoneEv");
WEAK void* stub_shadow_all_162(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_163(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming34SetMissionDoesntRequireSpecialCharEi");
WEAK void* stub_shadow_all_163(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_164(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming39DeleteRwObjectsBehindCameraInSectorListER8CPtrListi");
WEAK void* stub_shadow_all_164(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_165(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming39DeleteRwObjectsNotInFrustumInSectorListER8CPtrListi");
WEAK void* stub_shadow_all_165(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_166(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming46RemoveModelsNotVisibleFromCullzoneInSectorListER8CPtrList");
WEAK void* stub_shadow_all_166(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_167(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming4InitEv");
WEAK void* stub_shadow_all_167(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_168(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming4LoadEv");
WEAK void* stub_shadow_all_168(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_169(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming4SaveEv");
WEAK void* stub_shadow_all_169(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_170(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming6ReInitEv");
WEAK void* stub_shadow_all_170(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_171(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming6UpdateEv");
WEAK void* stub_shadow_all_171(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_172(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming8ShutdownEv");
WEAK void* stub_shadow_all_172(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_173(void*, void*, void*, void*, void*, void*) asm("_ZN10CStreaming8ms_filesE");
WEAK void* stub_shadow_all_173(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_174(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager10InitialiseEv");
WEAK void* stub_shadow_all_174(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_175(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
WEAK void* stub_shadow_all_175(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_176(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12AddAnimationEP7RpClumpP19CAnimBlendHierarchyi");
WEAK void* stub_shadow_all_176(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_177(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
WEAK void* stub_shadow_all_177(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_178(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12GetAnimationEjPK10CAnimBlock");
WEAK void* stub_shadow_all_178(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_179(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc");
WEAK void* stub_shadow_all_179(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_180(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12LoadAnimFileEPKc");
WEAK void* stub_shadow_all_180(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_181(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager12ms_animCacheE");
WEAK void* stub_shadow_all_181(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_182(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager13LoadAnimFilesEv");
WEAK void* stub_shadow_all_182(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_183(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
WEAK void* stub_shadow_all_183(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_184(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif");
WEAK void* stub_shadow_all_184(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_185(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager14ms_aAnimationsE");
WEAK void* stub_shadow_all_185(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_186(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager15RemoveAnimBlockEi");
WEAK void* stub_shadow_all_186(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_187(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
WEAK void* stub_shadow_all_187(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_188(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
WEAK void* stub_shadow_all_188(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_189(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager16ms_numAnimBlocksE");
WEAK void* stub_shadow_all_189(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_190(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager16ms_numAnimationsE");
WEAK void* stub_shadow_all_190(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_191(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
WEAK void* stub_shadow_all_191(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_192(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager17RegisterAnimBlockEPKc");
WEAK void* stub_shadow_all_192(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_193(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId");
WEAK void* stub_shadow_all_193(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_194(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupIdPKc");
WEAK void* stub_shadow_all_194(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_195(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager18GetFirstAssocGroupEPKc");
WEAK void* stub_shadow_all_195(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_196(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager18RemoveLastAnimFileEv");
WEAK void* stub_shadow_all_196(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_197(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager19AddAnimationAndSyncEP7RpClumpP21CAnimBlendAssociation12AssocGroupId11AnimationId");
WEAK void* stub_shadow_all_197(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_198(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
WEAK void* stub_shadow_all_198(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_199(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager21CreateAnimAssocGroupsEv");
WEAK void* stub_shadow_all_199(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_200(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager21CreateAnimAssociationE12AssocGroupId11AnimationId");
WEAK void* stub_shadow_all_200(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_201(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager21GetNumRefsToAnimBlockEi");
WEAK void* stub_shadow_all_201(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_202(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager22AddAnimAssocDefinitionEPKcS1_jjPNS_14AnimDescriptorE");
WEAK void* stub_shadow_all_202(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_203(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager24AddAnimToAssocDefinitionEPNS_19AnimAssocDefinitionEPKc");
WEAK void* stub_shadow_all_203(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_204(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager24ms_aAnimAssocDefinitionsE");
WEAK void* stub_shadow_all_204(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_205(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE");
WEAK void* stub_shadow_all_205(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_206(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager27RemoveFromUncompressedCacheEP19CAnimBlendHierarchy");
WEAK void* stub_shadow_all_206(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_207(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager30ReadAnimAssociationDefinitionsEv");
WEAK void* stub_shadow_all_207(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_208(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi");
WEAK void* stub_shadow_all_208(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_209(void*, void*, void*, void*, void*, void*) asm("_ZN12CAnimManager8ShutdownEv");
WEAK void* stub_shadow_all_209(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_210(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo11Add2dEffectEP9C2dEffect");
WEAK void* stub_shadow_all_210(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_211(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo11Get2dEffectEi");
WEAK void* stub_shadow_all_211(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_212(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo11SetAnimFileEPKc");
WEAK void* stub_shadow_all_212(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_213(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo11SetColModelEP9CColModelb");
WEAK void* stub_shadow_all_213(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_214(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo13Init2dEffectsEv");
WEAK void* stub_shadow_all_214(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_215(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo16GetAnimFileIndexEv");
WEAK void* stub_shadow_all_215(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_216(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_");
WEAK void* stub_shadow_all_216(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_217(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo18ClearTexDictionaryEv");
WEAK void* stub_shadow_all_217(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_218(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo19AddTexDictionaryRefEv");
WEAK void* stub_shadow_all_218(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_219(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo20ConvertAnimFileIndexEv");
WEAK void* stub_shadow_all_219(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_220(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo20DeleteCollisionModelEv");
WEAK void* stub_shadow_all_220(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_221(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo22RemoveTexDictionaryRefEv");
WEAK void* stub_shadow_all_221(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_222(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo23AsLodAtomicModelInfoPtrEv");
WEAK void* stub_shadow_all_222(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_223(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo26AsDamageAtomicModelInfoPtrEv");
WEAK void* stub_shadow_all_223(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_224(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo4InitEv");
WEAK void* stub_shadow_all_224(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_225(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo6AddRefEv");
WEAK void* stub_shadow_all_225(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_226(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo8ShutdownEv");
WEAK void* stub_shadow_all_226(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_227(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfo9RemoveRefEv");
WEAK void* stub_shadow_all_227(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_228(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfoC1Ev");
WEAK void* stub_shadow_all_228(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_229(void*, void*, void*, void*, void*, void*) asm("_ZN14CBaseModelInfoC2Ev");
WEAK void* stub_shadow_all_229(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_230(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo13ms_pArrayBaseE");
WEAK void* stub_shadow_all_230(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_231(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo14RemoveFromListEv");
WEAK void* stub_shadow_all_231(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_232(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_");
WEAK void* stub_shadow_all_232(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_233(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo16SetCdPosnAndSizeEjj");
WEAK void* stub_shadow_all_233(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_234(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo4InitEv");
WEAK void* stub_shadow_all_234(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_235(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo6InListEv");
WEAK void* stub_shadow_all_235(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_236(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo7GetNextEv");
WEAK void* stub_shadow_all_236(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_237(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo7GetPrevEv");
WEAK void* stub_shadow_all_237(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_238(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo7SetNextEPS_");
WEAK void* stub_shadow_all_238(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_239(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo7SetPrevEPS_");
WEAK void* stub_shadow_all_239(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_240(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo9AddToListEPS_");
WEAK void* stub_shadow_all_240(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_241(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo9GetCdPosnEv");
WEAK void* stub_shadow_all_241(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_242(void*, void*, void*, void*, void*, void*) asm("_ZN14CStreamingInfo9GetCdSizeEv");
WEAK void* stub_shadow_all_242(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_243(void*, void*, void*, void*, void*, void*) asm("_ZN14CTimeModelInfoD0Ev");
WEAK void* stub_shadow_all_243(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_244(void*, void*, void*, void*, void*, void*) asm("_ZN14CTimeModelInfoD1Ev");
WEAK void* stub_shadow_all_244(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_245(void*, void*, void*, void*, void*, void*) asm("_ZN14CTimeModelInfoD2Ev");
WEAK void* stub_shadow_all_245(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_246(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo12GetModelTypeEv");
WEAK void* stub_shadow_all_246(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_247(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo14CreateInstanceEP11RwMatrixTag");
WEAK void* stub_shadow_all_247(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_248(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo14CreateInstanceEv");
WEAK void* stub_shadow_all_248(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_249(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo14DeleteRwObjectEv");
WEAK void* stub_shadow_all_249(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_250(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo14GetRwModelTypeEv");
WEAK void* stub_shadow_all_250(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_251(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo20AsAtomicModelInfoPtrEv");
WEAK void* stub_shadow_all_251(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_252(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo21GetAtomicFromDistanceEf");
WEAK void* stub_shadow_all_252(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_253(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo24SetupVehicleUpgradeFlagsEPKc");
WEAK void* stub_shadow_all_253(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_254(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo4InitEv");
WEAK void* stub_shadow_all_254(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_255(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfo9SetAtomicEP8RpAtomic");
WEAK void* stub_shadow_all_255(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_256(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfoD0Ev");
WEAK void* stub_shadow_all_256(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_257(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfoD1Ev");
WEAK void* stub_shadow_all_257(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_258(void*, void*, void*, void*, void*, void*) asm("_ZN16CAtomicModelInfoD2Ev");
WEAK void* stub_shadow_all_258(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_259(void*, void*, void*, void*, void*, void*) asm("_ZN16CWeaponModelInfoD0Ev");
WEAK void* stub_shadow_all_259(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_260(void*, void*, void*, void*, void*, void*) asm("_ZN16CWeaponModelInfoD1Ev");
WEAK void* stub_shadow_all_260(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_261(void*, void*, void*, void*, void*, void*) asm("_ZN16CWeaponModelInfoD2Ev");
WEAK void* stub_shadow_all_261(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_262(void*, void*, void*, void*, void*, void*) asm("_ZN17CLodTimeModelInfoD0Ev");
WEAK void* stub_shadow_all_262(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_263(void*, void*, void*, void*, void*, void*) asm("_ZN17CLodTimeModelInfoD1Ev");
WEAK void* stub_shadow_all_263(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_264(void*, void*, void*, void*, void*, void*) asm("_ZN17CLodTimeModelInfoD2Ev");
WEAK void* stub_shadow_all_264(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_265(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleModelInfoD0Ev");
WEAK void* stub_shadow_all_265(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_266(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleModelInfoD1Ev");
WEAK void* stub_shadow_all_266(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_267(void*, void*, void*, void*, void*, void*) asm("_ZN17CVehicleModelInfoD2Ev");
WEAK void* stub_shadow_all_267(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_268(void*, void*, void*, void*, void*, void*) asm("_ZN19CLodAtomicModelInfo12GetModelTypeEv");
WEAK void* stub_shadow_all_268(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_269(void*, void*, void*, void*, void*, void*) asm("_ZN19CLodAtomicModelInfo23AsLodAtomicModelInfoPtrEv");
WEAK void* stub_shadow_all_269(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_270(void*, void*, void*, void*, void*, void*) asm("_ZN19CLodAtomicModelInfo4InitEv");
WEAK void* stub_shadow_all_270(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_271(void*, void*, void*, void*, void*, void*) asm("_ZN19CLodAtomicModelInfoD0Ev");
WEAK void* stub_shadow_all_271(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_272(void*, void*, void*, void*, void*, void*) asm("_ZN19CLodAtomicModelInfoD1Ev");
WEAK void* stub_shadow_all_272(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_273(void*, void*, void*, void*, void*, void*) asm("_ZN19CLodAtomicModelInfoD2Ev");
WEAK void* stub_shadow_all_273(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_274(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator14AddModelInfoIdEt");
WEAK void* stub_shadow_all_274(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_275(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator14EndOfLoadPhaseEv");
WEAK void* stub_shadow_all_275(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_276(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator16FreeModelInfoIdsEv");
WEAK void* stub_shadow_all_276(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_277(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator17AllocModelInfoIdsEv");
WEAK void* stub_shadow_all_277(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_278(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator18GetModelInfoIdFileEv");
WEAK void* stub_shadow_all_278(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_279(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator18GetNextModelInfoIdEv");
WEAK void* stub_shadow_all_279(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_280(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator3EndEPc");
WEAK void* stub_shadow_all_280(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_281(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator4InitEv");
WEAK void* stub_shadow_all_281(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_282(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator5BeginEPc");
WEAK void* stub_shadow_all_282(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_283(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc");
WEAK void* stub_shadow_all_283(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_284(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAcceleratorC1Ev");
WEAK void* stub_shadow_all_284(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_285(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAcceleratorC2Ev");
WEAK void* stub_shadow_all_285(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_286(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAcceleratorD1Ev");
WEAK void* stub_shadow_all_286(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_287(void*, void*, void*, void*, void*, void*) asm("_ZN21CModelInfoAcceleratorD2Ev");
WEAK void* stub_shadow_all_287(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_288(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfo14CreateInstanceEP11RwMatrixTag");
WEAK void* stub_shadow_all_288(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_289(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfo14CreateInstanceEv");
WEAK void* stub_shadow_all_289(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_290(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfo14DeleteRwObjectEv");
WEAK void* stub_shadow_all_290(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_291(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfo16SetDamagedAtomicEP8RpAtomic");
WEAK void* stub_shadow_all_291(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_292(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfo26AsDamageAtomicModelInfoPtrEv");
WEAK void* stub_shadow_all_292(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_293(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfo4InitEv");
WEAK void* stub_shadow_all_293(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_294(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfoD0Ev");
WEAK void* stub_shadow_all_294(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_295(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfoD1Ev");
WEAK void* stub_shadow_all_295(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_296(void*, void*, void*, void*, void*, void*) asm("_ZN22CDamageAtomicModelInfoD2Ev");
WEAK void* stub_shadow_all_296(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_297(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI13CPedModelInfoLi278EED1Ev");
WEAK void* stub_shadow_all_297(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_298(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI13CPedModelInfoLi278EED2Ev");
WEAK void* stub_shadow_all_298(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_299(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI14CTimeModelInfoLi169EED1Ev");
WEAK void* stub_shadow_all_299(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_300(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI14CTimeModelInfoLi169EED2Ev");
WEAK void* stub_shadow_all_300(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_301(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI15CClumpModelInfoLi92EED1Ev");
WEAK void* stub_shadow_all_301(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_302(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI15CClumpModelInfoLi92EED2Ev");
WEAK void* stub_shadow_all_302(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_303(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI16CAtomicModelInfoLi14000EED1Ev");
WEAK void* stub_shadow_all_303(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_304(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev");
WEAK void* stub_shadow_all_304(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_305(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI16CWeaponModelInfoLi51EED1Ev");
WEAK void* stub_shadow_all_305(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_306(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev");
WEAK void* stub_shadow_all_306(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_307(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI17CLodTimeModelInfoLi1EED1Ev");
WEAK void* stub_shadow_all_307(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_308(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev");
WEAK void* stub_shadow_all_308(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_309(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI17CVehicleModelInfoLi212EED1Ev");
WEAK void* stub_shadow_all_309(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_310(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev");
WEAK void* stub_shadow_all_310(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_311(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI19CLodAtomicModelInfoLi1EED1Ev");
WEAK void* stub_shadow_all_311(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_312(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev");
WEAK void* stub_shadow_all_312(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_313(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI22CDamageAtomicModelInfoLi70EED1Ev");
WEAK void* stub_shadow_all_313(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_314(void*, void*, void*, void*, void*, void*) asm("_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev");
WEAK void* stub_shadow_all_314(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_315(void*, void*, void*, void*, void*, void*) asm("_ZN9CTimeInfo18FindOtherTimeModelEPKc");
WEAK void* stub_shadow_all_315(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_316(void*, void*, void*, void*, void*, void*) asm("_ZTI14CBaseModelInfo");
WEAK void* stub_shadow_all_316(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_317(void*, void*, void*, void*, void*, void*) asm("_ZTI16CAtomicModelInfo");
WEAK void* stub_shadow_all_317(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_318(void*, void*, void*, void*, void*, void*) asm("_ZTI19CLodAtomicModelInfo");
WEAK void* stub_shadow_all_318(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_319(void*, void*, void*, void*, void*, void*) asm("_ZTI22CDamageAtomicModelInfo");
WEAK void* stub_shadow_all_319(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_320(void*, void*, void*, void*, void*, void*) asm("_ZTS14CBaseModelInfo");
WEAK void* stub_shadow_all_320(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_321(void*, void*, void*, void*, void*, void*) asm("_ZTS16CAtomicModelInfo");
WEAK void* stub_shadow_all_321(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_322(void*, void*, void*, void*, void*, void*) asm("_ZTS19CLodAtomicModelInfo");
WEAK void* stub_shadow_all_322(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_323(void*, void*, void*, void*, void*, void*) asm("_ZTS22CDamageAtomicModelInfo");
WEAK void* stub_shadow_all_323(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_324(void*, void*, void*, void*, void*, void*) asm("_ZTV14CBaseModelInfo");
WEAK void* stub_shadow_all_324(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_325(void*, void*, void*, void*, void*, void*) asm("_ZTV16CAtomicModelInfo");
WEAK void* stub_shadow_all_325(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_326(void*, void*, void*, void*, void*, void*) asm("_ZTV19CLodAtomicModelInfo");
WEAK void* stub_shadow_all_326(void*, void*, void*, void*, void*, void*) { return nullptr; }
WEAK void* stub_shadow_all_327(void*, void*, void*, void*, void*, void*) asm("_ZTV22CDamageAtomicModelInfo");
WEAK void* stub_shadow_all_327(void*, void*, void*, void*, void*, void*) { return nullptr; }
