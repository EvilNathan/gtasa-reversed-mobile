# Batch37 openal/libalc — triase + fix host-side

HEAD 032e613, ADB offline, verified TIDAK naik dari kerja host.
Hasil acuan: `~/workspace/gtasa-results/2026-12-19-58cd5be/`
(libalc.partial, wave15al) + `2026-12-19-batch34/` (wave15al
rerun). Disasm orig READ-ONLY dari
`~/workspace/samptest/.../libGTASA.so` (llvm-objdump NDK 26).
Label: TERAMATI = jsonl/disasm/nm/source yang dibaca;
INFERENSI = deduksi; BELUM TERBUKTI = butuh rerun device.
Tidak commit/push; file bersama/TARGET/samptest tidak disentuh;
case non-alc test_wave19.cpp tidak disentuh.

File diubah (slice ini saja):
`device-test/native/tests/test_wave15_lib.cpp`,
`device-test/native/tests/test_wave19.cpp` (case alc1_* saja),
`source/library/openal/L32Alc.cpp`,
`tests/test_lib_l32_openal.cpp`, file ini.

## 1. wave15al 87 crash — sudah selesai batch34; sisa 2 fail render

TERAMATI: angka 87 crash adalah run 58cd5be. Rerun batch34
`wave15al.jsonl`: 87 pass / 2 fail / 0 crash. Akar 87 crash
adalah urutan BackendFuncs fixture lama (ResetPlayback di slot
salah, funcs[2]=nullptr saat alcCreateContext), sudah difix
batch34. Header test_wave15_lib.cpp yang masih mengklaim rev
alcLoopbackOpenDeviceSOFT selalu null sudah basi; dikoreksi.

Sisa 2 fail batch34: `w15_al_misc_render_0` PCM diff 35130 dan
`_0_w` (source stopped) diff 23130. TERAMATI 23130 = 0x5A5A,
pola prefill buffer fixture; 35130 = 23130 + 12000 (amplitudo
maks sine orig). INFERENSI kuat: rev tidak menulis buffer sama
sekali. Sebabnya TERAMATI dari source: output aluMixData rev
(L38) hanya menulis channel dengan `channelOffsets[chan] != -1`;
fixture fake ResetPlayback no-op membiarkan semua offset -1
(seed fixture), sedangkan reset loopback orig mengisi offset
dari FmtChans. Fix fixture: funcs[2] = rev
`loopback_reset_playback` asli (preset -1 + WFX order), bukan
fake. Fake device juga dialokasi pola al_calloc (penanda 0 +
padding 0x55) karena teardown DecRef kini al_free-walk (§3).
BELUM TERBUKTI: PCM playing sesudah offset terisi bisa masih
beda di mixer; rerun yang membuktikan.

## 2. alc1_mob_config crash 11 — fixture strcmp pointer int

Bukan global per sisi: TERAMATI nm libdtrev, referensi plain
`g_mob_configGlobals` rev undefined dan mengikat global orig
(revstor ter-rename `rev_g_mob_configGlobals`); tabel bersama
memang benar, layout entry fixture cocok disasm orig
(stride 0x10, key +0, value +8, MOB_Local_FindConfigValue
0x3159dc). Akar crash TERAMATI dari baca fixture: sweep
memanggil `expectStr(oGet(key,"DEF"), rGet(...))` untuk semua
key, termasuk key bernilai int (2=-42, 3, 4, 5, 7);
MOB_Local_GetConfigValue mengembalikan union value apa adanya,
jadi expectStr strcmp pointer sampah (mis. -42). Fix fixture:
bandingkan kesamaan pointer persis (tabel sama dua sisi, oracle
lebih kuat, aman untuk semua tipe value).

Bonus rev bug sekeluarga (TERAMATI offset): `MobConfigValue`
di L32Alc.cpp membaca `e[1]` (pad) sebagai nilai; nilai ada di
+8 = `e[2]`. Difix; jalur UpdateDeviceParams MOB override
(freq/auxsends/hrtf/bs2b) sebelumnya selalu membaca 0.

## 3. alc1_config_parse crash 6 + alc1_refcount_lock crash 11

config_parse: TERAMATI LogLevel orig .data = 1, LogFile orig
.bss null sampai alc_init jalan (parent tidak menjalankannya).
Baris malformed di kConf memanggil al_print (rev L36 juga
mengikat al_print orig, referensi plain), dan al_print orig
0x2f9044 melakukan fputs(buf, LogFile) + fflush(LogFile) tanpa
cek null -> abort signal 6 pada baris malformed pertama.
INFERENSI kuat ini akarnya (crash sebelum check tercatat).
Fix fixture: LogLevel=0 selama case (log bukan yang
dibandingkan), dipulihkan sesudah. LogLevel plain dibaca
kedua sisi. Struktur config rev vs orig cocok disasm
(ReadALConfig 0x302990, FreeALConfig 0x302ff0: CfgBlock
stride 0x18, reset cfgBlocks/cfgCount sama).

