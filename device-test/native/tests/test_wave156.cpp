// Differential A/B wave 156: audit ulang sisa
// sesudah wave155 menilai ulang kantong
// blanket-label (preseden wave140-155) dan
// jujur -- CdStreamSync (144, TU asal
// IOP/cdstream/eecdstream_osw.cpp, rev
// source/game/Core/CdStreamOsw.cpp) +
// CPlayerInfo::BlowUpRCBuggy (152, TU asal
// Core/player.cpp, rev
// source/game/Core/PlayerInfo.cpp) = 2 simbol,
// 296 byte, 2 badan, 2 case. HEAD 77d1417
// (wave155), verified 12.636/18.265 (69,18%),
// cases 15.345, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.319 baris / 1.295 nama
// unik / 889.284 byte, semuanya `reversed`;
// sesudah file ini 1.317 / 1.293 / 888.988,
// cases 15.345 -> 15.347. Rekonsiliasi: klaim
// DT_TEST menutup 16.946 baris (12.636 verified
// + 4.310 reversed menunggu lulus perangkat);
// sesudah file ini 16.948 (12.636 + 4.312).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan kedua simbol
// di bawah tidak ada di case tak-terlihat mana
// pun. Masing-masing tepat 1 baris ledger.
//
// Penilaian ulang (alasan baru terhadap label
// blanket CdStream dan CPlayerInfo di daftar
// hindari wave39-155; CdStreamSync tidak pernah
// ditolak per simbol -- hanya disebut kandidat
// wave69-71 lalu kena label keluarganya -- dan
// BlowUpRCBuggy kandidat eksplisit header
// wave153-155 yang selama ini hanya dilabeli
// "mahal virtual/FocusPed", belum pernah
// ditolak karena direct-bl/gate): badan
// CdStreamSync bukan orkestrasi CdStream --
// gpReadInfo dimuat sekali (adrp langsung
// 0x8EAA18, bukan GOT), info = gpReadInfo +
// cid*0x30 (cid bertanda, smaddl), tepat 3 sink
// PLT OS_MutexObtain(info.mutex +0x20) -> bila
// info.size (+0x04) bukan nol: sync (+0x11)=1,
// OS_MutexRelease(mutex dimuat ulang),
// OS_SemaphoreWait(info.semaphore +0x18),
// loading (+0x12)=0; bila nol: loading=0 lalu
// OS_MutexRelease; return info.error (+0x14)
// dimuat sesudah sink terakhir. Basis
// gpReadInfo di-cache di register (mutasi
// menukar global di sink mana pun tidak
// mengubah info yang dipakai -- diskrip).
// Badan BlowUpRCBuggy bukan orkestrasi
// CPlayerInfo -- pRemoteVehicle (this+0xE0)
// null -> ret; byte kendaraan +0x29 bit 3
// menyala -> ret; sink PLT
// CRemote::TakeRemoteControlledCarFromPlayer
// (blowUp & 1); bila bit 0 argumen mentah
// menyala: pRemoteVehicle DIMUAT ULANG
// (mutasi TakeRemote teramati), vtbl kendaraan
// slot byte 0x150 dipanggil tail (this =
// kendaraan hasil muat-ulang, arg1 = FocusPed
// inline: CHID::currentInstanceIndex == 1 ?
// CWorld::Players[1].pPed :
// Players[PlayerInFocus].pPed, stride Players
// 0x1D8, pPed +0x00, arg2 = 0). Callback
// virtual adalah literal perekam di fabrikasi
// vtbl per sisi (slot lain sentinel pola).
// Seluruh kedua badan teramati persis di
// perekam GOT kedua DSO + fabrikasi per sisi +
// global di-seed in-place per sisi; isi
// seberang sink (Obtain/Release/Wait/
// TakeRemote sungguhan, termasuk hasil kembali
// preset perekam yang diabaikan badan) tidak
// diklaim. Byte fabrikasi di luar field/global
// tidak disentuh badan (sentinel + hash
// fabrikasi di oracle). Tanpa cek null
// gpReadInfo CdStreamSync (crash saat mutex
// dibaca -- tidak diskrip), tanpa cek batas cid
// (cid -1/2 diskrip di dalam fabrikasi
// berpenyangga, cid jauh tidak), tanpa cek null
// pRemoteVehicle hasil muat-ulang BlowUp
// (crash saat vtbl dibaca -- tidak diskrip),
// tanpa cek batas PlayerInFocus (hanya 0/1
// diskrip; indeks lain membaca di luar Players
// 944 byte -- tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev:
// badan rev CdStreamSync 0x94 byte, BlowUp
// 0x94 byte, setara modulo frame/urutan muat
// yang tak teramati -- rev memuat mutex
// Release sebelum store sync/loading dan
// memuat PlayerInFocus sebelum membandingkan
// HID, tanpa sink di antara muat dan store/
// banding itu): orig CdStreamSync 0x38AE10:
// adrp 0x8EA000, ldr x19,[x8,#0xA18]
// (gpReadInfo 0x8EAA18 adrp langsung), sxtw
// cid, smaddl info=cid*0x30+gpReadInfo, ldr
// x8,[x21,#0x20]! (mutex, x21=info+0x20), bl
// PLT OS_MutexObtain (JUMP_SLOT 0x83FBF8,
// _Z14OS_MutexObtainPv), ldur w8,[x21,#-0x1C]
// (size +0x04), cbz cabang nol; madd info
// ulang dari basis cache, strb 1,[info,#0x11],
// ldr x0,[x21] (mutex muat ulang), bl PLT
// OS_MutexRelease (0x83F238), ldr
// x0,[info,#0x18], bl PLT OS_SemaphoreWait
// (0x843B80), strb wzr,[info,#0x12]; cabang
// nol strb wzr loading lalu Release yang sama;
// madd info ulang, ldr w0,[info,#0x14], ret.
// Orig BlowUp 0x4F0B50: ldr x8,[this,#0xE0],
// cbz ret, ldrb w8,[x8,#0x29], tbnz #3 ret,
// and w0,arg,#1, bl PLT TakeRemote (JUMP_SLOT
// 0x849818), tbz arg,#0 ret, ldr x0,[this,#0xE0]
// (muat ulang), ldr x8,[x0] (vtbl), ldr
// x9,[GOT 0x851340] (GLOB_DAT ->
// currentInstanceIndex 0x8BE728), ldr
// x3,[x8,#0x150], ldr w9,[x9], ldr
// x8,[GOT 0x84E7A8] (GLOB_DAT -> Players
// 0xBDC738), cmp w9,#1, b.ne cabang fokus:
// add x8,Players,#0x1D8; cabang fokus ldr
// x9,[GOT 0x8516D8] (GLOB_DAT -> PlayerInFocus
// 0xBDCAE8), ldrb w9,[x9], madd
// x8=focus*0x1D8+Players; ldr x1,[x8] (pPed),
// mov w2,wzr, tail br x3. Tanpa divergensi
// terbukti, tanpa fix source gelombang ini.
// Sink GOT diganti perekam kedua DSO (rev
// dicoba nama rev_ + nama polos, semua slot
// bernama itu dipatch dan dipulihkan sesudah
// case; kode lain pemakai slot tidak jalan
// selama case kecuali kode test sendiri yang
// berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot/global rev
// hilang, slot GOT data orig tidak menunjuk
// storage global ledger, atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+0x8EAA18 (gpReadInfo) +
// base+0xBDC738 (Players, hanya slot pPed
// [0]/[1] yang di-seed dan dipulihkan) +
// base+0x8BE728 (currentInstanceIndex) +
// base+0xBDCAE8 (PlayerInFocus), bukan slotnya
// yang dipatch; rev via revNamedFn
// rev__ZL10gpReadInfo / rev__ZN6CWorld7PlayersE
// / rev__ZN4CHID20currentInstanceIndexE /
// rev__ZN6CWorld13PlayerInFocusE; semuanya
// kedua sisi disimpan dan dipulihkan utuh
// sesudah case (Players hanya dua slot pPed
// yang disentuh file ini). Asimetri dinyatakan:
// alamat storage global + fabrikasi berbeda
// antar sisi secara inheren, perekam hanya
// mencatat tag fabrikasi + isi/hash persis.
// Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): CdStreamSync 11 size
// 0->5 di Obtain (jalur Wait), 12 size 5->0 di
// Obtain (tanpa Wait), 13 mutex ditukar MUT2 di
// Obtain (Release melihatnya), 14 semaphore
// ditukar SEM2 di Obtain (Wait melihatnya), 15
// error ditukar 777 di Obtain (return 777), 16
// gpReadInfo ditukar array ALT di Obtain (basis
// cache: badan tetap info lama, akhir ALT), 17
// loading ditukar 0 di Obtain (ditimpa 0), 18
// reentransi CdStreamSync cid sama di Obtain
// pertama (bersarang penuh, luar lanjut), 21
// semaphore ditukar SEM2 di Release (Wait
// melihatnya), 22 error ditukar 777 di Release,
// 23 size ditukar 0 di Release (gate tidak
// dibaca ulang, Wait tetap), 24 sync ditukar 0
// di Release (akhir 0), 25 loading ditukar 1 di
// Release jalur Wait (ditimpa 0 sesudah Wait),
// 26 loading ditukar 1 di Release jalur nol
// (akhir 1, store sudah lewat), 31 error
// ditukar 777 di Wait, 32 loading ditukar 1 di
// Wait (ditimpa 0), 33 sync ditukar 0 di Wait,
// 34 reentransi CdStreamSync di Wait pertama,
// 35 gpReadInfo ditukar ALT di Wait (return
// error info cache), 36 mutex ditukar MUT2 di
// Wait (akhir MUT2). BlowUp 111 pRemoteVehicle
// ditukar VEH1 di TakeRemote (virtual VEH1),
// 112 currentInstanceIndex ditukar 1 di
// TakeRemote (PED1), 113 PlayerInFocus ditukar
// 1 di TakeRemote (PED1), 114 Players[0].pPed
// ditukar PED2 di TakeRemote, 115
// Players[1].pPed ditukar PED2 di TakeRemote
// (HID=1), 116 bit 3 kendaraan diset di
// TakeRemote (gate tidak dibaca ulang, virtual
// tetap), 117 slot vtbl 0x150 ditukar perekam
// alt di TakeRemote, 118 reentransi BlowUp di
// TakeRemote pertama (bersarang Take+virtual,
// luar virtual lagi), 121 pRemoteVehicle
// ditukar VEH1 di callback virtual (akhir
// VEH1), 122 currentInstanceIndex ditukar 1 di
// callback (akhir 1), 123 reentransi BlowUp di
// callback pertama, 124 Players[0].pPed
// ditukar PED2 di callback. Jadwal/reload lain
// tidak diskrip.
//
// Yang ditolak gelombang ini:
// RenderQueue::Initialize 144 (direct-bl ctor
// RenderQueue 0x266F94 se-TU sesudah operator
// new 0x430 -- TERAMATI disasm gelombang ini,
// ditolak per simbol; thread launch seberang
// ctor juga tidak diklaim), CdStreamOpen 148
// (loop slot + strcpy + quirk slot 32 OOB,
// mahal), CdStreamRemoveImages 148 (loop
// gNumChannels orkestrasi Sync per kanal),
// CdStreamShutdown 172 / CdStreamRead 200 /
// CdStreamInitThread+Thread+Init (orkestrasi
// CdStream sisa), CPlayerInfo Clear 260 /
// StreamParachuteWeapon 296 / Save 332
// (orkestrasi CPlayerInfo sisa),
// CPlayerSkin::Shutdown 16 (forwarding gate
// RemoveTxdSlot(m_txdSlot), CPlayerSkin),
// CPlayerSkin::EndFrontendSkinEdit 4 (skeleton
// ret), Pump_SwapBuffers 88 (Idle direct-bl
// 0x4D8E60 se-TU, ditolak wave154 per simbol),
// CCustomRoadsignMgr::SetupRoadsignAtomic 84
// (CreateRoadsignTexture direct-bl 0x6C9168
// se-TU, ditolak wave154 per simbol),
// CSkidmarks::Shutdown 40 (daftar hindari
// wave151), CGlass::Update 64 (CGlass),
// CWaterLevel::HandleBeachToysStuff 72
// (WaterLevel), emu_DropAltRenderTarget 76
// (EmuRenderTarget), RQ_Command_rqCleanup 108
// (RQ), OALSource::Pause 36 (gate ObtainSource
// direct-bl se-TU + alSourcePause, OpenAL),
// RasterCreatePostEffects 40 (gate return
// ext_RwRasterCreate + load depth camRaster,
// PostEffects), RQ_Command_rqSwapBuffers 4 /
// rqDebugMarker 12 (gate tail/glHint, RQ),
// CCollision::SortOutCollisionAfterLoad 48
// (orkestrasi sink murni, CCollision sisa),
// CPlantMgr::_ColEntityCache_Remove 48 (gate
// direct-bl FindInCache/ReleaseEntry se-TU,
// PlantMgr), CShopping::FindSectionInSection 68
// (gate && dua direct-bl FindSection se-TU,
// Shopping), CStreaming::LoadZoneVehicle 60 /
// LoadSceneCollision 64 / GetDiscInDrive 148
// (orkestrasi sink + direct-bl se-TU, CStreaming
// sebagai klaim), HDSkipInputData 16
// (forwarding gate Seek + handle global),
// finish_input_pass 20 / reset_marker_reader
// 32 / finish_output_pass 60 / start_pass_main
// 72 / start_pass_prep 72 / reset_input_
// controller 88 / start_pass_dpost 140 /
// post_process_1pass 148 / process_data_simple
// _main 184 / read_restart_marker 188 (jpeg
// controller), CRenderer::RenderFadingInUnder
// waterEntities 24 / RenderFadingInEntities 60
// (Renderer, direct-bl ext_ se-TU, ditolak
// wave140), CWaterLevel::ChangeWaterConfigura
// tion 32 (gate + direct-bl, WaterLevel),
// Java_..._NativeNotifyNetworkChange 56 (gate
// OS_ApplicationEvent, ditolak wave32),
// CEntity::UpdateRpHAnim 80 /
// PreRenderForGlassWindow 84 (metode state
// Entity, ditolak wave145), CWaterLevel::
// Shutdown 96 (state tekstur global, ditolak
// wave145), SetIfInteriorIplIsRequired 108
// (IplStore), CProjectileInfo::RemoveNotAdd 112
// (dispatch Projectile), JPegCompressScreenTo
// File 120 / ToBuffer 128 (direct-bl
// JPegCompressScreen se-TU), JPegDecompressTo
// VramFromBuffer 164 (direct-bl + memcpy
// 0x32000 + global FrontEndMenuManager),
// JPegCompressScreen 292 (orkestrasi kompresi),
// PluginAttach 184 (rantai orkestrasi 16
// PluginAttach), DoGameRestart 240 / DoGameState
// 800 (orkestrasi GameState), load_file 320 (nv
// libs + alokasi + AAsset/ftell), CEntity::Add
// 76 (gate direct-bl GetBoundRect/Add(rect)
// se-TU), C3dMarkers::PlaceMarkerSet 72 (gate
// direct-bl PlaceMarker se-TU), Interior_c::
// Furnish 64 (dispatch direct-bl) / Exit 84
// (direct-bl Unfurnish) / Bedroom 148 / Lounge
// 156+168 / Shop 172 (Interior dispatch),
// TheGame 48 / Render2dStuffAfterFade 52 /
// RenderMenus 68 / InitialiseGame 68 /
// DoRWStuffEndOfFrame 72 (orkestrasi Main),
// CWeapon::InitialiseWeapons 60 /
// ShutdownWeapons 44 / UpdateWeapons 28
// (orkestrasi sink), CEntity::SetModelIndex 52
// (gate direct-bl), RxRenderStateVectorGet
// DefaultRenderStateVector 104 (gate p2core/
// RwRenderState), _rwGLHandleBlend 248
// (RwRenderState), ClumpCollisionStreamRead 272
// (ColStore + alokasi CColModel + scratchpad),
// android_sigaction 124 (NVEvent + tabel
// callback old_sa), ES2RQShaderBinding::Setup
// 44 (RQ), VerifyContext 164 / ReleaseContext
// 292 (OpenAL), CShadows::SetRenderModeFor
// ShadowType 148 (dispatch render-state murni,
// ditolak wave145 tanpa alasan baru),
// SetTargetCoords 156 (EmuRenderTarget +
// gradeBlur, ditolak wave145 tanpa alasan baru),
// ClumpAtomicGtaStreamRead 268 (8 sink stream,
// ditolak wave145 tanpa alasan baru),
// CDecisionMakerTypes::LoadEventIndices 288
// (sink file + sscanf tanpa cek batas, ditolak
// wave144 tanpa alasan baru), WorldSectorRender
// 304 (traversal callback, ditolak wave144
// tanpa alasan baru), HeapFreeBlocksNewEntry
// 220 (p2core), MOB_ConfigValueStr_KeyStr 200
// (OpenAL), CreateCarColourTexture 248
// (CFileLoader), saudara SetCustomCarPlateCB 56
// + AfterUpgradeCB 52 (traversal murni, ditolak
// wave127), CObject::CObject C1/C2 64 (gate:
// base ctor PLT + direct-bl Init), CHud::
// Initialise 244 / RenderEffects 236 /
// Render2dStuff 296 / FrontendIdle 304
// (orkestrasi sink murni), CPedStats::
// Initialise 144 (direct-bl LoadPedStats/
// LoadDefaultDecisionMaker), FurnitureManager
// _c::Init 184 (loop pool + direct-bl
// LoadFurniture), _CalcDistanceSqrToEntity 184
// (PlantMgr, wave138), GetNearestDistanceOf
// PedSphere 204 (Camera), openglDefaultAtomic
// ReinstanceCB 64 / pipeline init 80/88 /
// DrawStored 116 (pipeline), InitializeShader
// Closet 64 (ImplShader), RemoveRefsForAtomic
// 16 / GetGTA3ImgSize 12 (forwarding gate),
// CStreaming::RequestSpecialChar 8 (gate
// direct tail RequestSpecialModel se-TU),
// CAEAudioHardware::LoadSoundBank 20 /
// LoadSound 20 / PlayTrack 24 /
// StartTrackPlayback 32 (gate member sink,
// CAEAudioHardware), CCustomBuildingRenderer::
// Shutdown 20 / Initialise 36 (direct-bl
// CreatePipe/DestroyPipe se-TU), GetModelFrom
// Name 20 (tail gate + store global),
// CFileMgr::CloseFile 28 (gate sink, ditolak
// wave149), CFileLoader::AddTexDictionaries 28
// (tail gate, CFileLoader), CPostEffects::
// NightVisionSetLights 40 / InfraredVision*
// Lights 40 (gate ext_ sink, PostEffects),
// textureCompare 40 (staticOffsets null orig,
// beban dari alamat 0x8, ditolak wave149),
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, CFileLoader/Interior
// SetupPeds-UpdatePeds 132 direct-bl), dan sisa
// daftar hindari wave39-155 utuh (CCheat,
// NVEvent/AppEventHandler/RsEventHandler,
// RwIm2D/CFont, jpeg controller/wrapper selain
// badan daun callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers/Initialize selain badan daun
// rqShutdown wave151 + Kill wave155, CdStream
// selain Sync ini/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/
// fluff selain badan daun Shutdown wave152,
// Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors selain badan daun ShutDown wave152,
// im3dpipe, callback traversal Clump/Ped/Models,
// CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel, CFileLoader, CAEAudioHardware
// selain PauseAllSounds wave154, p2core, MP3Bank,
// AEStream, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150, Shopping,
// D0 deleting-dtor, CRope/CRopes, CCollision
// sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo selain DeletePlayerSkin wave150 +
// LoadPlayerSkin wave151 + ArrestPlayer wave152
// + KillPlayer/SetPlayerSkin wave153 + BlowUp
// ini, Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World selain utilitas
// bebas + ProcessPedsAfterPreRender wave154,
// Roadsign selain Initialise wave155/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen,
// CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker selain DeleteMarkerObject wave141,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown,
// HandleSwimWake, FlowScreen::OnBack, CFileMgr::
// CloseFile gate, CAEStaticChannel::SetAudioBuffer,
// IsOnScreen, CGrassRenderer::FlushTriPlantBuffer
// gate, DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*,
// HasLoadTask/AddLoaderTask, RenderStuffInBuffer/
// CPlaneTrails::Render, CSkidmarks::Shutdown,
// SurfaceInfos_c::Init, Fx_c::Init,
// GetModelFromName, CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-155 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.317
// ala wave92/111/114/117-156;
// RenderQueue::Initialize 144 tetap ditolak
// direct-bl ctor tanpa alasan baru,
// CdStreamOpen 148 / CdStreamRemoveImages 148
// tetap mahal loop/OOB, Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 tetap ditolak direct-bl
// tanpa alasan baru, HDSkipInputData 16 tetap
// gate forwarding walau saudara callback
// tuntas, SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 tetap ditolak tanpa alasan baru,
// LoadEventIndices 288 / WorldSectorRender 304
// tetap ditolak tanpa alasan baru,
// jpeg_fdct_float 444 + jpeg_make_c_derived_tbl
// 644 + NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: gpReadInfo null CdStreamSync
// (crash saat mutex dibaca -- tidak diskrip),
// cid jauh di luar fabrikasi (tidak diskrip),
// pRemoteVehicle hasil muat-ulang null BlowUp
// (crash saat vtbl dibaca -- tidak diskrip),
// PlayerInFocus di luar 0/1 (baca di luar
// Players -- tidak diskrip), isi seberang sink
// tidak diklaim (perekam menggantikannya; sink
// sungguhan dan hasil kembali preset yang
// diabaikan badan), slot GOT/global rev di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip
// jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w156_cdstream_sync
//     _Z12CdStreamSynci
//     0x38AE10
//   w156_blow_up_rc_buggy
//     _ZN11CPlayerInfo13BlowUpRCBuggyEb
//     0x4F0B50
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave156 {

constexpr size_t kInfoSize = 0x30;
constexpr int kInfoSlots = 4; // cid -1..2
constexpr size_t kBufSize = 0x20;
constexpr size_t kThisSize = 0xF0;
constexpr size_t kRemoteOff = 0xE0;
constexpr size_t kVehSize = 0x40;
constexpr size_t kFlagOff = 0x29;
constexpr int kVtblSlots = 43; // 0x158/8, slot 0x150 idx 42
constexpr size_t kPlayersStride = 0x1D8;
enum Claim { kSync = 0, kBlow = 1 };

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}

