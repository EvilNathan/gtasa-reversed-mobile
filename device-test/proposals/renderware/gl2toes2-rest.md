# Proposal A/B device-test — RenderWare gl2toes2-rest (worker pengganti)

Status: DRAFT proposal. Belum diintegrasikan, belum dijalankan di perangkat.
Klaim TERAMATI dari source reversed `source/game/Renderer/{EmuLighting,
EmuRenderTarget,ImplShader,EmuShader,EmuShaderTemplate,ImplEnvMap,
EmuCustomShader,ImplDebugging,ImplShaderCache,EmuTextureUsage,EmuDebug,
ImplSkinning,EmuRenderState,MiscEmuFree,ES2Shader,RQShader,RQRenderTarget,
RQTexture,RQES2ShaderFree,RenderQueue}.{h,cpp}` dan pola adapter
`device-test/native/tests/test_rwcore.cpp` + `test_rw2.cpp` +
`device-test/native/framework.h`/`loader.cpp`, kecuali ditandai
INFERENSI / BELUM TERBUKTI.

## 1. Slice (dihitung via python csv dari ledger/functions-arm64.csv)

Filter: `subsystem=RenderWare AND status!=verified AND
source_file_dwarf startswith RWMBR/SDK/gl2toes2/` dan basename bukan
`EmuImmRendering.cpp`/`ImplArrays.cpp`/`EmuMatrices.cpp`.

**Total persis 125 fungsi, semuanya status `reversed`, 0 verified.**
Tidak ada mangled `_ZL*` (TU-static) di slice ini — semua non-statik,
jadi aturan test_rw2.cpp ("TU-static symbols are never claimed") tidak
memotong daftar claim; statik internal (mis. `_ZL13curClearColor`,
`_ZL14contrastShader`, `_ZL8redGrade`) hanya diamati tidak langsung
lewat payload queue/uniform, tidak pernah di-claim/dipoke langsung.

| DWARF file | n | source reversed |
|---|---:|---|
| EmuLighting.cpp | 22 | Renderer/EmuLighting.cpp |
| EmuRenderTarget.cpp | 22 | Renderer/EmuRenderTarget.cpp |
| ImplShader.cpp | 17 | Renderer/ImplShader.cpp + EmuShader.cpp (kelas EmuShader) |
| ImplEnvMap.cpp | 16 | Renderer/ImplEnvMap.cpp |
| EmuCustomShader.cpp | 7 | Renderer/EmuCustomShader.cpp |
| ImplDebugging.cpp | 7 | Renderer/ImplDebugging.cpp |
| ImplShaderCache.cpp | 7 | Renderer/ImplShaderCache.cpp |
| EmuTextureUsage.cpp | 6 | Renderer/EmuTextureUsage.cpp |
| EmuDebug.cpp | 5 | Renderer/EmuDebug.cpp |
| ImplSkinning.cpp | 5 | Renderer/ImplSkinning.cpp |
| EmuRenderState.cpp | 4 | Renderer/EmuRenderState.cpp |
| emushader.h | 2 | Renderer/EmuShaderTemplate.cpp (CustomShaderSet/Uniform) |
| EmuBufferReading.cpp | 1 | Renderer/MiscEmuFree.cpp (emu_glReadPixels) |
| EmuMisc.cpp | 1 | Renderer/MiscEmuFree.cpp (emu_glGetError) |
| ImplInternal.cpp | 1 | Renderer/MiscEmuFree.cpp (emu_Shutdown) |
| emulight.h | 1 | Renderer/MiscEmuFree.cpp (SetLightToTypeIndex) |
| emutypebuffer.h | 1 | Renderer/MiscEmuFree.cpp (emu_glEnd) |

Catatan: daftar file di tugas tidak menyebut 5 baris terakhir
(EmuBufferReading/EmuMisc/ImplInternal + 3 header); mereka masuk filter
yang sama dan dihitung di sini agar total 125 utuh.

## 2. Ringkasan klasifikasi

Definisi sama seperti proposal matfx-uvanim:
- **Bisa-A/B** — non-statik, dipanggil langsung `c.pair(mangled)` dengan
  state global per sisi di-reset/dipoke + RenderQueue fabrikasi (§3),
  jalur utama ter-cover, layak claim verified bila lulus.
- **Parsial** — bisa dilatih tapi tidak layak claim: hanya jalur
  trivial/gagal, bergantung filesystem/printf tak tertangkap, atau
  cabang utamanya bergantung poke global yang belum terbukti bisa.
- **Tidak bisa** — di harness fabrikasi akan hang/crash/tidak bermakna.

| Kelompok | Bisa | Parsial | Tidak | Total |
|---|---:|---:|---:|---:|
| EmuBufferReading | 0 | 0 | 1 | 1 |
| EmuCustomShader + emushader.h | 9 | 0 | 0 | 9 |
| EmuDebug | 5 | 0 | 0 | 5 |
| emutypebuffer.h (emu_glEnd) | 1 | 0 | 0 | 1 |
| EmuLighting + emulight.h | 22 | 1 | 0 | 23 |
| EmuMisc | 1 | 0 | 0 | 1 |
| EmuRenderState | 4 | 0 | 0 | 4 |
| EmuRenderTarget | 21 | 1 | 0 | 22 |
| EmuTextureUsage | 6 | 0 | 0 | 6 |
| ImplDebugging | 6 | 1 | 0 | 7 |
| ImplEnvMap | 16 | 0 | 0 | 16 |
| ImplInternal | 1 | 0 | 0 | 1 |
| ImplShader | 16 | 1 | 0 | 17 |
| ImplShaderCache | 6 | 1 | 0 | 7 |
| ImplSkinning | 5 | 0 | 0 | 5 |
| **Total** | **119** | **5** | **1** | **125** |

### Temuan kunci: hampir tidak ada yang butuh GL context

