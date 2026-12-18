# 09 — Game/Other core misc + CdStream (worker 9/10)

Draft adapter: `09-core-misc-cdstream.cpp` (sebelah file ini). Belum
dikompilasi/dijalankan; integrator yang memasukkan ke
`device-test/native/tests/` + regenerasi `cases.inc`.

## Cakupan (dari ledger, status != verified, subsystem Game/Other)

61 baris ledger / 61 simbol unik, belum ada satu pun di daftar
`DT_TEST` existing (dicek terhadap semua `native/tests/*.cpp`):

- CKeyArray 5, CData 2, CMemoryMgr 4, CPools 3, CPopCycle 3,
  OALBase 3, OALSource 2 (C1+C2, alamat sama 0x33A0F0),
  CAudioEngine 2, CDummy 2, CEntryInfoNode 2,
  CPtrNodeSingleLink 2, CPtrNodeDoubleLink 2, CGarage 1,
  CGarages 1, CRoadBlocks 1, CStore<T,N> 9 (class kosong di
  ledger, demangled `CStore<...>::~CStore()`), CdStream/queue 17
  (13 yang dinamai tugas + Suspend/Resume/Open/Close yang masih
  satu TU `CdStreamOsw.cpp`).

Pola harness yang dipakai (framework.h + wave13/14): `c.pair()`
resolve orig/rev per mangled; global per sisi diakses
`c.orig<T*>(sym)` / `c.rev<T*>(sym)` (rev_ prefix, statik `_ZL*`
di-globalize build_apk.sh bila unik; preseden `_ZL*` sisi orig ada
di test_lib2.cpp); fake CPool di-install menggantikan pointer
global pool per sisi lalu di-restore; fork per case + timeout
loader melindungi crash/hang per case; `rand()` di-reseed per sisi.
Pointer hasil dinormalisasi jadi offset terhadap buffer fixture,
lane vptr di-mask (alamat beda antar-lib), return yang di source
ditandai leftover-register TIDAK dibandingkan.

## Klasifikasi ringkas

| Kelas | Jumlah | Isi |
|---|---|---|
| A/B langsung | 47 | queue 3, Suspend/Resume 2, CKeyArray 4 (selain Load), CData::Unload, CPools 3, pool new/delete 8, CMemoryMgr 4*, OALSource ctor 2, OALBase 3*, DoesAmbienceTrackOverrideRadio, CPopCycle 3, CGarage 1, CGarages 1, CRoadBlocks 1, CStore 8 bare-ret, CdStreamGetLastPosn, CdStreamGetStatus |
| Parsial | 13 | CKeyArray::Load, CData::Load, CAudioEngine::~CAudioEngine, CStore<CPedModelInfo,278>, CdStreamRead/Sync/RemoveImages/GetGTA3ImgSize/Open/Close/Init/InitThread/Shutdown |
| Tidak bisa langsung | 1 | CdStreamThread (loop tak pernah return) |

\* syarat: simbol statik `_ZL9gMainHeap`/`_ZL10gSmallHeap`
(CMemoryMgr) dan OS_MutexCreate yang berfungsi tanpa inisialisasi
platform (OALBase::Release jalur trashCan). Bila syarat gagal di
perangkat, turunkan ke parsial (jalur tanpa mutex/heap tetap
langsung) — draft sudah memisahkan check-nya supaya kegagalan
resolve tercatat, bukan crash diam-diam.

Case parsial di draft ditulis dalam `#if 0` dan TIDAK mendaftarkan
simbolnya di `DT_TEST`, supaya lulusnya tidak menaikkan ledger ke
`verified` sebelum integrator memutuskan buktinya cukup.

## Per kelompok

