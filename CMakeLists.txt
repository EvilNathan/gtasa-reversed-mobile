cmake_minimum_required(VERSION 3.22)
project(gtasa-reversed-mobile CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Foundation library: hook registry + reversed game code.
# On Android this becomes the companion .so loaded next to libGTASA.so;
# on host it exists so the logic is testable without a device.
add_library(gtarev STATIC
    source/hook/HookRegistry.cpp
    source/hook/InlineHookArm64.cpp
    source/hook/Sha256.cpp
    source/game/Core/Vector.cpp
    source/game/Maths/Quaternion.cpp
    source/game/Core/Script0Free.cpp
    source/game/Core/NoSourceFree.cpp
    source/game/Core/MiscFree7.cpp
    source/game/Core/MiscFree6.cpp
    source/game/Core/MiscFree5.cpp
    source/game/Core/MiscFree4.cpp
    source/game/Core/MiscFree3.cpp
    source/game/Renderer/MiscFree2.cpp
    source/game/Renderer/MiscEmuFree.cpp
    source/game/Renderer/BaSpriteGlFree2.cpp
    source/game/Animation/RtQuatFree2.cpp
    source/game/Core/EventFree2.cpp
    source/game/Renderer/VisibilityPluginsFree2.cpp
    source/game/Renderer/RwCamFree2.cpp
    source/game/Core/MemoryMgrFree2.cpp
    source/game/Renderer/GlassFree2.cpp
    source/game/Vehicles/AutomobileFree2.cpp
    source/game/Task/TaskCarAccessoriesFree2.cpp
    source/game/Peds/PlayerPedFree2.cpp
    source/game/Core/SArrayTemplate.cpp
    source/game/Core/CutsceneCameraFree2.cpp
    source/game/Maths/MatrixFree2.cpp
    source/game/HUD/MobileSettingsFree2.cpp
    source/game/Core/DummyFree2.cpp
    source/game/Audio/AERadioTrackManagerFree2.cpp
    source/game/Core/JniEnvFree.cpp
    source/game/Task/TaskSeekEntityFixedXY.cpp
    source/game/Task/TaskSeekEntityVehDrv.cpp
    source/game/Task/TaskSeekEntityBaseSurf.cpp
    source/game/Task/TaskSeekEntityStdRad.cpp
    source/game/Models/ModelInfoTemplate.cpp
    source/game/Renderer/RwTypeHf.cpp
    source/game/Renderer/RtTileRd.cpp
    source/game/Renderer/RwColorFree.cpp
    source/game/Renderer/P2Resort.cpp
    source/game/Renderer/P2Dep.cpp
    source/game/Fx/FxManagerFree.cpp
    source/game/Core/ScriptFree.cpp
    source/game/Core/Script9Free.cpp
    source/game/Core/Script8Free.cpp
    source/game/Core/Script4Free.cpp
    source/game/Core/Script13Free.cpp
    source/game/Core/Script7Free.cpp
    source/game/Core/Script2Free.cpp
    source/game/Core/Script11Free.cpp
    source/game/Core/PhonesFree.cpp
    source/game/Renderer/RQMathFree.cpp
    source/game/Renderer/RQDrawFree.cpp
    source/game/Renderer/RenderQueueCppFree.cpp
    source/game/Renderer/RQES2ShaderBuilderFree.cpp
    source/game/Renderer/RwTexDbTemplate.cpp
    source/game/Renderer/RQES2DebugFree.cpp
    source/game/Renderer/SkinMBRMatFx.cpp
    source/game/Core/OsIntf.cpp
    source/game/Renderer/RQVectorTemplate.cpp
    source/game/Renderer/EmuShaderTemplate.cpp
    source/game/Renderer/BaStdOGl.cpp
    source/game/Renderer/FontFree2.cpp
    source/game/Buildings/FurnitureManagerFree.cpp
    source/game/HUD/RadarFree.cpp
    source/game/Events/EventsFree.cpp
    source/game/Renderer/RealTimeShadowFree.cpp
    source/game/HUD/TextFree.cpp
    source/game/Core/NetMessagesFree.cpp
    source/game/Core/TimerFree.cpp
    source/game/Core/DebugFree.cpp
    source/game/Fx/FxUtilsFree.cpp
    source/game/Core/Script6Free.cpp
    source/game/Core/Script3Free.cpp
    source/game/Core/Script10Free.cpp
    source/game/Core/CarCtrlFree.cpp
    source/game/HUD/HIDTemplate.cpp
    source/game/Renderer/RtBmp.cpp
    source/game/Renderer/P2AltModel.cpp
    source/game/Renderer/RwResample.cpp
    source/game/Renderer/RwCameraValidate.cpp
    source/game/Renderer/X86MatBl.cpp
    source/game/Renderer/D3d8Tex.cpp
    source/game/Renderer/PCPlantsMgrFree.cpp
    source/game/Renderer/CustomCarPlateMgrFree.cpp
    source/game/Peds/PedFightFree.cpp
    source/game/Peds/PedFree.cpp
    source/game/Renderer/RendererFree.cpp
    source/game/Core/GameFree.cpp
    source/game/Core/EntityFree.cpp
    source/game/Audio/AEMP3BankLoaderFree.cpp
    source/game/Renderer/ChrPrint.cpp
    source/game/Renderer/RwFileSystem.cpp
    source/game/Renderer/RwBinMatrix.cpp
    source/game/Renderer/Im3dPipe.cpp
    source/game/Renderer/RwPipeFree.cpp
    source/game/Renderer/RwBBoxFree.cpp
    source/game/Renderer/RQES2ATCConversionFree.cpp
    source/game/Animation/UvAnimStdKey.cpp
    source/game/Renderer/EmuRenderState.cpp
    source/game/Renderer/XboxTex.cpp
    source/game/Core/WorldFree2.cpp
    source/game/Core/ProtCheck.cpp
    source/game/Renderer/SpecialFxFree.cpp
    source/game/Peds/ClothesFree.cpp
    source/game/Core/PoolsTemplate.cpp
    source/game/Fx/FxEmitterFree.cpp
    source/game/Core/Script12Free.cpp
    source/game/Renderer/NodeOpenGLWorldSectorAllInOne.cpp
    source/game/Renderer/RwTexDbRuntime.cpp
    source/game/Renderer/RwErrorFree.cpp
    source/game/Renderer/P2RenderState.cpp
    source/game/Renderer/NodeOpenGLSubmitNoLight.cpp
    source/game/Renderer/RwAsync.cpp
    source/game/Renderer/ImplSkinning.cpp
    source/game/Renderer/ImplShader.cpp
    source/game/Renderer/EmuDebug.cpp
    source/game/Renderer/BaNativeTexGl.cpp
    source/game/Renderer/BaConvGl.cpp
    source/game/Renderer/DataBlockCb.cpp
    source/game/Renderer/CpuExt.cpp
    source/game/Core/PadFree.cpp
    source/game/Core/GameStateFree.cpp
    source/game/Renderer/ClumpLoadFree.cpp
    source/game/Renderer/RwImRaster.cpp
    source/game/Renderer/RwBinCamera.cpp
    source/game/Renderer/RQES2StateFree.cpp
    source/game/Renderer/RQES2MiscFree.cpp
    source/game/Animation/UvAnimParam.cpp
    source/game/Animation/UvAnimLinear.cpp
    source/game/Renderer/EmuTextureUsage.cpp
    source/game/Renderer/BaUtilGl.cpp
    source/game/Renderer/OcclusionFree.cpp
    source/game/Core/ObrStr.cpp
    source/game/Renderer/WorldPipe.cpp
    source/game/Renderer/NodeOpenGLAtomicAllInOne.cpp
    source/game/Animation/RtSlerp.cpp
    source/game/Renderer/RtPng.cpp
    source/game/Renderer/RtCharse.cpp
    source/game/Renderer/RwTexDb.cpp
    source/game/Renderer/RwStringFree.cpp
    source/game/Renderer/RwResMem.cpp
    source/game/Renderer/P2Heap.cpp
    source/game/Renderer/ImplShaderCache.cpp
    source/game/Renderer/ImplDebugging.cpp
    source/game/Renderer/EmuCustomShader.cpp
    source/game/Renderer/PipelinePluginFree.cpp
    source/game/Core/InitOverlay.cpp
    source/game/Peds/ClothesBuilderFree.cpp
    source/game/Objects/BreakObjectFree.cpp
    source/game/HUD/MobileMenuMapFree.cpp
    source/game/Animation/RtQuat.cpp
    source/game/Renderer/RwTkBin.cpp
    source/game/Renderer/RwImmediate.cpp
    source/game/Renderer/RQES2ShaderFree.cpp
    source/game/Renderer/RpSkinSplit.cpp
    source/game/Animation/StdKeyHAnim.cpp
    source/game/Renderer/BaWinEs2.cpp
    source/game/Renderer/BaSpriteGl.cpp
    source/game/Renderer/NodeNamePluginFree.cpp
    source/game/Core/PlaceableFree.cpp
    source/game/Core/StoreTemplate.cpp
    source/game/Renderer/RpPipeWorld.cpp
    source/game/Renderer/RwStreamFree.cpp
    source/game/Renderer/RwResource.cpp
    source/game/Renderer/RwBinFrame.cpp
    source/game/Renderer/BaIm2dGl.cpp
    source/game/Core/FileLoaderOverlay.cpp
    source/game/HUD/CloudSavesFree.cpp
    source/game/Renderer/Es2BaFsys.cpp
    source/game/Renderer/TexCreate.cpp
    source/game/Vehicles/VehicleFree.cpp
    source/game/Core/PlayerFree.cpp
    source/game/Renderer/RwMatList.cpp
    source/game/Renderer/PalQuant.cpp
    source/game/Core/CameraFree.cpp
    source/game/Renderer/TxdLoadFree.cpp
    source/game/Core/FileLoaderFree.cpp
    source/game/Core/CheatFree.cpp
    source/game/Renderer/NativePipe.cpp
    source/game/Renderer/RpSector.cpp
    source/game/Renderer/RQES2Buffer.cpp
    source/game/Renderer/RwTkReg.cpp
    source/game/Renderer/RwIm3D.cpp
    source/game/Renderer/SkinMBR.cpp
    source/game/Renderer/Effect2dFree.cpp
    source/game/Renderer/FontFree.cpp
    source/game/Renderer/RQES2Texture.cpp
    source/game/Renderer/EffectPipesMBR.cpp
    source/game/HUD/TelemetryFree.cpp
    source/game/Renderer/RwMesh.cpp
    source/game/Renderer/RwList.cpp
    source/game/Renderer/DXTTextureSwizzler.cpp
    source/game/Core/SaveGameOverlay.cpp
    source/game/Renderer/OpenGLLights.cpp
    source/game/Renderer/RwMemory.cpp
    source/game/Renderer/RwBinary.cpp
    source/game/Renderer/ImplEnvMap.cpp
    source/game/Core/CdStreamOsw.cpp
    source/game/Renderer/ImplArrays.cpp
    source/game/Renderer/RwRenderState.cpp
    source/game/Renderer/RpMaterial.cpp
    source/game/Renderer/RtDict.cpp
    source/game/Renderer/RwVector.cpp
    source/game/Renderer/OpenGLPipe.cpp
    source/game/Renderer/RwBinWorld.cpp
    source/game/Renderer/RwBinTex.cpp
    source/game/Renderer/EmuMatrices.cpp
    source/game/Renderer/RenderQueueFree.cpp
    source/game/Renderer/BaIntoGl.cpp
    source/game/Renderer/ImRasCnv.cpp
    source/game/HUD/MobileMenuImplFree.cpp
    source/game/Renderer/RpLight.cpp
    source/game/Renderer/MultiTex.cpp
    source/game/Renderer/RwCamera.cpp
    source/game/Renderer/EmuRenderTarget.cpp
    source/game/Renderer/EmuLighting.cpp
    source/game/Renderer/RwRaster.cpp
    source/game/Renderer/Lights.cpp
    source/game/Renderer/P2Core.cpp
    source/game/Renderer/RwDevice.cpp
    source/game/Renderer/RwMatrix.cpp
    source/game/Animation/RpUvAnim.cpp
    source/game/Animation/RpHAnim.cpp
    source/game/Renderer/RwMeshOp.cpp
    source/game/Renderer/P2Define.cpp
    source/game/Renderer/RwGeometry.cpp
    source/game/Renderer/MultiTexEffect.cpp
    source/game/Core/MainFree.cpp
    source/game/Animation/RtAnim.cpp
    source/game/Renderer/RwWorld.cpp
    source/game/Renderer/RpSkin.cpp
    source/game/Core/Skeleton.cpp
    source/game/Renderer/RwFrame.cpp
    source/game/Core/Osw.cpp
    source/game/Renderer/RwImage.cpp
    source/game/Renderer/Handy.cpp
    source/game/HUD/MobileMenuFree.cpp
    source/game/Renderer/RwTexture.cpp
    source/game/Renderer/RpMatFx.cpp
    source/game/Renderer/RwWorldObj.cpp
    source/game/Renderer/RwClump.cpp
    source/game/Renderer/EmuImmRendering.cpp
    source/game/Renderer/RpGeometryStreamBuilder.cpp
    source/game/Renderer/RxOpenGLMeshInstanceData.cpp
    source/game/Renderer/RQShader.cpp
    source/game/Renderer/PreallocatedBuffers.cpp
    source/game/Renderer/ES2VectorBinding.cpp
    source/game/Renderer/ES2TextureContainer.cpp
    source/game/Renderer/ES2RQShaderBinding.cpp
    source/game/Renderer/RQMatrixOp.cpp
    source/game/Renderer/EntryIndex.cpp
    source/game/HUD/Telemetry.cpp
    source/game/Fx/FxFrustumInfo.cpp
    source/game/Fx/FxEmitterPrt.cpp
    source/game/Task/EntitySeekPosCalculatorFixedPos.cpp
    source/game/Task/EntitySeekPosCalculatorEntitySurface.cpp
    source/game/Task/EntitySeekPosCalculatorVehicleId.cpp
    source/game/Task/EntitySeekPosCalculatorDriving.cpp
    source/game/Task/EntitySeekPosCalculatorRadiusAngleOffset.cpp
    source/game/Task/EntitySeekPosCalculatorXYOffset.cpp
    source/game/Task/EntitySeekPosCalculatorStandard.cpp
    source/game/HUD/SaveScreenDtor.cpp
    source/game/Core/Zone.cpp
    source/game/Peds/VehicleThreatScanner.cpp
    source/game/Peds/VehiclePotentialCollisionScanner.cpp
    source/game/Renderer/StaticShadow.cpp
    source/game/Core/SerializedColTrianglePlane.cpp
    source/game/Core/SerializedColTriangle.cpp
    source/game/Renderer/Rubbish.cpp
    source/game/Renderer/RegisteredCorona.cpp
    source/game/Core/PtrListSingleLink.cpp
    source/game/Renderer/PostEffectsSaveStructure.cpp
    source/game/Peds/PedTaskPair.cpp
    source/game/Peds/PedPotentialCollisionScanner.cpp
    source/game/Peds/PedGroupDefaultTaskAllocators.cpp
    source/game/Peds/PedAttractorPedPlacer.cpp
    source/game/Peds/ObjectPotentialCollisionScanner.cpp
    source/game/Peds/NearbyFireScanner.cpp
    source/game/Peds/MoveStateStrings.cpp
    source/game/Core/MousePointerStateHelper.cpp
    source/game/Core/MissionTextOffsets.cpp
    source/game/Peds/MentalState.cpp
    source/game/Core/KeyboardState.cpp
    source/game/Core/IniFile.cpp
    source/game/Events/EventSource.cpp
    source/game/Events/EventSoundLoud.cpp
    source/game/Events/EventSignalAtPed.cpp
    source/game/Events/EventPotentialWalkIntoBuilding.cpp
    source/game/Core/EntryInfoList.cpp
    source/game/Task/EntitySeekPosCalculator.cpp
    source/game/Task/DefaultAnimCallback.cpp
    source/game/Peds/DecisionMaker.cpp
    source/game/Peds/CollisionEventScanner.cpp
    source/game/Renderer/Checkpoint.cpp
    source/game/Core/BulletTrace.cpp
    source/game/Peds/BuildingPotentialCollisionScanner.cpp
    source/game/Renderer/WorldScan.cpp
    source/game/Renderer/WindModifiers.cpp
    source/game/Renderer/Draw.cpp
    source/game/Renderer/RGBA.cpp
    source/game/Core/Data.cpp
    source/game/Task/FollowLeaderOffSets.cpp
    source/game/Peds/SexyPedScanner.cpp
    source/game/Peds/ObjectScanner.cpp
    source/game/Peds/PedScanner.cpp
    source/game/Peds/VehicleScanner.cpp
    source/game/Peds/PedGroupDefaultTaskAllocatorSitInLeaderCar.cpp
    source/game/Peds/PedGroupDefaultTaskAllocatorRandom.cpp
    source/game/Peds/PedGroupDefaultTaskAllocatorChat.cpp
    source/game/Peds/PedGroupDefaultTaskAllocatorStandStill.cpp
    source/game/Peds/PedGroupDefaultTaskAllocatorFollowLimited.cpp
    source/game/Peds/PedGroupDefaultTaskAllocatorFollowAnyMeans.cpp
    source/game/Peds/PedParkAttractor.cpp
    source/game/Peds/PedScriptedAttractor.cpp
    source/game/Peds/PedLookAtAttractor.cpp
    source/game/Peds/PedTriggerScriptAttractor.cpp
    source/game/Peds/PedStopAttractor.cpp
    source/game/Peds/PedStepAttractor.cpp
    source/game/Peds/PedSeatAttractor.cpp
    source/game/Peds/PedAtmAttractor.cpp
    source/game/Core/StuntJumpManagerSaveLoad.cpp
    source/game/Buildings/SaveGarage.cpp
    source/game/Core/GangWarsSaveStructure.cpp
    source/game/Peds/PlayerInfoSaveStructure.cpp
    source/game/Peds/PlayerPedDataSaveStructure.cpp
    source/game/Vehicles/VehicleSaveStructure.cpp
    source/game/Peds/PedSaveStructure.cpp
    source/game/Objects/ObjectSaveStructure.cpp
    source/game/Core/SimpleVariablesSaveStructure.cpp
    source/game/Objects/ObjectData.cpp
    source/game/HUD/UserDisplay.cpp
    source/game/Core/PtrList.cpp
    source/game/Core/PtrListDoubleLink.cpp
    source/game/Core/PtrNodeDoubleLink.cpp
    source/game/Core/PtrNodeSingleLink.cpp
    source/game/HUD/PlayerCrossHair.cpp
    source/game/Buildings/EntryInfoNode.cpp
    source/game/Core/Crime.cpp
    source/game/Audio/AEStreamTransformer.cpp
    source/game/Audio/AEAudioEntity.cpp
    source/game/Task/NodeRoute.cpp
    source/game/Task/PointRoute.cpp
    source/game/Vehicles/StoredCar.cpp
    source/game/Peds/ConversationNode.cpp
    source/game/Vehicles/AutoPilot.cpp
    source/game/Renderer/Occluder.cpp
    source/game/HUD/LoadTask.cpp
    source/game/Renderer/PlantLocTri.cpp
    source/game/Renderer/Lines.cpp
    source/game/HUD/OkScreen.cpp
    source/game/HUD/JoySticks.cpp
    source/game/HUD/CloudWaitScreen.cpp
    source/game/Renderer/PlantColEntEntry.cpp
    source/game/HUD/GameScreen.cpp
    source/game/HUD/DisplayScreen.cpp
    source/game/HUD/ConfirmationScreen.cpp
    source/game/Core/ZoneDef.cpp
    source/game/Task/TaskAllocatorPlayerCommandRetreat.cpp
    source/game/Buildings/Escalator.cpp
    source/game/Task/TaskAllocatorKillThreatsBasicRandomGroup.cpp
    source/game/Vehicles/BouncingPanel.cpp
    source/game/Vehicles/VehicleAnimGroup.cpp
    source/game/Task/TaskComplexUseEffectRunning.cpp
    source/game/Task/TaskAllocatorRetreat.cpp
    source/game/Events/EventVehicleDamageCollision.cpp
    source/game/Task/TaskComplexUseEffectSprinting.cpp
    source/game/Task/TaskComplexGoToPointUntilCollisionAndStandStill.cpp
    source/game/Renderer/PlaneTrail.cpp
    source/game/Task/PointList.cpp
    source/game/Peds/PedStuckChecker.cpp
    source/game/Renderer/ColourSet.cpp
    source/game/Peds/PedPizzaAttractor.cpp
    source/game/Peds/DecisionSimple.cpp
    source/game/Events/EventVehicleDamageWeapon.cpp
    source/game/Events/EventPlayerCollisionWithPed.cpp
    source/game/Events/EventPedCollisionWithPlayer.cpp
    source/game/Core/Profile.cpp
    source/game/Core/CreepingFire.cpp
    source/game/Core/CoverPoint.cpp
    source/game/Buildings/FurnitureSubGroup.cpp
    source/game/Events/EventScriptedAttractor.cpp
    source/game/Peds/PedToPlayerConversations.cpp
    source/game/Control/SetPiece.cpp
    source/game/Peds/ConversationForPed.cpp
    source/game/Core/Remote.cpp
    source/game/Core/HeliCamSettings.cpp
    source/game/Task/TaskComplexBeCop.cpp
    source/game/HUD/HIDJoystickIOSSimple.cpp
    source/game/Core/HandShaker.cpp
    source/game/Fx/FxInfo.cpp
    source/game/Bugstar/BugstarPC.cpp
    source/game/Audio/AEExplosionAudioEntity.cpp
    source/game/HUD/HIDJoystickMogaPocket.cpp
    source/game/Renderer/BrightLights.cpp
    source/game/Weapons/BulletInfo.cpp
    source/game/Renderer/TextureListingContainer.cpp
    source/game/Renderer/ShinyTexts.cpp
    source/game/Renderer/SharedGPUResource.cpp
    source/game/Renderer/MotionBlurStreaks.cpp
    source/game/Renderer/RenderBuffer.cpp
    source/game/Renderer/PlaneBanners.cpp
    source/game/Renderer/PlaneBanner.cpp
    source/game/Audio/OALBase.cpp
    source/game/Renderer/WaterCannons.cpp
    source/game/HUD/HIDJoystickIOSExtended.cpp
    source/game/Task/TaskCategories.cpp
    source/game/Task/TaskComplexWanderMedic.cpp
    source/game/Task/ScriptedBrainTaskStore.cpp
    source/game/Renderer/PlaneTrails.cpp
    source/game/Peds/PedPlacement.cpp
    source/game/Renderer/2dEffect.cpp
    source/game/Buildings/Escalators.cpp
    source/game/Animation/RideAnimData.cpp
    source/game/Vehicles/SpecialPlateHandler.cpp
    source/game/Events/EventPlayerCommandToGroupGather.cpp
    source/game/Events/EventAcquaintancePedLike.cpp
    source/game/Events/EventAcquaintancePedDislike.cpp
    source/game/Peds/PedGroupPlacer.cpp
    source/game/Task/TaskSimpleChat.cpp
    source/game/Task/TaskSimpleHitByGunFromRight.cpp
    source/game/Task/TaskSimpleAbseil.cpp
    source/game/Task/TaskSimpleHitFromBehind.cpp
    source/game/Task/TaskSimpleDetonate.cpp
    source/game/Task/TaskSimpleHitWall.cpp
    source/game/Task/TaskSimpleHitByGunFromRear.cpp
    source/game/Task/TaskSimpleHitByGunFromLeft.cpp
    source/game/Task/TaskSimpleHitByGunFromFront.cpp
    source/game/Events/EventAcquaintancePedRespect.cpp
    source/game/Task/TaskSimpleHitFromRight.cpp
    source/game/Task/TaskSimpleHailTaxiAndPause.cpp
    source/game/Task/TaskSimpleHitFromBack.cpp
    source/game/Task/TaskSimpleHailTaxi.cpp
    source/game/Task/TaskComplexUseClosestFreeScriptedAttractorSprint.cpp
    source/game/HUD/PCKeyboard.cpp
    source/game/Core/References.cpp
    source/game/Audio/AEPedWeaponAudioEntity.cpp
    source/game/Task/TaskSimpleHitFromLeft.cpp
    source/game/Task/TaskSimpleHitFromFront.cpp
    source/game/Task/TaskComplexUseClosestFreeScriptedAttractorRun.cpp
    source/game/Core/MouseControllerState.cpp
    source/game/Fx/ListItem.cpp
    source/game/Task/TaskSimpleUseAtm.cpp
    source/game/Task/TaskSimpleScratchHead.cpp
    source/game/Task/TaskSimpleHandsUp.cpp
    source/game/Task/TaskSimpleFinishBrain.cpp
    source/game/Task/TaskSimpleLookAbout.cpp
    source/game/Task/TaskSimpleCower.cpp
    source/game/Task/TaskComplexClimb.cpp
    source/game/Fx/FxInterpInfo.cpp
    source/game/Control/PatrolRoute.cpp
    source/game/Core/Debug.cpp
    source/game/Events/EventAcquaintancePedHate.cpp
    source/game/Core/Phone.cpp
    source/game/HUD/StartGameScreen.cpp
    source/game/HUD/YesNoScreen.cpp
    source/game/HUD/HIDJoystickXbox360Standard.cpp
    source/game/HUD/HIDJoystickXbox360.cpp
    source/game/HUD/HIDJoystickPS3.cpp
    source/game/HUD/DeleteScreen.cpp
    source/game/HUD/ControlsScreen.cpp
    source/game/HUD/WidgetButtonAnimatedArcade.cpp
    source/game/HUD/HIDJoystickMogaPro.cpp
    source/game/HUD/HIDJoystickAndroidTV.cpp
    source/game/HUD/HIDJoystickAmazon.cpp
    source/game/HUD/WidgetButtonDrop.cpp
    source/game/Objects/HandObject.cpp
    source/game/Vehicles/Door.cpp
    source/game/Peds/EntityScanner.cpp
    source/game/Task/TaskSimpleSetCharDecisionMaker.cpp
    source/game/Peds/CivilianPed.cpp
    source/game/Vehicles/TheCarGenerators.cpp
    source/game/Task/TaskSimpleTriggerEvent.cpp
    source/game/Task/TaskComplexLeaveCarAndDie.cpp
    source/game/Task/TaskAllocatorPlayerCommandAttack.cpp
    source/game/HUD/HIDKeyboardPC.cpp
    source/game/Vehicles/Cranes.cpp
    source/game/Task/TaskSimpleAnim.cpp
    source/game/Peds/PedStats.cpp
    source/game/Peds/DummyPed.cpp
    source/game/Core/Date.cpp
    source/game/Task/TaskSimpleUninterruptable.cpp
    source/game/Task/TaskSimpleSetCharIgnoreWeaponRangeFlag.cpp
    source/game/Task/TaskSimpleOnEscalator.cpp
    source/game/Task/TaskSimpleNone.cpp
    source/game/Task/TaskSequences.cpp
    source/game/Task/TaskComplexWanderCriminal.cpp
    source/game/Task/TaskComplexCarDriveMissionKillPed.cpp
    source/game/Task/TaskComplexCarDriveMissionFleeScene.cpp
    source/game/Weapons/ShotInfo.cpp
    source/game/Renderer/WaterCannon.cpp
    source/game/Renderer/TextureDatabaseEntry.cpp
    source/game/Renderer/ScriptedEffectPair.cpp
    source/game/Renderer/RQVertexState.cpp
    source/game/Renderer/Occlusion.cpp
    source/game/Renderer/MovingThings.cpp
    source/game/Renderer/BulletTraces.cpp
    source/game/Peds/EmergencyPed.cpp
    source/game/Core/PcSave.cpp
    source/game/Core/KeyArray.cpp
    source/game/Core/CurrentVehicle.cpp
    source/game/Audio/AudioZones.cpp
    source/game/Audio/AEWeatherAudioEntity.cpp
    source/game/Audio/AEGlobalWeaponAudioEntity.cpp
    source/game/Renderer/GridRef.cpp
    source/game/Renderer/ES2ResourceContainer.cpp
    source/game/Peds/Acquaintance.cpp
    source/game/Objects/Projectile.cpp
    source/game/HUD/WidgetRegionColorPicker.cpp
    source/game/HUD/WidgetMap.cpp
    source/game/HUD/WidgetButtonZoom.cpp
    source/game/HUD/WidgetButtonVCShoot.cpp
    source/game/HUD/WidgetButtonTargeting.cpp
    source/game/HUD/WidgetButtonSwim.cpp
    source/game/HUD/WidgetButtonSwapWeapons.cpp
    source/game/HUD/WidgetButtonSchool.cpp
    source/game/HUD/WidgetButtonRocket.cpp
    source/game/HUD/WidgetButtonMissionStart.cpp
    source/game/HUD/WidgetButtonMissionCancel.cpp
    source/game/HUD/WidgetButtonHelpText.cpp
    source/game/HUD/WidgetButtonAutoHydraulics.cpp
    source/game/Fx/FxPrtMult.cpp
    source/game/Fx/FxPrim.cpp
    source/game/Events/EventSeenCop.cpp
    source/game/Events/EventPlayerCommandToGroupAttack.cpp
    source/game/Control/SetPieces.cpp
    source/game/Control/PedPath.cpp
    source/game/Control/Bridge.cpp
    source/game/HUD/WidgetButtonBasketballShoot.cpp
    source/game/HUD/SaveSelectScreen.cpp
    source/game/HUD/CharSelectScreen.cpp
    source/game/Audio/AEStreamingDecoder.cpp
    source/game/Renderer/TextureListing.cpp
    source/game/Renderer/ES2Texture.cpp
    source/game/Renderer/Marker3d.cpp
    source/game/Renderer/SpecialFX.cpp
    source/game/Renderer/PlayerSkin.cpp
    source/game/Renderer/Birds.cpp
    source/game/Renderer/ScriptedEffectPairs.cpp
    source/game/Vehicles/Transmission.cpp
    source/game/Vehicles/TrainDoor.cpp
    source/game/Buildings/FurnitureGroup.cpp
    source/game/Audio/AEDoorAudioEntity.cpp
    source/game/Audio/AEAudioEnvironment.cpp
    source/game/Events/EventHighAngerAtPlayer.cpp
    source/game/Events/EventLowAngerAtPlayer.cpp
    source/game/Events/EventHealthReallyLow.cpp
    source/game/Events/EventHealthLow.cpp
    source/game/Events/EventAcquaintancePedHateBadlyLit.cpp
    source/game/Fx/FxSphere.cpp
    source/game/Fx/FxPrimBP.cpp
    source/game/Fx/FxInfoSmoke.cpp
    source/game/Fx/FxInfoColourBright.cpp
    source/game/Fx/FxInfoAnimTexture.cpp
    source/game/Fx/FxInfoWind.cpp
    source/game/Fx/FxInfoUnderwater.cpp
    source/game/Fx/FxInfoTrail.cpp
    source/game/Fx/FxInfoSpriteRect.cpp
    source/game/Fx/FxInfoSize.cpp
    source/game/Fx/FxInfoSelfLit.cpp
    source/game/Fx/FxInfoRotSpeed.cpp
    source/game/Fx/FxInfoNoise.cpp
    source/game/Fx/FxInfoJitter.cpp
    source/game/Fx/FxInfoHeatHaze.cpp
    source/game/Fx/FxInfoGroundCollide.cpp
    source/game/Fx/FxInfoFriction.cpp
    source/game/Fx/FxInfoForce.cpp
    source/game/Fx/FxInfoFloat.cpp
    source/game/Fx/FxInfoFlat.cpp
    source/game/Fx/FxInfoDir.cpp
    source/game/Fx/FxInfoColourRange.cpp
    source/game/Fx/FxInfoColour.cpp
    source/game/Fx/FxInfoAttractPt.cpp
    source/game/Fx/FxInfoAttractLine.cpp
    source/game/Fx/FxInfoEmWeather.cpp
    source/game/Fx/FxInfoEmRotation.cpp
    source/game/Fx/FxInfoEmPos.cpp
    source/game/Task/TaskSimplePause.cpp
    source/game/Task/TaskSimpleCarDriveTimed.cpp
    source/game/Scripts/ScriptResourceManager.cpp
    source/game/Renderer/TextureDatabase.cpp
    source/game/Renderer/RQRenderTarget.cpp
    source/game/HUD/WidgetVitalStats.cpp
    source/game/HUD/WidgetRegionResponse.cpp
    source/game/HUD/WidgetRegionPoolEnglish.cpp
    source/game/HUD/WidgetMissionTimers.cpp
    source/game/HUD/WidgetListText.cpp
    source/game/HUD/WidgetButtonSkipCutscene.cpp
    source/game/HUD/WidgetButtonHorn.cpp
    source/game/HUD/WidgetButtonAttack.cpp
    source/game/HUD/StatsScreen.cpp
    source/game/HUD/SaveScreen.cpp
    source/game/HUD/DownloadScreen.cpp
    source/game/HUD/BriefScreen.cpp
    source/game/Fx/FxInfoEmSpeed.cpp
    source/game/Fx/FxInfoEmSize.cpp
    source/game/Fx/FxInfoEmRate.cpp
    source/game/Fx/FxInfoEmLife.cpp
    source/game/Fx/FxInfoEmDir.cpp
    source/game/Fx/FxInfoEmAngle.cpp
    source/game/Control/Curves.cpp
    source/game/Vehicles/WaterCreature.cpp
    source/game/Task/TaskUtilityLineUpPedWithCar.cpp
    source/game/Task/TaskSimpleWaitUntilLeaderAreaCodesMatch.cpp
    source/game/Task/TaskSimpleTogglePedThreatScanner.cpp
    source/game/Task/TaskSimpleGoTo.cpp
    source/game/Task/TaskComplexWanderProstitute.cpp
    source/game/Task/TaskComplexGoToPointShooting.cpp
    source/game/Task/TaskComplexFollowNodeRouteShooting.cpp
    source/game/Task/TaskComplexDiveFromAttachedEntityAndGetUp.cpp
    source/game/Task/TaskComplexBeStill.cpp
    source/game/Task/TaskAllocatorKillOnFoot.cpp
    source/game/Task/TaskAllocator.cpp
    source/game/Renderer/Skidmarks.cpp
    source/game/Renderer/Scripted2dEffects.cpp
    source/game/Renderer/PointLights.cpp
    source/game/Peds/PedShelterAttractor.cpp
    source/game/Peds/PedAcquaintanceScanner.cpp
    source/game/Peds/EventScanner.cpp
    source/game/Events/EventNewGangMember.cpp
    source/game/Events/EventDontJoinPlayerGroup.cpp
    source/game/Events/EventCreatePartnerTask.cpp
    source/game/Peds/DecisionMakerTypesFileLoader.cpp
    source/game/Renderer/Credits.cpp
    source/game/Peds/OctTreeBase.cpp
    source/game/Task/TaskSimpleSay.cpp
    source/game/HUD/WidgetSaveNotification.cpp
    source/game/HUD/WidgetRegionSwipeRadio.cpp
    source/game/HUD/WidgetRegionRhythmSelect.cpp
    source/game/HUD/WidgetRegionPoolBallInHand.cpp
    source/game/HUD/WidgetRegionBasketBallJump.cpp
    source/game/HUD/WidgetRadar.cpp
    source/game/HUD/HudColours.cpp
    source/game/Fx/FxInterpInfoU255.cpp
    source/game/Fx/FxInterpInfo32.cpp
    source/game/Fx/FxInterpInfo255.cpp
    source/game/Fx/FxInfoManager.cpp
    source/game/Events/InformGroupEvent.cpp
    source/game/Events/InformFriendsEvent.cpp
    source/game/Events/EventOnFire.cpp
    source/game/Events/EventLeaderEntryExit.cpp
    source/game/Events/EventInteriorUseInfo.cpp
    source/game/Events/EventEscalator.cpp
    source/game/Core/PlayerPedData.cpp
    source/game/Core/PlaceName.cpp
    source/game/Core/Dummy.cpp
    source/game/Audio/AEFrontendAudioEntity.cpp
    source/game/Audio/AEFireAudioEntity.cpp
    source/game/Task/TaskSimple.cpp
    source/game/HUD/WidgetRegionGang.cpp
    source/game/Peds/Gangs.cpp
    source/game/HUD/WidgetPool.cpp
    source/game/HUD/WidgetHorseResults.cpp
    source/game/Task/TaskSimpleWaitUntilPedIsOutCar.cpp
    source/game/Task/TaskSimpleWaitUntilPedIsInCar.cpp
    source/game/Task/TaskSimpleThrowControl.cpp
    source/game/Task/TaskSimpleSetPedAsAutoDriver.cpp
    source/game/Task/TaskSimpleRunAnimLoopedMiddle.cpp
    source/game/Task/TaskSimplePickUpEntity.cpp
    source/game/Task/TaskSimpleGoToPoint.cpp
    source/game/Task/TaskSimpleDrown.cpp
    source/game/Task/TaskSimpleDoHandSignal.cpp
    source/game/Task/TaskSimpleCreateCarAndGetIn.cpp
    source/game/Task/TaskSimpleCarSetPedSlowDraggedOut.cpp
    source/game/Task/TaskSimpleCarSetPedInAsPassenger.cpp
    source/game/Task/TaskSimpleCarSetPedInAsDriver.cpp
    source/game/Task/TaskSimpleCarForcePedOut.cpp
    source/game/Task/TaskSimpleAffectSecondaryBehaviour.cpp
    source/game/Task/TaskInteriorBeInShop.cpp
    source/game/Task/TaskComplexWanderGang.cpp
    source/game/Task/TaskComplexWanderFlee.cpp
    source/game/Task/TaskComplexUseEntryExit.cpp
    source/game/Task/TaskComplexPartnerShove.cpp
    source/game/Task/TaskComplexOpenPassengerDoor.cpp
    source/game/Task/TaskComplexOpenDriverDoor.cpp
    source/game/Task/TaskComplexLeaveAnyCar.cpp
    source/game/Task/TaskComplexEnterCarAsPassenger.cpp
    source/game/Task/TaskComplexEnterCarAsDriver.cpp
    source/game/Task/TaskComplex.cpp
    source/game/Task/TaskAllocatorKillThreatsDriveby.cpp
    source/game/Task/TaskAllocatorKillThreatsBasic.cpp
    source/game/Task/TaskAllocatorAttack.cpp
    source/game/Task/PlayerRelationshipRecorder.cpp
    source/game/Task/PedList.cpp
    source/game/HUD/WidgetButtonSprint.cpp
    source/game/HUD/WidgetButtonHydraulics.cpp
    source/game/HUD/WidgetButtonEnterCar.cpp
    source/game/HUD/MobileSettings.cpp
    source/game/HUD/LoadScreen.cpp
    source/game/Audio/OALBuffer.cpp
    source/game/Weapons/WeaponInfo.cpp
    source/game/Renderer/RQVertexBuffer.cpp
    source/game/Renderer/RQIndexBuffer.cpp
    source/game/Renderer/ArrayState.cpp
    source/game/Peds/PedScriptedTaskRecordData.cpp
    source/game/Peds/PedScriptedTaskRecord.cpp
    source/game/Peds/LoadedCarGroup.cpp
    source/game/Peds/InterestingEvents.cpp
    source/game/Peds/Decision.cpp
    source/game/HUD/WidgetRouletteSpin.cpp
    source/game/HUD/WidgetRegionHydraulics.cpp
    source/game/HUD/WidgetRegionFlick.cpp
    source/game/HUD/WidgetRegionDriveHybrid.cpp
    source/game/HUD/WidgetRegionArcadeStick.cpp
    source/game/HUD/WidgetRaceResults.cpp
    source/game/HUD/WidgetButtonVehicleShoot.cpp
    source/game/HUD/TapEffect.cpp
    source/game/HUD/SettingsScreen.cpp
    source/game/HUD/HoldEffect.cpp
    source/game/Fx/FxMemoryPool.cpp
    source/game/Fx/FxInterpInfoFloat.cpp
    source/game/Fx/FxEmitter_c.cpp
    source/game/Events/InformGroupEventQueue.cpp
    source/game/Events/InformFriendsEventQueue.cpp
    source/game/Events/EventPlayerCommandToGroup.cpp
    source/game/Events/EventPassObject.cpp
    source/game/Events/EventLeanOnVehicle.cpp
    source/game/Events/EventLeaderQuitEnteringCarAsDriver.cpp
    source/game/Events/EventLeaderExitedCarAsDriver.cpp
    source/game/Events/EventGlobalGroup.cpp
    source/game/Core/Rope.cpp
    source/game/Core/LoadMonitor.cpp
    source/game/Core/Fire.cpp
    source/game/Core/AccidentManager.cpp
    source/game/Control/UpsideDownCarCheck.cpp
    source/game/Control/RoadBlocks.cpp
    source/game/Control/Checkpoints.cpp
    source/game/Control/CarGenerator.cpp
    source/game/Buildings/FurnitureManager.cpp
    source/game/Audio/AEWaterCannonAudioEntity.cpp
    source/game/Audio/AEMP3TrackLoader.cpp
    source/game/Audio/AEDataStream.cpp
    source/game/Control/StuntJumpManager.cpp
    source/game/Task/TaskSimpleRunAnim.cpp
    source/game/Control/StuckCarCheck.cpp
    source/game/Control/MissionCleanup.cpp
    source/game/Renderer/PlantSurfPropMgr.cpp
    source/game/HUD/WidgetTapMeter.cpp
    source/game/HUD/WidgetReplay.cpp
    source/game/HUD/WidgetRacing.cpp
    source/game/HUD/LanguageScreen.cpp
    source/game/HUD/MainMenuScreen.cpp
    source/game/Renderer/Mirrors.cpp
    source/game/Renderer/CustomRoadsignMgr.cpp
    source/game/Renderer/CustomCarPlateMgr.cpp
    source/game/Vehicles/Buoyancy.cpp
    source/game/Audio/AEBankLoader.cpp
    source/game/Task/Formation.cpp
    source/game/Task/TaskSimpleDuckWhileShotsWhizzing.cpp
    source/game/Task/TaskComplexChat.cpp
    source/game/Task/TaskComplexPartnerGreet.cpp
    source/game/Task/TaskComplexPartnerDeal.cpp
    source/game/Task/TaskInteriorLieInBed.cpp
    source/game/Task/TaskInteriorSitInChair.cpp
    source/game/Task/TaskInteriorGoToInfo.cpp
    source/game/Task/TaskInteriorShopKeeper.cpp
    source/game/Task/TaskComplexGoToPointAndStandStillTimed.cpp
    source/game/Task/TaskLeanOnVehicle.cpp
    source/game/Task/TaskComplexSignalAtPed.cpp
    source/game/Task/TaskComplexStareAtPed.cpp
    source/game/Task/TaskGangHasslePed.cpp
    source/game/Task/TaskSimpleCarSetPedOut.cpp
    source/game/Task/TaskSimpleCarGoToPointNearDoorUntilDoorNotInUse.cpp
    source/game/Task/TaskSimpleCarWaitToSlowDown.cpp
    source/game/Task/TaskSimpleWaitUntilAreaCodesMatch.cpp
    source/game/Task/TaskSimpleClearLookAt.cpp
    source/game/Task/TaskSimpleIKPointArm.cpp
    source/game/Task/TaskSimplePlayerOnFire.cpp
    source/game/Task/TaskComplexUseScriptedAttractor.cpp
    source/game/Task/TaskComplexUseAttractorPartner.cpp
    source/game/Task/TaskComplexAttractorPartnerWait.cpp
    source/game/Task/TaskSimpleWaitForPizza.cpp
    source/game/Task/TaskSimpleWaitForBus.cpp
    source/game/Task/TaskComplexUseAttractor.cpp
    source/game/Task/TaskComplexWaitAtAttractor.cpp
    source/game/Task/TaskSimpleDrownInCar.cpp
    source/game/Task/TaskSimpleDuckToggle.cpp
    source/game/Task/TaskSimpleSetKindaStayInSamePlace.cpp
    source/game/Task/TaskSimpleSetStayInSamePlace.cpp
    source/game/Task/TaskSimpleStandStill.cpp
    source/game/Task/TaskComplexKillPedFromBoat.cpp
    source/game/Task/TaskComplexKillPedOnFootStealth.cpp
    source/game/Task/TaskSimpleFightingControl.cpp
    source/game/Peds/BoneNodeManager.cpp
    source/game/Peds/CopPed.cpp
    source/game/Task/TaskComplexCarDriveMission.cpp
    source/game/Task/TaskSimpleDieInCar.cpp
    source/game/Peds/PedClothesDesc.cpp
    source/game/Events/EventSoundQuiet.cpp
    source/game/Events/EventPotentialWalkIntoFire.cpp
    source/game/Events/EventCarUpsideDown.cpp
    source/game/Events/EventSpecial.cpp
    source/game/Events/EventCopCarBeingStolen.cpp
    source/game/Events/EventVehicleDied.cpp
    source/game/Events/EventInAir.cpp
    source/game/Events/EventVehicleThreat.cpp
    source/game/Events/EventVehicleToSteal.cpp
    source/game/Events/EventPedToFlee.cpp
    source/game/Events/EventPedToChase.cpp
    source/game/Events/EventSexyVehicle.cpp
    source/game/Events/EventChatPartner.cpp
    source/game/Events/EventRevived.cpp
    source/game/Task/TaskSimpleRunTimedAnim.cpp
    source/game/Events/EventLeaderEnteredCarAsDriver.cpp
    source/game/Objects/Pickup.cpp
    source/game/Events/EventAcquaintancePed.cpp
    source/game/Renderer/PPTriPlantBuffer.cpp
    source/game/HUD/WidgetWager.cpp
    source/game/HUD/WidgetThumbCircle.cpp
    source/game/HUD/WidgetRegionSteer.cpp
    source/game/HUD/WidgetRegionSprint.cpp
    source/game/HUD/WidgetRegion.cpp
    source/game/HUD/WidgetListShop.cpp
    source/game/Renderer/Coronas.cpp
    source/game/Vehicles/WaterCreatureManager.cpp
    source/game/Task/TaskComplexFollowLeaderAnyMeans.cpp
    source/game/Task/TaskSimplePutDownEntity.cpp
    source/game/Task/TaskSimpleArrestPed.cpp
    source/game/Task/TaskComplexWaitForPed.cpp
    source/game/Task/TaskInteriorUseInfo.cpp
    source/game/Task/TaskInteriorBeInOffice.cpp
    source/game/Task/TaskInteriorBeInHouse.cpp
    source/game/Task/TaskComplexInvestigateDisturbance.cpp
    source/game/Task/TaskSimpleSlideToCoord.cpp
    source/game/Task/TaskComplexGoToAttractor.cpp
    source/game/Task/TaskComplexWanderStandard.cpp
    source/game/Task/TaskComplexEnterAnyCarAsDriver.cpp
    source/game/Task/TaskComplexFleeShooting.cpp
    source/game/Task/TaskComplexFleeEntity.cpp
    source/game/Task/TaskComplexUseWaterCannon.cpp
    source/game/Task/TaskComplexDriveFireTruck.cpp
    source/game/Task/TaskSimpleBikeJacked.cpp
    source/game/Task/TaskComplexGetOnBoatSeat.cpp
    source/game/Task/TaskComplexInWater.cpp
    source/game/Task/TaskSimpleIKLookAt.cpp
    source/game/Task/TaskComplexWaitForBus.cpp
    source/game/Task/TaskComplexWaitForDryWeather.cpp
    source/game/Task/TaskComplexUseEffect.cpp
    source/game/Task/TaskComplexHitResponse.cpp
    source/game/Task/TaskSimpleTired.cpp
    source/game/Task/TaskSimpleStealthKill.cpp
    source/game/Task/TaskComplexKillAllThreats.cpp
    source/game/Task/TaskSimpleBeHit.cpp
    source/game/Task/TaskSimpleBeHitWhileMoving.cpp
    source/game/Task/TaskSimpleBeKickedOnGround.cpp
    source/game/Peds/AttractorScanner.cpp
    source/game/Peds/PedIK.cpp
    source/game/Task/TaskComplexPartnerChat.cpp
    source/game/Task/TaskSimpleCarSetTempAction.cpp
    source/game/Task/TaskComplexCarDriveWander.cpp
    source/game/Task/TaskComplexDragPedFromCar.cpp
    source/game/Task/TaskSimpleHurtPedWithCar.cpp
    source/game/Task/TaskSimpleRunNamedAnim.cpp
    source/game/Task/TaskSimpleTriggerLookAt.cpp
    source/game/Task/TaskSimpleDead.cpp
    source/game/Peds/Clothes.cpp
    source/game/Core/Ropes.cpp
    source/game/Bugstar/BugstarInterface.cpp
    source/game/Audio/AECutsceneTrackManager.cpp
    source/game/Audio/AEAudioUtility.cpp
    source/game/Events/EventAreaCodes.cpp
    source/game/Events/EventFireNearby.cpp
    source/game/Events/EventVehicleDamage.cpp
    source/game/Events/EventInWater.cpp
    source/game/Events/EventHitByWaterCannon.cpp
    source/game/Events/EventSeenPanickedPed.cpp
    source/game/Events/EventVehicleOnFire.cpp
    source/game/Events/EventAttractor.cpp
    source/game/Events/EventSexyPed.cpp
    source/game/Events/EventPotentialWalkIntoObject.cpp
    source/game/Events/EventPotentialWalkIntoVehicle.cpp
    source/game/Events/PedDamageResponseCalculator.cpp
    source/game/Events/EventPedCollisionWithPed.cpp
    source/game/Events/EventVehicleCollision.cpp
    source/game/Events/EventGunShotWhizzedBy.cpp
    source/game/Control/Restart.cpp
    source/game/Task/Task.cpp
    source/game/Control/EntryExit.cpp
    source/game/Renderer/CustomBuildingRenderer.cpp
    source/game/HUD/WidgetRegionSteeringSelection.cpp
    source/game/HUD/WidgetInfoFrame.cpp
    source/game/HUD/AudioScreen.cpp
    source/game/Renderer/RenderQueue.cpp
    source/game/Weapons/ProjectileInfo.cpp
    source/game/Weapons/Explosion.cpp
    source/game/Renderer/RealTimeShadowManager.cpp
    source/game/Core/Text.cpp
    source/game/Task/TaskComplexExtinguishFires.cpp
    source/game/Task/TaskComplexReactToGunAimedAt.cpp
    source/game/Task/TaskComplexFollowPedFootsteps.cpp
    source/game/Task/TaskSimpleShakeFist.cpp
    source/game/Task/TaskComplexCopInCar.cpp
    source/game/Task/TaskComplexArrestPed.cpp
    source/game/Task/TaskComplexWalkAlongsidePed.cpp
    source/game/Task/TaskComplexStuckInAir.cpp
    source/game/Task/TaskSimpleFall.cpp
    source/game/Task/TaskComplexGetUpAndStandStill.cpp
    source/game/Task/TaskSimpleGetUp.cpp
    source/game/Task/TaskInteriorSitAtDesk.cpp
    source/game/Task/TaskComplexGangJoinRespond.cpp
    source/game/Task/TaskComplexPassObject.cpp
    source/game/Task/TaskGangHassleVehicle.cpp
    source/game/Task/TaskComplexExtinguishFireOnFoot.cpp
    source/game/Task/TaskComplexPresentIDToCop.cpp
    source/game/Task/TaskComplexMoveBackAndJump.cpp
    source/game/Task/TaskSimpleEvasiveDive.cpp
    source/game/Task/TaskSimpleHitHead.cpp
    source/game/Task/TaskComplexGoToBoatSteeringWheel.cpp
    source/game/Task/TaskComplexCarSlowBeDraggedOutAndStandUp.cpp
    source/game/Task/TaskSimpleCarWaitForDoorNotToBeInUse.cpp
    source/game/Task/TaskSimpleCarShuffle.cpp
    source/game/Task/TaskSimplePickUpBike.cpp
    source/game/Task/TaskSimpleCarOpenLockedDoorFromOutside.cpp
    source/game/Task/TaskComplexStealCar.cpp
    source/game/Task/TaskComplexEnterBoatAsDriver.cpp
    source/game/Task/TaskComplexUseScriptedBrain.cpp
    source/game/Task/TaskComplexUseGoggles.cpp
    source/game/Task/TaskComplexUseClosestFreeScriptedAttractor.cpp
    source/game/Task/TaskSimpleIKChain.cpp
    source/game/Task/TaskComplexHitByGunResponse.cpp
    source/game/Task/TaskSimpleTurn180.cpp
    source/game/Task/TaskComplexObserveTrafficLights.cpp
    source/game/Task/TaskSimpleStandUp.cpp
    source/game/Task/TaskSimpleSitDown.cpp
    source/game/Task/TaskComplexKillPedGroupOnFoot.cpp
    source/game/Task/TaskComplexRoadRage.cpp
    source/game/Task/TaskComplexReactToAttack.cpp
    source/game/Task/TaskSimpleThrowProjectile.cpp
    source/game/Task/TaskSimpleGunControl.cpp
    source/game/Task/TaskComplexSeekEntityAiming.cpp
    source/game/Task/TaskComplexDrivePointRoute.cpp
    source/game/Task/TaskSimplePlayHandSignalAnim.cpp
    source/game/Task/TaskComplexGoPickUpEntity.cpp
    source/game/Task/TaskSimpleFacial.cpp
    source/game/Task/TaskComplexInAirAndLand.cpp
    source/game/Vehicles/HandlingDataMgr.cpp
    source/game/Audio/AEWaveDecoder.cpp
    source/game/Audio/AEAmbienceTrackManager.cpp
    source/game/Events/EventDanger.cpp
    source/game/Events/EventGotKnockedOverByCar.cpp
    source/game/Events/EventStuckInAir.cpp
    source/game/Events/EventPedEnteredMyVehicle.cpp
    source/game/Events/EventPotentialWalkIntoPed.cpp
    source/game/Events/EventPotentialGetRunOver.cpp
    source/game/Events/EventDeadPed.cpp
    source/game/Events/EventDeath.cpp
    source/game/Events/EventObjectCollision.cpp
    source/game/Fx/FxSystemBP.cpp
    source/game/Control/TrafficLights.cpp
    source/game/Task/TaskComplexWanderCop.cpp
    source/game/Scripts/StreamedScripts.cpp
    source/game/HUD/WidgetRegionTouchLayoutSelection.cpp
    source/game/HUD/WidgetButtonAnimated.cpp
    source/game/HUD/WidgetButton.cpp
    source/game/Renderer/EmuShader.cpp
    source/game/Weapons/WeaponEffects.cpp
    source/game/Renderer/RealTimeShadow.cpp
    source/game/Task/TaskComplexInvestigateDeadPed.cpp
    source/game/Task/TaskComplexFollowLeaderInFormation.cpp
    source/game/Task/TaskComplexBeInCouple.cpp
    source/game/Task/TaskComplexJump.cpp
    source/game/Task/TaskSimpleLand.cpp
    source/game/Task/TaskComplexGotoDoorAndOpen.cpp
    source/game/Task/TaskGoToVehicleAndLean.cpp
    source/game/Task/TaskComplexGangFollower.cpp
    source/game/Task/TaskSimpleCarFallOut.cpp
    source/game/Task/TaskSimpleCarSlowBeDraggedOut.cpp
    source/game/Task/TaskSimpleCarSlowDragPedOut.cpp
    source/game/Task/TaskSimpleCarJumpOut.cpp
    source/game/Task/TaskSimpleCarGetOut.cpp
    source/game/Task/TaskSimpleCarGetIn.cpp
    source/game/Task/TaskSimpleCarCloseDoorFromOutside.cpp
    source/game/Task/TaskSimpleCarCloseDoorFromInside.cpp
    source/game/Task/TaskSimpleCarOpenDoorFromOutside.cpp
    source/game/Task/TaskSimpleCarAlign.cpp
    source/game/Task/TaskComplexEnterCarAsDriverTimed.cpp
    source/game/Task/TaskComplexOnFire.cpp
    source/game/Task/TaskComplexDestroyCarArmed.cpp
    source/game/Task/TaskComplexDestroyCarMelee.cpp
    source/game/Task/TaskComplexKillPedOnFootMelee.cpp
    source/game/Task/TaskComplexFleeAnyMeans.cpp
    source/game/Task/TaskComplexGoToPointAiming.cpp
    source/game/Task/TaskComplexSmartFleeEntity.cpp
    source/game/Task/TaskComplexGoToPointAndStandStillAndAchieveHeading.cpp
    source/game/Task/TaskSimpleAchieveHeading.cpp
    source/game/Task/TaskComplexEnterCarAsPassengerWait.cpp
    source/game/Task/TaskComplexLeaveBoat.cpp
    source/game/Task/TaskComplexLeaveCarAndWander.cpp
    source/game/Task/TaskComplexLeaveCarAndFlee.cpp
    source/game/Task/TaskComplexWaitForBackup.cpp
    source/game/Task/TaskComplexWalkRoundFire.cpp
    source/game/Task/TaskSimpleKillPedWithCar.cpp
    source/game/Task/TaskSimpleEvasiveStep.cpp
    source/game/Task/TaskSimpleChoking.cpp
    source/game/Task/TaskSimpleInAir.cpp
    source/game/Task/TaskSimpleSitIdle.cpp
    source/game/Task/TaskComplexUseSequence.cpp
    source/game/Peds/PedType.cpp
    source/game/Core/Directory.cpp
    source/game/Audio/AEPedlessSpeechAudioEntity.cpp
    source/game/Events/EventScriptCommand.cpp
    source/game/Events/EventVehicleHitAndRun.cpp
    source/game/Events/EventGroupEvent.cpp
    source/game/Events/EventDraggedOutCar.cpp
    source/game/Peds/DecisionMakerTypes.cpp
    source/game/HUD/OnscreenTimer.cpp
    source/game/Renderer/MBlur.cpp
    source/game/HUD/WidgetSlider.cpp
    source/game/HUD/WidgetRegionMove.cpp
    source/game/HUD/FlowScreen.cpp
    source/game/Renderer/ES2Shader.cpp
    source/game/Task/TaskComplexFacial.cpp
    source/game/Task/TaskComplexKillCriminal.cpp
    source/game/Task/TaskSimpleJump.cpp
    source/game/Task/TaskSimpleGoToPointFine.cpp
    source/game/Task/TaskComplexFleePoint.cpp
    source/game/Task/TaskComplexShuffleSeats.cpp
    source/game/Task/TaskComplexLeaveCarAsPassengerWait.cpp
    source/game/Task/TaskComplexUseMobilePhone.cpp
    source/game/Task/TaskSimpleIKManager.cpp
    source/game/Task/TaskComplexUsePairedAttractor.cpp
    source/game/Task/TaskComplexSunbathe.cpp
    source/game/Task/TaskComplexDieInCar.cpp
    source/game/Task/TaskComplexSeekCoverUntilTargetDead.cpp
    source/game/Task/TaskComplexKillPedOnFootArmed.cpp
    source/game/Peds/PedGroup.cpp
    source/game/Task/TaskComplexDestroyCar.cpp
    source/game/Task/TaskComplexGoToPointAndStandStill.cpp
    source/game/Task/TaskComplexEnterCarAsPassengerTimed.cpp
    source/game/Task/TaskComplexDriveToPoint.cpp
    source/game/Task/TaskComplexScreamInCarThenLeave.cpp
    source/game/Task/TaskComplexEvasiveCower.cpp
    source/game/Task/TaskComplexEvasiveStep.cpp
    source/game/Task/TaskComplexFallToDeath.cpp
    source/game/Task/TaskComplexCrossRoadLookAndAchieveHeading.cpp
    source/game/Task/TaskComplexObserveTrafficLightsAndAchieveHeading.cpp
    source/game/Task/TaskComplexSitDownThenIdleThenStandUp.cpp
    source/game/Task/TaskComplexDie.cpp
    source/game/Task/TaskSimpleGiveCPR.cpp
    source/game/Task/TaskComplexTreatAccident.cpp
    source/game/Peds/PedGroups.cpp
    source/game/Network/NetworkPC.cpp
    source/game/Audio/AEStaticChannel.cpp
    source/game/Audio/AESmoothFadeThread.cpp
    source/game/Events/EventBuildingCollision.cpp
    source/game/Control/PhoneInfo.cpp
    source/game/Events/EventEditableResponse.cpp
    source/game/Renderer/CarFXRenderer.cpp
    source/game/HUD/WidgetRegionLook.cpp
    source/game/Audio/AEMP3Decoder.cpp
    source/game/Renderer/RQTexture.cpp
    source/game/Renderer/Weather.cpp
    source/game/Vehicles/MonsterTruck.cpp
    source/game/Task/TaskComplexPartner.cpp
    source/game/Task/TaskComplexProstituteSolicit.cpp
    source/game/Task/TaskComplexTrackEntity.cpp
    source/game/Task/TaskComplexSmartFleePoint.cpp
    source/game/Task/TaskComplexCarSlowBeDraggedOut.cpp
    source/game/Task/TaskSimpleDie.cpp
    source/game/Peds/PedDebugVisualiser.cpp
    source/game/Task/TaskComplexKillPedOnFoot.cpp
    source/game/Task/TaskComplexTurnToFaceEntityOrCoord.cpp
    source/game/Task/TaskComplexGoToPointAnyMeans.cpp
    source/game/Task/TaskComplexWalkRoundObject.cpp
    source/game/Task/TaskComplexEvasiveDiveAndGetUp.cpp
    source/game/Task/TaskComplexPlayHandSignalAnim.cpp
    source/game/Task/TaskComplexBeInGroup.cpp
    source/game/Peds/OctTree.cpp
    source/game/Audio/AETwinLoopSoundEntity.cpp
    source/game/Audio/AESoundManager.cpp
    source/game/Audio/AEAudioChannel.cpp
    source/game/Events/EventGunAimedAt.cpp
    source/game/Fx/FxEmitter.cpp
    source/game/HUD/AdjustableHUD.cpp
    source/game/Renderer/GrassRenderer.cpp
    source/game/Control/Conversations.cpp
    source/game/HUD/HIDJoystick.cpp
    source/game/Vehicles/QuadBike.cpp
    source/game/Vehicles/Bmx.cpp
    source/game/Task/TaskComplexPolicePursuit.cpp
    source/game/Task/TaskSimplePlayerOnFoot.cpp
    source/game/Task/TaskComplexUseSwatRope.cpp
    source/game/Task/Cover.cpp
    source/game/Task/TaskComplexFollowPatrolRoute.cpp
    source/game/Task/TaskComplexGoToCarDoorAndStandStill.cpp
    source/game/Core/IdleCam.cpp
    source/game/Events/EventGunShot.cpp
    source/game/Task/TaskComplexHitPedWithCar.cpp
    source/game/Task/TaskComplexFallAndStayDown.cpp
    source/game/Events/EventGroup.cpp
    source/game/Fx/FxList.cpp
    source/game/Control/ScriptsForBrains.cpp
    source/game/Vehicles/Trailer.cpp
    source/game/Task/TaskComplexMedicTreatInjuredPed.cpp
    source/game/Bugstar/Bug.cpp
    source/game/Audio/AEPoliceScannerAudioEntity.cpp
    source/game/Task/TaskComplexSequence.cpp
    source/game/Audio/OALSource.cpp
    source/game/Audio/AEMP3BankLoader.cpp
    source/game/Renderer/Glass.cpp
    source/game/Task/TaskComplexAvoidEntity.cpp
    source/game/Task/TaskComplexEnterCar.cpp
    source/game/Task/TaskSimpleGangDriveBy.cpp
    source/game/Task/TaskComplexCarDrive.cpp
    source/game/Task/TaskComplexLeaveCar.cpp
    source/game/Task/TaskComplexWalkRoundCar.cpp
    source/game/Task/TaskComplexFallAndGetUp.cpp
    source/game/Core/QuadTree.cpp
    source/game/Core/Localisation.cpp
    source/game/Audio/AEWeaponAudioEntity.cpp
    source/game/Task/TaskComplexGangLeader.cpp
    source/game/Peds/BoneNode.cpp
    source/game/Task/TaskSimpleSwim.cpp
    source/game/HUD/LoadingScreen.cpp
    source/game/Audio/AEScriptAudioEntity.cpp
    source/game/Control/Darkel.cpp
    source/game/Events/Event.cpp
    source/game/HUD/WidgetPlayerInfo.cpp
    source/game/Task/TaskSimpleJetPack.cpp
    source/game/Task/TaskComplexAvoidOtherPedWhileWandering.cpp
    source/game/Task/TaskComplexFollowPointRoute.cpp
    source/game/Task/TaskComplexWalkRoundBuildingAttempt.cpp
    source/game/Core/TimeCycle.cpp
    source/game/Audio/AEStreamThread.cpp
    source/game/Audio/AEPedAudioEntity.cpp
    source/game/Audio/AECollisionAudioEntity.cpp
    source/game/Core/TagManager.cpp
    source/game/Renderer/CustomBuildingPipeline.cpp
    source/game/HUD/WidgetList.cpp
    source/game/HUD/HIDKeyboard.cpp
    source/game/Renderer/CullZones.cpp
    source/game/Renderer/Clouds.cpp
    source/game/Task/TaskSimpleHoldEntity.cpp
    source/game/Task/TaskComplexWander.cpp
    source/game/Peds/IKChainManager.cpp
    source/game/Task/TaskSimpleDuck.cpp
    source/game/Renderer/3dMarkers.cpp
    source/game/Core/Pools.cpp
    source/game/HUD/WidgetHelpText.cpp
    source/game/Renderer/Sprite.cpp
    source/game/Renderer/ShadowCamera.cpp
    source/game/Task/TaskManager.cpp
    source/game/Core/Game.cpp
    source/game/Events/EventKnockOffBike.cpp
    source/game/Task/TaskSimpleCarDrive.cpp
    source/game/Task/TaskSimpleClimb.cpp
    source/game/Core/GenericGameStorage.cpp
    source/game/Peds/PopCycle.cpp
    source/game/Peds/IKChain.cpp
    source/game/Peds/PedAttractor.cpp
    source/game/Core/Zones.cpp
    source/game/Core/FireManager.cpp
    source/game/HUD/KeyboardControlsScreen.cpp
    source/game/Vehicles/DamageMgr.cpp
    source/game/Vehicles/Boat.cpp
    source/game/Peds/PedGroupMembership.cpp
    source/game/Task/TaskComplexFollowNodeRoute.cpp
    source/game/Buildings/InteriorManager.cpp
    source/game/Audio/AEStreamingChannel.cpp
    source/game/Vehicles/CarAI.cpp
    source/game/Renderer/TxdStore.cpp
    source/game/Task/TaskSimpleUseGun.cpp
    source/game/HUD/MenuScreen.cpp
    source/game/Vehicles/Plane.cpp
    source/game/Vehicles/Heli.cpp
    source/game/Peds/PedAttractorManager.cpp
    source/game/Fx/FxManager.cpp
    source/game/Control/EntryExitManager.cpp
    source/game/Renderer/PlantMgr.cpp
    source/game/Core/MemoryMgr.cpp
    source/game/Peds/ClothesBuilder.cpp
    source/game/HUD/Messages.cpp
    source/game/HUD/Hud.cpp
    source/game/Events/EventDamage.cpp
    source/game/Task/TaskAttack.cpp
    source/game/Renderer/CustomCarEnvMapPipeline.cpp
    source/game/Control/Record.cpp
    source/game/Core/PlayerInfo.cpp
    source/game/HUD/MenuSystem.cpp
    source/game/Renderer/CustomBuildingDNPipeline.cpp
    source/game/Renderer/TextureDatabaseRuntime.cpp
    source/game/Core/GameLogic.cpp
    source/game/Renderer/Shadows.cpp
    source/game/HUD/SelectScreen.cpp
    source/game/Peds/GroupEventHandler.cpp
    source/game/Buildings/IplStore.cpp
    source/game/Core/Wanted.cpp
    source/game/HUD/MobileMenu.cpp
    source/game/Task/TaskCarUtils.cpp
    source/game/Core/Renderer.cpp
    source/game/Core/Shopping.cpp
    source/game/Core/GangWars.cpp
    source/game/Peds/PedGroupIntelligence.cpp
    source/game/Objects/Garages.cpp
    source/game/Objects/Garage.cpp
    source/game/HUD/HID.cpp
    source/game/Audio/AESound.cpp
    source/game/Objects/Pickups.cpp
    source/game/Fx/FxSystem.cpp
    source/game/Fx/Fx.cpp
    source/game/Weapons/Weapon.cpp
    source/game/Peds/PedGeometryAnalyser.cpp
    source/game/Audio/AERadioTrackManager.cpp
    source/game/Renderer/Sprite2d.cpp
    source/game/HUD/Font.cpp
    source/game/Renderer/PostEffects.cpp
    source/game/Core/WaterLevel.cpp
    source/game/Vehicles/Train.cpp
    source/game/Vehicles/Bike.cpp
    source/game/HUD/TouchInterface.cpp
    source/game/HUD/Widget.cpp
    source/game/Peds/Population.cpp
    source/game/HUD/MenuManager.cpp
    source/game/Audio/AEAudioHardware.cpp
    source/game/Audio/AEPedSpeechAudioEntity.cpp
    source/game/HUD/Radar.cpp
    source/game/Peds/PedIntelligence.cpp
    source/game/Scripts/RunningScript.cpp
    source/game/Audio/AEVehicleAudioEntity.cpp
    source/game/Peds/PlayerPed.cpp
    source/game/Scripts/TheScripts.cpp
    source/game/Events/EventHandler.cpp
    source/game/Audio/AudioEngine.cpp
    source/game/Peds/Ped.cpp
    source/game/Vehicles/Automobile.cpp
    source/game/Vehicles/Vehicle.cpp
    source/game/Core/PathFind.cpp
    source/game/Vehicles/CarCtrl.cpp
    source/game/Renderer/VisibilityPlugins.cpp
    source/game/Core/Cam.cpp
    source/game/Core/FileMgr.cpp
    source/game/Core/FileLoader.cpp
    source/game/Core/Interior.cpp
    source/game/Core/Cheat.cpp
    source/game/Core/ControllerConfig.cpp
    source/game/Core/Camera.cpp
    source/game/Core/Streaming.cpp
    source/game/Core/Stats.cpp
    source/game/Core/World.cpp
    source/game/Core/Pad.cpp
    source/game/Objects/ProcObjects.cpp
    source/game/Core/Physical.cpp
    source/game/Core/Entity.cpp
    source/game/Objects/Object.cpp
    source/game/Buildings/Building.cpp
    source/game/Core/SurfaceInfos.cpp
    source/game/ModelInfo/VehicleModelInfo.cpp
    source/game/ModelInfo/PedWeaponTimeModelInfo.cpp
    source/game/ModelInfo/ModelInfo.cpp
    source/game/Core/Placeable.cpp
    source/game/ModelInfo/ClumpModelInfo.cpp
    source/game/ModelInfo/BaseModelInfo.cpp
    source/game/Animation/CutsceneMgr.cpp
    source/game/Collision/Collision.cpp
    source/game/Animation/AnimBlendUpdate.cpp
    source/game/Animation/AnimManager.cpp
    source/game/Animation/RpAnimBlend.cpp
    source/game/Collision/ColStore.cpp
    source/game/Animation/AnimBlendAssocGroup.cpp
    source/game/Collision/ColAccel.cpp
    source/game/Animation/MemoryHeap.cpp
    source/game/Animation/AnimBlendAssociation.cpp
    source/game/Collision/ColModel.cpp
    source/game/Animation/AnimBlendNode.cpp
    source/game/Maths/Maths.cpp
    source/game/Animation/AnimBlendHierarchy.cpp
    source/game/Animation/AnimBlendSequence.cpp
    source/game/Collision/ColPrimitives.cpp
    source/game/Maths/Matrix.cpp
    source/game/Core/Timer.cpp
    source/game/Core/Clock.cpp
    source/game/Core/KeyGen.cpp
    source/game/Core/General.cpp
    source/game/Core/Range.cpp
    source/library/game_service/L02WarGameService.cpp
    source/library/global_ctors/L06GlobalCtors.cpp
    source/library/libpng/L13PngGet.cpp
    source/library/libpng/L15PngSet.cpp
    source/library/nv_libs/L27NvMatrix.cpp
    source/library/nv_libs/L30NvMisc.cpp
    source/library/zlib/L47Zlib.cpp
    source/library/game_service/L01GameService.cpp
    source/library/global_ctors/L03GlobalCtors.cpp
    source/library/global_ctors/L04GlobalCtors.cpp
    source/library/global_ctors/L05GlobalCtors.cpp
    source/library/jpeg/L11Jpeg.cpp
    source/library/libpng/L16PngWrite.cpp
    source/library/libpng/L20PngMisc.cpp
    source/library/mpg123/L23MpgFrame.cpp
    source/library/nv_libs/L29NvFileLog.cpp
    source/library/os_android/L39AndFileThread.cpp
    source/library/os_android/L40AndMainService.cpp
    source/library/os_android/L41AndSystemInput.cpp
    source/library/os_android/L42AndMisc.cpp
    source/library/os_base/L44LibStringUtils.cpp
    source/library/war_media/L46WarMedia.cpp
    source/library/jpeg/L07Jpeg.cpp
    source/library/jpeg/L08Jpeg.cpp
    source/library/jpeg/L09Jpeg.cpp
    source/library/jpeg/L10Jpeg.cpp
    source/library/libpng/L12Png.cpp
    source/library/libpng/L14PngRutil.cpp
    source/library/libpng/L17PngWutil.cpp
    source/library/libpng/L18PngRead.cpp
    source/library/libpng/L19PngRtran.cpp
    source/library/mpg123/L21Mpg123.cpp
    source/library/mpg123/L22MpgReaders.cpp
    source/library/mpg123/L24MpgFormat.cpp
    source/library/mpg123/L25MpgParse.cpp
    source/library/mpg123/L26MpgMisc.cpp
    source/library/nv_libs/L28NvEventQuat.cpp
    source/library/os_base/L43LibInputZip.cpp
    source/library/zlib/L48ZlibInf.cpp
    source/library/openal/L31AlEffect.cpp
    source/library/openal/L32Alc.cpp
    source/library/openal/L34AlBufferFilter.cpp
    source/library/openal/L35AlHelpers.cpp
    source/library/openal/L36AlConfigListener.cpp
    source/library/openal/L37AlBackends.cpp
    source/library/openal/L38AlEffects2.cpp
    source/library/openal/L33AlSource.cpp
)
target_include_directories(gtarev PUBLIC source)

if(ANDROID)
    target_sources(gtarev PRIVATE source/hook/TargetAndroid.cpp)
    # On-device A/B selftest: dlopens the locked libGTASA.so, compares
    # original vs reversed, installs/removes the hook, prints PASS/FAIL.
    add_executable(gtarev_selftest tools/selftest/selftest.cpp)
    target_link_libraries(gtarev_selftest PRIVATE gtarev dl log)
else()
    target_sources(gtarev PRIVATE source/hook/TargetHost.cpp)
    enable_testing()
    # Host-only warning hygiene (warnings-triage, batch10):
    # -Wall surfaces unused/sign regressions in host tests, while
    # -Wno-invalid-offsetof silences the intentional VALIDATE_OFFSET
    # checks on polymorphic/non-standard-layout types (87% of the
    # previous warning noise). Android/device-test flags unchanged.
    # gtarev is defined above this branch, so it needs an explicit
    # target option; add_compile_options covers the test targets
    # defined below.
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(gtarev PRIVATE -Wall -Wextra -Wno-invalid-offsetof)
        add_compile_options(-Wall -Wextra -Wno-invalid-offsetof)
    endif()
    # Host tests define strong recording shadows for externals;
    # as more TUs reverse, transitive archive pulls increasingly
    # bring the real definitions into the same link. First
    # definition wins, which is the test's own shadow (test
    # object precedes the archives). Host tests only; the
    # Android build is a static library and unaffected.
    add_link_options(-Wl,--allow-multiple-definition)
    # Weak stubs for not-yet-reversed externals (see file header);
    # linked into every host test, strong test definitions win.
    add_library(gtarev_test_stubs OBJECT tests/collision_stubs.cpp)
    add_executable(test_foundation tests/test_foundation.cpp)
    target_link_libraries(test_foundation PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME foundation COMMAND test_foundation)
    add_executable(test_script0_free tests/test_script0_free.cpp)
    target_link_libraries(test_script0_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script0_free COMMAND test_script0_free)
    add_executable(test_no_source_free tests/test_no_source_free.cpp)
    target_link_libraries(test_no_source_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_no_source_free COMMAND test_no_source_free)
    add_executable(test_misc_free7 tests/test_misc_free7.cpp)
    target_link_libraries(test_misc_free7 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_free7 COMMAND test_misc_free7)
    add_executable(test_misc_free6 tests/test_misc_free6.cpp)
    target_link_libraries(test_misc_free6 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_free6 COMMAND test_misc_free6)
    add_executable(test_misc_free5 tests/test_misc_free5.cpp)
    target_link_libraries(test_misc_free5 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_free5 COMMAND test_misc_free5)
    add_executable(test_misc_free4 tests/test_misc_free4.cpp)
    target_link_libraries(test_misc_free4 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_free4 COMMAND test_misc_free4)
    add_executable(test_misc_free3 tests/test_misc_free3.cpp)
    target_link_libraries(test_misc_free3 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_free3 COMMAND test_misc_free3)
    add_executable(test_misc_free2 tests/test_misc_free2.cpp)
    target_link_libraries(test_misc_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_free2 COMMAND test_misc_free2)
    add_executable(test_misc_emu_free tests/test_misc_emu_free.cpp)
    target_link_libraries(test_misc_emu_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_misc_emu_free COMMAND test_misc_emu_free)
    add_executable(test_ba_sprite_gl_free2 tests/test_ba_sprite_gl_free2.cpp)
    target_link_libraries(test_ba_sprite_gl_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_sprite_gl_free2 COMMAND test_ba_sprite_gl_free2)
    add_executable(test_rt_quat_free2 tests/test_rt_quat_free2.cpp)
    target_link_libraries(test_rt_quat_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_quat_free2 COMMAND test_rt_quat_free2)
    add_executable(test_event_free2 tests/test_event_free2.cpp)
    target_link_libraries(test_event_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_free2 COMMAND test_event_free2)
    add_executable(test_visibility_plugins_free2 tests/test_visibility_plugins_free2.cpp)
    target_link_libraries(test_visibility_plugins_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_visibility_plugins_free2 COMMAND test_visibility_plugins_free2)
    add_executable(test_rw_cam_free2 tests/test_rw_cam_free2.cpp)
    target_link_libraries(test_rw_cam_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_cam_free2 COMMAND test_rw_cam_free2)
    add_executable(test_memory_mgr_free2 tests/test_memory_mgr_free2.cpp)
    target_link_libraries(test_memory_mgr_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_memory_mgr_free2 COMMAND test_memory_mgr_free2)
    add_executable(test_glass_free2 tests/test_glass_free2.cpp)
    target_link_libraries(test_glass_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_glass_free2 COMMAND test_glass_free2)
    add_executable(test_automobile_free2 tests/test_automobile_free2.cpp)
    target_link_libraries(test_automobile_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_automobile_free2 COMMAND test_automobile_free2)
    add_executable(test_task_car_accessories_free2 tests/test_task_car_accessories_free2.cpp)
    target_link_libraries(test_task_car_accessories_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_car_accessories_free2 COMMAND test_task_car_accessories_free2)
    add_executable(test_player_ped_free2 tests/test_player_ped_free2.cpp)
    target_link_libraries(test_player_ped_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_ped_free2 COMMAND test_player_ped_free2)
    add_executable(test_sarray_template tests/test_sarray_template.cpp)
    target_link_libraries(test_sarray_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_sarray_template COMMAND test_sarray_template)
    add_executable(test_cutscene_camera_free2 tests/test_cutscene_camera_free2.cpp)
    target_link_libraries(test_cutscene_camera_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cutscene_camera_free2 COMMAND test_cutscene_camera_free2)
    add_executable(test_matrix_free2 tests/test_matrix_free2.cpp)
    target_link_libraries(test_matrix_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_matrix_free2 COMMAND test_matrix_free2)
    add_executable(test_mobile_settings_free2 tests/test_mobile_settings_free2.cpp)
    target_link_libraries(test_mobile_settings_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mobile_settings_free2 COMMAND test_mobile_settings_free2)
    add_executable(test_dummy_free2 tests/test_dummy_free2.cpp)
    target_link_libraries(test_dummy_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_dummy_free2 COMMAND test_dummy_free2)
    add_executable(test_ae_radio_track_manager_free2 tests/test_ae_radio_track_manager_free2.cpp)
    target_link_libraries(test_ae_radio_track_manager_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_radio_track_manager_free2 COMMAND test_ae_radio_track_manager_free2)
    add_executable(test_jni_env_free tests/test_jni_env_free.cpp)
    target_link_libraries(test_jni_env_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_jni_env_free COMMAND test_jni_env_free)
    add_executable(test_task_seek_entity_fixed_xy tests/test_task_seek_entity_fixed_xy.cpp)
    target_link_libraries(test_task_seek_entity_fixed_xy PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_seek_entity_fixed_xy COMMAND test_task_seek_entity_fixed_xy)
    add_executable(test_task_seek_entity_veh_drv tests/test_task_seek_entity_veh_drv.cpp)
    target_link_libraries(test_task_seek_entity_veh_drv PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_seek_entity_veh_drv COMMAND test_task_seek_entity_veh_drv)
    add_executable(test_task_seek_entity_base_surf tests/test_task_seek_entity_base_surf.cpp)
    target_link_libraries(test_task_seek_entity_base_surf PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_seek_entity_base_surf COMMAND test_task_seek_entity_base_surf)
    add_executable(test_task_seek_entity_std_rad tests/test_task_seek_entity_std_rad.cpp)
    target_link_libraries(test_task_seek_entity_std_rad PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_seek_entity_std_rad COMMAND test_task_seek_entity_std_rad)
    add_executable(test_model_info_template tests/test_model_info_template.cpp)
    target_link_libraries(test_model_info_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_model_info_template COMMAND test_model_info_template)
    add_executable(test_rw_type_hf tests/test_rw_type_hf.cpp)
    target_link_libraries(test_rw_type_hf PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_type_hf COMMAND test_rw_type_hf)
    add_executable(test_rt_tile_rd tests/test_rt_tile_rd.cpp)
    target_link_libraries(test_rt_tile_rd PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_tile_rd COMMAND test_rt_tile_rd)
    add_executable(test_rw_color_free tests/test_rw_color_free.cpp)
    target_link_libraries(test_rw_color_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_color_free COMMAND test_rw_color_free)
    add_executable(test_p2_resort tests/test_p2_resort.cpp)
    target_link_libraries(test_p2_resort PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_resort COMMAND test_p2_resort)
    add_executable(test_p2_dep tests/test_p2_dep.cpp)
    target_link_libraries(test_p2_dep PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_dep COMMAND test_p2_dep)
    add_executable(test_fx_manager_free tests/test_fx_manager_free.cpp)
    target_link_libraries(test_fx_manager_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_manager_free COMMAND test_fx_manager_free)
    add_executable(test_script_free tests/test_script_free.cpp)
    target_link_libraries(test_script_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script_free COMMAND test_script_free)
    add_executable(test_script9_free tests/test_script9_free.cpp)
    target_link_libraries(test_script9_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script9_free COMMAND test_script9_free)
    add_executable(test_script8_free tests/test_script8_free.cpp)
    target_link_libraries(test_script8_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script8_free COMMAND test_script8_free)
    add_executable(test_script4_free tests/test_script4_free.cpp)
    target_link_libraries(test_script4_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script4_free COMMAND test_script4_free)
    add_executable(test_script13_free tests/test_script13_free.cpp)
    target_link_libraries(test_script13_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script13_free COMMAND test_script13_free)
    add_executable(test_script7_free tests/test_script7_free.cpp)
    target_link_libraries(test_script7_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script7_free COMMAND test_script7_free)
    add_executable(test_script2_free tests/test_script2_free.cpp)
    target_link_libraries(test_script2_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script2_free COMMAND test_script2_free)
    add_executable(test_script11_free tests/test_script11_free.cpp)
    target_link_libraries(test_script11_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script11_free COMMAND test_script11_free)
    add_executable(test_phones_free tests/test_phones_free.cpp)
    target_link_libraries(test_phones_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_phones_free COMMAND test_phones_free)
    add_executable(test_rq_math_free tests/test_rq_math_free.cpp)
    target_link_libraries(test_rq_math_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_math_free COMMAND test_rq_math_free)
    add_executable(test_rq_draw_free tests/test_rq_draw_free.cpp)
    target_link_libraries(test_rq_draw_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_draw_free COMMAND test_rq_draw_free)
    add_executable(test_render_queue_cpp_free tests/test_render_queue_cpp_free.cpp)
    target_link_libraries(test_render_queue_cpp_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_render_queue_cpp_free COMMAND test_render_queue_cpp_free)
    add_executable(test_rq_es2_shader_builder_free tests/test_rq_es2_shader_builder_free.cpp)
    target_link_libraries(test_rq_es2_shader_builder_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_shader_builder_free COMMAND test_rq_es2_shader_builder_free)
    add_executable(test_rw_tex_db_template tests/test_rw_tex_db_template.cpp)
    target_link_libraries(test_rw_tex_db_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_tex_db_template COMMAND test_rw_tex_db_template)
    add_executable(test_rq_es2_debug_free tests/test_rq_es2_debug_free.cpp)
    target_link_libraries(test_rq_es2_debug_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_debug_free COMMAND test_rq_es2_debug_free)
    add_executable(test_skin_mbr_matfx tests/test_skin_mbr_matfx.cpp)
    target_link_libraries(test_skin_mbr_matfx PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_skin_mbr_matfx COMMAND test_skin_mbr_matfx)
    add_executable(test_os_intf tests/test_os_intf.cpp)
    target_link_libraries(test_os_intf PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_os_intf COMMAND test_os_intf)
    add_executable(test_rq_vector_template tests/test_rq_vector_template.cpp)
    target_link_libraries(test_rq_vector_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_vector_template COMMAND test_rq_vector_template)
    add_executable(test_emu_shader_template tests/test_emu_shader_template.cpp)
    target_link_libraries(test_emu_shader_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_shader_template COMMAND test_emu_shader_template)
    add_executable(test_ba_std_ogl tests/test_ba_std_ogl.cpp)
    target_link_libraries(test_ba_std_ogl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_std_ogl COMMAND test_ba_std_ogl)
    add_executable(test_font_free2 tests/test_font_free2.cpp)
    target_link_libraries(test_font_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_font_free2 COMMAND test_font_free2)
    add_executable(test_furniture_manager_free tests/test_furniture_manager_free.cpp)
    target_link_libraries(test_furniture_manager_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_furniture_manager_free COMMAND test_furniture_manager_free)
    add_executable(test_radar_free tests/test_radar_free.cpp)
    target_link_libraries(test_radar_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_radar_free COMMAND test_radar_free)
    add_executable(test_events_free tests/test_events_free.cpp)
    target_link_libraries(test_events_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_events_free COMMAND test_events_free)
    add_executable(test_real_time_shadow_free tests/test_real_time_shadow_free.cpp)
    target_link_libraries(test_real_time_shadow_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_real_time_shadow_free COMMAND test_real_time_shadow_free)
    add_executable(test_text_free tests/test_text_free.cpp)
    target_link_libraries(test_text_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_text_free COMMAND test_text_free)
    add_executable(test_net_messages_free tests/test_net_messages_free.cpp)
    target_link_libraries(test_net_messages_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_net_messages_free COMMAND test_net_messages_free)
    add_executable(test_timer_free tests/test_timer_free.cpp)
    target_link_libraries(test_timer_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_timer_free COMMAND test_timer_free)
    add_executable(test_debug_free tests/test_debug_free.cpp)
    target_link_libraries(test_debug_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_debug_free COMMAND test_debug_free)
    add_executable(test_fx_utils_free tests/test_fx_utils_free.cpp)
    target_link_libraries(test_fx_utils_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_utils_free COMMAND test_fx_utils_free)
    add_executable(test_script6_free tests/test_script6_free.cpp)
    target_link_libraries(test_script6_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script6_free COMMAND test_script6_free)
    add_executable(test_script3_free tests/test_script3_free.cpp)
    target_link_libraries(test_script3_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script3_free COMMAND test_script3_free)
    add_executable(test_script10_free tests/test_script10_free.cpp)
    target_link_libraries(test_script10_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script10_free COMMAND test_script10_free)
    add_executable(test_car_ctrl_free tests/test_car_ctrl_free.cpp)
    target_link_libraries(test_car_ctrl_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_car_ctrl_free COMMAND test_car_ctrl_free)
    add_executable(test_hid_template tests/test_hid_template.cpp)
    target_link_libraries(test_hid_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_template COMMAND test_hid_template)
    add_executable(test_rt_bmp tests/test_rt_bmp.cpp)
    target_link_libraries(test_rt_bmp PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_bmp COMMAND test_rt_bmp)
    add_executable(test_p2_alt_model tests/test_p2_alt_model.cpp)
    target_link_libraries(test_p2_alt_model PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_alt_model COMMAND test_p2_alt_model)
    add_executable(test_rw_resample tests/test_rw_resample.cpp)
    target_link_libraries(test_rw_resample PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_resample COMMAND test_rw_resample)
    add_executable(test_rw_camera_validate tests/test_rw_camera_validate.cpp)
    target_link_libraries(test_rw_camera_validate PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_camera_validate COMMAND test_rw_camera_validate)
    add_executable(test_x86_mat_bl tests/test_x86_mat_bl.cpp)
    target_link_libraries(test_x86_mat_bl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_x86_mat_bl COMMAND test_x86_mat_bl)
    add_executable(test_d3d8_tex tests/test_d3d8_tex.cpp)
    target_link_libraries(test_d3d8_tex PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_d3d8_tex COMMAND test_d3d8_tex)
    add_executable(test_pc_plants_mgr_free tests/test_pc_plants_mgr_free.cpp)
    target_link_libraries(test_pc_plants_mgr_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pc_plants_mgr_free COMMAND test_pc_plants_mgr_free)
    add_executable(test_custom_car_plate_mgr_free tests/test_custom_car_plate_mgr_free.cpp)
    target_link_libraries(test_custom_car_plate_mgr_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_car_plate_mgr_free COMMAND test_custom_car_plate_mgr_free)
    add_executable(test_ped_fight_free tests/test_ped_fight_free.cpp)
    target_link_libraries(test_ped_fight_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_fight_free COMMAND test_ped_fight_free)
    add_executable(test_ped_free tests/test_ped_free.cpp)
    target_link_libraries(test_ped_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_free COMMAND test_ped_free)
    add_executable(test_renderer_free tests/test_renderer_free.cpp)
    target_link_libraries(test_renderer_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_renderer_free COMMAND test_renderer_free)
    add_executable(test_game_free tests/test_game_free.cpp)
    target_link_libraries(test_game_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_game_free COMMAND test_game_free)
    add_executable(test_entity_free tests/test_entity_free.cpp)
    target_link_libraries(test_entity_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_free COMMAND test_entity_free)
    add_executable(test_ae_mp3_bank_loader_free tests/test_ae_mp3_bank_loader_free.cpp)
    target_link_libraries(test_ae_mp3_bank_loader_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_mp3_bank_loader_free COMMAND test_ae_mp3_bank_loader_free)
    add_executable(test_chr_print tests/test_chr_print.cpp)
    target_link_libraries(test_chr_print PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_chr_print COMMAND test_chr_print)
    add_executable(test_rw_file_system tests/test_rw_file_system.cpp)
    target_link_libraries(test_rw_file_system PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_file_system COMMAND test_rw_file_system)
    add_executable(test_rw_bin_matrix tests/test_rw_bin_matrix.cpp)
    target_link_libraries(test_rw_bin_matrix PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_bin_matrix COMMAND test_rw_bin_matrix)
    add_executable(test_im3d_pipe tests/test_im3d_pipe.cpp)
    target_link_libraries(test_im3d_pipe PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_im3d_pipe COMMAND test_im3d_pipe)
    add_executable(test_rw_pipe_free tests/test_rw_pipe_free.cpp)
    target_link_libraries(test_rw_pipe_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_pipe_free COMMAND test_rw_pipe_free)
    add_executable(test_rw_bbox_free tests/test_rw_bbox_free.cpp)
    target_link_libraries(test_rw_bbox_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_bbox_free COMMAND test_rw_bbox_free)
    add_executable(test_rq_es2_atc_conversion_free tests/test_rq_es2_atc_conversion_free.cpp)
    target_link_libraries(test_rq_es2_atc_conversion_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_atc_conversion_free COMMAND test_rq_es2_atc_conversion_free)
    add_executable(test_uv_anim_std_key tests/test_uv_anim_std_key.cpp)
    target_link_libraries(test_uv_anim_std_key PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_uv_anim_std_key COMMAND test_uv_anim_std_key)
    add_executable(test_emu_render_state tests/test_emu_render_state.cpp)
    target_link_libraries(test_emu_render_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_render_state COMMAND test_emu_render_state)
    add_executable(test_xbox_tex tests/test_xbox_tex.cpp)
    target_link_libraries(test_xbox_tex PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_xbox_tex COMMAND test_xbox_tex)
    add_executable(test_world_free2 tests/test_world_free2.cpp)
    target_link_libraries(test_world_free2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_world_free2 COMMAND test_world_free2)
    add_executable(test_prot_check tests/test_prot_check.cpp)
    target_link_libraries(test_prot_check PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_prot_check COMMAND test_prot_check)
    add_executable(test_special_fx_free tests/test_special_fx_free.cpp)
    target_link_libraries(test_special_fx_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_special_fx_free COMMAND test_special_fx_free)
    add_executable(test_clothes_free tests/test_clothes_free.cpp)
    target_link_libraries(test_clothes_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clothes_free COMMAND test_clothes_free)
    add_executable(test_pools_template tests/test_pools_template.cpp)
    target_link_libraries(test_pools_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pools_template COMMAND test_pools_template)
    add_executable(test_fx_emitter_free tests/test_fx_emitter_free.cpp)
    target_link_libraries(test_fx_emitter_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_emitter_free COMMAND test_fx_emitter_free)
    add_executable(test_script12_free tests/test_script12_free.cpp)
    target_link_libraries(test_script12_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script12_free COMMAND test_script12_free)
    add_executable(test_node_opengl_world_sector_all_in_one tests/test_node_opengl_world_sector_all_in_one.cpp)
    target_link_libraries(test_node_opengl_world_sector_all_in_one PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_node_opengl_world_sector_all_in_one COMMAND test_node_opengl_world_sector_all_in_one)
    add_executable(test_rw_tex_db_runtime tests/test_rw_tex_db_runtime.cpp)
    target_link_libraries(test_rw_tex_db_runtime PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_tex_db_runtime COMMAND test_rw_tex_db_runtime)
    add_executable(test_rw_error_free tests/test_rw_error_free.cpp)
    target_link_libraries(test_rw_error_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_error_free COMMAND test_rw_error_free)
    add_executable(test_p2_render_state tests/test_p2_render_state.cpp)
    target_link_libraries(test_p2_render_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_render_state COMMAND test_p2_render_state)
    add_executable(test_node_opengl_submit_no_light tests/test_node_opengl_submit_no_light.cpp)
    target_link_libraries(test_node_opengl_submit_no_light PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_node_opengl_submit_no_light COMMAND test_node_opengl_submit_no_light)
    add_executable(test_rw_async tests/test_rw_async.cpp)
    target_link_libraries(test_rw_async PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_async COMMAND test_rw_async)
    add_executable(test_impl_skinning tests/test_impl_skinning.cpp)
    target_link_libraries(test_impl_skinning PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_impl_skinning COMMAND test_impl_skinning)
    add_executable(test_impl_shader tests/test_impl_shader.cpp)
    target_link_libraries(test_impl_shader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_impl_shader COMMAND test_impl_shader)
    add_executable(test_emu_debug tests/test_emu_debug.cpp)
    target_link_libraries(test_emu_debug PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_debug COMMAND test_emu_debug)
    add_executable(test_ba_native_tex_gl tests/test_ba_native_tex_gl.cpp)
    target_link_libraries(test_ba_native_tex_gl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_native_tex_gl COMMAND test_ba_native_tex_gl)
    add_executable(test_ba_conv_gl tests/test_ba_conv_gl.cpp)
    target_link_libraries(test_ba_conv_gl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_conv_gl COMMAND test_ba_conv_gl)
    add_executable(test_data_block_cb tests/test_data_block_cb.cpp)
    target_link_libraries(test_data_block_cb PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_data_block_cb COMMAND test_data_block_cb)
    add_executable(test_cpu_ext tests/test_cpu_ext.cpp)
    target_link_libraries(test_cpu_ext PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cpu_ext COMMAND test_cpu_ext)
    add_executable(test_pad_free tests/test_pad_free.cpp)
    target_link_libraries(test_pad_free PRIVATE gtarev gtarev_test_stubs)
    # WorldFree2 TU pulled via __cxx_global_array_dtor chain brings
    # real World/Vehicle/TouchInterface definitions colliding with
    # this test's strong recording stubs; first definition wins.
    target_link_options(test_pad_free PRIVATE -Wl,--allow-multiple-definition)
    add_test(NAME test_pad_free COMMAND test_pad_free)
    add_executable(test_game_state_free tests/test_game_state_free.cpp)
    target_link_libraries(test_game_state_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_game_state_free COMMAND test_game_state_free)
    add_executable(test_clump_load_free tests/test_clump_load_free.cpp)
    target_link_libraries(test_clump_load_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clump_load_free COMMAND test_clump_load_free)
    add_executable(test_rw_im_raster tests/test_rw_im_raster.cpp)
    target_link_libraries(test_rw_im_raster PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_im_raster COMMAND test_rw_im_raster)
    add_executable(test_rw_bin_camera tests/test_rw_bin_camera.cpp)
    target_link_libraries(test_rw_bin_camera PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_bin_camera COMMAND test_rw_bin_camera)
    add_executable(test_rq_es2_state_free tests/test_rq_es2_state_free.cpp)
    target_link_libraries(test_rq_es2_state_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_state_free COMMAND test_rq_es2_state_free)
    add_executable(test_rq_es2_misc_free tests/test_rq_es2_misc_free.cpp)
    target_link_libraries(test_rq_es2_misc_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_misc_free COMMAND test_rq_es2_misc_free)
    add_executable(test_uv_anim_param tests/test_uv_anim_param.cpp)
    target_link_libraries(test_uv_anim_param PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_uv_anim_param COMMAND test_uv_anim_param)
    add_executable(test_uv_anim_linear tests/test_uv_anim_linear.cpp)
    target_link_libraries(test_uv_anim_linear PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_uv_anim_linear COMMAND test_uv_anim_linear)
    add_executable(test_emu_texture_usage tests/test_emu_texture_usage.cpp)
    target_link_libraries(test_emu_texture_usage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_texture_usage COMMAND test_emu_texture_usage)
    add_executable(test_ba_util_gl tests/test_ba_util_gl.cpp)
    target_link_libraries(test_ba_util_gl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_util_gl COMMAND test_ba_util_gl)
    add_executable(test_occlusion_free tests/test_occlusion_free.cpp)
    target_link_libraries(test_occlusion_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_occlusion_free COMMAND test_occlusion_free)
    add_executable(test_obr_str tests/test_obr_str.cpp)
    target_link_libraries(test_obr_str PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_obr_str COMMAND test_obr_str)
    add_executable(test_world_pipe tests/test_world_pipe.cpp)
    target_link_libraries(test_world_pipe PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_world_pipe COMMAND test_world_pipe)
    add_executable(test_node_opengl_atomic_all_in_one tests/test_node_opengl_atomic_all_in_one.cpp)
    target_link_libraries(test_node_opengl_atomic_all_in_one PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_node_opengl_atomic_all_in_one COMMAND test_node_opengl_atomic_all_in_one)
    add_executable(test_rt_slerp tests/test_rt_slerp.cpp)
    target_link_libraries(test_rt_slerp PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_slerp COMMAND test_rt_slerp)
    add_executable(test_rt_png tests/test_rt_png.cpp)
    target_link_libraries(test_rt_png PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_png COMMAND test_rt_png)
    add_executable(test_rt_charse tests/test_rt_charse.cpp)
    target_link_libraries(test_rt_charse PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_charse COMMAND test_rt_charse)
    add_executable(test_rw_tex_db tests/test_rw_tex_db.cpp)
    target_link_libraries(test_rw_tex_db PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_tex_db COMMAND test_rw_tex_db)
    add_executable(test_rw_string_free tests/test_rw_string_free.cpp)
    target_link_libraries(test_rw_string_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_string_free COMMAND test_rw_string_free)
    add_executable(test_rw_res_mem tests/test_rw_res_mem.cpp)
    target_link_libraries(test_rw_res_mem PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_res_mem COMMAND test_rw_res_mem)
    add_executable(test_p2_heap tests/test_p2_heap.cpp)
    target_link_libraries(test_p2_heap PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_heap COMMAND test_p2_heap)
    add_executable(test_impl_shader_cache tests/test_impl_shader_cache.cpp)
    target_link_libraries(test_impl_shader_cache PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_impl_shader_cache COMMAND test_impl_shader_cache)
    add_executable(test_impl_debugging tests/test_impl_debugging.cpp)
    target_link_libraries(test_impl_debugging PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_impl_debugging COMMAND test_impl_debugging)
    add_executable(test_emu_custom_shader tests/test_emu_custom_shader.cpp)
    target_link_libraries(test_emu_custom_shader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_custom_shader COMMAND test_emu_custom_shader)
    add_executable(test_pipeline_plugin_free tests/test_pipeline_plugin_free.cpp)
    target_link_libraries(test_pipeline_plugin_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pipeline_plugin_free COMMAND test_pipeline_plugin_free)
    add_executable(test_init_overlay tests/test_init_overlay.cpp)
    target_link_libraries(test_init_overlay PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_init_overlay COMMAND test_init_overlay)
    add_executable(test_clothes_builder_free tests/test_clothes_builder_free.cpp)
    target_link_libraries(test_clothes_builder_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clothes_builder_free COMMAND test_clothes_builder_free)
    add_executable(test_break_object_free tests/test_break_object_free.cpp)
    target_link_libraries(test_break_object_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_break_object_free COMMAND test_break_object_free)
    add_executable(test_mobile_menu_map_free tests/test_mobile_menu_map_free.cpp)
    target_link_libraries(test_mobile_menu_map_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mobile_menu_map_free COMMAND test_mobile_menu_map_free)
    add_executable(test_rt_quat tests/test_rt_quat.cpp)
    target_link_libraries(test_rt_quat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_quat COMMAND test_rt_quat)
    add_executable(test_rw_tk_bin tests/test_rw_tk_bin.cpp)
    target_link_libraries(test_rw_tk_bin PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_tk_bin COMMAND test_rw_tk_bin)
    add_executable(test_rw_immediate tests/test_rw_immediate.cpp)
    target_link_libraries(test_rw_immediate PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_immediate COMMAND test_rw_immediate)
    add_executable(test_rq_es2_shader_free tests/test_rq_es2_shader_free.cpp)
    target_link_libraries(test_rq_es2_shader_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_shader_free COMMAND test_rq_es2_shader_free)
    add_executable(test_rp_skin_split tests/test_rp_skin_split.cpp)
    target_link_libraries(test_rp_skin_split PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_skin_split COMMAND test_rp_skin_split)
    add_executable(test_std_key_hanim tests/test_std_key_hanim.cpp)
    target_link_libraries(test_std_key_hanim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_std_key_hanim COMMAND test_std_key_hanim)
    add_executable(test_ba_win_es2 tests/test_ba_win_es2.cpp)
    target_link_libraries(test_ba_win_es2 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_win_es2 COMMAND test_ba_win_es2)
    add_executable(test_ba_sprite_gl tests/test_ba_sprite_gl.cpp)
    target_link_libraries(test_ba_sprite_gl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_sprite_gl COMMAND test_ba_sprite_gl)
    add_executable(test_node_name_plugin_free tests/test_node_name_plugin_free.cpp)
    target_link_libraries(test_node_name_plugin_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_node_name_plugin_free COMMAND test_node_name_plugin_free)
    add_executable(test_placeable_free tests/test_placeable_free.cpp)
    target_link_libraries(test_placeable_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_placeable_free COMMAND test_placeable_free)
    add_executable(test_store_template tests/test_store_template.cpp)
    target_link_libraries(test_store_template PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_store_template COMMAND test_store_template)
    add_executable(test_rp_pipe_world tests/test_rp_pipe_world.cpp)
    target_link_libraries(test_rp_pipe_world PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_pipe_world COMMAND test_rp_pipe_world)
    add_executable(test_rw_stream_free tests/test_rw_stream_free.cpp)
    target_link_libraries(test_rw_stream_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_stream_free COMMAND test_rw_stream_free)
    add_executable(test_rw_resource tests/test_rw_resource.cpp)
    target_link_libraries(test_rw_resource PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_resource COMMAND test_rw_resource)
    add_executable(test_rw_bin_frame tests/test_rw_bin_frame.cpp)
    target_link_libraries(test_rw_bin_frame PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_bin_frame COMMAND test_rw_bin_frame)
    add_executable(test_ba_im2d_gl tests/test_ba_im2d_gl.cpp)
    target_link_libraries(test_ba_im2d_gl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_im2d_gl COMMAND test_ba_im2d_gl)
    add_executable(test_file_loader_overlay tests/test_file_loader_overlay.cpp)
    target_link_libraries(test_file_loader_overlay PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_file_loader_overlay COMMAND test_file_loader_overlay)
    add_executable(test_cloud_saves_free tests/test_cloud_saves_free.cpp)
    target_link_libraries(test_cloud_saves_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cloud_saves_free COMMAND test_cloud_saves_free)
    add_executable(test_es2_ba_fsys tests/test_es2_ba_fsys.cpp)
    target_link_libraries(test_es2_ba_fsys PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_ba_fsys COMMAND test_es2_ba_fsys)
    add_executable(test_tex_create tests/test_tex_create.cpp)
    target_link_libraries(test_tex_create PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_tex_create COMMAND test_tex_create)
    add_executable(test_vehicle_free tests/test_vehicle_free.cpp)
    target_link_libraries(test_vehicle_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_free COMMAND test_vehicle_free)
    add_executable(test_player_free tests/test_player_free.cpp)
    target_link_libraries(test_player_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_free COMMAND test_player_free)
    add_executable(test_rw_mat_list tests/test_rw_mat_list.cpp)
    target_link_libraries(test_rw_mat_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_mat_list COMMAND test_rw_mat_list)
    add_executable(test_pal_quant tests/test_pal_quant.cpp)
    target_link_libraries(test_pal_quant PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pal_quant COMMAND test_pal_quant)
    add_executable(test_camera_free tests/test_camera_free.cpp)
    target_link_libraries(test_camera_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_camera_free COMMAND test_camera_free)
    add_executable(test_txd_load_free tests/test_txd_load_free.cpp)
    target_link_libraries(test_txd_load_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_txd_load_free COMMAND test_txd_load_free)
    add_executable(test_file_loader_free tests/test_file_loader_free.cpp)
    target_link_libraries(test_file_loader_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_file_loader_free COMMAND test_file_loader_free)
    add_executable(test_cheat_free tests/test_cheat_free.cpp)
    target_link_libraries(test_cheat_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cheat_free COMMAND test_cheat_free)
    add_executable(test_native_pipe tests/test_native_pipe.cpp)
    target_link_libraries(test_native_pipe PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_native_pipe COMMAND test_native_pipe)
    add_executable(test_rp_sector tests/test_rp_sector.cpp)
    target_link_libraries(test_rp_sector PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_sector COMMAND test_rp_sector)
    add_executable(test_rq_es2_buffer tests/test_rq_es2_buffer.cpp)
    target_link_libraries(test_rq_es2_buffer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_buffer COMMAND test_rq_es2_buffer)
    add_executable(test_rw_tk_reg tests/test_rw_tk_reg.cpp)
    target_link_libraries(test_rw_tk_reg PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_tk_reg COMMAND test_rw_tk_reg)
    add_executable(test_rw_im3d tests/test_rw_im3d.cpp)
    target_link_libraries(test_rw_im3d PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_im3d COMMAND test_rw_im3d)
    add_executable(test_skin_mbr tests/test_skin_mbr.cpp)
    target_link_libraries(test_skin_mbr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_skin_mbr COMMAND test_skin_mbr)
    add_executable(test_effect_2d_free tests/test_effect_2d_free.cpp)
    target_link_libraries(test_effect_2d_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_effect_2d_free COMMAND test_effect_2d_free)
    add_executable(test_font_free tests/test_font_free.cpp)
    target_link_libraries(test_font_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_font_free COMMAND test_font_free)
    add_executable(test_rq_es2_texture tests/test_rq_es2_texture.cpp)
    target_link_libraries(test_rq_es2_texture PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_es2_texture COMMAND test_rq_es2_texture)
    add_executable(test_effect_pipes_mbr tests/test_effect_pipes_mbr.cpp)
    target_link_libraries(test_effect_pipes_mbr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_effect_pipes_mbr COMMAND test_effect_pipes_mbr)
    add_executable(test_telemetry_free tests/test_telemetry_free.cpp)
    target_link_libraries(test_telemetry_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_telemetry_free COMMAND test_telemetry_free)
    add_executable(test_rw_mesh tests/test_rw_mesh.cpp)
    target_link_libraries(test_rw_mesh PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_mesh COMMAND test_rw_mesh)
    add_executable(test_rw_list tests/test_rw_list.cpp)
    target_link_libraries(test_rw_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_list COMMAND test_rw_list)
    add_executable(test_dxt_texture_swizzler tests/test_dxt_texture_swizzler.cpp)
    target_link_libraries(test_dxt_texture_swizzler PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_dxt_texture_swizzler COMMAND test_dxt_texture_swizzler)
    add_executable(test_save_game_overlay tests/test_save_game_overlay.cpp)
    target_link_libraries(test_save_game_overlay PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_save_game_overlay COMMAND test_save_game_overlay)
    add_executable(test_opengl_lights tests/test_opengl_lights.cpp)
    target_link_libraries(test_opengl_lights PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_opengl_lights COMMAND test_opengl_lights)
    add_executable(test_rw_memory tests/test_rw_memory.cpp)
    target_link_libraries(test_rw_memory PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_memory COMMAND test_rw_memory)
    add_executable(test_rw_binary tests/test_rw_binary.cpp)
    target_link_libraries(test_rw_binary PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_binary COMMAND test_rw_binary)
    add_executable(test_impl_env_map tests/test_impl_env_map.cpp)
    target_link_libraries(test_impl_env_map PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_impl_env_map COMMAND test_impl_env_map)
    add_executable(test_cd_stream_osw tests/test_cd_stream_osw.cpp)
    target_link_libraries(test_cd_stream_osw PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cd_stream_osw COMMAND test_cd_stream_osw)
    add_executable(test_impl_arrays tests/test_impl_arrays.cpp)
    target_link_libraries(test_impl_arrays PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_impl_arrays COMMAND test_impl_arrays)
    add_executable(test_rw_render_state tests/test_rw_render_state.cpp)
    target_link_libraries(test_rw_render_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_render_state COMMAND test_rw_render_state)
    add_executable(test_rp_material tests/test_rp_material.cpp)
    target_link_libraries(test_rp_material PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_material COMMAND test_rp_material)
    add_executable(test_rt_dict tests/test_rt_dict.cpp)
    target_link_libraries(test_rt_dict PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_dict COMMAND test_rt_dict)
    add_executable(test_rw_vector tests/test_rw_vector.cpp)
    target_link_libraries(test_rw_vector PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_vector COMMAND test_rw_vector)
    add_executable(test_opengl_pipe tests/test_opengl_pipe.cpp)
    target_link_libraries(test_opengl_pipe PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_opengl_pipe COMMAND test_opengl_pipe)
    add_executable(test_rw_bin_world tests/test_rw_bin_world.cpp)
    target_link_libraries(test_rw_bin_world PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_bin_world COMMAND test_rw_bin_world)
    add_executable(test_rw_bin_tex tests/test_rw_bin_tex.cpp)
    target_link_libraries(test_rw_bin_tex PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_bin_tex COMMAND test_rw_bin_tex)
    add_executable(test_emu_matrices tests/test_emu_matrices.cpp)
    target_link_libraries(test_emu_matrices PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_matrices COMMAND test_emu_matrices)
    add_executable(test_render_queue_free tests/test_render_queue_free.cpp)
    target_link_libraries(test_render_queue_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_render_queue_free COMMAND test_render_queue_free)
    add_executable(test_ba_into_gl tests/test_ba_into_gl.cpp)
    target_link_libraries(test_ba_into_gl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ba_into_gl COMMAND test_ba_into_gl)
    add_executable(test_im_ras_cnv tests/test_im_ras_cnv.cpp)
    target_link_libraries(test_im_ras_cnv PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_im_ras_cnv COMMAND test_im_ras_cnv)
    add_executable(test_mobile_menu_impl_free tests/test_mobile_menu_impl_free.cpp)
    target_link_libraries(test_mobile_menu_impl_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mobile_menu_impl_free COMMAND test_mobile_menu_impl_free)
    add_executable(test_rp_light tests/test_rp_light.cpp)
    target_link_libraries(test_rp_light PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_light COMMAND test_rp_light)
    add_executable(test_multi_tex tests/test_multi_tex.cpp)
    target_link_libraries(test_multi_tex PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_multi_tex COMMAND test_multi_tex)
    add_executable(test_rw_camera tests/test_rw_camera.cpp)
    target_link_libraries(test_rw_camera PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_camera COMMAND test_rw_camera)
    add_executable(test_emu_render_target tests/test_emu_render_target.cpp)
    target_link_libraries(test_emu_render_target PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_render_target COMMAND test_emu_render_target)
    add_executable(test_emu_lighting tests/test_emu_lighting.cpp)
    target_link_libraries(test_emu_lighting PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_lighting COMMAND test_emu_lighting)
    add_executable(test_rw_raster tests/test_rw_raster.cpp)
    target_link_libraries(test_rw_raster PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_raster COMMAND test_rw_raster)
    add_executable(test_lights tests/test_lights.cpp)
    target_link_libraries(test_lights PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_lights COMMAND test_lights)
    add_executable(test_p2_core tests/test_p2_core.cpp)
    target_link_libraries(test_p2_core PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_core COMMAND test_p2_core)
    add_executable(test_rw_device tests/test_rw_device.cpp)
    target_link_libraries(test_rw_device PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_device COMMAND test_rw_device)
    add_executable(test_rw_matrix tests/test_rw_matrix.cpp)
    target_link_libraries(test_rw_matrix PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_matrix COMMAND test_rw_matrix)
    add_executable(test_rp_uv_anim tests/test_rp_uv_anim.cpp)
    target_link_libraries(test_rp_uv_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_uv_anim COMMAND test_rp_uv_anim)
    add_executable(test_rp_hanim tests/test_rp_hanim.cpp)
    target_link_libraries(test_rp_hanim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_hanim COMMAND test_rp_hanim)
    add_executable(test_rw_mesh_op tests/test_rw_mesh_op.cpp)
    target_link_libraries(test_rw_mesh_op PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_mesh_op COMMAND test_rw_mesh_op)
    add_executable(test_p2_define tests/test_p2_define.cpp)
    target_link_libraries(test_p2_define PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_p2_define COMMAND test_p2_define)
    add_executable(test_rw_geometry tests/test_rw_geometry.cpp)
    target_link_libraries(test_rw_geometry PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_geometry COMMAND test_rw_geometry)
    add_executable(test_multi_tex_effect tests/test_multi_tex_effect.cpp)
    target_link_libraries(test_multi_tex_effect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_multi_tex_effect COMMAND test_multi_tex_effect)
    add_executable(test_main_free tests/test_main_free.cpp)
    target_link_libraries(test_main_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_main_free COMMAND test_main_free)
    add_executable(test_rt_anim tests/test_rt_anim.cpp)
    target_link_libraries(test_rt_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rt_anim COMMAND test_rt_anim)
    add_executable(test_rw_world tests/test_rw_world.cpp)
    target_link_libraries(test_rw_world PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_world COMMAND test_rw_world)
    add_executable(test_rp_skin tests/test_rp_skin.cpp)
    target_link_libraries(test_rp_skin PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_skin COMMAND test_rp_skin)
    add_executable(test_skeleton tests/test_skeleton.cpp)
    target_link_libraries(test_skeleton PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_skeleton COMMAND test_skeleton)
    add_executable(test_rw_frame tests/test_rw_frame.cpp)
    target_link_libraries(test_rw_frame PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_frame COMMAND test_rw_frame)
    add_executable(test_osw tests/test_osw.cpp)
    target_link_libraries(test_osw PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_osw COMMAND test_osw)
    add_executable(test_rw_image tests/test_rw_image.cpp)
    target_link_libraries(test_rw_image PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_image COMMAND test_rw_image)
    add_executable(test_handy tests/test_handy.cpp)
    target_link_libraries(test_handy PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_handy COMMAND test_handy)
    add_executable(test_mobile_menu_free tests/test_mobile_menu_free.cpp)
    target_link_libraries(test_mobile_menu_free PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mobile_menu_free COMMAND test_mobile_menu_free)
    add_executable(test_rw_texture tests/test_rw_texture.cpp)
    target_link_libraries(test_rw_texture PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_texture COMMAND test_rw_texture)
    add_executable(test_rp_mat_fx tests/test_rp_mat_fx.cpp)
    target_link_libraries(test_rp_mat_fx PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_mat_fx COMMAND test_rp_mat_fx)
    add_executable(test_rw_world_obj tests/test_rw_world_obj.cpp)
    target_link_libraries(test_rw_world_obj PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_world_obj COMMAND test_rw_world_obj)
    add_executable(test_rw_clump tests/test_rw_clump.cpp)
    target_link_libraries(test_rw_clump PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rw_clump COMMAND test_rw_clump)
    add_executable(test_emu_imm_rendering tests/test_emu_imm_rendering.cpp)
    target_link_libraries(test_emu_imm_rendering PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_imm_rendering COMMAND test_emu_imm_rendering)
    add_executable(test_rp_geometry_stream_builder tests/test_rp_geometry_stream_builder.cpp)
    target_link_libraries(test_rp_geometry_stream_builder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_geometry_stream_builder COMMAND test_rp_geometry_stream_builder)
    add_executable(test_rx_opengl_mesh_instance_data tests/test_rx_opengl_mesh_instance_data.cpp)
    target_link_libraries(test_rx_opengl_mesh_instance_data PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rx_opengl_mesh_instance_data COMMAND test_rx_opengl_mesh_instance_data)
    add_executable(test_rq_shader tests/test_rq_shader.cpp)
    target_link_libraries(test_rq_shader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_shader COMMAND test_rq_shader)
    add_executable(test_preallocated_buffers tests/test_preallocated_buffers.cpp)
    target_link_libraries(test_preallocated_buffers PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_preallocated_buffers COMMAND test_preallocated_buffers)
    add_executable(test_es2_vector_binding tests/test_es2_vector_binding.cpp)
    target_link_libraries(test_es2_vector_binding PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_vector_binding COMMAND test_es2_vector_binding)
    add_executable(test_es2_texture_container tests/test_es2_texture_container.cpp)
    target_link_libraries(test_es2_texture_container PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_texture_container COMMAND test_es2_texture_container)
    add_executable(test_es2_rq_shader_binding tests/test_es2_rq_shader_binding.cpp)
    target_link_libraries(test_es2_rq_shader_binding PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_rq_shader_binding COMMAND test_es2_rq_shader_binding)
    add_executable(test_rq_matrix_op tests/test_rq_matrix_op.cpp)
    target_link_libraries(test_rq_matrix_op PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_matrix_op COMMAND test_rq_matrix_op)
    add_executable(test_entry_index tests/test_entry_index.cpp)
    target_link_libraries(test_entry_index PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entry_index COMMAND test_entry_index)
    add_executable(test_telemetry tests/test_telemetry.cpp)
    target_link_libraries(test_telemetry PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_telemetry COMMAND test_telemetry)
    add_executable(test_fx_frustum_info tests/test_fx_frustum_info.cpp)
    target_link_libraries(test_fx_frustum_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_frustum_info COMMAND test_fx_frustum_info)
    add_executable(test_fx_emitter_prt tests/test_fx_emitter_prt.cpp)
    target_link_libraries(test_fx_emitter_prt PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_emitter_prt COMMAND test_fx_emitter_prt)
    add_executable(test_entity_seek_pos_calculator_fixed_pos tests/test_entity_seek_pos_calculator_fixed_pos.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_fixed_pos PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator_fixed_pos COMMAND test_entity_seek_pos_calculator_fixed_pos)
    add_executable(test_entity_seek_pos_calculator_entity_surface tests/test_entity_seek_pos_calculator_entity_surface.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_entity_surface PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator_entity_surface COMMAND test_entity_seek_pos_calculator_entity_surface)
    add_executable(test_entity_seek_pos_calculator_vehicle_id tests/test_entity_seek_pos_calculator_vehicle_id.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_vehicle_id PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator_vehicle_id COMMAND test_entity_seek_pos_calculator_vehicle_id)
    add_executable(test_entity_seek_pos_calculator_driving tests/test_entity_seek_pos_calculator_driving.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_driving PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator_driving COMMAND test_entity_seek_pos_calculator_driving)
    add_executable(test_entity_seek_pos_calculator_radius_angle_offset tests/test_entity_seek_pos_calculator_radius_angle_offset.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_radius_angle_offset PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator_radius_angle_offset COMMAND test_entity_seek_pos_calculator_radius_angle_offset)
    add_executable(test_entity_seek_pos_calculator_xy_offset tests/test_entity_seek_pos_calculator_xy_offset.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_xy_offset PRIVATE gtarev gtarev_test_stubs)
    # Wave AO: transitive TU pull; test-local strong stubs first win.
    target_link_options(test_entity_seek_pos_calculator_xy_offset PRIVATE -Wl,--allow-multiple-definition)
    add_test(NAME test_entity_seek_pos_calculator_xy_offset COMMAND test_entity_seek_pos_calculator_xy_offset)
    add_executable(test_entity_seek_pos_calculator_standard tests/test_entity_seek_pos_calculator_standard.cpp)
    target_link_libraries(test_entity_seek_pos_calculator_standard PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator_standard COMMAND test_entity_seek_pos_calculator_standard)
    add_executable(test_save_screen_dtor tests/test_save_screen_dtor.cpp)
    target_link_libraries(test_save_screen_dtor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_save_screen_dtor COMMAND test_save_screen_dtor)
    add_executable(test_zone tests/test_zone.cpp)
    target_link_libraries(test_zone PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_zone COMMAND test_zone)
    add_executable(test_vehicle_threat_scanner tests/test_vehicle_threat_scanner.cpp)
    target_link_libraries(test_vehicle_threat_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_threat_scanner COMMAND test_vehicle_threat_scanner)
    add_executable(test_vehicle_potential_collision_scanner tests/test_vehicle_potential_collision_scanner.cpp)
    target_link_libraries(test_vehicle_potential_collision_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_potential_collision_scanner COMMAND test_vehicle_potential_collision_scanner)
    add_executable(test_static_shadow tests/test_static_shadow.cpp)
    target_link_libraries(test_static_shadow PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_static_shadow COMMAND test_static_shadow)
    add_executable(test_serialized_col_triangle_plane tests/test_serialized_col_triangle_plane.cpp)
    target_link_libraries(test_serialized_col_triangle_plane PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_serialized_col_triangle_plane COMMAND test_serialized_col_triangle_plane)
    add_executable(test_serialized_col_triangle tests/test_serialized_col_triangle.cpp)
    target_link_libraries(test_serialized_col_triangle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_serialized_col_triangle COMMAND test_serialized_col_triangle)
    add_executable(test_rubbish tests/test_rubbish.cpp)
    target_link_libraries(test_rubbish PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rubbish COMMAND test_rubbish)
    add_executable(test_registered_corona tests/test_registered_corona.cpp)
    target_link_libraries(test_registered_corona PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_registered_corona COMMAND test_registered_corona)
    add_executable(test_ptr_list_single_link tests/test_ptr_list_single_link.cpp)
    target_link_libraries(test_ptr_list_single_link PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ptr_list_single_link COMMAND test_ptr_list_single_link)
    add_executable(test_post_effects_save_structure tests/test_post_effects_save_structure.cpp)
    target_link_libraries(test_post_effects_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_post_effects_save_structure COMMAND test_post_effects_save_structure)
    add_executable(test_ped_task_pair tests/test_ped_task_pair.cpp)
    target_link_libraries(test_ped_task_pair PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_task_pair COMMAND test_ped_task_pair)
    add_executable(test_ped_potential_collision_scanner tests/test_ped_potential_collision_scanner.cpp)
    target_link_libraries(test_ped_potential_collision_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_potential_collision_scanner COMMAND test_ped_potential_collision_scanner)
    add_executable(test_ped_group_default_task_allocators tests/test_ped_group_default_task_allocators.cpp)
    target_link_libraries(test_ped_group_default_task_allocators PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_default_task_allocators COMMAND test_ped_group_default_task_allocators)
    add_executable(test_ped_attractor_ped_placer tests/test_ped_attractor_ped_placer.cpp)
    target_link_libraries(test_ped_attractor_ped_placer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_attractor_ped_placer COMMAND test_ped_attractor_ped_placer)
    add_executable(test_object_potential_collision_scanner tests/test_object_potential_collision_scanner.cpp)
    target_link_libraries(test_object_potential_collision_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_object_potential_collision_scanner COMMAND test_object_potential_collision_scanner)
    add_executable(test_nearby_fire_scanner tests/test_nearby_fire_scanner.cpp)
    target_link_libraries(test_nearby_fire_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_nearby_fire_scanner COMMAND test_nearby_fire_scanner)
    add_executable(test_move_state_strings tests/test_move_state_strings.cpp)
    target_link_libraries(test_move_state_strings PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_move_state_strings COMMAND test_move_state_strings)
    add_executable(test_mouse_pointer_state_helper tests/test_mouse_pointer_state_helper.cpp)
    target_link_libraries(test_mouse_pointer_state_helper PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mouse_pointer_state_helper COMMAND test_mouse_pointer_state_helper)
    add_executable(test_mission_text_offsets tests/test_mission_text_offsets.cpp)
    target_link_libraries(test_mission_text_offsets PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mission_text_offsets COMMAND test_mission_text_offsets)
    add_executable(test_mental_state tests/test_mental_state.cpp)
    target_link_libraries(test_mental_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mental_state COMMAND test_mental_state)
    add_executable(test_keyboard_state tests/test_keyboard_state.cpp)
    target_link_libraries(test_keyboard_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_keyboard_state COMMAND test_keyboard_state)
    add_executable(test_ini_file tests/test_ini_file.cpp)
    target_link_libraries(test_ini_file PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ini_file COMMAND test_ini_file)
    add_executable(test_event_source tests/test_event_source.cpp)
    target_link_libraries(test_event_source PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_source COMMAND test_event_source)
    add_executable(test_event_sound_loud tests/test_event_sound_loud.cpp)
    target_link_libraries(test_event_sound_loud PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_sound_loud COMMAND test_event_sound_loud)
    add_executable(test_event_signal_at_ped tests/test_event_signal_at_ped.cpp)
    target_link_libraries(test_event_signal_at_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_signal_at_ped COMMAND test_event_signal_at_ped)
    add_executable(test_event_potential_walk_into_building tests/test_event_potential_walk_into_building.cpp)
    target_link_libraries(test_event_potential_walk_into_building PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_potential_walk_into_building COMMAND test_event_potential_walk_into_building)
    add_executable(test_entry_info_list tests/test_entry_info_list.cpp)
    target_link_libraries(test_entry_info_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entry_info_list COMMAND test_entry_info_list)
    add_executable(test_entity_seek_pos_calculator tests/test_entity_seek_pos_calculator.cpp)
    target_link_libraries(test_entity_seek_pos_calculator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_seek_pos_calculator COMMAND test_entity_seek_pos_calculator)
    add_executable(test_default_anim_callback tests/test_default_anim_callback.cpp)
    target_link_libraries(test_default_anim_callback PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_default_anim_callback COMMAND test_default_anim_callback)
    add_executable(test_decision_maker tests/test_decision_maker.cpp)
    target_link_libraries(test_decision_maker PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_decision_maker COMMAND test_decision_maker)
    add_executable(test_collision_event_scanner tests/test_collision_event_scanner.cpp)
    target_link_libraries(test_collision_event_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_collision_event_scanner COMMAND test_collision_event_scanner)
    add_executable(test_checkpoint tests/test_checkpoint.cpp)
    target_link_libraries(test_checkpoint PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_checkpoint COMMAND test_checkpoint)
    add_executable(test_bullet_trace tests/test_bullet_trace.cpp)
    target_link_libraries(test_bullet_trace PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bullet_trace COMMAND test_bullet_trace)
    add_executable(test_building_potential_collision_scanner tests/test_building_potential_collision_scanner.cpp)
    target_link_libraries(test_building_potential_collision_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_building_potential_collision_scanner COMMAND test_building_potential_collision_scanner)
    add_executable(test_world_scan tests/test_world_scan.cpp)
    target_link_libraries(test_world_scan PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_world_scan COMMAND test_world_scan)
    add_executable(test_wind_modifiers tests/test_wind_modifiers.cpp)
    target_link_libraries(test_wind_modifiers PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_wind_modifiers COMMAND test_wind_modifiers)
    add_executable(test_draw tests/test_draw.cpp)
    target_link_libraries(test_draw PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_draw COMMAND test_draw)
    add_executable(test_rgba tests/test_rgba.cpp)
    target_link_libraries(test_rgba PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rgba COMMAND test_rgba)
    add_executable(test_data tests/test_data.cpp)
    target_link_libraries(test_data PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_data COMMAND test_data)
    add_executable(test_follow_leader_off_sets tests/test_follow_leader_off_sets.cpp)
    target_link_libraries(test_follow_leader_off_sets PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_follow_leader_off_sets COMMAND test_follow_leader_off_sets)
    add_executable(test_sexy_ped_scanner tests/test_sexy_ped_scanner.cpp)
    target_link_libraries(test_sexy_ped_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_sexy_ped_scanner COMMAND test_sexy_ped_scanner)
    add_executable(test_object_scanner tests/test_object_scanner.cpp)
    target_link_libraries(test_object_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_object_scanner COMMAND test_object_scanner)
    add_executable(test_ped_scanner tests/test_ped_scanner.cpp)
    target_link_libraries(test_ped_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_scanner COMMAND test_ped_scanner)
    add_executable(test_vehicle_scanner tests/test_vehicle_scanner.cpp)
    target_link_libraries(test_vehicle_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_scanner COMMAND test_vehicle_scanner)
    add_executable(test_ped_group_default_task_allocator_sit_in_leader_car tests/test_ped_group_default_task_allocator_sit_in_leader_car.cpp)
    target_link_libraries(test_ped_group_default_task_allocator_sit_in_leader_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_default_task_allocator_sit_in_leader_car COMMAND test_ped_group_default_task_allocator_sit_in_leader_car)
    add_executable(test_ped_group_default_task_allocator_random tests/test_ped_group_default_task_allocator_random.cpp)
    target_link_libraries(test_ped_group_default_task_allocator_random PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_default_task_allocator_random COMMAND test_ped_group_default_task_allocator_random)
    add_executable(test_ped_group_default_task_allocator_chat tests/test_ped_group_default_task_allocator_chat.cpp)
    target_link_libraries(test_ped_group_default_task_allocator_chat PRIVATE gtarev gtarev_test_stubs)
    # Wave AK: allocator body vtable refs pull task TUs transitively;
    # test-local recording stubs (first in link order) must win.
    target_link_options(test_ped_group_default_task_allocator_chat PRIVATE -Wl,--allow-multiple-definition)
    add_test(NAME test_ped_group_default_task_allocator_chat COMMAND test_ped_group_default_task_allocator_chat)
    add_executable(test_ped_group_default_task_allocator_stand_still tests/test_ped_group_default_task_allocator_stand_still.cpp)
    target_link_libraries(test_ped_group_default_task_allocator_stand_still PRIVATE gtarev gtarev_test_stubs)
    # Wave AK: allocator body vtable refs pull task TUs transitively;
    # test-local recording stubs (first in link order) must win.
    target_link_options(test_ped_group_default_task_allocator_stand_still PRIVATE -Wl,--allow-multiple-definition)
    add_test(NAME test_ped_group_default_task_allocator_stand_still COMMAND test_ped_group_default_task_allocator_stand_still)
    add_executable(test_ped_group_default_task_allocator_follow_limited tests/test_ped_group_default_task_allocator_follow_limited.cpp)
    target_link_libraries(test_ped_group_default_task_allocator_follow_limited PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_default_task_allocator_follow_limited COMMAND test_ped_group_default_task_allocator_follow_limited)
    add_executable(test_ped_group_default_task_allocator_follow_any_means tests/test_ped_group_default_task_allocator_follow_any_means.cpp)
    target_link_libraries(test_ped_group_default_task_allocator_follow_any_means PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_default_task_allocator_follow_any_means COMMAND test_ped_group_default_task_allocator_follow_any_means)
    add_executable(test_ped_park_attractor tests/test_ped_park_attractor.cpp)
    target_link_libraries(test_ped_park_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_park_attractor COMMAND test_ped_park_attractor)
    add_executable(test_ped_scripted_attractor tests/test_ped_scripted_attractor.cpp)
    target_link_libraries(test_ped_scripted_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_scripted_attractor COMMAND test_ped_scripted_attractor)
    add_executable(test_ped_look_at_attractor tests/test_ped_look_at_attractor.cpp)
    target_link_libraries(test_ped_look_at_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_look_at_attractor COMMAND test_ped_look_at_attractor)
    add_executable(test_ped_trigger_script_attractor tests/test_ped_trigger_script_attractor.cpp)
    target_link_libraries(test_ped_trigger_script_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_trigger_script_attractor COMMAND test_ped_trigger_script_attractor)
    add_executable(test_ped_stop_attractor tests/test_ped_stop_attractor.cpp)
    target_link_libraries(test_ped_stop_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_stop_attractor COMMAND test_ped_stop_attractor)
    add_executable(test_ped_step_attractor tests/test_ped_step_attractor.cpp)
    target_link_libraries(test_ped_step_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_step_attractor COMMAND test_ped_step_attractor)
    add_executable(test_ped_seat_attractor tests/test_ped_seat_attractor.cpp)
    target_link_libraries(test_ped_seat_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_seat_attractor COMMAND test_ped_seat_attractor)
    add_executable(test_ped_atm_attractor tests/test_ped_atm_attractor.cpp)
    target_link_libraries(test_ped_atm_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_atm_attractor COMMAND test_ped_atm_attractor)
    add_executable(test_stunt_jump_manager_save_load tests/test_stunt_jump_manager_save_load.cpp)
    target_link_libraries(test_stunt_jump_manager_save_load PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_stunt_jump_manager_save_load COMMAND test_stunt_jump_manager_save_load)
    add_executable(test_save_garage tests/test_save_garage.cpp)
    target_link_libraries(test_save_garage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_save_garage COMMAND test_save_garage)
    add_executable(test_gang_wars_save_structure tests/test_gang_wars_save_structure.cpp)
    target_link_libraries(test_gang_wars_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_gang_wars_save_structure COMMAND test_gang_wars_save_structure)
    add_executable(test_player_info_save_structure tests/test_player_info_save_structure.cpp)
    target_link_libraries(test_player_info_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_info_save_structure COMMAND test_player_info_save_structure)
    add_executable(test_player_ped_data_save_structure tests/test_player_ped_data_save_structure.cpp)
    target_link_libraries(test_player_ped_data_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_ped_data_save_structure COMMAND test_player_ped_data_save_structure)
    add_executable(test_vehicle_save_structure tests/test_vehicle_save_structure.cpp)
    target_link_libraries(test_vehicle_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_save_structure COMMAND test_vehicle_save_structure)
    add_executable(test_ped_save_structure tests/test_ped_save_structure.cpp)
    target_link_libraries(test_ped_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_save_structure COMMAND test_ped_save_structure)
    add_executable(test_object_save_structure tests/test_object_save_structure.cpp)
    target_link_libraries(test_object_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_object_save_structure COMMAND test_object_save_structure)
    add_executable(test_simple_variables_save_structure tests/test_simple_variables_save_structure.cpp)
    target_link_libraries(test_simple_variables_save_structure PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_simple_variables_save_structure COMMAND test_simple_variables_save_structure)
    add_executable(test_object_data tests/test_object_data.cpp)
    target_link_libraries(test_object_data PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_object_data COMMAND test_object_data)
    add_executable(test_user_display tests/test_user_display.cpp)
    target_link_libraries(test_user_display PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_user_display COMMAND test_user_display)
    add_executable(test_ptr_list tests/test_ptr_list.cpp)
    target_link_libraries(test_ptr_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ptr_list COMMAND test_ptr_list)
    add_executable(test_ptr_list_double_link tests/test_ptr_list_double_link.cpp)
    target_link_libraries(test_ptr_list_double_link PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ptr_list_double_link COMMAND test_ptr_list_double_link)
    add_executable(test_ptr_node_double_link tests/test_ptr_node_double_link.cpp)
    target_link_libraries(test_ptr_node_double_link PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ptr_node_double_link COMMAND test_ptr_node_double_link)
    add_executable(test_ptr_node_single_link tests/test_ptr_node_single_link.cpp)
    target_link_libraries(test_ptr_node_single_link PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ptr_node_single_link COMMAND test_ptr_node_single_link)
    add_executable(test_player_cross_hair tests/test_player_cross_hair.cpp)
    target_link_libraries(test_player_cross_hair PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_cross_hair COMMAND test_player_cross_hair)
    add_executable(test_entry_info_node tests/test_entry_info_node.cpp)
    target_link_libraries(test_entry_info_node PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entry_info_node COMMAND test_entry_info_node)
    add_executable(test_crime tests/test_crime.cpp)
    target_link_libraries(test_crime PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_crime COMMAND test_crime)
    add_executable(test_ae_stream_transformer tests/test_ae_stream_transformer.cpp)
    target_link_libraries(test_ae_stream_transformer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_stream_transformer COMMAND test_ae_stream_transformer)
    add_executable(test_ae_audio_entity tests/test_ae_audio_entity.cpp)
    target_link_libraries(test_ae_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_audio_entity COMMAND test_ae_audio_entity)
    add_executable(test_node_route tests/test_node_route.cpp)
    target_link_libraries(test_node_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_node_route COMMAND test_node_route)
    add_executable(test_point_route tests/test_point_route.cpp)
    target_link_libraries(test_point_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_point_route COMMAND test_point_route)
    add_executable(test_stored_car tests/test_stored_car.cpp)
    target_link_libraries(test_stored_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_stored_car COMMAND test_stored_car)
    add_executable(test_conversation_node tests/test_conversation_node.cpp)
    target_link_libraries(test_conversation_node PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_conversation_node COMMAND test_conversation_node)
    add_executable(test_auto_pilot tests/test_auto_pilot.cpp)
    target_link_libraries(test_auto_pilot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_auto_pilot COMMAND test_auto_pilot)
    add_executable(test_occluder tests/test_occluder.cpp)
    target_link_libraries(test_occluder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_occluder COMMAND test_occluder)
    add_executable(test_load_task tests/test_load_task.cpp)
    target_link_libraries(test_load_task PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_load_task COMMAND test_load_task)
    add_executable(test_plant_loc_tri tests/test_plant_loc_tri.cpp)
    target_link_libraries(test_plant_loc_tri PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plant_loc_tri COMMAND test_plant_loc_tri)
    add_executable(test_lines tests/test_lines.cpp)
    target_link_libraries(test_lines PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_lines COMMAND test_lines)
    add_executable(test_ok_screen tests/test_ok_screen.cpp)
    target_link_libraries(test_ok_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ok_screen COMMAND test_ok_screen)
    add_executable(test_joy_sticks tests/test_joy_sticks.cpp)
    target_link_libraries(test_joy_sticks PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_joy_sticks COMMAND test_joy_sticks)
    add_executable(test_cloud_wait_screen tests/test_cloud_wait_screen.cpp)
    target_link_libraries(test_cloud_wait_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cloud_wait_screen COMMAND test_cloud_wait_screen)
    add_executable(test_plant_col_ent_entry tests/test_plant_col_ent_entry.cpp)
    target_link_libraries(test_plant_col_ent_entry PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plant_col_ent_entry COMMAND test_plant_col_ent_entry)
    add_executable(test_game_screen tests/test_game_screen.cpp)
    target_link_libraries(test_game_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_game_screen COMMAND test_game_screen)
    add_executable(test_display_screen tests/test_display_screen.cpp)
    target_link_libraries(test_display_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_display_screen COMMAND test_display_screen)
    add_executable(test_confirmation_screen tests/test_confirmation_screen.cpp)
    target_link_libraries(test_confirmation_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_confirmation_screen COMMAND test_confirmation_screen)
    add_executable(test_zone_def tests/test_zone_def.cpp)
    target_link_libraries(test_zone_def PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_zone_def COMMAND test_zone_def)
    add_executable(test_task_allocator_player_command_retreat tests/test_task_allocator_player_command_retreat.cpp)
    target_link_libraries(test_task_allocator_player_command_retreat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_player_command_retreat COMMAND test_task_allocator_player_command_retreat)
    add_executable(test_escalator tests/test_escalator.cpp)
    target_link_libraries(test_escalator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_escalator COMMAND test_escalator)
    add_executable(test_task_allocator_kill_threats_basic_random_group tests/test_task_allocator_kill_threats_basic_random_group.cpp)
    target_link_libraries(test_task_allocator_kill_threats_basic_random_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_kill_threats_basic_random_group COMMAND test_task_allocator_kill_threats_basic_random_group)
    add_executable(test_bouncing_panel tests/test_bouncing_panel.cpp)
    target_link_libraries(test_bouncing_panel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bouncing_panel COMMAND test_bouncing_panel)
    add_executable(test_vehicle_anim_group tests/test_vehicle_anim_group.cpp)
    target_link_libraries(test_vehicle_anim_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_anim_group COMMAND test_vehicle_anim_group)
    add_executable(test_task_complex_use_effect_running tests/test_task_complex_use_effect_running.cpp)
    target_link_libraries(test_task_complex_use_effect_running PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_effect_running COMMAND test_task_complex_use_effect_running)
    add_executable(test_task_allocator_retreat tests/test_task_allocator_retreat.cpp)
    target_link_libraries(test_task_allocator_retreat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_retreat COMMAND test_task_allocator_retreat)
    add_executable(test_event_vehicle_damage_collision tests/test_event_vehicle_damage_collision.cpp)
    target_link_libraries(test_event_vehicle_damage_collision PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_damage_collision COMMAND test_event_vehicle_damage_collision)
    add_executable(test_task_complex_use_effect_sprinting tests/test_task_complex_use_effect_sprinting.cpp)
    target_link_libraries(test_task_complex_use_effect_sprinting PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_effect_sprinting COMMAND test_task_complex_use_effect_sprinting)
    add_executable(test_task_complex_go_to_point_until_collision_and_stand_still tests/test_task_complex_go_to_point_until_collision_and_stand_still.cpp)
    target_link_libraries(test_task_complex_go_to_point_until_collision_and_stand_still PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_until_collision_and_stand_still COMMAND test_task_complex_go_to_point_until_collision_and_stand_still)
    add_executable(test_plane_trail tests/test_plane_trail.cpp)
    target_link_libraries(test_plane_trail PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plane_trail COMMAND test_plane_trail)
    add_executable(test_point_list tests/test_point_list.cpp)
    target_link_libraries(test_point_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_point_list COMMAND test_point_list)
    add_executable(test_ped_stuck_checker tests/test_ped_stuck_checker.cpp)
    target_link_libraries(test_ped_stuck_checker PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_stuck_checker COMMAND test_ped_stuck_checker)
    add_executable(test_colour_set tests/test_colour_set.cpp)
    target_link_libraries(test_colour_set PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_colour_set COMMAND test_colour_set)
    add_executable(test_ped_pizza_attractor tests/test_ped_pizza_attractor.cpp)
    target_link_libraries(test_ped_pizza_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_pizza_attractor COMMAND test_ped_pizza_attractor)
    add_executable(test_decision_simple tests/test_decision_simple.cpp)
    target_link_libraries(test_decision_simple PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_decision_simple COMMAND test_decision_simple)
    add_executable(test_event_vehicle_damage_weapon tests/test_event_vehicle_damage_weapon.cpp)
    target_link_libraries(test_event_vehicle_damage_weapon PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_damage_weapon COMMAND test_event_vehicle_damage_weapon)
    add_executable(test_event_player_collision_with_ped tests/test_event_player_collision_with_ped.cpp)
    target_link_libraries(test_event_player_collision_with_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_player_collision_with_ped COMMAND test_event_player_collision_with_ped)
    add_executable(test_event_ped_collision_with_player tests/test_event_ped_collision_with_player.cpp)
    target_link_libraries(test_event_ped_collision_with_player PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_ped_collision_with_player COMMAND test_event_ped_collision_with_player)
    add_executable(test_profile tests/test_profile.cpp)
    target_link_libraries(test_profile PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_profile COMMAND test_profile)
    add_executable(test_creeping_fire tests/test_creeping_fire.cpp)
    target_link_libraries(test_creeping_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_creeping_fire COMMAND test_creeping_fire)
    add_executable(test_cover_point tests/test_cover_point.cpp)
    target_link_libraries(test_cover_point PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cover_point COMMAND test_cover_point)
    add_executable(test_furniture_sub_group tests/test_furniture_sub_group.cpp)
    target_link_libraries(test_furniture_sub_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_furniture_sub_group COMMAND test_furniture_sub_group)
    add_executable(test_event_scripted_attractor tests/test_event_scripted_attractor.cpp)
    target_link_libraries(test_event_scripted_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_scripted_attractor COMMAND test_event_scripted_attractor)
    add_executable(test_ped_to_player_conversations tests/test_ped_to_player_conversations.cpp)
    target_link_libraries(test_ped_to_player_conversations PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_to_player_conversations COMMAND test_ped_to_player_conversations)
    add_executable(test_set_piece tests/test_set_piece.cpp)
    target_link_libraries(test_set_piece PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_set_piece COMMAND test_set_piece)
    add_executable(test_conversation_for_ped tests/test_conversation_for_ped.cpp)
    target_link_libraries(test_conversation_for_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_conversation_for_ped COMMAND test_conversation_for_ped)
    add_executable(test_remote tests/test_remote.cpp)
    target_link_libraries(test_remote PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_remote COMMAND test_remote)
    add_executable(test_heli_cam_settings tests/test_heli_cam_settings.cpp)
    target_link_libraries(test_heli_cam_settings PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_heli_cam_settings COMMAND test_heli_cam_settings)
    add_executable(test_task_complex_be_cop tests/test_task_complex_be_cop.cpp)
    target_link_libraries(test_task_complex_be_cop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_be_cop COMMAND test_task_complex_be_cop)
    add_executable(test_hid_joystick_ios_simple tests/test_hid_joystick_ios_simple.cpp)
    target_link_libraries(test_hid_joystick_ios_simple PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_ios_simple COMMAND test_hid_joystick_ios_simple)
    add_executable(test_hand_shaker tests/test_hand_shaker.cpp)
    target_link_libraries(test_hand_shaker PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hand_shaker COMMAND test_hand_shaker)
    add_executable(test_fx_info tests/test_fx_info.cpp)
    target_link_libraries(test_fx_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info COMMAND test_fx_info)
    add_executable(test_bugstar_pc tests/test_bugstar_pc.cpp)
    target_link_libraries(test_bugstar_pc PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bugstar_pc COMMAND test_bugstar_pc)
    add_executable(test_ae_explosion_audio_entity tests/test_ae_explosion_audio_entity.cpp)
    target_link_libraries(test_ae_explosion_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_explosion_audio_entity COMMAND test_ae_explosion_audio_entity)
    add_executable(test_hid_joystick_moga_pocket tests/test_hid_joystick_moga_pocket.cpp)
    target_link_libraries(test_hid_joystick_moga_pocket PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_moga_pocket COMMAND test_hid_joystick_moga_pocket)
    add_executable(test_bright_lights tests/test_bright_lights.cpp)
    target_link_libraries(test_bright_lights PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bright_lights COMMAND test_bright_lights)
    add_executable(test_bullet_info tests/test_bullet_info.cpp)
    target_link_libraries(test_bullet_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bullet_info COMMAND test_bullet_info)
    add_executable(test_texture_listing_container tests/test_texture_listing_container.cpp)
    target_link_libraries(test_texture_listing_container PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_texture_listing_container COMMAND test_texture_listing_container)
    add_executable(test_shiny_texts tests/test_shiny_texts.cpp)
    target_link_libraries(test_shiny_texts PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_shiny_texts COMMAND test_shiny_texts)
    add_executable(test_shared_gpu_resource tests/test_shared_gpu_resource.cpp)
    target_link_libraries(test_shared_gpu_resource PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_shared_gpu_resource COMMAND test_shared_gpu_resource)
    add_executable(test_motion_blur_streaks tests/test_motion_blur_streaks.cpp)
    target_link_libraries(test_motion_blur_streaks PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_motion_blur_streaks COMMAND test_motion_blur_streaks)
    add_executable(test_render_buffer tests/test_render_buffer.cpp)
    target_link_libraries(test_render_buffer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_render_buffer COMMAND test_render_buffer)
    add_executable(test_plane_banners tests/test_plane_banners.cpp)
    target_link_libraries(test_plane_banners PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plane_banners COMMAND test_plane_banners)
    add_executable(test_plane_banner tests/test_plane_banner.cpp)
    target_link_libraries(test_plane_banner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plane_banner COMMAND test_plane_banner)
    add_executable(test_oal_base tests/test_oal_base.cpp)
    target_link_libraries(test_oal_base PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_oal_base COMMAND test_oal_base)
    add_executable(test_water_cannons tests/test_water_cannons.cpp)
    target_link_libraries(test_water_cannons PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_water_cannons COMMAND test_water_cannons)
    add_executable(test_hid_joystick_ios_extended tests/test_hid_joystick_ios_extended.cpp)
    target_link_libraries(test_hid_joystick_ios_extended PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_ios_extended COMMAND test_hid_joystick_ios_extended)
    add_executable(test_task_categories tests/test_task_categories.cpp)
    target_link_libraries(test_task_categories PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_categories COMMAND test_task_categories)
    add_executable(test_task_complex_wander_medic tests/test_task_complex_wander_medic.cpp)
    target_link_libraries(test_task_complex_wander_medic PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_medic COMMAND test_task_complex_wander_medic)
    add_executable(test_scripted_brain_task_store tests/test_scripted_brain_task_store.cpp)
    target_link_libraries(test_scripted_brain_task_store PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_scripted_brain_task_store COMMAND test_scripted_brain_task_store)
    add_executable(test_plane_trails tests/test_plane_trails.cpp)
    target_link_libraries(test_plane_trails PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plane_trails COMMAND test_plane_trails)
    add_executable(test_ped_placement tests/test_ped_placement.cpp)
    target_link_libraries(test_ped_placement PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_placement COMMAND test_ped_placement)
    add_executable(test_2d_effect tests/test_2d_effect.cpp)
    target_link_libraries(test_2d_effect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_2d_effect COMMAND test_2d_effect)
    add_executable(test_escalators tests/test_escalators.cpp)
    target_link_libraries(test_escalators PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_escalators COMMAND test_escalators)
    add_executable(test_ride_anim_data tests/test_ride_anim_data.cpp)
    target_link_libraries(test_ride_anim_data PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ride_anim_data COMMAND test_ride_anim_data)
    add_executable(test_special_plate_handler tests/test_special_plate_handler.cpp)
    target_link_libraries(test_special_plate_handler PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_special_plate_handler COMMAND test_special_plate_handler)
    add_executable(test_event_player_command_to_group_gather tests/test_event_player_command_to_group_gather.cpp)
    target_link_libraries(test_event_player_command_to_group_gather PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_player_command_to_group_gather COMMAND test_event_player_command_to_group_gather)
    add_executable(test_event_acquaintance_ped_like tests/test_event_acquaintance_ped_like.cpp)
    target_link_libraries(test_event_acquaintance_ped_like PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_acquaintance_ped_like COMMAND test_event_acquaintance_ped_like)
    add_executable(test_event_acquaintance_ped_dislike tests/test_event_acquaintance_ped_dislike.cpp)
    target_link_libraries(test_event_acquaintance_ped_dislike PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_acquaintance_ped_dislike COMMAND test_event_acquaintance_ped_dislike)
    add_executable(test_ped_group_placer tests/test_ped_group_placer.cpp)
    target_link_libraries(test_ped_group_placer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_placer COMMAND test_ped_group_placer)
    add_executable(test_task_simple_chat tests/test_task_simple_chat.cpp)
    target_link_libraries(test_task_simple_chat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_chat COMMAND test_task_simple_chat)
    add_executable(test_task_simple_hit_by_gun_from_right tests/test_task_simple_hit_by_gun_from_right.cpp)
    target_link_libraries(test_task_simple_hit_by_gun_from_right PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_by_gun_from_right COMMAND test_task_simple_hit_by_gun_from_right)
    add_executable(test_task_simple_abseil tests/test_task_simple_abseil.cpp)
    target_link_libraries(test_task_simple_abseil PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_abseil COMMAND test_task_simple_abseil)
    add_executable(test_task_simple_hit_from_behind tests/test_task_simple_hit_from_behind.cpp)
    target_link_libraries(test_task_simple_hit_from_behind PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_from_behind COMMAND test_task_simple_hit_from_behind)
    add_executable(test_task_simple_detonate tests/test_task_simple_detonate.cpp)
    target_link_libraries(test_task_simple_detonate PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_detonate COMMAND test_task_simple_detonate)
    add_executable(test_task_simple_hit_wall tests/test_task_simple_hit_wall.cpp)
    target_link_libraries(test_task_simple_hit_wall PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_wall COMMAND test_task_simple_hit_wall)
    add_executable(test_task_simple_hit_by_gun_from_rear tests/test_task_simple_hit_by_gun_from_rear.cpp)
    target_link_libraries(test_task_simple_hit_by_gun_from_rear PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_by_gun_from_rear COMMAND test_task_simple_hit_by_gun_from_rear)
    add_executable(test_task_simple_hit_by_gun_from_left tests/test_task_simple_hit_by_gun_from_left.cpp)
    target_link_libraries(test_task_simple_hit_by_gun_from_left PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_by_gun_from_left COMMAND test_task_simple_hit_by_gun_from_left)
    add_executable(test_task_simple_hit_by_gun_from_front tests/test_task_simple_hit_by_gun_from_front.cpp)
    target_link_libraries(test_task_simple_hit_by_gun_from_front PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_by_gun_from_front COMMAND test_task_simple_hit_by_gun_from_front)
    add_executable(test_event_acquaintance_ped_respect tests/test_event_acquaintance_ped_respect.cpp)
    target_link_libraries(test_event_acquaintance_ped_respect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_acquaintance_ped_respect COMMAND test_event_acquaintance_ped_respect)
    add_executable(test_task_simple_hit_from_right tests/test_task_simple_hit_from_right.cpp)
    target_link_libraries(test_task_simple_hit_from_right PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_from_right COMMAND test_task_simple_hit_from_right)
    add_executable(test_task_simple_hail_taxi_and_pause tests/test_task_simple_hail_taxi_and_pause.cpp)
    target_link_libraries(test_task_simple_hail_taxi_and_pause PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hail_taxi_and_pause COMMAND test_task_simple_hail_taxi_and_pause)
    add_executable(test_task_simple_hit_from_back tests/test_task_simple_hit_from_back.cpp)
    target_link_libraries(test_task_simple_hit_from_back PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_from_back COMMAND test_task_simple_hit_from_back)
    add_executable(test_task_simple_hail_taxi tests/test_task_simple_hail_taxi.cpp)
    target_link_libraries(test_task_simple_hail_taxi PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hail_taxi COMMAND test_task_simple_hail_taxi)
    add_executable(test_task_complex_use_closest_free_scripted_attractor_sprint tests/test_task_complex_use_closest_free_scripted_attractor_sprint.cpp)
    target_link_libraries(test_task_complex_use_closest_free_scripted_attractor_sprint PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_closest_free_scripted_attractor_sprint COMMAND test_task_complex_use_closest_free_scripted_attractor_sprint)
    add_executable(test_pc_keyboard tests/test_pc_keyboard.cpp)
    target_link_libraries(test_pc_keyboard PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pc_keyboard COMMAND test_pc_keyboard)
    add_executable(test_references tests/test_references.cpp)
    target_link_libraries(test_references PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_references COMMAND test_references)
    add_executable(test_ae_ped_weapon_audio_entity tests/test_ae_ped_weapon_audio_entity.cpp)
    target_link_libraries(test_ae_ped_weapon_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_ped_weapon_audio_entity COMMAND test_ae_ped_weapon_audio_entity)
    add_executable(test_task_simple_hit_from_left tests/test_task_simple_hit_from_left.cpp)
    target_link_libraries(test_task_simple_hit_from_left PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_from_left COMMAND test_task_simple_hit_from_left)
    add_executable(test_task_simple_hit_from_front tests/test_task_simple_hit_from_front.cpp)
    target_link_libraries(test_task_simple_hit_from_front PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_from_front COMMAND test_task_simple_hit_from_front)
    add_executable(test_task_complex_use_closest_free_scripted_attractor_run tests/test_task_complex_use_closest_free_scripted_attractor_run.cpp)
    target_link_libraries(test_task_complex_use_closest_free_scripted_attractor_run PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_closest_free_scripted_attractor_run COMMAND test_task_complex_use_closest_free_scripted_attractor_run)
    add_executable(test_mouse_controller_state tests/test_mouse_controller_state.cpp)
    target_link_libraries(test_mouse_controller_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mouse_controller_state COMMAND test_mouse_controller_state)
    add_executable(test_list_item tests/test_list_item.cpp)
    target_link_libraries(test_list_item PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_list_item COMMAND test_list_item)
    add_executable(test_task_simple_use_atm tests/test_task_simple_use_atm.cpp)
    target_link_libraries(test_task_simple_use_atm PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_use_atm COMMAND test_task_simple_use_atm)
    add_executable(test_task_simple_scratch_head tests/test_task_simple_scratch_head.cpp)
    target_link_libraries(test_task_simple_scratch_head PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_scratch_head COMMAND test_task_simple_scratch_head)
    add_executable(test_task_simple_hands_up tests/test_task_simple_hands_up.cpp)
    target_link_libraries(test_task_simple_hands_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hands_up COMMAND test_task_simple_hands_up)
    add_executable(test_task_simple_finish_brain tests/test_task_simple_finish_brain.cpp)
    target_link_libraries(test_task_simple_finish_brain PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_finish_brain COMMAND test_task_simple_finish_brain)
    add_executable(test_task_simple_look_about tests/test_task_simple_look_about.cpp)
    target_link_libraries(test_task_simple_look_about PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_look_about COMMAND test_task_simple_look_about)
    add_executable(test_task_simple_cower tests/test_task_simple_cower.cpp)
    target_link_libraries(test_task_simple_cower PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_cower COMMAND test_task_simple_cower)
    add_executable(test_task_complex_climb tests/test_task_complex_climb.cpp)
    target_link_libraries(test_task_complex_climb PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_climb COMMAND test_task_complex_climb)
    add_executable(test_fx_interp_info tests/test_fx_interp_info.cpp)
    target_link_libraries(test_fx_interp_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_interp_info COMMAND test_fx_interp_info)
    add_executable(test_patrol_route tests/test_patrol_route.cpp)
    target_link_libraries(test_patrol_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_patrol_route COMMAND test_patrol_route)
    add_executable(test_debug tests/test_debug.cpp)
    target_link_libraries(test_debug PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_debug COMMAND test_debug)
    add_executable(test_event_acquaintance_ped_hate tests/test_event_acquaintance_ped_hate.cpp)
    target_link_libraries(test_event_acquaintance_ped_hate PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_acquaintance_ped_hate COMMAND test_event_acquaintance_ped_hate)
    add_executable(test_phone tests/test_phone.cpp)
    target_link_libraries(test_phone PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_phone COMMAND test_phone)
    add_executable(test_start_game_screen tests/test_start_game_screen.cpp)
    target_link_libraries(test_start_game_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_start_game_screen COMMAND test_start_game_screen)
    add_executable(test_yes_no_screen tests/test_yes_no_screen.cpp)
    target_link_libraries(test_yes_no_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_yes_no_screen COMMAND test_yes_no_screen)
    add_executable(test_hid_joystick_xbox360_standard tests/test_hid_joystick_xbox360_standard.cpp)
    target_link_libraries(test_hid_joystick_xbox360_standard PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_xbox360_standard COMMAND test_hid_joystick_xbox360_standard)
    add_executable(test_hid_joystick_xbox360 tests/test_hid_joystick_xbox360.cpp)
    target_link_libraries(test_hid_joystick_xbox360 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_xbox360 COMMAND test_hid_joystick_xbox360)
    add_executable(test_hid_joystick_ps3 tests/test_hid_joystick_ps3.cpp)
    target_link_libraries(test_hid_joystick_ps3 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_ps3 COMMAND test_hid_joystick_ps3)
    add_executable(test_delete_screen tests/test_delete_screen.cpp)
    target_link_libraries(test_delete_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_delete_screen COMMAND test_delete_screen)
    add_executable(test_controls_screen tests/test_controls_screen.cpp)
    target_link_libraries(test_controls_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_controls_screen COMMAND test_controls_screen)
    add_executable(test_widget_button_animated_arcade tests/test_widget_button_animated_arcade.cpp)
    target_link_libraries(test_widget_button_animated_arcade PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_animated_arcade COMMAND test_widget_button_animated_arcade)
    add_executable(test_hid_joystick_moga_pro tests/test_hid_joystick_moga_pro.cpp)
    target_link_libraries(test_hid_joystick_moga_pro PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_moga_pro COMMAND test_hid_joystick_moga_pro)
    add_executable(test_hid_joystick_android_tv tests/test_hid_joystick_android_tv.cpp)
    target_link_libraries(test_hid_joystick_android_tv PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_android_tv COMMAND test_hid_joystick_android_tv)
    add_executable(test_hid_joystick_amazon tests/test_hid_joystick_amazon.cpp)
    target_link_libraries(test_hid_joystick_amazon PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick_amazon COMMAND test_hid_joystick_amazon)
    add_executable(test_widget_button_drop tests/test_widget_button_drop.cpp)
    target_link_libraries(test_widget_button_drop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_drop COMMAND test_widget_button_drop)
    add_executable(test_hand_object tests/test_hand_object.cpp)
    target_link_libraries(test_hand_object PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hand_object COMMAND test_hand_object)
    add_executable(test_door tests/test_door.cpp)
    target_link_libraries(test_door PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_door COMMAND test_door)
    add_executable(test_entity_scanner tests/test_entity_scanner.cpp)
    target_link_libraries(test_entity_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity_scanner COMMAND test_entity_scanner)
    add_executable(test_task_simple_set_char_decision_maker tests/test_task_simple_set_char_decision_maker.cpp)
    target_link_libraries(test_task_simple_set_char_decision_maker PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_set_char_decision_maker COMMAND test_task_simple_set_char_decision_maker)
    add_executable(test_civilian_ped tests/test_civilian_ped.cpp)
    target_link_libraries(test_civilian_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_civilian_ped COMMAND test_civilian_ped)
    add_executable(test_the_car_generators tests/test_the_car_generators.cpp)
    target_link_libraries(test_the_car_generators PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_the_car_generators COMMAND test_the_car_generators)
    add_executable(test_task_simple_trigger_event tests/test_task_simple_trigger_event.cpp)
    target_link_libraries(test_task_simple_trigger_event PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_trigger_event COMMAND test_task_simple_trigger_event)
    add_executable(test_task_complex_leave_car_and_die tests/test_task_complex_leave_car_and_die.cpp)
    target_link_libraries(test_task_complex_leave_car_and_die PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_car_and_die COMMAND test_task_complex_leave_car_and_die)
    add_executable(test_task_allocator_player_command_attack tests/test_task_allocator_player_command_attack.cpp)
    target_link_libraries(test_task_allocator_player_command_attack PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_player_command_attack COMMAND test_task_allocator_player_command_attack)
    add_executable(test_hid_keyboard_pc tests/test_hid_keyboard_pc.cpp)
    target_link_libraries(test_hid_keyboard_pc PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_keyboard_pc COMMAND test_hid_keyboard_pc)
    add_executable(test_cranes tests/test_cranes.cpp)
    target_link_libraries(test_cranes PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cranes COMMAND test_cranes)
    add_executable(test_task_simple_anim tests/test_task_simple_anim.cpp)
    target_link_libraries(test_task_simple_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_anim COMMAND test_task_simple_anim)
    add_executable(test_ped_stats tests/test_ped_stats.cpp)
    target_link_libraries(test_ped_stats PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_stats COMMAND test_ped_stats)
    add_executable(test_dummy_ped tests/test_dummy_ped.cpp)
    target_link_libraries(test_dummy_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_dummy_ped COMMAND test_dummy_ped)
    add_executable(test_date tests/test_date.cpp)
    target_link_libraries(test_date PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_date COMMAND test_date)
    add_executable(test_task_simple_uninterruptable tests/test_task_simple_uninterruptable.cpp)
    target_link_libraries(test_task_simple_uninterruptable PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_uninterruptable COMMAND test_task_simple_uninterruptable)
    add_executable(test_task_simple_set_char_ignore_weapon_range_flag tests/test_task_simple_set_char_ignore_weapon_range_flag.cpp)
    target_link_libraries(test_task_simple_set_char_ignore_weapon_range_flag PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_set_char_ignore_weapon_range_flag COMMAND test_task_simple_set_char_ignore_weapon_range_flag)
    add_executable(test_task_simple_on_escalator tests/test_task_simple_on_escalator.cpp)
    target_link_libraries(test_task_simple_on_escalator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_on_escalator COMMAND test_task_simple_on_escalator)
    add_executable(test_task_simple_none tests/test_task_simple_none.cpp)
    target_link_libraries(test_task_simple_none PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_none COMMAND test_task_simple_none)
    add_executable(test_task_sequences tests/test_task_sequences.cpp)
    target_link_libraries(test_task_sequences PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_sequences COMMAND test_task_sequences)
    add_executable(test_task_complex_wander_criminal tests/test_task_complex_wander_criminal.cpp)
    target_link_libraries(test_task_complex_wander_criminal PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_criminal COMMAND test_task_complex_wander_criminal)
    add_executable(test_task_complex_car_drive_mission_kill_ped tests/test_task_complex_car_drive_mission_kill_ped.cpp)
    target_link_libraries(test_task_complex_car_drive_mission_kill_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_drive_mission_kill_ped COMMAND test_task_complex_car_drive_mission_kill_ped)
    add_executable(test_task_complex_car_drive_mission_flee_scene tests/test_task_complex_car_drive_mission_flee_scene.cpp)
    target_link_libraries(test_task_complex_car_drive_mission_flee_scene PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_drive_mission_flee_scene COMMAND test_task_complex_car_drive_mission_flee_scene)
    add_executable(test_shot_info tests/test_shot_info.cpp)
    target_link_libraries(test_shot_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_shot_info COMMAND test_shot_info)
    add_executable(test_water_cannon tests/test_water_cannon.cpp)
    target_link_libraries(test_water_cannon PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_water_cannon COMMAND test_water_cannon)
    add_executable(test_texture_database_entry tests/test_texture_database_entry.cpp)
    target_link_libraries(test_texture_database_entry PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_texture_database_entry COMMAND test_texture_database_entry)
    add_executable(test_scripted_effect_pair tests/test_scripted_effect_pair.cpp)
    target_link_libraries(test_scripted_effect_pair PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_scripted_effect_pair COMMAND test_scripted_effect_pair)
    add_executable(test_rq_vertex_state tests/test_rq_vertex_state.cpp)
    target_link_libraries(test_rq_vertex_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_vertex_state COMMAND test_rq_vertex_state)
    add_executable(test_occlusion tests/test_occlusion.cpp)
    target_link_libraries(test_occlusion PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_occlusion COMMAND test_occlusion)
    add_executable(test_moving_things tests/test_moving_things.cpp)
    target_link_libraries(test_moving_things PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_moving_things COMMAND test_moving_things)
    add_executable(test_bullet_traces tests/test_bullet_traces.cpp)
    target_link_libraries(test_bullet_traces PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bullet_traces COMMAND test_bullet_traces)
    add_executable(test_emergency_ped tests/test_emergency_ped.cpp)
    target_link_libraries(test_emergency_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emergency_ped COMMAND test_emergency_ped)
    add_executable(test_pc_save tests/test_pc_save.cpp)
    target_link_libraries(test_pc_save PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pc_save COMMAND test_pc_save)
    add_executable(test_key_array tests/test_key_array.cpp)
    target_link_libraries(test_key_array PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_key_array COMMAND test_key_array)
    add_executable(test_current_vehicle tests/test_current_vehicle.cpp)
    target_link_libraries(test_current_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_current_vehicle COMMAND test_current_vehicle)
    add_executable(test_audio_zones tests/test_audio_zones.cpp)
    target_link_libraries(test_audio_zones PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_audio_zones COMMAND test_audio_zones)
    add_executable(test_ae_weather_audio_entity tests/test_ae_weather_audio_entity.cpp)
    target_link_libraries(test_ae_weather_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_weather_audio_entity COMMAND test_ae_weather_audio_entity)
    add_executable(test_ae_global_weapon_audio_entity tests/test_ae_global_weapon_audio_entity.cpp)
    target_link_libraries(test_ae_global_weapon_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_global_weapon_audio_entity COMMAND test_ae_global_weapon_audio_entity)
    add_executable(test_grid_ref tests/test_grid_ref.cpp)
    target_link_libraries(test_grid_ref PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_grid_ref COMMAND test_grid_ref)
    add_executable(test_es2_resource_container tests/test_es2_resource_container.cpp)
    target_link_libraries(test_es2_resource_container PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_resource_container COMMAND test_es2_resource_container)
    add_executable(test_acquaintance tests/test_acquaintance.cpp)
    target_link_libraries(test_acquaintance PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_acquaintance COMMAND test_acquaintance)
    add_executable(test_projectile tests/test_projectile.cpp)
    target_link_libraries(test_projectile PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_projectile COMMAND test_projectile)
    add_executable(test_widget_region_color_picker tests/test_widget_region_color_picker.cpp)
    target_link_libraries(test_widget_region_color_picker PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_color_picker COMMAND test_widget_region_color_picker)
    add_executable(test_widget_map tests/test_widget_map.cpp)
    target_link_libraries(test_widget_map PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_map COMMAND test_widget_map)
    add_executable(test_widget_button_zoom tests/test_widget_button_zoom.cpp)
    target_link_libraries(test_widget_button_zoom PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_zoom COMMAND test_widget_button_zoom)
    add_executable(test_widget_button_vc_shoot tests/test_widget_button_vc_shoot.cpp)
    target_link_libraries(test_widget_button_vc_shoot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_vc_shoot COMMAND test_widget_button_vc_shoot)
    add_executable(test_widget_button_targeting tests/test_widget_button_targeting.cpp)
    target_link_libraries(test_widget_button_targeting PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_targeting COMMAND test_widget_button_targeting)
    add_executable(test_widget_button_swim tests/test_widget_button_swim.cpp)
    target_link_libraries(test_widget_button_swim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_swim COMMAND test_widget_button_swim)
    add_executable(test_widget_button_swap_weapons tests/test_widget_button_swap_weapons.cpp)
    target_link_libraries(test_widget_button_swap_weapons PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_swap_weapons COMMAND test_widget_button_swap_weapons)
    add_executable(test_widget_button_school tests/test_widget_button_school.cpp)
    target_link_libraries(test_widget_button_school PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_school COMMAND test_widget_button_school)
    add_executable(test_widget_button_rocket tests/test_widget_button_rocket.cpp)
    target_link_libraries(test_widget_button_rocket PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_rocket COMMAND test_widget_button_rocket)
    add_executable(test_widget_button_mission_start tests/test_widget_button_mission_start.cpp)
    target_link_libraries(test_widget_button_mission_start PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_mission_start COMMAND test_widget_button_mission_start)
    add_executable(test_widget_button_mission_cancel tests/test_widget_button_mission_cancel.cpp)
    target_link_libraries(test_widget_button_mission_cancel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_mission_cancel COMMAND test_widget_button_mission_cancel)
    add_executable(test_widget_button_help_text tests/test_widget_button_help_text.cpp)
    target_link_libraries(test_widget_button_help_text PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_help_text COMMAND test_widget_button_help_text)
    add_executable(test_widget_button_auto_hydraulics tests/test_widget_button_auto_hydraulics.cpp)
    target_link_libraries(test_widget_button_auto_hydraulics PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_auto_hydraulics COMMAND test_widget_button_auto_hydraulics)
    add_executable(test_fx_prt_mult tests/test_fx_prt_mult.cpp)
    target_link_libraries(test_fx_prt_mult PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_prt_mult COMMAND test_fx_prt_mult)
    add_executable(test_fx_prim tests/test_fx_prim.cpp)
    target_link_libraries(test_fx_prim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_prim COMMAND test_fx_prim)
    add_executable(test_event_seen_cop tests/test_event_seen_cop.cpp)
    target_link_libraries(test_event_seen_cop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_seen_cop COMMAND test_event_seen_cop)
    add_executable(test_event_player_command_to_group_attack tests/test_event_player_command_to_group_attack.cpp)
    target_link_libraries(test_event_player_command_to_group_attack PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_player_command_to_group_attack COMMAND test_event_player_command_to_group_attack)
    add_executable(test_set_pieces tests/test_set_pieces.cpp)
    target_link_libraries(test_set_pieces PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_set_pieces COMMAND test_set_pieces)
    add_executable(test_ped_path tests/test_ped_path.cpp)
    target_link_libraries(test_ped_path PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_path COMMAND test_ped_path)
    add_executable(test_bridge tests/test_bridge.cpp)
    target_link_libraries(test_bridge PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bridge COMMAND test_bridge)
    add_executable(test_widget_button_basketball_shoot tests/test_widget_button_basketball_shoot.cpp)
    target_link_libraries(test_widget_button_basketball_shoot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_basketball_shoot COMMAND test_widget_button_basketball_shoot)
    add_executable(test_save_select_screen tests/test_save_select_screen.cpp)
    target_link_libraries(test_save_select_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_save_select_screen COMMAND test_save_select_screen)
    add_executable(test_char_select_screen tests/test_char_select_screen.cpp)
    target_link_libraries(test_char_select_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_char_select_screen COMMAND test_char_select_screen)
    add_executable(test_ae_streaming_decoder tests/test_ae_streaming_decoder.cpp)
    target_link_libraries(test_ae_streaming_decoder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_streaming_decoder COMMAND test_ae_streaming_decoder)
    add_executable(test_texture_listing tests/test_texture_listing.cpp)
    target_link_libraries(test_texture_listing PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_texture_listing COMMAND test_texture_listing)
    add_executable(test_es2_texture tests/test_es2_texture.cpp)
    target_link_libraries(test_es2_texture PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_texture COMMAND test_es2_texture)
    add_executable(test_marker_3d tests/test_marker_3d.cpp)
    target_link_libraries(test_marker_3d PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_marker_3d COMMAND test_marker_3d)
    add_executable(test_special_fx tests/test_special_fx.cpp)
    target_link_libraries(test_special_fx PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_special_fx COMMAND test_special_fx)
    add_executable(test_player_skin tests/test_player_skin.cpp)
    target_link_libraries(test_player_skin PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_skin COMMAND test_player_skin)
    add_executable(test_birds tests/test_birds.cpp)
    target_link_libraries(test_birds PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_birds COMMAND test_birds)
    add_executable(test_scripted_effect_pairs tests/test_scripted_effect_pairs.cpp)
    target_link_libraries(test_scripted_effect_pairs PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_scripted_effect_pairs COMMAND test_scripted_effect_pairs)
    add_executable(test_transmission tests/test_transmission.cpp)
    target_link_libraries(test_transmission PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_transmission COMMAND test_transmission)
    add_executable(test_train_door tests/test_train_door.cpp)
    target_link_libraries(test_train_door PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_train_door COMMAND test_train_door)
    add_executable(test_furniture_group tests/test_furniture_group.cpp)
    target_link_libraries(test_furniture_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_furniture_group COMMAND test_furniture_group)
    add_executable(test_ae_door_audio_entity tests/test_ae_door_audio_entity.cpp)
    target_link_libraries(test_ae_door_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_door_audio_entity COMMAND test_ae_door_audio_entity)
    add_executable(test_ae_audio_environment tests/test_ae_audio_environment.cpp)
    target_link_libraries(test_ae_audio_environment PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_audio_environment COMMAND test_ae_audio_environment)
    add_executable(test_event_high_anger_at_player tests/test_event_high_anger_at_player.cpp)
    target_link_libraries(test_event_high_anger_at_player PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_high_anger_at_player COMMAND test_event_high_anger_at_player)
    add_executable(test_event_low_anger_at_player tests/test_event_low_anger_at_player.cpp)
    target_link_libraries(test_event_low_anger_at_player PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_low_anger_at_player COMMAND test_event_low_anger_at_player)
    add_executable(test_event_health_really_low tests/test_event_health_really_low.cpp)
    target_link_libraries(test_event_health_really_low PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_health_really_low COMMAND test_event_health_really_low)
    add_executable(test_event_health_low tests/test_event_health_low.cpp)
    target_link_libraries(test_event_health_low PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_health_low COMMAND test_event_health_low)
    add_executable(test_event_acquaintance_ped_hate_badly_lit tests/test_event_acquaintance_ped_hate_badly_lit.cpp)
    target_link_libraries(test_event_acquaintance_ped_hate_badly_lit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_acquaintance_ped_hate_badly_lit COMMAND test_event_acquaintance_ped_hate_badly_lit)
    add_executable(test_fx_sphere tests/test_fx_sphere.cpp)
    target_link_libraries(test_fx_sphere PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_sphere COMMAND test_fx_sphere)
    add_executable(test_fx_prim_bp tests/test_fx_prim_bp.cpp)
    target_link_libraries(test_fx_prim_bp PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_prim_bp COMMAND test_fx_prim_bp)
    add_executable(test_fx_info_smoke tests/test_fx_info_smoke.cpp)
    target_link_libraries(test_fx_info_smoke PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_smoke COMMAND test_fx_info_smoke)
    add_executable(test_fx_info_colour_bright tests/test_fx_info_colour_bright.cpp)
    target_link_libraries(test_fx_info_colour_bright PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_colour_bright COMMAND test_fx_info_colour_bright)
    add_executable(test_fx_info_anim_texture tests/test_fx_info_anim_texture.cpp)
    target_link_libraries(test_fx_info_anim_texture PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_anim_texture COMMAND test_fx_info_anim_texture)
    add_executable(test_fx_info_wind tests/test_fx_info_wind.cpp)
    target_link_libraries(test_fx_info_wind PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_wind COMMAND test_fx_info_wind)
    add_executable(test_fx_info_underwater tests/test_fx_info_underwater.cpp)
    target_link_libraries(test_fx_info_underwater PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_underwater COMMAND test_fx_info_underwater)
    add_executable(test_fx_info_trail tests/test_fx_info_trail.cpp)
    target_link_libraries(test_fx_info_trail PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_trail COMMAND test_fx_info_trail)
    add_executable(test_fx_info_sprite_rect tests/test_fx_info_sprite_rect.cpp)
    target_link_libraries(test_fx_info_sprite_rect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_sprite_rect COMMAND test_fx_info_sprite_rect)
    add_executable(test_fx_info_size tests/test_fx_info_size.cpp)
    target_link_libraries(test_fx_info_size PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_size COMMAND test_fx_info_size)
    add_executable(test_fx_info_self_lit tests/test_fx_info_self_lit.cpp)
    target_link_libraries(test_fx_info_self_lit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_self_lit COMMAND test_fx_info_self_lit)
    add_executable(test_fx_info_rot_speed tests/test_fx_info_rot_speed.cpp)
    target_link_libraries(test_fx_info_rot_speed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_rot_speed COMMAND test_fx_info_rot_speed)
    add_executable(test_fx_info_noise tests/test_fx_info_noise.cpp)
    target_link_libraries(test_fx_info_noise PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_noise COMMAND test_fx_info_noise)
    add_executable(test_fx_info_jitter tests/test_fx_info_jitter.cpp)
    target_link_libraries(test_fx_info_jitter PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_jitter COMMAND test_fx_info_jitter)
    add_executable(test_fx_info_heat_haze tests/test_fx_info_heat_haze.cpp)
    target_link_libraries(test_fx_info_heat_haze PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_heat_haze COMMAND test_fx_info_heat_haze)
    add_executable(test_fx_info_ground_collide tests/test_fx_info_ground_collide.cpp)
    target_link_libraries(test_fx_info_ground_collide PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_ground_collide COMMAND test_fx_info_ground_collide)
    add_executable(test_fx_info_friction tests/test_fx_info_friction.cpp)
    target_link_libraries(test_fx_info_friction PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_friction COMMAND test_fx_info_friction)
    add_executable(test_fx_info_force tests/test_fx_info_force.cpp)
    target_link_libraries(test_fx_info_force PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_force COMMAND test_fx_info_force)
    add_executable(test_fx_info_float tests/test_fx_info_float.cpp)
    target_link_libraries(test_fx_info_float PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_float COMMAND test_fx_info_float)
    add_executable(test_fx_info_flat tests/test_fx_info_flat.cpp)
    target_link_libraries(test_fx_info_flat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_flat COMMAND test_fx_info_flat)
    add_executable(test_fx_info_dir tests/test_fx_info_dir.cpp)
    target_link_libraries(test_fx_info_dir PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_dir COMMAND test_fx_info_dir)
    add_executable(test_fx_info_colour_range tests/test_fx_info_colour_range.cpp)
    target_link_libraries(test_fx_info_colour_range PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_colour_range COMMAND test_fx_info_colour_range)
    add_executable(test_fx_info_colour tests/test_fx_info_colour.cpp)
    target_link_libraries(test_fx_info_colour PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_colour COMMAND test_fx_info_colour)
    add_executable(test_fx_info_attract_pt tests/test_fx_info_attract_pt.cpp)
    target_link_libraries(test_fx_info_attract_pt PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_attract_pt COMMAND test_fx_info_attract_pt)
    add_executable(test_fx_info_attract_line tests/test_fx_info_attract_line.cpp)
    target_link_libraries(test_fx_info_attract_line PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_attract_line COMMAND test_fx_info_attract_line)
    add_executable(test_fx_info_em_weather tests/test_fx_info_em_weather.cpp)
    target_link_libraries(test_fx_info_em_weather PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_weather COMMAND test_fx_info_em_weather)
    add_executable(test_fx_info_em_rotation tests/test_fx_info_em_rotation.cpp)
    target_link_libraries(test_fx_info_em_rotation PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_rotation COMMAND test_fx_info_em_rotation)
    add_executable(test_fx_info_em_pos tests/test_fx_info_em_pos.cpp)
    target_link_libraries(test_fx_info_em_pos PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_pos COMMAND test_fx_info_em_pos)
    add_executable(test_task_simple_pause tests/test_task_simple_pause.cpp)
    target_link_libraries(test_task_simple_pause PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_pause COMMAND test_task_simple_pause)
    add_executable(test_task_simple_car_drive_timed tests/test_task_simple_car_drive_timed.cpp)
    target_link_libraries(test_task_simple_car_drive_timed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_drive_timed COMMAND test_task_simple_car_drive_timed)
    add_executable(test_script_resource_manager tests/test_script_resource_manager.cpp)
    target_link_libraries(test_script_resource_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_script_resource_manager COMMAND test_script_resource_manager)
    add_executable(test_texture_database tests/test_texture_database.cpp)
    target_link_libraries(test_texture_database PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_texture_database COMMAND test_texture_database)
    add_executable(test_rq_render_target tests/test_rq_render_target.cpp)
    target_link_libraries(test_rq_render_target PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_render_target COMMAND test_rq_render_target)
    add_executable(test_widget_vital_stats tests/test_widget_vital_stats.cpp)
    target_link_libraries(test_widget_vital_stats PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_vital_stats COMMAND test_widget_vital_stats)
    add_executable(test_widget_region_response tests/test_widget_region_response.cpp)
    target_link_libraries(test_widget_region_response PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_response COMMAND test_widget_region_response)
    add_executable(test_widget_region_pool_english tests/test_widget_region_pool_english.cpp)
    target_link_libraries(test_widget_region_pool_english PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_pool_english COMMAND test_widget_region_pool_english)
    add_executable(test_widget_mission_timers tests/test_widget_mission_timers.cpp)
    target_link_libraries(test_widget_mission_timers PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_mission_timers COMMAND test_widget_mission_timers)
    add_executable(test_widget_list_text tests/test_widget_list_text.cpp)
    target_link_libraries(test_widget_list_text PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_list_text COMMAND test_widget_list_text)
    add_executable(test_widget_button_skip_cutscene tests/test_widget_button_skip_cutscene.cpp)
    target_link_libraries(test_widget_button_skip_cutscene PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_skip_cutscene COMMAND test_widget_button_skip_cutscene)
    add_executable(test_widget_button_horn tests/test_widget_button_horn.cpp)
    target_link_libraries(test_widget_button_horn PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_horn COMMAND test_widget_button_horn)
    add_executable(test_widget_button_attack tests/test_widget_button_attack.cpp)
    target_link_libraries(test_widget_button_attack PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_attack COMMAND test_widget_button_attack)
    add_executable(test_stats_screen tests/test_stats_screen.cpp)
    target_link_libraries(test_stats_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_stats_screen COMMAND test_stats_screen)
    add_executable(test_save_screen tests/test_save_screen.cpp)
    target_link_libraries(test_save_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_save_screen COMMAND test_save_screen)
    add_executable(test_download_screen tests/test_download_screen.cpp)
    target_link_libraries(test_download_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_download_screen COMMAND test_download_screen)
    add_executable(test_brief_screen tests/test_brief_screen.cpp)
    target_link_libraries(test_brief_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_brief_screen COMMAND test_brief_screen)
    add_executable(test_fx_info_em_speed tests/test_fx_info_em_speed.cpp)
    target_link_libraries(test_fx_info_em_speed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_speed COMMAND test_fx_info_em_speed)
    add_executable(test_fx_info_em_size tests/test_fx_info_em_size.cpp)
    target_link_libraries(test_fx_info_em_size PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_size COMMAND test_fx_info_em_size)
    add_executable(test_fx_info_em_rate tests/test_fx_info_em_rate.cpp)
    target_link_libraries(test_fx_info_em_rate PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_rate COMMAND test_fx_info_em_rate)
    add_executable(test_fx_info_em_life tests/test_fx_info_em_life.cpp)
    target_link_libraries(test_fx_info_em_life PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_life COMMAND test_fx_info_em_life)
    add_executable(test_fx_info_em_dir tests/test_fx_info_em_dir.cpp)
    target_link_libraries(test_fx_info_em_dir PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_dir COMMAND test_fx_info_em_dir)
    add_executable(test_fx_info_em_angle tests/test_fx_info_em_angle.cpp)
    target_link_libraries(test_fx_info_em_angle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_em_angle COMMAND test_fx_info_em_angle)
    add_executable(test_curves tests/test_curves.cpp)
    target_link_libraries(test_curves PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_curves COMMAND test_curves)
    add_executable(test_water_creature tests/test_water_creature.cpp)
    target_link_libraries(test_water_creature PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_water_creature COMMAND test_water_creature)
    add_executable(test_task_utility_line_up_ped_with_car tests/test_task_utility_line_up_ped_with_car.cpp)
    target_link_libraries(test_task_utility_line_up_ped_with_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_utility_line_up_ped_with_car COMMAND test_task_utility_line_up_ped_with_car)
    add_executable(test_task_simple_wait_until_leader_area_codes_match tests/test_task_simple_wait_until_leader_area_codes_match.cpp)
    target_link_libraries(test_task_simple_wait_until_leader_area_codes_match PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_wait_until_leader_area_codes_match COMMAND test_task_simple_wait_until_leader_area_codes_match)
    add_executable(test_task_simple_toggle_ped_threat_scanner tests/test_task_simple_toggle_ped_threat_scanner.cpp)
    target_link_libraries(test_task_simple_toggle_ped_threat_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_toggle_ped_threat_scanner COMMAND test_task_simple_toggle_ped_threat_scanner)
    add_executable(test_task_simple_go_to tests/test_task_simple_go_to.cpp)
    target_link_libraries(test_task_simple_go_to PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_go_to COMMAND test_task_simple_go_to)
    add_executable(test_task_complex_wander_prostitute tests/test_task_complex_wander_prostitute.cpp)
    target_link_libraries(test_task_complex_wander_prostitute PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_prostitute COMMAND test_task_complex_wander_prostitute)
    add_executable(test_task_complex_go_to_point_shooting tests/test_task_complex_go_to_point_shooting.cpp)
    target_link_libraries(test_task_complex_go_to_point_shooting PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_shooting COMMAND test_task_complex_go_to_point_shooting)
    add_executable(test_task_complex_follow_node_route_shooting tests/test_task_complex_follow_node_route_shooting.cpp)
    target_link_libraries(test_task_complex_follow_node_route_shooting PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_node_route_shooting COMMAND test_task_complex_follow_node_route_shooting)
    add_executable(test_task_complex_dive_from_attached_entity_and_get_up tests/test_task_complex_dive_from_attached_entity_and_get_up.cpp)
    target_link_libraries(test_task_complex_dive_from_attached_entity_and_get_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_dive_from_attached_entity_and_get_up COMMAND test_task_complex_dive_from_attached_entity_and_get_up)
    add_executable(test_task_complex_be_still tests/test_task_complex_be_still.cpp)
    target_link_libraries(test_task_complex_be_still PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_be_still COMMAND test_task_complex_be_still)
    add_executable(test_task_allocator_kill_on_foot tests/test_task_allocator_kill_on_foot.cpp)
    target_link_libraries(test_task_allocator_kill_on_foot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_kill_on_foot COMMAND test_task_allocator_kill_on_foot)
    add_executable(test_task_allocator tests/test_task_allocator.cpp)
    target_link_libraries(test_task_allocator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator COMMAND test_task_allocator)
    add_executable(test_skidmarks tests/test_skidmarks.cpp)
    target_link_libraries(test_skidmarks PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_skidmarks COMMAND test_skidmarks)
    add_executable(test_scripted_2d_effects tests/test_scripted_2d_effects.cpp)
    target_link_libraries(test_scripted_2d_effects PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_scripted_2d_effects COMMAND test_scripted_2d_effects)
    add_executable(test_point_lights tests/test_point_lights.cpp)
    target_link_libraries(test_point_lights PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_point_lights COMMAND test_point_lights)
    add_executable(test_ped_shelter_attractor tests/test_ped_shelter_attractor.cpp)
    target_link_libraries(test_ped_shelter_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_shelter_attractor COMMAND test_ped_shelter_attractor)
    add_executable(test_ped_acquaintance_scanner tests/test_ped_acquaintance_scanner.cpp)
    target_link_libraries(test_ped_acquaintance_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_acquaintance_scanner COMMAND test_ped_acquaintance_scanner)
    add_executable(test_event_scanner tests/test_event_scanner.cpp)
    target_link_libraries(test_event_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_scanner COMMAND test_event_scanner)
    add_executable(test_event_new_gang_member tests/test_event_new_gang_member.cpp)
    target_link_libraries(test_event_new_gang_member PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_new_gang_member COMMAND test_event_new_gang_member)
    add_executable(test_event_dont_join_player_group tests/test_event_dont_join_player_group.cpp)
    target_link_libraries(test_event_dont_join_player_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_dont_join_player_group COMMAND test_event_dont_join_player_group)
    add_executable(test_event_create_partner_task tests/test_event_create_partner_task.cpp)
    target_link_libraries(test_event_create_partner_task PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_create_partner_task COMMAND test_event_create_partner_task)
    add_executable(test_decision_maker_types_file_loader tests/test_decision_maker_types_file_loader.cpp)
    target_link_libraries(test_decision_maker_types_file_loader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_decision_maker_types_file_loader COMMAND test_decision_maker_types_file_loader)
    add_executable(test_credits tests/test_credits.cpp)
    target_link_libraries(test_credits PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_credits COMMAND test_credits)
    add_executable(test_oct_tree_base tests/test_oct_tree_base.cpp)
    target_link_libraries(test_oct_tree_base PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_oct_tree_base COMMAND test_oct_tree_base)
    add_executable(test_task_simple_say tests/test_task_simple_say.cpp)
    target_link_libraries(test_task_simple_say PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_say COMMAND test_task_simple_say)
    add_executable(test_widget_save_notification tests/test_widget_save_notification.cpp)
    target_link_libraries(test_widget_save_notification PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_save_notification COMMAND test_widget_save_notification)
    add_executable(test_widget_region_swipe_radio tests/test_widget_region_swipe_radio.cpp)
    target_link_libraries(test_widget_region_swipe_radio PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_swipe_radio COMMAND test_widget_region_swipe_radio)
    add_executable(test_widget_region_rhythm_select tests/test_widget_region_rhythm_select.cpp)
    target_link_libraries(test_widget_region_rhythm_select PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_rhythm_select COMMAND test_widget_region_rhythm_select)
    add_executable(test_widget_region_pool_ball_in_hand tests/test_widget_region_pool_ball_in_hand.cpp)
    target_link_libraries(test_widget_region_pool_ball_in_hand PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_pool_ball_in_hand COMMAND test_widget_region_pool_ball_in_hand)
    add_executable(test_widget_region_basket_ball_jump tests/test_widget_region_basket_ball_jump.cpp)
    target_link_libraries(test_widget_region_basket_ball_jump PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_basket_ball_jump COMMAND test_widget_region_basket_ball_jump)
    add_executable(test_widget_radar tests/test_widget_radar.cpp)
    target_link_libraries(test_widget_radar PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_radar COMMAND test_widget_radar)
    add_executable(test_hud_colours tests/test_hud_colours.cpp)
    target_link_libraries(test_hud_colours PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hud_colours COMMAND test_hud_colours)
    add_executable(test_fx_interp_info_u255 tests/test_fx_interp_info_u255.cpp)
    target_link_libraries(test_fx_interp_info_u255 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_interp_info_u255 COMMAND test_fx_interp_info_u255)
    add_executable(test_fx_interp_info32 tests/test_fx_interp_info32.cpp)
    target_link_libraries(test_fx_interp_info32 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_interp_info32 COMMAND test_fx_interp_info32)
    add_executable(test_fx_interp_info255 tests/test_fx_interp_info255.cpp)
    target_link_libraries(test_fx_interp_info255 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_interp_info255 COMMAND test_fx_interp_info255)
    add_executable(test_fx_info_manager tests/test_fx_info_manager.cpp)
    target_link_libraries(test_fx_info_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_info_manager COMMAND test_fx_info_manager)
    add_executable(test_inform_group_event tests/test_inform_group_event.cpp)
    target_link_libraries(test_inform_group_event PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_inform_group_event COMMAND test_inform_group_event)
    add_executable(test_inform_friends_event tests/test_inform_friends_event.cpp)
    target_link_libraries(test_inform_friends_event PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_inform_friends_event COMMAND test_inform_friends_event)
    add_executable(test_event_on_fire tests/test_event_on_fire.cpp)
    target_link_libraries(test_event_on_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_on_fire COMMAND test_event_on_fire)
    add_executable(test_event_leader_entry_exit tests/test_event_leader_entry_exit.cpp)
    target_link_libraries(test_event_leader_entry_exit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_leader_entry_exit COMMAND test_event_leader_entry_exit)
    add_executable(test_event_interior_use_info tests/test_event_interior_use_info.cpp)
    target_link_libraries(test_event_interior_use_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_interior_use_info COMMAND test_event_interior_use_info)
    add_executable(test_event_escalator tests/test_event_escalator.cpp)
    target_link_libraries(test_event_escalator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_escalator COMMAND test_event_escalator)
    add_executable(test_player_ped_data tests/test_player_ped_data.cpp)
    target_link_libraries(test_player_ped_data PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_ped_data COMMAND test_player_ped_data)
    add_executable(test_place_name tests/test_place_name.cpp)
    target_link_libraries(test_place_name PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_place_name COMMAND test_place_name)
    add_executable(test_dummy tests/test_dummy.cpp)
    target_link_libraries(test_dummy PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_dummy COMMAND test_dummy)
    add_executable(test_ae_frontend_audio_entity tests/test_ae_frontend_audio_entity.cpp)
    target_link_libraries(test_ae_frontend_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_frontend_audio_entity COMMAND test_ae_frontend_audio_entity)
    add_executable(test_ae_fire_audio_entity tests/test_ae_fire_audio_entity.cpp)
    target_link_libraries(test_ae_fire_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_fire_audio_entity COMMAND test_ae_fire_audio_entity)
    add_executable(test_task_simple tests/test_task_simple.cpp)
    target_link_libraries(test_task_simple PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple COMMAND test_task_simple)
    add_executable(test_widget_region_gang tests/test_widget_region_gang.cpp)
    target_link_libraries(test_widget_region_gang PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_gang COMMAND test_widget_region_gang)
    add_executable(test_gangs tests/test_gangs.cpp)
    target_link_libraries(test_gangs PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_gangs COMMAND test_gangs)
    add_executable(test_widget_pool tests/test_widget_pool.cpp)
    target_link_libraries(test_widget_pool PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_pool COMMAND test_widget_pool)
    add_executable(test_widget_horse_results tests/test_widget_horse_results.cpp)
    target_link_libraries(test_widget_horse_results PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_horse_results COMMAND test_widget_horse_results)
    add_executable(test_task_simple_wait_until_ped_is_out_car tests/test_task_simple_wait_until_ped_is_out_car.cpp)
    target_link_libraries(test_task_simple_wait_until_ped_is_out_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_wait_until_ped_is_out_car COMMAND test_task_simple_wait_until_ped_is_out_car)
    add_executable(test_task_simple_wait_until_ped_is_in_car tests/test_task_simple_wait_until_ped_is_in_car.cpp)
    target_link_libraries(test_task_simple_wait_until_ped_is_in_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_wait_until_ped_is_in_car COMMAND test_task_simple_wait_until_ped_is_in_car)
    add_executable(test_task_simple_throw_control tests/test_task_simple_throw_control.cpp)
    target_link_libraries(test_task_simple_throw_control PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_throw_control COMMAND test_task_simple_throw_control)
    add_executable(test_task_simple_set_ped_as_auto_driver tests/test_task_simple_set_ped_as_auto_driver.cpp)
    target_link_libraries(test_task_simple_set_ped_as_auto_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_set_ped_as_auto_driver COMMAND test_task_simple_set_ped_as_auto_driver)
    add_executable(test_task_simple_run_anim_looped_middle tests/test_task_simple_run_anim_looped_middle.cpp)
    target_link_libraries(test_task_simple_run_anim_looped_middle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_run_anim_looped_middle COMMAND test_task_simple_run_anim_looped_middle)
    add_executable(test_task_simple_pick_up_entity tests/test_task_simple_pick_up_entity.cpp)
    target_link_libraries(test_task_simple_pick_up_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_pick_up_entity COMMAND test_task_simple_pick_up_entity)
    add_executable(test_task_simple_go_to_point tests/test_task_simple_go_to_point.cpp)
    target_link_libraries(test_task_simple_go_to_point PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_go_to_point COMMAND test_task_simple_go_to_point)
    add_executable(test_task_simple_drown tests/test_task_simple_drown.cpp)
    target_link_libraries(test_task_simple_drown PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_drown COMMAND test_task_simple_drown)
    add_executable(test_task_simple_do_hand_signal tests/test_task_simple_do_hand_signal.cpp)
    target_link_libraries(test_task_simple_do_hand_signal PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_do_hand_signal COMMAND test_task_simple_do_hand_signal)
    add_executable(test_task_simple_create_car_and_get_in tests/test_task_simple_create_car_and_get_in.cpp)
    target_link_libraries(test_task_simple_create_car_and_get_in PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_create_car_and_get_in COMMAND test_task_simple_create_car_and_get_in)
    add_executable(test_task_simple_car_set_ped_slow_dragged_out tests/test_task_simple_car_set_ped_slow_dragged_out.cpp)
    target_link_libraries(test_task_simple_car_set_ped_slow_dragged_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_set_ped_slow_dragged_out COMMAND test_task_simple_car_set_ped_slow_dragged_out)
    add_executable(test_task_simple_car_set_ped_in_as_passenger tests/test_task_simple_car_set_ped_in_as_passenger.cpp)
    target_link_libraries(test_task_simple_car_set_ped_in_as_passenger PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_set_ped_in_as_passenger COMMAND test_task_simple_car_set_ped_in_as_passenger)
    add_executable(test_task_simple_car_set_ped_in_as_driver tests/test_task_simple_car_set_ped_in_as_driver.cpp)
    target_link_libraries(test_task_simple_car_set_ped_in_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_set_ped_in_as_driver COMMAND test_task_simple_car_set_ped_in_as_driver)
    add_executable(test_task_simple_car_force_ped_out tests/test_task_simple_car_force_ped_out.cpp)
    target_link_libraries(test_task_simple_car_force_ped_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_force_ped_out COMMAND test_task_simple_car_force_ped_out)
    add_executable(test_task_simple_affect_secondary_behaviour tests/test_task_simple_affect_secondary_behaviour.cpp)
    target_link_libraries(test_task_simple_affect_secondary_behaviour PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_affect_secondary_behaviour COMMAND test_task_simple_affect_secondary_behaviour)
    add_executable(test_task_interior_be_in_shop tests/test_task_interior_be_in_shop.cpp)
    target_link_libraries(test_task_interior_be_in_shop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_be_in_shop COMMAND test_task_interior_be_in_shop)
    add_executable(test_task_complex_wander_gang tests/test_task_complex_wander_gang.cpp)
    target_link_libraries(test_task_complex_wander_gang PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_gang COMMAND test_task_complex_wander_gang)
    add_executable(test_task_complex_wander_flee tests/test_task_complex_wander_flee.cpp)
    target_link_libraries(test_task_complex_wander_flee PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_flee COMMAND test_task_complex_wander_flee)
    add_executable(test_task_complex_use_entry_exit tests/test_task_complex_use_entry_exit.cpp)
    target_link_libraries(test_task_complex_use_entry_exit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_entry_exit COMMAND test_task_complex_use_entry_exit)
    add_executable(test_task_complex_partner_shove tests/test_task_complex_partner_shove.cpp)
    target_link_libraries(test_task_complex_partner_shove PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_partner_shove COMMAND test_task_complex_partner_shove)
    add_executable(test_task_complex_open_passenger_door tests/test_task_complex_open_passenger_door.cpp)
    target_link_libraries(test_task_complex_open_passenger_door PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_open_passenger_door COMMAND test_task_complex_open_passenger_door)
    add_executable(test_task_complex_open_driver_door tests/test_task_complex_open_driver_door.cpp)
    target_link_libraries(test_task_complex_open_driver_door PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_open_driver_door COMMAND test_task_complex_open_driver_door)
    add_executable(test_task_complex_leave_any_car tests/test_task_complex_leave_any_car.cpp)
    target_link_libraries(test_task_complex_leave_any_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_any_car COMMAND test_task_complex_leave_any_car)
    add_executable(test_task_complex_enter_car_as_passenger tests/test_task_complex_enter_car_as_passenger.cpp)
    target_link_libraries(test_task_complex_enter_car_as_passenger PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_car_as_passenger COMMAND test_task_complex_enter_car_as_passenger)
    add_executable(test_task_complex_enter_car_as_driver tests/test_task_complex_enter_car_as_driver.cpp)
    target_link_libraries(test_task_complex_enter_car_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_car_as_driver COMMAND test_task_complex_enter_car_as_driver)
    add_executable(test_task_complex tests/test_task_complex.cpp)
    target_link_libraries(test_task_complex PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex COMMAND test_task_complex)
    add_executable(test_task_allocator_kill_threats_driveby tests/test_task_allocator_kill_threats_driveby.cpp)
    target_link_libraries(test_task_allocator_kill_threats_driveby PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_kill_threats_driveby COMMAND test_task_allocator_kill_threats_driveby)
    add_executable(test_task_allocator_kill_threats_basic tests/test_task_allocator_kill_threats_basic.cpp)
    target_link_libraries(test_task_allocator_kill_threats_basic PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_kill_threats_basic COMMAND test_task_allocator_kill_threats_basic)
    add_executable(test_task_allocator_attack tests/test_task_allocator_attack.cpp)
    target_link_libraries(test_task_allocator_attack PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_allocator_attack COMMAND test_task_allocator_attack)
    add_executable(test_player_relationship_recorder tests/test_player_relationship_recorder.cpp)
    target_link_libraries(test_player_relationship_recorder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_relationship_recorder COMMAND test_player_relationship_recorder)
    add_executable(test_ped_list tests/test_ped_list.cpp)
    target_link_libraries(test_ped_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_list COMMAND test_ped_list)
    add_executable(test_widget_button_sprint tests/test_widget_button_sprint.cpp)
    target_link_libraries(test_widget_button_sprint PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_sprint COMMAND test_widget_button_sprint)
    add_executable(test_widget_button_hydraulics tests/test_widget_button_hydraulics.cpp)
    target_link_libraries(test_widget_button_hydraulics PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_hydraulics COMMAND test_widget_button_hydraulics)
    add_executable(test_widget_button_enter_car tests/test_widget_button_enter_car.cpp)
    target_link_libraries(test_widget_button_enter_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_enter_car COMMAND test_widget_button_enter_car)
    add_executable(test_mobile_settings tests/test_mobile_settings.cpp)
    target_link_libraries(test_mobile_settings PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mobile_settings COMMAND test_mobile_settings)
    add_executable(test_load_screen tests/test_load_screen.cpp)
    target_link_libraries(test_load_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_load_screen COMMAND test_load_screen)
    add_executable(test_oal_buffer tests/test_oal_buffer.cpp)
    target_link_libraries(test_oal_buffer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_oal_buffer COMMAND test_oal_buffer)
    add_executable(test_weapon_info tests/test_weapon_info.cpp)
    target_link_libraries(test_weapon_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_weapon_info COMMAND test_weapon_info)
    add_executable(test_rq_vertex_buffer tests/test_rq_vertex_buffer.cpp)
    target_link_libraries(test_rq_vertex_buffer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_vertex_buffer COMMAND test_rq_vertex_buffer)
    add_executable(test_rq_index_buffer tests/test_rq_index_buffer.cpp)
    target_link_libraries(test_rq_index_buffer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_index_buffer COMMAND test_rq_index_buffer)
    add_executable(test_array_state tests/test_array_state.cpp)
    target_link_libraries(test_array_state PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_array_state COMMAND test_array_state)
    add_executable(test_ped_scripted_task_record_data tests/test_ped_scripted_task_record_data.cpp)
    target_link_libraries(test_ped_scripted_task_record_data PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_scripted_task_record_data COMMAND test_ped_scripted_task_record_data)
    add_executable(test_ped_scripted_task_record tests/test_ped_scripted_task_record.cpp)
    target_link_libraries(test_ped_scripted_task_record PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_scripted_task_record COMMAND test_ped_scripted_task_record)
    add_executable(test_loaded_car_group tests/test_loaded_car_group.cpp)
    target_link_libraries(test_loaded_car_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_loaded_car_group COMMAND test_loaded_car_group)
    add_executable(test_interesting_events tests/test_interesting_events.cpp)
    target_link_libraries(test_interesting_events PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_interesting_events COMMAND test_interesting_events)
    add_executable(test_decision tests/test_decision.cpp)
    target_link_libraries(test_decision PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_decision COMMAND test_decision)
    add_executable(test_widget_roulette_spin tests/test_widget_roulette_spin.cpp)
    target_link_libraries(test_widget_roulette_spin PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_roulette_spin COMMAND test_widget_roulette_spin)
    add_executable(test_widget_region_hydraulics tests/test_widget_region_hydraulics.cpp)
    target_link_libraries(test_widget_region_hydraulics PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_hydraulics COMMAND test_widget_region_hydraulics)
    add_executable(test_widget_region_flick tests/test_widget_region_flick.cpp)
    target_link_libraries(test_widget_region_flick PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_flick COMMAND test_widget_region_flick)
    add_executable(test_widget_region_drive_hybrid tests/test_widget_region_drive_hybrid.cpp)
    target_link_libraries(test_widget_region_drive_hybrid PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_drive_hybrid COMMAND test_widget_region_drive_hybrid)
    add_executable(test_widget_region_arcade_stick tests/test_widget_region_arcade_stick.cpp)
    target_link_libraries(test_widget_region_arcade_stick PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_arcade_stick COMMAND test_widget_region_arcade_stick)
    add_executable(test_widget_race_results tests/test_widget_race_results.cpp)
    target_link_libraries(test_widget_race_results PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_race_results COMMAND test_widget_race_results)
    add_executable(test_widget_button_vehicle_shoot tests/test_widget_button_vehicle_shoot.cpp)
    target_link_libraries(test_widget_button_vehicle_shoot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_vehicle_shoot COMMAND test_widget_button_vehicle_shoot)
    add_executable(test_tap_effect tests/test_tap_effect.cpp)
    target_link_libraries(test_tap_effect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_tap_effect COMMAND test_tap_effect)
    add_executable(test_settings_screen tests/test_settings_screen.cpp)
    target_link_libraries(test_settings_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_settings_screen COMMAND test_settings_screen)
    add_executable(test_hold_effect tests/test_hold_effect.cpp)
    target_link_libraries(test_hold_effect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hold_effect COMMAND test_hold_effect)
    add_executable(test_fx_memory_pool tests/test_fx_memory_pool.cpp)
    target_link_libraries(test_fx_memory_pool PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_memory_pool COMMAND test_fx_memory_pool)
    add_executable(test_fx_interp_info_float tests/test_fx_interp_info_float.cpp)
    target_link_libraries(test_fx_interp_info_float PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_interp_info_float COMMAND test_fx_interp_info_float)
    add_executable(test_fx_emitter_c tests/test_fx_emitter_c.cpp)
    target_link_libraries(test_fx_emitter_c PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_emitter_c COMMAND test_fx_emitter_c)
    add_executable(test_inform_group_event_queue tests/test_inform_group_event_queue.cpp)
    target_link_libraries(test_inform_group_event_queue PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_inform_group_event_queue COMMAND test_inform_group_event_queue)
    add_executable(test_inform_friends_event_queue tests/test_inform_friends_event_queue.cpp)
    target_link_libraries(test_inform_friends_event_queue PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_inform_friends_event_queue COMMAND test_inform_friends_event_queue)
    add_executable(test_event_player_command_to_group tests/test_event_player_command_to_group.cpp)
    target_link_libraries(test_event_player_command_to_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_player_command_to_group COMMAND test_event_player_command_to_group)
    add_executable(test_event_pass_object tests/test_event_pass_object.cpp)
    target_link_libraries(test_event_pass_object PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_pass_object COMMAND test_event_pass_object)
    add_executable(test_event_lean_on_vehicle tests/test_event_lean_on_vehicle.cpp)
    target_link_libraries(test_event_lean_on_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_lean_on_vehicle COMMAND test_event_lean_on_vehicle)
    add_executable(test_event_leader_quit_entering_car_as_driver tests/test_event_leader_quit_entering_car_as_driver.cpp)
    target_link_libraries(test_event_leader_quit_entering_car_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_leader_quit_entering_car_as_driver COMMAND test_event_leader_quit_entering_car_as_driver)
    add_executable(test_event_leader_exited_car_as_driver tests/test_event_leader_exited_car_as_driver.cpp)
    target_link_libraries(test_event_leader_exited_car_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_leader_exited_car_as_driver COMMAND test_event_leader_exited_car_as_driver)
    add_executable(test_event_global_group tests/test_event_global_group.cpp)
    target_link_libraries(test_event_global_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_global_group COMMAND test_event_global_group)
    add_executable(test_rope tests/test_rope.cpp)
    target_link_libraries(test_rope PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rope COMMAND test_rope)
    add_executable(test_load_monitor tests/test_load_monitor.cpp)
    target_link_libraries(test_load_monitor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_load_monitor COMMAND test_load_monitor)
    add_executable(test_fire tests/test_fire.cpp)
    target_link_libraries(test_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fire COMMAND test_fire)
    add_executable(test_accident_manager tests/test_accident_manager.cpp)
    target_link_libraries(test_accident_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_accident_manager COMMAND test_accident_manager)
    add_executable(test_upside_down_car_check tests/test_upside_down_car_check.cpp)
    target_link_libraries(test_upside_down_car_check PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_upside_down_car_check COMMAND test_upside_down_car_check)
    add_executable(test_road_blocks tests/test_road_blocks.cpp)
    target_link_libraries(test_road_blocks PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_road_blocks COMMAND test_road_blocks)
    add_executable(test_checkpoints tests/test_checkpoints.cpp)
    target_link_libraries(test_checkpoints PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_checkpoints COMMAND test_checkpoints)
    add_executable(test_car_generator tests/test_car_generator.cpp)
    target_link_libraries(test_car_generator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_car_generator COMMAND test_car_generator)
    add_executable(test_furniture_manager tests/test_furniture_manager.cpp)
    target_link_libraries(test_furniture_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_furniture_manager COMMAND test_furniture_manager)
    add_executable(test_ae_water_cannon_audio_entity tests/test_ae_water_cannon_audio_entity.cpp)
    target_link_libraries(test_ae_water_cannon_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_water_cannon_audio_entity COMMAND test_ae_water_cannon_audio_entity)
    add_executable(test_ae_mp3_track_loader tests/test_ae_mp3_track_loader.cpp)
    target_link_libraries(test_ae_mp3_track_loader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_mp3_track_loader COMMAND test_ae_mp3_track_loader)
    add_executable(test_ae_data_stream tests/test_ae_data_stream.cpp)
    target_link_libraries(test_ae_data_stream PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_data_stream COMMAND test_ae_data_stream)
    add_executable(test_stunt_jump_manager tests/test_stunt_jump_manager.cpp)
    target_link_libraries(test_stunt_jump_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_stunt_jump_manager COMMAND test_stunt_jump_manager)
    add_executable(test_task_simple_run_anim tests/test_task_simple_run_anim.cpp)
    target_link_libraries(test_task_simple_run_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_run_anim COMMAND test_task_simple_run_anim)
    add_executable(test_stuck_car_check tests/test_stuck_car_check.cpp)
    target_link_libraries(test_stuck_car_check PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_stuck_car_check COMMAND test_stuck_car_check)
    add_executable(test_mission_cleanup tests/test_mission_cleanup.cpp)
    target_link_libraries(test_mission_cleanup PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mission_cleanup COMMAND test_mission_cleanup)
    add_executable(test_plant_surf_prop_mgr tests/test_plant_surf_prop_mgr.cpp)
    target_link_libraries(test_plant_surf_prop_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plant_surf_prop_mgr COMMAND test_plant_surf_prop_mgr)
    add_executable(test_widget_tap_meter tests/test_widget_tap_meter.cpp)
    target_link_libraries(test_widget_tap_meter PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_tap_meter COMMAND test_widget_tap_meter)
    add_executable(test_widget_replay tests/test_widget_replay.cpp)
    target_link_libraries(test_widget_replay PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_replay COMMAND test_widget_replay)
    add_executable(test_widget_racing tests/test_widget_racing.cpp)
    target_link_libraries(test_widget_racing PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_racing COMMAND test_widget_racing)
    add_executable(test_language_screen tests/test_language_screen.cpp)
    target_link_libraries(test_language_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_language_screen COMMAND test_language_screen)
    add_executable(test_main_menu_screen tests/test_main_menu_screen.cpp)
    target_link_libraries(test_main_menu_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_main_menu_screen COMMAND test_main_menu_screen)
    add_executable(test_mirrors tests/test_mirrors.cpp)
    target_link_libraries(test_mirrors PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mirrors COMMAND test_mirrors)
    add_executable(test_custom_roadsign_mgr tests/test_custom_roadsign_mgr.cpp)
    target_link_libraries(test_custom_roadsign_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_roadsign_mgr COMMAND test_custom_roadsign_mgr)
    add_executable(test_custom_car_plate_mgr tests/test_custom_car_plate_mgr.cpp)
    target_link_libraries(test_custom_car_plate_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_car_plate_mgr COMMAND test_custom_car_plate_mgr)
    add_executable(test_buoyancy tests/test_buoyancy.cpp)
    target_link_libraries(test_buoyancy PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_buoyancy COMMAND test_buoyancy)
    add_executable(test_ae_bank_loader tests/test_ae_bank_loader.cpp)
    target_link_libraries(test_ae_bank_loader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_bank_loader COMMAND test_ae_bank_loader)
    add_executable(test_formation tests/test_formation.cpp)
    target_link_libraries(test_formation PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_formation COMMAND test_formation)
    add_executable(test_task_simple_duck_while_shots_whizzing tests/test_task_simple_duck_while_shots_whizzing.cpp)
    target_link_libraries(test_task_simple_duck_while_shots_whizzing PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_duck_while_shots_whizzing COMMAND test_task_simple_duck_while_shots_whizzing)
    add_executable(test_task_complex_chat tests/test_task_complex_chat.cpp)
    target_link_libraries(test_task_complex_chat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_chat COMMAND test_task_complex_chat)
    add_executable(test_task_complex_partner_greet tests/test_task_complex_partner_greet.cpp)
    target_link_libraries(test_task_complex_partner_greet PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_partner_greet COMMAND test_task_complex_partner_greet)
    add_executable(test_task_complex_partner_deal tests/test_task_complex_partner_deal.cpp)
    target_link_libraries(test_task_complex_partner_deal PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_partner_deal COMMAND test_task_complex_partner_deal)
    add_executable(test_task_interior_lie_in_bed tests/test_task_interior_lie_in_bed.cpp)
    target_link_libraries(test_task_interior_lie_in_bed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_lie_in_bed COMMAND test_task_interior_lie_in_bed)
    add_executable(test_task_interior_sit_in_chair tests/test_task_interior_sit_in_chair.cpp)
    target_link_libraries(test_task_interior_sit_in_chair PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_sit_in_chair COMMAND test_task_interior_sit_in_chair)
    add_executable(test_task_interior_go_to_info tests/test_task_interior_go_to_info.cpp)
    target_link_libraries(test_task_interior_go_to_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_go_to_info COMMAND test_task_interior_go_to_info)
    add_executable(test_task_interior_shop_keeper tests/test_task_interior_shop_keeper.cpp)
    target_link_libraries(test_task_interior_shop_keeper PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_shop_keeper COMMAND test_task_interior_shop_keeper)
    add_executable(test_task_complex_go_to_point_and_stand_still_timed tests/test_task_complex_go_to_point_and_stand_still_timed.cpp)
    target_link_libraries(test_task_complex_go_to_point_and_stand_still_timed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_and_stand_still_timed COMMAND test_task_complex_go_to_point_and_stand_still_timed)
    add_executable(test_task_lean_on_vehicle tests/test_task_lean_on_vehicle.cpp)
    target_link_libraries(test_task_lean_on_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_lean_on_vehicle COMMAND test_task_lean_on_vehicle)
    add_executable(test_task_complex_signal_at_ped tests/test_task_complex_signal_at_ped.cpp)
    target_link_libraries(test_task_complex_signal_at_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_signal_at_ped COMMAND test_task_complex_signal_at_ped)
    add_executable(test_task_complex_stare_at_ped tests/test_task_complex_stare_at_ped.cpp)
    target_link_libraries(test_task_complex_stare_at_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_stare_at_ped COMMAND test_task_complex_stare_at_ped)
    add_executable(test_task_gang_hassle_ped tests/test_task_gang_hassle_ped.cpp)
    target_link_libraries(test_task_gang_hassle_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_gang_hassle_ped COMMAND test_task_gang_hassle_ped)
    add_executable(test_task_simple_car_set_ped_out tests/test_task_simple_car_set_ped_out.cpp)
    target_link_libraries(test_task_simple_car_set_ped_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_set_ped_out COMMAND test_task_simple_car_set_ped_out)
    add_executable(test_task_simple_car_go_to_point_near_door_until_door_not_in_use tests/test_task_simple_car_go_to_point_near_door_until_door_not_in_use.cpp)
    target_link_libraries(test_task_simple_car_go_to_point_near_door_until_door_not_in_use PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_go_to_point_near_door_until_door_not_in_use COMMAND test_task_simple_car_go_to_point_near_door_until_door_not_in_use)
    add_executable(test_task_simple_car_wait_to_slow_down tests/test_task_simple_car_wait_to_slow_down.cpp)
    target_link_libraries(test_task_simple_car_wait_to_slow_down PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_wait_to_slow_down COMMAND test_task_simple_car_wait_to_slow_down)
    add_executable(test_task_simple_wait_until_area_codes_match tests/test_task_simple_wait_until_area_codes_match.cpp)
    target_link_libraries(test_task_simple_wait_until_area_codes_match PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_wait_until_area_codes_match COMMAND test_task_simple_wait_until_area_codes_match)
    add_executable(test_task_simple_clear_look_at tests/test_task_simple_clear_look_at.cpp)
    target_link_libraries(test_task_simple_clear_look_at PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_clear_look_at COMMAND test_task_simple_clear_look_at)
    add_executable(test_task_simple_ik_point_arm tests/test_task_simple_ik_point_arm.cpp)
    target_link_libraries(test_task_simple_ik_point_arm PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_ik_point_arm COMMAND test_task_simple_ik_point_arm)
    add_executable(test_task_simple_player_on_fire tests/test_task_simple_player_on_fire.cpp)
    target_link_libraries(test_task_simple_player_on_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_player_on_fire COMMAND test_task_simple_player_on_fire)
    add_executable(test_task_complex_use_scripted_attractor tests/test_task_complex_use_scripted_attractor.cpp)
    target_link_libraries(test_task_complex_use_scripted_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_scripted_attractor COMMAND test_task_complex_use_scripted_attractor)
    add_executable(test_task_complex_use_attractor_partner tests/test_task_complex_use_attractor_partner.cpp)
    target_link_libraries(test_task_complex_use_attractor_partner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_attractor_partner COMMAND test_task_complex_use_attractor_partner)
    add_executable(test_task_complex_attractor_partner_wait tests/test_task_complex_attractor_partner_wait.cpp)
    target_link_libraries(test_task_complex_attractor_partner_wait PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_attractor_partner_wait COMMAND test_task_complex_attractor_partner_wait)
    add_executable(test_task_simple_wait_for_pizza tests/test_task_simple_wait_for_pizza.cpp)
    target_link_libraries(test_task_simple_wait_for_pizza PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_wait_for_pizza COMMAND test_task_simple_wait_for_pizza)
    add_executable(test_task_simple_wait_for_bus tests/test_task_simple_wait_for_bus.cpp)
    target_link_libraries(test_task_simple_wait_for_bus PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_wait_for_bus COMMAND test_task_simple_wait_for_bus)
    add_executable(test_task_complex_use_attractor tests/test_task_complex_use_attractor.cpp)
    target_link_libraries(test_task_complex_use_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_attractor COMMAND test_task_complex_use_attractor)
    add_executable(test_task_complex_wait_at_attractor tests/test_task_complex_wait_at_attractor.cpp)
    target_link_libraries(test_task_complex_wait_at_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wait_at_attractor COMMAND test_task_complex_wait_at_attractor)
    add_executable(test_task_simple_drown_in_car tests/test_task_simple_drown_in_car.cpp)
    target_link_libraries(test_task_simple_drown_in_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_drown_in_car COMMAND test_task_simple_drown_in_car)
    add_executable(test_task_simple_duck_toggle tests/test_task_simple_duck_toggle.cpp)
    target_link_libraries(test_task_simple_duck_toggle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_duck_toggle COMMAND test_task_simple_duck_toggle)
    add_executable(test_task_simple_set_kinda_stay_in_same_place tests/test_task_simple_set_kinda_stay_in_same_place.cpp)
    target_link_libraries(test_task_simple_set_kinda_stay_in_same_place PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_set_kinda_stay_in_same_place COMMAND test_task_simple_set_kinda_stay_in_same_place)
    add_executable(test_task_simple_set_stay_in_same_place tests/test_task_simple_set_stay_in_same_place.cpp)
    target_link_libraries(test_task_simple_set_stay_in_same_place PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_set_stay_in_same_place COMMAND test_task_simple_set_stay_in_same_place)
    add_executable(test_task_simple_stand_still tests/test_task_simple_stand_still.cpp)
    target_link_libraries(test_task_simple_stand_still PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_stand_still COMMAND test_task_simple_stand_still)
    add_executable(test_task_complex_kill_ped_from_boat tests/test_task_complex_kill_ped_from_boat.cpp)
    target_link_libraries(test_task_complex_kill_ped_from_boat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_ped_from_boat COMMAND test_task_complex_kill_ped_from_boat)
    add_executable(test_task_complex_kill_ped_on_foot_stealth tests/test_task_complex_kill_ped_on_foot_stealth.cpp)
    target_link_libraries(test_task_complex_kill_ped_on_foot_stealth PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_ped_on_foot_stealth COMMAND test_task_complex_kill_ped_on_foot_stealth)
    add_executable(test_task_simple_fighting_control tests/test_task_simple_fighting_control.cpp)
    target_link_libraries(test_task_simple_fighting_control PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_fighting_control COMMAND test_task_simple_fighting_control)
    add_executable(test_bone_node_manager tests/test_bone_node_manager.cpp)
    target_link_libraries(test_bone_node_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bone_node_manager COMMAND test_bone_node_manager)
    add_executable(test_cop_ped tests/test_cop_ped.cpp)
    target_link_libraries(test_cop_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cop_ped COMMAND test_cop_ped)
    add_executable(test_task_complex_car_drive_mission tests/test_task_complex_car_drive_mission.cpp)
    target_link_libraries(test_task_complex_car_drive_mission PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_drive_mission COMMAND test_task_complex_car_drive_mission)
    add_executable(test_task_simple_die_in_car tests/test_task_simple_die_in_car.cpp)
    target_link_libraries(test_task_simple_die_in_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_die_in_car COMMAND test_task_simple_die_in_car)
    add_executable(test_ped_clothes_desc tests/test_ped_clothes_desc.cpp)
    target_link_libraries(test_ped_clothes_desc PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_clothes_desc COMMAND test_ped_clothes_desc)
    add_executable(test_event_sound_quiet tests/test_event_sound_quiet.cpp)
    target_link_libraries(test_event_sound_quiet PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_sound_quiet COMMAND test_event_sound_quiet)
    add_executable(test_event_potential_walk_into_fire tests/test_event_potential_walk_into_fire.cpp)
    target_link_libraries(test_event_potential_walk_into_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_potential_walk_into_fire COMMAND test_event_potential_walk_into_fire)
    add_executable(test_event_car_upside_down tests/test_event_car_upside_down.cpp)
    target_link_libraries(test_event_car_upside_down PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_car_upside_down COMMAND test_event_car_upside_down)
    add_executable(test_event_special tests/test_event_special.cpp)
    target_link_libraries(test_event_special PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_special COMMAND test_event_special)
    add_executable(test_event_cop_car_being_stolen tests/test_event_cop_car_being_stolen.cpp)
    target_link_libraries(test_event_cop_car_being_stolen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_cop_car_being_stolen COMMAND test_event_cop_car_being_stolen)
    add_executable(test_event_vehicle_died tests/test_event_vehicle_died.cpp)
    target_link_libraries(test_event_vehicle_died PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_died COMMAND test_event_vehicle_died)
    add_executable(test_event_in_air tests/test_event_in_air.cpp)
    target_link_libraries(test_event_in_air PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_in_air COMMAND test_event_in_air)
    add_executable(test_event_vehicle_threat tests/test_event_vehicle_threat.cpp)
    target_link_libraries(test_event_vehicle_threat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_threat COMMAND test_event_vehicle_threat)
    add_executable(test_event_vehicle_to_steal tests/test_event_vehicle_to_steal.cpp)
    target_link_libraries(test_event_vehicle_to_steal PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_to_steal COMMAND test_event_vehicle_to_steal)
    add_executable(test_event_ped_to_flee tests/test_event_ped_to_flee.cpp)
    target_link_libraries(test_event_ped_to_flee PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_ped_to_flee COMMAND test_event_ped_to_flee)
    add_executable(test_event_ped_to_chase tests/test_event_ped_to_chase.cpp)
    target_link_libraries(test_event_ped_to_chase PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_ped_to_chase COMMAND test_event_ped_to_chase)
    add_executable(test_event_sexy_vehicle tests/test_event_sexy_vehicle.cpp)
    target_link_libraries(test_event_sexy_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_sexy_vehicle COMMAND test_event_sexy_vehicle)
    add_executable(test_event_chat_partner tests/test_event_chat_partner.cpp)
    target_link_libraries(test_event_chat_partner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_chat_partner COMMAND test_event_chat_partner)
    add_executable(test_event_revived tests/test_event_revived.cpp)
    target_link_libraries(test_event_revived PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_revived COMMAND test_event_revived)
    add_executable(test_task_simple_run_timed_anim tests/test_task_simple_run_timed_anim.cpp)
    target_link_libraries(test_task_simple_run_timed_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_run_timed_anim COMMAND test_task_simple_run_timed_anim)
    add_executable(test_event_leader_entered_car_as_driver tests/test_event_leader_entered_car_as_driver.cpp)
    target_link_libraries(test_event_leader_entered_car_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_leader_entered_car_as_driver COMMAND test_event_leader_entered_car_as_driver)
    add_executable(test_pickup tests/test_pickup.cpp)
    target_link_libraries(test_pickup PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pickup COMMAND test_pickup)
    add_executable(test_event_acquaintance_ped tests/test_event_acquaintance_ped.cpp)
    target_link_libraries(test_event_acquaintance_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_acquaintance_ped COMMAND test_event_acquaintance_ped)
    add_executable(test_pp_tri_plant_buffer tests/test_pp_tri_plant_buffer.cpp)
    target_link_libraries(test_pp_tri_plant_buffer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pp_tri_plant_buffer COMMAND test_pp_tri_plant_buffer)
    add_executable(test_widget_wager tests/test_widget_wager.cpp)
    target_link_libraries(test_widget_wager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_wager COMMAND test_widget_wager)
    add_executable(test_widget_thumb_circle tests/test_widget_thumb_circle.cpp)
    target_link_libraries(test_widget_thumb_circle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_thumb_circle COMMAND test_widget_thumb_circle)
    add_executable(test_widget_region_steer tests/test_widget_region_steer.cpp)
    target_link_libraries(test_widget_region_steer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_steer COMMAND test_widget_region_steer)
    add_executable(test_widget_region_sprint tests/test_widget_region_sprint.cpp)
    target_link_libraries(test_widget_region_sprint PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_sprint COMMAND test_widget_region_sprint)
    add_executable(test_widget_region tests/test_widget_region.cpp)
    target_link_libraries(test_widget_region PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region COMMAND test_widget_region)
    add_executable(test_widget_list_shop tests/test_widget_list_shop.cpp)
    target_link_libraries(test_widget_list_shop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_list_shop COMMAND test_widget_list_shop)
    add_executable(test_coronas tests/test_coronas.cpp)
    target_link_libraries(test_coronas PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_coronas COMMAND test_coronas)
    add_executable(test_water_creature_manager tests/test_water_creature_manager.cpp)
    target_link_libraries(test_water_creature_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_water_creature_manager COMMAND test_water_creature_manager)
    add_executable(test_task_complex_follow_leader_any_means tests/test_task_complex_follow_leader_any_means.cpp)
    target_link_libraries(test_task_complex_follow_leader_any_means PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_leader_any_means COMMAND test_task_complex_follow_leader_any_means)
    add_executable(test_task_simple_put_down_entity tests/test_task_simple_put_down_entity.cpp)
    target_link_libraries(test_task_simple_put_down_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_put_down_entity COMMAND test_task_simple_put_down_entity)
    add_executable(test_task_simple_arrest_ped tests/test_task_simple_arrest_ped.cpp)
    target_link_libraries(test_task_simple_arrest_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_arrest_ped COMMAND test_task_simple_arrest_ped)
    add_executable(test_task_complex_wait_for_ped tests/test_task_complex_wait_for_ped.cpp)
    target_link_libraries(test_task_complex_wait_for_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wait_for_ped COMMAND test_task_complex_wait_for_ped)
    add_executable(test_task_interior_use_info tests/test_task_interior_use_info.cpp)
    target_link_libraries(test_task_interior_use_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_use_info COMMAND test_task_interior_use_info)
    add_executable(test_task_interior_be_in_office tests/test_task_interior_be_in_office.cpp)
    target_link_libraries(test_task_interior_be_in_office PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_be_in_office COMMAND test_task_interior_be_in_office)
    add_executable(test_task_interior_be_in_house tests/test_task_interior_be_in_house.cpp)
    target_link_libraries(test_task_interior_be_in_house PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_be_in_house COMMAND test_task_interior_be_in_house)
    add_executable(test_task_complex_investigate_disturbance tests/test_task_complex_investigate_disturbance.cpp)
    target_link_libraries(test_task_complex_investigate_disturbance PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_investigate_disturbance COMMAND test_task_complex_investigate_disturbance)
    add_executable(test_task_simple_slide_to_coord tests/test_task_simple_slide_to_coord.cpp)
    target_link_libraries(test_task_simple_slide_to_coord PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_slide_to_coord COMMAND test_task_simple_slide_to_coord)
    add_executable(test_task_complex_go_to_attractor tests/test_task_complex_go_to_attractor.cpp)
    target_link_libraries(test_task_complex_go_to_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_attractor COMMAND test_task_complex_go_to_attractor)
    add_executable(test_task_complex_wander_standard tests/test_task_complex_wander_standard.cpp)
    target_link_libraries(test_task_complex_wander_standard PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_standard COMMAND test_task_complex_wander_standard)
    add_executable(test_task_complex_enter_any_car_as_driver tests/test_task_complex_enter_any_car_as_driver.cpp)
    target_link_libraries(test_task_complex_enter_any_car_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_any_car_as_driver COMMAND test_task_complex_enter_any_car_as_driver)
    add_executable(test_task_complex_flee_shooting tests/test_task_complex_flee_shooting.cpp)
    target_link_libraries(test_task_complex_flee_shooting PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_flee_shooting COMMAND test_task_complex_flee_shooting)
    add_executable(test_task_complex_flee_entity tests/test_task_complex_flee_entity.cpp)
    target_link_libraries(test_task_complex_flee_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_flee_entity COMMAND test_task_complex_flee_entity)
    add_executable(test_task_complex_use_water_cannon tests/test_task_complex_use_water_cannon.cpp)
    target_link_libraries(test_task_complex_use_water_cannon PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_water_cannon COMMAND test_task_complex_use_water_cannon)
    add_executable(test_task_complex_drive_fire_truck tests/test_task_complex_drive_fire_truck.cpp)
    target_link_libraries(test_task_complex_drive_fire_truck PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_drive_fire_truck COMMAND test_task_complex_drive_fire_truck)
    add_executable(test_task_simple_bike_jacked tests/test_task_simple_bike_jacked.cpp)
    target_link_libraries(test_task_simple_bike_jacked PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_bike_jacked COMMAND test_task_simple_bike_jacked)
    add_executable(test_task_complex_get_on_boat_seat tests/test_task_complex_get_on_boat_seat.cpp)
    target_link_libraries(test_task_complex_get_on_boat_seat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_get_on_boat_seat COMMAND test_task_complex_get_on_boat_seat)
    add_executable(test_task_complex_in_water tests/test_task_complex_in_water.cpp)
    target_link_libraries(test_task_complex_in_water PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_in_water COMMAND test_task_complex_in_water)
    add_executable(test_task_simple_ik_look_at tests/test_task_simple_ik_look_at.cpp)
    target_link_libraries(test_task_simple_ik_look_at PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_ik_look_at COMMAND test_task_simple_ik_look_at)
    add_executable(test_task_complex_wait_for_bus tests/test_task_complex_wait_for_bus.cpp)
    target_link_libraries(test_task_complex_wait_for_bus PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wait_for_bus COMMAND test_task_complex_wait_for_bus)
    add_executable(test_task_complex_wait_for_dry_weather tests/test_task_complex_wait_for_dry_weather.cpp)
    target_link_libraries(test_task_complex_wait_for_dry_weather PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wait_for_dry_weather COMMAND test_task_complex_wait_for_dry_weather)
    add_executable(test_task_complex_use_effect tests/test_task_complex_use_effect.cpp)
    target_link_libraries(test_task_complex_use_effect PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_effect COMMAND test_task_complex_use_effect)
    add_executable(test_task_complex_hit_response tests/test_task_complex_hit_response.cpp)
    target_link_libraries(test_task_complex_hit_response PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_hit_response COMMAND test_task_complex_hit_response)
    add_executable(test_task_simple_tired tests/test_task_simple_tired.cpp)
    target_link_libraries(test_task_simple_tired PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_tired COMMAND test_task_simple_tired)
    add_executable(test_task_simple_stealth_kill tests/test_task_simple_stealth_kill.cpp)
    target_link_libraries(test_task_simple_stealth_kill PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_stealth_kill COMMAND test_task_simple_stealth_kill)
    add_executable(test_task_complex_kill_all_threats tests/test_task_complex_kill_all_threats.cpp)
    target_link_libraries(test_task_complex_kill_all_threats PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_all_threats COMMAND test_task_complex_kill_all_threats)
    add_executable(test_task_simple_be_hit tests/test_task_simple_be_hit.cpp)
    target_link_libraries(test_task_simple_be_hit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_be_hit COMMAND test_task_simple_be_hit)
    add_executable(test_task_simple_be_hit_while_moving tests/test_task_simple_be_hit_while_moving.cpp)
    target_link_libraries(test_task_simple_be_hit_while_moving PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_be_hit_while_moving COMMAND test_task_simple_be_hit_while_moving)
    add_executable(test_task_simple_be_kicked_on_ground tests/test_task_simple_be_kicked_on_ground.cpp)
    target_link_libraries(test_task_simple_be_kicked_on_ground PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_be_kicked_on_ground COMMAND test_task_simple_be_kicked_on_ground)
    add_executable(test_attractor_scanner tests/test_attractor_scanner.cpp)
    target_link_libraries(test_attractor_scanner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_attractor_scanner COMMAND test_attractor_scanner)
    add_executable(test_ped_ik tests/test_ped_ik.cpp)
    target_link_libraries(test_ped_ik PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_ik COMMAND test_ped_ik)
    add_executable(test_task_complex_partner_chat tests/test_task_complex_partner_chat.cpp)
    target_link_libraries(test_task_complex_partner_chat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_partner_chat COMMAND test_task_complex_partner_chat)
    add_executable(test_task_simple_car_set_temp_action tests/test_task_simple_car_set_temp_action.cpp)
    target_link_libraries(test_task_simple_car_set_temp_action PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_set_temp_action COMMAND test_task_simple_car_set_temp_action)
    add_executable(test_task_complex_car_drive_wander tests/test_task_complex_car_drive_wander.cpp)
    target_link_libraries(test_task_complex_car_drive_wander PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_drive_wander COMMAND test_task_complex_car_drive_wander)
    add_executable(test_task_complex_drag_ped_from_car tests/test_task_complex_drag_ped_from_car.cpp)
    target_link_libraries(test_task_complex_drag_ped_from_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_drag_ped_from_car COMMAND test_task_complex_drag_ped_from_car)
    add_executable(test_task_simple_hurt_ped_with_car tests/test_task_simple_hurt_ped_with_car.cpp)
    target_link_libraries(test_task_simple_hurt_ped_with_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hurt_ped_with_car COMMAND test_task_simple_hurt_ped_with_car)
    add_executable(test_task_simple_run_named_anim tests/test_task_simple_run_named_anim.cpp)
    target_link_libraries(test_task_simple_run_named_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_run_named_anim COMMAND test_task_simple_run_named_anim)
    add_executable(test_task_simple_trigger_look_at tests/test_task_simple_trigger_look_at.cpp)
    target_link_libraries(test_task_simple_trigger_look_at PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_trigger_look_at COMMAND test_task_simple_trigger_look_at)
    add_executable(test_task_simple_dead tests/test_task_simple_dead.cpp)
    target_link_libraries(test_task_simple_dead PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_dead COMMAND test_task_simple_dead)
    add_executable(test_clothes tests/test_clothes.cpp)
    target_link_libraries(test_clothes PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clothes COMMAND test_clothes)
    add_executable(test_ropes tests/test_ropes.cpp)
    target_link_libraries(test_ropes PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ropes COMMAND test_ropes)
    add_executable(test_bugstar_interface tests/test_bugstar_interface.cpp)
    target_link_libraries(test_bugstar_interface PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bugstar_interface COMMAND test_bugstar_interface)
    add_executable(test_ae_cutscene_track_manager tests/test_ae_cutscene_track_manager.cpp)
    target_link_libraries(test_ae_cutscene_track_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_cutscene_track_manager COMMAND test_ae_cutscene_track_manager)
    add_executable(test_ae_audio_utility tests/test_ae_audio_utility.cpp)
    target_link_libraries(test_ae_audio_utility PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_audio_utility COMMAND test_ae_audio_utility)
    add_executable(test_event_area_codes tests/test_event_area_codes.cpp)
    target_link_libraries(test_event_area_codes PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_area_codes COMMAND test_event_area_codes)
    add_executable(test_event_fire_nearby tests/test_event_fire_nearby.cpp)
    target_link_libraries(test_event_fire_nearby PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_fire_nearby COMMAND test_event_fire_nearby)
    add_executable(test_event_vehicle_damage tests/test_event_vehicle_damage.cpp)
    target_link_libraries(test_event_vehicle_damage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_damage COMMAND test_event_vehicle_damage)
    add_executable(test_event_in_water tests/test_event_in_water.cpp)
    target_link_libraries(test_event_in_water PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_in_water COMMAND test_event_in_water)
    add_executable(test_event_hit_by_water_cannon tests/test_event_hit_by_water_cannon.cpp)
    target_link_libraries(test_event_hit_by_water_cannon PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_hit_by_water_cannon COMMAND test_event_hit_by_water_cannon)
    add_executable(test_event_seen_panicked_ped tests/test_event_seen_panicked_ped.cpp)
    target_link_libraries(test_event_seen_panicked_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_seen_panicked_ped COMMAND test_event_seen_panicked_ped)
    add_executable(test_event_vehicle_on_fire tests/test_event_vehicle_on_fire.cpp)
    target_link_libraries(test_event_vehicle_on_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_on_fire COMMAND test_event_vehicle_on_fire)
    add_executable(test_event_attractor tests/test_event_attractor.cpp)
    target_link_libraries(test_event_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_attractor COMMAND test_event_attractor)
    add_executable(test_event_sexy_ped tests/test_event_sexy_ped.cpp)
    target_link_libraries(test_event_sexy_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_sexy_ped COMMAND test_event_sexy_ped)
    add_executable(test_event_potential_walk_into_object tests/test_event_potential_walk_into_object.cpp)
    target_link_libraries(test_event_potential_walk_into_object PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_potential_walk_into_object COMMAND test_event_potential_walk_into_object)
    add_executable(test_event_potential_walk_into_vehicle tests/test_event_potential_walk_into_vehicle.cpp)
    target_link_libraries(test_event_potential_walk_into_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_potential_walk_into_vehicle COMMAND test_event_potential_walk_into_vehicle)
    add_executable(test_ped_damage_response_calculator tests/test_ped_damage_response_calculator.cpp)
    target_link_libraries(test_ped_damage_response_calculator PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_damage_response_calculator COMMAND test_ped_damage_response_calculator)
    add_executable(test_event_ped_collision_with_ped tests/test_event_ped_collision_with_ped.cpp)
    target_link_libraries(test_event_ped_collision_with_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_ped_collision_with_ped COMMAND test_event_ped_collision_with_ped)
    add_executable(test_event_vehicle_collision tests/test_event_vehicle_collision.cpp)
    target_link_libraries(test_event_vehicle_collision PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_collision COMMAND test_event_vehicle_collision)
    add_executable(test_event_gun_shot_whizzed_by tests/test_event_gun_shot_whizzed_by.cpp)
    target_link_libraries(test_event_gun_shot_whizzed_by PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_gun_shot_whizzed_by COMMAND test_event_gun_shot_whizzed_by)
    add_executable(test_restart tests/test_restart.cpp)
    target_link_libraries(test_restart PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_restart COMMAND test_restart)
    add_executable(test_task tests/test_task.cpp)
    target_link_libraries(test_task PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task COMMAND test_task)
    add_executable(test_entry_exit tests/test_entry_exit.cpp)
    target_link_libraries(test_entry_exit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entry_exit COMMAND test_entry_exit)
    add_executable(test_custom_building_renderer tests/test_custom_building_renderer.cpp)
    target_link_libraries(test_custom_building_renderer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_building_renderer COMMAND test_custom_building_renderer)
    add_executable(test_widget_region_steering_selection tests/test_widget_region_steering_selection.cpp)
    target_link_libraries(test_widget_region_steering_selection PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_steering_selection COMMAND test_widget_region_steering_selection)
    add_executable(test_widget_info_frame tests/test_widget_info_frame.cpp)
    target_link_libraries(test_widget_info_frame PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_info_frame COMMAND test_widget_info_frame)
    add_executable(test_audio_screen tests/test_audio_screen.cpp)
    target_link_libraries(test_audio_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_audio_screen COMMAND test_audio_screen)
    add_executable(test_render_queue tests/test_render_queue.cpp)
    target_link_libraries(test_render_queue PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_render_queue COMMAND test_render_queue)
    add_executable(test_projectile_info tests/test_projectile_info.cpp)
    target_link_libraries(test_projectile_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_projectile_info COMMAND test_projectile_info)
    add_executable(test_explosion tests/test_explosion.cpp)
    target_link_libraries(test_explosion PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_explosion COMMAND test_explosion)
    add_executable(test_real_time_shadow_manager tests/test_real_time_shadow_manager.cpp)
    target_link_libraries(test_real_time_shadow_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_real_time_shadow_manager COMMAND test_real_time_shadow_manager)
    add_executable(test_text tests/test_text.cpp)
    target_link_libraries(test_text PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_text COMMAND test_text)
    add_executable(test_task_complex_extinguish_fires tests/test_task_complex_extinguish_fires.cpp)
    target_link_libraries(test_task_complex_extinguish_fires PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_extinguish_fires COMMAND test_task_complex_extinguish_fires)
    add_executable(test_task_complex_react_to_gun_aimed_at tests/test_task_complex_react_to_gun_aimed_at.cpp)
    target_link_libraries(test_task_complex_react_to_gun_aimed_at PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_react_to_gun_aimed_at COMMAND test_task_complex_react_to_gun_aimed_at)
    add_executable(test_task_complex_follow_ped_footsteps tests/test_task_complex_follow_ped_footsteps.cpp)
    target_link_libraries(test_task_complex_follow_ped_footsteps PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_ped_footsteps COMMAND test_task_complex_follow_ped_footsteps)
    add_executable(test_task_simple_shake_fist tests/test_task_simple_shake_fist.cpp)
    target_link_libraries(test_task_simple_shake_fist PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_shake_fist COMMAND test_task_simple_shake_fist)
    add_executable(test_task_complex_cop_in_car tests/test_task_complex_cop_in_car.cpp)
    target_link_libraries(test_task_complex_cop_in_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_cop_in_car COMMAND test_task_complex_cop_in_car)
    add_executable(test_task_complex_arrest_ped tests/test_task_complex_arrest_ped.cpp)
    target_link_libraries(test_task_complex_arrest_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_arrest_ped COMMAND test_task_complex_arrest_ped)
    add_executable(test_task_complex_walk_alongside_ped tests/test_task_complex_walk_alongside_ped.cpp)
    target_link_libraries(test_task_complex_walk_alongside_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_walk_alongside_ped COMMAND test_task_complex_walk_alongside_ped)
    add_executable(test_task_complex_stuck_in_air tests/test_task_complex_stuck_in_air.cpp)
    target_link_libraries(test_task_complex_stuck_in_air PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_stuck_in_air COMMAND test_task_complex_stuck_in_air)
    add_executable(test_task_simple_fall tests/test_task_simple_fall.cpp)
    target_link_libraries(test_task_simple_fall PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_fall COMMAND test_task_simple_fall)
    add_executable(test_task_complex_get_up_and_stand_still tests/test_task_complex_get_up_and_stand_still.cpp)
    target_link_libraries(test_task_complex_get_up_and_stand_still PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_get_up_and_stand_still COMMAND test_task_complex_get_up_and_stand_still)
    add_executable(test_task_simple_get_up tests/test_task_simple_get_up.cpp)
    target_link_libraries(test_task_simple_get_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_get_up COMMAND test_task_simple_get_up)
    add_executable(test_task_interior_sit_at_desk tests/test_task_interior_sit_at_desk.cpp)
    target_link_libraries(test_task_interior_sit_at_desk PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_interior_sit_at_desk COMMAND test_task_interior_sit_at_desk)
    add_executable(test_task_complex_gang_join_respond tests/test_task_complex_gang_join_respond.cpp)
    target_link_libraries(test_task_complex_gang_join_respond PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_gang_join_respond COMMAND test_task_complex_gang_join_respond)
    add_executable(test_task_complex_pass_object tests/test_task_complex_pass_object.cpp)
    target_link_libraries(test_task_complex_pass_object PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_pass_object COMMAND test_task_complex_pass_object)
    add_executable(test_task_gang_hassle_vehicle tests/test_task_gang_hassle_vehicle.cpp)
    target_link_libraries(test_task_gang_hassle_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_gang_hassle_vehicle COMMAND test_task_gang_hassle_vehicle)
    add_executable(test_task_complex_extinguish_fire_on_foot tests/test_task_complex_extinguish_fire_on_foot.cpp)
    target_link_libraries(test_task_complex_extinguish_fire_on_foot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_extinguish_fire_on_foot COMMAND test_task_complex_extinguish_fire_on_foot)
    add_executable(test_task_complex_present_id_to_cop tests/test_task_complex_present_id_to_cop.cpp)
    target_link_libraries(test_task_complex_present_id_to_cop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_present_id_to_cop COMMAND test_task_complex_present_id_to_cop)
    add_executable(test_task_complex_move_back_and_jump tests/test_task_complex_move_back_and_jump.cpp)
    target_link_libraries(test_task_complex_move_back_and_jump PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_move_back_and_jump COMMAND test_task_complex_move_back_and_jump)
    add_executable(test_task_simple_evasive_dive tests/test_task_simple_evasive_dive.cpp)
    target_link_libraries(test_task_simple_evasive_dive PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_evasive_dive COMMAND test_task_simple_evasive_dive)
    add_executable(test_task_simple_hit_head tests/test_task_simple_hit_head.cpp)
    target_link_libraries(test_task_simple_hit_head PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hit_head COMMAND test_task_simple_hit_head)
    add_executable(test_task_complex_go_to_boat_steering_wheel tests/test_task_complex_go_to_boat_steering_wheel.cpp)
    target_link_libraries(test_task_complex_go_to_boat_steering_wheel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_boat_steering_wheel COMMAND test_task_complex_go_to_boat_steering_wheel)
    add_executable(test_task_complex_car_slow_be_dragged_out_and_stand_up tests/test_task_complex_car_slow_be_dragged_out_and_stand_up.cpp)
    target_link_libraries(test_task_complex_car_slow_be_dragged_out_and_stand_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_slow_be_dragged_out_and_stand_up COMMAND test_task_complex_car_slow_be_dragged_out_and_stand_up)
    add_executable(test_task_simple_car_wait_for_door_not_to_be_in_use tests/test_task_simple_car_wait_for_door_not_to_be_in_use.cpp)
    target_link_libraries(test_task_simple_car_wait_for_door_not_to_be_in_use PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_wait_for_door_not_to_be_in_use COMMAND test_task_simple_car_wait_for_door_not_to_be_in_use)
    add_executable(test_task_simple_car_shuffle tests/test_task_simple_car_shuffle.cpp)
    target_link_libraries(test_task_simple_car_shuffle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_shuffle COMMAND test_task_simple_car_shuffle)
    add_executable(test_task_simple_pick_up_bike tests/test_task_simple_pick_up_bike.cpp)
    target_link_libraries(test_task_simple_pick_up_bike PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_pick_up_bike COMMAND test_task_simple_pick_up_bike)
    add_executable(test_task_simple_car_open_locked_door_from_outside tests/test_task_simple_car_open_locked_door_from_outside.cpp)
    target_link_libraries(test_task_simple_car_open_locked_door_from_outside PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_open_locked_door_from_outside COMMAND test_task_simple_car_open_locked_door_from_outside)
    add_executable(test_task_complex_steal_car tests/test_task_complex_steal_car.cpp)
    target_link_libraries(test_task_complex_steal_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_steal_car COMMAND test_task_complex_steal_car)
    add_executable(test_task_complex_enter_boat_as_driver tests/test_task_complex_enter_boat_as_driver.cpp)
    target_link_libraries(test_task_complex_enter_boat_as_driver PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_boat_as_driver COMMAND test_task_complex_enter_boat_as_driver)
    add_executable(test_task_complex_use_scripted_brain tests/test_task_complex_use_scripted_brain.cpp)
    target_link_libraries(test_task_complex_use_scripted_brain PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_scripted_brain COMMAND test_task_complex_use_scripted_brain)
    add_executable(test_task_complex_use_goggles tests/test_task_complex_use_goggles.cpp)
    target_link_libraries(test_task_complex_use_goggles PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_goggles COMMAND test_task_complex_use_goggles)
    add_executable(test_task_complex_use_closest_free_scripted_attractor tests/test_task_complex_use_closest_free_scripted_attractor.cpp)
    target_link_libraries(test_task_complex_use_closest_free_scripted_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_closest_free_scripted_attractor COMMAND test_task_complex_use_closest_free_scripted_attractor)
    add_executable(test_task_simple_ik_chain tests/test_task_simple_ik_chain.cpp)
    target_link_libraries(test_task_simple_ik_chain PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_ik_chain COMMAND test_task_simple_ik_chain)
    add_executable(test_task_complex_hit_by_gun_response tests/test_task_complex_hit_by_gun_response.cpp)
    target_link_libraries(test_task_complex_hit_by_gun_response PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_hit_by_gun_response COMMAND test_task_complex_hit_by_gun_response)
    add_executable(test_task_simple_turn_180 tests/test_task_simple_turn_180.cpp)
    target_link_libraries(test_task_simple_turn_180 PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_turn_180 COMMAND test_task_simple_turn_180)
    add_executable(test_task_complex_observe_traffic_lights tests/test_task_complex_observe_traffic_lights.cpp)
    target_link_libraries(test_task_complex_observe_traffic_lights PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_observe_traffic_lights COMMAND test_task_complex_observe_traffic_lights)
    add_executable(test_task_simple_stand_up tests/test_task_simple_stand_up.cpp)
    target_link_libraries(test_task_simple_stand_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_stand_up COMMAND test_task_simple_stand_up)
    add_executable(test_task_simple_sit_down tests/test_task_simple_sit_down.cpp)
    target_link_libraries(test_task_simple_sit_down PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_sit_down COMMAND test_task_simple_sit_down)
    add_executable(test_task_complex_kill_ped_group_on_foot tests/test_task_complex_kill_ped_group_on_foot.cpp)
    target_link_libraries(test_task_complex_kill_ped_group_on_foot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_ped_group_on_foot COMMAND test_task_complex_kill_ped_group_on_foot)
    add_executable(test_task_complex_road_rage tests/test_task_complex_road_rage.cpp)
    target_link_libraries(test_task_complex_road_rage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_road_rage COMMAND test_task_complex_road_rage)
    add_executable(test_task_complex_react_to_attack tests/test_task_complex_react_to_attack.cpp)
    target_link_libraries(test_task_complex_react_to_attack PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_react_to_attack COMMAND test_task_complex_react_to_attack)
    add_executable(test_task_simple_throw_projectile tests/test_task_simple_throw_projectile.cpp)
    target_link_libraries(test_task_simple_throw_projectile PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_throw_projectile COMMAND test_task_simple_throw_projectile)
    add_executable(test_task_simple_gun_control tests/test_task_simple_gun_control.cpp)
    target_link_libraries(test_task_simple_gun_control PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_gun_control COMMAND test_task_simple_gun_control)
    add_executable(test_task_complex_seek_entity_aiming tests/test_task_complex_seek_entity_aiming.cpp)
    target_link_libraries(test_task_complex_seek_entity_aiming PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_seek_entity_aiming COMMAND test_task_complex_seek_entity_aiming)
    add_executable(test_task_complex_drive_point_route tests/test_task_complex_drive_point_route.cpp)
    target_link_libraries(test_task_complex_drive_point_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_drive_point_route COMMAND test_task_complex_drive_point_route)
    add_executable(test_task_simple_play_hand_signal_anim tests/test_task_simple_play_hand_signal_anim.cpp)
    target_link_libraries(test_task_simple_play_hand_signal_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_play_hand_signal_anim COMMAND test_task_simple_play_hand_signal_anim)
    add_executable(test_task_complex_go_pick_up_entity tests/test_task_complex_go_pick_up_entity.cpp)
    target_link_libraries(test_task_complex_go_pick_up_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_pick_up_entity COMMAND test_task_complex_go_pick_up_entity)
    add_executable(test_task_simple_facial tests/test_task_simple_facial.cpp)
    target_link_libraries(test_task_simple_facial PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_facial COMMAND test_task_simple_facial)
    add_executable(test_task_complex_in_air_and_land tests/test_task_complex_in_air_and_land.cpp)
    target_link_libraries(test_task_complex_in_air_and_land PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_in_air_and_land COMMAND test_task_complex_in_air_and_land)
    add_executable(test_handling_data_mgr tests/test_handling_data_mgr.cpp)
    target_link_libraries(test_handling_data_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_handling_data_mgr COMMAND test_handling_data_mgr)
    add_executable(test_ae_wave_decoder tests/test_ae_wave_decoder.cpp)
    target_link_libraries(test_ae_wave_decoder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_wave_decoder COMMAND test_ae_wave_decoder)
    add_executable(test_ae_ambience_track_manager tests/test_ae_ambience_track_manager.cpp)
    target_link_libraries(test_ae_ambience_track_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_ambience_track_manager COMMAND test_ae_ambience_track_manager)
    add_executable(test_event_danger tests/test_event_danger.cpp)
    target_link_libraries(test_event_danger PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_danger COMMAND test_event_danger)
    add_executable(test_event_got_knocked_over_by_car tests/test_event_got_knocked_over_by_car.cpp)
    target_link_libraries(test_event_got_knocked_over_by_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_got_knocked_over_by_car COMMAND test_event_got_knocked_over_by_car)
    add_executable(test_event_stuck_in_air tests/test_event_stuck_in_air.cpp)
    target_link_libraries(test_event_stuck_in_air PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_stuck_in_air COMMAND test_event_stuck_in_air)
    add_executable(test_event_ped_entered_my_vehicle tests/test_event_ped_entered_my_vehicle.cpp)
    target_link_libraries(test_event_ped_entered_my_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_ped_entered_my_vehicle COMMAND test_event_ped_entered_my_vehicle)
    add_executable(test_event_potential_walk_into_ped tests/test_event_potential_walk_into_ped.cpp)
    target_link_libraries(test_event_potential_walk_into_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_potential_walk_into_ped COMMAND test_event_potential_walk_into_ped)
    add_executable(test_event_potential_get_run_over tests/test_event_potential_get_run_over.cpp)
    target_link_libraries(test_event_potential_get_run_over PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_potential_get_run_over COMMAND test_event_potential_get_run_over)
    add_executable(test_event_dead_ped tests/test_event_dead_ped.cpp)
    target_link_libraries(test_event_dead_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_dead_ped COMMAND test_event_dead_ped)
    add_executable(test_event_death tests/test_event_death.cpp)
    target_link_libraries(test_event_death PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_death COMMAND test_event_death)
    add_executable(test_event_object_collision tests/test_event_object_collision.cpp)
    target_link_libraries(test_event_object_collision PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_object_collision COMMAND test_event_object_collision)
    add_executable(test_fx_system_bp tests/test_fx_system_bp.cpp)
    target_link_libraries(test_fx_system_bp PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_system_bp COMMAND test_fx_system_bp)
    add_executable(test_traffic_lights tests/test_traffic_lights.cpp)
    target_link_libraries(test_traffic_lights PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_traffic_lights COMMAND test_traffic_lights)
    add_executable(test_task_complex_wander_cop tests/test_task_complex_wander_cop.cpp)
    target_link_libraries(test_task_complex_wander_cop PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander_cop COMMAND test_task_complex_wander_cop)
    add_executable(test_streamed_scripts tests/test_streamed_scripts.cpp)
    target_link_libraries(test_streamed_scripts PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_streamed_scripts COMMAND test_streamed_scripts)
    add_executable(test_widget_region_touch_layout_selection tests/test_widget_region_touch_layout_selection.cpp)
    target_link_libraries(test_widget_region_touch_layout_selection PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_touch_layout_selection COMMAND test_widget_region_touch_layout_selection)
    add_executable(test_widget_button_animated tests/test_widget_button_animated.cpp)
    target_link_libraries(test_widget_button_animated PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button_animated COMMAND test_widget_button_animated)
    add_executable(test_widget_button tests/test_widget_button.cpp)
    target_link_libraries(test_widget_button PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_button COMMAND test_widget_button)
    add_executable(test_emu_shader tests/test_emu_shader.cpp)
    target_link_libraries(test_emu_shader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_emu_shader COMMAND test_emu_shader)
    add_executable(test_weapon_effects tests/test_weapon_effects.cpp)
    target_link_libraries(test_weapon_effects PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_weapon_effects COMMAND test_weapon_effects)
    add_executable(test_real_time_shadow tests/test_real_time_shadow.cpp)
    target_link_libraries(test_real_time_shadow PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_real_time_shadow COMMAND test_real_time_shadow)
    add_executable(test_task_complex_investigate_dead_ped tests/test_task_complex_investigate_dead_ped.cpp)
    target_link_libraries(test_task_complex_investigate_dead_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_investigate_dead_ped COMMAND test_task_complex_investigate_dead_ped)
    add_executable(test_task_complex_follow_leader_in_formation tests/test_task_complex_follow_leader_in_formation.cpp)
    target_link_libraries(test_task_complex_follow_leader_in_formation PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_leader_in_formation COMMAND test_task_complex_follow_leader_in_formation)
    add_executable(test_task_complex_be_in_couple tests/test_task_complex_be_in_couple.cpp)
    target_link_libraries(test_task_complex_be_in_couple PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_be_in_couple COMMAND test_task_complex_be_in_couple)
    add_executable(test_task_complex_jump tests/test_task_complex_jump.cpp)
    target_link_libraries(test_task_complex_jump PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_jump COMMAND test_task_complex_jump)
    add_executable(test_task_simple_land tests/test_task_simple_land.cpp)
    target_link_libraries(test_task_simple_land PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_land COMMAND test_task_simple_land)
    add_executable(test_task_complex_goto_door_and_open tests/test_task_complex_goto_door_and_open.cpp)
    target_link_libraries(test_task_complex_goto_door_and_open PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_goto_door_and_open COMMAND test_task_complex_goto_door_and_open)
    add_executable(test_task_go_to_vehicle_and_lean tests/test_task_go_to_vehicle_and_lean.cpp)
    target_link_libraries(test_task_go_to_vehicle_and_lean PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_go_to_vehicle_and_lean COMMAND test_task_go_to_vehicle_and_lean)
    add_executable(test_task_complex_gang_follower tests/test_task_complex_gang_follower.cpp)
    target_link_libraries(test_task_complex_gang_follower PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_gang_follower COMMAND test_task_complex_gang_follower)
    add_executable(test_task_simple_car_fall_out tests/test_task_simple_car_fall_out.cpp)
    target_link_libraries(test_task_simple_car_fall_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_fall_out COMMAND test_task_simple_car_fall_out)
    add_executable(test_task_simple_car_slow_be_dragged_out tests/test_task_simple_car_slow_be_dragged_out.cpp)
    target_link_libraries(test_task_simple_car_slow_be_dragged_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_slow_be_dragged_out COMMAND test_task_simple_car_slow_be_dragged_out)
    add_executable(test_task_simple_car_slow_drag_ped_out tests/test_task_simple_car_slow_drag_ped_out.cpp)
    target_link_libraries(test_task_simple_car_slow_drag_ped_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_slow_drag_ped_out COMMAND test_task_simple_car_slow_drag_ped_out)
    add_executable(test_task_simple_car_jump_out tests/test_task_simple_car_jump_out.cpp)
    target_link_libraries(test_task_simple_car_jump_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_jump_out COMMAND test_task_simple_car_jump_out)
    add_executable(test_task_simple_car_get_out tests/test_task_simple_car_get_out.cpp)
    target_link_libraries(test_task_simple_car_get_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_get_out COMMAND test_task_simple_car_get_out)
    add_executable(test_task_simple_car_get_in tests/test_task_simple_car_get_in.cpp)
    target_link_libraries(test_task_simple_car_get_in PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_get_in COMMAND test_task_simple_car_get_in)
    add_executable(test_task_simple_car_close_door_from_outside tests/test_task_simple_car_close_door_from_outside.cpp)
    target_link_libraries(test_task_simple_car_close_door_from_outside PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_close_door_from_outside COMMAND test_task_simple_car_close_door_from_outside)
    add_executable(test_task_simple_car_close_door_from_inside tests/test_task_simple_car_close_door_from_inside.cpp)
    target_link_libraries(test_task_simple_car_close_door_from_inside PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_close_door_from_inside COMMAND test_task_simple_car_close_door_from_inside)
    add_executable(test_task_simple_car_open_door_from_outside tests/test_task_simple_car_open_door_from_outside.cpp)
    target_link_libraries(test_task_simple_car_open_door_from_outside PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_open_door_from_outside COMMAND test_task_simple_car_open_door_from_outside)
    add_executable(test_task_simple_car_align tests/test_task_simple_car_align.cpp)
    target_link_libraries(test_task_simple_car_align PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_align COMMAND test_task_simple_car_align)
    add_executable(test_task_complex_enter_car_as_driver_timed tests/test_task_complex_enter_car_as_driver_timed.cpp)
    target_link_libraries(test_task_complex_enter_car_as_driver_timed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_car_as_driver_timed COMMAND test_task_complex_enter_car_as_driver_timed)
    add_executable(test_task_complex_on_fire tests/test_task_complex_on_fire.cpp)
    target_link_libraries(test_task_complex_on_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_on_fire COMMAND test_task_complex_on_fire)
    add_executable(test_task_complex_destroy_car_armed tests/test_task_complex_destroy_car_armed.cpp)
    target_link_libraries(test_task_complex_destroy_car_armed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_destroy_car_armed COMMAND test_task_complex_destroy_car_armed)
    add_executable(test_task_complex_destroy_car_melee tests/test_task_complex_destroy_car_melee.cpp)
    target_link_libraries(test_task_complex_destroy_car_melee PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_destroy_car_melee COMMAND test_task_complex_destroy_car_melee)
    add_executable(test_task_complex_kill_ped_on_foot_melee tests/test_task_complex_kill_ped_on_foot_melee.cpp)
    target_link_libraries(test_task_complex_kill_ped_on_foot_melee PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_ped_on_foot_melee COMMAND test_task_complex_kill_ped_on_foot_melee)
    add_executable(test_task_complex_flee_any_means tests/test_task_complex_flee_any_means.cpp)
    target_link_libraries(test_task_complex_flee_any_means PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_flee_any_means COMMAND test_task_complex_flee_any_means)
    add_executable(test_task_complex_go_to_point_aiming tests/test_task_complex_go_to_point_aiming.cpp)
    target_link_libraries(test_task_complex_go_to_point_aiming PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_aiming COMMAND test_task_complex_go_to_point_aiming)
    add_executable(test_task_complex_smart_flee_entity tests/test_task_complex_smart_flee_entity.cpp)
    target_link_libraries(test_task_complex_smart_flee_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_smart_flee_entity COMMAND test_task_complex_smart_flee_entity)
    add_executable(test_task_complex_go_to_point_and_stand_still_and_achieve_heading tests/test_task_complex_go_to_point_and_stand_still_and_achieve_heading.cpp)
    target_link_libraries(test_task_complex_go_to_point_and_stand_still_and_achieve_heading PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_and_stand_still_and_achieve_heading COMMAND test_task_complex_go_to_point_and_stand_still_and_achieve_heading)
    add_executable(test_task_simple_achieve_heading tests/test_task_simple_achieve_heading.cpp)
    target_link_libraries(test_task_simple_achieve_heading PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_achieve_heading COMMAND test_task_simple_achieve_heading)
    add_executable(test_task_complex_enter_car_as_passenger_wait tests/test_task_complex_enter_car_as_passenger_wait.cpp)
    target_link_libraries(test_task_complex_enter_car_as_passenger_wait PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_car_as_passenger_wait COMMAND test_task_complex_enter_car_as_passenger_wait)
    add_executable(test_task_complex_leave_boat tests/test_task_complex_leave_boat.cpp)
    target_link_libraries(test_task_complex_leave_boat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_boat COMMAND test_task_complex_leave_boat)
    add_executable(test_task_complex_leave_car_and_wander tests/test_task_complex_leave_car_and_wander.cpp)
    target_link_libraries(test_task_complex_leave_car_and_wander PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_car_and_wander COMMAND test_task_complex_leave_car_and_wander)
    add_executable(test_task_complex_leave_car_and_flee tests/test_task_complex_leave_car_and_flee.cpp)
    target_link_libraries(test_task_complex_leave_car_and_flee PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_car_and_flee COMMAND test_task_complex_leave_car_and_flee)
    add_executable(test_task_complex_wait_for_backup tests/test_task_complex_wait_for_backup.cpp)
    target_link_libraries(test_task_complex_wait_for_backup PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wait_for_backup COMMAND test_task_complex_wait_for_backup)
    add_executable(test_task_complex_walk_round_fire tests/test_task_complex_walk_round_fire.cpp)
    target_link_libraries(test_task_complex_walk_round_fire PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_walk_round_fire COMMAND test_task_complex_walk_round_fire)
    add_executable(test_task_simple_kill_ped_with_car tests/test_task_simple_kill_ped_with_car.cpp)
    target_link_libraries(test_task_simple_kill_ped_with_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_kill_ped_with_car COMMAND test_task_simple_kill_ped_with_car)
    add_executable(test_task_simple_evasive_step tests/test_task_simple_evasive_step.cpp)
    target_link_libraries(test_task_simple_evasive_step PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_evasive_step COMMAND test_task_simple_evasive_step)
    add_executable(test_task_simple_choking tests/test_task_simple_choking.cpp)
    target_link_libraries(test_task_simple_choking PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_choking COMMAND test_task_simple_choking)
    add_executable(test_task_simple_in_air tests/test_task_simple_in_air.cpp)
    target_link_libraries(test_task_simple_in_air PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_in_air COMMAND test_task_simple_in_air)
    add_executable(test_task_simple_sit_idle tests/test_task_simple_sit_idle.cpp)
    target_link_libraries(test_task_simple_sit_idle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_sit_idle COMMAND test_task_simple_sit_idle)
    add_executable(test_task_complex_use_sequence tests/test_task_complex_use_sequence.cpp)
    target_link_libraries(test_task_complex_use_sequence PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_sequence COMMAND test_task_complex_use_sequence)
    add_executable(test_ped_type tests/test_ped_type.cpp)
    target_link_libraries(test_ped_type PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_type COMMAND test_ped_type)
    add_executable(test_directory tests/test_directory.cpp)
    target_link_libraries(test_directory PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_directory COMMAND test_directory)
    add_executable(test_ae_pedless_speech_audio_entity tests/test_ae_pedless_speech_audio_entity.cpp)
    target_link_libraries(test_ae_pedless_speech_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_pedless_speech_audio_entity COMMAND test_ae_pedless_speech_audio_entity)
    add_executable(test_event_script_command tests/test_event_script_command.cpp)
    target_link_libraries(test_event_script_command PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_script_command COMMAND test_event_script_command)
    add_executable(test_event_vehicle_hit_and_run tests/test_event_vehicle_hit_and_run.cpp)
    target_link_libraries(test_event_vehicle_hit_and_run PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_vehicle_hit_and_run COMMAND test_event_vehicle_hit_and_run)
    add_executable(test_event_group_event tests/test_event_group_event.cpp)
    target_link_libraries(test_event_group_event PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_group_event COMMAND test_event_group_event)
    add_executable(test_event_dragged_out_car tests/test_event_dragged_out_car.cpp)
    target_link_libraries(test_event_dragged_out_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_dragged_out_car COMMAND test_event_dragged_out_car)
    add_executable(test_decision_maker_types tests/test_decision_maker_types.cpp)
    target_link_libraries(test_decision_maker_types PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_decision_maker_types COMMAND test_decision_maker_types)
    add_executable(test_onscreen_timer tests/test_onscreen_timer.cpp)
    target_link_libraries(test_onscreen_timer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_onscreen_timer COMMAND test_onscreen_timer)
    add_executable(test_m_blur tests/test_m_blur.cpp)
    target_link_libraries(test_m_blur PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_m_blur COMMAND test_m_blur)
    add_executable(test_widget_slider tests/test_widget_slider.cpp)
    target_link_libraries(test_widget_slider PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_slider COMMAND test_widget_slider)
    add_executable(test_widget_region_move tests/test_widget_region_move.cpp)
    target_link_libraries(test_widget_region_move PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_move COMMAND test_widget_region_move)
    add_executable(test_flow_screen tests/test_flow_screen.cpp)
    target_link_libraries(test_flow_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_flow_screen COMMAND test_flow_screen)
    add_executable(test_es2_shader tests/test_es2_shader.cpp)
    target_link_libraries(test_es2_shader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_es2_shader COMMAND test_es2_shader)
    add_executable(test_task_complex_facial tests/test_task_complex_facial.cpp)
    target_link_libraries(test_task_complex_facial PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_facial COMMAND test_task_complex_facial)
    add_executable(test_task_complex_kill_criminal tests/test_task_complex_kill_criminal.cpp)
    target_link_libraries(test_task_complex_kill_criminal PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_criminal COMMAND test_task_complex_kill_criminal)
    add_executable(test_task_simple_jump tests/test_task_simple_jump.cpp)
    target_link_libraries(test_task_simple_jump PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_jump COMMAND test_task_simple_jump)
    add_executable(test_task_simple_go_to_point_fine tests/test_task_simple_go_to_point_fine.cpp)
    target_link_libraries(test_task_simple_go_to_point_fine PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_go_to_point_fine COMMAND test_task_simple_go_to_point_fine)
    add_executable(test_task_complex_flee_point tests/test_task_complex_flee_point.cpp)
    target_link_libraries(test_task_complex_flee_point PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_flee_point COMMAND test_task_complex_flee_point)
    add_executable(test_task_complex_shuffle_seats tests/test_task_complex_shuffle_seats.cpp)
    target_link_libraries(test_task_complex_shuffle_seats PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_shuffle_seats COMMAND test_task_complex_shuffle_seats)
    add_executable(test_task_complex_leave_car_as_passenger_wait tests/test_task_complex_leave_car_as_passenger_wait.cpp)
    target_link_libraries(test_task_complex_leave_car_as_passenger_wait PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_car_as_passenger_wait COMMAND test_task_complex_leave_car_as_passenger_wait)
    add_executable(test_task_complex_use_mobile_phone tests/test_task_complex_use_mobile_phone.cpp)
    target_link_libraries(test_task_complex_use_mobile_phone PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_mobile_phone COMMAND test_task_complex_use_mobile_phone)
    add_executable(test_task_simple_ik_manager tests/test_task_simple_ik_manager.cpp)
    target_link_libraries(test_task_simple_ik_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_ik_manager COMMAND test_task_simple_ik_manager)
    add_executable(test_task_complex_use_paired_attractor tests/test_task_complex_use_paired_attractor.cpp)
    target_link_libraries(test_task_complex_use_paired_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_paired_attractor COMMAND test_task_complex_use_paired_attractor)
    add_executable(test_task_complex_sunbathe tests/test_task_complex_sunbathe.cpp)
    target_link_libraries(test_task_complex_sunbathe PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_sunbathe COMMAND test_task_complex_sunbathe)
    add_executable(test_task_complex_die_in_car tests/test_task_complex_die_in_car.cpp)
    target_link_libraries(test_task_complex_die_in_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_die_in_car COMMAND test_task_complex_die_in_car)
    add_executable(test_task_complex_seek_cover_until_target_dead tests/test_task_complex_seek_cover_until_target_dead.cpp)
    target_link_libraries(test_task_complex_seek_cover_until_target_dead PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_seek_cover_until_target_dead COMMAND test_task_complex_seek_cover_until_target_dead)
    add_executable(test_task_complex_kill_ped_on_foot_armed tests/test_task_complex_kill_ped_on_foot_armed.cpp)
    target_link_libraries(test_task_complex_kill_ped_on_foot_armed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_ped_on_foot_armed COMMAND test_task_complex_kill_ped_on_foot_armed)
    add_executable(test_ped_group tests/test_ped_group.cpp)
    target_link_libraries(test_ped_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group COMMAND test_ped_group)
    add_executable(test_task_complex_destroy_car tests/test_task_complex_destroy_car.cpp)
    target_link_libraries(test_task_complex_destroy_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_destroy_car COMMAND test_task_complex_destroy_car)
    add_executable(test_task_complex_go_to_point_and_stand_still tests/test_task_complex_go_to_point_and_stand_still.cpp)
    target_link_libraries(test_task_complex_go_to_point_and_stand_still PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_and_stand_still COMMAND test_task_complex_go_to_point_and_stand_still)
    add_executable(test_task_complex_enter_car_as_passenger_timed tests/test_task_complex_enter_car_as_passenger_timed.cpp)
    target_link_libraries(test_task_complex_enter_car_as_passenger_timed PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_car_as_passenger_timed COMMAND test_task_complex_enter_car_as_passenger_timed)
    add_executable(test_task_complex_drive_to_point tests/test_task_complex_drive_to_point.cpp)
    target_link_libraries(test_task_complex_drive_to_point PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_drive_to_point COMMAND test_task_complex_drive_to_point)
    add_executable(test_task_complex_scream_in_car_then_leave tests/test_task_complex_scream_in_car_then_leave.cpp)
    target_link_libraries(test_task_complex_scream_in_car_then_leave PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_scream_in_car_then_leave COMMAND test_task_complex_scream_in_car_then_leave)
    add_executable(test_task_complex_evasive_cower tests/test_task_complex_evasive_cower.cpp)
    target_link_libraries(test_task_complex_evasive_cower PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_evasive_cower COMMAND test_task_complex_evasive_cower)
    add_executable(test_task_complex_evasive_step tests/test_task_complex_evasive_step.cpp)
    target_link_libraries(test_task_complex_evasive_step PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_evasive_step COMMAND test_task_complex_evasive_step)
    add_executable(test_task_complex_fall_to_death tests/test_task_complex_fall_to_death.cpp)
    target_link_libraries(test_task_complex_fall_to_death PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_fall_to_death COMMAND test_task_complex_fall_to_death)
    add_executable(test_task_complex_cross_road_look_and_achieve_heading tests/test_task_complex_cross_road_look_and_achieve_heading.cpp)
    target_link_libraries(test_task_complex_cross_road_look_and_achieve_heading PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_cross_road_look_and_achieve_heading COMMAND test_task_complex_cross_road_look_and_achieve_heading)
    add_executable(test_task_complex_observe_traffic_lights_and_achieve_heading tests/test_task_complex_observe_traffic_lights_and_achieve_heading.cpp)
    target_link_libraries(test_task_complex_observe_traffic_lights_and_achieve_heading PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_observe_traffic_lights_and_achieve_heading COMMAND test_task_complex_observe_traffic_lights_and_achieve_heading)
    add_executable(test_task_complex_sit_down_then_idle_then_stand_up tests/test_task_complex_sit_down_then_idle_then_stand_up.cpp)
    target_link_libraries(test_task_complex_sit_down_then_idle_then_stand_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_sit_down_then_idle_then_stand_up COMMAND test_task_complex_sit_down_then_idle_then_stand_up)
    add_executable(test_task_complex_die tests/test_task_complex_die.cpp)
    target_link_libraries(test_task_complex_die PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_die COMMAND test_task_complex_die)
    add_executable(test_task_simple_give_cpr tests/test_task_simple_give_cpr.cpp)
    target_link_libraries(test_task_simple_give_cpr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_give_cpr COMMAND test_task_simple_give_cpr)
    add_executable(test_task_complex_treat_accident tests/test_task_complex_treat_accident.cpp)
    target_link_libraries(test_task_complex_treat_accident PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_treat_accident COMMAND test_task_complex_treat_accident)
    add_executable(test_ped_groups tests/test_ped_groups.cpp)
    target_link_libraries(test_ped_groups PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_groups COMMAND test_ped_groups)
    add_executable(test_network_pc tests/test_network_pc.cpp)
    target_link_libraries(test_network_pc PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_network_pc COMMAND test_network_pc)
    add_executable(test_ae_static_channel tests/test_ae_static_channel.cpp)
    target_link_libraries(test_ae_static_channel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_static_channel COMMAND test_ae_static_channel)
    add_executable(test_ae_smooth_fade_thread tests/test_ae_smooth_fade_thread.cpp)
    target_link_libraries(test_ae_smooth_fade_thread PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_smooth_fade_thread COMMAND test_ae_smooth_fade_thread)
    add_executable(test_event_building_collision tests/test_event_building_collision.cpp)
    target_link_libraries(test_event_building_collision PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_building_collision COMMAND test_event_building_collision)
    add_executable(test_phone_info tests/test_phone_info.cpp)
    target_link_libraries(test_phone_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_phone_info COMMAND test_phone_info)
    add_executable(test_event_editable_response tests/test_event_editable_response.cpp)
    target_link_libraries(test_event_editable_response PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_editable_response COMMAND test_event_editable_response)
    add_executable(test_car_fx_renderer tests/test_car_fx_renderer.cpp)
    target_link_libraries(test_car_fx_renderer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_car_fx_renderer COMMAND test_car_fx_renderer)
    add_executable(test_widget_region_look tests/test_widget_region_look.cpp)
    target_link_libraries(test_widget_region_look PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_region_look COMMAND test_widget_region_look)
    add_executable(test_ae_mp3_decoder tests/test_ae_mp3_decoder.cpp)
    target_link_libraries(test_ae_mp3_decoder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_mp3_decoder COMMAND test_ae_mp3_decoder)
    add_executable(test_rq_texture tests/test_rq_texture.cpp)
    target_link_libraries(test_rq_texture PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rq_texture COMMAND test_rq_texture)
    add_executable(test_weather tests/test_weather.cpp)
    target_link_libraries(test_weather PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_weather COMMAND test_weather)
    add_executable(test_monster_truck tests/test_monster_truck.cpp)
    target_link_libraries(test_monster_truck PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_monster_truck COMMAND test_monster_truck)
    add_executable(test_task_complex_partner tests/test_task_complex_partner.cpp)
    target_link_libraries(test_task_complex_partner PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_partner COMMAND test_task_complex_partner)
    add_executable(test_task_complex_prostitute_solicit tests/test_task_complex_prostitute_solicit.cpp)
    target_link_libraries(test_task_complex_prostitute_solicit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_prostitute_solicit COMMAND test_task_complex_prostitute_solicit)
    add_executable(test_task_complex_track_entity tests/test_task_complex_track_entity.cpp)
    target_link_libraries(test_task_complex_track_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_track_entity COMMAND test_task_complex_track_entity)
    add_executable(test_task_complex_smart_flee_point tests/test_task_complex_smart_flee_point.cpp)
    target_link_libraries(test_task_complex_smart_flee_point PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_smart_flee_point COMMAND test_task_complex_smart_flee_point)
    add_executable(test_task_complex_car_slow_be_dragged_out tests/test_task_complex_car_slow_be_dragged_out.cpp)
    target_link_libraries(test_task_complex_car_slow_be_dragged_out PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_slow_be_dragged_out COMMAND test_task_complex_car_slow_be_dragged_out)
    add_executable(test_task_simple_die tests/test_task_simple_die.cpp)
    target_link_libraries(test_task_simple_die PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_die COMMAND test_task_simple_die)
    add_executable(test_ped_debug_visualiser tests/test_ped_debug_visualiser.cpp)
    target_link_libraries(test_ped_debug_visualiser PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_debug_visualiser COMMAND test_ped_debug_visualiser)
    add_executable(test_task_complex_kill_ped_on_foot tests/test_task_complex_kill_ped_on_foot.cpp)
    target_link_libraries(test_task_complex_kill_ped_on_foot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_kill_ped_on_foot COMMAND test_task_complex_kill_ped_on_foot)
    add_executable(test_task_complex_turn_to_face_entity_or_coord tests/test_task_complex_turn_to_face_entity_or_coord.cpp)
    target_link_libraries(test_task_complex_turn_to_face_entity_or_coord PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_turn_to_face_entity_or_coord COMMAND test_task_complex_turn_to_face_entity_or_coord)
    add_executable(test_task_complex_go_to_point_any_means tests/test_task_complex_go_to_point_any_means.cpp)
    target_link_libraries(test_task_complex_go_to_point_any_means PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_point_any_means COMMAND test_task_complex_go_to_point_any_means)
    add_executable(test_task_complex_walk_round_object tests/test_task_complex_walk_round_object.cpp)
    target_link_libraries(test_task_complex_walk_round_object PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_walk_round_object COMMAND test_task_complex_walk_round_object)
    add_executable(test_task_complex_evasive_dive_and_get_up tests/test_task_complex_evasive_dive_and_get_up.cpp)
    target_link_libraries(test_task_complex_evasive_dive_and_get_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_evasive_dive_and_get_up COMMAND test_task_complex_evasive_dive_and_get_up)
    add_executable(test_task_complex_play_hand_signal_anim tests/test_task_complex_play_hand_signal_anim.cpp)
    target_link_libraries(test_task_complex_play_hand_signal_anim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_play_hand_signal_anim COMMAND test_task_complex_play_hand_signal_anim)
    add_executable(test_task_complex_be_in_group tests/test_task_complex_be_in_group.cpp)
    target_link_libraries(test_task_complex_be_in_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_be_in_group COMMAND test_task_complex_be_in_group)
    add_executable(test_oct_tree tests/test_oct_tree.cpp)
    target_link_libraries(test_oct_tree PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_oct_tree COMMAND test_oct_tree)
    add_executable(test_ae_twin_loop_sound_entity tests/test_ae_twin_loop_sound_entity.cpp)
    target_link_libraries(test_ae_twin_loop_sound_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_twin_loop_sound_entity COMMAND test_ae_twin_loop_sound_entity)
    add_executable(test_ae_sound_manager tests/test_ae_sound_manager.cpp)
    target_link_libraries(test_ae_sound_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_sound_manager COMMAND test_ae_sound_manager)
    add_executable(test_ae_audio_channel tests/test_ae_audio_channel.cpp)
    target_link_libraries(test_ae_audio_channel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_audio_channel COMMAND test_ae_audio_channel)
    add_executable(test_event_gun_aimed_at tests/test_event_gun_aimed_at.cpp)
    target_link_libraries(test_event_gun_aimed_at PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_gun_aimed_at COMMAND test_event_gun_aimed_at)
    add_executable(test_fx_emitter tests/test_fx_emitter.cpp)
    target_link_libraries(test_fx_emitter PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_emitter COMMAND test_fx_emitter)
    add_executable(test_adjustable_hud tests/test_adjustable_hud.cpp)
    target_link_libraries(test_adjustable_hud PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_adjustable_hud COMMAND test_adjustable_hud)
    add_executable(test_grass_renderer tests/test_grass_renderer.cpp)
    target_link_libraries(test_grass_renderer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_grass_renderer COMMAND test_grass_renderer)
    add_executable(test_conversations tests/test_conversations.cpp)
    target_link_libraries(test_conversations PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_conversations COMMAND test_conversations)
    add_executable(test_hid_joystick tests/test_hid_joystick.cpp)
    target_link_libraries(test_hid_joystick PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_joystick COMMAND test_hid_joystick)
    add_executable(test_quad_bike tests/test_quad_bike.cpp)
    target_link_libraries(test_quad_bike PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_quad_bike COMMAND test_quad_bike)
    add_executable(test_bmx tests/test_bmx.cpp)
    target_link_libraries(test_bmx PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bmx COMMAND test_bmx)
    add_executable(test_task_complex_police_pursuit tests/test_task_complex_police_pursuit.cpp)
    target_link_libraries(test_task_complex_police_pursuit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_police_pursuit COMMAND test_task_complex_police_pursuit)
    add_executable(test_task_simple_player_on_foot tests/test_task_simple_player_on_foot.cpp)
    target_link_libraries(test_task_simple_player_on_foot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_player_on_foot COMMAND test_task_simple_player_on_foot)
    add_executable(test_task_complex_use_swat_rope tests/test_task_complex_use_swat_rope.cpp)
    target_link_libraries(test_task_complex_use_swat_rope PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_use_swat_rope COMMAND test_task_complex_use_swat_rope)
    add_executable(test_cover tests/test_cover.cpp)
    target_link_libraries(test_cover PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cover COMMAND test_cover)
    add_executable(test_task_complex_follow_patrol_route tests/test_task_complex_follow_patrol_route.cpp)
    target_link_libraries(test_task_complex_follow_patrol_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_patrol_route COMMAND test_task_complex_follow_patrol_route)
    add_executable(test_task_complex_go_to_car_door_and_stand_still tests/test_task_complex_go_to_car_door_and_stand_still.cpp)
    target_link_libraries(test_task_complex_go_to_car_door_and_stand_still PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_go_to_car_door_and_stand_still COMMAND test_task_complex_go_to_car_door_and_stand_still)
    add_executable(test_idle_cam tests/test_idle_cam.cpp)
    target_link_libraries(test_idle_cam PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_idle_cam COMMAND test_idle_cam)
    add_executable(test_event_gun_shot tests/test_event_gun_shot.cpp)
    target_link_libraries(test_event_gun_shot PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_gun_shot COMMAND test_event_gun_shot)
    add_executable(test_task_complex_hit_ped_with_car tests/test_task_complex_hit_ped_with_car.cpp)
    target_link_libraries(test_task_complex_hit_ped_with_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_hit_ped_with_car COMMAND test_task_complex_hit_ped_with_car)
    add_executable(test_task_complex_fall_and_stay_down tests/test_task_complex_fall_and_stay_down.cpp)
    target_link_libraries(test_task_complex_fall_and_stay_down PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_fall_and_stay_down COMMAND test_task_complex_fall_and_stay_down)
    add_executable(test_event_group tests/test_event_group.cpp)
    target_link_libraries(test_event_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_group COMMAND test_event_group)
    add_executable(test_fx_list tests/test_fx_list.cpp)
    target_link_libraries(test_fx_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_list COMMAND test_fx_list)
    add_executable(test_scripts_for_brains tests/test_scripts_for_brains.cpp)
    target_link_libraries(test_scripts_for_brains PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_scripts_for_brains COMMAND test_scripts_for_brains)
    add_executable(test_trailer tests/test_trailer.cpp)
    target_link_libraries(test_trailer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_trailer COMMAND test_trailer)
    add_executable(test_task_complex_medic_treat_injured_ped tests/test_task_complex_medic_treat_injured_ped.cpp)
    target_link_libraries(test_task_complex_medic_treat_injured_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_medic_treat_injured_ped COMMAND test_task_complex_medic_treat_injured_ped)
    add_executable(test_bug tests/test_bug.cpp)
    target_link_libraries(test_bug PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bug COMMAND test_bug)
    add_executable(test_ae_police_scanner_audio_entity tests/test_ae_police_scanner_audio_entity.cpp)
    target_link_libraries(test_ae_police_scanner_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_police_scanner_audio_entity COMMAND test_ae_police_scanner_audio_entity)
    add_executable(test_task_complex_sequence tests/test_task_complex_sequence.cpp)
    target_link_libraries(test_task_complex_sequence PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_sequence COMMAND test_task_complex_sequence)
    add_executable(test_oal_source tests/test_oal_source.cpp)
    target_link_libraries(test_oal_source PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_oal_source COMMAND test_oal_source)
    add_executable(test_ae_mp3_bank_loader tests/test_ae_mp3_bank_loader.cpp)
    target_link_libraries(test_ae_mp3_bank_loader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_mp3_bank_loader COMMAND test_ae_mp3_bank_loader)
    add_executable(test_glass tests/test_glass.cpp)
    target_link_libraries(test_glass PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_glass COMMAND test_glass)
    add_executable(test_task_complex_avoid_entity tests/test_task_complex_avoid_entity.cpp)
    target_link_libraries(test_task_complex_avoid_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_avoid_entity COMMAND test_task_complex_avoid_entity)
    add_executable(test_task_complex_enter_car tests/test_task_complex_enter_car.cpp)
    target_link_libraries(test_task_complex_enter_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_enter_car COMMAND test_task_complex_enter_car)
    add_executable(test_task_simple_gang_drive_by tests/test_task_simple_gang_drive_by.cpp)
    target_link_libraries(test_task_simple_gang_drive_by PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_gang_drive_by COMMAND test_task_simple_gang_drive_by)
    add_executable(test_task_complex_car_drive tests/test_task_complex_car_drive.cpp)
    target_link_libraries(test_task_complex_car_drive PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_car_drive COMMAND test_task_complex_car_drive)
    add_executable(test_task_complex_leave_car tests/test_task_complex_leave_car.cpp)
    target_link_libraries(test_task_complex_leave_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_leave_car COMMAND test_task_complex_leave_car)
    add_executable(test_task_complex_walk_round_car tests/test_task_complex_walk_round_car.cpp)
    target_link_libraries(test_task_complex_walk_round_car PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_walk_round_car COMMAND test_task_complex_walk_round_car)
    add_executable(test_task_complex_fall_and_get_up tests/test_task_complex_fall_and_get_up.cpp)
    target_link_libraries(test_task_complex_fall_and_get_up PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_fall_and_get_up COMMAND test_task_complex_fall_and_get_up)
    add_executable(test_quad_tree_node tests/test_quad_tree_node.cpp)
    target_link_libraries(test_quad_tree_node PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_quad_tree_node COMMAND test_quad_tree_node)
    add_executable(test_localisation tests/test_localisation.cpp)
    target_link_libraries(test_localisation PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_localisation COMMAND test_localisation)
    add_executable(test_ae_weapon_audio_entity tests/test_ae_weapon_audio_entity.cpp)
    target_link_libraries(test_ae_weapon_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_weapon_audio_entity COMMAND test_ae_weapon_audio_entity)
    add_executable(test_task_complex_gang_leader tests/test_task_complex_gang_leader.cpp)
    target_link_libraries(test_task_complex_gang_leader PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_gang_leader COMMAND test_task_complex_gang_leader)
    add_executable(test_bone_node tests/test_bone_node.cpp)
    target_link_libraries(test_bone_node PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bone_node COMMAND test_bone_node)
    add_executable(test_task_simple_swim tests/test_task_simple_swim.cpp)
    target_link_libraries(test_task_simple_swim PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_swim COMMAND test_task_simple_swim)
    add_executable(test_loading_screen tests/test_loading_screen.cpp)
    target_link_libraries(test_loading_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_loading_screen COMMAND test_loading_screen)
    add_executable(test_ae_script_audio_entity tests/test_ae_script_audio_entity.cpp)
    target_link_libraries(test_ae_script_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_script_audio_entity COMMAND test_ae_script_audio_entity)
    add_executable(test_darkel tests/test_darkel.cpp)
    target_link_libraries(test_darkel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_darkel COMMAND test_darkel)
    add_executable(test_event tests/test_event.cpp)
    target_link_libraries(test_event PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event COMMAND test_event)
    add_executable(test_widget_player_info tests/test_widget_player_info.cpp)
    target_link_libraries(test_widget_player_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_player_info COMMAND test_widget_player_info)
    add_executable(test_task_simple_jet_pack tests/test_task_simple_jet_pack.cpp)
    target_link_libraries(test_task_simple_jet_pack PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_jet_pack COMMAND test_task_simple_jet_pack)
    add_executable(test_task_complex_avoid_other_ped_while_wandering tests/test_task_complex_avoid_other_ped_while_wandering.cpp)
    target_link_libraries(test_task_complex_avoid_other_ped_while_wandering PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_avoid_other_ped_while_wandering COMMAND test_task_complex_avoid_other_ped_while_wandering)
    add_executable(test_task_complex_follow_point_route tests/test_task_complex_follow_point_route.cpp)
    target_link_libraries(test_task_complex_follow_point_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_point_route COMMAND test_task_complex_follow_point_route)
    add_executable(test_task_complex_walk_round_building_attempt tests/test_task_complex_walk_round_building_attempt.cpp)
    target_link_libraries(test_task_complex_walk_round_building_attempt PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_walk_round_building_attempt COMMAND test_task_complex_walk_round_building_attempt)
    add_executable(test_time_cycle tests/test_time_cycle.cpp)
    target_link_libraries(test_time_cycle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_time_cycle COMMAND test_time_cycle)
    add_executable(test_ae_stream_thread tests/test_ae_stream_thread.cpp)
    target_link_libraries(test_ae_stream_thread PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_stream_thread COMMAND test_ae_stream_thread)
    add_executable(test_ae_ped_audio_entity tests/test_ae_ped_audio_entity.cpp)
    target_link_libraries(test_ae_ped_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_ped_audio_entity COMMAND test_ae_ped_audio_entity)
    add_executable(test_ae_collision_audio_entity tests/test_ae_collision_audio_entity.cpp)
    target_link_libraries(test_ae_collision_audio_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_collision_audio_entity COMMAND test_ae_collision_audio_entity)
    add_executable(test_tag_manager tests/test_tag_manager.cpp)
    target_link_libraries(test_tag_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_tag_manager COMMAND test_tag_manager)
    add_executable(test_custom_building_pipeline tests/test_custom_building_pipeline.cpp)
    target_link_libraries(test_custom_building_pipeline PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_building_pipeline COMMAND test_custom_building_pipeline)
    add_executable(test_widget_list tests/test_widget_list.cpp)
    target_link_libraries(test_widget_list PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_list COMMAND test_widget_list)
    add_executable(test_hid_keyboard tests/test_hid_keyboard.cpp)
    target_link_libraries(test_hid_keyboard PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid_keyboard COMMAND test_hid_keyboard)
    add_executable(test_cull_zones tests/test_cull_zones.cpp)
    target_link_libraries(test_cull_zones PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cull_zones COMMAND test_cull_zones)
    add_executable(test_clouds tests/test_clouds.cpp)
    target_link_libraries(test_clouds PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clouds COMMAND test_clouds)
    add_executable(test_task_simple_hold_entity tests/test_task_simple_hold_entity.cpp)
    target_link_libraries(test_task_simple_hold_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_hold_entity COMMAND test_task_simple_hold_entity)
    add_executable(test_task_complex_wander tests/test_task_complex_wander.cpp)
    target_link_libraries(test_task_complex_wander PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_wander COMMAND test_task_complex_wander)
    add_executable(test_ik_chain_manager tests/test_ik_chain_manager.cpp)
    target_link_libraries(test_ik_chain_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ik_chain_manager COMMAND test_ik_chain_manager)
    add_executable(test_task_simple_duck tests/test_task_simple_duck.cpp)
    target_link_libraries(test_task_simple_duck PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_duck COMMAND test_task_simple_duck)
    add_executable(test_3d_markers tests/test_3d_markers.cpp)
    target_link_libraries(test_3d_markers PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_3d_markers COMMAND test_3d_markers)
    add_executable(test_pools tests/test_pools.cpp)
    target_link_libraries(test_pools PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pools COMMAND test_pools)
    add_executable(test_widget_help_text tests/test_widget_help_text.cpp)
    target_link_libraries(test_widget_help_text PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget_help_text COMMAND test_widget_help_text)
    add_executable(test_sprite tests/test_sprite.cpp)
    target_link_libraries(test_sprite PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_sprite COMMAND test_sprite)
    add_executable(test_shadow_camera tests/test_shadow_camera.cpp)
    target_link_libraries(test_shadow_camera PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_shadow_camera COMMAND test_shadow_camera)
    add_executable(test_task_manager tests/test_task_manager.cpp)
    target_link_libraries(test_task_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_manager COMMAND test_task_manager)
    add_executable(test_game tests/test_game.cpp)
    target_link_libraries(test_game PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_game COMMAND test_game)
    add_executable(test_event_knock_off_bike tests/test_event_knock_off_bike.cpp)
    target_link_libraries(test_event_knock_off_bike PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_knock_off_bike COMMAND test_event_knock_off_bike)
    add_executable(test_task_simple_car_drive tests/test_task_simple_car_drive.cpp)
    target_link_libraries(test_task_simple_car_drive PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_car_drive COMMAND test_task_simple_car_drive)
    add_executable(test_task_simple_climb tests/test_task_simple_climb.cpp)
    target_link_libraries(test_task_simple_climb PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_climb COMMAND test_task_simple_climb)
    add_executable(test_generic_game_storage tests/test_generic_game_storage.cpp)
    target_link_libraries(test_generic_game_storage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_generic_game_storage COMMAND test_generic_game_storage)
    add_executable(test_pop_cycle tests/test_pop_cycle.cpp)
    target_link_libraries(test_pop_cycle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pop_cycle COMMAND test_pop_cycle)
    add_executable(test_ik_chain tests/test_ik_chain.cpp)
    target_link_libraries(test_ik_chain PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ik_chain COMMAND test_ik_chain)
    add_executable(test_ped_attractor tests/test_ped_attractor.cpp)
    target_link_libraries(test_ped_attractor PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_attractor COMMAND test_ped_attractor)
    add_executable(test_zones tests/test_zones.cpp)
    target_link_libraries(test_zones PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_zones COMMAND test_zones)
    add_executable(test_fire_manager tests/test_fire_manager.cpp)
    target_link_libraries(test_fire_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fire_manager COMMAND test_fire_manager)
    add_executable(test_keyboard_controls_screen tests/test_keyboard_controls_screen.cpp)
    target_link_libraries(test_keyboard_controls_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_keyboard_controls_screen COMMAND test_keyboard_controls_screen)
    add_executable(test_damage_manager tests/test_damage_manager.cpp)
    target_link_libraries(test_damage_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_damage_manager COMMAND test_damage_manager)
    add_executable(test_boat tests/test_boat.cpp)
    target_link_libraries(test_boat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_boat COMMAND test_boat)
    add_executable(test_ped_group_membership tests/test_ped_group_membership.cpp)
    target_link_libraries(test_ped_group_membership PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_membership COMMAND test_ped_group_membership)
    add_executable(test_task_complex_follow_node_route tests/test_task_complex_follow_node_route.cpp)
    target_link_libraries(test_task_complex_follow_node_route PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_complex_follow_node_route COMMAND test_task_complex_follow_node_route)
    add_executable(test_interior_manager tests/test_interior_manager.cpp)
    target_link_libraries(test_interior_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_interior_manager COMMAND test_interior_manager)
    add_executable(test_ae_streaming_channel tests/test_ae_streaming_channel.cpp)
    target_link_libraries(test_ae_streaming_channel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_streaming_channel COMMAND test_ae_streaming_channel)
    add_executable(test_car_ai tests/test_car_ai.cpp)
    target_link_libraries(test_car_ai PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_car_ai COMMAND test_car_ai)
    add_executable(test_txd_store tests/test_txd_store.cpp)
    target_link_libraries(test_txd_store PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_txd_store COMMAND test_txd_store)
    add_executable(test_task_simple_use_gun tests/test_task_simple_use_gun.cpp)
    target_link_libraries(test_task_simple_use_gun PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_use_gun COMMAND test_task_simple_use_gun)
    add_executable(test_menu_screen tests/test_menu_screen.cpp)
    target_link_libraries(test_menu_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_menu_screen COMMAND test_menu_screen)
    add_executable(test_plane tests/test_plane.cpp)
    target_link_libraries(test_plane PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plane COMMAND test_plane)
    add_executable(test_heli tests/test_heli.cpp)
    target_link_libraries(test_heli PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_heli COMMAND test_heli)
    add_executable(test_ped_attractor_manager tests/test_ped_attractor_manager.cpp)
    target_link_libraries(test_ped_attractor_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_attractor_manager COMMAND test_ped_attractor_manager)
    add_executable(test_fx_manager tests/test_fx_manager.cpp)
    target_link_libraries(test_fx_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_manager COMMAND test_fx_manager)
    add_executable(test_entry_exit_manager tests/test_entry_exit_manager.cpp)
    target_link_libraries(test_entry_exit_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entry_exit_manager COMMAND test_entry_exit_manager)
    add_executable(test_plant_mgr tests/test_plant_mgr.cpp)
    target_link_libraries(test_plant_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_plant_mgr COMMAND test_plant_mgr)
    add_executable(test_memory_mgr tests/test_memory_mgr.cpp)
    target_link_libraries(test_memory_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_memory_mgr COMMAND test_memory_mgr)
    add_executable(test_clothes_builder tests/test_clothes_builder.cpp)
    target_link_libraries(test_clothes_builder PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clothes_builder COMMAND test_clothes_builder)
    add_executable(test_messages tests/test_messages.cpp)
    target_link_libraries(test_messages PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_messages COMMAND test_messages)
    add_executable(test_hud tests/test_hud.cpp)
    target_link_libraries(test_hud PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hud COMMAND test_hud)
    add_executable(test_event_damage tests/test_event_damage.cpp)
    target_link_libraries(test_event_damage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_damage COMMAND test_event_damage)
    add_executable(test_task_simple_fight tests/test_task_simple_fight.cpp)
    target_link_libraries(test_task_simple_fight PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_task_simple_fight COMMAND test_task_simple_fight)
    add_executable(test_custom_car_env_map_pipeline tests/test_custom_car_env_map_pipeline.cpp)
    target_link_libraries(test_custom_car_env_map_pipeline PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_car_env_map_pipeline COMMAND test_custom_car_env_map_pipeline)
    add_executable(test_vehicle_recording tests/test_vehicle_recording.cpp)
    target_link_libraries(test_vehicle_recording PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_recording COMMAND test_vehicle_recording)
    add_executable(test_player_info tests/test_player_info.cpp)
    target_link_libraries(test_player_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_info COMMAND test_player_info)
    add_executable(test_menu_system tests/test_menu_system.cpp)
    target_link_libraries(test_menu_system PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_menu_system COMMAND test_menu_system)
    add_executable(test_custom_building_dn_pipeline tests/test_custom_building_dn_pipeline.cpp)
    target_link_libraries(test_custom_building_dn_pipeline PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_custom_building_dn_pipeline COMMAND test_custom_building_dn_pipeline)
    add_executable(test_texture_database_runtime tests/test_texture_database_runtime.cpp)
    target_link_libraries(test_texture_database_runtime PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_texture_database_runtime COMMAND test_texture_database_runtime)
    add_executable(test_game_logic tests/test_game_logic.cpp)
    target_link_libraries(test_game_logic PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_game_logic COMMAND test_game_logic)
    add_executable(test_shadows tests/test_shadows.cpp)
    target_link_libraries(test_shadows PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_shadows COMMAND test_shadows)
    add_executable(test_select_screen tests/test_select_screen.cpp)
    target_link_libraries(test_select_screen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_select_screen COMMAND test_select_screen)
    add_executable(test_group_event_handler tests/test_group_event_handler.cpp)
    target_link_libraries(test_group_event_handler PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_group_event_handler COMMAND test_group_event_handler)
    add_executable(test_ipl_store tests/test_ipl_store.cpp)
    target_link_libraries(test_ipl_store PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ipl_store COMMAND test_ipl_store)
    add_executable(test_wanted tests/test_wanted.cpp)
    target_link_libraries(test_wanted PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_wanted COMMAND test_wanted)
    add_executable(test_mobile_menu tests/test_mobile_menu.cpp)
    target_link_libraries(test_mobile_menu PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_mobile_menu COMMAND test_mobile_menu)
    add_executable(test_car_enter_exit tests/test_car_enter_exit.cpp)
    target_link_libraries(test_car_enter_exit PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_car_enter_exit COMMAND test_car_enter_exit)
    add_executable(test_renderer tests/test_renderer.cpp)
    target_link_libraries(test_renderer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_renderer COMMAND test_renderer)
    add_executable(test_shopping tests/test_shopping.cpp)
    target_link_libraries(test_shopping PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_shopping COMMAND test_shopping)
    add_executable(test_gang_wars tests/test_gang_wars.cpp)
    target_link_libraries(test_gang_wars PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_gang_wars COMMAND test_gang_wars)
    add_executable(test_ped_group_intelligence tests/test_ped_group_intelligence.cpp)
    target_link_libraries(test_ped_group_intelligence PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_group_intelligence COMMAND test_ped_group_intelligence)
    add_executable(test_garages tests/test_garages.cpp)
    target_link_libraries(test_garages PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_garages COMMAND test_garages)
    add_executable(test_garage tests/test_garage.cpp)
    target_link_libraries(test_garage PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_garage COMMAND test_garage)
    add_executable(test_hid tests/test_hid.cpp)
    target_link_libraries(test_hid PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_hid COMMAND test_hid)
    add_executable(test_ae_sound tests/test_ae_sound.cpp)
    target_link_libraries(test_ae_sound PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_sound COMMAND test_ae_sound)
    add_executable(test_pickups tests/test_pickups.cpp)
    target_link_libraries(test_pickups PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pickups COMMAND test_pickups)
    add_executable(test_fx_system tests/test_fx_system.cpp)
    target_link_libraries(test_fx_system PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx_system COMMAND test_fx_system)
    add_executable(test_fx tests/test_fx.cpp)
    target_link_libraries(test_fx PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_fx COMMAND test_fx)
    add_executable(test_weapon tests/test_weapon.cpp)
    target_link_libraries(test_weapon PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_weapon COMMAND test_weapon)
    add_executable(test_ped_geometry_analyser tests/test_ped_geometry_analyser.cpp)
    target_link_libraries(test_ped_geometry_analyser PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_geometry_analyser COMMAND test_ped_geometry_analyser)
    add_executable(test_ae_radio_track_manager tests/test_ae_radio_track_manager.cpp)
    target_link_libraries(test_ae_radio_track_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_radio_track_manager COMMAND test_ae_radio_track_manager)
    add_executable(test_sprite2d tests/test_sprite2d.cpp)
    target_link_libraries(test_sprite2d PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_sprite2d COMMAND test_sprite2d)
    add_executable(test_font tests/test_font.cpp)
    target_link_libraries(test_font PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_font COMMAND test_font)
    add_executable(test_post_effects tests/test_post_effects.cpp)
    target_link_libraries(test_post_effects PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_post_effects COMMAND test_post_effects)
    add_executable(test_water_level tests/test_water_level.cpp)
    target_link_libraries(test_water_level PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_water_level COMMAND test_water_level)
    add_executable(test_train tests/test_train.cpp)
    target_link_libraries(test_train PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_train COMMAND test_train)
    add_executable(test_bike tests/test_bike.cpp)
    target_link_libraries(test_bike PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_bike COMMAND test_bike)
    add_executable(test_touch_interface tests/test_touch_interface.cpp)
    target_link_libraries(test_touch_interface PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_touch_interface COMMAND test_touch_interface)
    add_executable(test_widget tests/test_widget.cpp)
    target_link_libraries(test_widget PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_widget COMMAND test_widget)
    add_executable(test_population tests/test_population.cpp)
    target_link_libraries(test_population PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_population COMMAND test_population)
    add_executable(test_menu_manager tests/test_menu_manager.cpp)
    target_link_libraries(test_menu_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_menu_manager COMMAND test_menu_manager)
    add_executable(test_ae_audio_hardware tests/test_ae_audio_hardware.cpp)
    target_link_libraries(test_ae_audio_hardware PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_audio_hardware COMMAND test_ae_audio_hardware)
    add_executable(test_ae_ped_speech tests/test_ae_ped_speech.cpp)
    target_link_libraries(test_ae_ped_speech PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_ped_speech COMMAND test_ae_ped_speech)
    add_executable(test_radar tests/test_radar.cpp)
    target_link_libraries(test_radar PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_radar COMMAND test_radar)
    add_executable(test_ped_intelligence tests/test_ped_intelligence.cpp)
    target_link_libraries(test_ped_intelligence PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_intelligence COMMAND test_ped_intelligence)
    add_executable(test_running_script tests/test_running_script.cpp)
    target_link_libraries(test_running_script PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_running_script COMMAND test_running_script)
    add_executable(test_ae_vehicle_audio tests/test_ae_vehicle_audio.cpp)
    target_link_libraries(test_ae_vehicle_audio PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ae_vehicle_audio COMMAND test_ae_vehicle_audio)
    add_executable(test_player_ped tests/test_player_ped.cpp)
    target_link_libraries(test_player_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_player_ped COMMAND test_player_ped)
    add_executable(test_the_scripts tests/test_the_scripts.cpp)
    target_link_libraries(test_the_scripts PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_the_scripts COMMAND test_the_scripts)
    add_executable(test_event_handler tests/test_event_handler.cpp)
    target_link_libraries(test_event_handler PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_event_handler COMMAND test_event_handler)
    add_executable(test_audio_engine tests/test_audio_engine.cpp)
    target_link_libraries(test_audio_engine PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_audio_engine COMMAND test_audio_engine)
    add_executable(test_ped tests/test_ped.cpp)
    target_link_libraries(test_ped PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped COMMAND test_ped)
    add_executable(test_automobile tests/test_automobile.cpp)
    target_link_libraries(test_automobile PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_automobile COMMAND test_automobile)
    add_executable(test_vehicle tests/test_vehicle.cpp)
    target_link_libraries(test_vehicle PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle COMMAND test_vehicle)
    add_executable(test_path_find tests/test_path_find.cpp)
    target_link_libraries(test_path_find PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_path_find COMMAND test_path_find)
    add_executable(test_car_ctrl tests/test_car_ctrl.cpp)
    target_link_libraries(test_car_ctrl PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_car_ctrl COMMAND test_car_ctrl)
    add_executable(test_visibility_plugins tests/test_visibility_plugins.cpp)
    target_link_libraries(test_visibility_plugins PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_visibility_plugins COMMAND test_visibility_plugins)
    add_executable(test_file_loader tests/test_file_loader.cpp tests/file_loader_shadows.cpp)
    target_link_libraries(test_file_loader PRIVATE gtarev_test_stubs gtarev)
    # Transitive pulls (Wave BP) bring real PedType/Pickups/KeyGen/
    # TxdStore/HandlingDataMgr definitions colliding with this
    # test's strong shadows; first definition (the shadow) wins.
    target_link_options(test_file_loader PRIVATE -Wl,--allow-multiple-definition)
    add_test(NAME test_file_loader COMMAND test_file_loader)
    add_executable(test_interior tests/test_interior.cpp)
    target_link_libraries(test_interior PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_interior COMMAND test_interior)
    add_executable(test_cheat tests/test_cheat.cpp)
    target_link_libraries(test_cheat PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cheat COMMAND test_cheat)
    add_executable(test_controller_config tests/test_controller_config.cpp)
    target_link_libraries(test_controller_config PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_controller_config COMMAND test_controller_config)
    add_executable(test_camera tests/test_camera.cpp)
    target_link_libraries(test_camera PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_camera COMMAND test_camera)
    add_executable(test_streaming tests/test_streaming.cpp)
    target_link_libraries(test_streaming PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_streaming COMMAND test_streaming)
    add_executable(test_stats tests/test_stats.cpp)
    target_link_libraries(test_stats PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_stats COMMAND test_stats)
    add_executable(test_world tests/test_world.cpp)
    target_link_libraries(test_world PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_world COMMAND test_world)
    add_executable(test_pad tests/test_pad.cpp)
    target_link_libraries(test_pad PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_pad COMMAND test_pad)
    add_executable(test_proc_objects tests/test_proc_objects.cpp)
    target_link_libraries(test_proc_objects PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_proc_objects COMMAND test_proc_objects)
    add_executable(test_physical tests/test_physical.cpp)
    target_link_libraries(test_physical PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_physical COMMAND test_physical)
    add_executable(test_entity tests/test_entity.cpp)
    target_link_libraries(test_entity PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_entity COMMAND test_entity)
    add_executable(test_object tests/test_object.cpp)
    target_link_libraries(test_object PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_object COMMAND test_object)
    add_executable(test_building tests/test_building.cpp)
    target_link_libraries(test_building PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_building COMMAND test_building)
    add_executable(test_surface_infos tests/test_surface_infos.cpp)
    target_link_libraries(test_surface_infos PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_surface_infos COMMAND test_surface_infos)
    add_executable(test_vehicle_model_info tests/test_vehicle_model_info.cpp)
    target_link_libraries(test_vehicle_model_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_vehicle_model_info COMMAND test_vehicle_model_info)
    add_executable(test_ped_weapon_time_model_info tests/test_ped_weapon_time_model_info.cpp)
    target_link_libraries(test_ped_weapon_time_model_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_ped_weapon_time_model_info COMMAND test_ped_weapon_time_model_info)
    add_executable(test_model_info tests/test_model_info.cpp)
    target_link_libraries(test_model_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_model_info COMMAND test_model_info)
    add_executable(test_placeable tests/test_placeable.cpp)
    target_link_libraries(test_placeable PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_placeable COMMAND test_placeable)
    add_executable(test_clump_model_info tests/test_clump_model_info.cpp)
    target_link_libraries(test_clump_model_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clump_model_info COMMAND test_clump_model_info)
    add_executable(test_base_model_info tests/test_base_model_info.cpp)
    target_link_libraries(test_base_model_info PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_base_model_info COMMAND test_base_model_info)
    add_executable(test_cutscene_mgr tests/test_cutscene_mgr.cpp)
    target_link_libraries(test_cutscene_mgr PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_cutscene_mgr COMMAND test_cutscene_mgr)
    add_executable(test_collision tests/test_collision.cpp)
    target_link_libraries(test_collision PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_collision COMMAND test_collision)
    add_executable(test_anim_blend_update tests/test_anim_blend_update.cpp)
    target_link_libraries(test_anim_blend_update PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_blend_update COMMAND test_anim_blend_update)
    add_executable(test_anim_manager tests/test_anim_manager.cpp)
    target_link_libraries(test_anim_manager PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_manager COMMAND test_anim_manager)
    add_executable(test_rp_anim_blend tests/test_rp_anim_blend.cpp)
    target_link_libraries(test_rp_anim_blend PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_rp_anim_blend COMMAND test_rp_anim_blend)
    add_executable(test_col_store tests/test_col_store.cpp)
    target_link_libraries(test_col_store PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_col_store COMMAND test_col_store)
    add_executable(test_anim_assoc_group tests/test_anim_assoc_group.cpp)
    target_link_libraries(test_anim_assoc_group PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_assoc_group COMMAND test_anim_assoc_group)
    add_executable(test_col_accel tests/test_col_accel.cpp)
    target_link_libraries(test_col_accel PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_col_accel COMMAND test_col_accel)
    add_executable(test_memory_heap tests/test_memory_heap.cpp)
    target_link_libraries(test_memory_heap PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_memory_heap COMMAND test_memory_heap)
    add_executable(test_anim_association tests/test_anim_association.cpp)
    target_link_libraries(test_anim_association PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_association COMMAND test_anim_association)
    add_executable(test_col_model tests/test_col_model.cpp)
    target_link_libraries(test_col_model PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_col_model COMMAND test_col_model)
    add_executable(test_anim_node tests/test_anim_node.cpp)
    target_link_libraries(test_anim_node PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_node COMMAND test_anim_node)
    add_executable(test_maths tests/test_maths.cpp)
    target_link_libraries(test_maths PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_maths COMMAND test_maths)
    add_executable(test_anim_hierarchy tests/test_anim_hierarchy.cpp)
    target_link_libraries(test_anim_hierarchy PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_hierarchy COMMAND test_anim_hierarchy)
    add_executable(test_anim_sequence tests/test_anim_sequence.cpp)
    target_link_libraries(test_anim_sequence PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_anim_sequence COMMAND test_anim_sequence)
    add_executable(test_col_primitives tests/test_col_primitives.cpp)
    target_link_libraries(test_col_primitives PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_col_primitives COMMAND test_col_primitives)
    add_executable(test_matrix tests/test_matrix.cpp)
    target_link_libraries(test_matrix PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_matrix COMMAND test_matrix)
    add_executable(test_clock_timer tests/test_clock_timer.cpp)
    target_link_libraries(test_clock_timer PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_clock_timer COMMAND test_clock_timer)
    add_executable(test_general_keygen tests/test_general_keygen.cpp)
    target_link_libraries(test_general_keygen PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_general_keygen COMMAND test_general_keygen)
    add_executable(test_range tests/test_range.cpp)
    target_link_libraries(test_range PRIVATE gtarev gtarev_test_stubs)
    add_test(NAME test_range COMMAND test_range)
    add_executable(test_lib_l02_game_service tests/test_lib_l02_game_service.cpp source/library/game_service/L02WarGameService.cpp)
    target_link_libraries(test_lib_l02_game_service PRIVATE pthread)
    target_link_options(test_lib_l02_game_service PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l02_game_service PRIVATE source)
    target_compile_options(test_lib_l02_game_service PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l02_game_service COMMAND test_lib_l02_game_service)
    add_executable(test_lib_l06_global_ctors tests/test_lib_l06_global_ctors.cpp source/library/global_ctors/L06GlobalCtors.cpp)
    target_link_libraries(test_lib_l06_global_ctors PRIVATE)
    target_link_options(test_lib_l06_global_ctors PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l06_global_ctors PRIVATE source)
    target_compile_options(test_lib_l06_global_ctors PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l06_global_ctors COMMAND test_lib_l06_global_ctors)
    add_executable(test_lib_l13_libpng tests/test_lib_l13_libpng.cpp source/library/libpng/L13PngGet.cpp)
    target_link_libraries(test_lib_l13_libpng PRIVATE)
    target_link_options(test_lib_l13_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l13_libpng PRIVATE source)
    target_compile_options(test_lib_l13_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l13_libpng COMMAND test_lib_l13_libpng)
    add_executable(test_lib_l15_libpng tests/test_lib_l15_libpng.cpp source/library/libpng/L15PngSet.cpp)
    target_link_libraries(test_lib_l15_libpng PRIVATE)
    target_link_options(test_lib_l15_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l15_libpng PRIVATE source)
    target_compile_options(test_lib_l15_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l15_libpng COMMAND test_lib_l15_libpng)
    add_executable(test_lib_l27_nv_libs tests/test_lib_l27_nv_libs.cpp source/library/nv_libs/L27NvMatrix.cpp)
    target_link_libraries(test_lib_l27_nv_libs PRIVATE)
    target_link_options(test_lib_l27_nv_libs PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l27_nv_libs PRIVATE source)
    target_compile_options(test_lib_l27_nv_libs PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l27_nv_libs COMMAND test_lib_l27_nv_libs)
    add_executable(test_lib_l30_nv_libs tests/test_lib_l30_nv_libs.cpp source/library/nv_libs/L30NvMisc.cpp)
    target_link_libraries(test_lib_l30_nv_libs PRIVATE pthread)
    target_link_options(test_lib_l30_nv_libs PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l30_nv_libs PRIVATE source)
    target_compile_options(test_lib_l30_nv_libs PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l30_nv_libs COMMAND test_lib_l30_nv_libs)
    add_executable(test_lib_l47_zlib tests/test_lib_l47_zlib.cpp source/library/zlib/L47Zlib.cpp)
    target_link_libraries(test_lib_l47_zlib PRIVATE z)
    target_link_options(test_lib_l47_zlib PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l47_zlib PRIVATE source)
    target_compile_options(test_lib_l47_zlib PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l47_zlib COMMAND test_lib_l47_zlib)
    add_executable(test_lib_l01_game_service tests/test_lib_l01_game_service.cpp source/library/game_service/L01GameService.cpp)
    target_link_libraries(test_lib_l01_game_service PRIVATE pthread)
    target_link_options(test_lib_l01_game_service PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l01_game_service PRIVATE source)
    target_compile_options(test_lib_l01_game_service PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l01_game_service COMMAND test_lib_l01_game_service)
    add_executable(test_lib_l03_global_ctors tests/test_lib_l03_global_ctors.cpp source/library/global_ctors/L03GlobalCtors.cpp)
    target_link_libraries(test_lib_l03_global_ctors PRIVATE)
    target_link_options(test_lib_l03_global_ctors PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l03_global_ctors PRIVATE source)
    target_compile_options(test_lib_l03_global_ctors PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l03_global_ctors COMMAND test_lib_l03_global_ctors)
    add_executable(test_lib_l04_global_ctors tests/test_lib_l04_global_ctors.cpp source/library/global_ctors/L04GlobalCtors.cpp)
    target_link_libraries(test_lib_l04_global_ctors PRIVATE)
    target_link_options(test_lib_l04_global_ctors PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l04_global_ctors PRIVATE source)
    target_compile_options(test_lib_l04_global_ctors PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l04_global_ctors COMMAND test_lib_l04_global_ctors)
    add_executable(test_lib_l05_global_ctors tests/test_lib_l05_global_ctors.cpp source/library/global_ctors/L05GlobalCtors.cpp)
    target_link_libraries(test_lib_l05_global_ctors PRIVATE)
    target_link_options(test_lib_l05_global_ctors PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l05_global_ctors PRIVATE source)
    target_compile_options(test_lib_l05_global_ctors PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l05_global_ctors COMMAND test_lib_l05_global_ctors)
    add_executable(test_lib_l11_jpeg tests/test_lib_l11_jpeg.cpp source/library/jpeg/L11Jpeg.cpp)
    target_link_libraries(test_lib_l11_jpeg PRIVATE)
    target_link_options(test_lib_l11_jpeg PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l11_jpeg PRIVATE source)
    target_compile_options(test_lib_l11_jpeg PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l11_jpeg COMMAND test_lib_l11_jpeg)
    add_executable(test_lib_l16_libpng tests/test_lib_l16_libpng.cpp source/library/libpng/L16PngWrite.cpp)
    target_link_libraries(test_lib_l16_libpng PRIVATE)
    target_link_options(test_lib_l16_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l16_libpng PRIVATE source)
    target_compile_options(test_lib_l16_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l16_libpng COMMAND test_lib_l16_libpng)
    add_executable(test_lib_l20_libpng tests/test_lib_l20_libpng.cpp source/library/libpng/L20PngMisc.cpp)
    target_link_libraries(test_lib_l20_libpng PRIVATE)
    target_link_options(test_lib_l20_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l20_libpng PRIVATE source)
    target_compile_options(test_lib_l20_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l20_libpng COMMAND test_lib_l20_libpng)
    add_executable(test_lib_l23_mpg123 tests/test_lib_l23_mpg123.cpp source/library/mpg123/L23MpgFrame.cpp)
    target_link_libraries(test_lib_l23_mpg123 PRIVATE)
    target_link_options(test_lib_l23_mpg123 PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l23_mpg123 PRIVATE source)
    target_compile_options(test_lib_l23_mpg123 PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l23_mpg123 COMMAND test_lib_l23_mpg123)
    add_executable(test_lib_l29_nv_libs tests/test_lib_l29_nv_libs.cpp source/library/nv_libs/L29NvFileLog.cpp)
    target_link_libraries(test_lib_l29_nv_libs PRIVATE z)
    target_link_options(test_lib_l29_nv_libs PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l29_nv_libs PRIVATE source)
    target_compile_options(test_lib_l29_nv_libs PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l29_nv_libs COMMAND test_lib_l29_nv_libs)
    add_executable(test_lib_l39_os_android tests/test_lib_l39_os_android.cpp source/library/os_android/L39AndFileThread.cpp)
    target_link_libraries(test_lib_l39_os_android PRIVATE pthread)
    target_link_options(test_lib_l39_os_android PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l39_os_android PRIVATE source)
    target_compile_options(test_lib_l39_os_android PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l39_os_android COMMAND test_lib_l39_os_android)
    add_executable(test_lib_l40_os_android tests/test_lib_l40_os_android.cpp source/library/os_android/L40AndMainService.cpp)
    target_link_libraries(test_lib_l40_os_android PRIVATE pthread)
    target_link_options(test_lib_l40_os_android PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l40_os_android PRIVATE source)
    target_compile_options(test_lib_l40_os_android PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l40_os_android COMMAND test_lib_l40_os_android)
    add_executable(test_lib_l41_os_android tests/test_lib_l41_os_android.cpp source/library/os_android/L41AndSystemInput.cpp)
    target_link_libraries(test_lib_l41_os_android PRIVATE pthread)
    target_link_options(test_lib_l41_os_android PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l41_os_android PRIVATE source)
    target_compile_options(test_lib_l41_os_android PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l41_os_android COMMAND test_lib_l41_os_android)
    add_executable(test_lib_l42_os_android tests/test_lib_l42_os_android.cpp source/library/os_android/L42AndMisc.cpp)
    target_link_libraries(test_lib_l42_os_android PRIVATE pthread)
    target_link_options(test_lib_l42_os_android PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l42_os_android PRIVATE source)
    target_compile_options(test_lib_l42_os_android PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l42_os_android COMMAND test_lib_l42_os_android)
    add_executable(test_lib_l44_os_base tests/test_lib_l44_os_base.cpp source/library/os_base/L44LibStringUtils.cpp)
    target_link_libraries(test_lib_l44_os_base PRIVATE)
    target_link_options(test_lib_l44_os_base PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l44_os_base PRIVATE source)
    target_compile_options(test_lib_l44_os_base PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l44_os_base COMMAND test_lib_l44_os_base)
    add_executable(test_lib_l46_war_media tests/test_lib_l46_war_media.cpp source/library/war_media/L46WarMedia.cpp)
    target_link_libraries(test_lib_l46_war_media PRIVATE pthread)
    target_link_options(test_lib_l46_war_media PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l46_war_media PRIVATE source)
    target_compile_options(test_lib_l46_war_media PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l46_war_media COMMAND test_lib_l46_war_media)
    add_executable(test_lib_l07_jpeg tests/test_lib_l07_jpeg.cpp source/library/jpeg/L07Jpeg.cpp)
    target_link_libraries(test_lib_l07_jpeg PRIVATE)
    target_link_options(test_lib_l07_jpeg PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l07_jpeg PRIVATE source)
    target_compile_options(test_lib_l07_jpeg PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l07_jpeg COMMAND test_lib_l07_jpeg)
    add_executable(test_lib_l08_jpeg tests/test_lib_l08_jpeg.cpp source/library/jpeg/L08Jpeg.cpp)
    target_link_libraries(test_lib_l08_jpeg PRIVATE)
    target_link_options(test_lib_l08_jpeg PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l08_jpeg PRIVATE source)
    target_compile_options(test_lib_l08_jpeg PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l08_jpeg COMMAND test_lib_l08_jpeg)
    add_executable(test_lib_l09_jpeg tests/test_lib_l09_jpeg.cpp source/library/jpeg/L09Jpeg.cpp)
    target_link_libraries(test_lib_l09_jpeg PRIVATE)
    target_link_options(test_lib_l09_jpeg PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l09_jpeg PRIVATE source)
    target_compile_options(test_lib_l09_jpeg PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l09_jpeg COMMAND test_lib_l09_jpeg)
    add_executable(test_lib_l10_jpeg tests/test_lib_l10_jpeg.cpp source/library/jpeg/L10Jpeg.cpp)
    target_link_libraries(test_lib_l10_jpeg PRIVATE)
    target_link_options(test_lib_l10_jpeg PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l10_jpeg PRIVATE source)
    target_compile_options(test_lib_l10_jpeg PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l10_jpeg COMMAND test_lib_l10_jpeg)
    add_executable(test_lib_l12_libpng tests/test_lib_l12_libpng.cpp source/library/libpng/L12Png.cpp)
    target_link_libraries(test_lib_l12_libpng PRIVATE)
    target_link_options(test_lib_l12_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l12_libpng PRIVATE source)
    target_compile_options(test_lib_l12_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l12_libpng COMMAND test_lib_l12_libpng)
    add_executable(test_lib_l14_libpng tests/test_lib_l14_libpng.cpp source/library/libpng/L14PngRutil.cpp)
    target_link_libraries(test_lib_l14_libpng PRIVATE)
    target_link_options(test_lib_l14_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l14_libpng PRIVATE source)
    target_compile_options(test_lib_l14_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l14_libpng COMMAND test_lib_l14_libpng)
    add_executable(test_lib_l17_libpng tests/test_lib_l17_libpng.cpp source/library/libpng/L17PngWutil.cpp)
    target_link_libraries(test_lib_l17_libpng PRIVATE)
    target_link_options(test_lib_l17_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l17_libpng PRIVATE source)
    target_compile_options(test_lib_l17_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l17_libpng COMMAND test_lib_l17_libpng)
    add_executable(test_lib_l18_libpng tests/test_lib_l18_libpng.cpp source/library/libpng/L18PngRead.cpp)
    target_link_libraries(test_lib_l18_libpng PRIVATE)
    target_link_options(test_lib_l18_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l18_libpng PRIVATE source)
    target_compile_options(test_lib_l18_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l18_libpng COMMAND test_lib_l18_libpng)
    add_executable(test_lib_l19_libpng tests/test_lib_l19_libpng.cpp source/library/libpng/L19PngRtran.cpp)
    target_link_libraries(test_lib_l19_libpng PRIVATE)
    target_link_options(test_lib_l19_libpng PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l19_libpng PRIVATE source)
    target_compile_options(test_lib_l19_libpng PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l19_libpng COMMAND test_lib_l19_libpng)
    add_executable(test_lib_l21_mpg123 tests/test_lib_l21_mpg123.cpp source/library/mpg123/L21Mpg123.cpp)
    target_link_libraries(test_lib_l21_mpg123 PRIVATE)
    target_link_options(test_lib_l21_mpg123 PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l21_mpg123 PRIVATE source)
    target_compile_options(test_lib_l21_mpg123 PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l21_mpg123 COMMAND test_lib_l21_mpg123)
    add_executable(test_lib_l22_mpg123 tests/test_lib_l22_mpg123.cpp source/library/mpg123/L22MpgReaders.cpp)
    target_link_libraries(test_lib_l22_mpg123 PRIVATE)
    target_link_options(test_lib_l22_mpg123 PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l22_mpg123 PRIVATE source)
    target_compile_options(test_lib_l22_mpg123 PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l22_mpg123 COMMAND test_lib_l22_mpg123)
    add_executable(test_lib_l24_mpg123 tests/test_lib_l24_mpg123.cpp source/library/mpg123/L24MpgFormat.cpp)
    target_link_libraries(test_lib_l24_mpg123 PRIVATE)
    target_link_options(test_lib_l24_mpg123 PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l24_mpg123 PRIVATE source)
    target_compile_options(test_lib_l24_mpg123 PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l24_mpg123 COMMAND test_lib_l24_mpg123)
    add_executable(test_lib_l25_mpg123 tests/test_lib_l25_mpg123.cpp source/library/mpg123/L25MpgParse.cpp)
    target_link_libraries(test_lib_l25_mpg123 PRIVATE)
    target_link_options(test_lib_l25_mpg123 PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l25_mpg123 PRIVATE source)
    target_compile_options(test_lib_l25_mpg123 PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l25_mpg123 COMMAND test_lib_l25_mpg123)
    add_executable(test_lib_l26_mpg123 tests/test_lib_l26_mpg123.cpp source/library/mpg123/L26MpgMisc.cpp)
    target_link_libraries(test_lib_l26_mpg123 PRIVATE)
    target_link_options(test_lib_l26_mpg123 PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l26_mpg123 PRIVATE source)
    target_compile_options(test_lib_l26_mpg123 PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l26_mpg123 COMMAND test_lib_l26_mpg123)
    add_executable(test_lib_l28_nv_libs tests/test_lib_l28_nv_libs.cpp source/library/nv_libs/L28NvEventQuat.cpp)
    target_link_libraries(test_lib_l28_nv_libs PRIVATE)
    target_link_options(test_lib_l28_nv_libs PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l28_nv_libs PRIVATE source)
    target_compile_options(test_lib_l28_nv_libs PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l28_nv_libs COMMAND test_lib_l28_nv_libs)
    add_executable(test_lib_l43_os_base tests/test_lib_l43_os_base.cpp source/library/os_base/L43LibInputZip.cpp)
    target_link_libraries(test_lib_l43_os_base PRIVATE)
    target_link_options(test_lib_l43_os_base PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l43_os_base PRIVATE source)
    target_compile_options(test_lib_l43_os_base PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l43_os_base COMMAND test_lib_l43_os_base)
    add_executable(test_lib_l48_zlib tests/test_lib_l48_zlib.cpp source/library/zlib/L48ZlibInf.cpp)
    target_link_libraries(test_lib_l48_zlib PRIVATE z)
    target_link_options(test_lib_l48_zlib PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l48_zlib PRIVATE source)
    target_compile_options(test_lib_l48_zlib PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l48_zlib COMMAND test_lib_l48_zlib)
    add_executable(test_lib_l31_openal tests/test_lib_l31_openal.cpp source/library/openal/L31AlEffect.cpp)
    target_link_libraries(test_lib_l31_openal PRIVATE)
    target_link_options(test_lib_l31_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l31_openal PRIVATE source)
    target_compile_options(test_lib_l31_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l31_openal COMMAND test_lib_l31_openal)
    add_executable(test_lib_l32_openal tests/test_lib_l32_openal.cpp source/library/openal/L32Alc.cpp)
    target_link_libraries(test_lib_l32_openal PRIVATE)
    target_link_options(test_lib_l32_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l32_openal PRIVATE source)
    target_compile_options(test_lib_l32_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l32_openal COMMAND test_lib_l32_openal)
    add_executable(test_lib_l34_openal tests/test_lib_l34_openal.cpp source/library/openal/L34AlBufferFilter.cpp)
    target_link_libraries(test_lib_l34_openal PRIVATE)
    target_link_options(test_lib_l34_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l34_openal PRIVATE source)
    target_compile_options(test_lib_l34_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l34_openal COMMAND test_lib_l34_openal)
    add_executable(test_lib_l35_openal tests/test_lib_l35_openal.cpp source/library/openal/L35AlHelpers.cpp)
    target_link_libraries(test_lib_l35_openal PRIVATE)
    target_link_options(test_lib_l35_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l35_openal PRIVATE source)
    target_compile_options(test_lib_l35_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l35_openal COMMAND test_lib_l35_openal)
    add_executable(test_lib_l36_openal tests/test_lib_l36_openal.cpp source/library/openal/L36AlConfigListener.cpp)
    target_link_libraries(test_lib_l36_openal PRIVATE)
    target_link_options(test_lib_l36_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l36_openal PRIVATE source)
    target_compile_options(test_lib_l36_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l36_openal COMMAND test_lib_l36_openal)
    add_executable(test_lib_l37_openal tests/test_lib_l37_openal.cpp source/library/openal/L37AlBackends.cpp)
    target_link_libraries(test_lib_l37_openal PRIVATE)
    target_link_options(test_lib_l37_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l37_openal PRIVATE source)
    target_compile_options(test_lib_l37_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l37_openal COMMAND test_lib_l37_openal)
    add_executable(test_lib_l38_openal tests/test_lib_l38_openal.cpp source/library/openal/L38AlEffects2.cpp)
    target_link_libraries(test_lib_l38_openal PRIVATE)
    target_link_options(test_lib_l38_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l38_openal PRIVATE source)
    target_compile_options(test_lib_l38_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l38_openal COMMAND test_lib_l38_openal)
    add_executable(test_lib_l33_openal tests/test_lib_l33_openal.cpp source/library/openal/L33AlSource.cpp)
    target_link_libraries(test_lib_l33_openal PRIVATE)
    target_link_options(test_lib_l33_openal PRIVATE -Wl,--unresolved-symbols=ignore-in-object-files)
    target_include_directories(test_lib_l33_openal PRIVATE source)
    target_compile_options(test_lib_l33_openal PRIVATE -UNDEBUG)
    add_test(NAME test_lib_l33_openal COMMAND test_lib_l33_openal)
endif()
