# Proposal A/B — PLATFORM/INPUT kelompok 4/10: CTheScripts + CScriptsForBrains

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat).
Sumber: `ledger/functions-arm64.csv` filter `subsystem='Platform/Input'`,
`status!='verified'`, `class in (CTheScripts, CScriptsForBrains)`;
`source/game/Scripts/TheScripts.{h,cpp}`,
`source/game/Control/ScriptsForBrains.{h,cpp}`;
pola adapter `device-test/native/tests/test_scripting.cpp` (kasus
`thescripts_stateless`, `thescripts_tables` — 34 fungsi kedua kelas ini
sudah `verified` dari sana) + `test_events.cpp` (dummy entity type-1,
RefGuard, ModelInfoGuard, srand-sync).

## Hitungan

58 baris ledger = **57 fungsi unik** (`CScriptsForBrains` C1/C2 alias
satu alamat `0x3F91C8`, dihitung 2 baris). Semua status `reversed`.

| Klasifikasi | CTheScripts (42) | CScriptsForBrains (16 baris) | Total |
|---|---|---|---|
| bisa-A/B-langsung | 19 | 10 | **29** |
| parsial | 18 | 5 | **23** |
| tidak-bisa | 5 | 1 | **6** |

Definisi:
- **langsung**: adapter cukup dengan pola yang sudah terbukti di
  test_scripting/test_events — tabel per-side di-seed identik lalu
  dibandingkan, buffer entity/ped/object palsu, dummy type-1
  (building) agar `RegisterReference` early-return, RefGuard
  (`CReferences::pEmptyList` palsu dua sisi), normalisasi pointer ke
  index/offset. Tanpa file game, render, pool hidup, atau opcode.
- **parsial**: hanya sebagian jalur yang aman diisolasi (early-return /
  tabel kosong / mode tanpa render), atau jalur utama butuh fake state
  tambahan yang belum ada di test_scripting (fake vtable, pool palsu,
  snapshot global shared). Mengklaim `verified` dari jalur parsial saja
  akan melebih-lebihkan bukti — integrator harus memutuskan per fungsi.
- **tidak-bisa**: jalur utama mutlak butuh state game/render/file yang
  tidak bisa direproduksi terisolasi, dan tidak ada jalur no-call yang
  bermakna.

## Fakta kunci untuk adapter (TERAMATI dari source)

- Semua tabel CTheScripts adalah static per-side di libdtrev
  (`ScriptsArray[96]` stride `0x130`, `pActiveScripts/pIdleScripts`,
  `ScriptSpace[339000]`, `EntitiesWaitingForScriptBrain[150]` stride
  `0x10`, `ScriptEffectSystemArray[32]`, `ScriptSearchLightArray[8]`
  stride `0x98`, `ScriptCheckpointArray[20]`, `NumberOfScriptSearchLights`,
  `NumberOfScriptCheckpoints`, `InvisibilitySettingArray[20]`,
  `BuildingSwapArray[25]`, `IntroRectangles[128]`, `ScriptSprites[1024]`,
  `UsedObjectArray[395]`, `NumberOfUsedObjects`, `ScriptsForBrains[1400]`
  = objek `CScriptsForBrains` `0x578` = 70 brain stride `0x14`,
  `StreamedScripts[3288]` entri `0x28` refcount di `+0x08`).
  Seed identik dua sisi (Prefill deterministik seperti test_scripting),
  bandingkan sesudahnya; pointer ke tabel sendiri dinormalisasi ke
  index/offset, pointer ke dummy bersama dibandingkan mentah.
- `CStreaming::ms_aInfoForModel` (stride `0x14`, status `+0x10`, model
  streamed-script = `26230 + index`) dan `CStreaming::RequestModel`
  terdefinisi di reversed (`source/game/Core/Streaming.cpp`) → per-side.
  Status bisa di-seed per sisi; efek `RequestModel` pada entri yang
  belum terinisialisasi (list streaming nol, bukan -1) BELUM TERBUKTI aman.
- Global plain tak terdefinisi di reversed → **shared** ke salinan
  original (pola ScriptParams di test_scripting): `IsMissionLoad`,
  `COLMISSIONMARKER/TORUS/TUBE` (konstanta, aman dibaca),
  `AllowMissionReplay`, `skipMissionStartCount`, `DoingCheckpointLoad`.
  Yang ditulis harus di-reseed sebelum tiap sisi + snapshot di antara sisi.
