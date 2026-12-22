# Proposal batch67 — RENDERWARE

HEAD mulai: `a91f7cb`. Verified saat mulai: 16.079/18.265
(tidak dinaikkan worker; verified hanya dari A/B perangkat
oleh integrator).

Bukti batch66 (`device-test/proposals/batch66/renderware.md` +
`~/workspace/gtasa-results/2026-12-22-batch66/renderware.jsonl`):
27 pass / 16 fail / 7 crash / 1 timeout dari 51 case.
`rw2` 77/77, `rqtexdb` 39/39, `rwstuff_vis` 58/58 tuntas,
tidak disentuh. `test_batch5_renderware.cpp` tidak disentuh.

## File diubah

Adapter:

- `device-test/native/tests/test_batch_renderware.cpp`
- `device-test/native/tests/test_batch2_renderware.cpp`
- `device-test/native/tests/test_batch3_renderware.cpp`
- `device-test/native/tests/test_batch4_renderware.cpp`

Source (bug terbukti, lihat di bawah):

- `source/game/Renderer/TextureDatabaseRuntime.cpp`
- `source/game/Renderer/RQES2ShaderFree.cpp`

Cek syntax: `g++ -std=c++17 -fsyntax-only` keempat adapter +
kedua source lolos (warning offsetof lama di ES2Shader.h).
Bukan build APK/device.

## Akar per kelompok

### Batch4 snapx `f0@3:04/02` (barstate/texworld/plant/clump) — TERAMATI

`normBuf()` batch4 menganggap `[fabBase, fabBase+0x200000)`
fabrikasi, padahal array hanya `32*0x800=0x10000`. `g_vt`
(BSS sesudah `g_fab`, di-seed ke tiap `fab[i][0]`) masuk
rentang itu dan ter-encode indeks fabrikasi semu yang beda
antar sisi (byte 3 `04` orig / `02` rev). Rentang dipersempit
ke `kNumFab*kFabSize` seperti file lain; pointer luar array
jatuh ke kode DSO yang sama kedua sisi. Jangan perluas lagi.

### `brw4_texworld` GetPNGFilename — TERAMATI

Recorder kurang argumen `this` (member TextureDatabase):
`"tex.png"` ditulis ke objek db, buffer stack dilog sebagai
name (garbage orig / kosong rev). Recorder batch4+batch2
diperbaiki `(self, buf, name)`, buf stack dilog `stack`.

### FAULT log asimetris (emu_rq/chase_heap) — TERAMATI

Baris `FAULT script=... side=0/1` selalu beda antar sisi
walau fault identik. `side=` dihapus di keempat file;
`script()` tetap menggagalkan script bila ada baris `FAULT `.
Akar fault emu_rq/chase sendiri BELUM TERBUKTI; reset
`g_faultDepth/g_faultArmed` di awal tiap sisi script
ditambahkan (depth bocor membuat guard claim tidak
terpasang). Prediksi: minimal firstFail menamai fault yang
sama, bukan "log beda".

### Crash agregat ES2 (es2shader/es2texture) — TERAMATI

Vtable masuk `gd`: RELRO/read-only, `seedAll` menulis pola
dan `SavedGlobals` restore menulis balik di teardown di luar
guard -> crash agregat. Entri `_ZTV9ES2Shader`/
`_ZTV10ES2Texture` dihapus dari `gd` (setup count 2->1,
5->4; seed tidak bergantung indeks vtable). GOT vtable claim
tetap vtable asli tiap sisi.

### Crash agregat lain (brw2_texdb, brw2_misc, brw3_matfx, brw3_emu, brw3_texdb) — BELUM TERBUKTI, hardening

Guard script batch66 tidak menangkapnya, jadi crash di luar
`seedAll+fn(side)` (setup/teardown/korupsi heap). Dua
hardening adapter di keempat file, tanpa mengklaim akar:

1. Operator delete oportunistik: setup mem-patch slot
   `_ZdlPv`/`rev__ZdlPv` bila ada, tanpa syarat found.
   Dtor claim pada objek fabrikasi (mis.
   TextureDatabaseRuntime D0 di brw2_texdb) sebelumnya
   memanggil free nyata pada BSS fabrikasi = korupsi heap.
   `rec_OpDelete` ditambah batch2/3/4 (batch4 juga enum/
   nama sink `opDelete`); delete heap nyata tetap tanpa log.
2. Guard per item teardown/setup (`guardedVoid`):
   `SavedGlobals::save/restore` per global dan
   `GotPatch::restore` per patch. Fault satu item tidak
   membunuh case; item lain tetap direstore; fault dicatat
   ke stderr `b67crumb teardown fault ...` (bukan log A/B).
   Restore dilewati bila ukuran bytes tidak cocok.

### brw2_node FAULT addr=NULL — TERAMATI

