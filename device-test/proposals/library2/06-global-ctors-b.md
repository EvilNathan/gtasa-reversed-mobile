# Proposal adapter A/B — library2 slice 06: global ctors paruh kedua

Status: DRAFT proposal (respawn slice yang dulu error 429).
Draft kode: `06-global-ctors-b.cpp` — **sengaja tanpa DT_TEST**.

## Cakupan (TERAMATI)

`demangled` berawalan `_GLOBAL__sub_I_`, `status != verified` =
147; slice 05 mengambil paruh pertama urut demangled (73, s.d.
`_GLOBAL__sub_I_RQES2Texture.cpp`), slice ini paruh kedua **74**
mulai `_GLOBAL__sub_I_Radar.cpp` s.d. `_GLOBAL__sub_I_weather.cpp`
(urutan ASCII: huruf besar dulu, lalu kecil — `native.cpp` masuk
paruh ini, bukan slice 01). Nol diklaim `DT_TEST` existing.
Source chunk L03–L06 + L43 (`native`).

| Kelas | Jumlah |
|---|---:|
| langsung | 0 |
| parsial | 53 |
| tidak | 21 |

## Definisi kelas

- **langsung** — A/B di harness sekarang (fork-per-case): badan utama
  dijalankan kedua sisi dengan fixture adapter (buffer crafted, fake
  pool/global di-seed + restore, fake JNIEnv argumen-eksplisit,
  tmpfile, srand identik), output/efek dibandingkan. Hanya kelas ini
  yang masuk daftar `DT_TEST` draft; simbol klaim benar-benar
  dipanggil di badan case.
- **parsial** — hanya sub-jalur (guard/empty-state/taskType tertentu)
  atau butuh fake JavaVM/global Java, file/APK/TXD, pohon RW, atau
  state world/player yang tak bisa disamakan jujur. **Tidak** boleh
  naik `verified` dari bukti ini saja (preseden integrator wave20:
  parsial dipangkas dari daftar klaim).
- **tidak** — trap, main/event loop, atau inti perilaku butuh state
  hidup (ped/vehicle/world/anim/RW skin) sehingga A/B isolasi tidak
  bermakna meski fork menahan crash.

Label: TERAMATI = dibaca dari ledger/source/harness di disk;
INFERENSI/BELUM TERBUKTI ditandai. Draft belum di-build/dijalankan
di perangkat; tidak ada file bersama/ledger/source disentuh.

## Kenapa langsung = 0 (sama dengan slice 05, TERAMATI)

Ctor asli sudah jalan saat dlopen; panggilan ulang = run kedua di
atas global ter-konstruk. Ctor rev belum jalan (init_array
di-neuter); panggilan rev = run pertama. Storage asli banyak
file-local tak ter-dlsym; registrasi `__cxa_atexit` tak teramati
(child `_exit`). Jadi tidak ada A/B first-run yang jujur di harness
sekarang untuk satu pun dari 74 ini.

Parsial (53): badan hanya store skalar/warna COLMISSION/container
nol/registrasi — smoke rev-only + store/registrasi teramati masuk
akal (desain slice 05: bind hook L03, `L05RegisterAtexit` perekam
tepat satu definisi se-build, snapshot storage rev_ yang
ter-resolve), tanpa klaim verified.
Tidak (21): memanggil ctor eksternal objek/array
(CColModel/CSprite2d/List_c/pool/cTransmission/CPlayerInfo/
CPedClothesDesc), vtable audio-entity, atau memset destruktif
besar (handlingMgr 0xc624, World sectors) — re-run asli merusak
state hidup dan smoke rev berisiko mengasumsikan game state.

Syarat naik kelas: perubahan loader (ctor asli dari BSS nol yang
sama / snapshot-restore .data+.bss + akses storage per TU).
Keputusan integrator, bukan draft ini.

## Tabel klasifikasi (74)

| Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---|---|---:|---|---|
| `_GLOBAL__sub_I_Radar.cpp` | 0x236154 | 756 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_RealTimeShadow.cpp` | 0x23974C | 80 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_Renderer.cpp` | 0x235240 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_Shadows.cpp` | 0x23979C | 188 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_TaskAttack.cpp` | 0x2374A4 | 184 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_TaskBasic.cpp` | 0x2375C4 | 460 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_TaskCar.cpp` | 0x237790 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_TaskGoTo.cpp` | 0x23780C | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_TaskJumpFall.cpp` | 0x237888 | 172 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_TaskSeekEntity.cpp` | 0x237934 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_TempColModels.cpp` | 0x232F40 | 616 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_TimeCycle.cpp` | 0x2352BC | 1904 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_Timer.cpp` | 0x235A2C | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_TouchInterface.cpp` | 0x2329C8 | 504 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_Vehicle.cpp` | 0x237FB8 | 712 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_VehicleAnimGroupData.cpp` | 0x238284 | 660 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_VehicleModelInfo.cpp` | 0x23444C | 16 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_WaterCreatures.cpp` | 0x238518 | 120 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_WaterLevel.cpp` | 0x238590 | 68 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_Weapon.cpp` | 0x239E40 | 172 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_WeaponEffects.cpp` | 0x239EF0 | 24 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_WeaponInfo.cpp` | 0x239F0C | 24 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_Widget.cpp` | 0x232BC0 | 56 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_WidgetButton.cpp` | 0x232BF8 | 60 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_WidgetListShop.cpp` | 0x232C38 | 176 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_World.cpp` | 0x235BB4 | 332 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_batexdb_runtime.cpp` | 0x2323D4 | 112 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_birds.cpp` | 0x238D40 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_boat.cpp` | 0x237E28 | 40 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_carctrl.cpp` | 0x2331A8 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_clothes.cpp` | 0x236870 | 20 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_clouds.cpp` | 0x238DBC | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_cover.cpp` | 0x237484 | 32 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_entryexits.cpp` | 0x233224 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_fluff.cpp` | 0x239030 | 100 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_font.cpp` | 0x23915C | 228 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_formation.cpp` | 0x2379B0 | 96 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_fx.cpp` | 0x233C38 | 60 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_fxManager.cpp` | 0x233C74 | 96 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_gamelogic.cpp` | 0x2332A4 | 328 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_garages.cpp` | 0x233444 | 88 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_glass.cpp` | 0x2393EC | 392 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_handlingMgr.cpp` | 0x237E74 | 76 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_hud.cpp` | 0x235DA4 | 100 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_hud_colour.cpp` | 0x235E08 | 188 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_loadingscreen.cpp` | 0x235EF0 | 68 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_mblur.cpp` | 0x232E68 | 28 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_messages.cpp` | 0x237A10 | 328 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_native.cpp` | 0x232444 | 32 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_network.cpp` | 0x236638 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_osw.cpp` | 0x239F24 | 68 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_pathfind.cpp` | 0x23349C | 232 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_phones.cpp` | 0x233584 | 28 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_pickups.cpp` | 0x2335A0 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_player.cpp` | 0x2351B0 | 144 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_roadblocks.cpp` | 0x23361C | 52 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_savegame_overlay.cpp` | 0x236A40 | 320 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script.cpp` | 0x233690 | 288 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_script11.cpp` | 0x2337B0 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script12.cpp` | 0x23382C | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script13.cpp` | 0x2338A8 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script4.cpp` | 0x233924 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script6.cpp` | 0x2339A0 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script7.cpp` | 0x233A1C | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script8.cpp` | 0x233A98 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_script9.cpp` | 0x233B14 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_setpieces.cpp` | 0x233B90 | 32 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_shopping.cpp` | 0x233BB0 | 12 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_skidmarks.cpp` | 0x239858 | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_specialfx.cpp` | 0x239A14 | 440 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_text.cpp` | 0x237B58 | 104 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_trafficlights.cpp` | 0x233BBC | 124 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |
| `_GLOBAL__sub_I_watercannon.cpp` | 0x239C50 | 80 | tidak | ctor eksternal objek/array (CColModel/CSprite2d/List/pool/desc/transmission/player) atau memset destruktif besar: re-run asli tak setara first-run rev, smoke rev berisiko state |
| `_GLOBAL__sub_I_weather.cpp` | 0x239CA0 | 176 | parsial | store skalar/warna/container-nol/registrasi saja: smoke rev-only + efek teramati, tanpa A/B first-run (asimetri dlopen vs init_array di-neuter, slice 05) |

