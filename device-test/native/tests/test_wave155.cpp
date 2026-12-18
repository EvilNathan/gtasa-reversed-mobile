// Differential A/B wave 155: audit ulang sisa
// sesudah wave154 menilai ulang kantong
// blanket-label (preseden wave140-154) dan
// jujur -- CCustomRoadsignMgr::Initialise
// (132, TU asal Renderer/CustomRoadsignMgr.cpp,
// rev source/game/Renderer/
// CustomRoadsignMgr.cpp) + RenderQueue::Kill
// (132, TU asal RWMBR/SDK/rq/RenderQueue.cpp,
// rev source/game/Renderer/RenderQueue.cpp) =
// 2 simbol, 264 byte, 2 badan, 2 case. HEAD
// ec2d44e (wave154), verified 12.636/18.265
// (69,18%), cases 15.343, ADB offline saat
// ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.321 baris / 1.297 nama
// unik / 889.548 byte, semuanya `reversed`;
// sesudah file ini 1.319 / 1.295 / 889.284,
// cases 15.343 -> 15.345. Rekonsiliasi: klaim
// DT_TEST menutup 16.944 baris (12.636 verified
// + 4.308 reversed menunggu lulus perangkat);
// sesudah file ini 16.946 (12.636 + 4.310).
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
// blanket Roadsign dan RQ di daftar hindari
// wave39-154; kedua simbol ini tidak pernah
// ditolak per simbol, hanya kena label
// keluarganya, dan keduanya kandidat eksplisit
// header wave154): badan Initialise bukan
// orkestrasi Roadsign -- tepat 6 sink PLT
// berurutan FindTxdSlot("particle") ->
// PushCurrentTxd() -> SetCurrentTxd(slot,
// nullptr) -> RwTextureRead("roadsignfont",
// nullptr), store uint16 0x3301 ke texture+0x60
// tanpa cek null, store pCharsetTex,
// PopCurrentTxd(), lalu pCharsetTex DIMUAT
// ULANG dari global (mutasi Pop 51 teramati)
// dan RwRasterLock(pCharsetTex->raster, 0, 2)
// hasilnya disimpan ke static
// pLockedCharsetRaster, return 1 selalu. Badan
// Kill bukan orkestrasi RQ -- deref
// renderQueue->multiThread (+0x3E8) tanpa cek
// null; bila bukan nol: KillGraphicsThread=1,
// OS_ThreadWait(GraphicsThreadHandle),
// OS_ThreadClose(handle dimuat ulang),
// renderQueue DIMUAT ULANG (mutasi Wait/Close
// 112/113/122/123 teramati), handle=nullptr;
// lalu bila renderQueue hasil muat-ulang itu
// bukan null: free(queueStart +0x3F8) dan
// operator delete(pointer yang di-cache sebelum
// free -- mutasi Free 131/132) tail, tanpa
// dtor dan tanpa men-null-kan renderQueue.
// Seluruh kedua badan teramati persis di perekam
// GOT kedua DSO + fabrikasi per sisi + global
// di-seed in-place per sisi; isi seberang sink
// (Find/Push/Set/Read/Pop/Lock/Wait/Close/free/
// delete sungguhan, termasuk hasil kembali
// preset perekam yang diabaikan badan) tidak
// diklaim. Byte fabrikasi di luar field/global
// tidak disentuh badan (sentinel + hash
// fabrikasi di oracle). Tanpa cek null texture
// Initialise (crash saat store +0x60 -- quirk,
// tidak diskrip), tanpa cek null pCharsetTex
// hasil muat-ulang (crash saat raster dibaca --
// tidak diskrip), tanpa cek null renderQueue
// Kill sebelum deref multiThread (crash --
// tidak diskrip; cabang cbz sesudahnya hanya
// tercapai lewat mutasi muat-ulang, diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev:
// badan rev Initialise 0x84 byte identik ukuran
// orig, Kill sesudah fix di bawah 0x84 byte
// identik ukuran orig; setara modulo frame/GOT):
// orig Initialise 0x6C908C: add x0,"particle"
// 0x745969 (byte TERAMATI), bl PLT FindTxdSlot
// (JUMP_SLOT 0x848E50,
// _ZN9CTxdStore11FindTxdSlotEPc -- perhatikan
// EPc, rev mengeja EPKc, kedua nama dipatch),
// bl PLT PushCurrentTxd (0x83E6D0), mov w0,slot,
// mov x1,xzr, bl PLT SetCurrentTxd (0x8484A8,
// EiPKc), add x0,"roadsignfont" 0x76411C,
// mov x1,xzr, bl PLT RwTextureRead (0x83D878,
// PKcS0_), ldr x19,[GOT 0x850520] (GLOB_DAT ->
// pCharsetTex 0xCC7EE0), mov w8,#0x3301, strh
// w8,[x0,#0x60], str x0,[x19], bl PLT
// PopCurrentTxd (0x844B60), ldr x8,[x19] (muat
// ulang), orr w2,#2, mov w1,wzr, ldr x0,[x8],
// bl PLT RwRasterLock (0x849D18, Phi), adrp
// 0xCC7000, orr w0,#1, str x8,[x9,#0xEE8]
// (pLockedCharsetRaster 0xCC7EE8 adrp langsung,
// bukan GOT), ret. Orig Kill 0x267CD4: ldr
// x20,[GOT 0x84D190] (GLOB_DAT -> renderQueue
// 0x89A238), ldr x19,[x20], ldrb w8,[x19,#0x3E8],
// cbz lanjut; ldr x21,[GOT 0x84A3D8] (GLOB_DAT
// -> GraphicsThreadHandle 0x89A218), ldr
// x0,[x21], ldr x8,[GOT 0x84EF98] (GLOB_DAT ->
// KillGraphicsThread 0x89A230), strb 1,[x8],
// bl PLT OS_ThreadWait (0x844228), ldr x0,[x21]
// (handle dimuat ulang), bl PLT OS_ThreadClose
// (0x846888), ldr x19,[x20] (renderQueue dimuat
// ulang), str xzr,[x21]; cbz x19 ret; ldr
// x0,[x19,#0x3F8], bl PLT free (JUMP_SLOT
// 0x847F38, free@LIBC), mov x0,x19 (cache,
// BUKAN muat ulang), tail b PLT operator delete
// (JUMP_SLOT 0x841580, _ZdlPv).
// DIVERGENSI TERBUKTI + FIX SOURCE gelombang
// ini: rev Kill sebelum fix mengeja
// operator delete(renderQueue) sehingga
// kompilasi NDK memuat ulang global sesudah
// free (badan rev 0x78 byte, ldr x0,[renderQueue]
// sesudah bl free) -- mutasi free yang menukar
// renderQueue akan mengubah argumen delete rev
// tetapi tidak orig. Fix di
// source/game/Renderer/RenderQueue.cpp: cache
// RenderQueue* queue = renderQueue sesudah blok
// multiThread (muat-ulang orig dipertahankan),
// free(queue->queueStart), operator
// delete(queue); sesudah fix badan rev 0x84 byte
// dan urutan muat/store identik orig modulo
// frame. Host test jujur: tes Kill yang ada di
// tests/test_render_queue.cpp (MT + single-
// thread) tetap hijau; mutasi-free itu sendiri
// hanya teramati perekam GOT file ini.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case; kode lain
// pemakai slot tidak jalan selama case kecuali
// kode test sendiri yang berbagi slot rev --
// perekam bukan-klaim mengembalikan preset
// skrip, di luar klaim; free/operator-delete
// hanya dipatch di DSO orig+rev, perekam berjalan
// di DSO test yang slot libc-nya tidak dipatch;
// setup gagal eksplisit bila slot/global rev
// hilang, slot GOT data orig tidak menunjuk
// storage global ledger, atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+0xCC7EE0 (pCharsetTex) +
// base+0xCC7EE8 (pLockedCharsetRaster) +
// base+0x89A238 (renderQueue) + base+0x89A218
// (GraphicsThreadHandle) + base+0x89A230
// (KillGraphicsThread 1 byte), bukan slotnya
// yang dipatch; rev via revNamedFn
// rev__ZN18CCustomRoadsignMgr11pCharsetTexE /
// rev__ZL20pLockedCharsetRaster /
// rev_renderQueue / rev_GraphicsThreadHandle /
// rev_KillGraphicsThread; kelimanya kedua sisi
// disimpan dan dipulihkan utuh sesudah case.
// Asimetri dinyatakan: alamat storage global +
// fabrikasi + alamat string literal berbeda
// antar sisi secara inheren, perekam hanya
// mencatat isi string + tag fabrikasi + isi/hash
// persis. Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Initialise 11
// pCharsetTex ditukar TEX1 di FindTxdSlot
// (ditimpa store badan), 12 pLocked ditukar
// LOCKED1 di Find (ditimpa store akhir), 21
// pCharsetTex ditukar TEX1 di Push, 31 ditukar
// TEX1 di SetCurrentTxd (argumen slot sudah
// lewat), 41 ditukar TEX1 di RwTextureRead
// (ditimpa store), 42 raster TEX0 ditukar
// RASTER1 di RwTextureRead (Lock melihatnya),
// 51 pCharsetTex ditukar TEX1 di Pop (muat-ulang
// terlihat: Lock RASTER1, akhir TEX1), 52 raster
// TEX0 ditukar RASTER2 di Pop, 53 reentransi
// Initialise di Pop pertama (bersarang penuh,
// luar Lock lagi), 61 pLocked ditukar LOCKED1 di
// Lock (ditimpa hasil kembali), 62 pCharsetTex
// ditukar TEX2 di Lock (akhir TEX2), 63
// reentransi Initialise di Lock pertama
// (bersarang penuh, luar menyimpan hasil
// kembali sesudahnya). Hasil kembali FindTxdSlot
// di-preset per skrip (7/-1/INT_MAX) dan
// diteruskan ke SetCurrentTxd; hasil kembali
// RwTextureRead di-preset (TEX0/TEX1) dan
// RwRasterLock di-preset (LOCKED0/null/sentinel)
// disimpan badan apa adanya. Kill 111 handle
// ditukar THREAD1 di Wait (Close melihatnya,
// lalu di-null-kan), 112 renderQueue ditukar RQ1
// di Wait (free/delete RQ1), 113 renderQueue
// ditukar null di Wait (tanpa free/delete,
// handle tetap di-null-kan), 114 KillGraphics
// Thread ditukar 0 di Wait (store sudah lewat,
// akhir 0), 115 multiThread RQ0 ditukar 0 di
// Wait (gate tidak dibaca ulang), 116 reentransi
// Kill di Wait pertama (bersarang penuh
// Wait/Close/free/delete, luar Close NULL lalu
// free/delete lagi), 121 handle ditukar THREAD1
// di Close (ditimpa null store), 122 renderQueue
// ditukar RQ2 di Close (free/delete RQ2), 123
// renderQueue ditukar null di Close, 124
// KillGraphicsThread ditukar 0 di Close, 131
// renderQueue ditukar RQ1 di free (delete tetap
// RQ0 -- cache, bukti fix), 132 renderQueue
// ditukar null di free (delete tetap RQ0), 133
// handle ditukar THREAD1 di free (akhir THREAD1,
// null store sudah lewat), 134 queueStart RQ0
// ditukar QUEUE2 di free (delete tetap RQ0), 141
// renderQueue ditukar null di operator delete
// (akhir null), 142 reentransi Kill di operator
// delete pertama (bersarang Wait/Close NULL/
// free/delete). Jadwal/reload lain tidak
// diskrip.
//
// Yang ditolak gelombang ini:
// CPlayerSkin::Initialise 68 (sudah terklaim
// wave63 w63_skin_init), Pump_SwapBuffers 88
// (Idle direct-bl 0x4D8E60 se-TU, ditolak
// wave154 per simbol), CCustomRoadsignMgr::
// SetupRoadsignAtomic 84 (CreateRoadsignTexture
// direct-bl 0x6C9168 se-TU, ditolak wave154 per
// simbol), CPlayerSkin::Shutdown 16 (forwarding
// gate RemoveTxdSlot(m_txdSlot), CPlayerSkin),
// CPlayerSkin::EndFrontendSkinEdit 4 (skeleton
// ret), CPlayerInfo::BlowUpRCBuggy 152
// (virtual call slot 0x150 + FocusPed global,
// mahal), Clear 260 / StreamParachuteWeapon 296
// / Save 332 (orkestrasi CPlayerInfo sisa),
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
// LoadSceneCollision 64 (orkestrasi sink +
// direct-bl se-TU, CStreaming sebagai klaim),
// HDSkipInputData 16 (forwarding gate Seek +
// handle global; penugasan literalnya juga
// tidak ditemukan, dan badannya gate murni),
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
// (direct-bl Unfurnish), TheGame 48 /
// Render2dStuffAfterFade 52 / RenderMenus 68 /
// InitialiseGame 68 / DoRWStuffEndOfFrame 72
// (orkestrasi Main), CWeapon::InitialiseWeapons
// 60 / ShutdownWeapons 44 / UpdateWeapons 28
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
// daftar hindari wave39-154 utuh (CCheat,
// NVEvent/AppEventHandler/RsEventHandler,
// RwIm2D/CFont, jpeg controller/wrapper selain
// badan daun callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers selain badan daun rqShutdown
// wave151 + Kill ini, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff selain badan daun
// Shutdown wave152, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/
// C3dMarkers/CMirrors selain badan daun ShutDown
// wave152, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel, CFileLoader, CAEAudioHardware
// selain PauseAllSounds wave154, p2core, MP3Bank,
// AEStream, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150, Shopping,
// D0 deleting-dtor, CRope/CRopes, CCollision
// sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo selain DeletePlayerSkin wave150 +
// LoadPlayerSkin wave151 + ArrestPlayer wave152
// + KillPlayer/SetPlayerSkin wave153,
// Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World selain utilitas
// bebas + ProcessPedsAfterPreRender wave154,
// Roadsign selain Initialise ini/MobileMenu,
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
// kantong wave92-154 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.319
// ala wave92/111/114/117-155;
// CPlayerInfo::BlowUpRCBuggy 152 tetap mahal
// virtual/FocusPed, RenderQueue::Initialize 144
// (label blanket RQ, belum diaudit penuh:
// operator new + ctor kemungkinan direct-bl
// se-TU + thread launch), Pump_SwapBuffers 88 +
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
// Unchecked: texture null Initialise (crash saat
// store +0x60 -- tidak diskrip), pCharsetTex
// hasil muat-ulang null (crash saat raster
// dibaca -- tidak diskrip), renderQueue null
// sebelum deref multiThread Kill (crash -- tidak
// diskrip), isi seberang sink tidak diklaim
// (perekam menggantikannya; sink sungguhan dan
// hasil kembali preset yang diabaikan badan),
// slot GOT/global rev di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w155_roadsign_initialise
//     _ZN18CCustomRoadsignMgr10InitialiseEv
//     0x6C908C
//   w155_render_queue_kill
//     _ZN11RenderQueue4KillEv
//     0x267CD4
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