### Queue + CdStream murni — langsung
`AddToQueue(Queue*,int)` 0x38AD80, `GetFirstInQueue` 0x38AEA0,
`RemoveFirstInQueue` 0x38AEC4. `Queue` 0x18 (pMem+0, first+8,
last+0xC, size+0x10; CdStreamOsw.h). Fixture caller-allocated,
murni. Input: size 1/2/5/8, isi sampai wrap, kosong
(first==last -> -1, remove no-op), penuh-ke-overwrite (tidak ada
full-check, quirk TERAMATI), nilai negatif/INT_MIN. Bandingkan
pMem+first/last/size utuh. size=0 = div-by-zero kedua sisi,
dikecualikan.
`CdStreamSuspend/Resume` 0x38AF94/98 badan kosong: panggil kedua
sisi, tanpa state. Bukti lemah tapi direct.
`CdStreamGetLastPosn` 0x38AE04: seed statik `lastPosnRead`
(`_ZL12lastPosnRead`, nama dari CdStreamOsw.cpp) per sisi
0/-1/123456, bandingkan return. Restore sesudahnya.
`CdStreamGetStatus(cid)` 0x38ADA4: install `gpReadInfo`
(`_ZL10gpReadInfo`) per sisi menunjuk array `CdStreamReadInfo`
0x30 milik adapter (salinan per sisi karena error dibersihkan),
seed kombinasi loading/size/error -> 0xFF/0xFA/error/0 + error
ter-clear hanya di jalur error. cid di luar array tidak diuji
(tidak ada bounds check).

### CdStream ber-thread/file — parsial / tidak bisa
State TU: `gNumChannels _ZL12gNumChannels`, `gpReadInfo`,
`gChannelRequestQ _ZL16gChannelRequestQ`, `cdThread _ZL8cdThread`,
`gImgHandleArray _ZL15gImgHandleArray` (32 handle),
`lastPosnRead`, ekstern `gCdImageNames[32][64]`, `cdSemaphore`.
Semua nama statik dari CdStreamOsw.cpp; mangling `_ZL<len><name>`
perlu diverifikasi integrator dengan nm (BELUM TERBUKTI dari
binary di proposal ini).
- `CdStreamRead(cid,buf,posn,size)` 0x38ACB8 — parsial->langsung
  bersyarat semaphore. Jalur sibuk (size!=0 / loading) murni
  selain side-effect `lastPosnRead=size+posn` dan
  `hImgFile=gImgHandleArray[posn>>24]` yang terjadi SEBELUM cek
  (quirk) — seed handle array sentinel, bandingkan. Jalur sukses
  butuh `cdSemaphore` valid per sisi (`OS_SemaphoreCreate` orig/
  rev, install, restore) + queue ter-seed; bandingkan info
  (posn&0xFFFFFF, size, pBuffer ternormalisasi, sync=0, error=0),
  isi queue, lastPosnRead. posn>>24>=32 dan cid OOB dikecualikan
  (OOB read/write asli). Risiko: OS_SemaphorePost pada semaphore
  buatan sendiri aman; tanpa semaphore valid = crash.
- `CdStreamSync(cid)` 0x38AE10 — parsial. size==0: obtain/release
  mutex asli per sisi + loading=0, return error. size!=0: set
  sync=1 lalu Wait semaphore — pre-post semaphore sebelum panggil
  supaya Wait langsung kembali (semantik counting BELUM TERBUKTI;
  bila OS semaphore bukan counting, case ini hang -> timeout fork
  mencatat, bukan menggantung run). Jangan gabung case lain.
- `CdStreamRemoveImages` 0x38AEE8 — parsial, sama seperti Sync
  untuk N channel; return leftover-register TIDAK dibandingkan
  (source: BELUM TERBUKTI). error tidak dibersihkan (quirk) —
  itu yang dibandingkan.
- `GetGTA3ImgSize` 0x38AC00 — parsial. `OS_FileSize(handle[0])`;
  handle file asli butuh OS_FileOpen yang belum terinisialisasi
  di harness (preseden test_platform_world: OS_FileOpen belum
  terinisialisasi). Hanya jalur handle null yang mungkin diuji,
  dan itu pun perilaku OS_FileSize(nullptr) BELUM TERBUKTI —
  diag dulu, jangan klaim.
- `CdStreamOpen(name,bool)` 0x38AF9C / `CdStreamClose(image)`
  0x38B030 — parsial. Open penuh butuh file IMG + OS storage
  terinisialisasi: tidak bisa di harness sekarang. Jalur gagal
  (file tidak ada -> return 0, nama tak tertulis) bergantung
  OS_FileOpen tak terinisialisasi = risiko crash. Close jalur
  slot kosong -> false murni dari seed gImgHandleArray/gCdImageNames;
  slot terisi memanggil OS_FileClose(handle) — hanya aman dengan
  handle asli hasil Open. Slot 32 OOB-write quirk Open
  dikecualikan mutlak.
