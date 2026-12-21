# Batch52 LIBRARY — dsp angle gains, alc_initconfig, nvos first-call, android JNI quirk, diagnostik png/mpg/zlib/globalctor

HEAD `ded8bd3`, verified 15395/18265, library sisa 448.
Input batch51: batch2 dsp FAIL 39c/11f (trio/alc/alsource/
nv/mpg123/png PASS), batch3 png FAIL 45c/13f, mpg123 FAIL
66c/3f, alc FAIL 53c/14f, nvos FAIL 67c/11f, jpeg TIMEOUT,
android FAIL 29c/4f, batch4 zlib_deflate FAIL 22c/8f,
globalctor FAIL 34c/4f (zlib_trees/alc/nv PASS).
Fix batch51 yang terbukti dari rerun: png batch2 PASS,
head gain dsp neg cocok 0.6028103. Host saja: tanpa
perangkat/commit/push, tanpa klaim kenaikan verified.
Tidak ada registrasi case/check baru.

## Fix source library

1. dsp ComputeAngleGains hwidth>0 (`L38AlEffects2.cpp`,
   orig 0x311b3c): TERAMATI dari disasm, model batch49
   (rotate semua sudut relatif -angle) salah arah.
   Orig hanya merotasi array chanAngles/chanMap bila
   |angle|+hwidth>pi (center=0, rotasi relatif angle,
   arah rotasi beda untuk angle positif/negatif);
   selain itu center=angle dan array apa adanya tanpa
   sort. factors[9] diindeks nilai chanMap, kandidat
   luar interval [center-hwidth,center+hwidth] di-blend
   f=c*(1-f)+f, termasuk kandidat wrap ujung array
   (elemen pertama wrap-prev, elemen terakhir wrap-next),
   dan output dibaca lewat chanMap device asli.
   Simulasi host formula baru: fixture neg batch51
   (angle=-2,hwidth=1,angles terurut [-pi/2,0,pi/2,
   3pi/4],map[2,0,1,3]) gains [0.6028103,0,1,
   0.7788279], cocok head/sum/sq orig; varian elev-gain
   batch49 memberi nilai sama model lama. BELUM
   TERBUKTI di perangkat, rerun batch2 menentukan.
2. alc alc_initconfig tulis ulang (`L32Alc.cpp`, orig
   0x2fdb94): TERAMATI disasm membuktikan dua inferensi
   batch51 salah — LogLevel TIDAK di-reset ke 1 bila
   ALSOFT_LOGLEVEL absen (hanya diset bila env ada dan
   (unsigned)strtol<=4; mutasi fixture 1^0x10=17 pada
   getenv pertama membuat gate >=3 orig aktif), dan
   Supported backends dicetak segera sesudah LOGFILE
   dengan gate >=3, bukan di akhir gate >=1.
   Urutan/logika kini mengikuti orig: LOGFILE
   fopen(env,"wat") + log gagal bila LogLevel!=0;
   Supported backends dari BackendList; config MOB
   id1 disable_cpu_exts (token koma, skip spasi awal,
   valid tepat sse/neon, invalid log >=2, tanpa ubah
   CPUCapFlags); FillCPUCaps log argumen tetap
   "",""," -none-" gate >=3; RTPrioLevel=0 dan
   CPUCapFlags=0; id2 rt_prio; id3 resampler urutan
   strcasecmp point/none/linear/cubic lalu numerik
   strtol 0..2; trap ALSOFT_TRAP_ERROR true/1 menyetel
   TrapALError+TrapAlcError dan melewati env/config
   per-jenis, selain itu ALSOFT_TRAP_AL_ERROR/id4 lalu
   ALSOFT_TRAP_ALC_ERROR/id5 (config menimpa bila ada);
   id27 reverb boost float dikalikan powf(10,v/20);
   id28 emulate_eax selalu diset (absen=0); drivers
   env/fallback id6 dengan reorder token "-nama"
   hapus dan token biasa pindah ke posisi terpilih,
   daftar diterminasi di posisi terpilih; backend init
   loop (probe(0) model rev sebagai init orig +8,
   berhenti init null atau Playback+Capture terisi,
   log Initialized/Added >=3, Failed >=2); loopback
   init guard probe; excludefx GetConfigValue(nullptr,
   "excludefx","") token case-sensitive ke byte array
   DisabledEffects[0..4] eaxreverb/reverb/echo/
   modulator/dedicated (bukan bitmask/strcasestr);
   InitEffect(DefaultEffect); default reverb env
   fallback config id7. Storage TrapAlcError internal
   ditambah (orig byte 0x8b4648). Helper MobConfigValue
   diperbaiki: g_mob_configGlobals pointer langsung ke
   entry stride16 {key,pad,value+8}, helper lama
   men-deref sekali lagi membaca {key,pad} sebagai
   alamat.
