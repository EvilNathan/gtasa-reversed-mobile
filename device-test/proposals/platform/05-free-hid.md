# PLATFORM/INPUT kelompok 5/10 — fungsi bebas + CHID + CHIDKeyboard: proposal adapter A/B

Status: **DRAFT proposal** (retry; worker sebelumnya error 429).
Belum terintegrasi, belum di-build sebagai bagian harness, belum
dijalankan di perangkat. Tidak ada simbol yang boleh naik ke
`verified` dari dokumen ini; `verified` tetap wajib bukti A/B di
perangkat (device-test/README.md, AGENTS.md repo).

Draft kode: `05-free-hid.cpp` di folder yang sama — hanya untuk
30 fungsi klasifikasi *bisa-A/B-langsung* (9 case `DT_TEST`, grup
`platform`, nama case `free_*`, tercek tidak duplikat dengan adapter
existing + proposal platform lain). Cek yang sudah dilakukan atas
draft itu hanya `g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host
dengan struktur include disamakan lokasi integrasi
(`native/tests/` → `../framework.h`), lulus; itu bukan bukti
perilaku. Mangled name di draft tercek mesin: tepat 30 dari 55
baris ledger slice ini muncul di .cpp, 25 sisanya (15 parsial +
10 tidak-bisa) tidak.

## 1. Cakupan persis (TERAMATI dari ledger)

Filter `ledger/functions-arm64.csv`: `subsystem='Platform/Input'`,
`status!='verified'`, `class IN ('', 'CHID', 'CHIDKeyboard')`.
Hasilnya **55 fungsi**, semua berstatus `reversed`: fungsi bebas
37, `CHID` 14, `CHIDKeyboard` 4.

Catatan cakupan penting: slice ini **bukan** keluarga HID yang
membaca input sungguhan. Dari CHID hanya default virtuals stub +
destruktor; dari CHIDKeyboard hanya `InternalGetInputType`,
`DoDefaultMappings` kosong, dan destruktor. Override yang membaca
keyboard/gamepad (`InternalIsPressed` dsb.), ctor yang memuat
mapping dari disk, dan varian joystick/keyboard-PC berada di
kelas/subsystem lain. Fungsi bebasnya campuran sisa beberapa TU
(CarCtrlFree, CheatFree, PathFind, PhonesFree, MiscFree3,
Script*Free, Shopping, Osw) yang terklasifikasi Platform/Input.

## 2. Ringkasan hitungan

| Klasifikasi | Jumlah | Fungsi |
|---|---|---|
| Bisa-A/B-langsung | **30** | CHID 12 stub + D2 (13); CHIDKeyboard GetInputType/DoDefaultMappings/D2 (3); TestForThisAngle, IsCheatMenuOpen, BitfieldError, SwapEndianness\<CPathNode\>, SetOneAdjacentNodeForThisNode, PhonePutDownCB, ModifyStringLabelForControlSetting, CorrectAspect, IsVecIn2dAngledArea, IsVecIn3dAngledArea, GetStatFromChangingStatIndex, GetChangingStatIndex, IsValidModForVehicle, DoesLineSegmentIntersect (14) |
| Parsial | **15** | FindHeightForVerticalAngle, FindFlightHeight, DebugHelpSystem, HandleSlot×10, IsTeleportPointValid, LoadMissionScript |
| Tidak-bisa (isolated) | **10** | __cxx_global_array_dtor×3, CHID D0, CHIDKeyboard D0, MakeSureLinkExists, PhonePickUpCB, OS_ApplicationInitialize/Startup/Tick |
| Total | **55** | |

Definisi (konsisten device-test/README.md + proposal 10):

- **Bisa-A/B-langsung**: adapter draft jelas dengan pola existing
  (buffer ABI lokal identik, statik di-seed identik kedua sisi,
  save/restore), seluruh jalur aman teramati dari return/state
  yang di-compare.
- **Parsial**: hanya subset jalur (early-out/gate/dunia-kosong)
  yang bisa di-A/B-kan isolated. Jalur live di fungsi yang sama
  tetap tidak-bisa; mengkreditkan dari case parsial saja adalah
  keputusan integrator/koordinator, bukan klaim proposal ini.
- **Tidak-bisa**: tidak ada jalur aman yang teramati tanpa live
  game/OS/JNI state, atau simbolnya tidak bisa di-resolve per
  nama oleh harness (`dlsym` di loader.cpp), atau originalnya
  trap.

## 3. Tabel 55 fungsi

Alamat = `address_arm64` ledger, ukuran byte ledger.

### 3.1 Bisa-A/B-langsung (30) — ada di draft .cpp

| Fungsi | Alamat (ukuran) | Alasan + state yang di-seed |
|---|---|---|
| CHID::InternalCacheAnalogValues | 0x347328 (4) | Stub kosong; this tak di-deref. Buffer pola 0x40 + argumen 0/0xFFFFFFFF, compare no-write. |
| CHID::InternalDrawHelpIcon | 0x34732C (4) | Stub kosong; nama null/valid, mapping −1..999, float NaN/Inf. |
| CHID::InternalGetHelpSprite | 0x347330 (8) | Return nullptr; pos/size (dan null out) tak ditulis. |
| CHID::InternalIsReleasedPositive | 0x347338 (8) | Selalu false. |
| CHID::InternalIsReleasedNegative | 0x347340 (8) | Selalu false. |
| CHID::InternalIsPressedPositive | 0x347348 (8) | Selalu false. |
| CHID::InternalIsPressedNegative | 0x347350 (8) | Selalu false. |
| CHID::InternalMappingIsAnalog | 0x347358 (8) | Selalu false. |
| CHID::InternalGetMappingWeight | 0x347360 (8) | Selalu 1.0f (expectF32). |
| CHID::InternalFlushQueuedText | 0x347368 (4) | Stub kosong. |
| CHID::InternalRemoveQueuedText | 0x34736C (4) | Stub kosong. |
| CHID::InternalUpdate | 0x347370 (4) | Stub kosong. |
| CHID::~CHID (D2) | 0x347374 (4) | Bare ret (=default, CHID 0x8); buffer pola utuh. D0-nya trap, lihat §3.3. |
| CHIDKeyboard::InternalGetInputType | 0x3515C4 (8) | Return konstan 2 (HID_INPUT_TYPE_KEYBOARD). |
| CHIDKeyboard::~CHIDKeyboard (D2) | 0x3515CC (76) | Buffer 0x988; m_Mappings +0x08 (numAlloced +0x08, numEntries +0x0C, dataPtr +0x10 malloc per sisi/null), m_Sprite +0x18 mpTexture=null. Compare seluruh buffer, vptr +0x00 di-mask (alamat beda per sisi); dataPtr ter-free + dinol-kan teramati. |
| CHIDKeyboard::DoDefaultMappings | 0x35161C (4) | Kosong; buffer 0x988 no-write (vptr/dataPtr di-mask). |
| TestForThisAngle | 0x3B36D4 (904) | Murni atas 8 buffer CVector + skalar; callee tunggal CCollision::Test2DLineAgainst2DLine sisi masing-masing. 600 iterasi acak + degenerat, swap dua arah. |
| IsCheatMenuOpen | 0x3C1240 (8) | Selalu false di build ini. |
| BitfieldError | 0x3DB3D4 (4) | Kosong; buffer + nullptr. |
| SwapEndianness\<CPathNode\> | 0x3DB3D8 (4) | Kosong; buffer + nullptr. |
| SetOneAdjacentNodeForThisNode | 0x3E1110 (316) | ThePaths kedua sisi (save/restore 0x4CA8): pNodes +0x1008, pAdjacentNodes +0x1488, Dist +0x16C8, Flags +0x1908 menunjuk buffer lokal per sisi. CPathNode 0x28, Coors i16 +0x10, NumberAdjNodes nibble +0x20. Kasus dist 0→1, trunc, >255→255, interiorSlot 0/7. Yang di-compare buffer + count, bukan pointer ThePaths. |
| PhonePutDownCB | 0x3E36A0 (140) | Assoc 0x60 (blendAmount +0x30, blendDelta +0x34, bitsFlag +0x46), ped buffer (pedState +0x54C, flags u64 +0x584), Pads[2] kedua sisi (0x158/pad, DisablePlayerControls +0x110). Blend −1..1+NaN × state {1,19,0,54}; SetPedState(1) hanya store (Ped.cpp:2391). |
| ModifyStringLabelForControlSetting | 0x3E6E94 (88) | Murni string lokal: len<3, "_x"→"_L", tepi "_"/"___". |
| CorrectAspect | 0x3F891C (288) | Seed `windowSize[2]` + `RsGlobal` (0x50, maximumWidth +0x08/Height +0x0C) identik kedua sisi; OS_ScreenGetWidth/Height membaca windowSize sisi masing-masing (L40AndMainService.cpp:127). 6 ukuran × 50 iterasi, expectF32 per komponen. Ukuran 0 sengaja tidak diuji (div-0; lihat §6). |
| IsVecIn2dAngledArea | 0x409DD8 (412) | Murni + GetRadianAngleBetweenPoints per sisi; DbgFlag di-seed 0 kedua sisi agar DrawDebugAngledSquare tak dipanggil. Degenerat lenSq=0/depth=0 ikut. |
| IsVecIn3dAngledArea | 0x409F74 (52) | Gerbang z fmin/fmax + delegasi 2d di atas; tepi z inklusif. |
| GetStatFromChangingStatIndex | 0x42E418 (16) | Tabel 6 nilai; hanya indeks 0..5 (tanpa bounds check, OOB membaca .rodata yang beda antar sisi). |
| GetChangingStatIndex | 0x42E428 (216) | strcmp murni; termasuk "FAT" (case-sensitive), "", "fat ". |
| IsValidModForVehicle | 0x42EDCC (416) | Seed slot ms_modelInfoPtrs[1000]/[400] fake kedua sisi (save/restore 2 slot), flags u16 +0x2C mask 0x7D00, vehicle +0x32/+0x232/+0x247/+0x56E, wheelClass i8 +0x7F, upgrade i16[18] +0x65E; tabel ms_numWheelUpgrades[4]/ms_upgradeWheels[4][15] di-seed identik. Cabang 0x4400/0x0900/lainnya semua teramati dari return. |
| DoesLineSegmentIntersect | 0x432370 (116) | Murni fmaf; silang/sejajar/sentuh/titik/NaN/Inf + 1000 acak. |

### 3.2 Parsial (15)

| Fungsi | Alamat (ukuran) | Subset yang bisa | Yang tidak bisa / alasan |
|---|---|---|---|
| FindHeightForVerticalAngle | 0x3BD1A4 (332) | Dunia kosong: seed CWorld::ms_aSectors (0x38400, pola gpairOpt test_platform_world.cpp:10514) kosong kedua sisi + plane buffer (m_pMat +0x18 null/buffer, transform +0x08, moveSpeed +0x68) → ProcessLineOfSight miss → return false, *pHeight tak ditulis. | Jalur hit: butuh entitas building + col-model di sektor agar colPoint.m_vecPosition.z terisi; fixture sektor-entitas itu belum terbukti aman untuk LOS (ProcessLineOfSight sendiri masih reversed). |
| FindFlightHeight | 0x3BD2F0 (264) | Dunia kosong sama → kelima probe miss → return 0.0f. | Semua jalur hit termasuk quirk 100000 (probe ~6° kena) — alasan sama. |
| DebugHelpSystem | 0x3C3718 (620) | Jalur *tidak-tampil*: seed CHID::m_pInstance[currentInstanceIndex] kedua sisi ke objek fake bervtable (slot 6 InternalGetInputType return tipe pilihan) + MobileSettings::settings[3]/[9].value (+0x10, stride 0x28), lalu tag yang kondisinya tak terpenuhi untuk tiap tipe input → return tanpa write teramati (compare statik help/brief sebelum-sesudah). | Jalur tampil: TheText.Get (butuh data teks/GXT termuat), CHud::SetHelpMessage, CMessages::AddToPreviousBriefArray — state HUD/teks live. Tag tak dikenal juga jatuh ke tampil (quirk), jadi jangan jadikan case aman. |
| HandleSlotMelee | 0x3C486C (460) | Lihat §4.1 | idem |
| HandleSlotHandguns | 0x3C4A38 (232) | idem | idem |
| HandleSlotSubmachineGuns | 0x3C4B20 (232) | idem | idem |
| HandleSlotShotguns | 0x3C4C08 (232) | idem | idem |
| HandleSlotAssaultRifles | 0x3C4CF0 (188) | idem | idem |
| HandleSlotLongRifles | 0x3C4DAC (188) | idem | idem |
| HandleSlotThrow | 0x3C4E68 (292) | idem | idem |
| HandleSlotArtillery | 0x3C4F8C (280) | idem | idem |
| HandleSlotEquipment | 0x3C50A4 (352) | idem | idem |
| HandleSlotOther | 0x3C5204 (352) | idem | idem |
| IsTeleportPointValid | 0x3CCD20 (144) | Dunia kosong (ms_aSectors kosong kedua sisi): TestSphereAgainstWorld false → GetIsLineOfSightClear true → return true; variasikan start/end termasuk sama/NaN sejauh probe sektor kosong aman. | Cabang sphere kena / LOS terhalang: butuh entitas di sektor (fixture sama seperti FindHeight). |
| LoadMissionScript | 0x41A5BC (268) | Dua subset §4.2 | Jalur baca file + StartNewScript. |

### 3.3 Tidak-bisa isolated (10)

| Fungsi | Alamat (ukuran) | Alasan |
|---|---|---|
| __cxx_global_array_dtor | 0x2332A0 (4) | Simbol lokal TU, nama sama dengan banyak TU lain; tidak addressable per nama via dlsym (preseden test_wave13.cpp: "duplicate __cxx_global_array_dtor TU statics, not addressable by name"). Badan bare ret (Effect2dFree.cpp:42), tapi harness tak bisa menunjuk salinan yang ini. |
| __cxx_global_array_dtor | 0x233650 (4) | idem (salinan kedua, nama identik). |
| __cxx_global_array_dtor.10 | 0x233654 (4) | Simbol lokal; di rev ter-rename `__cxx_global_array_dtor.10.RadarFree` (defined.txt) sehingga pair per nama ledger gagal. Badannya destruktif: ~CSprite2d atas CRadar::RadarBlipSprites[64] global (RadarFree.cpp) — memanggilnya merusak sprite bersama. |
| CHID::~CHID (D0) | 0x347378 (4) | Bare `brk #1` trap di original (kelas abstrak, HID.h:38); D0 rev hasil compiler menghapus normal (quirk dicatat, tidak dipertahankan). Memanggil sisi orig = crash anak fork, sisi rev = operator delete: tidak ada perilaku bersama yang bisa di-compare. |
| CHIDKeyboard::~CHIDKeyboard (D0) | 0x351618 (4) | idem (HIDKeyboard.h:13). |
| MakeSureLinkExists | 0x3E1030 (224) | Satu-satunya state adalah `ConnectsToGiven[64][6]` file-static (PathFind.cpp:75, 0x990918). Di rev simbolnya `_ZL15ConnectsToGiven`, di original lokal tak ter-resolve dlsym → tak bisa di-seed/di-compare sisi orig; fungsi void tanpa return, jadi tak ada yang teramati selain no-crash. |
| PhonePickUpCB | 0x3E34D0 (464) | Tanpa guard: deref pCallBackPed (file-static phones, tak bisa di-seed sisi orig; null di fork segar → crash), BlendAnimation atas clump/anim live, CMessages::AddMessage per apMessages, statik bDisplayingPhoneMessage/pPhoneDisplayingMessages/PhoneEnableControlsTimer/bPickingUpPhone semuanya file-local. Bahkan subset apMessages semua null tetap crash di pCallBackPed. |
| OS_ApplicationInitialize | 0x70AD90 (76) | Callee tak terhindarkan OS_ServiceAppCommand("ForceGermanBuild","") = panggilan JNI ke Java service (L46WarMedia.cpp:514, env->CallBooleanMethod atas s_event_globalThiz); di harness fork tanpa JNI env/globalThiz rev, dan ForceGermanBuild (0xD2D634) tak terdefinisi di build rev (bind ke original, state bersama). argc≥2 juga OS_ScreenSetResolution. Return true saja tak membuktikan apa-apa. |
| OS_ApplicationStartup | 0x70ADDC (364) | mpg123_init + RsEventHandler(rsINITIALIZE/rsRWINITIALIZE) (RenderWare/render init), ControlsManager config, RenderQueue::Initialize + queue rqInit + Flush, OS_ThreadMakeCurrent. Itu boot aplikasi penuh, bukan isolated. |
| OS_ApplicationTick | 0x70AF48 (164) | mainThread file-static tak bisa di-seed sisi orig; cabang null meluncurkan thread MainGameFunc (game utuh) + busy-wait, cabang jalan tidur 5000 ms. Tidak ada subset teramati yang aman. |