- `CdStreamInit(n)` 0x38AB1C / `CdStreamInitThread` 0x38A900 —
  parsial, case terpisah paling akhir. Membuat semaphore/mutex
  per channel, malloc queue+readInfo, meluncurkan thread asli
  `CdStreamThread` (OSTP_MAX) yang block di cdSemaphore. Yang
  bisa dibandingkan: gNumChannels, readInfo ter-nol (selain
  semaphore/mutex non-null ternormalisasi), queue
  first/last/size=n+1, nama+handle ter-nol. Return InitThread
  leftover truncated pointer: tidak dibandingkan eksak. Risiko:
  OS_ThreadLaunch tanpa inisialisasi platform bisa gagal/crash;
  thread orig+rev hidup bersamaan di child yang sama; jangan
  panggil dua kali (leak + thread ganda). n kecil (2) saja.
- `CdStreamThread(void*)` 0x38AA00 — TIDAK BISA langsung: loop
  `for(;;)` Wait semaphore, tidak pernah return; panggilan
  langsung = hang pasti. Satu-satunya jalur bukti adalah
  integrasi lewat Init + enqueue request error!=0 (melewati file
  IO) + post + poll size/loading dengan deadline — dan quirk
  thread mem-post `info.mutex` sebagai semaphore
  (OS_SemaphorePost pada handle mutex) bisa crash/korupsi.
  Rekomendasi: tetap `reversed`, alasan tercatat; jangan masukkan
  ke DT_TEST.
- `CdStreamShutdown` 0x38AC0C — parsial risiko tinggi. Hanya
  bermakna sesudah Init sukses per sisi (handle asli); seed
  handle palsu = OS_*Delete(palsu) crash. Thread masih block di
  semaphore yang dihapus -> crash/hang di child mungkin.
  Bandingkan hanya semaphore lane ter-null + mutex dangling
  non-null (quirk). Return leftover tidak dibandingkan. Case
  sendiri, urutan terakhir, terima hasil crash/timeout sebagai
  data triage, bukan blocker case lain (fork per case).

### CKeyArray 5 + CData 2 (Text.h layout 0x10)
`CKeyEntry` 0x10 (pData+0, TextHashKey+8), `CKeyArray`
(pBuffer+0, Count u32+8), `CData` (pBuffer+0, Count i32+8).
- `BinarySearch(hash,entries,lo,hi)` 0x66D18C langsung, self
  diabaikan: entries terurut hash, hit awal/tengah/akhir, miss
  bawah/atas/sela, kosong (0,-1), satu elemen, duplikat.
  Return ternormalisasi offset. Ekstrem int16 wrap
  (lo=mid+1 di 32767) membaca entries[(uint16)mid negatif]
  jauh OOB -> dikecualikan, dicatat parsial untuk quirk itu.
- `Update(base)` 0x66D0A0 langsung: pData offset kecil +
  base adapter; bandingkan pData-base (byte-add mentah, bukan
  skala GxtChar — quirk). Count=0 + pBuffer null aman.
- `Search(key,&found)` 0x66D0D0 langsung: hash dihitung adapter
  lewat orig `CKeyGen::GetUppercaseKey` (verified) untuk menyusun
  entries terurut; tiap sisi memanggil GetUppercaseKey-nya
  sendiri di dalam. Hit/miss, found byte selalu tertulis,
  return pData ternormalisasi. Count 40000 (>32768) aman diuji:
  hi terpotong int16 negatif, tidak deref, miss — quirk
  terverifikasi tanpa OOB. found=null fault: dikecualikan.
- `Unload` x2 0x66D070/0x66D278 langsung: pBuffer hasil
  new[] adapter per sisi (delete[] = libc yang sama), bandingkan
  {null,0}; pBuffer null + Count nonzero; double-Unload.