3. nvos OS_FileOpen/NvFOpen (`L39AndFileThread.cpp`
   orig 0x31b7cc, `L29NvFileLog.cpp` orig 0x31bbe4):
   TERAMATI disasm, kondisi panggilan pertama rev
   persis terbalik dan fix batch51 salah arah.
   Panggilan pertama NvFOpen(nullptr,name,false,true)
   hanya bila !userArea && name[0]=='/'; selain itu
   langsung NvFOpen(BasePath,path+prefixLen,userArea,
   true). Cabang relatif NvFOpen (path null, filename
   relatif) langsung fopen storage TANPA percobaan
   asset; asset attempt batch50 berasal dari panggilan
   kedua cabang path!=nullptr. Asset attempt relatif
   batch51 dihapus. Kasus kind0 Game/Read kini jalur
   orig: asset attempt lalu fopen
   "/storage/base/data/file.txt".
4. android thread_function JNI quirk
   (`L36AlConfigListener.cpp`, orig 0x31a3e8):
   TERAMATI disasm + firstFail batch51 CallVoidMethod
   mid orig A+1952 (nilai cAudioTrack seeded) vs rev
   A+2000 (mPlay). Orig memanggil CallVoidMethod
   (env,track,cAudioTrack,mPlay) — class menempati
   slot methodID, method asli vararg pertama. Quirk
   sama pause/play/write/stop/release; rev kini
   mereplikasi persis, tidak "diperbaiki".

## Fix fixture / diagnostik

5. alc fixture (`test_batch3_library.cpp`): seed init
   orig backend list+8 = rec_probeSilent. Tanpa ini
   loop init orig berhenti dan Playback/Capture orig
   kosong sedangkan probe rev mengisi keduanya.
   Snapshot disabled kini membaca byte array [0..4]
   kedua sisi. Preset getenv menambah slot
   ALSOFT_TRAP_AL_ERROR.
6. png direct diagnostik pra-klaim
   (`test_batch3_library.cpp`): batch51 direct7 orig
   malloc(86) vs rev free(asing) @11. INFERENSI free
   rev adalah read_buffer di akhir png_read_start_row
   sedangkan orig read_buffer null di titik itu; akar
   mengapa read_buffer rev nonnull sesudah begin
   BELUM TERBUKTI. directScript kini log png-pre
   readBuf/readBufSize/idatSize/idatReadSize dari
   pngPtr+0x490/0x498/0x280/0x4a0 sebelum klaim.
   Tanpa fix source png.
7. mpg123 diagnostik synth (`test_batch3_library.cpp`):
   do_layer1 rc orig183 vs rev314, diagnostik synth
   sebelum rc tampak cocok. TERAMATI disasm
   INT123_synth_1to1 ambang clip orig/rev sama persis
   32767/-32768, jadi beda rc jumlah clip ada di
   fraction/sum, bukan ambang. Baris synth kini
   menambah sat (sampel output di batas clip) dan
   dump fraction[2][32] (pointer mh+0xb7f0) sebelum
   baris rc. Tanpa fix source mpg123; akar fraction/
   sum BELUM TERBUKTI.
8. zlib snapshot dipecah (`test_batch4_library.cpp`):
   zSnap satu baris sangat panjang terpotong di
   firstFail batch51 deflate1 sebelum field beda dan
   sisi rev. Kini zSnapOut empat baris (pending/out/
   total/avail/adler/offset; bi/eob/matches/strstart/
   match/insH; heapLen/lmax/dyn/bl; heap/depth/lbuf/
   dbuf/window/head/prev), 18 call site. Diagnostik
   saja, tanpa fix source zlib.
9. globalctor chunk per segmen (`test_batch4_library.cpp`):
   chunk hash 64B kini per segmen 512B dengan offset
   `chunks@<base>=`, satu baris lama terpotong sebelum
   sisi rev (batch51 global ctor0 TheCamera). Ctor
   CCam di source game, di luar scope library;
   diagnostik lokalisasi saja.

## Belum difix

- png direct akar read_buffer pra-klaim, mpg123
  fraction/sum clip count, zlib field beda deflate,
  globalctor chunk Cams: diagnostik batch ini,
  rerun menentukan firstFail berikutnya.
- jpeg timeout batch51: tidak disentuh.
- Sisa failure di belakang firstFail tiap case
  (dsp/alc/nvos/android/png/mpg123/zlib/globalctor)
  belum terlihat; firstFail bukan satu-satunya.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Paling dekat: dsp neg (formula host cocok head/sum/sq
orig), alc batch3 (urutan log + backend init fixture),
nvos kind0 (jalur panggilan orig), android
thread_function (mid quirk). png/mpg123/zlib/
globalctor baru diagnostik. Tanpa klaim verified.

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only, source
`-Isource`: L38AlEffects2, L32Alc, L36AlConfigListener,
L39AndFileThread, L29NvFileLog exit 0. Test
`-Idevice-test/native -Isource`: test_batch3_library,
test_batch4_library exit 0. Source yang sama juga
lolos -Wall -Wextra -fsyntax-only tanpa output.
git diff --check file slice ini bersih. Simulasi
python formula ComputeAngleGains neg/elev-gain di
atas; bukan bukti perangkat.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md, TARGET.md) tidak disentuh; tidak
commit/push/ADB/APK; samptest hanya dibaca untuk
disasm. Dirty file slice paralel di tree bukan milik
slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
