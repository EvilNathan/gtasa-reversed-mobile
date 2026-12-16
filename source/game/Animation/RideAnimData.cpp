#include "RideAnimData.h"

// CRideAnimData bodies, Vehicles/Vehicle.cpp in the original.
// Addresses are the locked arm64 build; see RideAnimData.h
// for quirks. No external calls (TERAMATI).

// 0x6A5088 (C1/C2): zeroes all seven words — m_animGroup
// included, so callers set it afterwards.
CRideAnimData::CRideAnimData()
    : m_animGroup(0), m_fBarSteerAngle(0.0f), m_fLeanAngle(0.0f),
      m_fDesiredLeanAngle(0.0f), m_fLeanFwd(0.0f),
      m_fAnimLeanLeft(0.0f), m_fAnimLeanFwd(0.0f) {}

// 0x6A5098 (D1/D2): bare `ret`, values left in place.
CRideAnimData::~CRideAnimData() {}
