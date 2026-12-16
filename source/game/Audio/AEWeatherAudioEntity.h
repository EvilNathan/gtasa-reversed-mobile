#pragma once

#include "../../core/Types.h"
#include "AETwinLoopSoundEntity.h" // CAEAudioEntity, CAETwinLoopSoundEntity, CAESound, CVector

// CAEWeatherAudioEntity — original Audio/AEWeatherAudioEntity.cpp
// (decl Audio/AEWeatherAudioEntity.h:40, size 0x98; StaticInitialise
// in Audio/AudioEngineInit_overlay.cpp). All 5 ledger symbols are
// reimplemented in AEWeatherAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x4994A0..0x49A910 plus 0x559508. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// Base CAEAudioEntity (size 0x90) and CAETwinLoopSoundEntity
// (size 0xC8) come from AETwinLoopSoundEntity.h; the base is not
// reversed yet. Vtable _ZTV21CAEWeatherAudioEntity @ 0x82F8F0
// (size 0x18): one slot, UpdateParameters; the destructor is NOT
// virtual. Ctor/dtor have no out-of-line symbol (inlined into
// weather.cpp's global init at 0x239D18): the ctor only sets the
// vtable pointer, ScratchSound.m_pPhysicalEntity = nullptr and
// m_nLastThunderFrequencyIndex = 0, leaving m_pGameEntity
// uninitialised (quirk, TERAMATI). It is spelled inline below to
// match. Note the repo CVector zero-initialises its members, so
// ScratchSound's positions are zeroed where the original leaves
// them uninitialised (deviation inherited from Core/Vector.h).
// The two static twin loops are default-constructed the same way
// by AEWeatherAudioEntity.cpp's global init (0x2346F4).
//
// DWARF Int8/Int16 are spelled int8/int16 here (same ABI and
// mangling).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/Weather.h defines a placeholder CAEWeatherAudioEntity
//   (same size 0x98, AddAudioEvent/Service only, rest padding).
//   This header cannot be included together with it. Dedupe:
//   delete that definition and include this header; Weather.cpp
//   then gets the real ctor writes for m_WeatherAudioEntity.
// - Audio/AudioEngine.h/.cpp and Audio/AEVehicleAudioEntity.cpp
//   reference the class; check for local declarations when
//   integrating.
// - tests/collision_stubs.cpp weak-stubs StaticReset, AddAudioEvent,
//   Service and m_sfRainVolume; tests/test_weather.cpp,
//   test_audio_engine.cpp and test_ae_vehicle_audio.cpp stub some
//   of them. The strong definitions in AEWeatherAudioEntity.cpp
//   must replace those.

class CAEWeatherAudioEntity : public CAEAudioEntity {
public:
    // AEWeatherAudioEntity.h:44, inlined in the original.
    CAEWeatherAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
        m_nLastThunderFrequencyIndex = 0;
    }
    ~CAEWeatherAudioEntity() = default; // inlined

    static void StaticInitialise(); // 0x559508
    static void StaticReset();      // 0x4994A0
    void Service();                 // 0x4994F8
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x499C20
    void AddAudioEvent(int32 event);                    // 0x49A624

    static float m_sfRainVolume;                 // 0x8853D0, init -100
    static int16 m_snLastRainDropSoundID;        // 0x8853D4, init 2
    static CAETwinLoopSoundEntity m_sRainSoundL; // 0xBB6448
    static CAETwinLoopSoundEntity m_sRainSoundR; // 0xBB6510

    int8 m_nLastThunderFrequencyIndex; // 0x90
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEWeatherAudioEntity, 0x98);
VALIDATE_OFFSET(CAEWeatherAudioEntity, m_nLastThunderFrequencyIndex, 0x90);
#pragma GCC diagnostic pop
