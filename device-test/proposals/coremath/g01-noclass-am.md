# CORE/MATH grup 01 — no-class A–M + CColourSet/CPed/CSerializedColTriangle/CCurrentVehicle

Draft proposal adapter A/B (harness verified). Bukan kode terintegrasi: tidak menyentuh CMakeLists/ledger/docs/adapter yang ada, tidak commit/push, tidak memakai perangkat. Pasangan draft: `g01-noclass-am.cpp` di folder yang sama.

## Ringkasan hitungan

- Total grup: **77 fungsi** belum-verified dari `ledger/functions-arm64.csv` (`subsystem='Core/Math'`, `status!='verified'`): tanpa-class demangled A–M **case-insensitive 70** (termasuk `bIsLampPost(int)` huruf kecil b — tanpa itu hitungannya 69/76, ini sumber selisih hitungan awal 66/73), `CColourSet` 3, `CPed` 2, `CSerializedColTriangle` 1, `CCurrentVehicle` 1.
- **bisa-A/B-langsung: 45** · **parsial: 14** · **tidak-bisa: 18**.
- `CColourSet` ctor C1/C2 adalah 2 baris ledger di alamat yang sama (0x501E6C), jadi 77 baris = 76 alamat berbeda.
- Draft cpp mencakup **43 dari 45** fungsi langsung dalam 10 case; 2 langsung berat (`InitModelIndices`, `MatchAllModelStrings`) diresepkan di bawah karena tabel 116/169 simbol globalnya mekanis tapi panjang. Draft lolos `g++ -std=c++17 -fsyntax-only` di host (cek sintaks saja, BUKAN bukti A/B).
- Klasifikasi: *langsung* = semua cabang fungsi itu sendiri bisa dijalankan dengan input fake + seed global identik kedua sisi dan hasilnya teramati; *parsial* = hanya sebagian jalur aman/teramati (jangan masukkan mangled-nya ke daftar `DT_TEST`, karena lulus case akan menaikkan ledger ke `verified` padahal buktinya sebagian); *tidak-bisa* = butuh state render/RW/dunia/OS hidup, alokasi allocator game, atau hang.

## Pola adapter yang diikuti

- `framework.h`: `c.pair(mangled,o,r)` resolve orig (dlsym, fallback base+alamat ledger untuk simbol lokal `_ZL...`) dan rev (`rev_` prefix); tiap case fork sendiri, crash/timeout tercatat per case. `expectF32`/`expectMem` toleransi float ~1 ULP, NaN==NaN dan inf==inf lolos.
- `test_maths.cpp`: struct lokal cermin layout ABI, sentinel prefill supaya field tak-ditulis ikut dibandingkan, mask byte yang memang tak terdefinisi (pad/uninitialised).
- `test_core_vector.cpp`: edge case dulu (nol, ekstrem 1e30/1e-30, signed zero) lalu random `c.frand/c.irand` (rng seed tetap 0xC0FFEE).
- `test_core_util.cpp`: global data di-resolve kedua sisi, di-seed identik sebelum tiap operasi, snapshot dibandingkan; fungsi jam asli hanya toleransi dan dikeluarkan dari daftar `DT_TEST` (pola sama untuk `GetMillisecondTime`/`GetOSWPerformanceTime` di sini).
- Preseden seeding yang sudah ada di adapter lain: `CWorld::Players`/`PlayerInFocus` (test_events/test_hud_core2/test_wave10), `TheCamera` 0xDB0 + `ms_modelInfoPtrs` (test_models_misc/test_platform_world), pool `ms_p*Pool` (test_wave10), `MobileSettings::settings` (test_hud_core2), `m_pWidgets` (test_hud_core2), satu global `MI_*` (test_platform_world).
- Trik identitas: global orig/rev terpisah tapi di-seed menunjuk buffer fake adapter yang sama untuk objek read-only, sehingga return pointer/reference bisa dibandingkan identitasnya. Berbahaya untuk fungsi yang menulis lewat pointer itu (dobel-apply) — tidak dipakai di situ.

## Tabel 77 fungsi

