#pragma once

#include "Pools.h" // canonical CPool<T, U> + CPools (do not redefine)

// Is*PointerValid free functions — the 5 remaining unmapped
// ledger rows whose source_file_dwarf is exactly
// AndNSight/C:/Projects/GTASANew/Code/Core/Pools.h (80 rows:
// 75 reversed, these 5 unmapped; TERAMATI, ledger filter).
// Reimplemented in PoolsTemplate.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified on the copy read). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
//   IsObjectPointerValid(CObject*)            0x53F4B4, 120 B
//   IsObjectPointerValid_NotInWorld(CObject*) 0x53F52C,  88 B
//   IsPedPointerValid_NotInWorld(CPed*)       0x59DF04,  96 B
//   IsVehiclePointerValid(CVehicle*)          0x6A92E4, 132 B
//   IsVehiclePointerValid_NotInWorld(CVehicle*) 0x6A9368, 96 B
//
// DWARF (TERAMATI): the bodies are declared in Objects/
// Object.cpp:2728/2742, Peds/Ped.cpp:8509 and Vehicles/
// Vehicle.cpp:3226/3236; each _NotInWorld variant is inlined
// into its plain counterpart (call lines Object.cpp:2730,
// Vehicle.cpp:3228). All five inline
// CPool<T, U>::IsValidPtr(T*) from Templates/pool.h:426
// (CPool<CObject, CCutsceneObject>, CPool<CPed, CCopPed>,
// CPool<CVehicle, CPlane>). The canonical CPool in Pools.h
// has no IsValidPtr member, so PoolsTemplate.cpp carries a
// file-local equivalent instead of redefining the template
// (duplication guard). IsPedPointerValid(CPed*) at 0x59DE5C
// is a separate wrapper-known ledger row (source Peds/
// Ped.cpp) and is deliberately NOT defined here.
//
// Layout (TERAMATI, DWARF + Pools.h): every pool is 0x20
// bytes — m_aStorage +0x00, m_aFlags +0x08 (bit 7 = free,
// low 7 bits = generation), m_nSize +0x10, m_nFreeIndex
// +0x14, m_bOwnsArrays +0x18, m_bDealWithNoMemory +0x19.
// Storage strides are sizeof(U): object 0x220, ped 0x9C8,
// vehicle 0xC68. The pool statics read are CPools::
// ms_pObjectPool (0xBC3BD0), ms_pPedPool (0xBC3BB8) and
// ms_pVehiclePool (0xBC3BC0), via GOT (TERAMATI, relocs).
//
// Behaviour (TERAMATI, disassembly):
// - _NotInWorld is exactly IsValidPtr and nothing else
//   (quirk: despite the name it never looks at the world
//   entry list): the slot index derived from the pointer
//   must be in [0, m_nSize) and the slot flag's bit 7 must
//   be clear. The generation bits are ignored. There is no
//   null check on the pool pointer (it is dereferenced
//   first); a null element pointer simply derives a
//   negative/out-of-range index and returns false.
// - Index derivation quirk: the original computes the index
//   with a modular-inverse multiply (asr + mul, low 32 bits
//   kept), so a pointer only lands in range when it sits
//   within the first 32 bytes (object) / 8 bytes (ped,
//   vehicle) of a slot; a pointer deeper inside a slot, or
//   before the storage, derives a huge/negative index and
//   is rejected. PoolsTemplate.cpp reproduces that window
//   readably; only a pointer ~2^32 slots away could wrap
//   the original's 32-bit index back into range, which the
//   readable form rejects instead (BELUM TERBUKTI that any
//   caller can produce such a pointer).
// - IsObjectPointerValid additionally requires the object
//   to be "in world": CEntity::m_nFlags.bIsBIGBuilding
//   (byte +0x29 bit 0) set returns true immediately,
//   otherwise m_listEntryInfo head (+0xD8, CEntryInfoList::
//   GetHeadPtr, EntryInfoList.h:23) must be non-null.
// - IsVehiclePointerValid additionally requires
//   m_baseVehicleType (+0x734, GetBaseVehicleType,
//   Vehicle.h:613) == 8 (VEHICLE_TYPE_FAKE_PLANE) to return
//   true immediately, otherwise the same +0xD8 entry-list
//   head must be non-null. The base type is only read after
//   IsValidPtr passes, and the entry head only when the
//   early-true condition does not fire (short-circuit
//   order TERAMATI).

bool IsObjectPointerValid(CObject* object);             // 0x53F4B4
bool IsObjectPointerValid_NotInWorld(CObject* object);  // 0x53F52C
bool IsPedPointerValid_NotInWorld(CPed* ped);           // 0x59DF04
bool IsVehiclePointerValid(CVehicle* vehicle);          // 0x6A92E4
bool IsVehiclePointerValid_NotInWorld(CVehicle* vehicle); // 0x6A9368

VALIDATE_SIZE(CObjectPool, 0x20);
VALIDATE_SIZE(CVehiclePool, 0x20);
VALIDATE_OFFSET(CObjectPool, m_aStorage, 0x0);
VALIDATE_OFFSET(CObjectPool, m_aFlags, 0x8);
VALIDATE_OFFSET(CObjectPool, m_nSize, 0x10);
VALIDATE_OFFSET(CVehiclePool, m_aStorage, 0x0);
VALIDATE_OFFSET(CVehiclePool, m_aFlags, 0x8);
VALIDATE_OFFSET(CVehiclePool, m_nSize, 0x10);
VALIDATE_OFFSET(CPedPool, m_aStorage, 0x0);
VALIDATE_OFFSET(CPedPool, m_aFlags, 0x8);
VALIDATE_OFFSET(CPedPool, m_nSize, 0x10);