Rantai shader/render-target di build ini **enqueue-only** di sisi
produsen; compile GL nyata terjadi di handler queue
(`RQ_Command_rqBuildShader` → `ES2Shader::Build` → glCreateShader/
glCompileShader), yang hanya jalan lewat `RenderQueue::Process()`.
TERAMATI:
- `RQCreateShader` (RQES2ShaderFree.cpp) = `new ES2Shader` + enqueue
  `{16, shader*, pixel*, vertex*, flags}`; `RQDeleteShader` = enqueue
  `{18, shader*}`. Tidak ada panggilan GL.
- `RQShader::BuildSource` murni membangun string di buffer .bss
  (8193 byte ×2); `HashString` murni.
- `RQRenderTarget::{Create,Select,Viewport,Clear,Delete}` semua hanya
  enqueue opcode 26/27/29/30/28 (+38 rqDisableCull dari Select);
  Create mengalokasi ES2RenderTarget/ES2Texture, buffer GL dibuat
  handler (INFERENSI di source).
- `EmuShader::Select` hanya menulis binding ES2Shader lewat virtual
  `SetVector/Matrix/BonesConstant`/`SetColorAttribute` (tulis memori
  murni, ES2Shader.cpp) — tidak memanggil `shader->Select()`.
- `emu_glBegin/Vertex3f/TexCoord2f/EndInternal` (slice EmuImmRendering)
  menulis array Imm + enqueue draw; tidak ada GL langsung.

Jadi dengan RenderQueue fabrikasi yang tidak pernah di-Process (§3),
seluruh slice kecuali 6 fungsi di bawah bisa A/B deterministik dengan
membandingkan: kata-kata queue yang ter-enqueue (dinormalisasi),
binding ES2Shader, dan snapshot global per sisi. Ini membuktikan
perilaku produsen (flags, uniform, urutan/opcode queue, string shader
hasil BuildSource) — **bukan** hasil compile/render GL di handler;
label verified dari harness ini tidak boleh dibaca sebagai bukti
piksel/compile, sama seperti batas dispatch di test_rw2.cpp.

Yang benar-benar butuh GL/konteks nyata: hanya handler queue-nya
sendiri (di luar slice) dan `emu_glReadPixels` (§5).

## 3. Fondasi bersama: state per sisi + RenderQueue fabrikasi

Tidak perlu engine RwGlobals fabrikasi ala rw2 — slice ini tidak
menyentuh RwEngineInstance. Yang dibutuhkan per sisi (orig/rev terpisah,
global masing-masing library; loader fork per case jadi bersih tiap
case, tapi di dalam satu case `run(orig)` lalu `run(rev)` berurutan):

### 3.1 RenderQueue fabrikasi (wajib untuk semua case queue)

Poke global `renderQueue` per sisi ke buffer adapter (≥0x430 byte)
+ arena queue besar (≥1 MB) per sisi:
- `multiThread` +0x3E8 = 1 → ekor QueueCommand melewati `Process()`
  (handler GL tidak pernah jalan). **Konsekuensi: `Flush()` eksplisit
  akan `OS_SemaphoreWait(GraphicsFlushSemaphore)` = hang** — lihat
  emu_glReadPixels. Ekor queue juga memanggil Flush bila
  `mainPointer + 0x400 > queueEnd`; arena besar + reset cursor per
  segmen menghindarinya.
- `useMutex` +0x3E9 = 0 → OS_MutexObtain/Release tidak dipanggil.
- `queueEnd` +0x400 = arena+size, `mainPointer` +0x418 =
  `mainWorkPointer` +0x420 = arena, `curQueueingCommand` +0x428 = 0.
- Observasi: byte `arena[0 .. mainWorkPointer-arena)` + nilai
  curQueueingCommand terakhir. Pointer di dalam payload (shader*,
  target*, string source, pixels*) dinormalisasi: null/non-null,
  identitas relatif antar payload dalam satu run, dan untuk string
  source bandingkan isi C-string-nya (itu justru output BuildSource
  yang paling berharga). Payload float dibandingkan NearF
  (expectMem/cmpVals pola rw2), kata int eksak.
- Reset cursor (mainPointer=mainWorkPointer=arena) di awal tiap
  segmen agar diff terlokalisasi; jangan reset di tengah sekuens yang
  memang menguji akumulasi (ShaderListCompile, Flush).

BELUM TERBUKTI: `renderQueue` dan global plain lain di bawah ter-export
di dynsym libGTASA.so sehingga `origFn("renderQueue")` menemukannya
(loader hanya fallback base+addr untuk mangled ledger). Pola yang sama
sudah dipakai test lain untuk `RwEngineInstance`/`g_fx`/`dgGGlobals`,
tapi integrator wajib memverifikasi tiap nama global di §3.2 di kedua
library sebelum claim; bila ada yang tidak ter-export, loader perlu
tabel alamat global tambahan (di luar kewenangan proposal ini) atau
case terkait turun jadi parsial. Sisi rev: simbol `rev_<nama>`.

### 3.2 Global per sisi yang di-reset/dipoke/dibaca

Nama plain (asm label di source) kecuali disebut mangled:
- Flag bersama: `curShaderStateFlags`, `curEmulatorStateFlags`,
  `emu_InternalBlendEnabled` (byte mentah), `RQCaps[16]`.
- Lighting: `EmulatorLights[8]` (0x6C/light), `AssignedLights[3][8]`,
  `AmbientLightColor`, `MaterialAmbient/Diffuse/Specular/Emissive`
  (RQVector 0x10), `MaterialShininess`, `MaterialDirty`, `alphaStack`,
  `AmbientLightDirty`, `curAlphaModulate`.