## 4. Catatan jalur parsial

### 4.1 Sepuluh HandleSlot* — subset out-of-range saja

Badan bersama (CheatFree.cpp HandleSlot template, TERAMATI):
baca `CTouchInterface::m_pWidgets[151]` **tanpa null check**,
`CWidgetList::GetSelectedEntry(buffer[256])` mengembalikan
`m_nSelectedItem` (+0x120D8) dan strcpy nama item bila
selected != −1; bila `(uint32)selected >= N` return; selain itu
RequestModel(model,2) (+model2 khusus HandleSlotThrow entri 3),
LoadAllRequestedModels(false), FindPlayerPed(−1)->GiveWeapon.

Subset aman: seed `m_pWidgets` (0x5F0, pola gpairOpt existing)
kedua sisi, slot 151 menunjuk buffer widget per sisi
(≥0x120DC) dengan m_nSelectedItem = −1 (tanpa strcpy) dan
= N..255 dengan m_ItemData[selected].m_szItemName ter-seed
string pendek (strcpy ke buffer stack fungsi, tak teramati —
hanya membuktikan gate). Compare: widget buffer + m_pWidgets
utuh sesudahnya (tak ada write). Itu membuktikan gate
out-of-range per tabel N masing-masing (Melee 9, Handguns 3,
SMG 3, Shotguns 3, Assault 2, LongRifles 2, Throw 4, Artillery 4,
Equipment 6, Other 6), **bukan** isi tabel model/weapon/ammo —
isi tabel hanya teramati di jalur in-range yang butuh streaming
model senjata + ped pemain live (GiveWeapon). Jangan kreditkan
isi tabel dari subset ini. Input device sungguhan tidak
dibutuhkan; yang disentuh hanya field widget di memori (sentuhan
pengguna yang memilih entri adalah urusan UI di luar fungsi ini).

