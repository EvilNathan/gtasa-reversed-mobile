# Batch36 — Audio/Weapons/Vehicle/Ped sisa (HOST, ADB offline)

HEAD 17e5cb5, verified 14.098/18.265. Data:
`~/workspace/gtasa-results/2026-12-19-58cd5be/` + rerun
batch34. Disasm lib asli samptest arm64 sha256 ab39a4ce
(baca saja). Tidak commit/push/file bersama/TARGET.md.
Semua file diubah lolos kompilasi arm64
`aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -c`.
Verified tidak naik tanpa rerun perangkat.

## Audit self-hijack sink (TERAMATI, undef arm64 ∩ kSinks)

Kompilasi ketujuh file slice, iris undefined symbol adapter
dengan nama sink tabelnya:

| file | undef ∩ sink | status |
|---|---|---|
| test_batch2_audioweap | _ZdlPv,_Znwm,acosf,atan2f,cosf,exp2f,memcpy,memmove,memset,powf,sinf,tanf | semua passthrough/nyata batch35; strcmp sudah tidak undef |
| test_batch3_audioweap | batch2 + asinf,snprintf,strlen | passthrough batch35; snprintf stub vsnprintf nyata |
| test_batch4_audioweap | batch3 + __cxa_guard_acquire/release,strcat,strcmp | **belum difix sebelum batch36** |
| test_batch_audio | _ZdlPv,_Znwm,memcpy,memmove,memset,powf,snprintf,strcat,strlen | **belum difix sebelum batch36** |
| test_batch_wepentveh | — | bersih |
| test_ped_vehicle_audio | — | bersih; audio2 50/50, ped3 49/49, vehicle2 51/52 pass |
| test_wave14 | — | bersih (malloc/free/srand/guard undef tapi bukan sink) |

Restore global RO: save hanya mode0 di batch2/3/4 (saved
kosong mode1, Sides skip) — bersih. Satu-satunya global
rentang RO adalah vehSettings 0x74C928 (.rodata); mode1 lain
di .data RW. Tapi script batch2 "initialise kendaraan"
**menulis** vehSettings+411*0x24: crash RO + di luar tabel
231 entri, indeks benar model-400=11. Tulisan dihapus.

## Fix fixture

1. **test_batch4_audioweap.cpp** (29 case, semua fail
   gerbang `slot GOT data global` di 58cd5be; rerun batch34
   tidak mencakup grup batch4): port penuh cluster A
   batch35 — filter reloc JUMP_SLOT+GLOB_DAT di
   findGotSlots (RsGlobal ABS64+addend), __cxa_guard keluar
   kSinks (Meyers presetState/claimByName batch34 tadinya
   saling meniadakan dengan sink guard), passthrough
   libc/allocator di luar claim + di perekam dari
   GotPatch.old, nameEq/strCmpOwn/strLenOwn/strCatOwn,
   RecGuard sinkCore/virtStub/stub khusus. Sesudah port:
   strcmp/strcat tidak lagi undef adapter.
2. **test_batch_audio.cpp** (37 case: 7 pass/10 fail/12
   crash/8 timeout): passthrough malloc/free/_Znwm/_ZdlPv/
   _ZdaPv/strlen/strcat/powf, snprintf stub variadic
   vsnprintf nyata (hex32/strTag adapter tadinya kena stub
   preset untuk klaim yang me-list snprintf), RecGuard,
   nameEq, filter reloc. In-claim A_STRLEN/A_STRCAT kini
   strLenOwn/strCatOwn (tadinya std::strlen/strcat ke slot
   ter-patch = rekursi sinkCore tanpa RecGuard).
   BELUM TERBUKTI: 8 timeout service/thread
   (BankLoadingThread, MP3 Service, LoadTask::Load, OAL
   preloop/Unqueue/Obtain, GetBeatInfo) dan 12 crash —
   akar belum terlokalisasi; usulan batch34 hang-timeout
   §4.4.3 tetap berlaku (sink primitif tunggu / turunkan
   klaim ke cabang non-blocking), jangan panggil loop
   service sungguhan. Fail sisa yang terbaca: mp3_initialise
   slot GOT ZIP_FileCreate hilang satu sisi (require=0;
   INFERENSI rev direct-bl), oal_buffer ctor/dtor hash
   state beda @0, hw_init_listener asing, radio_* log beda,
   streaming_play CancelFade — perlu log rerun pasca-fix.
3. **test_batch_wepentveh.cpp** (rerun batch34: 2 pass,
   9 fail): want `AudioTerminate...(a=OBJ+408,vptr=VTBLn`
   mustahil karena rec_void1 mencetak vptr=- bila a!=obj
   (snap mencetak vptr=VTBLn sesudahnya) — want diperbaiki
   (juga RideAnimD1/CMatrixD1); inScreen CalcScreenCoors
   tidak di-log (isi out-param uninit caller: orig=pos
   reuse stack, rev=0); FxPrtMult stack ptr dinormalisasi
   STACK (asing gunshell); hash slot pointer break_write
   dinormalisasi ke tag target; want teargas
   RemoveProjectile diperbaiki (default tanpa ledakan
   kedua sisi); mat ScanThroughBlocks RWFRAME+32;
   script() kini mencetak konteks char pertama beda +
   konteks baris asing (firstFail terpotong loader).
   BELUM TERBUKTI: asing detonator dasar, beda vel burn @6
   — konteks baru melokalisasi di rerun.