| # | Alamat | Fungsi (demangled) | Mangled | Kelas ledger | Klasifikasi | Alasan / seed / edge |
|---|---|---|---|---|---|---|
| 1 | 0x4D9438 | `AppEventHandler(RsEvent, void*)` | `_Z15AppEventHandler7RsEventPv` | — | parsial | Hanya event tak dikenal (return 2); event dikenal dispatch Idle/PluginAttach/RW-init/shutdown/FrontendIdle. Static firstFrame tak teramati. Jangan masuk DT_TEST. |
| 2 | 0x4B035C | `bIsLampPost(int)` | `_Z11bIsLampPosti` | — | bisa-A/B-langsung | Seed 14 global MI_* uint16 kedua sisi, sweep model -5..300 + nilai 0xFFF0..0xFFFF/duplikat. Di draft cpp. |
| 3 | 0x4F5DFC | `CalcNewDelta(RwV2d*, RwV2d*)` | `_Z12CalcNewDeltaP5RwV2dS0_` | — | bisa-A/B-langsung | Murni (b.x-a.x)/(b.y-a.y); dy=0 -> inf/NaN quirk, NaN/inf input. Di draft cpp. |
| 4 | 0x55B978 | `CameraCreate(int, int, int)` | `_Z12CameraCreateiii` | — | tidak-bisa | Alokasi RwCamera/frame/raster asli + CameraDestroy di jalur gagal (termasuk camera=null quirk); butuh RW engine hidup, leak/destroy tak teramati aman. |
| 5 | 0x4BF020 | `CameraObscuredByWaterLevel()` | `_Z26CameraObscuredByWaterLevelv` | — | parsial | Seed TheCamera ActiveCam/Source bisa, tapi CWaterLevel::GetWaterLevel membaca tabel air global yang belum di-seed; realistis hanya jalur false (tak ada air). Jalur true butuh seeding tabel water. |
| 6 | 0x501E6C | `CColourSet::CColourSet(int, int)` | `_ZN10CColourSetC1Eii` | CColourSet | bisa-A/B-langsung | Semua 8x23 kombinasi time/weather aman (tabel CTimeCycle[8][23], tanpa bounds check di luar itu jangan). Sentinel prefill, banding range float near + integer exact. Di draft cpp. |
| 7 | 0x501E6C | `CColourSet::CColourSet(int, int)` | `_ZN10CColourSetC2Eii` | CColourSet | bisa-A/B-langsung | Alamat sama dengan C1; adapter sama, hasil C2 dibandingkan ke orig C1. Di draft cpp. |
| 8 | 0x5023E8 | `CColourSet::Interpolate(CColourSet*, CColourSet*, float, float, bool)` | `_ZN10CColourSet11InterpolateEPS_S0_ffb` | CColourSet | bisa-A/B-langsung | Seed Players (kendaraan null/tipe 0,3,4,5), RQCaps[4|5|14], MobileSettings+0x10; matriks cap far-clip 450/625/700/800, flag skip sky/sun/cloud, faktor NaN/inf/ekstrapolasi (wrap 16-bit). FindPlayerVehicle dipanggil s.d. 3x/sisi, seed harus konsisten. Di draft cpp. |
| 9 | 0x504BCC | `CCurrentVehicle::Process()` | `_ZN15CCurrentVehicle7ProcessEv` | CCurrentVehicle | parsial | Seed Players/focus/ped flag+myVehicle bisa untuk jalur tanpa kendaraan (pCurrentVehicle=null) tapi CHud::SetVehicleName(nullptr) side-effect HUD tak dibandingkan; jalur kendaraan butuh ms_modelInfoPtrs+TheText.Get+SetVehicleName(gxt) — risiko crash teks belum init. |
| 10 | 0x4F3EC0 | `CheckReferences(CEntity*)` | `_Z15CheckReferencesP7CEntity` | — | bisa-A/B-langsung | Fake entity pReferences+0x38, daftar 0..4 node, sentinel tak berubah. Siklik=hang, nullptr crash: jangan diuji. Di draft cpp. |
| 11 | 0x49EEB8 | `CheckValidCam()` | `_Z13CheckValidCamv` | — | bisa-A/B-langsung | Stub bare ret; hanya bukti tidak crash. Di draft cpp. |
| 12 | 0x4D06D0 | `ClumpAtomicCloneAndAttach(RpAtomic*, void*)` | `_ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv` | — | tidak-bisa | RpAtomicClone/SetFrame/RpClumpAddAtomic asli: alokasi RW + mutasi clump/frame; fake struct tak cukup. Simbol _ZL bisa di-resolve via fallback base+addr loader, tapi state RW tidak. |
| 13 | 0x4F5BEC | `CPed::RemoveLighting(bool)` | `_ZN4CPed14RemoveLightingEb` | CPed | tidak-bisa | RemoveLights/SetAmbientColours/DeActivateDirectional: mutasi state lighting RW global, arg bool diabaikan, tak ada return teramati; tanpa world/lights risiko crash + asimetri global antar sisi. |
| 14 | 0x4F5B14 | `CPed::SetupLighting()` | `_ZN4CPed13SetupLightingEv` | CPed | tidak-bisa | ActivateDirectional/SetFxEnvMapLightMult/GenerateLights/GetLightingFromCol/SetLightColours; jalur scorched pun menyentuh Scene.world. State lighting global tak bisa di-seed/dibandingkan aman. |
| 15 | 0x5585FC | `CreateCarColourTexture(unsigned char, unsigned char, unsigned char)` | `_Z22CreateCarColourTexturehhh` | — | tidak-bisa | RwImageCreate/Malloc/raster/texture asli; alokasi RW + kepemilikan tak teramati tanpa engine. |
| 16 | 0x4D7B88 | `CreateIdleThread()` | `_Z16CreateIdleThreadv` | — | bisa-A/B-langsung | Stub kosong. Di draft cpp. |
| 17 | 0x4D1EF4 | `CSerializedColTriangle::Fixup(CSerializedColTriangle*, int)` | `_ZN22CSerializedColTriangle5FixupEPS_i` | CSerializedColTriangle | bisa-A/B-langsung | num 0..256, elemen 8B->16B zero-extend, mask pad tail 0x0E..0x0F (isi malloc), free hasil. num negatif=malloc raksasa jangan. Di draft cpp. |
| 18 | 0x4D7968 | `Diag_GetFPS()` | `_Z11Diag_GetFPSv` | — | bisa-A/B-langsung | Seed curMS+msCollected[40] kedua sisi; delta 0->inf, negatif, curMS negatif (modulo unsigned). Hindari overflow int32 latest-oldest. Di draft cpp. |
| 19 | 0x4DD204 | `DisableHorn()` | `_Z11DisableHornv` | — | bisa-A/B-langsung | Seed Players/ped/vehicle/remote; tipe {3,4,5,6}, remote, IsDriver (pDriver+0x5A0). Gate ped+0x708 praktis mati via FindPlayerVehicle. Di draft cpp. |
| 20 | 0x4D79C4 | `DisplayFPS()` | `_Z10DisplayFPSv` | — | tidak-bisa | OS_TimeMS asli + gambar font (CFont global/RsGlobal); nondeterministik + render state. |
| 21 | 0x4D7E98 | `DoFade()` | `_Z6DoFadev` | — | parsial | Hanya jalur diam: seed CTimer pause atau FadeValue=0+StillToFadeOut/JustLoaded=0. Jalur aktif: TheCamera.Fade/ProcessFade + DrawRect sprite. |
| 22 | 0x55C2BC | `DoHaspChecks()` | `_Z12DoHaspChecksv` | — | bisa-A/B-langsung | Selalu true. Di draft cpp. |
| 23 | 0x4D8058 | `DoRWStuffEndOfFrame(bool)` | `_Z19DoRWStuffEndOfFrameb` | — | tidak-bisa | DebugDisplayTextBuffer/FlushObrsPrintfs/RwCameraEndUpdate(Scene.camera)/swap raster; butuh kamera RW hidup. |
| 24 | 0x4D7C28 | `DoRWStuffStartOfFrame(short, short, short, short, short, short, short)` | `_Z21DoRWStuffStartOfFramesssssss` | — | tidak-bisa | CameraSize/RwCameraClear/RsCameraBeginUpdate/DrawRect pada Scene.camera asli; render state global. |
| 25 | 0x4D7D54 | `DoRWStuffStartOfFrame_Horizon(short, short, short, short, short, short, short)` | `_Z29DoRWStuffStartOfFrame_Horizonsssssss` | — | tidak-bisa | Seperti di atas + FindPlayerPed/sky colours/RenderSkyPolys; argumen diabaikan tapi efek render penuh. |
| 26 | 0x4F0480 | `FindPlayerCentreOfWorld(int)` | `_Z23FindPlayerCentreOfWorldi` | — | bisa-A/B-langsung | Seed bCarsGeneratedAroundCamera, Players, TheCamera (placeable head), remote/ped/vehicle fake sama; quirk langkah tengah pakai ped focus. Di draft cpp. |
| 27 | 0x4F050C | `FindPlayerCentreOfWorld_NoSniperShift(int)` | `_Z37FindPlayerCentreOfWorld_NoSniperShifti` | — | bisa-A/B-langsung | Seperti Centre, indeks 0/1 saja: quirk indeks mentah -1 membaca Players[-1] jangan diuji. Null ped -> NullVec. Di draft cpp. |
| 28 | 0x4EFEA8 | `FindPlayerCoors(int)` | `_Z15FindPlayerCoorsi` | — | bisa-A/B-langsung | Null ped -> origin; ped/vehicle, matriks vs transform. Di draft cpp. |
| 29 | 0x4F0414 | `FindPlayerEntity(int)` | `_Z16FindPlayerEntityi` | — | bisa-A/B-langsung | Ped hadir: ped vs vehicle. Null ped crash (quirk) jangan. Di draft cpp. |
| 30 | 0x4F06C0 | `FindPlayerHeading(int)` | `_Z17FindPlayerHeadingi` | — | bisa-A/B-langsung | Indeks 0/1 saja (mentah); matriks atan2f(-xy,yy) vs heading transform; remote/vehicle/ped. Null entity crash jangan. Di draft cpp. |
| 31 | 0x4F0734 | `FindPlayerHeight()` | `_Z16FindPlayerHeightv` | — | bisa-A/B-langsung | Ped focus hadir, matriks vs transform, kendaraan diabaikan. Null ped crash jangan. Di draft cpp. |
| 32 | 0x4F0378 | `FindPlayerSpeed(int)` | `_Z15FindPlayerSpeedi` | — | bisa-A/B-langsung | moveSpeed+0x68 ped/vehicle. Null ped crash jangan. Di draft cpp. |
| 33 | 0x4EFE54 | `FindPlayerTrain(int)` | `_Z15FindPlayerTraini` | — | bisa-A/B-langsung | Null/tak di kendaraan/baseType!=6 -> null; baseType 6 -> vehicle. Di draft cpp. |
| 34 | 0x4EFDEC | `FindPlayerVehicle(int, bool)` | `_Z17FindPlayerVehicleib` | — | bisa-A/B-langsung | Null/tak di kendaraan -> null; includeRemote true/false. Di draft cpp. |
| 35 | 0x4F0454 | `FindPlayerWanted(int)` | `_Z16FindPlayerWantedi` | — | bisa-A/B-langsung | Return PlayerPedData.m_Wanted (+0x08) identitas fake sama; player -1/0/1. Di draft cpp. |
| 36 | 0x54E050 | `FindSplinePathPositionFloat(float*, float*, float, unsigned int&)` | `_Z27FindSplinePathPositionFloatPfS_fRj` | — | bisa-A/B-langsung | Murni; node 4 float, marker awal 5, lerp vs Bezier, marker maju/reset, segmen nol, NaN t clamp 1. count 0/marker<5 OOB jangan. Di draft cpp. |
| 37 | 0x54DDFC | `FindSplinePathPositionVector(CVector*, float*, float, unsigned int&)` | `_Z28FindSplinePathPositionVectorP7CVectorPffRj` | — | bisa-A/B-langsung | Seperti float + seed TheCamera offset+0x860 & MAX_CUTJUMP_TIME=32; node 10 float marker 11; NaN t clamp 0; divisor tetap 1000 saat lewat akhir. Di draft cpp. |
| 38 | 0x4D92C4 | `FrontendIdle()` | `_Z12FrontendIdlev` | — | tidak-bisa | Update pads/menu, OS_ThreadSleep(16000), render frontend penuh; hang/sleep + state menu/audio. |
| 39 | 0x4B13C8 | `FTrunc(float, int)` | `_Z6FTruncfi` | — | bisa-A/B-langsung | Murni powf/modff; digits -10..100, INT_MAX wrap digits+1, INT_MIN, NaN/inf/1e30. Di draft cpp. |
| 40 | 0x55B838 | `GameInit()` | `_Z8GameInitv` | — | tidak-bisa | Initialise3D (RW init) + srand(RsTimer()) mutasi RNG global. |
| 41 | 0x49E940 | `GetAccidentManager()` | `_Z18GetAccidentManagerv` | — | bisa-A/B-langsung | Singleton lazy: non-null, stabil, 16 slot ternolkan (mask pad). Pointer antar sisi beda memang. Di draft cpp. |
| 42 | 0x4F50C0 | `GetBufferID(CEntity*)` | `_Z11GetBufferIDP7CEntity` | — | parsial | Jalur null (rwObject/geometry/repEntry) fake-able; jalur akhir emu_ArraysGetID(vertexBufferRef) bergantung state arrays emu global, ID tak terprediksi antar sisi. |
| 43 | 0x49EEA0 | `GetCurrentCameraPad()` | `_Z19GetCurrentCameraPadv` | — | bisa-A/B-langsung | Seed currentPad fake; null -> &Pads[0] per sisi. Di draft cpp. |
| 44 | 0x551C68 | `GetFilename(char const*)` | `_Z11GetFilenamePKc` | — | bisa-A/B-langsung | Quirk tanpa backslash path+1; kosong bandingkan offset saja jangan deref; nullptr crash jangan. Di draft cpp. |
| 45 | 0x4D859C | `GetLevelSplashScreen(int)` | `_Z20GetLevelSplashScreeni` | — | bisa-A/B-langsung | Indeks 0..3 {null,splash1..3}; OOB tanpa bounds check jangan. Di draft cpp. |
| 46 | 0x504350 | `GetMillisecondTime()` | `_Z18GetMillisecondTimev` | — | parsial | Jam asli RsTimer: hanya bracket orig/rev/orig + toleransi monoton, bukan bitwise. Jangan masuk DT_TEST. |
| 47 | 0x4D022C | `GetNameAndDamage(char const*, char*, bool&)` | `_Z16GetNameAndDamagePKcPcRb` | — | bisa-A/B-langsung | _dam case-sensitive, _l0/_L0 fold, len<4 dengan prefix guard dikenal (baca sebelum name quirk). Sentinel out penuh. Di draft cpp. |
| 48 | 0x4C0218 | `GetNearestDistanceOfPedSphereToCameraNearClip(CPed*)` | `_Z45GetNearestDistanceOfPedSphereToCameraNearClipP4CPed` | — | tidak-bisa | AnimatePedColModelSkinnedWorld(modelInfo,clump) skinning RW + sphere array + Scene.camera nearPlane + active cam; fake modelInfo/clump risiko crash dalam. |
| 49 | 0x50432C | `GetOSWPerformanceTime()` | `_Z21GetOSWPerformanceTimev` | — | parsial | Jam asli OS_TimeAccurate*1e6 -> u64; bracket+toleransi saja, bukan bitwise. |
| 50 | 0x4CA0A8 | `GetReturnAddress()` | `_Z16GetReturnAddressv` | — | bisa-A/B-langsung | Selalu nullptr (quirk). Di draft cpp. |
| 51 | 0x4CA0B0 | `GetStackPointer()` | `_Z15GetStackPointerv` | — | bisa-A/B-langsung | Selalu nullptr (quirk). Di draft cpp. |
| 52 | 0x4D8E60 | `Idle(void*, bool)` | `_Z4IdlePvb` | — | tidak-bisa | Frame game penuh: timer/process/render/audio/menu; state dunia hidup. |
| 53 | 0x4D7B84 | `IdleThread(void*)` | `_Z10IdleThreadPv` | — | tidak-bisa | HANG: loop tak berujung (self-branch). Jangan pernah dipanggil; timeout fork bukan bukti perilaku. |
| 54 | 0x55B648 | `Initialise3D(void*)` | `_Z12Initialise3DPv` | — | tidak-bisa | RsRwInitialize + CGame::InitialiseRenderWare; init RW global sekali jalan. |
| 55 | 0x4D93F4 | `InitialiseGame()` | `_Z14InitialiseGamev` | — | tidak-bisa | ProcessShaderCache + CGame::Initialise(DATA\\GTA.DAT) + AudioEngine.Restart; file IO + dunia. |
| 56 | 0x55E6D0 | `InitModelIndices()` | `_Z16InitModelIndicesv` | — | bisa-A/B-langsung | Seed sentinel lalu bandingkan 116 global MI_*/MODELID_* =0xFFFF kedua sisi (save/restore tak perlu, fork per case). Langsung tapi berat: resep di bawah, tidak di draft cpp. Verifikasi tiap simbol MI ter-resolve dulu. |
| 57 | 0x4D9534 | `IntToStr(int, char*)` | `_Z8IntToStriPc` | — | bisa-A/B-langsung | Quirk digit dari truncasi int16 (32768/100000/INT_MIN); sentinel buffer penuh + random int32. Di draft cpp. |
| 58 | 0x4CA5E0 | `IsDummyPointerValid(CDummy*)` | `_Z19IsDummyPointerValidP6CDummy` | — | bisa-A/B-langsung | Seed pool dummy fake; index==size diterima quirk, window offset<32, size 0. Di draft cpp. |
| 59 | 0x4CA624 | `IsDummyPointerValid_NotInWorld(CDummy*)` | `_Z30IsDummyPointerValid_NotInWorldP6CDummy` | — | bisa-A/B-langsung | Sama persis dengan IsDummyPointerValid (tanpa cek in-world). Di draft cpp. |
| 60 | 0x4CE0E4 | `IsEntityPointerValid(CEntity*)` | `_Z20IsEntityPointerValidP7CEntity` | — | bisa-A/B-langsung | Seed 5 pool fake (stride/window per tipe), type+0x5A&7: 0/7 false, 6 true, building flags, object big/entry, vehicle fake-plane/entry, ped entry/player/rekursi vehicle, dummy. Di draft cpp. |
| 61 | 0x4DF468 | `IsPinchZooming(bool)` | `_Z14IsPinchZoomingb` | — | parsial | Widget null -> false; widget ada + 0 sentuhan -> false/bZooming=0. Jalur zoom butuh GetNumTouches>=2 (state sentuh OS tak bisa di-seed) + vtable widget; statik bZooming/fLastDistance tak teramati langsung. |
| 62 | 0x4F03BC | `IsPlayerRemotePlane()` | `_Z19IsPlayerRemotePlanev` | — | bisa-A/B-langsung | Seed Players focus; remote type 4 vs lain, null ped/remote/tak di kendaraan. Di draft cpp. |
| 63 | 0x4DAD40 | `IsPointerDown(unsigned int, unsigned int)` | `_Z13IsPointerDownjj` | — | parsial | LIB_PointerGetButton state pointer OS; di test app tanpa sentuhan hanya jalur (state|1)!=3. Sweep a/b tetap berguna tapi bukan bukti jalur down. |
| 64 | 0x55BDCC | `LightsCreate(RpWorld*)` | `_Z12LightsCreateP7RpWorld` | — | parsial | Hanya world=null -> return null. Non-null: RpLightCreate/frame/rotate/RpWorldAddLight asli + global pAmbient/pDirect/pExtraDirectionals. |
| 65 | 0x4F5E14 | `LimitFrustumVector(CVector&, CVector const&, float)` | `_Z18LimitFrustumVectorR7CVectorRKS_f` | — | bisa-A/B-langsung | Murni fma; dz=0 inf/NaN, alias vec==base NaN quirk, NaN/inf. Di draft cpp. |
| 66 | 0x4E0224 | `LittleTest()` | `_Z10LittleTestv` | — | parsial | Hanya increment statik lokal Cunt; teramati hanya bila simbol _ZZ10LittleTestvE4Cunt ter-resolve kedua sisi (data symbol, fallback loader hanya untuk fungsi ledger) — cek dulu, kalau tidak cuma bukti tak crash. |
| 67 | 0x4D85AC | `LoadingScreen(char const*, char const*, char const*)` | `_Z13LoadingScreenPKcS0_S0_` | — | bisa-A/B-langsung | Seed m_bActive=0 (NewChunkLoaded no-op), bandingkan m_LoadingGxtMsg1/2; msg null tak menyet msg2; pesan <=79 char. Di draft cpp. |
| 68 | 0x551C94 | `LoadingScreenLoadingFile(char const*)` | `_Z24LoadingScreenLoadingFilePKc` | — | bisa-A/B-langsung | Seed m_bActive=0, bandingkan gString + GxtMsg; quirk GetFilename path+1; path pendek saja (sprintf tanpa batas ke gString[0x160]). Di draft cpp. |
| 69 | 0x4B05B0 | `MakeAngleLessThan180(float&)` | `_Z20MakeAngleLessThan180Rf` | — | bisa-A/B-langsung | Wrap berulang; |angle|<=1e6 di draft (1e30/inf = hang loop), NaN bit utuh, +-pi batas. Di draft cpp. |
| 70 | 0x55295C | `MatchAllModelStrings()` | `_Z20MatchAllModelStringsv` | — | bisa-A/B-langsung | Seed ms_modelInfoPtrs semua null + cursor 0 -> 169 MI ditulis 0; lalu fake modelInfo hashKey cocok untuk jalur hit/duplikat (lamppost1/Money/trafficlight1). Langsung tapi berat: resep di bawah, tidak di draft cpp. |
| 71 | 0x5572F4 | `MatchModelStringUint16(char*, unsigned short)` | `_Z22MatchModelStringUint16Pct` | — | bisa-A/B-langsung | Stub kosong, buffer sentinel tak berubah, nullptr aman. Di draft cpp. |
| 72 | 0x4CBD70 | `MaterialUpdateUVAnimCB(RpMaterial*, void*)` | `_Z22MaterialUpdateUVAnimCBP10RpMaterialPv` | — | parsial | Fake material zeroed: jalur RpMaterialUVAnimExists=false -> return material. Jalur exists butuh plugin UV-anim RW + CTimer::ms_fTimeStep, efek anim tak teramati aman. |
| 73 | 0x4D85C8 | `MemoryCardVersionCheck()` | `_Z22MemoryCardVersionCheckv` | — | bisa-A/B-langsung | Stub kosong. Di draft cpp. |
| 74 | 0x4D6790 | `MoveColModelMemory(CColModel&, bool)` | `_Z18MoveColModelMemoryR9CColModelb` | — | parsial | Hanya m_pColData=null -> false. Non-null: CMemoryMgr::MoveMemory allocator asli atas pointer fake = crash/korupsi; rebase delta32 tak teruji tanpa alokasi game asli. |
| 75 | 0x4D6990 | `MoveGeometryMemory(RpGeometry*)` | `_Z18MoveGeometryMemoryP10RpGeometry` | — | tidak-bisa | MoveMemory(geometry) tanpa null check + rebase texCoords[0..1] saja (quirk) + morphTarget; butuh geometri dari allocator game. |
| 76 | 0x4D673C | `MoveMem(void**)` | `_Z7MoveMemPPv` | — | parsial | Hanya *ptr=null -> false (gNumMemMoved tak naik). Non-null MoveMemory allocator asli; pointer fake berbahaya. |
| 77 | 0x55469C | `MoveTexturesCB(RwTexture*, void*)` | `_ZL14MoveTexturesCBP9RwTexturePv` | — | tidak-bisa | RwTexDictionaryAddTexture mutasi linked-list dict RW; layout fake dict/texture tak cukup diketahui di sini, return identitas saja tak membuktikan apa-apa. |

