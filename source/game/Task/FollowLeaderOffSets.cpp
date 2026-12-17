// CFollowLeaderOffSets ctor reimplementation from the arm64
// disassembly of the locked target build (0x662940, 116
// bytes, C1/C2 at the same address). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The original is a pure table fill: 16 CVector2D constants
// (partly loaded as q-registers from .rodata 0x754720,
// 0x74EE40, 0x760F40, 0x760F50, partly materialised as
// immediates), m_fScale = 1.0f, no calls, no reads of `this`
// or of any global, every byte 0x00..0x83 written. Values
// below are exactly those constants, including the
// CENTRE_FRONT/RIGHT_FRONT standing-offset swap noted in
// the header.

#include "FollowLeaderOffSets.h"

CFollowLeaderOffSets::CFollowLeaderOffSets()
    : m_offsets{
          CVector2D(-1.0f, 1.0f),  // LEFT_FRONT
          CVector2D(1.0f, 1.0f),   // CENTRE_FRONT (quirk)
          CVector2D(0.0f, 1.0f),   // RIGHT_FRONT (quirk)
          CVector2D(-1.0f, 0.0f),  // LEFT_CENTRE
          CVector2D(1.0f, 0.0f),   // RIGHT_CENTRE
          CVector2D(-1.0f, -1.0f), // LEFT_REAR
          CVector2D(0.0f, -1.0f),  // CENTRE_REAR
          CVector2D(1.0f, -1.0f),  // RIGHT_REAR
      },
      m_movingOffsets{
          CVector2D(-1.0f, 0.0f),    // LEFT_FRONT
          CVector2D(1.0f, 0.0f),     // CENTRE_FRONT
          CVector2D(0.0f, -1.25f),  // RIGHT_FRONT (device A/B r2:
                                     // q-load 0x760F40 stored at +0x54)
          CVector2D(-1.25f, -1.25f), // LEFT_CENTRE
          CVector2D(1.25f, -1.25f),  // RIGHT_CENTRE
          CVector2D(0.0f, -2.5f),    // LEFT_REAR
          CVector2D(-1.0f, -2.5f),   // CENTRE_REAR
          CVector2D(1.0f, -2.5f),    // RIGHT_REAR
      },
      m_fScale(1.0f) {}