refcount_lock: dua akar TERAMATI disasm ALCdevice_DecRef orig
0x2f9e74. (a) Ref->0 memanggil backend close tanpa cek null:
Type==Capture(1) -> Funcs[6] CloseCapture, selain itu
Funcs[1] ClosePlayback (0x2f9f18-0x2f9f40). Fixture lama
Funcs null -> crash signal 11; rev lama melewatkan panggilan
ini sama sekali. (b) Ekor DecRef orig 0x2fa2a8 adalah al_free:
mundur melewati padding 0x55 lalu free basis alokasi; device
calloc polos fixture akan di-free dari alamat salah.
Fix rev (L32Alc.cpp): DecRef memanggil CloseCapture/
ClosePlayback sesuai Type sebelum DefaultSlot destroy (urutan
orig), free via poison-walk; AllocDevice kini al_calloc
pattern (penanda 0 + 0x55) dan jalur error alcCaptureOpenDevice
memakai free yang sama. Fix terkait TERAMATI disasm
alcCloseDevice orig 0x2feab0: hanya StopPlayback bila Flags
bit31 running, ClosePlayback sekali lewat DecRef; rev lama
memanggil ClosePlayback eksplisit di alcCloseDevice sehingga
sesudah fix DecRef akan double-close — diganti pola orig
(ref accounting rev Verify+owner DecRef x2 dipertahankan).
Fix fixture: mkDev poison-alloc + Funcs pencatat per sisi,
assert jumlah ClosePlayback sama dua sisi + varian
Type=Capture membuktikan CloseCapture 1x dua sisi.
Catatan integrator: fixture lain (di luar slice) yang
DecRef/close device fabrikasi tanpa Funcs/al_calloc akan
crash sama seperti orig; itu perilaku asli, bukan regresi.

## 4. alc1_channel_order_reset fail 28 — preset -1 rev kurang

TERAMATI disasm orig SetDefaultWFXChannelOrder 0x2f9bf0 dan
SetDefaultChannelOrder 0x2f9cf0: keduanya preset SEMUA 9
ChannelOffsets ke -1 dulu (stp x10,x10), baru slot format
diisi. Rev WFX hanya preset [8] (komentar lama "diasumsikan
caller" salah), rev Order hanya 5 slot bernama. Fixture seed
0xDEAD0000+i membuktikan: first diff @0 orig=ff rev=00.
Fix rev: kedua fungsi loop preset 9x -1. Reset playback
(null/loopback/android) sudah preset penuh, tidak diubah.

## 5. libalc macet — audit statis sisa case

AppendList terminator batch36 + expectDevList bounded 65536
sudah menutup titik macet yang terbukti. Audit case libalc
yang belum jalan (append, null_probe, backend_tables,
pause_opensles, opensl_close, hrtf, reverb_mix, null_proc):
semua loop fixture/source terbatas (sweep key/format tetap,
HRTF/reverb iterasi tetap, NullProc killNow=1 langsung
return, vtable OpenSL palsu tanpa thread). Titik rawan yang
diperiksa khusus:
- alc1_null_probe_list: rev alc_null_probe menulis global
  L37PlaybackDeviceList (salah, fail yang memang diperkirakan
  fixture), lalu alcGetString rev ProbePlayback ->
  alc_initconfig (BackendList kosong, GetConfigValue tanpa
  cfgBlocks aman) -> daftar null -> expectDevList fail
  eksplisit, bukan macet. INFERENSI dari baca source.
- Spinlock UIntMapDeinit rev + lock map inline orig: map
  fixture nol, lock bebas; tidak ada penahan lock antar sisi.
- LockDefault: mutex fixture default non-recursive dua sisi;
  trylock gagal saat terkunci, tidak ada jalur tunggu.
Tidak ada hardening tambahan yang terbukti perlu; menambah
cap/timeout tanpa bukti titik macet hanya mengaburkan oracle.
BELUM TERBUKTI sampai rerun libalc utuh jalan melewati append.

## Cek (TERAMATI)

- `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only -Isource` bersih: test_wave15_lib.cpp,
  test_wave19.cpp, L32Alc.cpp.
- Host `cmake --build build-host --target
  test_lib_l32_openal` + run = `test_lib_l32_openal OK`
  (assert baru: preset 9 offset kedua fungsi, DecRef
  ClosePlayback tepat 1x lewat alcCloseDevice).
- APK/gen_includes tidak dijalankan (integrator).

## Urutan rerun yang diusulkan

1. `libalc` utuh satu run: membuktikan config/mob/refcount/
   channel fix + append terminator batch36 + 35 simbol yang
   belum jalan. null_probe_list diperkirakan tetap fail
   (global L37 salah) — itu temuan source terpisah.
2. `wave15al`: render_0/_0_w membuktikan reset asli fixture;
   bila PCM playing masih beda, itu divergensi mixer rev
   yang sebenarnya, bukan lagi fixture.
3. Bila config_parse masih crash: split diag per fase
   (Read/Load/query/free) — dugaan berikutnya fmemopen atau
   state cfgBlocks orig warisan parent.
