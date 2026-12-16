// CAEAudioEntity — see AEAudioEntity.h. Reimplemented from the
// arm64 disassembly of the locked target build: 0x46C204 and
// 0x6F2FA4. Status: reversed, NOT verified.
#include "AEAudioEntity.h"

// 0xC55B70, BSS (zero-initialised, TERAMATI).
int8* CAEAudioEntity::m_pAudioEventVolumes = nullptr;

// 0x46C204. Single ret: the base implementation ignores the
// sound and play position entirely (quirk kept — derived
// classes override it; calling it on a bare CAEAudioEntity, or
// with a null sound, is a no-op).
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}

// 0x6F2FA4 (D2 only in the locked build, weak). Sets the vtable
// pointer back to CAEAudioEntity's, then tail-calls
// CAESound::~CAESound (PLT/GOT reloc -> _ZN8CAESoundD1Ev
// 0x483524) on ScratchSound at this+0x10. m_pGameEntity is not
// touched (quirk). The empty body below reproduces exactly
// that: member destruction of ScratchSound only.
CAEAudioEntity::~CAEAudioEntity() {}