alignas(8) static unsigned char
    g_info[2][kInfoSlots][kInfoSize];
alignas(8) static unsigned char
    g_altInfo[2][kInfoSlots][kInfoSize];
alignas(8) static unsigned char g_mut[2][kInfoSlots][kBufSize];
alignas(8) static unsigned char g_sem[2][kInfoSlots][kBufSize];
alignas(8) static unsigned char g_this[2][kThisSize];
alignas(8) static unsigned char g_veh[2][2][kVehSize];
alignas(8) static void* g_vtbl[2][2][kVtblSlots];
alignas(8) static unsigned char g_ped[2][3][kBufSize];
void** g_gp[2] = {nullptr, nullptr};
unsigned char* g_players[2] = {nullptr, nullptr};
int* g_hid[2] = {nullptr, nullptr};
unsigned char* g_focus[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int cid = 1;
    int raw = 1;
};
Preset g_pre;
int g_obtainCount = 0, g_releaseCount = 0, g_waitCount = 0;
int g_takeCount = 0, g_virtCount = 0, g_virtAltCount = 0;

void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
int intAt(unsigned char* base, size_t off) {
    int v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setIntAt(unsigned char* base, size_t off, int v) {
    std::memcpy(base + off, &v, sizeof v);
}
unsigned char* infoAt(int side, int cid) {
    return g_info[side][cid + 1];
}

int rec_Virtual(void* veh, void* ped, int arg);
int rec_VirtualAlt(void* veh, void* ped, int arg);

void seedAll(int side) {
    const int sizes[kInfoSlots] = {0, 0, 5, 0};
    const int errors[kInfoSlots] = {-1, 7, 0xFE, 42};
    for (int i = 0; i < kInfoSlots; ++i) {
        for (size_t j = 0; j < kInfoSize; ++j) {
            g_info[side][i][j] =
                (unsigned char)((j * 19 + i * 7 + 3) & 0xFF);
            g_altInfo[side][i][j] =
                (unsigned char)((j * 23 + i * 11 + 9) & 0xFF);
        }
        setIntAt(g_info[side][i], 0x04, sizes[i]);
        g_info[side][i][0x11] = 0; // sync
        g_info[side][i][0x12] = 1; // loading
        setIntAt(g_info[side][i], 0x14, errors[i]);
        setPtrAt(g_info[side][i], 0x18, g_sem[side][i]);
        setPtrAt(g_info[side][i], 0x20, g_mut[side][i]);
        setIntAt(g_altInfo[side][i], 0x04, 99);
        g_altInfo[side][i][0x11] = 1;
        g_altInfo[side][i][0x12] = 1;
        setIntAt(g_altInfo[side][i], 0x14, 777);
        setPtrAt(g_altInfo[side][i], 0x18, nullptr);
        setPtrAt(g_altInfo[side][i], 0x20,
                 reinterpret_cast<void*>(
                     static_cast<uintptr_t>(0xDEAD0000u)));
        for (size_t j = 0; j < kBufSize; ++j) {
            g_mut[side][i][j] =
                (unsigned char)((j * 29 + i * 13 + 5) & 0xFF);
            g_sem[side][i][j] =
                (unsigned char)((j * 31 + i * 17 + 7) & 0xFF);
        }
    }
    *g_gp[side] = g_info[side][1]; // cid 0
    for (size_t j = 0; j < kThisSize; ++j)
        g_this[side][j] = (unsigned char)((j * 17 + 9) & 0xFF);
    setPtrAt(g_this[side], kRemoteOff, g_veh[side][0]);
    for (int i = 0; i < 2; ++i) {
        for (size_t j = 0; j < kVehSize; ++j)
            g_veh[side][i][j] =
                (unsigned char)((j * 37 + i * 41 + 1) & 0xFF);
        setPtrAt(g_veh[side][i], 0, g_vtbl[side][i]);
        g_veh[side][i][kFlagOff] = 0;
        for (int j = 0; j < kVtblSlots; ++j)
            g_vtbl[side][i][j] = reinterpret_cast<void*>(
                static_cast<uintptr_t>(0xDEAD1000u + j * 16));
        g_vtbl[side][i][42] =
            reinterpret_cast<void*>(&rec_Virtual);
    }
    for (int i = 0; i < 3; ++i)
        for (size_t j = 0; j < kBufSize; ++j)
            g_ped[side][i][j] =
                (unsigned char)((j * 43 + i * 19 + 3) & 0xFF);
    setPtrAt(g_players[side], 0, g_ped[side][0]);
    setPtrAt(g_players[side], kPlayersStride, g_ped[side][1]);
    *g_hid[side] = 0;
    *g_focus[side] = 0;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    if (p == reinterpret_cast<const void*>(&rec_Virtual))
        return "VIRTUAL";
    if (p == reinterpret_cast<const void*>(&rec_VirtualAlt))
        return "VIRTUALALT";
    if (p == g_this[g_side]) return "THIS";
    if (p == g_info[g_side][1]) return "INFO";
    if (p == g_altInfo[g_side][1]) return "ALT";
    for (int i = 0; i < kInfoSlots; ++i) {
        if (p == g_mut[g_side][i]) return "MUT" + num(i - 1);
        if (p == g_sem[g_side][i]) return "SEM" + num(i - 1);
    }
    for (int i = 0; i < 2; ++i) {
        if (p == g_veh[g_side][i]) return "VEH" + num(i);
        if (p == g_vtbl[g_side][i]) return "VTBL" + num(i);
    }
    for (int i = 0; i < 3; ++i)
        if (p == g_ped[g_side][i]) return "PED" + num(i);
    return "asing";
}
std::string cdSnap() {
    std::string s = "gp=" + ptrTag(*g_gp[g_side]);
    for (int i = 0; i < kInfoSlots; ++i) {
        unsigned char* in = g_info[g_side][i];
        s += ",info" + num(i - 1) +
             "(size=" + num(intAt(in, 0x04)) +
             ",sync=" + num(in[0x11]) +
             ",loading=" + num(in[0x12]) +
             ",error=" + num(intAt(in, 0x14)) +
             ",sem=" + ptrTag(ptrAt(in, 0x18)) +
             ",mut=" + ptrTag(ptrAt(in, 0x20)) + ")";
    }
    return s;
}
std::string blowSnap() {
    std::string s =
        "remote=" + ptrTag(ptrAt(g_this[g_side], kRemoteOff)) +
        ",hid=" + num(*g_hid[g_side]) +
        ",focus=" + num(*g_focus[g_side]) +
        ",ped0=" + ptrTag(ptrAt(g_players[g_side], 0)) +
        ",ped1=" +
        ptrTag(ptrAt(g_players[g_side], kPlayersStride));
    for (int i = 0; i < 2; ++i)
        s += ",veh" + num(i) +
             "(flag=" + num(g_veh[g_side][i][kFlagOff]) +
             ",slot150=" + ptrTag(g_vtbl[g_side][i][42]) + ")";
    return s;
}
std::string fabHash() {
    std::string s;
    for (int i = 0; i < kInfoSlots; ++i) {
        s += hashBytes(g_info[g_side][i], 0x04) + "/" +
             hashBytes(g_info[g_side][i] + 0x08, 0x09) + "/" +
             hashBytes(g_info[g_side][i] + 0x13, 0x01) + "/" +
             hashBytes(g_info[g_side][i] + 0x28, 0x08) + "/" +
             hashBytes(g_altInfo[g_side][i], kInfoSize) + "/" +
             hashBytes(g_mut[g_side][i], kBufSize) + "/" +
             hashBytes(g_sem[g_side][i], kBufSize) + ";";
    }
    s += hashBytes(g_this[g_side], kRemoteOff) + "/" +
         hashBytes(g_this[g_side] + kRemoteOff + sizeof(void*),
                   kThisSize - kRemoteOff - sizeof(void*)) +
         ";";
    for (int i = 0; i < 2; ++i) {
        s += hashBytes(g_veh[g_side][i] + sizeof(void*),
                       kFlagOff - sizeof(void*)) +
             "/" +
             hashBytes(g_veh[g_side][i] + kFlagOff + 1,
                       kVehSize - kFlagOff - 1) +
             "/";
        for (int j = 0; j < kVtblSlots; ++j) {
            if (j == 42) continue;
            s += hashBytes(reinterpret_cast<const unsigned char*>(
                               &g_vtbl[g_side][i][j]),
                           sizeof(void*));
        }
        s += ";";
    }
    for (int i = 0; i < 3; ++i)
        s += hashBytes(g_ped[g_side][i], kBufSize) + ";";
    return s;
}
void dumpSyncState(int ret) {
    out("state ret=" + num(ret) +
        " obtain=" + num(g_obtainCount) +
        " release=" + num(g_releaseCount) +
        " wait=" + num(g_waitCount) + " " + cdSnap() +
        " fabHash=" + fabHash());
}
void dumpBlowState() {
    out("state take=" + num(g_takeCount) +
        " virt=" + num(g_virtCount) +
        " virtAlt=" + num(g_virtAltCount) + " " + blowSnap() +
        " fabHash=" + fabHash());
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-36, 111-124. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    unsigned char* in = infoAt(g_side, g_pre.cid);
    switch (mode) {
    case 11:
        setIntAt(in, 0x04, 5);
        break;
    case 12: case 23:
        setIntAt(in, 0x04, 0);
        break;
    case 13: case 36:
        setPtrAt(in, 0x20, g_mut[g_side][3]);
        break;
    case 14: case 21:
        setPtrAt(in, 0x18, g_sem[g_side][3]);
        break;
    case 15: case 22: case 31:
        setIntAt(in, 0x14, 777);
        break;
    case 16: case 35:
        *g_gp[g_side] = g_altInfo[g_side][1];
        break;
    case 17:
        in[0x12] = 0;
        break;
    case 18: case 34: { // reentransi CdStreamSync
        using Fn = int (*)(int);
        reinterpret_cast<Fn>(g_claimFn[kSync][g_side])(
            g_pre.cid);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 24: case 33:
        in[0x11] = 0;
        break;
    case 25: case 26: case 32:
        in[0x12] = 1;
        break;
    case 111: case 121:
        setPtrAt(g_this[g_side], kRemoteOff, g_veh[g_side][1]);
        break;
    case 112: case 122:
        *g_hid[g_side] = 1;
        break;
    case 113:
        *g_focus[g_side] = 1;
        break;
    case 114: case 124:
        setPtrAt(g_players[g_side], 0, g_ped[g_side][2]);
        break;
    case 115:
        setPtrAt(g_players[g_side], kPlayersStride,
                 g_ped[g_side][2]);
        break;
    case 116:
        g_veh[g_side][0][kFlagOff] |= 8;
        break;
    case 117:
        g_vtbl[g_side][0][42] =
            reinterpret_cast<void*>(&rec_VirtualAlt);
        break;
    case 118: case 123: { // reentransi BlowUpRCBuggy
        using Fn = void (*)(void*, int);
        reinterpret_cast<Fn>(g_claimFn[kBlow][g_side])(
            g_this[g_side], g_pre.raw);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    default:
        break;
    }
}
void tryMutate(int lo, int hi) {
    if (!g_pre.mutated && g_pre.mutateMode >= lo &&
        g_pre.mutateMode <= hi)
        doMutate(g_pre.mutateMode);
}
bool recActive() { return g_inClaim && !g_inRecorder; }

int rec_OS_MutexObtain(void* mutex) {
    if (!recActive()) return 0;
    ++g_obtainCount;
    g_inRecorder = true;
    out("OS_MutexObtain[sink](mutex=" + ptrTag(mutex) + "," +
        cdSnap() + ")");
    g_inRecorder = false;
    if (g_obtainCount == 1) tryMutate(11, 18);
    return 0x111;
}
int rec_OS_MutexRelease(void* mutex) {
    if (!recActive()) return 0;
    ++g_releaseCount;
    g_inRecorder = true;
    out("OS_MutexRelease[sink](mutex=" + ptrTag(mutex) + "," +
        cdSnap() + ")");
    g_inRecorder = false;
    if (g_releaseCount == 1) tryMutate(21, 26);
    return 0x222;
}
int rec_OS_SemaphoreWait(void* sem) {
    if (!recActive()) return 0;
    ++g_waitCount;
    g_inRecorder = true;
    out("OS_SemaphoreWait[sink](sem=" + ptrTag(sem) + "," +
        cdSnap() + ")");
    g_inRecorder = false;
    if (g_waitCount == 1) tryMutate(31, 36);
    return 0x333;
}
int rec_TakeRemote(int arg) {
    if (!recActive()) return 0;
    ++g_takeCount;
    g_inRecorder = true;
    out("TakeRemote[sink](arg=" + num(arg) + "," + blowSnap() +
        ")");
    g_inRecorder = false;
    if (g_takeCount == 1) tryMutate(111, 118);
    return 0x444;
}
int rec_Virtual(void* veh, void* ped, int arg) {
    if (!recActive()) return 0;
    ++g_virtCount;
    g_inRecorder = true;
    out("Virtual150[sink](veh=" + ptrTag(veh) +
        ",ped=" + ptrTag(ped) + ",arg=" + num(arg) + "," +
        blowSnap() + ")");
    g_inRecorder = false;
    if (g_virtCount == 1) tryMutate(121, 124);
    return 0x555;
}
int rec_VirtualAlt(void* veh, void* ped, int arg) {
    if (!recActive()) return 0;
    ++g_virtAltCount;
    g_inRecorder = true;
    out("Virtual150Alt[sink](veh=" + ptrTag(veh) +
        ",ped=" + ptrTag(ped) + ",arg=" + num(arg) + "," +
        blowSnap() + ")");
    g_inRecorder = false;
    return 0x666;
}

// ------------------------------------------------------------ GOT patch
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}
struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        ok = true;
        return true;
    }
    void restore() {
        if (ok && slot) *slot = old;
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    // Global kedua sisi disimpan/dipulihkan utuh
    // (Players hanya slot pPed [0]/[1]).
    void* savedGp[2] = {};
    void* savedPed[2][2] = {};
    int savedHid[2] = {};
    unsigned char savedFocus[2] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int side = 0; side < 2; ++side) {
                *g_gp[side] = savedGp[side];
                setPtrAt(g_players[side], 0, savedPed[side][0]);
                setPtrAt(g_players[side], kPlayersStride,
                         savedPed[side][1]);
                *g_hid[side] = savedHid[side];
                *g_focus[side] = savedFocus[side];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_Z12CdStreamSynci",
        "_ZN11CPlayerInfo13BlowUpRCBuggyEb"};
    const uintptr_t addr[2] = {0x38AE10u, 0x4F0B50u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w156 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w156 orig alamat ledger");
    if (!ok) return false;
    g_gp[0] = reinterpret_cast<void**>(base + 0x8EAA18);
    g_players[0] =
        reinterpret_cast<unsigned char*>(base + 0xBDC738);
    g_hid[0] = reinterpret_cast<int*>(base + 0x8BE728);
    g_focus[0] =
        reinterpret_cast<unsigned char*>(base + 0xBDCAE8);
    // Slot GOT data orig BlowUp harus menunjuk
    // storage itu (gpReadInfo adrp langsung,
    // tanpa GOT).
    ok = *reinterpret_cast<void**>(base + 0x851340) ==
             static_cast<void*>(g_hid[0]) &&
         *reinterpret_cast<void**>(base + 0x84E7A8) ==
             static_cast<void*>(g_players[0]) &&
         *reinterpret_cast<void**>(base + 0x8516D8) ==
             static_cast<void*>(g_focus[0]);
    c.check(ok, "w156 slot GOT data orig global");
    if (!ok) return false;
    g_gp[1] = static_cast<void**>(
        c.revNamedFn("rev__ZL10gpReadInfo"));
    g_players[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN6CWorld7PlayersE"));
    g_hid[1] = static_cast<int*>(
        c.revNamedFn("rev__ZN4CHID20currentInstanceIndexE"));
    g_focus[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN6CWorld13PlayerInFocusE"));
    ok = g_gp[1] && g_players[1] && g_hid[1] && g_focus[1];
    c.check(ok, "w156 global rev");
    if (!ok) return false;
    for (int side = 0; side < 2; ++side) {
        s.savedGp[side] = *g_gp[side];
        s.savedPed[side][0] = ptrAt(g_players[side], 0);
        s.savedPed[side][1] =
            ptrAt(g_players[side], kPlayersStride);
        s.savedHid[side] = *g_hid[side];
        s.savedFocus[side] = *g_focus[side];
    }
    s.saved = true;
    auto patchSink = [&](const char* name, void* value,
                         int found[2]) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                name, std::string("rev_") + name};
            for (const std::string& n : names) {
                for (void** slot : findGotSlots(
                         g_claimFn[0][side], n.c_str())) {
                    ++found[side];
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, value))
                        ok = false;
                }
            }
        }
    };
    auto requireSink = [&](const char* name, void* value,
                           const char* what) {
        int found[2] = {0, 0};
        patchSink(name, value, found);
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, what);
        if (!good) ok = false;
    };
    requireSink("_Z14OS_MutexObtainPv",
                reinterpret_cast<void*>(&rec_OS_MutexObtain),
                "w156 slot GOT OS_MutexObtain");
    requireSink("_Z15OS_MutexReleasePv",
                reinterpret_cast<void*>(&rec_OS_MutexRelease),
                "w156 slot GOT OS_MutexRelease");
    requireSink("_Z16OS_SemaphoreWaitPv",
                reinterpret_cast<void*>(&rec_OS_SemaphoreWait),
                "w156 slot GOT OS_SemaphoreWait");
    requireSink(
        "_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb",
        reinterpret_cast<void*>(&rec_TakeRemote),
        "w156 slot GOT TakeRemote");
    c.check(ok, "w156 GOT patch wave156");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_obtainCount = g_releaseCount = g_waitCount = 0;
        g_takeCount = g_virtCount = g_virtAltCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