- `Load(size,file,&offset,flag)` x2 0x66CFAC/0x66D210 parsial:
  `CFileMgr::Read_old(file,...)` -> `OS_FileRead(handle)`; handle
  OSFile asli tidak bisa dibuat di harness (OS_FileOpen belum
  terinisialisasi). Jalur handle invalid: return selalu 1,
  Count=size>>3 (KeyArray) / size>>1 (CData), *offset+=size —
  itu bisa dibandingkan; isi buffer tidak (malloc/new tak
  terinisialisasi sesudah read gagal). Ukuran ganjil CData =
  overrun heap 1 byte asli: jangan diuji. Naik ke langsung hanya
  bila integrator menemukan cara membuat OSFile valid (mis. file
  di external files dir + inisialisasi OS layer) — di luar
  proposal ini.

### CPools 3 + pool operator new/delete 8 — langsung
CPool 0x20 (storage+0, flags+8 bit7=free+gen7, size+0x10,
freeIndex+0x14), pola FakePool wave13/14, install per sisi ke
`_ZN6CPools11ms_pPedPoolE` / `15ms_pVehiclePoolE` /
`14ms_pObjectPoolE` / `13ms_pDummyPoolE` /
`21ms_pEntryInfoNodePoolE` / `25ms_pPtrNodeSingleLinkPoolE` /
`25ms_pPtrNodeDoubleLinkPoolE`, restore sesudahnya.
- `GetPed/GetVehicle/GetObject(ref)` stride 0x9C8/0xC68/0x220:
  ref=index<<8|flag cocok -> offset slot; flag beda -> null;
  ref negatif -> null; index di luar size tapi di dalam array
  flags fixture (64) -> perilaku tanpa bounds check teramati
  aman. Bandingkan offset/null.
- new/delete CDummy (0x60), CEntryInfoNode (0x28),
  CPtrNodeSingleLink (0x10), CPtrNodeDoubleLink (0x18): scan
  dari freeIndex+1, wrap sekali, penuh -> nullptr + freeIndex=0,
  generation bump + wrap 0x7F->0, size arg diabaikan (beri size
  aneh 0/1/9999), delete set bit7 + rewind hint hanya bila
  mundur, delete slot sudah-free. Bandingkan offset hasil +
  flags + freeIndex. delete(nullptr) crash asli: dikecualikan.

### CMemoryMgr 4 — langsung bersyarat _ZL
`PushMemId/PopMemId/SetRestrictMemoryMove/GetLargestFreeBlock`
menulis statik `m_id`/`m_idStack` (0x44, count+0x40) dan lane
heap file-statik gMainHeap/gSmallHeap (CMemoryHeap 0x78;
restrict+0x68, id+0x70, largestFree ptr+0x58). Fixture: snapshot
+ seed in-place kedua heap + m_id/m_idStack per sisi, panggil,
bandingkan lane, restore snapshot (heap asli tidak boleh
tertinggal termodifikasi untuk case lain di child sama — walau
fork per case, orig/rev berbagi child). Push sampai 16, Pop
seimbang; push ke-17 menimpa m_count (quirk) deterministik tapi
di draft dibatasi 16 + dicatat; Pop underflow membaca
m_data[-1] (global tetangga) dikecualikan.
GetLargestFreeBlock: seed lane +0x58 menunjuk buffer adapter
berisi u32 dikenal per sisi -> return u32 itu. Heap tak
terinisialisasi asli memang fault di jalur ini (source header:
dead code) — seed fixture yang membuatnya teruji.

