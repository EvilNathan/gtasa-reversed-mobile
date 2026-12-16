#pragma once

#include "../../core/Types.h"
#include "../Core/Placeable.h" // CPlaceable, CVector

// CAEAudioEnvironment — original Audio/AEAudioEnvironment.cpp
// (DWARF decl Audio/AEAudioEnvironment.h:70, size 0x01: empty,
// all-static class, no vtable, no members). All 6 ledger
// symbols are reimplemented in AEAudioEnvironment.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x46C208..0x46C680. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was not
// used. No base class: the AETwinLoopSoundEntity/CAEAudioEntity
// base does not apply here (TERAMATI, DWARF size 1).
//
// The ctor is declared at AEAudioEnvironment.h:75 (DWARF) but
// has no out-of-line symbol in the binary; spelled = default
// below (its original body, if any, is BELUM TERBUKTI — nothing
// to initialise in an empty class).
//
// Data defined by the original TU and reproduced in the .cpp:
// static float gAudioFreeSpacePathLoss[1280] @ 0x74869C
// (internal linkage, _ZL23...) and
// tReverbEnvironmentAndDepth gAudioZoneToReverbEnvironmentMap[68]
// @ 0x8679B4 (external). The typedef/struct is TU-local in the
// original (AEAudioEnvironment.cpp:509), so it stays in the
// .cpp; only the map symbol is external.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AESound.cpp, Audio/AERadioTrackManager.cpp,
//   Audio/AEAmbienceTrackManager.cpp and
//   Audio/AEWeaponAudioEntity.cpp each declare a partial local
//   CAEAudioEnvironment (signatures agree with this header;
//   AEWeaponAudioEntity.cpp asm-labels two of them). Replace
//   with this header.
// - tests/collision_stubs.cpp weak-stubs 5 of the 6 symbols
//   below (all but GetReverbEnvironmentAndDepth);
//   tests/test_ae_sound.cpp, test_ae_radio_track_manager.cpp,
//   test_ae_ambience_track_manager.cpp and
//   test_ae_weapon_audio_entity.cpp stub some of them. The
//   strong definitions in AEAudioEnvironment.cpp must replace
//   those.

class CAEAudioEnvironment {
public:
    CAEAudioEnvironment() = default; // decl :75, no symbol

    // 0x46C208. Returns 1.0f when timeUpdated <=
    // timeLastUpdated (unsigned), when the distance did not
    // change, when doppler == 0, when the camera just switched
    // (CCamera::Get_Just_Switched_Status() & 0xFF), or when the
    // computed radial velocity reaches 340 m/s in magnitude.
    // Otherwise 340 / (clamp(velocity, -35, 35) + 340), with
    // velocity = (distance - distanceLastFrame) * 1000 /
    // (timeUpdated - timeLastUpdated) * doppler computed in
    // double after a float conversion of the time delta
    // (TERAMATI). Parameter names INFERENSI from the CAESound
    // call site.
    static float GetDopplerRelativeFrequency(
        float distanceLastFrame, float distance,
        uint32 timeLastUpdated, uint32 timeUpdated,
        float doppler);

    // 0x46C2E0. *out = position relative to a listener point
    // near the camera, expressed in the camera matrix basis:
    // out.y/out.z are the up/at dots, but out.x negates only
    // the z term of the right dot (quirk, TERAMATI):
    //   out.x = rel.x*xx + rel.y*yx - rel.z*zx
    // Listener point: camera position - 2*up in cam modes
    // 0/15/16, else camera position + up*clamp(dist(player,
    // camera) - 0.5, 0, 0.5) (0 when there is no player ped).
    // A null position leaves *out untouched (quirk).
    static void GetPositionRelativeToCamera(CVector* out,
                                            CVector* position);
    // 0x46C4C0. Same, taking the placeable's position
    // (m_pMat ? &m_pMat->tx : &m_transform.m_translate). No
    // null check on the placeable (quirk).
    static void GetPositionRelativeToCamera(CVector* out,
                                            CPlaceable* placeable);

    // 0x46C4D8. gAudioFreeSpacePathLoss[(int)(distance * 10)]
    // for distance < 128, else -100. Negative distances index
    // before the table (quirk, no clamp); NaN indexes 0
    // (fcvtms semantics, TERAMATI).
    static float GetDistanceAttenuation(float distance);

    // 0x46C510. Directional microphone: normalises a copy of
    // the relative position and attenuates by its y (forward)
    // component: 0 for y >= 0.707f, -6 for y <= -0.707f, else
    // ((0.707f - y) / 1.414f) * -6. A zero vector normalises
    // to (1,0,0) (CVector quirk), giving about -3.
    static float GetDirectionalMikeAttenuation(
        const CVector& relativePosition);

    // 0x46C594. Underwater (CWeather::UnderWaterness >= 0.5f)
    // gives environment 22, depth -12. Else the first active
    // audio sphere's (else box's) m_Sound indexes
    // gAudioZoneToReverbEnvironmentMap, unless it is -1, in
    // which case CGame::currArea != 0 maps through entry 14
    // and currArea == 0 gives environment 23, depth -100. The
    // sound id is sign-extended from int16 for the index, with
    // no bounds check against the 68 entries (quirk).
    static void GetReverbEnvironmentAndDepth(int8* environment,
                                             int32* depth);
};

VALIDATE_SIZE(CAEAudioEnvironment, 0x1);