void runSync(dt::Ctx& c) {
    auto invoke = [&](int side, int cid) {
        using Fn = int (*)(int);
        g_pre.cid = cid;
        g_inClaim = true;
        int ret = reinterpret_cast<Fn>(g_claimFn[kSync][side])(cid);
        g_inClaim = false;
        dumpSyncState(ret);
    };
    // Dasar size!=0 cid1: Obtain MUT1, sync=1
    // terlihat di Release, Wait SEM1, loading=0,
    // ret error 254; panggilan kedua tanpa seed
    // ulang mengulang persis.
    script(c,
           {"OS_MutexObtain[sink](mutex=MUT1,",
            "OS_MutexRelease[sink](mutex=MUT1,",
            "info1(size=5,sync=1,loading=1,error=254,",
            "OS_SemaphoreWait[sink](sem=SEM1,",
            "state ret=254 obtain=2 release=2 wait=2 gp=INFO,",
            "info1(size=5,sync=1,loading=0,error=254,"},
           {},
           "w156 sync dasar wait", [&](int side) {
               invoke(side, 1);
               invoke(side, 1);
           });
    // Jalur nol cid0: loading=0 sebelum Release,
    // tanpa Wait, ret 7; lalu cid2 error 42.
    script(c,
           {"OS_MutexObtain[sink](mutex=MUT0,",
            "info0(size=0,sync=0,loading=0,error=7,",
            "state ret=7 obtain=1 release=1 wait=0",
            "state ret=42 obtain=2 release=2 wait=0"},
           {"OS_SemaphoreWait[sink]"},
           "w156 sync jalur nol", [&](int side) {
               invoke(side, 0);
               invoke(side, 2);
           });
    // cid -1 di dalam fabrikasi berpenyangga,
    // size preset -3 (bukan nol) jalur Wait,
    // error INT_MAX; mutex/sem null diteruskan.
    script(c,
           {"OS_MutexObtain[sink](mutex=NULL,",
            "OS_SemaphoreWait[sink](sem=NULL,",
            "state ret=2147483647 obtain=1 release=1 wait=1",
            "info-1(size=-3,sync=1,loading=0,"
            "error=2147483647,sem=NULL,mut=NULL)"},
           {},
           "w156 sync cid minus null", [&](int side) {
               unsigned char* in = infoAt(side, -1);
               setIntAt(in, 0x04, -3);
               setIntAt(in, 0x14, 2147483647);
               setPtrAt(in, 0x18, nullptr);
               setPtrAt(in, 0x20, nullptr);
               invoke(side, -1);
           });
    // Mutex/sem sentinel diteruskan apa adanya,
    // sync preset 1 jalur nol tidak disentuh.
    script(c,
           {"OS_MutexObtain[sink](mutex=SENTINEL,",
            "OS_MutexRelease[sink](mutex=SENTINEL,",
            "state ret=-7 obtain=1 release=1 wait=0",
            "info0(size=0,sync=1,loading=0,error=-7,"},
           {"OS_SemaphoreWait[sink]"},
           "w156 sync sentinel", [&](int side) {
               unsigned char* in = infoAt(side, 0);
               setIntAt(in, 0x14, -7);
               in[0x11] = 1;
               setPtrAt(in, 0x20,
                        reinterpret_cast<void*>(
                            static_cast<uintptr_t>(0xDEAD0000u)));
               invoke(side, 0);
           });
    // Mutasi 11 di Obtain: size 0->5 jalur Wait.
    script(c,
           {"mutasi(mode=11)",
            "OS_SemaphoreWait[sink](sem=SEM0,",
            "state ret=7 obtain=1 release=1 wait=1",
            "info0(size=5,sync=1,loading=0,error=7,"},
           {},
           "w156 sync mutasi obtain size naik",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side, 0);
           });
    // Mutasi 12 di Obtain: size 5->0 tanpa Wait.
    script(c,
           {"mutasi(mode=12)",
            "state ret=254 obtain=1 release=1 wait=0",
            "info1(size=0,sync=0,loading=0,error=254,"},
           {"OS_SemaphoreWait[sink]"},
           "w156 sync mutasi obtain size turun",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side, 1);
           });
    // Mutasi 13 di Obtain: mutex ditukar MUT2,
    // Release melihatnya (muat ulang).
    script(c,
           {"mutasi(mode=13)",
            "OS_MutexRelease[sink](mutex=MUT2,"},
           {"OS_MutexRelease[sink](mutex=MUT1,"},
           "w156 sync mutasi obtain mutex", [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side, 1);
           });
    // Mutasi 14 di Obtain: semaphore ditukar
    // SEM2, Wait melihatnya.
    script(c,
           {"mutasi(mode=14)",
            "OS_SemaphoreWait[sink](sem=SEM2,"},
           {},
           "w156 sync mutasi obtain sem", [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side, 1);
           });
    // Mutasi 15 di Obtain: error ditukar 777.
    script(c,
           {"mutasi(mode=15)", "state ret=777 obtain=1"},
           {},
           "w156 sync mutasi obtain error", [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side, 1);
           });
    // Mutasi 16 di Obtain: gpReadInfo ditukar
    // ALT, basis cache -- Wait/ret info lama,
    // akhir gp=ALT.
    script(c,
           {"mutasi(mode=16)",
            "OS_SemaphoreWait[sink](sem=SEM1,",
            "state ret=254 obtain=1 release=1 wait=1 gp=ALT,"},
           {"sem=NULL"},
           "w156 sync mutasi obtain gp", [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side, 1);
           });
    // Mutasi 17 di Obtain: loading ditukar 0,
    // akhir 0.
    script(c,
           {"mutasi(mode=17)",
            "info1(size=5,sync=1,loading=0,error=254,"},
           {},
           "w156 sync mutasi obtain loading",
           [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side, 1);
           });
    // Mutasi 18 reentransi di Obtain pertama:
    // bersarang penuh, luar lanjut Wait lagi.
    script(c,
           {"mutasi(mode=18)", "reentransi-selesai",
            "state ret=254 obtain=2 release=2 wait=2"},
           {},
           "w156 sync reentransi obtain", [&](int side) {
               g_pre.mutateMode = 18;
               invoke(side, 1);
           });
    // Mutasi 21 di Release: semaphore ditukar
    // SEM2, Wait melihatnya.
    script(c,
           {"mutasi(mode=21)",
            "OS_SemaphoreWait[sink](sem=SEM2,"},
           {},
           "w156 sync mutasi release sem", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side, 1);
           });
    // Mutasi 22 di Release: error ditukar 777.
    script(c,
           {"mutasi(mode=22)", "state ret=777 obtain=1"},
           {},
           "w156 sync mutasi release error",
           [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side, 1);
           });
    // Mutasi 23 di Release: size ditukar 0, gate
    // tidak dibaca ulang, Wait tetap.
    script(c,
           {"mutasi(mode=23)",
            "OS_SemaphoreWait[sink](sem=SEM1,",
            "info1(size=0,sync=1,loading=0,error=254,"},
           {},
           "w156 sync mutasi release size", [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side, 1);
           });
    // Mutasi 24 di Release: sync ditukar 0.
    script(c,
           {"mutasi(mode=24)",
            "info1(size=5,sync=0,loading=0,error=254,"},
           {},
           "w156 sync mutasi release sync", [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side, 1);
           });
    // Mutasi 25 di Release jalur Wait: loading
    // ditukar 1, ditimpa 0 sesudah Wait.
    script(c,
           {"mutasi(mode=25)",
            "info1(size=5,sync=1,loading=0,error=254,"},
           {},
           "w156 sync mutasi release loading wait",
           [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side, 1);
           });
    // Mutasi 26 di Release jalur nol: loading
    // ditukar 1, akhir 1 (store sudah lewat).
    script(c,
           {"mutasi(mode=26)",
            "state ret=7 obtain=1 release=1 wait=0",
            "info0(size=0,sync=0,loading=1,error=7,"},
           {"OS_SemaphoreWait[sink]"},
           "w156 sync mutasi release loading nol",
           [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side, 0);
           });
    // Mutasi 31 di Wait: error ditukar 777.
    script(c,
           {"mutasi(mode=31)", "state ret=777 obtain=1"},
           {},
           "w156 sync mutasi wait error", [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side, 1);
           });
    // Mutasi 32 di Wait: loading ditukar 1,
    // ditimpa 0.
    script(c,
           {"mutasi(mode=32)",
            "info1(size=5,sync=1,loading=0,error=254,"},
           {},
           "w156 sync mutasi wait loading", [&](int side) {
               g_pre.mutateMode = 32;
               invoke(side, 1);
           });
    // Mutasi 33 di Wait: sync ditukar 0.
    script(c,
           {"mutasi(mode=33)",
            "info1(size=5,sync=0,loading=0,error=254,"},
           {},
           "w156 sync mutasi wait sync", [&](int side) {
               g_pre.mutateMode = 33;
               invoke(side, 1);
           });
    // Mutasi 34 reentransi di Wait pertama.
    script(c,
           {"mutasi(mode=34)", "reentransi-selesai",
            "state ret=254 obtain=2 release=2 wait=2"},
           {},
           "w156 sync reentransi wait", [&](int side) {
               g_pre.mutateMode = 34;
               invoke(side, 1);
           });
    // Mutasi 35 di Wait: gpReadInfo ditukar ALT,
    // return error info cache.
    script(c,
           {"mutasi(mode=35)",
            "state ret=254 obtain=1 release=1 wait=1 gp=ALT,"},
           {},
           "w156 sync mutasi wait gp", [&](int side) {
               g_pre.mutateMode = 35;
               invoke(side, 1);
           });
    // Mutasi 36 di Wait: mutex ditukar MUT2.
    script(c,
           {"mutasi(mode=36)",
            "info1(size=5,sync=1,loading=0,error=254,"
            "sem=SEM1,mut=MUT2)"},
           {},
           "w156 sync mutasi wait mutex", [&](int side) {
               g_pre.mutateMode = 36;
               invoke(side, 1);
           });
}