## Draft cpp: case dan cakupan

| Case draft | Fungsi | Catatan integrasi |
|---|---|---|
| `g01_pure_math` | MakeAngleLessThan180, FTrunc, CalcNewDelta, LimitFrustumVector | Murni; batas hang MakeAngle dijaga. |
| `g01_strings` | GetFilename, GetNameAndDamage, IntToStr, GetLevelSplashScreen, MatchModelStringUint16 | Prefix guard untuk quirk len<4. |
| `g01_stubs` | CheckValidCam, CreateIdleThread, MemoryCardVersionCheck, DoHaspChecks, GetReturnAddress, GetStackPointer, CheckReferences | Bukti lemah tapi sah: stub memang tak berbuat apa-apa. |
| `g01_lamp_diag` | bIsLampPost, Diag_GetFPS | Seed MI_* + curMS/msCollected. |
| `g01_colourset` | CColourSet C1/C2/Interpolate | 184 kombinasi ctor; matriks cap Interpolate 2x5x2x6. |
| `g01_player_free` | 10 FindPlayer* + IsPlayerRemotePlane + DisableHorn | PlayerWorld seed bersama; indeks mentah -1 dikecualikan untuk 2 fungsi. |
| `g01_spline` | FindSplinePathPositionVector/Float | Marker/lerp/Bezier/NaN-clamp beda arah. |
| `g01_fixup_accident_pad` | CSerializedColTriangle::Fixup, GetAccidentManager, GetCurrentCameraPad | Mask pad malloc/ctor. |
| `g01_pointer_valid` | IsDummyPointerValid(+_NotInWorld), IsEntityPointerValid | 5 pool fake, semua tipe entity. |
| `g01_loading` | LoadingScreen, LoadingScreenLoadingFile | Seed m_bActive=0. |