- Shader: `curAssignedShader`, `ShaderClosetInitialized`,
  `EmuShader::ShaderCloset[256]` (mangled
  `_ZN9EmuShader12ShaderClosetE`), `EmuShader::curCustomShader`
  (`_ZN9EmuShader15curCustomShaderE`), `EmuShader::curSelectedShader`
  (`_ZN9EmuShader17curSelectedShaderE`), `regShaders[1200]`,
  `dirtyCache`, `curNumShaders`, `waterVars[4]`, `colorInterp`,
  `detailTilingFactor`, `DirectionalLightColourFromDay` (dibaca Select
  jalur force+0x200; poke nilai dikenal).
- EnvMap/fog: `envMapCoefficient`, `emu_cameraPosition[3]`,
  `emu_cameraPositionDirty`, `emu_fogdistances[3]`, `emu_fogcolor[3]`,
  `emu_fogdirty`.
- Debug/texture: `debug_DrawCalls/Lighting/Texturing/AlphaTest/
  BlendDrawing`, `emu_TrilinearEnabled`, `emu_4444Conversion`.
- Skinning: `skin_map[128][12]`, `skin_num`, `skin_dirty` (atau lewat
  getter-nya; poke untuk reset).
- RenderTarget: `NoRenderTarget`, `backTarget`, `hackTarget`,
  `shadowTarget`, `contrastMult[4]`, `contrastAdd[4]`, `usingGrading`,
  `gradeBlur`, `renderWidth`, `renderHeight`, `flushedSinceSwap`.
  Statik `_ZL*` (contrast/grading/blur/shadowResolveShader, red/
  green/blueGrade, curClearColor/Depth/Stencil) **tidak dipoke** —
  diamati lewat efeknya (uniform binding shader hasil
  CustomShaderCreate, payload rqTargetClear) dan di-reset tidak
  langsung: curClear* lewat emu_glClearColor/Depth/Stencil,
  grade lewat emu_SetAltRTGrading, shader statik lewat sekuens
  SetAltRenderTarget/ShutdownAltRenderTarget yang terdokumentasi.
  Karena statik tidak bisa di-nol-kan adapter, urutan segmen dalam
  satu case harus dirancang sebagai sekuens state yang sama di kedua
  sisi (replay identik), bukan segmen independen — ini alasan case
  render-target/shader berbentuk skrip sekuensial, bukan tabel input
  bebas.
- Imm (slice sebelah, hanya setup/observasi): `Imm` (0x80, 4 array
  0x20), `storageInited`. Poke `used/stride/count/format/data` untuk
  emu_glEnd; baca sesudah SetTargetCoords/ShaderListCompile.
- Matriks (slice EmuMatrices, hanya setup): jangan poke stack-nya;
  panggil `GetCurrentObject/View/Projection/TextureMatrix` per sisi
  untuk dapat pointer RQMatrix (arr[16] + dirty +0x40), lalu poke
  arr/dirty. Itu memakai fungsi slice lain sebagai alat setup, bukan
  claim.
- `RQTexture::selected[4]` (`_ZN9RQTexture8selectedE`, INFERENSI nama
  mangled dari deklarasi) untuk GetSelected(0) di Flush/Resolve;
  `RQRenderTarget::selected` tidak perlu dipoke langsung — teramati
  lewat early-out Select + payload queue.
- GlobalColor/GlobalColorDirty (EmuImmRendering) untuk ekor
  EmuShader::Select; nama simbol persis BELUM TERBUKTI dari header
  slice ini — verifikasi saat integrasi, atau batasi Select ke
  force=true / dirty=true agar ekor itu deterministik tanpa poke
  (tetap dibandingkan lewat binding aBindings? SetColorAttribute
  menulis binding statik ES2Shader — observasi lewat queue tidak ada;
  bandingkan lewat fake RQShader §4 bila perlu).

Nilai awal .data yang harus direplikasi saat reset (TERAMATI di
source): EmulatorLights default (ambient/specular (0,0,0,1), diffuse
(1,1,1,1), position (0,0,1,0), spotDir (0,0,-1,0), exponent 0,
cutoff 180, attenuation (1,0,0,1), active/dirty false);
AmbientLightColor/MaterialAmbient (0.2,0.2,0.2,1), MaterialDiffuse
(0.8,0.8,0.8,1), Specular/Emissive (0,0,0,1), AmbientLightDirty=true,
curAlphaModulate=1; envMapCoefficient=1, cameraDirty=1,
fogdistances {50,200,1/150}, fogcolor {1,1,1}, fogdirty=1;
debug_*=1 semua; emu_TrilinearEnabled=emu_4444Conversion=true,
detailTilingFactor=8; contrastMult {1,1,1,1}. Sisanya .bss nol.
Reset eksplisit tetap wajib: run(orig) mengubah global orig, dan case
berikutnya fork baru — tapi segmen dalam case yang sama mewarisi sisa
segmen sebelumnya di sisi yang sama.

### 3.3 Fake vtable untuk RQTexture / RQShader

- RQTexture: vtable slot SetWrap +0x18 (slot 3), Select +0x30
  (slot 6) TERAMATI dari komentar source. Objek palsu adapter
  {vptr, width +0x08, height +0x0C, ...} dengan fungsi perekam
  (this, arg) ke log adapter; log di-reset per run, `this`
  dinormalisasi ke identitas fake (objek yang sama dipakai kedua sisi
  bergantian — catat bahwa alamatnya identik bukan bukti). Dipakai
  emu_SetEnvMap, emu_TextureSetDetailTexture, dan sebagai
  targetTexture fake RQRenderTarget {targetTexture +0x00, ...}
  untuk SetAlt/ShadowTargetTexture + GetWidth/GetHeight di Select.
