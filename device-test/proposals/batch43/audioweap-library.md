# Batch43 — triase audioweap+library batch2/3/4 (dari hasil batch42)

HEAD 78365c3, verified 14.496/18.265. Hasil batch42:
batch2 1 pass/26 fail/2 crash (29 case, 90 simbol klaim),
batch3 0/32/20 + 1 timeout (53 case, 71 simbol),
batch4 0/25/9 (34 case, 48 simbol), batch_audio 24/37
(konteks: fixture audio batch1 sehat, yang sakit batch2/3/4).
Bukti lokal: jsonl batch42 + nm/readelf/disasm
`device-test/build/lib/arm64-v8a/libGTASA.so` (ab39a4ce,
bukan hash terkunci 12527bfd — rincian slot BELUM TERBUKTI
untuk build terkunci) + libdtrev.so build yang sama.
Tidak ada rerun perangkat di slice ini; semua fix di bawah
BELUM TERBUKTI sampai rerun. Compile-check: 5 TU test +
3 TU source dengan `aarch64-linux-android26-clang++ -O2
-std=c++17 -fPIC -c` lulus (source dengan `-Isource`).

## Cluster A — batch2 audioweap: setup gate, 22/22 case tak pernah jalan (TERAMATI)

Semua 22 case audioweap batch2 fail identik:
`batch2 real-run hilang
_ZN21CAEVehicleAudioEntity15StopAndClearEPP8CAESound`,
checks 7–12, failures tepat 3. Akar: tabel `kRealRun`
memuat 2 nama yang tidak ada di kedua DSO (audit nm
dynsym kedua lib):

1. `StopAndClear(CAESound**)` — inline di orig DAN rev
   (rev: helper anonim `StopAndClear(CAESound*&)` di
   AEVehicleAudioEntity.cpp), tanpa simbol.
2. `PlayTrainBrakeSoundEssff` — typo mangling; yang benar
   `Esff` (short,float,float; ledger 0x4899B8, ada di
   kedua DSO).

2 real-run hilang + 1 check `GOT patch sink+real-run` =
tepat 3 failure; `setup()` return false, skrip klaim tidak
pernah jalan. Fix fixture: hapus StopAndClear dari
kRealRun (mutateAt road-noise dipindah ke sink
`CAESound::StopSound` di dalam inline-nya), betulkan
mangling PlayTrainBrakeSound (kRealRun + mutateAt).

Audit tabel yang sama (relokasi GOT kedua DSO) menemukan
sink mati karena mangling salah di batch2/3/4 audioweap,
semuanya require=3 (longgar) jadi tidak menggagalkan
setup, tapi sink-nya tidak pernah ter-patch — callee jalan
asli tanpa log di kedua sisi:

- `CAETwinLoopSoundEntity::InitialiseEssshss` →
  `EsssP14CAEAudioEntityttss`, format x `piiiii`→`piiipiiii`.
- `PlayTwinLoopSoundE7CVectorffffh` → `...fffft` (uint16).
- `CVehicle::UsesSirenEv` non-const dihapus (hanya const
  `_ZNK...` ada, entri const sudah ada).
- batch2 saja: `CPed::GetPedTypeEv` dihapus (inline const
  di header, tanpa simbol); reenterAt dipindah ke
  `CanPedHoldConversation`.
- batch2 `logArgs` tanpa cap xi/fi<8 (batch3/4 sudah ada):
  format x >8 membaca `a.x[8+]` OOB. Diport cap-nya.

Plus fixture salah arg: `RequestPedConversation` itu
**static** (x0=ped1, x1=ped2; disasm 0x477614), skrip
lama `argThis(0); argObj(1,1); argObj(2,2)` menggeser ped
dan skrip null pasti crash di ped2+0x402; seedSlots juga
menyetel `s_bPedConversationHappening=1` yang memblokir
reserve. Fix: ped1=OBJ1, ped2=OBJ2, pedConv=0, voice
0x3FC beda (1 vs 2), reentransi di CanPedHoldConversation.

Estimasi: membuka 22 case / ±48 simbol untuk lapis
berikutnya; pass langsung BELUM TERBUKTI (skrip belum
pernah jalan sama sekali).

## Cluster B — batch4 audioweap: fix batch39 tidak sampai batch4 (TERAMATI)

12 case fail `rev=sink:strlen()=N` sebagai log pertama
yang beda (mp3_load_request, oal_set_data/zero/pause/
volume, request_player_conversation, static_set_audio_
buffer, process_aircraft, do_drive_by, do_fixed,
fire_fixed, pre_render_water) dan 3 case
`ret=THIS+0/<low32 beda>` (mp3_load_sound,
handle_swim_wake, copy_objects_cb). Akar sama persis
cluster batch39 yang sudah difix di batch2/3 tapi tidak
di batch4:

- `maybeMutate(const std::string&)` — temp string di titik
  panggil realStub memanggil strlen(mangled) lewat PLT
  ter-patch, ter-log hanya sisi rev. Fix: port versi
  batch2/3 (`const char*` + RecGuard + nameEq), termasuk
  call-site virt `.c_str()`.
- `invokeClaim` me-log low32 mentah return pointer. Fix:
  port versi batch2/3 (komponen int hanya tag asing/NULL);
  dua `g_want {"ret=THIS+0/1"}` menjadi `/0`.

Sisa batch4 audioweap: 8 state-hash saja (log sink sama
sampai `state=`), 2 log beda lain, crash hw_service /
sound_manager_service / object_c1/c2 / projectile_c1/c2
(signal 11). State-only dan crash belum dilokalisasi sisi
(orig/rev) — lapis berikut sesudah rerun, karena 15 dari
25 fail batch4 tertutup cluster ini dan firstFail lapis
berikut baru terbaca sesudahnya.

## Cluster C — batch3 audioweap: urutan sink rev vs orig (TERAMATI + disasm)

Semua case audioweap batch3/4 fail 3/3 skrip (c8/f3):
setup lulus, tiap skrip log beda. Sub-cluster terbukti:

1. **Volume aircraft dihitung sesudah stall/random/Play
   di rev, sebelum di orig** (5 case): player_prop +
   dummy_prop (`orig AudioLog10` vs `rev
   ResolveProbability(0.95)` @5), player_heli + ai_heli
   (`AudioLog10` vs `GetRandomNumberInRange(-0.1,0.1)`),
   seaplane (`AudioLog10` vs `CAESound::Initialise` —
   Play pertama rev jalan sebelum volume berikutnya
   dihitung). Disasm orig ProcessPlayerProp 0x49230C:
   AudioLog10 di 0x4925E4–0x4926C8, stall di 0x49272C,
   PlayAircraftSound di 0x492924. Fix rev
   AEVehicleAudioEntity.cpp: hoist front/rear/thrust/
   distant volume ke sebelum ProcessStall /
   damageRandom / Play pertama di ProcessPlayerProp,
   ProcessDummyProp, PlayHeliSounds (player+dummy heli),
   ProcessAIHeli, ProcessPlayerSeaPlane. Catatan jujur:
   di ProcessAIHeli `AudioLog10(heliVolume)` kini dihitung
   sekali untuk cabang underwater/bank12/plain; orig
   mungkin menghitung ulang per cabang (BELUM TERBUKTI) —
   yang diperbaiki urutannya terhadap random/Play.
2. State-hash saja: 13 case (speech_add_say, radio_*,
   stream_thread_main, veh_add_audio_event/just_got_in/
   player_jet/generic_jet, weapon_fire_sniper/projectile/
   update, object_damage, proc_add_objects). Log sink
   identik sampai state; akar belum dilokalisasi (state
   asli beda vs hash memuat padding/global bersama).
   Butuh diag per case sesudah rerun.
3. Log sink beda lain: 18 case, termasuk weapon_fire
   (orig GetWeaponSkill vs rev GetTaskUseGun @4),
   fire_m16 (GetPad vs FindPlayerPed @12), fire_car2
   (FindPlayerPed vs ReportCrime @3), take_photo
   (CalcScreenCoors arg beda), mp3_get_data_stream
   (orig snprintf Track_%03d vs rev virt0), hw_initialise
   (alListenerfv asing vs DSO), streaming_service +
   water_beach_toy (virt5 arg float beda: f00000041 vs
   f6b6e6973 — pola sama dua case, INFERENSI seed/preset
   virt), water_render (sinf vs cosf), break_render.
   Belum difix: butuh disasm per fungsi, bukan pola
   fixture bersama yang terbukti.
4. Crash signal 11: 17 case (veh_service,
   veh_process_vehicle, proj_add/update, weapon_fire_
   instant/from_car/instant_car/check_occupant/
   bullet_impact/damage_event, break_init, object_ctor_
   dummy/create/create_dummy/process_control/explode,
   proc_add_object) + timeout water_initialise. Belum
   dilokalisasi sisi crash; pola object/projectile juga
   crash di batch4 (object_c1/c2, projectile_c1/c2) —
   INFERENSI akar bersama seed CObject/CProjectile,
   BELUM TERBUKTI.

## Cluster D — library batch2/3/4 per case

Terbukti + difix:

- **case_batch2_nv** (c90/f11): `NvAPKInit lines log beda
  @7 orig=AAsset_getLength rev=AAsset_getRemainingLength`.
  Rev bug: `assetClamp` (L29NvFileLog.cpp) menyederhanakan
  formula jadi getLength+getRemaining; orig (disasm
  NvFRead 0x31C488, NvAPKRead 0x327640, NvAPKInit
  0x3273D4) memanggil getLength, getLength,
  getRemainingLength dengan avail=remaining−b+a. Fix
  assetClamp persis urutan itu (juga memperbaiki
  NvFRead/NvAPKRead). load_file sudah benar polanya.
