# Proposal A/B grup 02 — CORE/MATH tanpa-class N–Z + CHeliCamSettings/CDirectory/CPedStats/CUserDisplay

**Ringkasan klasifikasi (69 fungsi): bisa-A/B-langsung 44 · parsial 12 · tidak-bisa 13.**

Draft adapter untuk 44 fungsi langsung: `g02-noclass-nz-draft.cpp` di folder ini (10 case `coremath_g02/*`, lolos `g++ -std=c++17 -fsyntax-only` di host dengan include diarahkan ke `device-test/native/framework.h`; BELUM di-build arm64 / dijalankan di perangkat — klaim perilaku = INFERENSI dari source + pola adapter yang sudah verified, bukan bukti A/B).

## Ekstraksi daftar (verifikasi jumlah)

Aturan: `ledger/functions-arm64.csv`, `subsystem=Core/Math`, `status!=verified`, dan (class ∈ {CHeliCamSettings, CDirectory, CPedStats, CUserDisplay} ATAU (class kosong DAN (huruf pertama demangled case-insensitive ∈ N–Z ATAU demangled diawali `__cxx_global_array_dtor`))). Hasil TERAMATI dari ledger saat ini: **69** = tanpa-class 61 (59 N–Z case-insensitive — termasuk 7× `void SwapEndianness<...>` huruf v dan `sortLODs` huruf s — + 2× `__cxx_global_array_dtor*`) + CHeliCamSettings 3 + CDirectory 2 + CPedStats 2 + CUserDisplay 1. Ini beda dari angka awal tugas (73/65 tanpa-class); koreksi koordinator (69) cocok persis dengan ekstraksi. Semua 69 berstatus `reversed`.

## Pola adapter yang dipakai (dari test_maths/test_core_vector/test_core_util/framework.h)

- ABI lokal: struct mirror layout (Vec 0xC, CSimpleTransform 0x10, CMatrix 0x50, RwMatrixTag 0x40, CHeliCamSettings 0x9C, CompressedVector 0x6), tanpa include header source; output pre-fill sentinel agar byte tak-disentuh ikut dibandingkan; mask hanya pointer internal yang beda alamat per sisi.
- `c.pair(mangled)` untuk fungsi (orig fallback base+alamat ledger menangani `_ZL...` lokal; rev `rev_<mangled>`), `dataPair` via `c.orig/c.rev` untuk global, seed state identik kedua sisi sebelum tiap operasi (pola CClock/CTimer/CFileMgr di test_core_util) karena orig/rev punya salinan global sendiri-sendiri.
- `srand(seed)` sebelum tiap sisi untuk konsumen `rand()` libc bersama (pola test_audio_util/test_hud_weapons); float dibandingkan `expectF32`/`expectMem` (NearF: NaN==NaN lolos, beda ~1 ULP = near miss tercatat, bukan gagal).
- Tiap case jalan di forked child dgn timeout (loader.cpp): crash/hang tercatat per case, tapi crash/hang yang sama di kedua sisi BUKAN pass — domain hang/crash quirk asli dikeluarkan dari input, bukan dirayakan.

## Tabel 69 fungsi