- RQShader: slot SetVectorConstant +0x10 (slot 2), SetMatrixConstant
  slot 3, SetBonesConstant slot 4, SetColorAttribute slot 5, Select
  slot 6 (ES2Shader.h). Fake perekam untuk emu_CustomShaderUniform
  dan alternatif observasi EmuShader::Select; atau pakai ES2Shader
  nyata dari RQCreateShader dan bandingkan memori binding 0x3F8
  dengan vptr (+0x00) dimask dan pad binding tidak dibandingkan
  (isDirty pad, bonesLocation, pixel/vertexShader, fullProgram,
  flags — semua 0/-2 sebelum handler jalan; uniformID -2).
  Fake perekam lebih tajam untuk urutan/argumen; binding nyata lebih
  tajam untuk nilai akhir. Usulan: Select pakai fake, CustomShader
  Create/Delete/Uniform pakai nyata+facke campuran (§5).

## 4. Konstruksi struktur sintetis

- **EmuLight 0x6C**: active +0x00, dirty +0x01, ambient +0x04,
  diffuse +0x14, specular +0x24, position +0x34, spotDirection +0x44,
  spotExponent +0x54, spotCutoff +0x58, attenuation +0x5C (arr[3]
  +0x68 pad, tidak ditulis setter — jangan dibandingkan / sentinel
  besar pola test_rwcore bila ikut snapshot). Snapshot 8 light +
  AssignedLights (pointer → indeks light atau null) sesudah tiap
  segmen lighting.
- **EmuShader 0x20**: shader +0x00, ownsShader +0x08, programFlags
  +0x0C, pCodeHash +0x10, vCodeHash +0x14, nextShader +0x18.
  Ctor C1/C2 dipanggil sebagai fungsi biasa pada buffer adapter
  0x20 (this eksplisit); D1/D2 pada buffer berisi shader fake/nyata.
  Closet: 256 bucket pointer; isi lewat AssignShader/ShaderListCompile
  nyata atau poke node adapter (programFlags/nextShader) untuk
  GetList/Shutdown/RecompileShaders — node poke harus punya shader
  yang aman di-RQDeleteShader (enqueue saja, pointer apa pun termasuk
  sentinel non-null aman selama queue fabrikasi; tapi dtor juga
  operator delete node-nya di ShutdownShaders → node untuk shutdown
  wajib malloc adapter, bukan buffer statik).
- **RQMatrix 0x44**: arr[16] + dirty +0x40 (pad +0x41..43 jangan
  dibandingkan). Identity global `RQMatrix_Identity` per sisi dibaca,
  tidak dipoke.
- **ImmArray 0x20 / Imm 0x80**: data +0x00, capacity +0x08, used
  +0x0C, count +0x10, stride +0x14, format +0x18. Untuk emu_glEnd:
  data menunjuk buffer adapter berisi vertex/texCoord/normal/color
  sintetis; EndInternal meng-enqueue salinan CPU data (align 8) +
  deskripsi + draw — semua kata queue dibandingkan, pointer data di
  payload dinormalisasi. Hati-hati emu_glBegin menimpa used/stride/
  format dan (pertama kali) memset Imm bila storageInited false —
  set storageInited=1 + data valid sebelum segmen Begin, atau terima
  memset lalu Vertex3f mengalokasi sendiri (slice sebelah; perilaku
  alokasi BELUM TERBUKTI dari slice ini — lebih aman poke data).
- **Shader source**: buffer emu_ShaderGetCurSource ≥16 KB per buffer
  (BuildSource menulis tanpa batas; sumber terpanjang BELUM
  TERBUKTI, buffer creator 8193 jadi 16 KB aman INFERENSI).

## 5. Klasifikasi per kelompok

### EmuBufferReading — 0 bisa / 0 parsial / 1 tidak
- Tidak: `emu_glReadPixels`. Memanggil `renderQueue->Flush()`
  eksplisit dua kali. Queue fabrikasi multiThread=1 → Flush menunggu
  GraphicsFlushSemaphore (hang/timeout); multiThread=0 → ekor
  QueueCommand menjalankan Process() yang mengeksekusi handler
  rqReadPixels (GL read nyata tanpa konteks). Trik semaphore buatan
  adapter (poke GraphicsFlushSemaphore + poster thread) BELUM
  TERBUKTI dan mengubah semantik; jangan claim. Payload-nya sendiri
  (format/type dibuang, x/y/w/h/pixels di-enqueue) hanya bisa
  dibuktikan bila integrator membuktikan trik itu — saat itu naik
  parsial→bisa, bukan sekarang.

### EmuCustomShader + emushader.h — 9 bisa
- Bisa: `emu_CustomShaderCreate` (enqueue rqBuildShader; bandingkan
  EmuShader fields — programFlags 0, ownsShader true, hash TIDAK
  diinisialisasi ctor custom jadi jangan dibandingkan — + string
  source di payload + curCustomShader tidak berubah),
  `emu_CustomShaderDelete` (nullptr no-op; nyata → enqueue
  rqDeleteShader + operator delete; jangan double-delete),
  `emu_CustomShaderSet` (null: curCustomShader=null,
  curAssignedShader=null, curSelectedShader basi; non-null:
  curSelectedShader=shader->shader), `emu_CustomShaderUniform`
  (fake RQShader perekam: id/numVals/data persis, termasuk id di luar
  SCV_MAX karena fake tidak bounds-check — dengan ES2Shader nyata
  batasi id 0..23), `emu_GetCustomShader`, `emu_SetWater`,
  `emu_SetWaterTime` (waterVars[3] sentinel utuh), 
  `emu_SetSecondVertexColor` (disable mempertahankan colorInterp),
  `emu_SetTextureMatrixEnabled` (disable+nullptr; enable: bit 25,
  texture matrix = identity kecuali arr[0,1,4,5,8,9] dari
  matrix[0,1,4,5,12,13], dirty=true; aliasing matrix=arr sendiri
  sebagai edge terdokumentasi).

### EmuDebug — 5 bisa
- Bisa: `emu_DebugDrawCallsEnabled`, `emu_DebugDrawWhenBlendEnabled`
  (byte mentah, DrawCalls dipaksa 1, tanpa recompile — buktikan queue
  kosong), dan `emu_DebugLightingEnabled/Texturing/AlphaTest`
  **hanya bila closet terisi** (RecompileShaders meng-enqueue
  rqBuildShader per node + hash baru; closet kosong = trivial dan
  tidak layak claim). Input byte 0/1/2/255 (tanpa normalisasi).