- **case_batch2_alc** (c55/f2): `alcCaptureSamples log
  beda @4 orig=Funcs.Unlock rev=Funcs.CaptureSamples
  n=3` pada samples=8, avail=3. Rev bug: clamp ke avail
  lalu capture. Orig (disasm 0x2FF574): Lock dulu, tanpa
  cek buffer null, samples<0 atau avail<samples →
  ALC_INVALID_VALUE tanpa capture, return CaptureSamples
  adalah kode error, error disimpan sesudah Unlock. Fix
  rev alcCaptureSamples + tipe slot
  `BackendFuncs::CaptureSamples` void→ALCenum (L32Alc.h,
  hanya L32Alc.cpp yang include). Fixture: tambah
  panggilan samples=2 agar jalur capture tetap terlatih.
- **case_batch2_trio** (c25/f1): satu-satunya fail
  `trio tex glerror model hilang: NVLogError`, log kedua
  sisi sama. Fixture bug: preset `glError[1]`, padahal
  urutan idx recorder: glGetError discard idx0,
  glGenTextures menaikkan `g_cnt.gl`, glGetError cek
  akhir idx2. Fix preset ke `glError[2]=0x501`.
- **case_batch2_mpg123** (c52/f9): firstFail
  `buffered_fullread neg10 model hilang: buffered
  rc=-10`, log sama kedua sisi → kedua sisi rc sama dan
  bukan −10 (jalur rev: copy_from_chain 0 ≠ −10 →
  log_error + return −1). Fixture expectation salah;
  fix model ke `buffered rc=-1`. 8 failure lain di case
  ini belum terbaca (firstFail saja yang tercatat).
- **case_batch3_nvos** (c33/f3): ketiga failure adalah
  check patch `got NvFOpen`/`FindFromStorage`/`load_file`,
  skrip tidak jalan (`if (!ok) return`). Akar: ketiga
  callee internal — orig direct-bl tanpa slot GOT
  (TERAMATI relokasi ab39a4ce: tidak ada JUMP_SLOT nama
  itu di libGTASA, ada `rev_...` di libdtrev), jadi
  requireOrig=true mustahil. Audit semua patchSink
  batch2/3/4 library: hanya 3 ini yang mismatch.
  Fix: requireOrig=false + komentar asimetri eksplisit
  (perekam hanya sisi rev, orig jalan asli). Ini membuka
  skrip untuk lapis berikut; pass BELUM TERBUKTI —
  divergensi recorder-vs-real diperkirakan jadi
  firstFail berikutnya, perbaikan jujurnya real-run
  simetris + seed global NvFOpen/load_file, pekerjaan
  fixture besar terpisah.

Belum difix (akar belum terbukti, butuh lapis berikut):

- case_batch3_png (c43/f18): `malloc(n=85)` orig vs
  `malloc(n=84)` rev @8 saat begin_read setup. Selisih
  1 byte alokasi; belum dilokalisasi alokasi mana.
- case_batch3_mpg123 (c66/f2): snapshot mh-pre
  jsbound orig=0 rev=32 sesudah get_next_frame setup;
  hanya do_layer1/2 rev yang menulis jsbound, jadi
  INFERENSI rev get_next_frame/read_frame menulisnya
  atau handle rev tidak ternolkan — BELUM TERBUKTI.
- case_batch4_zlib_trees (c21/f4): flush state beda @3;
  case_batch4_globalctor (c34/f4): orig __cxa_atexit
  arrayDtorCamColVars vs rev ctor kind=0 @23.
- Crash library: batch2 dsp (sig11) + png (sig6),
  batch3 alc/jpeg/android (sig6), batch4 zlib_deflate
  (sig11), alc (sig6), nv (sig11). Sig6 = abort;
  belum dilokalisasi sisi/penyebab. case_batch2_alsource
  pass (5 simbol) — satu-satunya pass batch2/3/4.

## File yang diubah slice ini

- device-test/native/tests/test_batch2_audioweap.cpp
- device-test/native/tests/test_batch3_audioweap.cpp
- device-test/native/tests/test_batch4_audioweap.cpp
- device-test/native/tests/test_batch2_library.cpp
- device-test/native/tests/test_batch3_library.cpp
- source/game/Audio/AEVehicleAudioEntity.cpp (hoist volume)
- source/library/nv_libs/L29NvFileLog.cpp (assetClamp)
- source/library/openal/L32Alc.cpp + L32Alc.h
  (alcCaptureSamples)
- device-test/proposals/batch43/audioweap-library.md (ini)

Tidak commit/push, tidak ADB, tidak file bersama,
docs/TARGET.md tidak disentuh. Rerun yang disarankan:
batch2, batch3, batch4 apa adanya (regen cases.inc oleh
integrator), lalu triase firstFail lapis berikut:
state-only batch3/4, crash object/projectile/weapon,
nvos recorder-vs-real, png malloc 85/84.
