# Batch45 WORLD — rekursi memset recorder + nama seed salah mangling + pool quadtree + tri[1].s

HEAD `3d981ae`, verified 14.952/18.265. Host saja, tanpa
commit/push/ADB. Bukti: jsonl batch44
(`~/workspace/gtasa-results/2026-12-21-batch44/`) + disasm
orig `device-test/build/lib/arm64-v8a/libGTASA.so` +
audit dynsym/relokasi kedua ELF. Label TERAMATI /
INFERENSI / BELUM TERBUKTI.

## Akar crash cluster terbesar: handler memset rekursi (TERAMATI pola, INFERENSI mekanisme)

TERAMATI korelasi sempurna batch44: semua grup/case
dengan sink `memset` crash, grup tanpa memset tidak
crash di setup:
- batch4 grup1 streaming (sinks1 ada memset): 23/23 crash.
- batch4 grup5 clouds/coronas/mirrors/postfx (sinks5
  memset+sinf+cosf+atan2f+strncpy): 16 crash.
- batch3 grup0 Interior furnish (kInteriorSinks memset):
  23 crash. Grup2 group (tanpa memset): Exit/SetupHousePeds pass.
- batch2 clouds_init + get_bounding_box (memset): crash.
- batch4 grup3 shadows (memcpy saja): fail, bukan crash.
  Grup4 markers (sinf): fail. Grup2 IPL (tanpa memset):
  gate fail. Grup0 Interior batch4 (tanpa memset):
  FurnishShop/Aisles fail, Update/SetupPeds crash badan.

Mekanisme INFERENSI kuat: GOT memset libdtrev ter-patch
ke recorder; `seedAll` (di luar klaim) memanggil
`std::memset` → recInt luar-klaim → runHandler
`memset_` → `std::memset` lagi lewat PLT yang sama →
rekursi tak berujung → stack overflow sebelum klaim.
Handler libc lain kelas sama: strncpy/strcmp/strcpy/
strchr/strrchr/strcasecmp/strncasecmp/strncmp/memcpy
(memmove), plus `std::strcpy` di handler sprintf_,
`std::memcpy` di sscanf_/matattach/matctor/matcopy/
getipldef, `std::strchr/strlen` di loadline2 — semua
lewat slot yang mungkin ter-patch; di luar daftar
luar-klaim (strcpy_/memcpy_ di batch2/3) mereka diam-diam
return 0 tanpa efek.

Fix batch2/3/4/5_world: semua handler libc di atas jadi
loop manual (tidak menyentuh PLT libc); sprintf_/sscanf_
internal juga loop; daftar luar-klaim recInt ditambah
strcpy_ (+strlen_ baru, di bawah). Sisa pemanggilan libc
di TU test (seedAll memset, globIdx strcmp, seed strcpy,
recorder std::string) kini mendarat di handler manual
yang menjalankan semantik nyata.

`strlen` sink batch4/5 sebelumnya Handler::int_ (preset
7 di dalam klaim, 0 di luar klaim — merusak kode TU
pemakai strlen saat slot ter-patch): kini Handler::strlen_
nyata loop manual + masuk daftar luar-klaim.

Estimasi INFERENSI: cluster crash memset (~62 case
batch2/3/4) berubah jadi fail/pass yang bisa didiagnosis;
bukan jaminan pass (badan/seed hilir belum terlihat).

## Nama seed salah panjang mangling (TERAMATI)

Audit literal `_ZN...E` vs dynsym orig: 22 nama seed di
batch4_world + 7 di batch5_world salah panjang (mis.
`21ms_pStartRequestedList` vs asli
`22ms_pStartRequestedList`, `19ms_pEndRequestedList` vs
`20...`, `18ms_pStreamingBuffer` vs `19...`,
`11ms_pQuadTree` vs `12...`, PostEffects/Clouds/
3dMarkers/Shadows serupa). `globIdx` gagal → seed no-op
diam-diam; global tetap nol hasil seedAll. Contoh fatal:
`ms_pStartRequestedList`/`ms_pEndRequestedList` null →
CStreaming::ReInit disasm 0x39170C deref `[ptr]` ldrsh.
Semua nama benar ada di tabel gd (kecuali ms_pQuadTree/
ms_pPool/g_interiorMan batch5: tidak ada di gd mana pun,
tetap no-op, dicatat saja). Diperbaiki semua; plus
wave23 `13CAEAudioEntity`→`14...` dan platform_world
`9ms_dirName`→`10...`. Batch2/3_world bersih audit ini.