### 4.2 LoadMissionScript — dua subset tanpa file

Statik yang bisa di-seed kedua sisi (simbol ada di defined.txt):
`CTheScripts::NumberOfExclusiveMissionScripts` (i16),
`MultiScriptArray[200]`, `CGame::bMissionPackGame`,
`CTheScripts::ScriptSpace`, `bAlreadyRunningAMissionScript`.

1. Early return: NumberOfExclusiveMissionScripts ≥ 1 dan
   index < −3 → return sebelum apa pun. Compare statik di atas
   utuh.
2. Mission-pack: bMissionPackGame = 1 (dan index valid agar
   MultiScriptArray[index] aman dibaca, mis. exclusive=0,
   index=0) → CTimer::Suspend/Resume + CFileMgr::ChangeDir("\\")
   + SetDir("") lalu lewati blok file. Yang teramati: statik
   script utuh + state timer/filemgr kembali seperti semula
   (integrator wajib save/restore + compare state CTimer/CFileMgr
   yang disentuh Suspend/ChangeDir; BELUM TERBUKTI dari repo saja
   field persisnya).

Jalur utama tidak-bisa: OpenFile("data\\script\\mainV1.scm","rb"),
Seek ke offset MultiScriptArray, ReadBytes 0x1D88 ke
ScriptSpace+0x41EB0, WipeLocalVariableMemoryForMissionScript,
StartNewScript + ClearSkip. Itu butuh file game asli di path
yang dicari CFileMgr (cache /sdcard/GTASA read-only per README;
menyalin subset ke files dir aplikasi adalah keputusan
integrator, bukan proposal ini) plus state script live.
Index negatif lain / exclusive dengan index hasil 0xFFFF−index
besar membaca MultiScriptArray OOB — jangan diuji.