- `rand()` libc bersama: `srand(seed)` sebelum tiap sisi (pola
  test_events) untuk `CheckIfNewEntityNeedsScript`.
- Quirk yang wajib dihindari/ditandai di adapter: Add* script-thing
  menulis satu elemen melewati akhir array bila penuh
  (`AddScriptEffectSystem` index 32, `AddScriptSearchLight` index 8,
  `AddScriptCheckpoint` index 20) — global tetangga berbeda per sisi,
  jadi **jangan uji keadaan penuh** untuk ketiganya (atau bandingkan
  hanya return + array dan pulihkan tetangga). Sebaliknya
  `AddToWaitingForScriptBrainArray` penuh = no-op aman, dan memilih
  slot kosong **terakhir**. `AddNewStreamedScriptBrainForCodeUse`
  `strcpy` tak terbatas ke `ScriptName[8]`: nama 8 char menulis NUL ke
  byte pertama brain berikutnya secara deterministik — boleh diuji
  dengan compare array penuh, nama >8 char jangan.
- `ProcessWaitingForScriptBrainArray` di TheScripts.cpp membaca
  `CWorld::Players` dengan stride `0x4B8`, sedangkan World.cpp
  mendefinisikan `Players[2]` stride `0x1D8` (INFERENSI: salah satu
  keliru). Untuk `PlayerInFocus=0` hanya `pPed` di `+0x00` yang dibaca
  sebelum early-return, jadi jalur kosong tetap aman; jalur utama
  jangan diuji sebelum stride dipastikan dari disassembly.

## bisa-A/B-langsung (29) — draft di 04-thescripts.cpp

### CTheScripts (19)
| Fungsi | Alasan / kebutuhan state |
|---|---|
| PrintListSizes | Hanya menelusuri pActive/pIdle, output ter-strip. Seed rantai per-side (termasuk null), bandingkan tak ada mutasi. |
| StartNewScript(u8*) | Murni list + ResetScript. Seed ScriptsArray/pIdle/pActive per-side; ip = ScriptSpace per-side + offset; normalisasi return & next/prev/ip ke index/offset. Kasus: idle kosong, 1, banyak. |
| StartNewScript(u8*,u16) | Sama + unlink tengah. Kasus: index di head/tengah/ekor, tidak ada di idle, index ≥96 (hanya perbandingan pointer, aman). |
| StartTestScript | Sama, ip = ScriptSpace per-side. Kasus idle kosong/isi. |
| AddToWaitingForScriptBrainArray | Tabel per-side; entity dummy type-1 + RefGuard agar RegisterReference aman. Kasus: slot kosong terakhir (quirk), duplikat, penuh 150. |
| RemoveFromWaitingForScriptBrainArray | Tabel per-side + RefGuard; `IsMissionLoad` shared di-reseed tiap sisi (0 dan 1). Kasus brainIndex cocok/tidak, entri ganda. |
| UndoEntityInvisibilitySettings | Tabel + flag entity `+0x28` saja. Dummy bersama, bandingkan tabel + flag. |
| CleanUpThisObject | Field object + `CTimer::m_snTimeInMilliseconds` per-side + `CObject::nNoTempObjects`. Kasus null, `(b[0x1A0]\|4)!=6`, jalur utama. |
| AddScriptEffectSystem | Tabel + GetNewUniqueScriptThingIndex (sudah verified). fx = dummy tak pernah di-deref. Hindari penuh (OOB). |
| RemoveScriptEffectSystem | Tabel; ref valid/invalid/generasi basi. |
| AddScriptSearchLight | Tabel + Set/ClearEntityRef (dummy type-1 + RefGuard, entity null juga). Hindari penuh (OOB). Bandingkan tabel + NumberOfScriptSearchLights. |
| RemoveScriptSearchLight | Sama; ref valid/invalid. |
| IsPointWithinSearchLight | Matematika murni atas axis/targetSpot ter-seed. Index 0..7 (quirk: tanpa validasi ref). Termasuk axis nol. |
| IsEntityWithinSearchLight | EntityPos dummy (matrix null & ada). Ref valid/invalid. |
| IsEntityWithinAnySearchLight | Sama + outRef. |
| MoveSearchLightBetweenTwoPoints | Tabel + ClearEntityRef(following). Ref valid/invalid, pilihan state 0x81/0x82. |
| MoveSearchLightToEntity | Tabel + SetEntityRef(following). |
| MoveSearchLightToPointAndStop | Tabel murni. |
| AttachSearchlightToSearchlightObject | Tabel + 4 Set/ClearEntityRef dummy. |