### emutypebuffer.h — 1 bisa
- Bisa: `emu_glEnd`. Poke Imm (texCoord count 2/3/4, format
  Float/Short/UByte, color ada/tidak, normal ada/tidak/format 2),
  flag awal bervariasi, closet kosong/terisi, matriks poke. Bandingkan
  curShader/EmulatorStateFlags akhir + seluruh kata queue
  (AssignShader enqueue rqBuildShader/rqEnableBlend/opcode 39 bila
  RQCaps[11], EndInternal enqueue data/deskripsi/draw). Bergantung
  setup Imm+matriks slice sebelah; claim tetap untuk emu_glEnd
  karena dipanggil langsung.

### EmuLighting + emulight.h — 22 bisa / 1 parsial
- Bisa: `GetMaterialParameter` (pname 0x1200/0x1202/0x1600/0x1201/
  sampah → identitas global), `GetMaterialShininess`,
  `GetMaterialDirty`, `SetMaterialDirty`, `GetLight` (0..7 → offset),
  `GetLightByType` (poke AssignedLights; type 0..2, index 0..7),
  `SetLightToTypeIndex` (position.w 0/≠0 × cutoff <180/=180/NaN →
  bucket AssignedLights), `GetAmbientLightColor`,
  `GetAmbientLightDirty` (pointer identitas + nilai),
  `emu_glLightModelf` (quirk skala 1.5/2.25; pname lain no-op),
  `emu_glLightModelfv`, `emu_glLightModeli` (kosong), 
  `emu_glLightModeliv` (skala 2^-31×1.5), `emu_glLightf`/
  `emu_glLighti` (gate scalar 0x1205..0x1209 saja),
  `emu_glLightfv` (semua pname 0x1200..0x1209 + invalid; diffuse
  skala 1.5 + quirk typeW=scaled blue; POSITION lewat object matrix
  poke termasuk w hasil transform; changed×active → dirty + bit
  emulator 28; nilai sama → tidak dirty; NaN = berubah),
  `emu_glLightiv` (konversi per pname; **batasi**: SPOT_DIRECTION
  hanya bandingkan xyz karena w stack tak terinisialisasi, pname
  invalid jangan dilatih karena buffer tak terinisialisasi diteruskan
  ke glLightfv), `emu_glMaterialf` (**batasi** pname scalar
  SHININESS; pname vektor membaca lewat satu float = UB stack),
  `emu_glMaterialfv` (face 0x0405 diabaikan, face lain apa pun
  diterima, AMBIENT_AND_DIFFUSE, dirty hanya bila berubah),
  `GetAlphaModulate`, `emu_EnableAlphaModulate`,
  `emu_DisableAlphaModulate` (alphaStack negatif, bit 2).
- Parsial: `emu_LightingSetBackLight`. Cabang utama (enable +
  GetMobileEffectSetting()==3 → bit 0x1000) bergantung
  FrontEndMenuManager.m_PrefsMobileEffects (+0xBC). Poke lewat simbol
  mangled `_Z19FrontEndMenuManager` BELUM TERBUKTI ter-export; tanpa
  poke hanya cabang clear yang terlatih. Naik bisa bila poke terbukti
  (catatan sama untuk cabang counts≥3 di ReevaluateLightingFlags,
  tapi fungsi itu tetap bisa tanpa cabang tersebut).

### EmuMisc — 1 bisa
- Bisa: `emu_glGetError` (selalu 0; trivial tapi langsung).

### EmuRenderState — 4 bisa
- Bisa: `emu_glEnable`/`emu_glDisable` (cap light 0x4000..0x4007
  termasuk active byte mentah 2; LIGHTING/COLOR_MATERIAL/ALPHA_TEST/
  TEXTURE_2D flag saja; DEPTH_TEST enqueue rqEnableDepthRead tanpa
  syarat; BLEND enqueue hanya transisi; cap sampah/high-bit no-op),
  `emu_glIsEnabled` (termasuk TEXTURE_2D → 0 quirk, BLEND byte
  mentah), `emu_glGetFloatv` (MODELVIEW/PROJECTION poke matriks;
  TEXTURE_MATRIX quirk membaca VIEW; pname lain params sentinel
  utuh).

### EmuRenderTarget — 21 bisa / 1 parsial
- Bisa: `emu_IsAltRenderTarget`, `emu_IsAltDrawing`,
  `emu_glClear` (mask bit 14/7/8 → flags 1/2/4; mask tanpa ketiganya
  = queue kosong; payload membawa curClear* statik),
  `emu_glClearColor/Depth/Stencil` (diamati lewat glClear berikutnya),
  `emu_glScissor` (kosong), `emu_SetAltRenderTarget` (sekuens:
  ukuran sama early-return; pertama kali tanpa backTarget →
  4× CustomShaderCreate enqueue + hackTarget bila RQCaps[12];
  NoRenderTarget=true → return sesudah shader/hack, backTarget
  dangling dicatat jangan di-deref; ganti ukuran → Delete lama;
  0×h → shadow/back null, renderWidth/Height 0; normal → Create
  RGB565/HighAcc + Select force + Clear), `emu_ClearAltRenderTarget`,
  `SetTargetCoords` (argumen diabaikan; 4 vertex/texCoord ke Imm,
  z=gradeBlur), `emu_SetAltTargetTexture`/`emu_SetShadowTargetTexture`
  (fake target+texture perekam; null = crash, jangan dilatih),
  `emu_ResolveShadowTarget` (RQCaps[12] on/off, NoRenderTarget
  early-return sesudah Select, uniform strength×4, blend/depth/cull
  queue, prevTexture restore, ResetBlend fields bila teramati),
  `emu_BindAltRenderTarget`, `emu_FlushAltRenderTarget` (grading vs
  contrast, blur vs grading dari gradeBlur≠0, uniform 15/16 atau
  20/21/22, flushedSinceSwap, early-return), `emu_SetAltRTGrading`
  (diamati lewat Flush), `emu_SetAltBlurAmt`,
  `emu_DropAltRenderTarget`, `emu_SwapAltRenderTarget` (flush bila
  belum), `emu_BindShadowRenderTarget` (NoRenderTarget tanpa shadow
  → 16×16; tanpa shadow → ukuran render + shared depth backTarget;
  sudah ada → Select+Clear saja), `emu_ShutdownAltRenderTarget`
  (Delete hack/back/shadow, CustomShaderDelete contrast/grading/
  shadowResolve, blurShader quirk tidak dihapus — buktikan lewat
  SetAltRenderTarget berikutnya tidak membuat ulang blur saja…
  sebenarnya contrastShader null memicu buat ulang keempatnya;
  catat sebagai observasi sekuens, bukan poke statik).
  Semua draw fullscreen di Flush/Resolve lewat emu_glBegin/glEnd:
  AssignShader ikut jalan — closet/flag harus di-reset dikenal agar
  kata queue deterministik; itu bagian dari bukti, bukan gangguan.