### 4.3 Dunia kosong untuk FindHeight/FindFlight/IsTeleport

Ketiganya bergantung sektor CWorld. Pola seeding sektor kosong
sudah ada (gpairOpt ms_aSectors 0x38400 di
test_platform_world.cpp), tetapi BELUM TERBUKTI dari repo saja
bahwa ProcessLineOfSight/TestSphereAgainstWorld/
GetIsLineOfSightClear atas sektor yang di-nol-kan adapter aman
di harness (repeat sector, ptr list, dan flag level bisa ikut
dibaca). Integrator: buktikan dulu satu probe dunia-kosong per
fungsi dalam case terpisah; bila crash, ketiganya turun ke
tidak-bisa. Jalur hit/terhalang butuh fixture entitas+col-model
di sektor yang sama untuk ketiganya — satu fixture, tiga fungsi,
tetap keputusan integrator.

### 4.4 DebugHelpSystem — seeding instance HID fake

GetInputType membaca m_pInstance[currentInstanceIndex] lalu
virtual slot 6. Fake yang dibutuhkan per sisi: objek 0x8 +
vtable array ≥7 slot dengan slot 6 = fungsi adapter yang
mengembalikan tipe dari field objek (atau tiga vtable konstan
0/1/2). Seed juga currentInstanceIndex dan slot instance lain
null, save/restore m_pInstance[4] + currentInstanceIndex +
settings[3]/[9].value. Matriks tidak-tampil: untuk tiap tipe
0/1/2 pilih tag yang gagal (mis. tipe 0 + HID_JOYPAD, tipe 1 +
TOUCH, tipe 2 + HID_JOYPAD, TOUCH_CLASSIC dengan layout=1,
TOUCH_ANALOG dengan steer=2, dst.) dan compare statik
CHud/CMessages yang ter-resolve sebelum-sesudah. Bukti ini hanya
membuktikan rantai strcasecmp + gerbang kondisi, bukan
penampilan teksnya.