## Gate IPL strncasecmp: fallback GOT-by-value

TERAMATI batch44: `sink=strncasecmp found=0,0` 5 case,
padahal relokasi JUMP_SLOT ada di ELF APK yang sama
(md5 libdtrev APK = build dir; orig slot 0x843be0, rev
0x3dbff18), sink libc sebelumnya (strcasecmp/strchr/
strlen) lolos, dan scan yang sama menemukan sink
berindeks PLT lebih akhir di grup lain (rand orig idx
4187 > strncasecmp 3195; AddGotoPt rev idx 7599 >
6341). Akar scan gagal BELUM TERBUKTI.

Fix batch4_world findGotSlots: bila scan nama kosong
untuk nama libc polos, cari slot .got.plt yang nilainya
sama alamat dlsym(RTLD_DEFAULT, nama); setup memaksa
resolusi PLT strncasecmp dulu (rev RTLD_LAZY) agar slot
rev berisi alamat libc. Rerun membuktikan/tidak.

## wave23 sisa

- wa01_ipl crash 209ms (trial pertama): seedIpl AddItem
  mengalokasi node anak dari CQuadTreeNode::
  ms_pQuadTreeNodePool dan item list dari CPools::
  ms_pPtrNodeSingleLinkPool; keduanya tidak pernah
  di-seed (null) dan operator new orig/rev deref pool
  tanpa cek null (TERAMATI source QuadTree.cpp:160-167).
  Case wa01 lain nIpls=0 sehingga tidak kena. Fix:
  seed kedua pool per sisi di seedIpl (arena statik
  64 node quadtree + 256 ptrnode, flags 0x80, reset
  tiap seed). INFERENSI instance_delete (crash 208ms)
  mungkin ikut sembuh bila jalurnya menyentuh pool yang
  sama; BELUM TERBUKTI.
- render_links fail state @inst+0x40 (firstFree.m_pNext)
  orig=00 rev=18: badan rev RemoveLink/InsertLink/
  GetFirstFreeLink cocok disasm orig AddEntity 0x398CE4
  (unlink store0 → firstFree.next=store1=0x500018
  ternormalisasi, seperti rev). Orig 00 = store0/null,
  akar BELUM TERBUKTI. Diag ditambah: ret trial
  add-entity kini meng-encode indeks firstFree.m_pNext.
- occluder crash 2060ms: belum terlokalisasi sisi/tahap;
  seed viewMat identitas + RsGlobal 1920x1080 ada.
  Perlu diag sisi crash (framework, di luar slice).

## world_postfx ms_imf: badan rev salah (TERAMATI disasm)

Diff @89 = byte-1 tri[1].s. Rev menulis packed colour
0xFF00C800 ke tri[1].s (NaN); disasm orig
ImmediateModeFilterStuffInitialize 0x6D6AA0: store 64-bit
0x40000000 di +0x58 → tri[1].s=2.0f, t=0. Store packed
colour ada di quad[i].colour +0x9C/+0xB8/+0xD4/+0xF0.
Fix source/game/Renderer/PostEffects.cpp tri[1].s=2.0f.
Menjelaskan postfx_imf + w21_postfx_states (failures
1 dan 3; sisa diff states BELUM TERBUKTI).

## Belum difix (akar belum terbukti)

- batch3 place group (PlaceFurniture/Object/OnWall/
  InCorner, tanpa memset) crash; semua callee PLT
  ter-sink menurut audit, badan direct-bl SetTilesStatus
  dsb jalan asli dua sisi.
- batch4 grup0 InteriorGroup Update/SetupPeds crash,
  FurnishShop/Aisles fail log (GetFurniture x2=12 vs
  rev; rand/state hash beda).
- batch2 fail log/state campuran; w23_wa03 sprite/font/
  credits/postfx diff badan.

## Verifikasi host

Syntax-check hijau aarch64-linux-android26-clang++
-std=c++17: test_batch2/3/4/5_world.cpp, test_wave23.cpp,
test_platform_world.cpp (-Idevice-test/native),
source/game/Renderer/PostEffects.cpp (-Isource).
Verified tidak naik dari file ini; kenaikan hanya rerun
A/B perangkat + veto. Estimasi pool INFERENSI: ~62 case
crash memset jadi terdiagnosis, 5 case IPL lolos gate
bila fallback bekerja, wa01_ipl berhenti crash di seed,
2 case postfx ms_imf lolos lapis diff ini.
