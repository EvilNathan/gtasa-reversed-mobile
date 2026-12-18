# Proposal adapter A/B — saveloadetc slice 04: entity CObject paruh pertama

Status: DRAFT proposal (respawn slice yang dulu error 429).
Draft kode: `04-entity-cobject-a.cpp`.

## Cakupan (TERAMATI)

`class=CObject`, `status != verified`, demangled <
`CObject::ProcessControl()`: **27 fungsi** (termasuk
`CObject::PreRender()` sebagai baris batas — duplikat baris batas
slice 05, integrator coret satu). CObject belum-verified total 51;
slice 05 mengambil dari ProcessControl() ke atas. Nol dari 27 ini
diklaim `DT_TEST` existing. Source: `source/game/Objects/Object.cpp`,
layout Object.h (CObject 0x1F8, pool stride 0x220).

| Kelas | Jumlah |
|---|---:|
| langsung | 6 |
| parsial | 21 |
| tidak | 0 |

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

## Fakta yang menentukan klasifikasi (TERAMATI)

1. Langsung: CanBeDeleted (sweep 256 createdBy, quirk 2->0x100
   terpotong Bool8), CanBeTargetted (bit9), AddToControlCodeList
   (fake ptr-node pool + head global, pola 05), GetRopeHeight/
   GetObjectCarriedWithRope (seed aRopes[2] ID=this, pola 05;
   FindRope -1 tidak diuji — mengindeks sebelum array),
   CanBeUsedToTakeCoverBehind (createdBy/atomic-flags/col-box/
   mat-zz, fake vtable AsAtomicModelInfoPtr slot 2).
   Cabang MI_FIRE_HYDRANT tidak diuji terpisah: nilai globalnya
   tidak ditebak di draft (integrator baca dari orig bila mau).
2. Parsial: ctor/Create/Init (modelInfo/colStore/objectData),
   DeleteAll* (pool + WorldRemove + D0 virtual), LockDoor
   (ResetDoorAngle jalur door-physics), GrabObject (rope release
   + RegisterReference + FindPickUpHeight), dan keluarga
   damage/explode/burn/lighting/PreRender (FX/world/render).
   Empty-state/guard-nya terisolasi, jalur utamanya tidak.
3. Tidak ada kelas tidak: semua punya sub-jalur crafted yang
   masuk akal, hanya buktinya belum cukup untuk verified.

## Tabel klasifikasi (27)

| Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---|---|---:|---|---|
| `CObject::AddToControlCodeList()` | 0x53C700 | 76 | langsung | lihat desain adapter draft |
| `CObject::CObject()` | 0x53B828 | 64 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CObject()` | 0x53B828 | 64 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CObject(CDummyObject*)` | 0x53BCC4 | 220 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CObject(CDummyObject*)` | 0x53BCC4 | 220 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CObject(int, bool)` | 0x53BC64 | 96 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CObject(int, bool)` | 0x53BC64 | 96 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CanBeDeleted()` | 0x53C750 | 44 | langsung | lihat desain adapter draft |
| `CObject::CanBeTargetted()` | 0x53EEA4 | 12 | langsung | lihat desain adapter draft |
| `CObject::CanBeUsedToTakeCoverBehind()` | 0x53F308 | 232 | langsung | lihat desain adapter draft |
| `CObject::Create(CDummyObject*)` | 0x53C4E4 | 540 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::Create(int, bool)` | 0x53C19C | 604 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::CreateRwObject()` | 0x53C74C | 4 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::DeleteAllMissionObjects()` | 0x53F014 | 156 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::DeleteAllTempObjects()` | 0x53EF7C | 152 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::DeleteAllTempObjectsInArea(CVector, float)` | 0x53F0B0 | 244 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::DoBurnEffect()` | 0x53DC2C | 424 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::Explode()` | 0x53EA24 | 528 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::GetLightingFromCollisionBelow()` | 0x53DDD4 | 116 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::GetObjectCarriedWithRope()` | 0x53F200 | 40 | langsung | lihat desain adapter draft |
| `CObject::GetRopeHeight()` | 0x53F1A4 | 40 | langsung | lihat desain adapter draft |
| `CObject::GrabObjectToCarryWithRope(CPhysical*)` | 0x53F24C | 188 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::Init()` | 0x53B868 | 1020 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::LockDoor()` | 0x53D418 | 28 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::ObjectDamage(float, CVector*, CVector*, CEntity*, eWeaponType)` | 0x53CF40 | 1240 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::ObjectFireDamage(float, CEntity*)` | 0x53EC34 | 604 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |
| `CObject::PreRender()` | 0x53DE48 | 680 | parsial | jalur utama menyentuh pool/modelInfo/RW/FX/player/world; hanya guard/empty-state/sub-jalur crafted yang terisolasi (pola 05) |