## Fix source rev (bug nyata, disasm lib asli)

1. `Weapon.cpp` DoWeaponEffect: orig cmp #0x12 @0x706E9C —
   yang diam molotov(18), bukan teargas(17). Fixture
   ditambah script molotov + teargas Kill.
2. `WaterLevel.cpp` ScanThroughBlocks: orig
   `add x3, frame, #0x20` @0x6BB554 — matriks inline
   frame+0x20, rev tadinya deref pointer di sana.
3. `Vehicle.cpp` CanPedEnterCar: disasm 0x6A8CF0 —
   |upZ|<=0.1 dan tipe!=9 → false langsung; selain itu cek
   turn+move <=0.04. Rev tadinya return true langsung.
4. `Vehicle.cpp` rope: id = this+0x1D di semua pemakai
   (dtor/UpdateWinch/Get/Set/Query/PickUp/Release),
   RemoveWinch quirk this+0xD4F8 (@0x6B1414); height
   +0x330, picked entity +0x328, UpdateWinch
   pointZ = base + f310*trunc(height) − height*f30C.
   Rev tadinya id+1, offset 0x2E8/0x2F0, rumus tertukar.
   Ini menjelaskan GetRopeHeight orig=0 rev=5 dan Query
   orig=-1 rev=32767 (INFERENSI: FindRope id salah → slot
   rope lain).
5. `Vehicle.cpp` GetPlaneGuns/OrdnancePosition: dummy =
   *(mi+0x90)+0x9C (disasm 0x6B3644/0x6B3830), rev tadinya
   mi+0x6D8 langsung. Menjelaskan orig=2.3 (structure
   m_positions[13]) vs rev 0.25/0.

## Case bernama

- `b2_object_dtor_ctor` (batch2): fail gerbang GOT global
  saja di 58cd5be, belum pernah jalan badannya. Fix batch35
  membuka gerbangnya; tidak ada bukti bug badan. Rerun
  menentukan.
- `wa04_ctor_getters_free` (wave17, bukan file slice ini):
  fail CamDistComp orig=-1 rev=0, 1 failure/44 checks.
  Disasm 0x6DCB70: -1 hanya bila physicalB null dan
  physicalA ada; rev punya cabang persis itu. Jadi
  divergensi bukan di cabang null rev — INFERENSI seed/arg
  fixture wave17 (urutan a/b atau m_pPhysical seed beda
  sisi). Usulan pemilik wave17: split per-entry
  (ctor/getters/CamDistComp/Free terpisah) agar 12 simbol
  lain tidak tertahan 1 check.
- `gl2_light_model` (wave19, bukan file slice ini; file
  itu sedang diubah worker lain di tree): fail
  lighting_state rets diff@45 -1/4. Tidak disentuh;
  pemilik wave19 yang menilai.

## Vehicle/ped fail-crash terbesar (vehicle_wave14)

992 case: 256 pass/89 fail/641 crash/6 timeout; 412 simbol,
258 ever-pass, 154 never-pass (153 reversed + 1 verified):
crash-only 136, fail-only 16, crash+fail 2. Per class
never-pass: CVehicle 41, CBike 21, CAutomobile 20, CHeli
12, CBoat 10, CMonsterTruck/CTrailer/CQuadBike/CTrain 9,
CBmx 7, CPlane 7. Entry sudah per-simbol (split tidak
perlu); varian _v/_w/_x sudah ada, _x menyelamatkan 36.
Fail-only sesudah fix source di atas yang masih terbuka:
UpdateWheelMatrix, CBike/CBoat ProcessControlInputs,
IsVertexAffectedByWake, CHeli PreRender, ProcessBikeWheel,
DoHead/TailLightEffect (orig=0 rev=1 semua varian),
ProcessBoatControl, SetRopeHeightForHeli [glob] (mungkin
ikut beres oleh fix rope), CVehicle ctor [self] @1314
orig=50 rev=00 (byte seed TargetCoors.y tertahan —
INFERENSI fixture, header wave14 r19). Crash-only 136
didominasi ctor/dtor subclass + ProcessControl/Render
(clump/world/streaming hidup) — BELUM TERBUKTI per entry;
butuh checkpoint per tahap atau split orig-saja/rev-saja
di rerun, bukan tebakan fixture massal.

## Rerun yang diminta

Grup batch2, batch3, batch4, batch_audio, batch,
vehicle_wave14 (subset fail-only + _x crash-only bila
waktu), worldaudio wa04 sesudah split pemiliknya.
Prediksi TERAMATI mekanismenya: batch4 gerbang GOT lolos
lalu badan jalan; batch_audio log hex32/state tidak lagi
korup sink. Angka verified hanya dari rerun itu.