Path include di draft `../framework.h` mengasumsikan file dipindah ke `device-test/native/tests/`; sesuaikan nama grup/case dengan konvensi integrator dan pastikan nama case unik terhadap wave yang ada.

## Dua fungsi langsung berat (resep, belum di draft cpp)

### InitModelIndices (0x55E6D0)

116 store `0xFFFF` ke global `MI_*`/`MODELID_*` uint16 (daftar persis dan urutannya ada di tabel `kIndices` di `source/game/Core/InitOverlay.cpp`). Adapter: resolve 116 simbol data kedua sisi, seed sentinel berbeda per indeks (mis. `0x1000+i`), panggil, bandingkan semua =0xFFFF. Fork per case membuat restore tak perlu. Risiko utama: satu saja simbol MI tak ter-export di orig/rev membuat `pair` gagal dan case tercatat fail — verifikasi resolusi 116 simbol dulu (struktural) sebelum menulis adapter; jangan menebak nama dari daftar ini.

### MatchAllModelStrings (0x55295C)

169 panggilan `CModelInfo::GetModelInfoUInt16(name,&MI_*)` (tabel nama/global persis di `source/game/Core/FileLoaderOverlay.cpp`, termasuk duplikat `lamppost1`/`Money`/`trafficlight1`). Adapter bertahap: (1) seed `ms_modelInfoPtrs[0..20000)` null kedua sisi + cursor `ms_lastPositionSearched`=0 + sentinel di 169 MI, panggil, semua MI harus 0 (miss menulis 0); (2) tanam fake modelInfo (hashKey di offset m_hashKey) untuk beberapa nama — hash dihitung lewat `CKeyGen::GetUppercaseKey` yang di-resolve adapter, bukan ditebak — termasuk nama duplikat, bandingkan MI yang tertimpa indeksnya. Risiko: ScanFromCursor bergantung cursor global (seed ulang sebelum tiap sisi), dan 169 simbol MI sama seperti di atas.

