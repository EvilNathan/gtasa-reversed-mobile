# Batch27: audit sisa kandidat ASan batch25 §3b + 3 lemah batch26

HEAD `95948c3`, host saja, source/test tidak diubah (0 deviasi asli
terbukti, jadi 0 fix), tidak commit, ledger/TARGET/samptest tidak
disentuh. Basis: `proposals/batch25/asan-full.md` §3b +
`asan-triage.tsv` + log `~/tmp-big/asan-logs-b25/fail-test_*.log`,
`proposals/batch26/ubsan-recover.md` (3 lemah) + log
`~/tmp-big/ubsan-logs-b26/raw-test_*.log`, dan reproduksi GNU ld
baru untuk lib_l41 (di bawah). Label TERAMATI / INFERENSI /
BELUM TERBUKTI. Verified tidak berubah.

Catatan bukti asli: disassembly dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
SHA-256 `ab39a4ce…073355` (build A/B perangkat), bukan hash
terkunci TARGET `12527bfd…` — sama seperti batch26. Alamat ledger
cocok di build ini; kesamaan instruksi di build terkunci INFERENSI.
TERAMATI: tidak ada diff source/test kandidat-kandidat ini antara
`828ef6c` (snapshot ASan batch25) dan HEAD `95948c3`.

## Vonis ringkas

| Kandidat | Temuan | Vonis | Fix? |
|---|---|---|---|
| test_rp_uv_anim | heap-UAF `RpUvAnim.cpp:178/209` | Artefak harness: double-destroy, refcount test kurang 1 | Tidak |
| test_lib_l35_openal | heap-UAF `L35AlHelpers.cpp:1001` | Artefak harness: ctx dipakai lagi sesudah teardown `Release…`; quirk laten asli sama | Tidak |
| test_lib_l41_os_android | stack-overflow READ 4B (GNU ld) | Artefak harness: callback test membaca `v[2]`, event asli 2 int | Tidak |
| test_handy | stack-overflow WRITE 8B `Handy.cpp:640` | **Quirk asli setia**: index −1 ditulis ke `materials[-1]` | Tidak |
| test_vehicle_recording | heap-overflow READ 4B `Record.cpp:384` | **Quirk asli setia**: waktu frame-berikut dibaca sebelum cek bounds | Tidak |
| test_xbox_tex | stack-overflow READ 4B `XboxTex.cpp:95` | Artefak harness: buffer test kekecilan untuk pitch-nya | Tidak |
| test_script10_free | global-overflow WRITE 8B `PedGroupIntelligence.h:44` | Artefak harness/link: stub test lebih kecil dari registrasi ASan TU asli | Tidak |
| test_text_free | global-overflow WRITE 1B `TextFree.cpp:106` | **Quirk asli setia**: NUL di indeks 256 buffer 256 | Tidak |
| test_rq_index_buffer | stack-overflow memcpy `RQIndexBuffer.cpp:182` | Artefak harness: `curCPUSize=31` atas buffer 30 byte | Tidak |
| test_task_simple_hold_entity | unknown-crash memcpy stub test | Artefak harness: stub menyalin 0x40 dari event 0x38 | Tidak |

0 bug reversed terbukti dari 10 kandidat; pola sama dengan batch26
(2 kandidat kuat = quirk asli). Sisa daftar §3b batch25 + 3 lemah
batch26 dengan ini tuntas diaudit.

## 1. test_rp_uv_anim — double-destroy karena interp manual tanpa AddRef

TERAMATI (log + source/test): blok ApplyUpdate membuat anim
`MakeAnim("apply",…)` refCount=1, lalu memasang interp hasil
`MakeInterp` langsung ke `mat.ext.interp[0]` — jalur manual ini
melewati `RpUVAnimAddRef` yang dilakukan `RpMaterialSetUVAnim`
(`RpUvAnim.cpp:558`). `g_destructCB(&mat)` (test:770) →
`UVAnimDestructor` → `DestroyAnimation`: `--refCount == 0` →
`FreeListFree(customData)` + `RtAnimAnimationDestroy` membebaskan
anim (log: freed di test:111 ← `RpUvAnim.cpp:212`). Test:771 lalu
memanggil `RpUVAnimDestroy(anim)` lagi → `CustomData(anim)` membaca
`anim->customData` (+0x20, READ 8B, 32 byte di dalam region 40 byte
yang sudah bebas).