`_rxOpenGLAllInOneAtomicInstanceVertexArray` 9 argumen,
adapter memanggil 8 (arg ke-9 register sampah). Sekarang
`vertexColor=nullptr, secondVertexColor=F12`. Seed diperbaiki:
`atomic->geometry` di `0x30`, `preLitLum=F11@0x40`,
`texCoords[0]=F7@0x48`, `texCoords[1]=F8@0x50`,
`vertexBuffer` nol, `vertexStride=48@instanceData+0x08`.

### brw2_plant snapx f6 — TERAMATI

`m_LocTriArray[0]` berisi `g_vt` (dari `zeroFab`), jadi
`CPlantLocTri::Release` menerima `tri=g_vt`. Seed menambah
`putFab(side,3,0,3)`; `m_pNextTri/m_pPrevTri` tetap nol.

### brw3_ba snapx g7@35 — diag, source BELUM diubah

Matriks paralel: elemen 8 orig `-0.125=-(voX/vwX)`, rev 0.
Belum terbukti orig menulis `[8]/[9]`, `[12]/[13]`, atau
keduanya. Recorder `emu_glMultMatrixf` sekarang melog 16
float penuh (hex) agar rerun menamai seluruh elemen.
`BaIntoGl.cpp` tidak diubah batch ini.

### brw3_native ret sampah — TERAMATI

Recorder `_rwStreamWriteVersionedChunkHeader` void padahal
claim memeriksa return; `RwStreamWrite`/`RwStreamWriteInt32`
void padahal return `RwStream*`. Recorder khusus header
mengembalikan `retInt`, StreamWrite/Int32 mengembalikan
stream.

### brw3_image / brw3_custom pointer heap low32 — TERAMATI

`png_set_IHDR` dan `RxLockedPipeAddFragment` melog pointer
heap sebagai low32 desimal (selisih alamat `0x20000` antar
sisi). Recorder khusus dengan `heapTag` (`asing`->`heap`),
argumen lain tetap dilog. Semantik tulis `*fragmentIndex`
tidak dikarang (belum terbukti dibaca claim).

### brw3_world ret 55/15 — TERAMATI

Seed resEntry `link.next=g_vt` (zeroFab), `link.prev=null`:
AtomicNode menulis lewat `link.prev->next` -> fault, ret
sampah stack. Seed `putPtr(side,26,0,nullptr)`, `r`
diinisialisasi 0.

### brw3_buildrq Strcat asimetris — TERAMATI

Orig `strcat` via PLT (log tiap append), rev di-inline
compiler (tanpa log); snap membandingkan keadaan pada waktu
berbeda. Sink `strcat` dilepas di case ini saja (seperti
`snprintf` batch66); isi buffer tetap dibandingkan lewat
snap/snapx. Seed mengosongkan `pixelSrc/vertexSrc` (builder
append tanpa reset; mulai seperti sesudah Reset).

### brw_texturedb — BUG SOURCE TERBUKTI

`TextureTexels` membaca width/height inline di
`raster+RasterExtOffset+8/+12`; field pertama ext adalah
pointer `RQTexture*` (sama seperti
`TextureDatabaseEntry::Delete`, yang kedua sisi return
2048). Rev menghitung 0 texel -> annihilate semua entry,
tidak berhenti sesudah budget. Fix
`TextureDatabaseRuntime.cpp`: dereference tex, baca
`tex+8/tex+12`.

### brw_rq_shader_texture bones type6 — BUG SOURCE + builder TERBUKTI

Producer `SetBonesConstant`: sub(6), count, `QueueAlign8()`,
data. Consumer rev `Align8(countPtr+11)` membaca 8 byte
terlambat (orig vals `0,0,80..`, rev `80..87`). Fix
`RQES2ShaderFree.cpp`: `Align8(p+4)` (p menunjuk count).
Builder payload adapter: pad 8 ekstra sesudah align dihapus.

### brw4_graphics_thread timeout — TERAMATI

`g_count` kumulatif per sisi: Sleep kosong memakai count 1,
mutate paused dipasang di count 1 lagi -> tidak pernah
terpicu, loop paused busy-loop. Mutate paused sekarang di
`g_count[kThreadSleep]+1`; `r` diinisialisasi 0.

## Prediksi rerun (bukan klaim verified)

Berpeluang pass/membaik: barstate, plant b4, clump,
texworld, node, plant b2, native, image, custom, world,
buildrq, texturedb, rq_shader_texture, graphics_thread,
es2shader, es2texture. ba tetap fail terdiag (isi matriks
penuh di log). emu_rq/chase_heap: fault sama kedua sisi
atau sembuh bila akar depth/opDelete. Crash agregat lain:
sembuh bila akar opDelete/teardown, atau berubah jadi
fail bernama; BELUM TERBUKTI.

## Rerun

Grup `renderware` saja. Jangan kembalikan: rentang fabrikasi
`0x200000`, `side=` di FAULT script, vtable di `gd`, sink
strcat/snprintf di buildrq, recorder GetPNGFilename tanpa
`this`, pad 8 payload type6.