void runBlow(dt::Ctx& c) {
    auto invoke = [&](int side, int raw) {
        using Fn = void (*)(void*, int);
        g_pre.raw = raw;
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kBlow][side])(
            g_this[side], raw);
        g_inClaim = false;
        dumpBlowState();
    };
    // Dasar: TakeRemote(1) lalu virtual VEH0
    // PED0 (HID 0 fokus 0) arg 0; kedua tanpa
    // seed ulang mengulang.
    script(c,
           {"TakeRemote[sink](arg=1,",
            "Virtual150[sink](veh=VEH0,ped=PED0,arg=0,",
            "state take=2 virt=2 virtAlt=0 remote=VEH0,hid=0,"
            "focus=0,ped0=PED0,ped1=PED1"},
           {},
           "w156 blow dasar", [&](int side) {
               invoke(side, 1);
               invoke(side, 1);
           });
    // Remote null: tanpa sink, arg apa pun.
    script(c,
           {"state take=0 virt=0 virtAlt=0 remote=NULL,"},
           {"TakeRemote[sink]", "Virtual150[sink]"},
           "w156 blow remote null", [&](int side) {
               setPtrAt(g_this[side], kRemoteOff, nullptr);
               invoke(side, 1);
               invoke(side, 0);
           });
    // Bit 3 flag menyala (8 dan 255): tanpa
    // sink; 247 (bit 3 mati) lanjut.
    script(c,
           {"state take=0 virt=0 virtAlt=0",
            "state take=1 virt=1 virtAlt=0"},
           {},
           "w156 blow flag bit3", [&](int side) {
               g_veh[side][0][kFlagOff] = 8;
               invoke(side, 1);
               seedAll(side);
               g_veh[side][0][kFlagOff] = 255;
               invoke(side, 1);
               seedAll(side);
               g_veh[side][0][kFlagOff] = 247;
               invoke(side, 1);
           });
    // Arg 0: TakeRemote(0) tanpa virtual.
    script(c,
           {"TakeRemote[sink](arg=0,",
            "state take=1 virt=0 virtAlt=0"},
           {"Virtual150[sink]"},
           "w156 blow arg nol", [&](int side) {
               invoke(side, 0);
           });
    // Arg mentah 2: TakeRemote(0) (and 1) tanpa
    // virtual (tbz bit 0); 3 dan -1:
    // TakeRemote(1) + virtual.
    script(c,
           {"TakeRemote[sink](arg=0,",
            "state take=1 virt=0 virtAlt=0",
            "state take=2 virt=1 virtAlt=0",
            "state take=3 virt=2 virtAlt=0"},
           {},
           "w156 blow arg mentah", [&](int side) {
               invoke(side, 2);
               invoke(side, 3);
               invoke(side, -1);
           });
    // HID 1: PED1 walau fokus 0; HID 2 fokus 1:
    // PED1; HID -1 fokus 0: PED0.
    script(c,
           {"Virtual150[sink](veh=VEH0,ped=PED1,arg=0,",
            "state take=1 virt=1 virtAlt=0 remote=VEH0,hid=1,",
            "state take=2 virt=2 virtAlt=0 remote=VEH0,hid=2,"
            "focus=1,",
            "Virtual150[sink](veh=VEH0,ped=PED0,arg=0,"},
           {},
           "w156 blow hid fokus", [&](int side) {
               *g_hid[side] = 1;
               invoke(side, 1);
               seedAll(side);
               *g_hid[side] = 2;
               *g_focus[side] = 1;
               invoke(side, 1);
               seedAll(side);
               *g_hid[side] = -1;
               invoke(side, 1);
           });
    // pPed null diteruskan ke callback.
    script(c,
           {"Virtual150[sink](veh=VEH0,ped=NULL,arg=0,",
            "ped0=NULL,ped1=PED1"},
           {},
           "w156 blow ped null", [&](int side) {
               setPtrAt(g_players[side], 0, nullptr);
               invoke(side, 1);
           });
    // Mutasi 111 di TakeRemote: remote ditukar
    // VEH1, muat-ulang terlihat virtual VEH1.
    script(c,
           {"mutasi(mode=111)",
            "Virtual150[sink](veh=VEH1,ped=PED0,arg=0,",
            "state take=1 virt=1 virtAlt=0 remote=VEH1,"},
           {"Virtual150[sink](veh=VEH0,"},
           "w156 blow mutasi take remote", [&](int side) {
               g_pre.mutateMode = 111;
               invoke(side, 1);
           });
    // Mutasi 112 di TakeRemote: HID ditukar 1,
    // PED1.
    script(c,
           {"mutasi(mode=112)",
            "Virtual150[sink](veh=VEH0,ped=PED1,arg=0,"},
           {},
           "w156 blow mutasi take hid", [&](int side) {
               g_pre.mutateMode = 112;
               invoke(side, 1);
           });
    // Mutasi 113 di TakeRemote: fokus ditukar 1,
    // PED1.
    script(c,
           {"mutasi(mode=113)",
            "Virtual150[sink](veh=VEH0,ped=PED1,arg=0,",
            "focus=1,ped0=PED0,ped1=PED1"},
           {},
           "w156 blow mutasi take fokus", [&](int side) {
               g_pre.mutateMode = 113;
               invoke(side, 1);
           });
    // Mutasi 114 di TakeRemote: Players[0].pPed
    // ditukar PED2.
    script(c,
           {"mutasi(mode=114)",
            "Virtual150[sink](veh=VEH0,ped=PED2,arg=0,"},
           {},
           "w156 blow mutasi take ped0", [&](int side) {
               g_pre.mutateMode = 114;
               invoke(side, 1);
           });
    // Mutasi 115 di TakeRemote HID=1:
    // Players[1].pPed ditukar PED2.
    script(c,
           {"mutasi(mode=115)",
            "Virtual150[sink](veh=VEH0,ped=PED2,arg=0,",
            "hid=1,focus=0,ped0=PED0,ped1=PED2"},
           {},
           "w156 blow mutasi take ped1", [&](int side) {
               *g_hid[side] = 1;
               g_pre.mutateMode = 115;
               invoke(side, 1);
           });
    // Mutasi 116 di TakeRemote: bit 3 diset,
    // gate tidak dibaca ulang, virtual tetap.
    script(c,
           {"mutasi(mode=116)",
            "Virtual150[sink](veh=VEH0,ped=PED0,arg=0,",
            "veh0(flag=8,slot150=VIRTUAL)"},
           {},
           "w156 blow mutasi take flag", [&](int side) {
               g_pre.mutateMode = 116;
               invoke(side, 1);
           });
    // Mutasi 117 di TakeRemote: slot vtbl
    // ditukar perekam alt.
    script(c,
           {"mutasi(mode=117)",
            "Virtual150Alt[sink](veh=VEH0,ped=PED0,arg=0,",
            "state take=1 virt=0 virtAlt=1"},
           {"Virtual150[sink]"},
           "w156 blow mutasi take vtbl", [&](int side) {
               g_pre.mutateMode = 117;
               invoke(side, 1);
           });
    // Mutasi 118 reentransi di TakeRemote
    // pertama: bersarang Take+virtual, luar
    // virtual lagi.
    script(c,
           {"mutasi(mode=118)", "reentransi-selesai",
            "state take=2 virt=2 virtAlt=0"},
           {},
           "w156 blow reentransi take", [&](int side) {
               g_pre.mutateMode = 118;
               invoke(side, 1);
           });
    // Mutasi 121 di callback: remote ditukar
    // VEH1, akhir VEH1.
    script(c,
           {"mutasi(mode=121)",
            "state take=1 virt=1 virtAlt=0 remote=VEH1,"},
           {},
           "w156 blow mutasi virt remote", [&](int side) {
               g_pre.mutateMode = 121;
               invoke(side, 1);
           });
    // Mutasi 122 di callback: HID ditukar 1.
    script(c,
           {"mutasi(mode=122)",
            "state take=1 virt=1 virtAlt=0 remote=VEH0,hid=1,"},
           {},
           "w156 blow mutasi virt hid", [&](int side) {
               g_pre.mutateMode = 122;
               invoke(side, 1);
           });
    // Mutasi 123 reentransi di callback pertama.
    script(c,
           {"mutasi(mode=123)", "reentransi-selesai",
            "state take=2 virt=2 virtAlt=0"},
           {},
           "w156 blow reentransi virt", [&](int side) {
               g_pre.mutateMode = 123;
               invoke(side, 1);
           });
    // Mutasi 124 di callback: Players[0].pPed
    // ditukar PED2, akhir PED2.
    script(c,
           {"mutasi(mode=124)", "ped0=PED2,ped1=PED1"},
           {},
           "w156 blow mutasi virt ped0", [&](int side) {
               g_pre.mutateMode = 124;
               invoke(side, 1);
           });
}

} // namespace wave156

// ------------------------------------------------------------- case
DT_TEST(wave156, w156_cdstream_sync,
        "_Z12CdStreamSynci") {
    using namespace wave156;
    Sides sides;
    if (!setup(c, sides)) return;
    runSync(c);
}

DT_TEST(wave156, w156_blow_up_rc_buggy,
        "_ZN11CPlayerInfo13BlowUpRCBuggyEb") {
    using namespace wave156;
    Sides sides;
    if (!setup(c, sides)) return;
    runBlow(c);
}