## 5. Kebutuhan OS / input device / file — ringkasan

- **Input device fisik (gamepad/keyboard/sentuh): tidak ada**
  untuk seluruh slice ini, termasuk 30 yang langsung. Stub CHID
  tidak membaca OS_GamepadAxis/LIB_KeyboardIsDown/pointer;
  HandleSlot hanya membaca field widget; PhonePutDownCB hanya
  flag pad di memori. Kebutuhan device-input keluarga HID ada di
  override kelas lain (bukan slice ini).
- **OS state yang di-seed, bukan dibaca dari perangkat**:
  windowSize[2] + RsGlobal untuk CorrectAspect (ukuran panel
  asli tidak dibutuhkan dan tidak boleh diandalkan — nilai kedua
  sisi wajib identik). OS_Application* justru tidak-bisa karena
  butuh JNI/Java service + thread + render init sungguhan.
- **File/disk**: tidak ada di 30 langsung maupun subset parsial
  yang diusulkan. Satu-satunya jalur file adalah badan utama
  LoadMissionScript (`data\script\mainV1.scm`) dan jalur tampil
  DebugHelpSystem (data teks GXT) — keduanya di luar subset;
  cache game read-only, jangan dimodifikasi (README device-test).
- **State game yang di-seed kedua sisi** (seeding satu sisi =
  pola crash r8): ThePaths, Pads, RsGlobal, windowSize,
  DbgFlag, ms_modelInfoPtrs (2 slot), tabel wheel-upgrade;
  untuk parsial: ms_aSectors, m_pWidgets, m_pInstance +
  currentInstanceIndex, MobileSettings::settings,
  NumberOfExclusiveMissionScripts/MultiScriptArray/
  bMissionPackGame. Semua wajib save/restore (draft .cpp
  melakukannya via struct G + slot manual ms_modelInfoPtrs).
