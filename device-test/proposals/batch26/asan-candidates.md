# Batch26: audit 2 kandidat ASan kuat batch25

HEAD `8ca9e6d`, host saja, source/test tidak diubah, tidak commit,
ledger/TARGET/samptest tidak disentuh. Basis:
`proposals/batch25/asan-full.md` §3b + `asan-triage.tsv` + log ASan
batch25 (`~/tmp-big/asan-logs-b25/fail-test_{anim_manager,
dxt_texture_swizzler}.log`, masih ada dan dibaca ulang).
Label TERAMATI / INFERENSI / BELUM TERBUKTI. Verified tidak berubah.

## Vonis ringkas

| Kandidat | Vonis | Fix source? |
|---|---|---|
| `test_anim_manager` heap-overflow READ 2B `AnimBlendHierarchy.cpp:36` | **Quirk asli setia**, dipicu input test di luar domain aman asli (animasi 0 sequence) | Tidak — guard `numSequences` akan menyimpang dari asli |
| `test_dxt_texture_swizzler` heap-overflow WRITE 2B `DXTTextureSwizzler.cpp:591` | **Quirk asli setia**, dipicu dimensi test 6x2 (bukan kelipatan 4, >4) | Tidak — stride/ukuran temp rev persis rumus asli |

Keduanya bukan bug reversed dan bukan artefak shadow/fake-buffer
harness murni: alokasi dan akses memang di source, tetapi perilaku
itu persis perilaku binary asli pada input yang sama (bukti disasm
di bawah). Yang "salah" adalah input test memasuki wilayah yang
asli sendiri tidak aman di sana. Perbaikan yang benar adalah di
sisi harness (suppression/known-issue ASan, atau ganti input test
dengan sadar kehilangan cakupan quirk), bukan mengubah source.

Catatan bukti asli: disassembly diambil dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
SHA-256 `ab39a4ce…073355` (build yang dipakai A/B perangkat),
bukan hash terkunci TARGET `12527bfd…`. TERAMATI: simbol dan alamat
ledger (`Shutdown` 0x462380, dtor 0x462228,
`CreateUncompressedTexture16` 0x2440CC, `…32` 0x2447F4) cocok persis
di build ini. INFERENSI: instruksi yang sama di build terkunci;
BELUM TERBUKTI langsung karena binary terkunci tidak ada di VM.

## 1. test_anim_manager — 0 sequence, seq[0] tetap dibaca

### Rantai pemicu (TERAMATI, log ASan + source/test)

1. Test `tests/test_anim_manager.cpp:838-840` memuat ANP2 fabrikasi:
   1 animasi `"idle"` dengan `numSequences = 0`
   (`PutInt(data, 0)` sesudah nama), lalu
   `CAnimManager::LoadAnimFile("ANIM\\CUSTOM.IFP")`.
2. `LoadAnpAnimFile` (`AnimManager.cpp:839` di snapshot batch25)
   menjalankan `new CAnimBlendSequence[numSequences]` = `new[0]`.
   Karena `CAnimBlendSequence` punya destructor, alokasi hanya
   cookie array 8 byte dan pointer hasil = base+8, non-null.
   Log ASan: region 8 byte, dialokasi `operator new[]` dari
   `LoadAnpAnimFile`.
3. `ResetBlocksAndAnimations(4)` di test:870 memanggil
   `ms_aAnimations[i].Shutdown()` → `RemoveSequences`
   (`AnimBlendHierarchy.cpp:52`):
   `if (sequences && (SeqFlags(sequences) & 0x8))`.
   Ceknya hanya non-null, **tanpa cek `numSequences`**, jadi
   `SeqFlags` membaca `uint16` di `sequences+4` = base+12 —
   persis log: READ 2B, 4 byte sesudah region 8 byte.

### Bukti asli (TERAMATI, disasm ab39)

`CAnimBlendHierarchy::Shutdown` 0x462380 dan dtor 0x462228
identik di kepala fungsi:

```
462398: ldr  x8, [x19, #0x8]   ; m_pSequences
46239c: cbz  x8, 0x4623a8      ; hanya cek nullptr
4623a0: ldrb w9, [x8, #0x4]    ; flags seq[0]
4623a4: tbnz w9, #0x3, ...     ; bit 0x8 -> ambil block [x8,#8]
```

Tidak ada pembacaan/pembandingan `m_NumSequences` sebelum deref
seq[0] (field itu baru di-nol-kan di 0x4623f4). Jadi hierarchy
dengan `m_pSequences != nullptr` dan 0 sequence membaca flags
seq[0] di asli juga — quirk yang sama, alamat yang sama.
Satu beda lebar baca yang tidak berdampak perilaku: asli `ldrb`
(1 byte), rev `SeqFlags` membaca `uint16` (2 byte, makanya ASan
READ 2B); yang dipakai hanya `& 0x8` pada byte rendah, jadi hasil
identik. Mempersempit ke `uint8` tidak menghilangkan temuan ASan
(tetap baca 1 byte di luar region) dan tidak mengubah perilaku —
tidak dilakukan.

### Kenapa tidak di-fix

Menambah guard `numSequences > 0` di `RemoveSequences` mengubah
perilaku teramati asli: hierarchy 0-sequence yang seq[0]-nya
berflag 0x8 (mis. sesudah `RemoveAnimSequences` parsial / state
fabrikasi) di asli membebaskan shared keyframe block
`SeqKeyFrames(seq[0])`, versi ber-guard tidak. Itu deviasi tanpa
alasan. BELUM TERBUKTI apakah IFP asli pernah berisi animasi
0 sequence; INFERENSI tidak (animasi nyata punya sequence),
sehingga di permainan jalur ini kemungkinan tak terjangkau —
tetapi kesetiaan quirk tetap dipertahankan sesuai AGENTS.md.

Rekomendasi harness (keputusan koordinator, tidak dikerjakan di
sini): tandai `test_anim_manager` known-ASan untuk kasus ini,
atau ubah fixture `"idle"`/`"walk"` 0-sequence menjadi
1 sequence — dengan catatan cakupan "LoadAnimFile 0 sequence"
hilang dan test lain yang mengandalkan `ResetBlocksAndAnimations`
sesudahnya harus dicek ulang.

## 2. test_dxt_texture_swizzler — 6x2, temp kekecilan menurut rumus asli

### Rantai pemicu (TERAMATI, log ASan + source/test)

Test `tests/test_dxt_texture_swizzler.cpp:296-308` sengaja
menguji jalur padded 6x2 DXT1 (dua blok) dan mendokumentasikan
quirk-nya sendiri: "padded stride is max(width,4)=6, not rounded
up to 8, so block 1 spills into row 1", dengan CHECK atas nilai
spill itu. Aritmetika `CreateUncompressed<uint16>`
(`DXTTextureSwizzler.cpp:167-176`):

- `padded = ((6|2) & 3) != 0` = true; `stride = max(6,4) = 6`;
  `paddedHeight = max(2,4) = 4`; `temp = malloc(6*4*2)` = 48 byte
  (persis region log ASan, dialokasi `CreateUncompressed:174`).
- Blok: `blocksX = ceil(6/4) = 2`, `blocksY = ceil(2/4) = 1`.
  Blok ke-2 di `dst+4`, `AssignBlockToPixels` menulis
  `dst[y*6 + x]` untuk x,y ∈ 0..3 → indeks maksimum 3*6+7 = 25,
  kapasitas temp 24 elemen. Tulis pertama di luar: elemen 24 =
  byte 48, tepat sesudah region (persis log: WRITE 2B di
  `AssignBlockToPixels:591` ← `DecodeDXTColorBlock:541` ←
  `CreateUncompressed:196` ← test:300).