Bukti asli TERAMATI: `RpUVAnimDestroy` 0x25E8B4 persis rev —
`ldr x8,[x19,#0x20]` customData, `ldr/sub/str w9,[x8,#0x40]`
refCount−−, nol → FreeListFree (vtable engine +0x270) lalu
`RtAnimAnimationDestroy`, tanpa guard apa pun. Destroy kedua atas
anim yang sudah bebas UAF di asli juga. Yang salah akuntansi
refcount harness (interp manual seharusnya AddRef dulu, atau test
tidak Destroy lagi sesudah destructor). Rekomendasi harness:
tandai known-ASan, atau perbaiki refcount fixture — keputusan
koordinator, tidak dikerjakan di sini.

## 2. test_lib_l35_openal — ctx dipakai sesudah Release (teardown)

TERAMATI: test:238 `alGenAuxiliaryEffectSlots(1,…)` mendaftarkan
slot ke `ActiveEffectSlots` (via `AddEffectSlotArray`); test:239
`ReleaseALAuxiliaryEffectSlots(ctx)` membebaskan slot (log: freed
`L35AlHelpers.cpp:401` ← test:239, region 8480 byte) tetapi tidak
mengosongkan `ActiveEffectSlots/ActiveEffectSlotCount` — test hanya
`ResetUIntMap(&ctx->EffectSlotMap)`. Test:305
`alDeferUpdatesSOFT()` mengiterasi `ActiveEffectSlots` dan
`slot->NeedsUpdate.exchange(0)` (offset 248) menulis ke slot yang
sudah bebas.

Bukti asli TERAMATI: `ReleaseALAuxiliaryEffectSlots` 0x2EE07C
hanya mengakses ctx+0x38 (array EffectSlotMap) dan ctx+0x40
(size): per entri value=nullptr, `EffectState->Destroy`,
FreeThunkEntry inlined, `memset(slot,0,0x2110)`, free. Tidak ada
akses field Active sama sekali — rev persis. INFERENSI: di asli
fungsi ini jalur teardown konteks (alcDestroyContext), sesudahnya
tidak ada panggilan al* sah atas ctx itu; test memakai ctx lagi
untuk Defer/Process. Menambah pembersihan Active di rev =
deviasi dari asli. Rekomendasi harness: reset
`ActiveEffectSlotCount=0` sesudah Release di fixture, atau
known-ASan.

## 3. test_lib_l41_os_android — callback test membaca int ketiga

Reproduksi baru TERAMATI (log GNU ld batch25 tidak tersimpan):
compile `tests/test_lib_l41_os_android.cpp` +
`source/library/os_android/L41AndSystemInput.cpp` dengan flag
batch25, link GNU ld (`--allow-multiple-definition
--unresolved-symbols=ignore-in-object-files`, tanpa `-fuse-ld=lld`)
→ stack-buffer-overflow READ 4B di lambda test:73, dipanggil dari
`LibEvent` (`L41AndSystemInput.cpp:61`) ← `AND_KeyboardEvent`
(:261) ← test:102; alamat tepat sesudah `ev` [64,72) di frame
`AND_KeyboardEvent`. Mekanisme lld menutupinya sama seperti
batch25 (undefined symbol `NVThreadGetCurrentJNIEnv`, rc 127).

Sebab TERAMATI: hook test membaca `v[0],v[1],v[2]` untuk semua
event (test:72-75), sedangkan event keyboard source hanya
`int ev[2] = {kk, ch}`. Bukti asli TERAMATI:
`AND_KeyboardEvent` 0x31DCFC menyimpan tepat dua int di stack —
`str w21,[sp,#8]` (kk), `str w8,[sp,#0xc]` (ch), lalu
`LIB_InputEvent(down?1:2, sp+8)`; kasus khusus keyCode 0x43
`str x8,[sp,#8]` = {0x29,0} 8 byte. Konsumen rev
`LIB_InputEvent` (`L43LibInputZip.cpp`) untuk keyboard hanya
membaca `key` di +0x00. Tidak ada int ketiga di asli maupun rev;
over-read murni callback harness. Rekomendasi harness: baca
`v[2]` hanya untuk tipe event yang payload-nya memang ≥3 int,
atau known-ASan. Catatan: temuan ini hanya muncul di GNU ld —
run ASan lld berikutnya tetap buta untuk test ini (mekanisme
batch25 §1), jadi suppression saja tidak cukup bila mau cakupan;
link GNU ld per test ini yang memberi bukti.

## 4. test_handy — materials[-1], quirk asli

TERAMATI: geometri fabrikasi test:479-491 punya 3 mesh,
mesh 0 dan 2 sama-sama `oldMat`, `materials[2]={oldMat,otherMat}`.
Mesh 0: index=0, `materials[0]=newMat`. Mesh 2: `oldMat` sudah
tidak ada di list → `_rpMaterialListFindMaterialIndex` = −1 →
`geometry->materials[-1] = newMat`, WRITE 8B tepat sebelum array
`materials` di stack test (log: underflow variabel `materials`).

