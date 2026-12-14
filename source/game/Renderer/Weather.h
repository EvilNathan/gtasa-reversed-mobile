#pragma once

#include "../Core/Vector.h"

// CWeather — original in Renderer/weather.cpp (DWARF decl
// Renderer/Weather.h:63, size 0x01, all-static). All 15 ledger
// CWeather functions reimplemented in Weather.cpp from the arm64
// disassembly of the locked target at 0x6F0B1C..0x6F2FA4.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CAEWeatherAudioEntity below is a local opaque copy (size
//   0x98 from nm); Audio/AudioEngine.h declares a static-only
//   class of the same name. One definition must win.
// - TheCamera / g_fx / TempVertexBuffer and the CTimer /
//   CClock / CGame / CTimeCycle / CPostEffects / CCullZones /
//   CCutsceneMgr / CSpecialFX / MobileSettings statics are
//   reached through asm-label externals with minimal local
//   views (fields by offset); fuller declarations exist in
//   Core/Camera.h, Core/Timer.h, Core/Clock.h, Core/Game.h,
//   Fx/Fx.h and HUD/SelectScreen.h. In particular
//   ms_nGameClockSeconds is read as ONE byte here (TERAMATI
//   ldr b at 0x6F0D34) although the symbol is 2 bytes.
// - WeatherTypesList* / Windyness are defined in Weather.cpp
//   (contents TERAMATI in .data); no other TU defines them yet.
//
// Quirks preserved (TERAMATI):
// - AddHeatHaze and AddStreamAfterRain are empty (single ret).
// - Update: WetRoads/Rain/etc. blend old->new over the hour;
//   the weather list only advances when the camera z < 950,
//   and a forced type (>= 0) wins over the list.
// - Update lightning: burst ends when (rand() & 0xF8) <= 0x17,
//   starts when (rand() & 0xFFF8) <= 0xC7; duration is capped
//   at 20 frames and the thunder delay is (20-duration)*150ms.
// - Update: HeatHazeFXControl is left untouched when
//   HeatHaze <= 0; outside the heat-haze hours but before the
//   end hour it is forced to 0 via the just-zeroed control.
// - Update tail: a FindPlayerPed(-1) call whose result is
//   discarded (sunny/cloudy types, outside, not cutscene,
//   task type != 254, frame counter % 8 == 0).
// - AddRain calls FindPlayerPed twice (null check only on the
//   first) and constructs a dead CRGBA(0,0,0,0).
// - RenderRainStreaks: strength moves by 1 per call toward
//   the fog-scaled target; streaks step by 2 when
//   MobileSettings field 0x10 is 0, else by 1; vertex pad/UV
//   fields are never written.
// - ForecastWeather checks count+1 list entries starting at
//   WeatherTypeInList (i from -1), not count.

// CAEWeatherAudioEntity (size 0x98, nm). Local opaque copy,
// see header note. Methods are external (audio entity TU).
class CAEWeatherAudioEntity {
public:
    void AddAudioEvent(int32 event);
    void Service();

private:
    uint8 m_pad[0x98];
};
VALIDATE_SIZE(CAEWeatherAudioEntity, 0x98);

class CWeather {
public:
    // Statics (addresses TERAMATI via nm; .data initial value
    // StreamAfterRainTimer = 800, the rest BSS zero).
    static CAEWeatherAudioEntity m_WeatherAudioEntity; // 0xD21658
    static int16 OldWeatherType;       // 0xD216F0
    static int16 NewWeatherType;       // 0xD216F2
    static int16 ForcedWeatherType;    // 0xD216F4
    static int16 WeatherRegion;        // 0xD216F6
    static int32 WeatherTypeInList;    // 0xD216F8
    static float InterpolationValue;   // 0xD216FC
    static float WetRoads;             // 0xD21700
    static float CloudCoverage;        // 0xD21704
    static float Foggyness;            // 0xD21708
    static float Foggyness_SF;         // 0xD2170C
    static float ExtraSunnyness;       // 0xD21710
    static float UnderWaterness;       // 0xD21714
    static float WaterDepth;           // 0xD21718, unused here
    static float InTunnelness;         // 0xD2171C
    static float Rain;                 // 0xD21720
    static float Sandstorm;            // 0xD21724
    static float Wind;                 // 0xD21728
    static CVector WindDir;            // 0xD2172C
    static float WindClipped;          // 0xD21738
    static float Wavyness;             // 0xD2173C
    static float Rainbow;              // 0xD21740
    static float SunGlare;             // 0xD21744
    static float HeatHaze;             // 0xD21748
    static float HeatHazeFXControl;    // 0xD2174C
    static float WaterFog;             // 0xD21750, unused here
    static float WaterFogFXControl;    // 0xD21754
    static float HeadLightsSpectrum;   // 0xD21758
    static bool LightningBurst;        // 0xD2175C
    static bool LightningFlash;        // 0xD2175D
    static int32 LightningStart;       // 0xD21760, frame counter
    static int32 LightningDuration;    // 0xD21764, frames
    static uint32 WhenToPlayLightningSound; // 0xD21768, ms
    static uint32 LightningFlashLastChange; // 0xD2176C, ms
    static float LightningStartX;      // 0xD21770, unused here
    static float LightningStartY;      // 0xD21774, unused here
    static int32 CurrentRainParticleStrength; // 0xD21778
    static CVector TwisterPos[3];      // 0xD2177C, unused here
    static int32 TwisterIndex;         // 0xD217A0, unused here
    static float Earthquake;           // 0xD217A4, unused here
    static bool bScriptsForceRain;     // 0xD217A8, unused here
    static float TrafficLightsBrightness; // 0xD217AC
    static int32 StreamAfterRainTimer; // 0x88EE1C = 800

    static void Init();   // 0x6F0B1C
    static void Update(); // 0x6F0BD8
    // Null position uses the camera position. Sets
    // WeatherRegion to 0..4 (see Weather.cpp boxes).
    static void UpdateWeatherRegion(CVector* pos); // 0x6F1BDC
    // Region 1=LA, 2=SF, 3=Vegas, 4=Desert, else Default.
    // Returns int8[64] (signed char in the original).
    static int8* FindWeatherTypesList(); // 0x6F1CE8
    static void AddRain();               // 0x6F1D1C
    static void AddHeatHaze();           // 0x6F2304, empty
    static void UpdateInTunnelness();    // 0x6F2308
    static void ForceWeather(int16 type);    // 0x6F24D8
    static void ForceWeatherNow(int16 type); // 0x6F24E8
    static void SetWeatherToAppropriateTypeNow(); // 0x6F2510
    static void ReleaseWeather();        // 0x6F2650
    static void AddStreamAfterRain();    // 0x6F2664, empty
    static void AddSandStormParticles(); // 0x6F2668
    static void RenderRainStreaks();     // 0x6F2808
    // True if type appears in the next count+1 list entries
    // starting at WeatherTypeInList (quirk, see above).
    static bool ForecastWeather(int32 type, int32 count); // 0x6F2F14
};

VALIDATE_SIZE(CWeather, 0x1);