### CScriptsForBrains (10 baris)
Objek `this` cukup buffer `0x578` ter-Prefill identik dua sisi
(bukan global `CTheScripts::ScriptsForBrains`, supaya bebas dari
state lain); bandingkan buffer penuh — byte pad `+0x05..0x07` yang
tak pernah ditulis ikut terverifikasi tak tersentuh.

| Fungsi | Alasan / kebutuhan state |
|---|---|
| C1, C2, Init | Menulis 70 brain deterministik. Satu kasus mengklaim 3 baris. |
| SwitchAllObjectBrainsWithThisID | Tabel murni; id negatif, cocok/tidak. |
| AddNewScriptBrain | Tabel murni; range ≤0/NaN → 5.0, penuh = drop diam. |
| AddNewStreamedScriptBrainForCodeUse | Tabel murni; nama ≤8 char (lihat quirk strcpy di atas). |
| GetIndexOfScriptBrainWithThisName | strcasecmp; nama 8 char membaca melewati union — seed byte sesudahnya deterministik. |
| MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded | Brain buffer + refcount di StreamedScripts per-side ter-seed. Tak ketemu / refcount 0 / >0. |
| HasAttractorScriptBrainWithThisNameLoaded | Seed byte status ms_aInfoForModel per-side di `(26230+idx)*0x14+0x10`, pulihkan sesudahnya. |
| IsObjectWithinBrainActivationRange | Object dummy (brainIndex `+0x1D4`, matrix `+0x18`/pos `+0x08`). Index 0..69 saja (tanpa bounds check). |

## parsial (23)

| Fungsi | Jalur aman | Penghalang jalur utama |
|---|---|---|
| RemoveScriptTextureDictionary | — (selalu 128× CSprite2d::Delete + FindTxdSlot) | Butuh fake txd pool dua sisi + bukti Delete pada sprite nol aman (BELUM TERBUKTI); RemoveTxd menyentuh pool/RW. |
| DrawScriptSpritesAndRectangles | Semua rect type 0 / drawBeforeFade tak cocok = loop no-op | Type 1..5 menggambar via menu/sprite/RW + tekstur script. |
| Process | Keadaan kosong: pActive null, UseTextCommands 0, AllowMissionReplay 0, tabel sphere/searchlight/waiting kosong, fake ped pool count 0 | Menjalankan opcode CRunningScript::Process, timer, player, loading screen. Bahkan jalur kosong memanggil UpdateTimers/StuckCarCheck/MissionCleanup/DrawScriptSpheres/NewChunkLoaded + deref ms_pPedPool. |
| ProcessWaitingForScriptBrainArray | Players[0].pPed null = early-return | Player + FindPlayerCentreOfWorld + streaming + StartNewStreamedScriptBrain; stride Players belum pasti (lihat atas). |
| ScriptAttachAnimGroupToCharModel | Fake vtable modelInfo (slot 0x68/0x70/0x78 penghitung) + ModelInfoGuard pola test_events | GetAnimationBlockIndex membaca tabel anim per-side tak terinisialisasi; hasil -1 di kedua sisi INFERENSI, belum terbukti. |
| DrawScriptSpheres | Array kosong = no-op | Sphere terpakai → C3dMarkers::PlaceMarkerSet menulis pool marker shared tak terinisialisasi. |
| UndoBuildingSwaps | Semua building null = tabel dibersihkan | ReplaceWithNewModel nyata butuh model info/RW. |
| IsPedStopped | Ped non-player: cabang kendaraan + field state | Cabang player butuh clump anim + RpAnimBlendClumpGetAssociation. IsPlayer membaca tipe ped dummy. |
| DrawDebugSquare | Panggil-saja (tanpa output teramati) | 4× CWorld::ProcessVerticalLine atas sektor collision tak terinisialisasi; keamanan BELUM TERBUKTI, tak ada yang bisa dibandingkan. |
| DrawDebugAngledSquare | Sama | Sama. |
| RemoveThisPed | Null; mungkin fake vtable dtor penghitung + fx array ter-seed | RemoveReferencesToDeletedObject memindai pool; dtor nyata menghapus ped. |
| CleanUpThisPed | Null / createdBy≠2 early-return | Grup ped, alokasi task, event group, wander task. |
| CleanUpThisVehicle | Null / createdBy≠2; jalur utama mungkin dummy + eksternal daftar kosong | RemoveFromInterestingVehicleList/StopPlaybackRecordedCar/SetVehicleCreatedBy atas state tak terinisialisasi BELUM TERBUKTI aman. |
| UpdateObjectIndices | Nama tak ketemu (index mulai 1, quirk) | GetModelInfo memindai ms_modelInfoPtrs per-side berisi nol; deref entri null BELUM TERBUKTI. |
| ProcessAllSearchLights | bulb null: seluruh mesin gerak mode 0x80..0x84 + target | bulb/housing → rotasi matriks + UpdateRwFrame/RW. |
| RenderAllSearchLights | Array kosong = no-op | SearchLightCone render + AllocateMatrix anchor. |
| AddScriptCheckpoint | — (selalu PlaceMarker) | CCheckpoints::PlaceMarker menulis pool checkpoint shared; pointer hasil + pemulihan state antar-sisi belum ada polanya. Warna type di luar 0..8 tak terinisialisasi di original. |
| RemoveScriptCheckpoint | Ref invalid / checkpoint null | DeleteCP atas pool shared. |
| CheckIfNewEntityNeedsScript (brains) | Sudah punya brain / tak ada match / persen gagal (srand-sync) | Sukses → StartOrRequest… → RequestModel + waiting array. |
| StartOrRequestNewStreamedScriptBrain | bBrainActive 0 / sudah punya brain early-return | Status streaming, RequestModel, waiting, StartNewStreamedScriptBrain. |
| StartOrRequestNewStreamedScriptBrainWithThisName | Nama tak ketemu = no-op | Ketemu → jalur di atas. |
| RequestAttractorScriptBrainWithThisName | Tak ketemu; ketemu + status loaded (tanpa RequestModel, refcount++ teramati) | Belum loaded → RequestModel atas streaming tak terinisialisasi. |
| StartAttractorScriptBrainWithThisName | Sudah punya brain / nama tak ketemu | Ketemu → StartNewStreamedScriptBrain (tidak-bisa di bawah). |