Bukti asli TERAMATI: `RpGeometryReplaceOldMaterialWithNewMaterial`
0x6F5CDC loop per mesh; tiap mesh cocok memanggil FindMaterialIndex
(0x6F5D28, PLT 0x222e60), `RpMaterialDestroy` (0x6F5D38), lalu
`str x19,[x8,w22,sxtw #3]` (0x6F5D44) — index hasil find dipakai
apa adanya, **tanpa cek −1**, dan find diulang per mesh (bukan
sekali sebelum loop). Persis rev `Handy.cpp:627-644`. Dua mesh
bermaterial sama adalah keadaan lazim geometri nyata, jadi quirk
ini berpotensi terjangkau di permainan (INFERENSI; BELUM TERBUKTI
caller asli pernah memanggilnya atas geometri multi-mesh
sematerial — di asli tulisannya menimpa qword sebelum array
materials heap, tidak crash). Guard index≥0 / find-sekali =
deviasi perilaku. Tidak di-fix; known-ASan berlabel quirk-asli.

## 5. test_vehicle_recording — baca next-frame sebelum cek bounds, quirk asli

TERAMATI: 4 frame × 0x20 = region 128 byte; test:436-445
`PlaybackIndex[0]=0x60` (frame terakhir), `PlaybackRunningTime=
10000`, `SaveOrRetrieveDataForThisFrame()`. `current=buffer+0x60`,
`next=buffer+0x80` = tepat akhir region; cek pertama
`runningTime > FrameAt(next,0)->TimeInRecording` (`Record.cpp:384`)
membaca 4B sesudah region, sebelum cek `next >= buffer+size` yang
baru ada sesudah loop advance/step-back.

Bukti asli TERAMATI: 0x3EBDD8 `ldr s1,[x20,#0x20]!` — waktu frame
berikut dibaca (pre-index, x20=current+0x20) dan dibandingkan
`fcmp/b.le` sebelum bounds check mana pun; cmp bounds pertama
0x3EBE00 di dalam loop advance, cek akhir-buffer 0x3EBE80.
Urutan rev persis. Di permainan, PlaybackIndex menunjuk frame
terakhir adalah keadaan normal akhir recording (INFERENSI
terjangkau; alokasi data recording asli kemungkinan punya slack
sehingga tidak crash — BELUM TERBUKTI). Memindah cek bounds ke
depan mengubah perilaku (nilai sampah sesudah buffer ikut
menentukan jalur advance di asli). Tidak di-fix.

## 6. test_xbox_tex — buffer test kekecilan

TERAMATI: test:258-260 `uint32 wide[8]`, `DecodeDXTColorBlock(
solid, wide, pitch=2, false)`. Decoder selalu menulis blok 4×4:
indeks maksimum `3*pitch+3 = 9`, kapasitas 8 elemen — READ (OR)
4B di `wide[8]`, tepat sesudah array (log: overflow `wide`
[2352,2384)). Pitch 2 dengan lebar blok 4 memang tumpang-tindih
antarbaris; buffer yang cukup minimal 10 elemen. Source tidak
menentukan ukuran buffer (caller yang menentukan); loop 4×4
adalah definisi fungsi ini (komentar TERAMATI `XboxTex.cpp:82`
0x247A20). Artefak harness murni; perbaiki fixture jadi
`wide[16]` bila mau hijau — keputusan koordinator.

## 7. test_script10_free — redzone registrasi ASan menimpa stub tetangga

TERAMATI: write-nya sendiri sah — ctor `CPedTaskPair` di dalam
`ms_groups` (+408 dari 9472 byte) saat static init
`PedGroups.cpp:76`. Yang poisoned adalah shadow di alamat itu
karena registrasi global ASan yang tumpang-tindih: log menyebut
alamat yang sama sekaligus 0 byte sesudah `MissionCleanUp`
(604 byte, `TheScripts.cpp:368`), di dalam `UsedObjectArray`
(11060) dan `IntroRectangles` (7680).

