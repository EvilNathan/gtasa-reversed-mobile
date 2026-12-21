# Batch57 ped proposal

## Frontier batch56
- TERAMATI: `ped_wave13` 493 case, 482 pass, 9 crash, 2 timeout;
  verified total 15.546/18.265 pada HEAD `6863ee5`.
- 11 case non-pass `_b` mode 13 dipindah ke varian `_c` mode 14:
  16, 17, 21, 22, 52, 53, 271, 272, 301, 312, 325.
- 9 case `_b` yang pass tetap mode 13, `_w344` tetap mode 11, dan
  8 case `_u` yang pass tetap mode 10. Total tetap 493.
- `cases.inc` tidak disentuh; regen oleh integrator.

## Triase dan seed mode 14

### 1. ProcessControl cop/emergency (271, 272) — timeout
- TERAMATI dari fixture mode 13 + source rev: recording task
  di-seed simple tetapi subtask-nya self-loop
  (`subBuf+0x10 = subBuf`), sedangkan
  `CTaskManager::GetSimplestTask` berjalan mengikuti
  `GetSubTask()` sampai null. Jalur ProcessControl yang mencapai
  `GetSimplestActiveTask`/`ManageTasks` karena itu tidak bisa
  berhenti; ini akar timeout yang terbukti secara mekanis.
- Mode 14: recording task dibuat terminal (parent dan subtask
  null, tetap simple), ped state dead eksplisit, event scanner
  tetap belum due. `ManageTasks` kemudian menghapus fake task
  lewat D0 recording (tanpa `free`) dan mengosongkan slot.
- BELUM TERBUKTI: downstream intelligence scan/task/physics/audio
  sesudah loop hilang masih discriminator perangkat.

### 2. Ctor civilian/cop/emergency (16, 17, 21, 22, 52, 53) — crash
Akar tunggal BELUM TERBUKTI; mode 14 menutup lane downstream yang
teramati belum di-seed/stale, semuanya INFERENSI:
- `CCheat::m_aCheatsActive` belum pernah di-seed; cabang cheat di
  `CPed` ctor (ped type >= 2) membaca byte `0x16` dari BSS basi.
  Glob baru seed 88 (size 0x6F) di-nolkan khusus mode 14.
- `aWeaponInfo` di-nolkan utuh, jadi lane model weapon bernilai
  0, bukan -1: `GiveWeapon` cop dapat masuk `AddWeaponModel(0)`.
  Mode 14 mengisi entry unarmed/nightstick/pistol (stride 0x70)
  dengan model/model2 -1 dan slot 0/1/2.
- Streaming entry model kecil dan keluarga cop belum semuanya
  loaded. `seedMode14Side` menandai model 0, 1, 2, 283..287
  loaded (status +0x10 = 1), bukan hanya 283.
- Lane model-info yang dibaca SetModelIndex/speech dibuat
  eksplisit: txd index, motion anim group, default ped type,
  ped stats index, hit col, audio ped type, first/last/next
  voice.
- Lane `RpSkin` diperbaiki ke layout nyata: `numBones` di +0x00
  (fixture lama menulis 8 di +0x30, lane platform maxWeights,
  sehingga `RpSkinGetNumBones` membaca 0), numUsedBones,
  usedBoneList, inverse matrices, maxWeights, bone
  indices/weights.
- Tidak ada bug source ped yang terbukti; source tidak diubah.

### 3. PreInstanceClump (301) — crash signal 6
- TERAMATI dari fixture: buffer streaming adalah `aux+0x2000`
  dengan ukuran 4096, alias palette/verts, dan stream write
  dapat menimpa ekor fixture aux (SArray/membership/decision/
  model fixture). Mode 14 memakai buffer statis khusus 128 KiB
  (alamat sama kedua sisi, di-nolkan per side/iter) dan
  `ms_streamingBufferSize = 0x20`.
- INFERENSI: offset plugin HAnim frame dan visibility
  atomic/frame belum di-seed (-1/0), sehingga tulis plugin
  mendarat di header objek. Glob baru seed 89
  (`RpHAnimAtomicGlobals`, offset frame 0xE0) dan seed 90
  (visibility atomic 0xB0, frame 0xF0), khusus mode 14.
  Nilai persis offset plugin di binary BELUM TERBUKTI; ini
  pilihan fixture yang konsisten kedua sisi.