## Resep parsial yang masih bernilai (tanpa klaim verified)

- `AppEventHandler`: event tak dikenal saja (mis. 1,2,3,100,-1) -> 2. Jangan sentuh event dikenal.
- `CameraObscuredByWaterLevel`: seed ActiveCam/Source bervariasi, harapkan false selama tabel air kosong; naik kelas hanya bila seeding tabel `CWaterLevel` terbukti.
- `CCurrentVehicle::Process`: jalur tanpa kendaraan, bandingkan `pCurrentVehicle` saja; efek `SetVehicleName(nullptr)` tak dibandingkan.
- `DoFade`: jalur pause/diam saja.
- `GetBufferID`: tiga jalur null saja.
- `GetMillisecondTime`/`GetOSWPerformanceTime`: bracket orig-rev-orig, monoton + selisih kecil; keluarkan dari daftar DT_TEST (pola test_core_util).
- `IsPinchZooming`/`IsPointerDown`: jalur tanpa sentuhan saja; jangan injeksi sentuhan lewat adapter.
- `LightsCreate(nullptr)`, `MoveMem`/`MoveColModelMemory` jalur null, `MaterialUpdateUVAnimCB` jalur exists=false, `LittleTest` bila statiknya ter-resolve.

## Risiko utama

1. **Hang**: `IdleThread` loop selamanya (jangan dipanggil); `MakeAngleLessThan180` inf/|angle| raksasa loop ~|angle|/2pi; `CheckReferences` daftar siklik; spline count 0/marker kecil membaca jauh di luar path. Timeout fork menyelamatkan run, tapi case-nya tetap gagal.
2. **Crash quirk tanpa null check**: FindPlayerSpeed/Entity/Heading/Height + CentreOfWorld fallback (ped null), GetFilename/GetNameAndDamage (nullptr / len<4 baca sebelum buffer), CColourSet ctor indeks di luar 8x23, GetLevelSplashScreen di luar 0..3, spline marker/count tak valid, Fixup num negatif, LoadingScreen pesan panjang (buffer 80 uint16), LoadingScreenLoadingFile path panjang (sprintf gString 0x160). Draft mengecualikan semuanya secara eksplisit.
3. **Float NaN/inf + toleransi framework**: `expectF32`/`memNearFloat` memaafkan beda ~1 ULP dan NaN==NaN tanpa melihat payload/sign NaN. Untuk buffer campuran float+integer (CColourSet) draft membandingkan range integer secara exact agar lane uint16 tak termaafkan sebagai float kecil. FTrunc/LimitFrustum/CalcNewDelta/Interpolate sengaja menguji NaN/inf karena quirk-nya di situ (clamp spline NaN beda arah vector vs float).
4. **State global yang di-seed**: Players/PlayerInFocus/bCarsGeneratedAroundCamera/TheCamera/RQCaps/MobileSettings/currentPad/Pads/curMS/msCollected/MI_*/pool/ms_bActive/GxtMsg/gString/MAX_CUTJUMP_TIME. Fork per case membatasi kontaminasi antar case, tapi di dalam satu case seed ulang sebelum tiap operasi wajib (pola test_core_util), terutama Interpolate yang memanggil FindPlayerVehicle s.d. 3x dan membaca Players sisi masing-masing.
5. **Resolusi simbol data BELUM TERBUKTI** untuk sebagian global di draft (`currentPad`, `Pads`, `curMS`, `msCollected`, `RQCaps`, `gString`, `MAX_CUTJUMP_TIME`, `CLoadingScreen` statics, 14 `MI_*`): fallback loader base+alamat hanya untuk fungsi ledger, data symbol harus ada di dynsym orig dan `rev_` di libdtrev. Preseden teramati: Players/TheCamera/pool/MobileSettings/satu MI_*. Kalau satu gagal resolve, case draft tercatat fail di `pair` — itu sinyal untuk integrator, bukan bukti reversed salah.
6. **Allocator/RW/lighting global**: MoveMem/MoveColModelMemory/MoveGeometryMemory (CMemoryMgr), CameraCreate/LightsCreate/CreateCarColourTexture/ClumpAtomicCloneAndAttach/MoveTexturesCB (RW), CPed Setup/RemoveLighting (lighting global) — fake struct tidak menggantikan kepemilikan/state aslinya; memanggilnya dengan pointer fake berisiko korupsi heap/state yang menular ke case lain dalam fork yang sama.
7. **Pointer identitas**: hanya sah karena buffer fake yang sama dipakai kedua sisi untuk objek read-only. Untuk hasil alokasi (Fixup, GetAccidentManager) yang dibandingkan isi + stabilitas, bukan alamat antar sisi; pad tak-tertulis dimask.

## Rekomendasi urutan integrasi

1. `g01_pure_math`, `g01_strings`, `g01_stubs`, `g01_spline` — murni/stub, tanpa seed global berisiko.
2. `g01_colourset`, `g01_player_free`, `g01_pointer_valid` — nilai bukti tertinggi (logika nyata + quirk), seed sudah berpreseden.
3. `g01_lamp_diag`, `g01_fixup_accident_pad`, `g01_loading` — bergantung resolusi simbol data baru; cek `pair` dulu.
4. `InitModelIndices`/`MatchAllModelStrings` sesudah verifikasi resolusi tabel MI_*.
5. Parsial hanya sebagai case tanpa mangled di daftar DT_TEST (atau tidak sama sekali); tidak-bisa tetap `reversed` dengan alasan di tabel.
