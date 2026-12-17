// RadarFree — see RadarFree.h for scope/status. Bodies follow
// the arm64 disassembly of the locked target build (SHA-256
// 12527bfd...c6af11); addresses in comments are the original
// entry points. Status: reversed, NOT verified on device.
#include "RadarFree.h"

// CSprite2d::~CSprite2d (D1, 0x6ECC8C). Radar.h's minimal
// CSprite2d declares no destructor (see header note), so the
// already-reversed symbol is bound directly.
extern "C" void RadarFreeSprite2dDtor(CSprite2d* self)
    asm("_ZN9CSprite2dD1Ev");

static_assert(sizeof(CRadar::RadarBlipSprites) == 64 * 0x8,
              "RadarBlipSprites must hold 64 CSprite2d (0x200)");

// 0x235F34: bare ret (see header).
extern "C" void RadarFreeGlobalArrayDtor() {}

// 0x235F38: ~CSprite2d on RadarBlipSprites[63] down to [0]
// (TERAMATI offsets 0x1F8..0 step -8 from base 0xC24630,
// unrolled in the original; the loop is equivalent).
extern "C" void RadarFreeGlobalArrayDtor10() {
    for (int32 i = 63; i >= 0; i--)
        RadarFreeSprite2dDtor(&CRadar::RadarBlipSprites[i]);
}