namespace wave155 {

constexpr size_t kTexSize = 0x68;
constexpr size_t kU16Off = 0x60;
constexpr size_t kBufSize = 0x40;
constexpr int kFabs = 3;
constexpr size_t kRqSize = 0x430;
constexpr size_t kMultiOff = 0x3E8;
constexpr size_t kQueueOff = 0x3F8;
enum Claim { kInit = 0, kKill = 1 };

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

alignas(8) static unsigned char g_tex[2][kFabs][kTexSize];
alignas(8) static unsigned char g_raster[2][kFabs][kBufSize];
alignas(8) static unsigned char g_locked[2][kFabs][kBufSize];
alignas(8) static unsigned char g_rq[2][kFabs][kRqSize];
alignas(8) static unsigned char g_queue[2][kFabs][kBufSize];
alignas(8) static unsigned char g_thread[2][kFabs][kBufSize];
void** g_charset[2] = {nullptr, nullptr};
void** g_lockedPtr[2] = {nullptr, nullptr};
void** g_renderQueue[2] = {nullptr, nullptr};
void** g_handle[2] = {nullptr, nullptr};
unsigned char* g_killFlag[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int slot = 7;
    int texIdx = 0;
    int lockRet = 0; // 0 LOCKED0, 1 null, 2 sentinel
};
Preset g_pre;
int g_findCount = 0, g_pushCount = 0, g_setCount = 0;
int g_readCount = 0, g_popCount = 0, g_lockCount = 0;
int g_waitCount = 0, g_closeCount = 0;
int g_freeCount = 0, g_deleteCount = 0;

void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
uint16_t u16At(unsigned char* base, size_t off) {
    uint16_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}

void seedAll(int side) {
    const uint16_t u16s[kFabs] = {0xBEEF, 0x1234, 0x5678};
    const unsigned char multis[kFabs] = {1, 1, 0};
    for (int i = 0; i < kFabs; ++i) {
        for (size_t j = 0; j < kTexSize; ++j)
            g_tex[side][i][j] =
                (unsigned char)((j * 19 + i * 7 + 3) & 0xFF);
        setPtrAt(g_tex[side][i], 0, g_raster[side][i]);
        std::memcpy(g_tex[side][i] + kU16Off, &u16s[i],
                    sizeof u16s[i]);
        for (size_t j = 0; j < kBufSize; ++j) {
            g_raster[side][i][j] =
                (unsigned char)((j * 23 + i * 34 + 7) & 0xFF);
            g_locked[side][i][j] =
                (unsigned char)((j * 29 + i * 11 + 5) & 0xFF);
            g_queue[side][i][j] =
                (unsigned char)((j * 31 + i * 13 + 9) & 0xFF);
            g_thread[side][i][j] =
                (unsigned char)((j * 37 + i * 17 + 1) & 0xFF);
        }
        for (size_t j = 0; j < kRqSize; ++j)
            g_rq[side][i][j] =
                (unsigned char)((j * 17 + i * 41 + 9) & 0xFF);
        g_rq[side][i][kMultiOff] = multis[i];
        setPtrAt(g_rq[side][i], kQueueOff, g_queue[side][i]);
    }
    *g_charset[side] = g_tex[side][2];
    *g_lockedPtr[side] = g_locked[side][2];
    *g_renderQueue[side] = g_rq[side][0];
    *g_handle[side] = g_thread[side][0];
    *g_killFlag[side] = 0;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    for (int i = 0; i < kFabs; ++i) {
        if (p == g_tex[g_side][i]) return "TEX" + num(i);
        if (p == g_raster[g_side][i]) return "RASTER" + num(i);
        if (p == g_locked[g_side][i]) return "LOCKED" + num(i);
        if (p == g_rq[g_side][i]) return "RQ" + num(i);
        if (p == g_queue[g_side][i]) return "QUEUE" + num(i);
        if (p == g_thread[g_side][i]) return "THREAD" + num(i);
    }
    return "asing";
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 32 && s[i]; ++i) r += s[i];
    return r + "\"";
}
std::string roadSnap() {
    std::string s = "charset=" + ptrTag(*g_charset[g_side]) +
                    ",locked=" + ptrTag(*g_lockedPtr[g_side]);
    for (int i = 0; i < kFabs; ++i) {
        char buf[8];
        std::snprintf(buf, sizeof buf, "%04x",
                      u16At(g_tex[g_side][i], kU16Off));
        s += ",tex" + num(i) + "(raster=" +
             ptrTag(ptrAt(g_tex[g_side][i], 0)) + ",u16=" + buf +
             ")";
    }
    return s;
}
std::string killSnap() {
    std::string s = "rq=" + ptrTag(*g_renderQueue[g_side]) +
                    ",handle=" + ptrTag(*g_handle[g_side]) +
                    ",kill=" + num(*g_killFlag[g_side]);
    for (int i = 0; i < kFabs; ++i)
        s += ",rq" + num(i) + "(multi=" +
             num(g_rq[g_side][i][kMultiOff]) + ",queue=" +
             ptrTag(ptrAt(g_rq[g_side][i], kQueueOff)) + ")";
    return s;
}
std::string fabHash() {
    std::string s;
    for (int i = 0; i < kFabs; ++i) {
        s += hashBytes(g_tex[g_side][i] + sizeof(void*),
                       kU16Off - sizeof(void*)) +
             "/" +
             hashBytes(g_tex[g_side][i] + kU16Off + 2,
                       kTexSize - kU16Off - 2) +
             "/" + hashBytes(g_raster[g_side][i], kBufSize) +
             "/" + hashBytes(g_locked[g_side][i], kBufSize) +
             "/" + hashBytes(g_queue[g_side][i], kBufSize) +
             "/" + hashBytes(g_thread[g_side][i], kBufSize) +
             "/" + hashBytes(g_rq[g_side][i], kMultiOff) + "/" +
             hashBytes(g_rq[g_side][i] + kMultiOff + 1,
                       kQueueOff - kMultiOff - 1) +
             "/" +
             hashBytes(g_rq[g_side][i] + kQueueOff +
                           sizeof(void*),
                       kRqSize - kQueueOff - sizeof(void*)) +
             ";";
    }
    return s;
}
void dumpInitState(int ret) {
    out("state ret=" + num(ret) +
        " find=" + num(g_findCount) +
        " push=" + num(g_pushCount) +
        " set=" + num(g_setCount) +
        " read=" + num(g_readCount) +
        " pop=" + num(g_popCount) +
        " lock=" + num(g_lockCount) + " " + roadSnap() +
        " fabHash=" + fabHash());
}
void dumpKillState() {
    out("state wait=" + num(g_waitCount) +
        " close=" + num(g_closeCount) +
        " free=" + num(g_freeCount) +
        " delete=" + num(g_deleteCount) + " " + killSnap() +
        " fabHash=" + fabHash());
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-63, 111-142. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: case 21: case 31: case 41:
        *g_charset[g_side] = g_tex[g_side][1];
        break;
    case 12:
        *g_lockedPtr[g_side] = g_locked[g_side][1];
        break;
    case 42:
        setPtrAt(g_tex[g_side][0], 0, g_raster[g_side][1]);
        break;
    case 51:
        *g_charset[g_side] = g_tex[g_side][1];
        break;
    case 52:
        setPtrAt(g_tex[g_side][0], 0, g_raster[g_side][2]);
        break;
    case 53: case 63: { // reentransi Initialise
        using Fn = unsigned char (*)();
        reinterpret_cast<Fn>(g_claimFn[kInit][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 61:
        *g_lockedPtr[g_side] = g_locked[g_side][1];
        break;
    case 62:
        *g_charset[g_side] = g_tex[g_side][2];
        break;
    case 111: case 121: case 133:
        *g_handle[g_side] = g_thread[g_side][1];
        break;
    case 112: case 131:
        *g_renderQueue[g_side] = g_rq[g_side][1];
        break;
    case 113: case 123: case 132: case 141:
        *g_renderQueue[g_side] = nullptr;
        break;
    case 114: case 124:
        *g_killFlag[g_side] = 0;
        break;
    case 115:
        g_rq[g_side][0][kMultiOff] = 0;
        break;
    case 116: case 142: { // reentransi Kill
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kKill][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 122:
        *g_renderQueue[g_side] = g_rq[g_side][2];
        break;
    case 134:
        setPtrAt(g_rq[g_side][0], kQueueOff,
                 g_queue[g_side][2]);
        break;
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

int rec_FindTxdSlot(const char* name) {
    if (!recActive()) return 0;
    ++g_findCount;
    g_inRecorder = true;
    out("FindTxdSlot[sink](name=" + strTag(name) + "," +
        roadSnap() + ")");
    g_inRecorder = false;
    if (g_findCount == 1) tryMutate(11, 12);
    return g_pre.slot;
}
int rec_PushCurrentTxd() {
    if (!recActive()) return 0;
    ++g_pushCount;
    g_inRecorder = true;
    out("PushCurrentTxd[sink](" + roadSnap() + ")");
    g_inRecorder = false;
    if (g_pushCount == 1) tryMutate(21, 21);
    return 0x111;
}
int rec_SetCurrentTxd(int slot, const char* dbname) {
    if (!recActive()) return 0;
    ++g_setCount;
    g_inRecorder = true;
    out("SetCurrentTxd[sink](slot=" + num(slot) +
        ",dbname=" + strTag(dbname) + "," + roadSnap() + ")");
    g_inRecorder = false;
    if (g_setCount == 1) tryMutate(31, 31);
    return 0x222;
}
void* rec_RwTextureRead(const char* name, const char* mask) {
    if (!recActive()) return nullptr;
    ++g_readCount;
    g_inRecorder = true;
    out("RwTextureRead[sink](name=" + strTag(name) +
        ",mask=" + strTag(mask) + "," + roadSnap() + ")");
    g_inRecorder = false;
    if (g_readCount == 1) tryMutate(41, 42);
    return g_tex[g_side][g_pre.texIdx];
}
int rec_PopCurrentTxd() {
    if (!recActive()) return 0;
    ++g_popCount;
    g_inRecorder = true;
    out("PopCurrentTxd[sink](" + roadSnap() + ")");
    g_inRecorder = false;
    if (g_popCount == 1) tryMutate(51, 53);
    return 0x333;
}
void* rec_RwRasterLock(void* raster, int level, int mode) {
    if (!recActive()) return nullptr;
    ++g_lockCount;
    g_inRecorder = true;
    out("RwRasterLock[sink](raster=" + ptrTag(raster) +
        ",level=" + num(level) + ",mode=" + num(mode) + "," +
        roadSnap() + ")");
    g_inRecorder = false;
    if (g_lockCount == 1) tryMutate(61, 63);
    if (g_pre.lockRet == 1) return nullptr;
    if (g_pre.lockRet == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return g_locked[g_side][0];
}
int rec_OS_ThreadWait(void* thread) {
    if (!recActive()) return 0;
    ++g_waitCount;
    g_inRecorder = true;
    out("OS_ThreadWait[sink](thread=" + ptrTag(thread) + "," +
        killSnap() + ")");
    g_inRecorder = false;
    if (g_waitCount == 1) tryMutate(111, 116);
    return 0x444;
}
int rec_OS_ThreadClose(void* thread) {
    if (!recActive()) return 0;
    ++g_closeCount;
    g_inRecorder = true;
    out("OS_ThreadClose[sink](thread=" + ptrTag(thread) + "," +
        killSnap() + ")");
    g_inRecorder = false;
    if (g_closeCount == 1) tryMutate(121, 124);
    return 0x555;
}
int rec_Free(void* p) {
    if (!recActive()) return 0;
    ++g_freeCount;
    g_inRecorder = true;
    out("free[sink](queue=" + ptrTag(p) + "," + killSnap() +
        ")");
    g_inRecorder = false;
    if (g_freeCount == 1) tryMutate(131, 134);
    return 0x666;
}
int rec_OperatorDelete(void* p, size_t size) {
    (void)size;
    if (!recActive()) return 0;
    ++g_deleteCount;
    g_inRecorder = true;
    out("operatorDelete[sink](rq=" + ptrTag(p) + "," +
        killSnap() + ")");
    g_inRecorder = false;
    if (g_deleteCount == 1) tryMutate(141, 142);
    return 0x777;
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
    // Global kedua sisi disimpan/dipulihkan utuh.
    void* savedPtr[4][2] = {};
    unsigned char savedFlag[2] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            void** globals[4][2] = {
                {g_charset[0], g_charset[1]},
                {g_lockedPtr[0], g_lockedPtr[1]},
                {g_renderQueue[0], g_renderQueue[1]},
                {g_handle[0], g_handle[1]}};
            for (int i = 0; i < 4; ++i)
                for (int side = 0; side < 2; ++side)
                    *globals[i][side] = savedPtr[i][side];
            for (int side = 0; side < 2; ++side)
                *g_killFlag[side] = savedFlag[side];
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_ZN18CCustomRoadsignMgr10InitialiseEv",
        "_ZN11RenderQueue4KillEv"};
    const uintptr_t addr[2] = {0x6C908Cu, 0x267CD4u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w155 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w155 orig alamat ledger");
    if (!ok) return false;
    g_charset[0] = reinterpret_cast<void**>(base + 0xCC7EE0);
    g_lockedPtr[0] = reinterpret_cast<void**>(base + 0xCC7EE8);
    g_renderQueue[0] = reinterpret_cast<void**>(base + 0x89A238);
    g_handle[0] = reinterpret_cast<void**>(base + 0x89A218);
    g_killFlag[0] =
        reinterpret_cast<unsigned char*>(base + 0x89A230);
    // Slot GOT data orig harus menunjuk storage itu
    // (pLockedCharsetRaster adrp langsung, tanpa GOT).
    ok = *reinterpret_cast<void**>(base + 0x850520) ==
             static_cast<void*>(g_charset[0]) &&
         *reinterpret_cast<void**>(base + 0x84D190) ==
             static_cast<void*>(g_renderQueue[0]) &&
         *reinterpret_cast<void**>(base + 0x84A3D8) ==
             static_cast<void*>(g_handle[0]) &&
         *reinterpret_cast<void**>(base + 0x84EF98) ==
             static_cast<void*>(g_killFlag[0]);
    c.check(ok, "w155 slot GOT data orig global");
    if (!ok) return false;
    g_charset[1] = static_cast<void**>(c.revNamedFn(
        "rev__ZN18CCustomRoadsignMgr11pCharsetTexE"));
    g_lockedPtr[1] = static_cast<void**>(
        c.revNamedFn("rev__ZL20pLockedCharsetRaster"));
    g_renderQueue[1] =
        static_cast<void**>(c.revNamedFn("rev_renderQueue"));
    g_handle[1] = static_cast<void**>(
        c.revNamedFn("rev_GraphicsThreadHandle"));
    g_killFlag[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev_KillGraphicsThread"));
    ok = g_charset[1] && g_lockedPtr[1] && g_renderQueue[1] &&
         g_handle[1] && g_killFlag[1];
    c.check(ok, "w155 global rev");
    if (!ok) return false;
    void** globals[4][2] = {{g_charset[0], g_charset[1]},
                            {g_lockedPtr[0], g_lockedPtr[1]},
                            {g_renderQueue[0], g_renderQueue[1]},
                            {g_handle[0], g_handle[1]}};
    for (int i = 0; i < 4; ++i)
        for (int side = 0; side < 2; ++side)
            s.savedPtr[i][side] = *globals[i][side];
    for (int side = 0; side < 2; ++side)
        s.savedFlag[side] = *g_killFlag[side];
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
    // FindTxdSlot: orig EPc, rev EPKc; salah satu
    // nama wajib ada di tiap sisi.
    {
        int found[2] = {0, 0};
        patchSink("_ZN9CTxdStore11FindTxdSlotEPc",
                  reinterpret_cast<void*>(&rec_FindTxdSlot),
                  found);
        patchSink("_ZN9CTxdStore11FindTxdSlotEPKc",
                  reinterpret_cast<void*>(&rec_FindTxdSlot),
                  found);
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, "w155 slot GOT FindTxdSlot");
        if (!good) ok = false;
    }
    requireSink("_ZN9CTxdStore14PushCurrentTxdEv",
                reinterpret_cast<void*>(&rec_PushCurrentTxd),
                "w155 slot GOT PushCurrentTxd");
    requireSink("_ZN9CTxdStore13SetCurrentTxdEiPKc",
                reinterpret_cast<void*>(&rec_SetCurrentTxd),
                "w155 slot GOT SetCurrentTxd");
    requireSink("_Z13RwTextureReadPKcS0_",
                reinterpret_cast<void*>(&rec_RwTextureRead),
                "w155 slot GOT RwTextureRead");
    requireSink("_ZN9CTxdStore13PopCurrentTxdEv",
                reinterpret_cast<void*>(&rec_PopCurrentTxd),
                "w155 slot GOT PopCurrentTxd");
    requireSink("_Z12RwRasterLockP8RwRasterhi",
                reinterpret_cast<void*>(&rec_RwRasterLock),
                "w155 slot GOT RwRasterLock");
    requireSink("_Z13OS_ThreadWaitPv",
                reinterpret_cast<void*>(&rec_OS_ThreadWait),
                "w155 slot GOT OS_ThreadWait");
    requireSink("_Z14OS_ThreadClosePv",
                reinterpret_cast<void*>(&rec_OS_ThreadClose),
                "w155 slot GOT OS_ThreadClose");
    requireSink("free", reinterpret_cast<void*>(&rec_Free),
                "w155 slot GOT free");
    // operator delete: _ZdlPv orig, rev bisa sized.
    {
        int found[2] = {0, 0};
        patchSink("_ZdlPv",
                  reinterpret_cast<void*>(&rec_OperatorDelete),
                  found);
        patchSink("_ZdlPvm",
                  reinterpret_cast<void*>(&rec_OperatorDelete),
                  found);
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, "w155 slot GOT operator delete");
        if (!good) ok = false;
    }
    c.check(ok, "w155 GOT patch wave155");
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
        g_findCount = g_pushCount = g_setCount = 0;
        g_readCount = g_popCount = g_lockCount = 0;
        g_waitCount = g_closeCount = 0;
        g_freeCount = g_deleteCount = 0;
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

void runInitialise(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = unsigned char (*)();
        g_inClaim = true;
        unsigned char ret =
            reinterpret_cast<Fn>(g_claimFn[kInit][side])();
        g_inClaim = false;
        dumpInitState(ret);
    };
    // Dasar: 6 sink berurutan, slot preset 7,
    // TEX0 u16 jadi 3301, charset TEX0, locked
    // LOCKED0, ret 1; panggilan kedua tanpa seed
    // ulang mengulang persis.
    script(c,
           {"FindTxdSlot[sink](name=\"particle\",",
            "PushCurrentTxd[sink](",
            "SetCurrentTxd[sink](slot=7,dbname=NULL,",
            "RwTextureRead[sink](name=\"roadsignfont\","
            "mask=NULL,",
            "PopCurrentTxd[sink](",
            "RwRasterLock[sink](raster=RASTER0,level=0,"
            "mode=2,",
            "state ret=1 find=2 push=2 set=2 read=2 pop=2 "
            "lock=2 charset=TEX0,locked=LOCKED0,tex0("
            "raster=RASTER0,u16=3301),tex1(raster=RASTER1,"
            "u16=1234)"},
           {},
           "w155 initialise dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Slot preset -1 lalu INT_MAX diteruskan apa
    // adanya ke SetCurrentTxd.
    script(c,
           {"SetCurrentTxd[sink](slot=-1,dbname=NULL,",
            "SetCurrentTxd[sink](slot=2147483647,"
            "dbname=NULL,",
            "state ret=1 find=2"},
           {},
           "w155 initialise slot preset", [&](int side) {
               g_pre.slot = -1;
               invoke(side);
               seedAll(side);
               g_pre.slot = 2147483647;
               invoke(side);
           });
    // Texture preset TEX1 (u16 TEX1 yang ditulis)
    // dan hasil Lock null disimpan apa adanya.
    script(c,
           {"RwRasterLock[sink](raster=RASTER1,",
            "state ret=1 find=1 push=1 set=1 read=1 pop=1 "
            "lock=1 charset=TEX1,locked=NULL,tex0("
            "raster=RASTER0,u16=beef),tex1(raster=RASTER1,"
            "u16=3301)"},
           {},
           "w155 initialise tex1 lock null",
           [&](int side) {
               g_pre.texIdx = 1;
               g_pre.lockRet = 1;
               invoke(side);
           });
    // Hasil Lock sentinel disimpan apa adanya.
    script(c,
           {"state ret=1 find=1", "locked=SENTINEL,"},
           {},
           "w155 initialise lock sentinel",
           [&](int side) {
               g_pre.lockRet = 2;
               invoke(side);
           });
    // Mutasi 11 di Find: charset ditukar TEX1,
    // ditimpa store badan.
    script(c,
           {"mutasi(mode=11)",
            "state ret=1 find=1", "charset=TEX0,"},
           {},
           "w155 initialise mutasi find charset",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 di Find: locked ditukar LOCKED1,
    // ditimpa store akhir.
    script(c,
           {"mutasi(mode=12)", "locked=LOCKED0,"},
           {},
           "w155 initialise mutasi find locked",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 21 di Push: charset ditukar TEX1,
    // ditimpa store badan.
    script(c,
           {"mutasi(mode=21)", "charset=TEX0,"},
           {},
           "w155 initialise mutasi push", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    // Mutasi 31 di Set: charset ditukar TEX1,
    // ditimpa store badan.
    script(c,
           {"mutasi(mode=31)", "charset=TEX0,"},
           {},
           "w155 initialise mutasi set", [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side);
           });
    // Mutasi 41 di Read: charset ditukar TEX1,
    // ditimpa store badan sesudahnya.
    script(c,
           {"mutasi(mode=41)", "charset=TEX0,"},
           {},
           "w155 initialise mutasi read charset",
           [&](int side) {
               g_pre.mutateMode = 41;
               invoke(side);
           });
    // Mutasi 42 di Read: raster TEX0 ditukar
    // RASTER1, Lock melihatnya.
    script(c,
           {"mutasi(mode=42)",
            "RwRasterLock[sink](raster=RASTER1,"},
           {"RwRasterLock[sink](raster=RASTER0,"},
           "w155 initialise mutasi read raster",
           [&](int side) {
               g_pre.mutateMode = 42;
               invoke(side);
           });
    // Mutasi 51 di Pop: charset ditukar TEX1,
    // muat-ulang terlihat -- Lock RASTER1, akhir
    // charset TEX1 (u16 TEX1 tidak ditulis).
    script(c,
           {"mutasi(mode=51)",
            "RwRasterLock[sink](raster=RASTER1,",
            "charset=TEX1,locked=LOCKED0,tex0("
            "raster=RASTER0,u16=3301),tex1(raster=RASTER1,"
            "u16=1234)"},
           {},
           "w155 initialise mutasi pop charset",
           [&](int side) {
               g_pre.mutateMode = 51;
               invoke(side);
           });
    // Mutasi 52 di Pop: raster TEX0 ditukar
    // RASTER2, Lock melihatnya.
    script(c,
           {"mutasi(mode=52)",
            "RwRasterLock[sink](raster=RASTER2,"},
           {},
           "w155 initialise mutasi pop raster",
           [&](int side) {
               g_pre.mutateMode = 52;
               invoke(side);
           });
    // Mutasi 53 reentransi di Pop pertama:
    // bersarang penuh, luar Lock lagi.
    script(c,
           {"mutasi(mode=53)", "reentransi-selesai",
            "state ret=1 find=2 push=2 set=2 read=2 pop=2 "
            "lock=2 charset=TEX0,locked=LOCKED0"},
           {},
           "w155 initialise reentransi pop",
           [&](int side) {
               g_pre.mutateMode = 53;
               invoke(side);
           });
    // Mutasi 61 di Lock: locked ditukar LOCKED1,
    // ditimpa hasil kembali.
    script(c,
           {"mutasi(mode=61)", "locked=LOCKED0,"},
           {},
           "w155 initialise mutasi lock locked",
           [&](int side) {
               g_pre.mutateMode = 61;
               invoke(side);
           });
    // Mutasi 62 di Lock: charset ditukar TEX2,
    // akhir TEX2.
    script(c,
           {"mutasi(mode=62)", "charset=TEX2,"},
           {},
           "w155 initialise mutasi lock charset",
           [&](int side) {
               g_pre.mutateMode = 62;
               invoke(side);
           });
    // Mutasi 63 reentransi di Lock pertama:
    // bersarang penuh, luar menyimpan hasil
    // kembali sesudahnya.
    script(c,
           {"mutasi(mode=63)", "reentransi-selesai",
            "state ret=1 find=2 push=2 set=2 read=2 pop=2 "
            "lock=2 charset=TEX0,locked=LOCKED0"},
           {},
           "w155 initialise reentransi lock",
           [&](int side) {
               g_pre.mutateMode = 63;
               invoke(side);
           });
}

void runKill(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)();
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kKill][side])();
        g_inClaim = false;
        dumpKillState();
    };
    // Dasar MT: kill=1, Wait/Close THREAD0, handle
    // di-null-kan, free QUEUE0, delete RQ0, rq
    // tidak di-null-kan; panggilan kedua tanpa
    // seed ulang Wait/Close NULL + free/delete
    // lagi.
    script(c,
           {"OS_ThreadWait[sink](thread=THREAD0,",
            "OS_ThreadClose[sink](thread=THREAD0,",
            "OS_ThreadWait[sink](thread=NULL,",
            "free[sink](queue=QUEUE0,",
            "operatorDelete[sink](rq=RQ0,",
            "state wait=2 close=2 free=2 delete=2 rq=RQ0,"
            "handle=NULL,kill=1"},
           {},
           "w155 kill dasar mt", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Single-thread: multi=0, kill preset 1 dan
    // handle THREAD0 tidak disentuh, tanpa
    // Wait/Close; lalu multi=255 jalur MT.
    script(c,
           {"state wait=0 close=0 free=1 delete=1 rq=RQ0,"
            "handle=THREAD0,kill=1",
            "state wait=1 close=1 free=2 delete=2 rq=RQ0,"
            "handle=NULL,kill=1"},
           {},
           "w155 kill single lalu 255", [&](int side) {
               g_rq[side][0][kMultiOff] = 0;
               *g_killFlag[side] = 1;
               invoke(side);
               seedAll(side);
               g_rq[side][0][kMultiOff] = 255;
               invoke(side);
           });
    // Handle null MT + queueStart null diteruskan
    // apa adanya ke Wait/Close/free.
    script(c,
           {"OS_ThreadWait[sink](thread=NULL,",
            "OS_ThreadClose[sink](thread=NULL,",
            "free[sink](queue=NULL,",
            "operatorDelete[sink](rq=RQ0,",
            "state wait=1 close=1 free=1 delete=1"},
           {},
           "w155 kill handle queue null", [&](int side) {
               *g_handle[side] = nullptr;
               setPtrAt(g_rq[side][0], kQueueOff, nullptr);
               invoke(side);
           });
    // queueStart sentinel diteruskan ke free.
    script(c,
           {"free[sink](queue=SENTINEL,",
            "state wait=1 close=1 free=1 delete=1"},
           {},
           "w155 kill queue sentinel", [&](int side) {
               setPtrAt(g_rq[side][0], kQueueOff,
                        reinterpret_cast<void*>(
                            static_cast<uintptr_t>(
                                0xDEAD0000u)));
               invoke(side);
           });
    // Mutasi 111 di Wait: handle ditukar THREAD1,
    // Close melihatnya lalu di-null-kan.
    script(c,
           {"mutasi(mode=111)",
            "OS_ThreadClose[sink](thread=THREAD1,",
            "handle=NULL,kill=1"},
           {},
           "w155 kill mutasi wait handle", [&](int side) {
               g_pre.mutateMode = 111;
               invoke(side);
           });
    // Mutasi 112 di Wait: renderQueue ditukar RQ1,
    // muat-ulang terlihat -- free/delete RQ1.
    script(c,
           {"mutasi(mode=112)",
            "free[sink](queue=QUEUE1,",
            "operatorDelete[sink](rq=RQ1,",
            "state wait=1 close=1 free=1 delete=1 rq=RQ1,"},
           {"operatorDelete[sink](rq=RQ0,"},
           "w155 kill mutasi wait rq", [&](int side) {
               g_pre.mutateMode = 112;
               invoke(side);
           });
    // Mutasi 113 di Wait: renderQueue ditukar
    // null, tanpa free/delete, handle tetap
    // di-null-kan.
    script(c,
           {"mutasi(mode=113)",
            "state wait=1 close=1 free=0 delete=0 rq=NULL,"
            "handle=NULL,kill=1"},
           {"free[sink]"},
           "w155 kill mutasi wait rq null", [&](int side) {
               g_pre.mutateMode = 113;
               invoke(side);
           });
    // Mutasi 114 di Wait: kill ditukar 0, store
    // sudah lewat, akhir 0.
    script(c,
           {"mutasi(mode=114)", "handle=NULL,kill=0"},
           {},
           "w155 kill mutasi wait killflag", [&](int side) {
               g_pre.mutateMode = 114;
               invoke(side);
           });
    // Mutasi 115 di Wait: multi RQ0 ditukar 0,
    // gate tidak dibaca ulang.
    script(c,
           {"mutasi(mode=115)",
            "state wait=1 close=1 free=1 delete=1",
            "rq0(multi=0,queue=QUEUE0)"},
           {},
           "w155 kill mutasi wait multi", [&](int side) {
               g_pre.mutateMode = 115;
               invoke(side);
           });
    // Mutasi 116 reentransi di Wait pertama:
    // bersarang penuh, luar Close NULL lalu
    // free/delete lagi.
    script(c,
           {"mutasi(mode=116)", "reentransi-selesai",
            "OS_ThreadClose[sink](thread=NULL,",
            "state wait=2 close=2 free=2 delete=2 rq=RQ0,"
            "handle=NULL,kill=1"},
           {},
           "w155 kill reentransi wait", [&](int side) {
               g_pre.mutateMode = 116;
               invoke(side);
           });
    // Mutasi 121 di Close: handle ditukar THREAD1,
    // ditimpa null store.
    script(c,
           {"mutasi(mode=121)", "handle=NULL,kill=1"},
           {},
           "w155 kill mutasi close handle", [&](int side) {
               g_pre.mutateMode = 121;
               invoke(side);
           });
    // Mutasi 122 di Close: renderQueue ditukar
    // RQ2, free/delete RQ2.
    script(c,
           {"mutasi(mode=122)",
            "free[sink](queue=QUEUE2,",
            "operatorDelete[sink](rq=RQ2,"},
           {"operatorDelete[sink](rq=RQ0,"},
           "w155 kill mutasi close rq", [&](int side) {
               g_pre.mutateMode = 122;
               invoke(side);
           });
    // Mutasi 123 di Close: renderQueue ditukar
    // null, tanpa free/delete.
    script(c,
           {"mutasi(mode=123)",
            "state wait=1 close=1 free=0 delete=0 rq=NULL,"
            "handle=NULL,kill=1"},
           {"free[sink]"},
           "w155 kill mutasi close rq null", [&](int side) {
               g_pre.mutateMode = 123;
               invoke(side);
           });
    // Mutasi 124 di Close: kill ditukar 0.
    script(c,
           {"mutasi(mode=124)", "handle=NULL,kill=0"},
           {},
           "w155 kill mutasi close killflag", [&](int side) {
               g_pre.mutateMode = 124;
               invoke(side);
           });
    // Mutasi 131 di free: renderQueue ditukar RQ1,
    // delete tetap RQ0 (cache -- bukti fix).
    script(c,
           {"mutasi(mode=131)",
            "operatorDelete[sink](rq=RQ0,",
            "state wait=1 close=1 free=1 delete=1 rq=RQ1,"},
           {"operatorDelete[sink](rq=RQ1,"},
           "w155 kill mutasi free rq", [&](int side) {
               g_pre.mutateMode = 131;
               invoke(side);
           });
    // Mutasi 132 di free: renderQueue ditukar
    // null, delete tetap RQ0.
    script(c,
           {"mutasi(mode=132)",
            "operatorDelete[sink](rq=RQ0,",
            "state wait=1 close=1 free=1 delete=1 rq=NULL,"},
           {},
           "w155 kill mutasi free rq null", [&](int side) {
               g_pre.mutateMode = 132;
               invoke(side);
           });
    // Mutasi 133 di free: handle ditukar THREAD1,
    // akhir THREAD1 (null store sudah lewat).
    script(c,
           {"mutasi(mode=133)", "handle=THREAD1,kill=1"},
           {},
           "w155 kill mutasi free handle", [&](int side) {
               g_pre.mutateMode = 133;
               invoke(side);
           });
    // Mutasi 134 di free: queueStart RQ0 ditukar
    // QUEUE2, delete tetap RQ0.
    script(c,
           {"mutasi(mode=134)",
            "operatorDelete[sink](rq=RQ0,",
            "rq0(multi=1,queue=QUEUE2)"},
           {},
           "w155 kill mutasi free queue", [&](int side) {
               g_pre.mutateMode = 134;
               invoke(side);
           });
    // Mutasi 141 di delete: renderQueue ditukar
    // null, akhir null.
    script(c,
           {"mutasi(mode=141)",
            "state wait=1 close=1 free=1 delete=1 rq=NULL,"},
           {},
           "w155 kill mutasi delete rq null", [&](int side) {
               g_pre.mutateMode = 141;
               invoke(side);
           });
    // Mutasi 142 reentransi di delete pertama:
    // bersarang Wait/Close NULL/free/delete.
    script(c,
           {"mutasi(mode=142)", "reentransi-selesai",
            "state wait=2 close=2 free=2 delete=2 rq=RQ0,"
            "handle=NULL,kill=1"},
           {},
           "w155 kill reentransi delete", [&](int side) {
               g_pre.mutateMode = 142;
               invoke(side);
           });
}

} // namespace wave155

// ------------------------------------------------------------- case
DT_TEST(wave155, w155_roadsign_initialise,
        "_ZN18CCustomRoadsignMgr10InitialiseEv") {
    using namespace wave155;
    Sides sides;
    if (!setup(c, sides)) return;
    runInitialise(c);
}

DT_TEST(wave155, w155_render_queue_kill,
        "_ZN11RenderQueue4KillEv") {
    using namespace wave155;
    Sides sides;
    if (!setup(c, sides)) return;
    runKill(c);
}
