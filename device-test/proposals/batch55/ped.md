# Batch55 ped proposal

## Frontier batch54
- TERAMATI: `ped_wave13` 493 case, 473 pass, 0 fail, 20 crash, 0 timeout.
- 20 crash `_w` mode 11 dipindah ke varian `_a` mode 12: 9, 10, 16, 17, 18, 19, 21, 22, 26, 27, 52, 53, 244, 271, 272, 297, 301, 312, 313, 325.
- `_w344` tetap mode 11; 8 case `_u` pass tetap mode 10. Total tetap 493.
- `cases.inc` tidak disentuh; regen oleh integrator.

## Akar dan seed mode 12
Semua akar di bawah INFERENSI kuat dari source rev + fixture, BELUM TERBUKTI di perangkat.

1. Rebuild/ctor: SetFatStat, SetMuscleStat, TryClothes, RebuildPlayer, ctor civilian/cop/emergency.
   - Jalur `SetModelIndex -> UpdateRpHAnim -> RpHAnimHierarchyUpdateMatrices` memanggil callback `currentAnim+0x60`; lane fixture nol.
   - Mode 12 seed fake identity keyframe-apply callback dan pindah hierarchy matrices ke `objBuf+0x10000` agar 19 node tidak menimpa currentAnim/fdata.
2. Ctor audio: civilian/cop/emergency ctor.
   - Weapon audio initialise dapat mencapai `AEAudioHardware::LoadSoundBank` dengan rev `m_pBankLoader` null karena global ctor di-neuter.
   - Mode 12 tambah glob kecil `AEAudioHardware` seed 85, size `0x10`, byte `+1=1` effects-loading-disabled; seed/snapshot diskip untuk mode <12.
3. ProcessControl cop/emergency.
   - `CAEPedAudioEntity::Service` deref parent lane ped `+0x240` yang nol.
   - Mode 12 seed parent lanes `+0x240/+0x348/+0x530` ke buffer ped sendiri dan shirt-flap volume `+0x33C=-100.0f`.
4. Dtor civilian/cop.
   - `CTaskManager::Flush` menghapus recording task lane pada intelligence copy; `subBuf` bukan slot task pool.
   - Mode 12 null-kan task lanes `objBuf+0x2000+0x08..+0x58` khusus dtor, task manager m_pPed tetap `objBuf`.
5. CloneAtomic, PreInstanceClump, RebuildCutscenePlayer, ConstructTextures.
   - Seed bersama di atas dapat membuka jalur, tetapi downstream plugin registry/module globals, stream write/destroy/read, skin/hierarchy/geometry/texture creates masih discriminator BELUM TERBUKTI.

## File diubah
- `device-test/native/tests/test_wave13.cpp`
- `device-test/proposals/batch55/ped.md`
- Tidak ada perubahan `source/game/Peds/*`: belum ada bug source nyata yang terbukti.

## Verifikasi lokal
- `clang++ -O2 -std=c++17 -fPIC -fsyntax-only device-test/native/tests/test_wave13.cpp`: lolos.
- Mekanis: 493 case unik, 20 case mode 12 `_a`, `_w344` tetap mode 11.
- Glob: 161 entri, snapshot aligned `0x139F0` dari budget `0x14000`; array glob diperbesar 160 -> 176.
- Tidak run perangkat, tidak commit/push, tidak file bersama/lib/aset/TARGET.md.

## Risiko / rerun integrator
- Rerun A/B perangkat wajib untuk 20 case `_a`; jangan klaim verified dari slice ini.
- Regresi minimum: `_w344` mode 11 dan 8 case `_u` mode 10 yang pass.
- Risiko utama: ctor downstream setelah bank-loader/applyCB, ProcessControl intelligence/physics setelah audio parent, dtor audio/intelligence/physical setelah task lanes null, serta RW plugin/module/stream downstream untuk clone/preinstance/cutscene/construct.