- **State yang tidak bisa di-seed per sisi**: file-static
  ConnectsToGiven + statik phones (lokal di original),
  ForceGermanBuild (tak terdefinisi di rev, bind original),
  mainThread OS. Inilah akar klasifikasi tidak-bisa untuk
  MakeSureLinkExists/PhonePickUpCB/OS_ApplicationTick.

## 6. Risiko dan hal BELUM TERBUKTI untuk integrator

1. Draft .cpp belum di-build toolchain harness (NDK arm64) dan
   belum dijalankan; hanya syntax-check host. ABI bool/float
   return stub, fake buffer D2, dan seeding ThePaths/Pads/
   windowSize mengikuti pola existing tetapi wajib dibuktikan
   run pertama. Pisahkan per case seperti draft (9 case); bila
   satu case crash, pecah per simbol sebelum mengkreditkan
   simbol lain di case yang sama (free_hid_base memuat 13 stub
   dalam satu case — pertimbangkan pecah bila ada kegagalan).
2. CorrectAspect dengan windowSize 0/negatif: original
   cast uint32 lalu bagi; hasil inf/NaN dan offset unsigned
   wrap bisa beda antar sisi karena OS_ScreenGetWidth rev
   mengembalikan unsigned sedangkan deklarasi Script10Free
   int32. Draft membatasi ukuran positif wajar; tepi itu temuan
   tersendiri.