- Geometry dibuat bentuk stream/construct: flags 0x35, satu
  texcoord set + lane prelit, material list kosong, mesh
  header nol, repEntry null, morph bounding sphere, lane
  atomic world/clump/pipeline/bounding sphere/visibility,
  frame HAnim/visibility, alpha clump 255, list light/camera
  tetap kosong dari mode 13.
- BELUM TERBUKTI: stream write/destroy/read dan plugin registry
  downstream masih discriminator perangkat.

### 4. RebuildCutscenePlayer (312) — crash
- INFERENSI: jalur force-construct memakai lane yang sama dengan
  di atas (plugin offset, skin, geometry) ditambah:
  - keyframe size interpolator `currentAnim+0x40/+0x44 = 0x30`
    (sebelumnya nol; hierarchy create membacanya),
  - txd-def refCount/parent/name dan dict
    texturesInDict/lInInstance kosong self-linked,
  - atomic/frame fat/ripped dalam bentuk plugin/list yang sama
    dengan atomic normal.
- BELUM TERBUKTI: geometry/skin/hierarchy/streaming/material
  destroy downstream masih discriminator perangkat.

### 5. ConstructTextures (325) — crash
- INFERENSI: lane texture/raster fixture dibuat eksplisit,
  termasuk `cFormat` di raster +0x2E (fixture lama menulis 4 di
  byte cType +0x2C), dict/name/mask/filter/refCount.
- Entry texture DB ditandai fully loaded (status 3 pada bitfield
  +0x0C) sehingga `GetRWTexture` mengembalikan instance tanpa
  jalur streaming.
- Dict/txd-def sama seperti cutscene.
- BELUM TERBUKTI: apakah `g_texCount` hasil harvest nama di
  perangkat memang terisi dan downstream copy/blend/add texture
  masih discriminator perangkat.

Catatan implementasi: glob seed 88..90 di-seed dan di-snapshot
hanya untuk mode >= 14, jadi case pass mode <= 13 tidak berubah.

## File diubah
- `device-test/native/tests/test_wave13.cpp`
- `device-test/proposals/batch57/ped.md`
- Tidak ada perubahan source ped: belum ada bug source nyata yang
  terbukti dari disasm/source.

## Verifikasi lokal
- Syntax-check NDK lolos:
  `~/Android/Sdk/ndk/26.2.11394342/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -fsyntax-only device-test/native/tests/test_wave13.cpp`
- Mekanis: 493 case unik, tepat 11 case `_c` mode 14
  (16, 17, 21, 22, 52, 53, 271, 272, 301, 312, 325), 9 case `_b`
  mode 13, `_w344` mode 11, 8 case `_u` mode 10, tidak ada
  duplikasi nama.
- Glob: 167 entri, snapshot aligned 0x13D00 dari budget 0x14000.
- Tidak run perangkat, tidak commit/push, tidak edit file
  bersama/ledger/docs/`cases.inc`.

## Risiko / rerun integrator
- Rerun A/B perangkat wajib: grup `ped_wave13` sesudah regen
  `cases.inc`, terutama 11 case `_c` mode 14. Jangan klaim
  verified dari slice ini.
- Regresi minimum: 9 case `_b` pass mode 13, `_w344` mode 11,
  8 case `_u` pass mode 10.
- Risiko utama: ctor downstream sesudah lane cheat/weapon/
  streaming/model ditutup (audio, intelligence/task alloc,
  SetModelIndex/AddAnimation), ProcessControl downstream
  sesudah self-loop diputus, serta RW stream/plugin/texture
  downstream untuk PreInstance/cutscene/ConstructTextures.
- Offset plugin HAnim 0xE0 dan visibility 0xB0/0xF0 adalah
  INFERENSI dari ukuran struct + urutan slot fixture;
  konsistensi kedua sisi yang penting, nilai persis di binary
  BELUM TERBUKTI.