### OALSource ctor 2 + OALBase 3
OALSource 0x40 (vptr+0, refCount+8, sourceId+0xC, type+0x10,
oalBuffer+0x18, queuedBuffers OSArray+0x20, posOffset+0x30,
curVolume+0x34, curState+0x38, wasStopped+0x3C). C1/C2 buffer
pattern: bandingkan semua lane selain vptr (mask 8 byte; cek
vptr non-null), seed+bandingkan `livingCount`
(`_ZN7OALBase11livingCountE`) naik 1 per sisi. Padding
0x14/0x3D.. boleh tetap pattern kedua sisi.
OALBase D2 0x33AA64: --livingCount saja (+vptr reset ter-mask).
D0 0x33AA8C: self malloc per sisi, D2+operator delete; yang
teramati livingCount + tidak crash (memori bebas tak
dibandingkan). Preseden wave11-14 mengecualikan D0 untuk self
pool; di sini self malloc jadi aman.
Release 0x33A974: refCount 3->2 dan 0->0xFFFFFFFF tanpa mutex
(langsung tanpa syarat); 1->0 masuk trashCan
(`_ZN7OALBase8trashCanE` OSArray 0x10) di bawah trashMutex
(global `trashMutex`): buat mutex asli per sisi via
OS_MutexCreate orig/rev, install+restore, seed trashCan kosong
dan penuh (numEntries==numAlloced=4, array adapter) untuk jalur
growth newCap=4*(n+1)/3+3; bandingkan numAlloced/numEntries +
entry==self. Risiko: OS_MutexCreate tanpa inisialisasi platform
BELUM TERBUKTI; bila gagal/null, jalur trash turun parsial.

### CAudioEngine 2
`DoesAmbienceTrackOverrideRadio` 0x49BA10 langsung: baca byte
`AEAmbienceTrackManager.m_bOverrideRadio` (+0 global 0x38);
seed per sisi 0/1/0x7F, self buffer dummy (this tak disentuh),
restore byte. Return u8.
`~CAudioEngine` D2 0x49BB2C parsial: self 0x2F50; urutan vptr
reset di +0xB8/0x300/0x470/0x510/0x5A8/0x2D50/0x2EB0 +
CAESound D2 (verified) di +0xC8/0x310/0x480/0x520/0x5B8/0x2D60/
0x2EC0 + CAETwinLoopSoundEntity D2 (verified) +0x170/0x238.
Self ter-nol: kemungkinan aman, bandingkan buffer dengan lane
vptr ter-mask. Self pattern berbahaya (dtor sound membaca lane
pointer) — tidak diuji. Di draft masuk #if 0 sampai diag
zeroed-self lulus di perangkat.

### CPopCycle 3 — langsung
Statik di-seed per sisi (save/restore): `m_pCurrZoneInfo`
menunjuk ZoneInfoRaw adapter 0x11 (gangStrengths[10]+0,
dealer+0xA, zoneTypeByte+0xF, raceByte+0x10; pointer sama untuk
kedua sisi, read-only), `m_NumGangs_Peds` f32,
`m_nCurrentTimeIndex/OfWeek`, tabel `m_nPercTypeGroup`
[12][2][20][18] slice yang dipakai, `CCheat::m_aCheatsActive`
byte 0x33, `CPopulation::ms_nNumGang[10]`,
`m_TranslationArray` i32[99], `m_nNumPedsInGroup` i16,
`m_PedGroups` u16[group*21+k], `CurrentWorldZone`,
`CModelInfo::ms_modelInfoPtrs[model]` menunjuk buffer adapter
dengan race byte +0x6A (slot save/restore).
- PickGangToCreateMembersOf 0x5CA528: cheat off, strengths
  nol (return 0), dominan satu gang, seri, m_NumGangs_Peds
  kecil/besar; cheat on: srand(seed) sebelum tiap sisi, return
  7..14 dibandingkan eksak. m_NumGangs_Peds=0 -> div inf/nan:
  satu iterasi saja, hasil dibandingkan apa adanya (deterministik
  IEEE kedua sisi, tapi tandai risiko near-miss).
- IsPedInGroup(model,group) 0x5CB1C8: translation+groups
  ter-seed kecil, hit di kolom 0/1/2, miss, group kosong.
  groupIdx di luar 0..32 dikecualikan (OOB asli).
- IsPedAppropriateForCurrentZone(model) 0x5CB0B4: race byte
  0 (any), cocok, tak cocok; percTypeGroup nol semua -> false;
  satu grup aktif berisi model -> true.