3. ~CHIDKeyboard D2 dengan mpTexture non-null memanggil
   CSprite2d dtor → RwTextureDestroy atas tekstur asli; draft
   sengaja null. Jangan pakai pointer palsu untuk menaikkan
   cakupan.
4. GetStatFromChangingStatIndex OOB dan SetOneAdjacent dengan
   count/slot di luar buffer: UB/OOB di original, sengaja tidak
   diuji; jangan tambahkan demi cakupan.
5. Probe dunia-kosong §4.3 dan field CTimer/CFileMgr §4.2:
   BELUM TERBUKTI aman/teramati dari repo saja.
6. Case parsial mana pun yang lulus membuktikan subset jalurnya
   saja. Ledger hanya berubah lewat `ledger/status-overrides.csv`
   sesudah bukti perangkat nyata; proposal ini tidak mengubah
   ledger, kode reversed, atau file bersama apa pun.

## 7. Langkah integrasi yang diusulkan

1. Salin draft .cpp ke `device-test/native/tests/` sebagai file
   baru (mis. `test_platform5.cpp`); include `../framework.h`
   sudah sesuai lokasi itu.
2. Regenerasi `native/cases.inc` + `native/ledger.inc` dengan
   `device-test/tools/gen_includes.py` (jangan edit tangan).
3. Build APK test, jalankan filter grup `platform` / case
   `free_*` di perangkat; catat hasil per case.
4. Untuk parsial, tulis case terpisah per fungsi mengikuti §4
   (jangan gabung ke case langsung), nama case menunjukkan
   subset-nya (mis. `free_handleslot_gate`,
   `free_loadmission_early`), dan putuskan pengkreditan per
   fungsi secara eksplisit.