- Parsial: `emu_glViewport`. Jalur non-alt (NoRenderTarget/backTarget
  null) dan early-return flushedSinceSwap bisa penuh; jalur scaling
  alt membagi dengan OS_ScreenGetWidth/Height — di harness tanpa
  inisialisasi layar nilainya BELUM TERBUKTI (0 = div-by-zero crash
  kedua sisi, bukan bukti). Poke RsGlobal.screenWidth/Height (+0x08/
  +0x0C, INFERENSI OS_Screen membaca itu) belum terbukti; naik bisa
  bila poke terbukti atau nilai layar harness terbukti non-nol sama
  di kedua sisi.

### EmuTextureUsage — 6 bisa
- Bisa: `emu_TexturingSetTrilinear` (nonzero apa pun true; diamati
  lewat global emu_TrilinearEnabled), `emu_TexturingSetEnhancedDetail`
  + `GetEnhancedDetail` (bit 11), `emu_TextureSetDetailTexture`
  (null: bit 16 clear, detailTilingFactor utuh; non-null: fake
  texture Select(1)/SetWrap(Repeat,Repeat), tiling/10 termasuk
  tiling besar unsigned), `emu_TexturingSet4444Conversion` (hanya
  tepat 1 true) + `Get4444Conversion`.

### ImplDebugging — 6 bisa / 1 parsial
- Bisa: `IgnoredFunction`, `UnimplementedFunction`, `TodoFunction`,
  `AssertFailed` (tidak abort), `FunctionCalled` — semua kosong,
  argumen nullptr/ekstrem; bukti lemah (return saja) tapi langsung
  dan quirk-nya memang kekosongan itu. `EnumString` — sapu penuh
  0x0000..0xFFFF + sampel top-bit/0xFFFFFFFF, strcmp tiap hasil
  (495 nama + UNKNOWN); ini fungsi murni terkuat di slice.
- Parsial: `PerformanceWarning` — printf format
  `"%s(%d): PERF WARNING: %s\n"` tidak tertangkap harness (stdout/
  logcat); panggilan hanya membuktikan tidak crash. Jangan claim
  kecuali integrator menangkap stdout child.

### ImplEnvMap — 16 bisa
- Bisa: semua. `emu_GetEnvMapCoefficient`, `emu_SetEnvMap` (mode
  0/1/lain; clamp mode1 [0.01,0.32]×1.4, coefficient 0 tidak
  di-clamp, NaN→0.32×1.4; fake texture Select(1)/SetWrap selalu;
  texture null crash jangan dilatih), `emu_ResetEnvMap` (coefficient
  utuh), `emu_SetRenderingSphere` (direction nullptr aman, tidak
  dibaca), `emu_SetCameraBasedNormals`, `emu_SetCameraPosition`
  (dirty hanya bila berubah; NaN berubah; -0.0 sama),
  `emu_GetCameraPosition`, `emu_CameraPositionIsDirty/SetDirty`
  (byte mentah), `emu_DistanceFogSetup` (reciprocal tanpa guard:
  min==max → inf, max<min negatif; dirty hanya bila berubah),
  `emu_DistanceFogSetEnabled`, `emu_DistanceFogGetColor/Parameters`
  (pointer identitas + isi), `emu_DistanceFogIsDirty/SetDirty`,
  `emu_GammaSet`.

### ImplInternal — 1 bisa
- Bisa: `emu_Shutdown` sebagai segmen terakhir case: closet terisi +
  target terpasang + Imm.data malloc per sisi → ShutdownShaders +
  ShutdownAltRenderTarget + ShutdownImm (free Imm.data, used/stride
  reset, capacity/count/storageInited quirk utuh). Sesudahnya state
  dangling (curAssignedShader, ShaderClosetInitialized) — jangan
  pakai lagi dalam case yang sama.

