# batch48 COREMATH+WORLD (frontier batch47)

Verified batch47: 15.184/18.265 (83,13%). Slice ini tidak
mengubah file bersama/ledger/RESULTS, tidak commit/push,
tidak akses perangkat. Semua TU diubah lolos syntax-check
NDK aarch64 (`-O2 -std=c++17 -fPIC -fsyntax-only`).

## Source (akar nyata)

- TERAMATI disasm `Streaming.cpp::InitImageList` 0x3913F8:
  `CdStreamOpen` menerima literal `TEXDB\GTA3.IMG` /
  `TEXDB\GTA_INT.IMG`, bukan buffer `ms_files[].m_name`.
- TERAMATI disasm `Interior.cpp::FurnishBedroom` blok kedua
  0x52EEF8..: infoDir 3,0,3,0 (rev lama 1,2,1,2).
- TERAMATI disasm `InteriorGroup_c::ArePathsLoaded`
  0x531434: corner bit1=y, bit2=x (rev lama terbalik).
- INFERENSI A/B `FileLoader.cpp::LoadObject/LoadTimeObject`:
  lodDistance adalah float pertama (numLod 2/3), extra
  sesudahnya; batch47 F3+0x38 orig 10.0 rev 20.0.
- TERAMATI disasm `Physical.cpp::ApplyCollision` ped branch
  0x4E57AC: dv=normal*impulse, speed=fmadd(dv,1/mass,speed)
  per komponen (residual 0x32C00000; rev lama eksak 0).

## Oracle batch3world

- `PlaceFurnitureSink` st0 dimask `&0xFF`: arg stack uint8
  flag, byte atas sampah caller AAPCS (banyak fail interior
  hanya beda st0).
- `ptrTag`: negatif kecil (-4) bukan `asing`.
- `hashNorm`: kata vtable fabrikasi yang 2 byte rendahnya
  ditimpa byteMap tetap dikenali (glass f6).
- `seedStream`: pool entries fab11->fab9, byteMap
  fab12->fab8 (fab11/fab12 dual-use colData/colSphere;
  model int16 entri menimpa byte pointer fab14 -> f11).
- `kStreamSinks`: `strcpySink` dicabut (orig PLT, rev
  inline; disasm AddImageToList 0x391648).
- Crash guard `sigsetjmp` per sisi di `script()` + fabDiff
  diagnostik (lane + offset kata beda) pada pesan fail.

## Oracle coremath batch2/3/4

- batch2: want `CEntity::ResolveReferences[sink]` dihapus
  (excluded simetris sejak batch44, want mustahil).
- batch2/3/4 handler `settrans` menulis identitas 3x3 +
  translate (matriks temp TestSphere).
- batch3/4: sink alloc `operator new` ret I->P (6+2);
  batch4 `Add*Model` ret I->P (7) + commonSeed preset
  fab5 (mi null -> crash Add2dEffect).
- batch3/4 spec out-vec: TransformVectors#m `VimV->pimV`,
  GetNearestCarDoor `ppVq->pppq` (isi pra-tulis sampah).
- batch4 loaders: sinkIds 161->160 (batch47 salah indeks;
  161=LoadLine tetap tidak dipatch, 160=LoadCollisionModelVer3
  kembali dipatch).
- batch3 loaders: virtPreset slot2/3 (AsAtomic/AsDamage)
  return fab5, bukan 1 (crash FindRelatedModelInfoCB).

## Wave23

- Crash guard per sisi di `trial()` wa01: crash jadi fail
  bernama trial+side+signal, trial berikutnya tetap jalan.

## BELUM TERBUKTI / sisa

- Akar crash batch3world place_*/kitchen/lounge dan wave23
  instance_delete/occluder belum terbukti; guard memberi
  nama sisi/signal/log terakhir pada rerun.
- batch2 init/renderer/misc/fallen, batch3 renderer/world/
  firerope, batch4 cam/camdw/camera/worldphys/player/
  firerope/render: crash/logdiff hilir seed belum berakar,
  tidak difix spekulatif.
- Kenaikan verified hanya dari rerun A/B perangkat +
  veto integrator. Grup rerun: batch2_coremath,
  batch3_coremath, batch4_coremath, batch3world, wave23.