| Alamat | Fungsi | Kelas | Klasifikasi | Alasan / desain singkat |
|---|---|---|---|---|
| 0x2348D0 | `__cxx_global_array_dtor.24` | — | tidak-bisa | bare ret, tapi simbol rev bersufiks TU (`__cxx_global_array_dtor.24.CameraFree`) tak ter-resolve `rev_<mangled>`; perlu alias infrastruktur |
| 0x234F80 | `__cxx_global_array_dtor` | — | tidak-bisa | bare ret, tapi nama mangled duplikat di banyak TU/subsystem (OrigSym ambil match ledger pertama) + rev bersufiks `.Effect2dFree`; A/B by-name bisa menguji badan yang salah |
| 0x4B04E0 | `WellBufferMe(float, float*, float*, float, float, bool)` | — | langsung | murni ptr float; seed `CTimer::ms_fTimeStep` kedua sisi. Domain |diff| dibatasi (wrap hang, lihat risiko) |
| 0x4B1438 | `VecTrunc(CVector*, int)` | — | langsung | murni Vec+digits, powf/modff libc sama |
| 0x4C09FC | `CHeliCamSettings::RandomiseABit()` | CHeliCamSettings | langsung | buffer 0x9C sentinel; `srand(seed)` sebelum tiap sisi (5 rand() libc bersama) |
| 0x4C0ACC | `CHeliCamSettings::Reset()` | CHeliCamSettings | langsung | buffer 0x9C sentinel, 7 write saja |
| 0x4C0AFC | `CHeliCamSettings::SetDefault()` | CHeliCamSettings | langsung | buffer 0x9C sentinel, field tak disentuh ikut dibandingkan |
| 0x4C0CB4 | `WaveFunc(float, float, float, float)` | — | langsung | murni sinf; end==start/NaN/inf deterministik |
| 0x4CA08C | `SetupExceptionHandler()` | — | langsung | bare ret |
| 0x4CA174 | `CDirectory::ReadDirFile(char const*)` | CDirectory | parsial | butuh fixture .dir + seeding `ms_dirName`/`fileDataArea` kedua sisi + bukti resolusi path OS layer di APK tes; jalur file-hilang/truncated/count-negatif berbahaya (lihat risiko) |
| 0x4CA278 | `CDirectory::WriteDirFile(char const*)` | CDirectory | parsial | butuh path tulis per sisi + banding byte file hasil; seeding sama seperti ReadDirFile |
| 0x4CE0A4 | `SetAtomicAlpha(RpAtomic*, void*)` | — | langsung | fake atomic/geometry/materials (geometry+0x30, flags+0x10, materials+0x28, num+0x30); rantai ForAllMaterials+callback kedua sisi |
| 0x4CEF04 | `SetCompAlphaCB(RpMaterial*, void*)` | — | langsung | alpha material+0x0B, return==arg |
| 0x4D1ED4 | `void SwapEndianness<CColSphere>(CColSphere*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1ED8 | `void SwapEndianness<CColBox>(CColBox*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1EDC | `void SwapEndianness<CColLine>(CColLine*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1EE0 | `void SwapEndianness<CColTriangle>(CColTriangle*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1EE4 | `void SwapEndianness<CSerializedColTriangle>(CSerializedColTriangle*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1EE8 | `void SwapEndianness<CSerializedColTrianglePlane>(CSerializedColTrianglePlane*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1EEC | `void SwapEndianness<CColModelSection>(CColModelSection*)` | — | langsung | bare ret; sentinel tak berubah, nullptr aman |
| 0x4D1EF0 | `SwapModelEndianness(CColModel&)` | — | langsung | bare ret; sentinel tak berubah |
| 0x4D1F64 | `TranslationCollisionVectorFixup(CompressedVector*, int)` | — | langsung | malloc+skala 1/128 eksak; banding isi, free kedua sisi |
| 0x4D2674 | `NormalCollisionVectorFixup(CompressedVector*, int)` | — | langsung | malloc+skala 1/4096 eksak; banding isi, free kedua sisi |
| 0x4D29D0 | `OSWOpenFile(OSFileDataArea, void**, char const*, OSFileAccessType)` | — | parsial | OS layer nyata: hanya jalur error (nama `:`/file tak ada, rc+handle) yang aman tanpa fixture; jalur sukses butuh file+close per sisi dan bukti area/access enum |
| 0x4D6A08 | `TidyUpModelInfo2(CEntity*, bool)` | — | parsial | guard bisa di-fake (vtable AsAtomicModelInfoPtr slot 2, `ms_modelInfoPtrs`, numRefs+0x22) tapi jalur sukses bergantung `CMemoryMgr::MoveMemory` (reversed: identitas -> selalu false); rebase geometry tak terjangkau/berisiko heap asli |
| 0x4D7954 | `ToggleDebugFPS()` | — | parsial | satu-satunya observasi byte file-static `displayFrameRate`: orig `_ZL16displayFrameRate` lokal tak ter-resolve by-name (fallback OrigSym hanya fungsi ledger), rev `_ZN12_GLOBAL__N_116displayFrameRateE`; perlu resolve data-by-address/alias |
| 0x4D7B8C | `RwGrabScreen(RwCamera*, char*)` | — | tidak-bisa | butuh RW camera/raster nyata (RsGrabScreenImage+RtBMPImageWrite); nullptr tak terbukti aman |
| 0x4D7C18 | `TakeJPegPhoto(RwCamera*)` | — | langsung | kamera diabaikan (quirk); seed `CWeapon::ms_bTakePhoto` kedua sisi |
| 0x4D8054 | `PrintMetrics()` | — | langsung | bare ret |
| 0x4D80A0 | `PluginAttach()` | — | tidak-bisa | 16 plugin-attach RW, mutasi registry global, engine belum init; tak terisolasi |
| 0x4D8158 | `NewTileRendererCB(RwCamera*, int, int, void*)` | — | tidak-bisa | render tile penuh: Scene/RW/GL, puluhan callee render; state tak bisa di-seed setara |
| 0x4D85C4 | `PrintRwUsageInfo()` | — | langsung | bare ret |
| 0x4D85CC | `TheGame()` | — | tidak-bisa | `CGame::Initialise("DATA\\GTA.DAT")` memuat game; tak terisolasi |
| 0x4D85FC | `RenderScene(bool)` | — | tidak-bisa | pass render scene penuh RW/GL + state dunia |
| 0x4D88A4 | `RenderDebugShit()` | — | langsung | bare ret |
| 0x4D88A8 | `RenderEffects()` | — | tidak-bisa | pass efek penuh; callee render+ped pemain |
| 0x4D8994 | `Render2dStuff()` | — | tidak-bisa | pass HUD/2D penuh; font/touch/emu GL |
| 0x4D8ABC | `RenderMenus()` | — | tidak-bisa | `emu_IsAltRenderTarget()` platform GL dipanggil duluan, lalu menu render; tak terbukti aman tanpa GL |
| 0x4D8B00 | `Render2dStuffAfterFade()` | — | tidak-bisa | HUD/font/credits render penuh |
| 0x4D8B34 | `TemporaryFPSVisualization()` | — | parsial | hanya early-out: seed `gMobileMenu` (screenStackNumEntries+0x24/pendingScreen+0x30) atau `displayFrameRate`=false (masalah resolve sama ToggleDebugFPS); jalur gambar font tak bisa |
| 0x4D926C | `Pump_SwapBuffers()` | — | parsial | hanya no-op path: seed `CDraw::FadeValue`/`RwInitialized` nol kedua sisi; jalur fade menjalankan Idle() satu frame penuh |
| 0x4D9530 | `TestModelIndices()` | — | langsung | bare ret |
| 0x4D95E8 | `ObrInt(int)` | — | langsung | observasi `obrstr`/`obrstr2`[128] (DebugAddText bare-ret); quirk digit int16 deterministik |
| 0x4D96B4 | `ObrInt2(int, int)` | — | langsung | sama ObrInt |
| 0x4D9894 | `ObrInt3(int, int, int)` | — | langsung | sama ObrInt |
| 0x4D9B4C | `ObrInt4(int, int, int, int)` | — | langsung | sama ObrInt |
| 0x4D9EE0 | `ObrInt5(int, int, int, int, int)` | — | langsung | sama ObrInt |
| 0x4DA348 | `ObrInt6(int, int, int, int, int, int)` | — | langsung | sama ObrInt |
| 0x4DD96C | `PlayerIsEnteringCar()` | — | parsial | jalur ped-null bisa (seed `CWorld::Players`/`PlayerInFocus`); jalur task butuh fake ped+intelligence(+0x538)+task-list FindActiveTaskByType dari grup lain |
| 0x4EB6D4 | `PrintNumMatrices(char*)` | — | langsung | seed `gMatrixList` kedua sisi dgn list intrusif buatan (link 0x68, m_pNext+0x60); banding string buffer |
| 0x4EB774 | `TransformPoint(CSimpleTransform const&, RwV3d const&)` | — | langsung | murni cos/sin; return Vec by-value (pola CrossFn test_maths) |
| 0x4EB7E0 | `TransformPoint(RwV3d&, CSimpleTransform const&, RwV3d const&)` | — | langsung | murni; alias out==in diuji (urutan store quirk) |
| 0x4EB86C | `TransformPoints(RwV3d*, int, CSimpleTransform const&, RwV3d const*)` | — | langsung | array murni; count>=0 saja (negatif wrap hang/crash) |
| 0x4EBA0C | `TransformVector(CSimpleTransform const&, RwV3d const&)` | — | langsung | murni; z copy bit-exact (payload NaN) |
| 0x4EBA64 | `TransformVector(RwV3d&, CSimpleTransform const&, RwV3d const&)` | — | langsung | murni; alias out==in diuji |
| 0x4EBACC | `TransformVectors(RwV3d*, int, CSimpleTransform const&, RwV3d const*)` | — | langsung | array murni; count>=0 saja |
| 0x4EBB54 | `TransformVectors(RwV3d*, int, CMatrix const&, RwV3d const*)` | — | langsung | seed `CGame::m_pWorkingMatrix1` ke buffer Rw per sisi; CopyToRwMatrix+RwMatrixUpdate terbukti aman di stack buffer (matrix_rw_push) |
| 0x4EBBC0 | `TransformPoints(RwV3d*, int, CMatrix const&, RwV3d const*)` | — | langsung | sama TransformVectors CMatrix; count==0 tetap observasi working buffer |
| 0x4F5104 | `sortLODs(void const*, void const*)` | — | parsial | hanya jalur id=0 (rwObject/geometry/repEntry null) -> selalu -1; id nonzero butuh `emu_ArraysGetID` registry GL nyata, jadi -2/0 tak terjangkau aman |
| 0x504368 | `SetupPerformanceCounters()` | — | langsung | bare ret |
| 0x504CB8 | `CUserDisplay::Process()` | CUserDisplay | tidak-bisa | rantai PlaceName/OnscnTimer/CurrentVehicle + CWorld/TheText/CHud; ped null crash (unchecked), tak terisolasi |
| 0x551CE8 | `PrintGapsInModelInfoArray()` | — | langsung | bare ret |
| 0x5564C0 | `SetBaseModelInfoFlags(CBaseModelInfo*, unsigned int)` | — | langsung | buffer sentinel, m_flags+0x2C; semua bit+acak |
| 0x556530 | `SetAtomicModelInfoFlags(CAtomicModelInfo*, unsigned int)` | — | langsung | sama; prioritas type-field last-writer-wins teruji via kombinasi bit |
| 0x55665C | `SetClumpModelInfoFlags(CClumpModelInfo*, unsigned int)` | — | langsung | sama SetBase + bit 0x400 dari flags 0x20 |
| 0x55B85C | `ValidateVersion()` | — | parsial | hanya jalur file-valid dgn fixture `models\\coll\\peds.col`; file hilang/invalid = LoadingScreen + infinite loop (hang, timeout bukan pass) |
| 0x55D410 | `CPedStats::Initialise()` | CPedStats | tidak-bisa | alloc+LoadPedStats+LoadDefaultDecisionMaker (5 file .ped/.grp+event indices); rantai file di luar kendali adapter, observasi tercemar |
| 0x55F48C | `ReadPlayerCoordsFile()` | — | parsial | jalur file-hilang (return) + fixture valid dgn ped null; jalur sukses LoadScene+teleport ped tak terisolasi, file kosong -> sscanf(nullptr) crash |
| 0x5605F8 | `CPedStats::LoadPedStats()` | CPedStats | parsial | fixture `DATA\\PEDSTATS.DAT` + seed `ms_apPedStats` array per sisi; baris pendek/44+ berbahaya (uninit/overflow, lihat risiko) |

## Desain case langsung (draft .cpp, 10 case / 44 fungsi)

1. `pure_float` — WellBufferMe/VecTrunc/WaveFunc. Seed `ms_fTimeStep` ∈ {0,±1,0.5,9.99,10,100,NaN,±inf,1e-30}; WellBufferMe acak |target|,|value| ≤ 20 + edge NaN per posisi, diff tepat ±π, alias value==speed. VecTrunc digits ∈ {0,1,2,6,-1,-6,30,100,INT_MAX,INT_MIN} × Vec {0,normal,NaN/±inf,±1e30,±0,0.499999} + 1000 acak. WaveFunc edge end==start, NaN, inf, fase 1e30 + 1000 acak.
2. `heli_cam_settings` — 500 buffer sentinel 0x9C (field float diisi acak/NaN/inf): Reset, SetDefault, RandomiseABit (srand per sisi) + RandomiseABit dua kali beruntun. Banding 0x9C utuh.
3. `bare_ret_noop` — 15 fungsi bare-ret: 7 void dipanggil; 8 Swap*/SwapModelEndianness dgn buffer sentinel 256B (tak berubah) + nullptr. Observasi lemah (hanya tak-crash + tak-menulis) tapi itu seluruh perilaku aslinya.
4. `atomic_alpha` — SetCompAlphaCB data ∈ {0,1,127,128,255,256,-1,-128,0x12345678,0xDEADBEEFCAFE} (truncasi int32+sign-extend lalu uint8); SetAtomicAlpha fake atomic/geometry, nMat ∈ {0,1,3,8}, flags awal 0xFFFFFFBF (bit 0x40 harus menyala, bit lain utuh), material di luar nMat tak disentuh.
5. `collision_vector_fixup` — count {0,1,2,3} edge int16 ekstrem, count negatif, 200 acak count ≤64; banding isi hasil malloc, free kedua sisi.
6. `obr_int` — ObrInt..6 dgn nilai {0,±1,9,10,-99,32767,32768,65535,±100000,123456789,INT_MAX,INT_MIN} + 500 acak ObrInt6; seed sentinel obrstr/obrstr2, banding 128B utuh keduanya.
7. `transform_simple` — 6 fungsi CSimpleTransform: heading {0,π/2,π,-2.5,100,1e30,NaN,inf,-0}, alias out==in, array acak count 0..16, in-place array, count 0 pointer null.
8. `transform_matrix` — 2 fungsi CMatrix: seed working matrix per sisi, 500 matriks acak count 0..16, banding output + working buffer; count 0 matriks NaN (Copy+Update tetap jalan).
9. `modelinfo_flags` — 3 fungsi: tiap bit flags tunggal (32), 0/0xFFFFFFFF/0xAAAAAAAA/0x55555555, 1000 acak; buffer sentinel 0x60 utuh.
10. `misc_global` — TakeJPegPhoto seed flag 0/1 arg nullptr; PrintNumMatrices kombinasi count list {(0,0,0),(1,0,0),(0,1,0),(0,0,1),(5,3,2),(40,0,17),(0,64,0)}, banding buffer 128B.

## Desain parsial (12) — syarat sebelum bisa naik verified

- **CDirectory::ReadDirFile/WriteDirFile, OSWOpenFile, CPedStats::LoadPedStats, ValidateVersion, ReadPlayerCoordsFile** (file IO): prasyarat bersama = bukti resolusi path OS layer di APK tes (area `fileDataArea`, prefix `ms_dirName`, nama ber-`:` melewati prefix) — probe satu case pengorbanan dulu: tulis fixture via adapter ke external files dir, seed `ms_dirName`/`fileDataArea` kedua sisi identik, baca balik. Sesudah terbukti: ReadDirFile fixture .dir valid (ident+count+record 0x20, termasuk append ke isi lama dan count melebihi kapasitas → AddItem puts+drop), WriteDirFile ke dua path lalu banding byte file + return, LoadPedStats fixture ≤43 baris valid + komentar/baris kosong + truncasi int8/uint16, ValidateVersion hanya fixture valid (teks terenkripsi +0x17, banding `version_name`), ReadPlayerCoordsFile file-hilang + fixture valid dgn `Players[0].pPed=null`. JANGAN uji: file hilang/truncated untuk ReadDirFile (handle 0 / record uninit stack → crash/nondeterministik), count negatif ReadDirFile (loop ~2^32 → hang/OOM), baris pendek/>43 LoadPedStats (uninit stack / overflow array), ValidateVersion invalid (infinite loop), ReadPlayerCoordsFile file kosong (sscanf nullptr).
- **ToggleDebugFPS, TemporaryFPSVisualization**: butuh resolve data orig by-address (byte statis lokal) atau alias simbol di infrastruktur; sesudah itu Toggle = seed byte, toggle 2×, banding; TemporaryFPS = early-out menu-aktif/displayFrameRate-mati saja (jalur gambar tetap tidak-bisa).
- **Pump_SwapBuffers**: seed `CDraw::FadeValue` + `RwInitialized` (cek nama simbol/mangled persis saat integrasi) nol kedua sisi → no-op; nilai nonzero jangan diuji (Idle frame penuh).
- **TidyUpModelInfo2**: fake vtable (slot 2 AsAtomicModelInfoPtr → stub adapter return this/nullptr), seed `ms_modelInfoPtrs[idx]`, entity/modelInfo buffer (m_nModelIndex+0x32, numRefs+0x22, m_pRwObject entity+0x20/modelInfo+0x40, geometry+0x30). Menguji guard null-atomic/numRefs>1 dan — bila MoveMemory identitas kedua sisi — return false + buffer utuh. Risiko: bila MoveMemory orig menyentuh heap game belum-init, case crash; pisahkan case ini sendiri.
- **PlayerIsEnteringCar**: seed `CWorld::Players`+`PlayerInFocus` pPed=null → false. Jalur true/false dgn ped butuh layout intelligence/task-list dari grup task; jangan fake membabi buta.
- **sortLODs**: fake entity rwObject null / atomic type=1 geometry null / repEntry null → id 0=0 → -1. Itu cuma satu dari tiga hasil; -2/0 butuh id nonzero dari registry GL (`emu_ArraysGetID`), tidak aman di-fake.

## Tidak-bisa (13) — alasan ringkas

Render/game-state penuh (NewTileRendererCB, RenderScene, RenderEffects, Render2dStuff, RenderMenus, Render2dStuffAfterFade, CUserDisplay::Process, TheGame, PluginAttach, RwGrabScreen, CPedStats::Initialise): butuh RW engine/GL/scene/pemain/file game nyata, side effect tak teramati setara di harness fork-per-case, dan/atau mutasi registry global yang tak bisa di-seed ulang. Dua `__cxx_global_array_dtor*`: badan bare-ret tapi resolusi nama ambigu/bersufiks (lihat tabel) — naik kelas hanya bila infrastruktur alias memetakan mangled ledger → simbol rev TU yang benar dan OrigSym bisa memilih alamat ledger yang tepat, bukan match nama pertama.

## Risiko utama

- **Hang quirk asli**: WellBufferMe wrapAngle |diff| besar/inf (loop ±2π tak maju karena ulp float / inf−2π=inf); TransformPoints/Vectors count<0 (wrap uint32); PrintNumMatrices list siklik; ReadDirFile count negatif; ValidateVersion file invalid (infinite loop sengaja). Semua dikeluarkan dari domain draft; timeout loader hanya jaring pengaman, bukan bukti.
- **Float/NaN/inf**: expectMem/NearF meloloskan NaN==NaN dan beda ≤1e-5/2e-5 relatif sebagai near miss — payload NaN dan beda ULP kecil tak terbedakan (kecuali z TransformVector yang copy bit, tetap lolos NearF bila payload beda). Sin/cos/pow/modf kedua sisi libc proses yang sama, jadi beda yang muncul = beda urutan operasi reversed vs asli, bukan beda libm. Heading inf → cos/sin NaN; VecTrunc digits ekstrem → powf inf/0, hasil inf/NaN deterministik; WellBufferMe timeStep NaN/inf menyebar ke value/speed tapi deterministik.
- **State global**: seed ulang sebelum tiap operasi wajib (ms_fTimeStep, obrstr/obrstr2, gMatrixList, m_pWorkingMatrix1, ms_bTakePhoto) karena fork-per-case hanya mengisolasi antar-case, bukan antar-operasi dalam case; gMatrixList/working-matrix yang di-seed menunjuk buffer stack case — jangan biarkan case lain dalam proses yang sama memakainya sesudah fork (aman: tiap case fork sendiri, tapi urutan dalam case harus konsisten).
- **Crash**: SetAtomicAlpha geometry/material null tak diuji (deref unchecked); CollisionVectorFixup count negatif mengandalkan malloc huge gagal bersih di bionic — bila abort, pindah ke case terpisah; ObrInt INT_MIN/≥32768 aman di buffer 128 tapi string menyimpang (quirk digit int16, termasuk char di luar '0'..'9' untuk INT_MIN).
- **Rantai callee**: A/B fungsi ini ikut menguji callee rev vs orig (RpGeometryForAllMaterials+SetCompAlphaCB, CopyToRwMatrix/RwMatrixUpdate/RwV3dTransform*, GetNumFree/Used1/Used2, DebugAddText). Kegagalan bisa berasal dari callee, bukan fungsi target; sebaliknya lolosnya case menaikkan hanya mangled yang terdaftar di DT_TEST.
- **Bukti lemah bare-ret**: 15 fungsi no-op hanya terbukti tak-crash/tak-menulis buffer; itu memang seluruh perilaku TERAMATI-nya (size 4–16B), tapi integrator sadar bobot buktinya beda dari fungsi beroutput.