### CGarage 1, CGarages 1, CRoadBlocks 1 — langsung
`CGarage::CountCarsWithCenterPointWithinGarage(entity)`
0x3D8184: self CGarage packed 0xF4 seed Base/Delta1/Delta2/
Ceiling/DeltaLength (offset header Garage.h); fake vehicle
pool stride 0xC68 ter-install per sisi; slot kendaraan posisi
via matrix ptr +0x18 null -> CVector +0x8, dan satu slot via
matrix buffer +0x30; di dalam/di luar/tepi kotak, slot free
diabaikan, arg entity = salah satu slot (dikecualikan dari
hitung) dan nullptr. Bandingkan count.
`CGarages::FindDoorHeightForMI(mi)` 0x3DA23C statik:
ms_modelInfoPtrs[mi]+0x30 -> colModel adapter, float +0x14 -
+0x8 - 0.1f; mi kecil dan besar (slot save/restore);
expectF32.
`CRoadBlocks::GetRoadBlockNodeInfo(Node,Width&,Vec&)` 0x3EDCA4:
ThePaths 0x4CA8, lane pNodes[72]+0x1008, pLinks[72]+0x1248,
pAdjacentLinks[72]+0x1B48 di-seed per sisi (slot region yang
dipakai saja, save/restore). Node stride 0x28
IndexAdjacentNodes i16+0x18; adjacent u16 region<<10|index;
link stride 0xE CoorsX/Y i16+0/+2, lanes byte+0xB (LanesTo
bit0-2, LanesFro bit3-5). Kasus: region link1/link2 null ->
false + out sentinel utuh; lanes seri -> Link2; link1 lebih
lebar; delta nol -> Normalise vektor nol (quirk kedua sisi
sama). Bandingkan bool + Width + Vec (expectF32/memNear).
Node region tak ter-load = deref null asli: dikecualikan.

### CStore 9
8 D2 bare-ret 4 byte (Atomic/DamageAtomic/LodAtomic/Time/
LodTime/Weapon/Clump/Vehicle): panggil dengan nullptr dan
buffer pattern, tidak deref, tanpa state — langsung, bukti
selemah Suspend/Resume. Jangan gabung dengan CPed.
`CStore<CPedModelInfo,278>` D2 0x45D144 parsial: buffer 0x8258
ter-nol, 278 elemen stride 0x78, m_count tak dibaca; bandingkan
buffer dengan lane vptr tiap elemen (+0x00) ter-mask, sisanya
tetap nol. Jalur delete m_pHitColModel (+0x60) butuh CColModel
heap asli yang dtor+operator delete-nya aman — belum dirancang,
jadi parsial. Di draft: case zeroed di #if 0? Tidak — zeroed
path cukup kuat untuk didaftarkan? Keputusan integrator;
draft menaruhnya di case terpisah TANPA mendaftarkan simbol,
supaya tidak otomatis verified.

## Urutan case & risiko hang/crash

1. Murni dulu: queue, keyarray/data (selain Load), pools,
   pool new/delete, CStore bare-ret, Suspend/Resume,
   GetLastPosn/GetStatus, DoesAmbience, FindDoorHeight.
2. Global-seed: CMemoryMgr, OAL ctor/D2/D0/Release-tanpa-trash,
   CPopCycle, CGarage, CRoadBlocks.
3. Bersyarat OS: Release-trash, CdStreamRead/Sync/RemoveImages
   (mutex/semaphore buatan), CAudioEngine D2 zeroed,
   CStore CPed zeroed, Load handle-invalid.
4. Terakhir, sendiri-sendiri: CdStreamInit/InitThread,
   CdStreamShutdown. CdStreamThread tidak didaftarkan.
Semua hang terkurung timeout fork loader; thread CdStream yang
terlanjur jalan hanya hidup di child case itu.

## Kebutuhan data/state (ringkas untuk integrator)

Tidak butuh aset game/IMG/GXT asli untuk 47 langsung. Butuh:
buffer fixture adapter saja + seed global per sisi seperti di
atas. Parsial Load/Open/GetGTA3ImgSize butuh OSFile valid =
inisialisasi OS layer + file nyata (di luar harness sekarang);
CdStream penuh butuh IMG + thread. Verifikasi nama statik
CdStream `_ZL*` dan `trashMutex`/`AEAmbienceTrackManager`/
`ThePaths`/`gCdImageNames`/`cdSemaphore` di kedua lib sebelum
integrasi (resolve gagal = check tercatat di draft).