### ImplShader — 16 bisa / 1 parsial
- Bisa: `EmuShader::AssignShader` (curCustomShader terpasang +
  RQCaps[11] opcode 39; closet belum init → init+InitShaderCache
  jalur file-absen, lihat parsial di bawah; lighting census;
  EvaluateRenderFlags dengan global flag direstorasi quirk;
  RQCaps[11] alpha scale 0.8/0.2/0.5; assigned sama → Select(false);
  bucket hit → Select(true) sebelum curAssignedShader diset; miss →
  ctor+insert head+Select(true)), `ReevaluateLightingFlags`
  (force×bit lighting; census 0/1/2/3+ light aktif, spot bucket
  field40≠0&&cutoff<180, dirty light terpilih, bit emulator 28
  dibersihkan saat force; counts[3] uninit quirk di source reversed
  di-nol-kan — INFERENSI tidak teramati karena bucket spot tidak
  dibaca sesudahnya), `EvaluateRenderFlags` (matriks kombinasi bit
  0x201/0x3000/0x20/0x10040/0x4/0x800000, emulator bit 23/27,
  blend enqueue; cabang rwIsDepthWriteOn=true tidak bisa dipoke —
  RenderState statik `_ZL` — latih lewat _rwOpenGLSetRenderState
  slice sebelah sebagai setup atau terima cabang depthWriteOn=false
  + alt-target sebagai pengganti, catat di case),
  `EmuShader::Select` (force true/false × programFlags sapu bit:
  matriks object/view/projection selalu, normal bila bit25, envmap
  coeff ×0.5 tanpa bit5, alpha, detail tiling, fog dirty, water,
  colorInterp, camera dirty, skin bones, lighting ambient/material/
  dir-light 1..3 termasuk scaled back-light −0.2, force+0x200
  diffuse paksa; fake RQShader perekam urutan+argumen persis),
  `RecompileShaders` (closet terisi beberapa bucket), `Recompile`
  (BuildSource+hash+enqueue, shader lama bocor dicatat),
  ctor flags C1 dan C2 (masing-masing dipanggil langsung pada buffer
  sendiri; hash = HashString(source hasil BuildSource) dibandingkan
  antar sisi, string payload dibandingkan), ctor custom C1/C2
  (hash tak terinisialisasi jangan dibandingkan), D1 dan D2
  (enqueue rqDeleteShader; ownsShader false tetap delete quirk),
  `emu_ShaderGetCurSource` (assigned → string BuildSource penuh
  dibandingkan; tidak assigned → "N/A" keduanya), 
  `emu_ShaderListGetList` (kosong malloc(0) count 0; terisi urutan
  bucket/list; free hasil), `emu_ShaderListCompile` (flag baru:
  ctor+Select+3× draw strip di bawah blend off/on(4,5)/(1,1);
  flag sudah ada: skip total; count 0; restorasi blend asimetris
  was-on tambah blend-func(4,5), was-off hanya disable),
  `emu_ShutdownShaders` (node malloc, bucket null, curAssignedShader/
  initialized quirk utuh).
- Parsial: `InitializeShaderCloset`. Memset closet + curAssignedShader
  null + initialized true bisa penuh, tapi ekornya InitShaderCache
  membaca `scache.txt` lewat CFileMgr (filesystem perangkat, cwd
  harness BELUM TERBUKTI). Bila file absen di kedua sisi: early-return
  deterministik dan fungsi ini praktis bisa; bila file ada (sisa
  game/cache), registry bertambah dari isi file yang sama untuk
  kedua sisi tapi mengotori segmen berikutnya. Claim hanya sesudah
  integrator membuktikan cwd harness bersih dari scache.txt.

### ImplShaderCache — 6 bisa / 1 parsial
- Bisa: `InternalRegisterShader` (insert, duplikat no-op, flag 0
  selalu ditolak, penuh 1200 drop diam-diam — isi lewat poke
  regShaders, dirtyCache/curNumShaders diamati), `RegisterShader`
  (kosong quirk: registry tidak berubah), `GetRegisteredShaders`
  (pointer identitas), `GetRegisteredShaderCount`, `ShaderSort`
  (termasuk wrap unsigned melintasi 2^31, sama, ekstrem — comparator
  murni; sekalian qsort array kecil), `UpdateShaderCache` (kosong).
- Parsial: `InitShaderCache` — alasan filesystem sama seperti
  InitializeShaderCloset; jalur file-absen (registry/count/dirtyCache
  utuh) saja yang deterministik tanpa bukti cwd. Jalur parse hex
  hanya layak bila integrator menaruh scache.txt terkontrol di cwd
  kedua run (file yang sama dibaca orig lalu rev: append semantics
  membuat run kedua melihat registry hasil run pertama di sisinya
  sendiri — reset regShaders/count/dirtyCache antar run wajib).

### ImplSkinning — 5 bisa
- Bisa: `emu_SkinSetMatrices` (0..128 matriks; salinan skin_map
  dibandingkan lewat GetMatrices; skin_num/dirty sesudah salin),
  `emu_InternalSkinMatricesDirty`, `emu_InternalSkinClearDirty`,
  `emu_InternalSkinGetMatrices` (pointer identitas),
  `emu_InternalSkinGetVectorCount` (skin_num×3 wrap int32 lewat poke
  skin_num besar — tanpa SetMatrices). numMatrices >128/<0 = overrun/
  memcpy raksasa, jangan dilatih.

## 6. Rencana case (urutan integrasi disarankan)

Setiap case: input edge+random digenerate sekali, replay identik ke
kedua sisi sebagai skrip sekuensial (state global!), output
dinormalisasi pola rw2 `Out{rets,vals,bytes}` + log perekam fake
vtable + kata queue ternormalisasi. Float NearF; sentinel pad
magnitudo besar (pelajaran test_rwcore).

1. `gl2_pure_state` — ImplDebugging (EnumString sapu + 5 kosong),
   EmuMisc, ImplSkinning, ImplShaderCache (tanpa Init), EmuDebug
   DrawCalls/DrawWhenBlend, flag setter EmuCustomShader/ImplEnvMap/
   EmuTextureUsage. Tanpa queue kecuali reset. Risiko terendah.
   Draft di `gl2toes2-rest.cpp` folder ini (sebagian).
2. `gl2_lighting` — EmuLighting+SetLightToTypeIndex penuh + fake
   texture EnvMap/DetailTexture + RenderState enable/disable/
   isenabled/getfloatv (queue fabrikasi mulai di sini).
