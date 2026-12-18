# Proposal adapter A/B — library2 slice 08: Events sisa

Status: DRAFT proposal (respawn slice yang dulu error 429).
Draft kode: `08-events-sisa.cpp`.

## Cakupan (TERAMATI)

`subsystem=Events`, `status != verified`: **71 fungsi**
(EventHandler.cpp 59, sisanya EventDamage/KnockOffBike/
EditableResponse/GunAimedAt + 5 D0). Satu sudah diklaim existing:
`ComputeScriptCommandResponse` di test_wave15_save.cpp tapi tetap
`reversed` (belum pernah lolos tercatat) — di sini parsial, tidak
diklaim ulang. 70 lain nol klaim `DT_TEST`.

| Kelas | Jumlah |
|---|---:|
| langsung | 23 |
| parsial | 24 |
| tidak | 24 |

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

## Fakta yang menentukan klasifikasi (TERAMATI dari EventHandler.cpp)

1. 23 langsung = Compute* yang badannya alokasi task
   (`CTask::operator new` dari pool) + ctor task + assign slot
   response, dengan input hanya field event/ped crafted
   (taskType i16 +0x0E, ptr +0x10/+0x18/+0x20, flags ped +0x584,
   intel +0x538). Fake task pool stride 0xA8 pola test_tasks;
   response dibandingkan sebagai offset pool, isi task memcmp
   sesudah vtable lane dinolkan. Termasuk cabang 200 (tanpa
   respons), taskType aktif, dan tak dikenal; varian ped
   di-kendaraan/player dan event-ptr-null.
2. Parsial: cabang lain menyentuh group/intel/wanted/IK/audio/
   player global (mis. Low/HighAnger -> FindPlayerPed, Attractor
   -> HasEmptySlot manager global, ObjectCollision -> IsGoToTask
   + IsHeadOnCollision), atau decision-maker
   (EditableResponse::ComputeResponseTaskOfType).
3. Tidak: 5 D0 4-byte trap; ComputeDamage/DeathAnim +
   KnockOffBike Calc/SetSafe + AddGunAimedAtOccupants (anim/
   world/vehicle hidup); 13 Compute* besar yang intinya
   collision/threat/damage terhadap ped/vehicle/world hidup.
4. Risiko draft: ctor task bisa menulis timer dari CTimer
   (di-seed) dan membaca global flee (di-seed ms_fSafeDistance;
   global flee lain integrator cek bila SeenCop gagal).
   `ChatPartner` FindTaskByType atas intel nol harus mengembalikan
   null (chain kosong) — BELUM TERBUKTI di perangkat.

## Tabel klasifikasi (71)

| Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---|---|---:|---|---|
| `CEvent::~CEvent()` | 0x441320 | 4 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventAcquaintancePed::~CEventAcquaintancePed()` | 0x448160 | 4 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventDamage::ComputeDamageAnim(CPed*, bool)` | 0x4459C4 | 2408 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventDamage::ComputeDeathAnim(CPed*, bool)` | 0x445504 | 1216 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventEditableResponse::ComputeResponseTaskOfType(CPed*, int) const` | 0x442318 | 212 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventEditableResponse::~CEventEditableResponse()` | 0x44222C | 4 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants(CVehicle const&, CPed*)` | 0x4497BC | 336 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeAreaCodesResponse(CEvent*, CTask*, CTask*)` | 0x459A80 | 68 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeAttractorResponse(CEvent*, CTask*, CTask*)` | 0x456348 | 148 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeBuildingCollisionResponse(CEvent*, CTask*, CTask*)` | 0x453930 | 1308 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeCarUpsideDownResponse(CEvent*, CTask*, CTask*)` | 0x459624 | 160 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeChatPartnerResponse(CEvent*, CTask*, CTask*)` | 0x45605C | 148 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeCopCarBeingStolenResponse(CEvent*, CTask*, CTask*)` | 0x458BDC | 168 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeCreatePartnerTaskResponse(CEvent*, CTask*, CTask*)` | 0x4587C8 | 188 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeDamageResponse(CEvent*, CTask*, CTask*, CTask*)` | 0x4545F0 | 2504 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeDangerResponse(CEvent*, CTask*, CTask*)` | 0x459B14 | 236 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeDeadPedResponse(CEvent*, CTask*, CTask*)` | 0x455000 | 544 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeDeathResponse(CEvent*, CTask*, CTask*)` | 0x454FB8 | 72 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeDontJoinGroupResponse(CEvent*, CTask*, CTask*)` | 0x459C00 | 52 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeDraggedOutCarResponse(CEvent*, CTask*, CTask*)` | 0x453E4C | 1956 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeFireNearbyResponse(CEvent*, CTask*, CTask*)` | 0x459904 | 76 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeGotKnockedOverByCarResponse(CEvent*, CTask*, CTask*)` | 0x4593EC | 432 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeGunAimedAtResponse(CEvent*, CTask*, CTask*)` | 0x456F84 | 1376 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeHighAngerAtPlayerResponse(CEvent*, CTask*, CTask*)` | 0x458458 | 256 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeInWaterResponse(CEvent*, CTask*, CTask*)` | 0x4586DC | 48 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeInteriorUseInfoResponse(CEvent*, CTask*, CTask*)` | 0x45870C | 64 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeKnockOffBikeResponse(CEvent*, CTask*, CTask*)` | 0x4568B4 | 1744 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeLowAngerAtPlayerResponse(CEvent*, CTask*, CTask*)` | 0x458358 | 256 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeLowHealthResponse(CEvent*, CTask*, CTask*)` | 0x458260 | 124 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeObjectCollisionPassiveResponse(CEvent*, CTask*, CTask*)` | 0x45959C | 136 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeObjectCollisionResponse(CEvent*, CTask*, CTask*)` | 0x4538A4 | 140 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeOnEscalatorResponse(CEvent*, CTask*, CTask*)` | 0x459AC4 | 80 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeOnFireResponse(CEvent*, CTask*, CTask*)` | 0x458558 | 108 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputePassObjectResponse(CEvent*, CTask*, CTask*)` | 0x45878C | 60 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputePedCollisionWithPedResponse(CEvent*, CTask*, CTask*)` | 0x452030 | 2732 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputePedCollisionWithPlayerResponse(CEvent*, CTask*, CTask*)` | 0x452ADC | 2020 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputePedEnteredVehicleResponse(CEvent*, CTask*, CTask*)` | 0x456598 | 716 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputePedFriendResponse(CEvent*, CTask*, CTask*)` | 0x457708 | 276 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputePedSoundQuietResponse(CEvent*, CTask*, CTask*)` | 0x4581D4 | 140 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputePedThreatBadlyLitResponse(CEvent*, CTask*, CTask*)` | 0x45816C | 104 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputePedThreatResponse(CEvent*, CTask*, CTask*)` | 0x45781C | 2184 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputePedToChaseResponse(CEvent*, CTask*, CTask*)` | 0x45620C | 176 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputePedToFleeResponse(CEvent*, CTask*, CTask*)` | 0x4562BC | 140 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputePlayerCollisionWithPedResponse(CEvent*, CTask*, CTask*)` | 0x4532C0 | 1508 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputePlayerWantedLevelResponse(CEvent*, CTask*, CTask*)` | 0x458884 | 48 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputePotentialPedCollideResponse(CEvent*, CTask*, CTask*)` | 0x4563DC | 444 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputePotentialWalkIntoFireResponse(CEvent*, CTask*, CTask*)` | 0x4596C4 | 288 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeReallyLowHealthResponse(CEvent*, CTask*, CTask*)` | 0x4582DC | 124 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeReviveResponse(CEvent*, CTask*, CTask*)` | 0x455F34 | 296 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeScriptCommandResponse(CEvent*, CTask*, CTask*)` | 0x4574E4 | 372 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeSeenCopResponse(CEvent*, CTask*, CTask*)` | 0x4580A4 | 200 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeSeenPanickedPedResponse(CEvent*, CTask*, CTask*)` | 0x459950 | 304 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeSexyPedResponse(CEvent*, CTask*, CTask*)` | 0x4560F0 | 108 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeSexyVehicleResponse(CEvent*, CTask*, CTask*)` | 0x45615C | 176 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeShotFiredResponse(CEvent*, CTask*, CTask*)` | 0x455AD0 | 1124 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeShotFiredWhizzedByResponse(CEvent*, CTask*, CTask*)` | 0x4597E4 | 288 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeSignalAtPedResponse(CEvent*, CTask*, CTask*)` | 0x45874C | 64 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeSpecialResponse(CEvent*, CTask*, CTask*)` | 0x4590D4 | 792 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeVehicleCollisionResponse(CEvent*, CTask*, CTask*)` | 0x451B7C | 1204 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeVehicleDamageResponse(CEvent*, CTask*, CTask*)` | 0x458C84 | 1104 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeVehicleDiedResponse(CEvent*, CTask*, CTask*)` | 0x457658 | 176 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeVehicleOnFireResponse(CEvent*, CTask*, CTask*)` | 0x4588B4 | 808 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeVehiclePotentialCollisionResponse(CEvent*, CTask*, CTask*)` | 0x455220 | 2028 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventHandler::ComputeVehiclePotentialPassiveCollisionResponse(CEvent*, CTask*, CTask*)` | 0x455A0C | 192 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventHandler::ComputeVehicleToStealResponse(CEvent*, CTask*, CTask*)` | 0x456864 | 80 | langsung | lihat desain adapter draft |
| `CEventHandler::ComputeWaterCannonResponse(CEvent*, CTask*, CTask*)` | 0x4585C8 | 276 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventKnockOffBike::CalcForcesAndAnims(CPed*)` | 0x448BAC | 1196 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventKnockOffBike::SetPedOutCar(CPed*)` | 0x448AE8 | 196 | parsial | sebagian cabang saja terisolasi (guard/taskType tertentu); cabang lain menyentuh intel/group/wanted/IK/audio/player global yang tak bisa disamakan jujur |
| `CEventKnockOffBike::SetPedSafePosition(CPed*)` | 0x449058 | 1092 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventPlayerCommandToGroup::~CEventPlayerCommandToGroup()` | 0x44BDA4 | 4 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |
| `CEventVehicleDamage::~CEventVehicleDamage()` | 0x44AE08 | 4 | tidak | D0 4-byte trap (brk) atau respons yang intinya ped/vehicle/world/anim hidup: A/B isolasi tidak bermakna |