Umumnya (INFERENSI dari rumus, terverifikasi aljabar): overflow
temp terjadi iff padded dan (width>4 dan width%4≠0) atau
(height>4 dan height%4≠0). Dimensi ≤4 aman (di-pad ke 4),
kelipatan 4 dua-duanya tidak padded dan pas.

### Bukti asli (TERAMATI, disasm ab39)

Kepala `dxtSwizzler_CreateUncompressedTexture16` 0x2440CC:

```
2440fc: mul  w9, w21, w24        ; width*height
244104: lsl  w0, w9, #1          ; *2 -> malloc out
244114: bl   malloc
244118: orr  w8, w24, w21
24411c: and  w8, w8, #0x3        ; padded = (w|h)&3
244128: cbz  w8, ...             ; tidak padded -> decode ke out
24412c: cmp  w21, #0x4
244134: csel w22, w21, w8(=4), hi ; stride = width>4 ? width : 4
244138: cmp  w24, #0x4
24413c: csel w8, w24, w8(=4), hi  ; paddedHeight = height>4 ? height : 4
244140: mul  w8, w22, w8
244144: lsl  w0, w8, #1
244148: bl   malloc               ; temp = stride*paddedHeight*2
244188: add  w9, w21, #0x3 / lsr #2 ; blocksX = ceil(w/4)
24418c: add  w10, w24, #0x3 / lsr #2; blocksY = ceil(h/4)
244198: mul  w10, w8, w9           ; blocks
24419c: lsl  w8, w22, #1
2441ac: add  w27, w8, w22           ; 3*stride (lompatan akhir baris blok)
```

`CreateUncompressedTexture32` 0x2447F4 pola sama persis
(0x244864-0x244880, faktor *4). Jadi stride tidak dibulatkan ke
kelipatan 4 dan ukuran temp tidak menampung blok tepi — di asli
juga. Rev menyalin rumus ini apa adanya; tidak ada deviasi.
(Satu beda bentuk yang ekuivalen: asli menghitung ulang
`blocksX = (stride+3)/4` di 0x2441e4-0x2441f0 untuk cek akhir
baris; karena stride = max(width,4) saat padded, hasilnya sama
dengan `ceil(width/4)` rev untuk semua width.)

### Kenapa tidak di-fix

Membulatkan stride ke 8 / memperbesar temp mengubah layout dan
nilai spill yang CHECK test kunci (dan yang asli hasilkan) —
deviasi perilaku. BELUM TERBUKTI dimensi >4 bukan kelipatan 4
pernah sampai ke fungsi ini dari data game (tekstur DXT lazimnya
kelipatan 4 / power-of-two, mip kecil ≤4 aman); INFERENSI jalur
overflow tak terjangkau di permainan, tetapi kesetiaan quirk
dipertahankan.

Rekomendasi harness: tandai `test_dxt_texture_swizzler`
known-ASan untuk kasus 6x2 ini, atau pindah kasus padded ke
dimensi aman (mis. 2x6? tidak — height>4 bukan kelipatan 4 juga
overflow; yang aman mis. 6x4 tetap overflow karena width;
contoh aman padded: 2x2, 4x2, 8x2) — dengan catatan CHECK
spill-quirk 6x2 hilang.

## Kesimpulan batch26

- 0 bug reversed terbukti dari dua kandidat terkuat batch25;
  keduanya quirk asli (bukti disasm di atas), dipicu input test
  di luar domain aman asli.
- Tidak ada perubahan source/test; tidak ada uji subset yang
  perlu dijalankan karena tidak ada fix. Sisa daftar §3b batch25
  (rp_uv_anim, lib_l35_openal, lib_l41, handy, vehicle_recording,
  xbox_tex, script10_free) belum diaudit di batch ini.
- Untuk run ASan berikutnya: dua test ini layak masuk daftar
  suppression/known-issue berlabel quirk-asli agar error-pertama
  berikutnya di test yang sama tidak tertutup temuan yang sudah
  divonis ini.