## tidak-bisa (6)

| Fungsi | Alasan |
|---|---|
| CTheScripts::Init | Membaca `data\script\mainV1.scm` (atau MPACK + loop menu), menginisialisasi banyak subsistem, alokasi CDecisionMakerTypes, RemoveScriptTextureDictionary. Butuh file game + state global penuh. |
| HighlightImportantArea | Selalu CShadows::RenderIndicatorShadow (+ FindGroundZForCoord bila height ≤ -100): render/shadow state. |
| HighlightImportantAngledArea | Sama. |
| ScriptDebugCircle2D | RwRenderStateSet + RwIm2DRenderLine tanpa RW device. |
| ClearSpaceForMissionEntity | Collision dunia, col model, penghapusan ped/kendaraan nyata, dtor vtable. |
| CScriptsForBrains::StartNewStreamedScriptBrain | Selalu CStreamedScripts::StartNewStreamedScript (butuh data streamed script ter-load di ScriptSpace) + handle pool ped/object. Tak ada jalur no-call; bahkan type >5 tetap men-start script dulu. |

## Kebutuhan script/state/file (ringkas untuk integrator)

- **File**: tidak ada untuk 29 langsung + jalur parsial di atas.
  `Init` butuh mainV1.scm — jangan salin aset game ke APK tes.
- **State per-side yang di-seed**: tabel CTheScripts terkait,
  ScriptsArray/pIdle/pActive, ScriptSpace (hanya sebagai alamat ip),
  buffer brains 0x578, StreamedScripts (refcount), byte status
  ms_aInfoForModel, CTimer, nNoTempObjects.
- **State shared yang di-reseed/snapshot**: IsMissionLoad; rand()
  via srand. RefGuard pEmptyList dua sisi dipasang/dipulihkan.
- **Dummy**: entity type-1 (building, RegisterReference-safe) ukuran
  ≥0x220 untuk searchlight/waiting; object dummy ≥0x1E0 untuk
  CleanUpThisObject/IsObjectWithinBrainActivationRange; matrix dummy
  0x40 (pos di +0x30) opsional.
- **Urutan integrasi usulan**: (1) 29 langsung dari draft .cpp;
  (2) parsial berjalur-utama-nyaris-penuh: ProcessAllSearchLights
  (bulb null), IsPedStopped (non-player), RequestAttractor (loaded),
  ScriptAttachAnimGroupToCharModel (fake vtable) — keputusan klaim
  verified ada di integrator/Farhan; (3) sisanya tetap `reversed`
  dengan alasan di tabel ini.