Mekanisme TERAMATI: test mendefinisikan stub asm-labelled
(test:814-819) `ms_groups[9472]` (sama dengan asli) tetapi
`MissionCleanUp[64]`, `IntroRectangles[960]`,
`UsedObjectArray[1792]` — jauh lebih kecil dari definisi asli
(604 / 128×0x3C=7680 / 395×28=11060). Link memakai
`-Wl,--allow-multiple-definition` (CMakeLists.txt:1362, definisi
pertama menang = stub test), tetapi TU asli (`PedGroups.cpp`,
`TheScripts.cpp`) tetap tertarik archive untuk simbol lain,
sehingga registrasi ASan-nya mendaftarkan ukuran asli di alamat
stub yang kecil; redzone poison registrasi itu meluber ke stub
tetangga (`ms_groups`), dan static init asli yang menulis ke sana
kena global-buffer-overflow semu. Bukan bug source dan bukan
layout host: murni artefak stub+link+ASan. Perbaikan harness yang
benar: samakan ukuran stub_data dengan definisi asli (atau
known-ASan); mengubah source tidak relevan.

## 8. test_text_free — NUL indeks 256, quirk asli

TERAMATI: `GxtCharToAsciiForSaveLoad(big)` 299 char 'A': loop
berhenti di `i==255` → `i=256`, lalu `gxtSaveLoadStr[256]='\0'`
(`TextFree.cpp:106`) satu byte sesudah `char[256]` milik source
(log: 0 byte sesudah `gxtSaveLoadStr`, 32 byte sebelum
`gxtAsciiStr`). Test sendiri mengunci quirk ini
(`strlen==256`, `saveLong[256]=='\0'`), kontras
`GxtCharToAscii` yang berhenti di 254 → NUL di 255 di dalam buffer.

Bukti asli TERAMATI: 0x66D528 `cmp x8,#0xff` + `strb w15,[x13,x8]`
+ `b.lt` — menulis indeks 0..255, keluar dengan w14=256, lalu
`strb wzr,[x0,w14,sxtw]` (0x66D590) NUL di indeks 256. Persis rev,
termasuk beda batas dengan `GxtCharToAscii`. Input ≥256 char
adalah satu-satunya pemicu; BELUM TERBUKTI nama save asli pernah
sepanjang itu (INFERENSI tidak). Tidak di-fix.

## 9. test_rq_index_buffer — ukuran seed melebihi buffer seed

TERAMATI: `uint8 cpuData[30]` (test:202), lalu test:218-219
menyetel `curCPUBuffer=cpuData; curCPUSize=31` untuk menguji reuse
alokasi safe; `SetSafe` `memcpy(safe, cur, curSize=31)`
(`RQIndexBuffer.cpp:182`) membaca 1 byte sesudah `cpuData`
(log: READ 31 di offset 190, `cpuData` [160,190)). Source menyalin
persis `curCPUSize` yang dinyatakan caller; inkonsistensi
ukuran-vs-buffer ada di seed test. Artefak harness; fixture cukup
`cpuData[31]`/ukuran 30 — keputusan koordinator.

## 10. test_task_simple_hold_entity — stub menyalin 0x40 dari event 0x38

TERAMATI: `DropEntity` membangun `CEventSoundQuiet` di stack
`char event[0x38]` (`TaskSimpleHoldEntity.cpp:450`;
`VALIDATE_SIZE(CEventSoundQuiet, 0x38)` di EventSoundQuiet.h:139)
dan menyerahkannya ke `CEventGroup::Add`. Stub test
`StubEventGroupAdd` (test:209) `memcpy(g_eventCopy, event,
sizeof(g_eventCopy))` dengan `g_eventCopy[0x40]` (test:54) —
membaca 8 byte sesudah event (log: READ 64, `event` [160,216),
partially overflows). `CEventGroup::Add` asli tidak memcpy 64
byte dari event (clone lewat vtable — INFERENSI dari pola event;
yang TERAMATI cukup: ukuran event 0x38 dari DWARF/VALIDATE_SIZE
dan salinan stub 0x40). Artefak harness murni; stub cukup
menyalin 0x38.

## Kesimpulan batch27

- 10/10 kandidat terklasifikasi: 3 quirk asli setia (handy,
  vehicle_recording, text_free — bukti disasm), 7 artefak
  harness/link (rp_uv_anim, lib_l35, lib_l41, xbox_tex,
  script10_free, rq_index_buffer, task_simple_hold_entity).
- **0 bug reversed terbukti, 0 fix source** — tidak ada deviasi
  asli yang terbukti, sesuai syarat fix. Tidak ada uji subset
  yang perlu dijalankan karena tidak ada perubahan.
- Dengan ini seluruh daftar §3b batch25 (9 kandidat) + 3 lemah
  batch26 selesai diaudit: total 12, semuanya quirk-asli atau
  artefak harness. Nilai sanitizer tersisa tinggal suppression/
  known-issue berlabel per test di atas (rekomendasi harness per
  kandidat sudah dicatat; pengerjaannya keputusan koordinator),
  plus catatan lib_l41 yang hanya terlihat di link GNU ld.
