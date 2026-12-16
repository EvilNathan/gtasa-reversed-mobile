#pragma once

// OALBase -- original Audio/OALManagement.cpp (class decl
// Audio/OALManagement.h:41, size 0x10). All 3 ledger
// symbols are reimplemented in OALBase.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...): Release 0x33A974, ~OALBase base
// dtor (D2) 0x33AA64, deleting dtor (D0) 0x33AA8C. Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/relocations of the locked build; DWARF
// layout as already recorded in OALSource.h) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class layout is NOT redefined here: Audio/OALSource.h
// is the canonical owner of OALBase / OALBuffer / OALSource
// / OSArray<T> (vptr 0x00, refCount uint32 0x08, tail
// padding 0x0C..0x0F reused by derived members; statics
// trashCan OSArray<OALBase*> 0x8BE378, livingCount uint32
// 0x8BE388). The ctor (refCount = 1, ++livingCount) and
// AddRef (++refCount) have no out-of-line symbol in the
// locked build and stay inline in OALSource.h (TERAMATI
// inlined in the OALSource/OALBuffer ctors). Vtable
// _ZTV7OALBase 0x824E80: destructor only, and its first
// slot points at D2 -- the locked build has no D1 symbol
// (INFERENSI: Release/~OALBase were inline in the original
// header, hence weak; defined out-of-line here).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): OALSource.h's comment still
// calls OALBase not-yet-reversed; AEStreamingChannel.h
// defines its own layout stand-ins of OALBase/OALSource/
// OALBuffer; tests/test_oal_source.cpp, test_oal_buffer
// .cpp, test_ae_audio_channel.cpp, test_ae_static_channel
// .cpp, test_ae_streaming_channel.cpp and
// test_ae_mp3_bank_loader.cpp define strong OALBase
// dtor/Release/statics stubs that duplicate OALBase.cpp if
// linked into the same binary (drop or weaken them once
// OALBase.cpp joins the library); tests/collision_stubs
// .cpp weak-stubs Release/D2/trashCan/livingCount/
// trashMutex/OS_MutexObtain/OS_MutexRelease, overridden by
// the real/strong definitions.

#include "OALSource.h"

VALIDATE_SIZE(OALBase, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(OALBase, refCount, 0x8);
#pragma GCC diagnostic pop
