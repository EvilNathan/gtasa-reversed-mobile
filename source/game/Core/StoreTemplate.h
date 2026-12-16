#pragma once

#include "../ModelInfo/ModelInfo.h" // canonical CStore<T, N> +
                                     // all nine element types

// CStore<T, N> template instantiations — original template in
// Templates/Store.h (DWARF decl Store.h:24, ctor decl Store.h:30).
// All 9 ledger symbols with that source_file_dwarf are the weak
// base-object destructors (D2 only, no D1/C1/C2 symbol) of the
// nine model stores, reimplemented in StoreTemplate.cpp from the
// arm64 disassembly at 0x45D124..0x45D19C of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
//   CStore<CAtomicModelInfo, 14000>       D2 0x45D124, 4 bytes
//   CStore<CDamageAtomicModelInfo, 70>    D2 0x45D128, 4 bytes
//   CStore<CLodAtomicModelInfo, 1>        D2 0x45D12C, 4 bytes
//   CStore<CTimeModelInfo, 169>           D2 0x45D130, 4 bytes
//   CStore<CLodTimeModelInfo, 1>          D2 0x45D134, 4 bytes
//   CStore<CWeaponModelInfo, 51>          D2 0x45D138, 4 bytes
//   CStore<CClumpModelInfo, 92>           D2 0x45D13C, 4 bytes
//   CStore<CVehicleModelInfo, 212>        D2 0x45D140, 4 bytes
//   CStore<CPedModelInfo, 278>            D2 0x45D144, 92 bytes
//
// Layout (TERAMATI, DWARF byte_size of the CPed instantiation
// 0x8258 + the nine ms_*ModelStore globals in ModelInfo.cpp):
// int32 m_count at +0x00, 4 bytes padding, m_items[N] at +0x08;
// sizeof = 8 + N * sizeof(T) for all nine. The template itself
// is NOT redefined here: ModelInfo/ModelInfo.h owns the canonical
// CStore definition (layout only, implicit destructor — DWARF
// marks ~CStore artificial, i.e. implicitly declared, in every
// instantiation). The user-declared ctor (Store.h:30) has no
// symbol in the binary (inlined at static-init; its body is
// BELUM TERBUKTI beyond the zeroed BSS + element construction
// ModelInfo.cpp already documents), so nothing is declared for
// it here either.
//
// Destructor behaviour (TERAMATI):
// - Eight of the nine are a bare `ret`: the element destructors
//   are all defaulted/empty (only pointer members, no owned
//   sub-objects), so destroying the array is a no-op and the
//   compiler eliminated the loop, vptr resets included. The
//   store pointer is never dereferenced.
// - CStore<CPedModelInfo, 278> destroys ALL 278 elements in
//   reverse order (277 down to 0, stride 0x78). m_count is never
//   read (quirk: unused slots are destroyed too, which is why
//   their m_pHitColModel must stay null). CPedModelInfo's
//   destructor is inlined by the original (LTO, INFERENSI): per
//   element it stores the CPedModelInfo vtable address point at
//   +0x00, then `delete m_pHitColModel` (+0x60) via
//   CColModel::~CColModel (D1) + CColModel::operator delete,
//   null-checked, pointer not nulled afterwards.
// - CStore<C2dEffect, 100> (ms_2dEffectStore) has NO destructor
//   symbol in the binary and no ledger row; excluded here.
//
// Why StoreTemplate.cpp defines the D2 symbols through weak
// asm-label functions instead of explicit instantiation: the
// canonical CStore declares no destructor, so on the current
// NDK clang `template class CStore<T, N>;` emits no code at all
// and explicit instantiation/specialisation of the implicit
// destructor is ill-formed (both probed). The original binary
// nevertheless carries all nine weak D2 symbols (only the CPed
// one is also emitted, weak, by ModelInfo.cpp's static store
// today; the other eight are elided as no-ops). The weak
// asm-label definitions reproduce exactly those nine symbols;
// if the canonical header ever gains a declared destructor plus
// explicit instantiations, delete them to avoid duplication
// (weak/weak would still link, picking either copy).

// Local convenience aliases (names INFERENSI, not in DWARF; only
// CAtomicModelStore already exists in ModelInfo.h). They keep
// the VALIDATE_* macros usable despite the comma in CStore<T, N>.
using CDamageAtomicModelStore = CStore<CDamageAtomicModelInfo, 70>;
using CLodAtomicModelStore = CStore<CLodAtomicModelInfo, 1>;
using CTimeModelStore = CStore<CTimeModelInfo, 169>;
using CLodTimeModelStore = CStore<CLodTimeModelInfo, 1>;
using CWeaponModelStore = CStore<CWeaponModelInfo, 51>;
using CClumpModelStore = CStore<CClumpModelInfo, 92>;
using CVehicleModelStore = CStore<CVehicleModelInfo, 212>;
using CPedModelStore = CStore<CPedModelInfo, 278>;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAtomicModelStore, 0xF6188);
VALIDATE_SIZE(CDamageAtomicModelStore, 0x15E8);
VALIDATE_SIZE(CLodAtomicModelStore, 0x58);
VALIDATE_SIZE(CTimeModelStore, 0x34D8);
VALIDATE_SIZE(CLodTimeModelStore, 0x58);
VALIDATE_SIZE(CWeaponModelStore, 0x1190);
VALIDATE_SIZE(CClumpModelStore, 0x1CC8);
VALIDATE_SIZE(CVehicleModelStore, 0x589C8);
VALIDATE_SIZE(CPedModelStore, 0x8258);
VALIDATE_OFFSET(CPedModelStore, m_count, 0x0);
VALIDATE_OFFSET(CPedModelStore, m_items, 0x8);
VALIDATE_OFFSET(CVehicleModelStore, m_count, 0x0);
VALIDATE_OFFSET(CVehicleModelStore, m_items, 0x8);
VALIDATE_OFFSET(CLodAtomicModelStore, m_count, 0x0);
VALIDATE_OFFSET(CLodAtomicModelStore, m_items, 0x8);
#pragma GCC diagnostic pop