3. `gl2_shader_lifecycle` — ctor C1/C2 ×2, Recompile, dtor D1/D2,
   CustomShaderCreate/Delete/Set/Uniform/Get, ShaderGetCurSource,
   ShaderListGetList, ShutdownShaders, EmuDebug recompile trio
   (closet terisi). String BuildSource dibandingkan penuh.
4. `gl2_shader_select_assign` — Select (fake perekam, sapu flag),
   ReevaluateLightingFlags, EvaluateRenderFlags, AssignShader,
   ShaderListCompile, emu_glEnd (Imm poke). Case terberat; pisah
   AssignShader dan glEnd bila diff sulit dilokalisasi.
5. `gl2_render_target` — skrip sekuensial SetAltRenderTarget →
   Bind/Clear/SetTexture → Flush (contrast & grading/blur) →
   Resolve/BindShadow → Drop/Swap → Shutdown; glClear/clear-state/
   scissor/isalt di awal. Viewport hanya jalur non-alt (parsial,
   jangan claim) kecuali poke layar terbukti.
6. `gl2_shutdown` — emu_Shutdown segmen terakhir (atau gabung akhir
   case 5). InitializeShaderCloset/InitShaderCache/BackLight/
   PerformanceWarning dilatih tanpa claim di case terkait sampai
   bukti cwd/poke/stdout ada.

## 7. Risiko / state global

- **Simbol global belum terbukti ter-export** (§3.1) — risiko
  integrasi nomor satu. Tanpa poke renderQueue/flag/closet, hampir
  semua turun kelas. Verifikasi dynsym kedua library dulu.
- **Queue fabrikasi**: multiThread=1 wajib; Flush eksplisit hang
  (ReadPixels); arena penuh → Flush hang juga — reset cursor per
  segmen, arena ≥1 MB, hitung kata queue ShaderListCompile/Flush
  (draw strip + AssignShader bisa ratusan kata, tetap kecil).
  useMutex harus 0; commandMutex tidak disentuh.
- **Statik `_ZL` tidak bisa di-reset**: curClear*, grade*, shader
  render-target, RenderState (depthWriteOn/src/destBlend),
  pixel/vertexSrc BuildSource. Replay sekuens identik adalah
  satu-satunya reset; jangan buat segmen yang mengasumsikan statik
  nol kecuali sesudah sekuens yang menolkannya terdokumentasi.
  rev_ statik juga rawan resolusi TU lain (--allow-multiple-definition,
  pelajaran rw2) — alasan lain tidak pernah claim/poke `_ZL`.
- **Pointer di payload/binding**: shader/target/texture/source/
  pixels — normalisasi identitas relatif + isi string; alamat mentah
  antar sisi pasti beda. ES2Shader binding: mask vptr + pad.
- **Uninitialised read quirk jangan dilatih**: emu_glLightiv
  SPOT_DIRECTION w + pname invalid, emu_glMaterialf pname vektor,
  ctor custom hash, counts[3] Reevaluate, pad EmuLight/RQMatrix/
  binding. Bandingkan field terdefinisi saja.
- **Bounds-check tidak ada di mana-mana**: light index di luar 0..7,
  GetLightByType type/index liar, skin numMatrices >128, Uniform id
  liar ke ES2Shader nyata, SetEnvMap/DetailTexture texture null,
  SetAlt/ShadowTargetTexture target null, ShaderGetCurSource buffer
  kecil — semua UB/crash identik bukan bukti perilaku.
- **Kepemilikan objek**: node closet (malloc vs poke statik),
  EmuShader hasil Create (Delete sekali), target hasil Create
  (Delete hanya enqueue — objek tidak dibebaskan handler, bocor
  per run diterima, jangan free manual karena selected/backTarget
  bisa menunjuknya), strdup source di ctor/Recompile bocor quirk,
  Imm.data hasil ShutdownImm free. Double-free antar segmen =
  diff palsu.
- **Filesystem**: scache.txt (InitShaderCache/InitializeShaderCloset/
  AssignShader init/ShaderListCompile init). Buktikan cwd bersih
  atau reset registry antar run; jangan tulis file ke direktori
  aplikasi dari adapter.
- **GetMobileEffectSetting / OS_Screen / rwIsDepthWriteOn**: cabang
  bergantung global slice lain (FrontEndMenuManager+0xBC, RsGlobal
  screen, RenderState statik). Tanpa poke terbukti, cabang itu tidak
  ter-cover — catat eksplisit di case, jangan klaim diam-diam.
- **Urutan run orig→rev dalam satu case**: fake vtable perekam dan
  buffer adapter dipakai bergantian; reset log + snapshot sebelum
  run rev. Global orig tidak bocor ke rev (library terpisah), tapi
  file scache.txt dan stdout adalah state bersama nyata.

## 8. Yang belum terbukti

- BELUM TERBUKTI: ekspor dynsym global plain §3.2 di libGTASA.so dan
  padanan `rev_` di libdtrev.so (termasuk renderQueue, ShaderCloset
  mangled, RQTexture::selected mangled, GlobalColor).
- BELUM TERBUKTI: cwd harness bebas scache.txt; nilai
  OS_ScreenGetWidth/Height di harness; poke FrontEndMenuManager+0xBC
  dan RsGlobal screenWidth/Height efektif.
- BELUM TERBUKTI: ES2RenderTarget/ES2Texture ctor tidak menyentuh GL
  (source menyatakan buffer dibuat handler, INFERENSI) — bila ctor
  ternyata memanggil GL, SetAltRenderTarget/BindShadowRenderTarget
  turun parsial/tidak.
- INFERENSI: panjang maksimum string BuildSource < 8193 (buffer
  creator) sehingga buffer GetCurSource 16 KB aman.
- Draft `gl2toes2-rest.cpp` di folder ini hanya mencakup case 1 +
  sebagian case 2 (state murni, lighting, render-state, clear);
  case shader/render-target belum didraftkan — pola queue/fake
  vtable di draft adalah fondasi yang sama.
