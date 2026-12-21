// L06 global constructors — see L06GlobalCtors.h for provenance.
// Store/call order in every function follows the original
// disassembly instruction for instruction.

#include "L06GlobalCtors.h"

extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* dso);
extern "C" void* __dso_handle;

namespace gtasa_lib_l06 {

// File-local mission colours, one set per TU (see header). Values
// are identical in all four TUs (TERAMATI ctor arguments):
//   MARKER (255,0,0,255)  ARROW (255,255,0,255)
//   TUBE   (255,0,0,100)  TORUS (255,0,0,255)
CRGBA COLMISSIONMARKER_specialfx, COLMISSIONARROW_specialfx,
    COLMISSIONTUBE_specialfx, COLMISSIONTORUS_specialfx;
CRGBA COLMISSIONMARKER_weather, COLMISSIONARROW_weather,
    COLMISSIONTUBE_weather, COLMISSIONTORUS_weather;
CRGBA COLMISSIONMARKER_ProjectileInfo, COLMISSIONARROW_ProjectileInfo,
    COLMISSIONTUBE_ProjectileInfo, COLMISSIONTORUS_ProjectileInfo;
CRGBA COLMISSIONMARKER_Weapon, COLMISSIONARROW_Weapon,
    COLMISSIONTUBE_Weapon, COLMISSIONTORUS_Weapon;

// Storage osw.cpp yang definisinya tidak ada di TU game mana
// pun (TERAMATI: simbol undefined di libgtarev.a, sehingga
// referensi chunk mengikat objek libGTASA.so asli dan
// rev_AllValidWinJoys/rev_MarketingCamBaseRotation adapter
// wave26 tidak ada). Ukuran symtab asli persis (0x20/0x50),
// inisial .bss nol seperti aslinya.
WinJoyEntryStorage AllValidWinJoys[2];       // 0xD3D644
CMatrixStorage MarketingCamBaseRotation;     // 0xD3D6B8

namespace {
void ConstructMissionColours(CRGBA& marker, CRGBA& arrow, CRGBA& tube,
                             CRGBA& torus) {
    CRGBA_ctor(&marker, 255, 0, 0, 255);
    CRGBA_ctor(&arrow, 255, 255, 0, 255);
    CRGBA_ctor(&tube, 255, 0, 0, 100);
    CRGBA_ctor(&torus, 255, 0, 0, 255);
}
} // namespace

// __cxx_global_array_dtor @ 0x2398D4 (specialfx.cpp): CMatrix
// dtor on the matrix subobject (+0x40) of m_aMarkerArray[31]
// down to [0], fully unrolled in the original (TERAMATI
// disasm ab39a4ce: first call arg = base+0x1648 =
// 31*0xB8+0x40, stride -0xB8; batch_gameother audit fix --
// the element base itself was passed before).
void GlobalArrayDtor_specialfx() {
    for (int i = 31; i >= 0; --i)
        CMatrix_dtor(reinterpret_cast<char*>(&m_aMarkerArray[i]) +
                     0x40);
}

// _GLOBAL__sub_I_specialfx.cpp @ 0x239A14.
void GlobalSubI_specialfx_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_specialfx,
                            COLMISSIONARROW_specialfx,
                            COLMISSIONTUBE_specialfx,
                            COLMISSIONTORUS_specialfx);
    // Inlined construction of m_aMarkerArray[32]: per element only
    // m_mat.m_pRwMat = nullptr and m_mat.m_owner = 0 are written;
    // the rest stays BSS zero (TERAMATI, unrolled in original).
    for (int i = 0; i < 32; ++i) {
        m_aMarkerArray[i].mat_pRwMat = nullptr;
        m_aMarkerArray[i].mat_owner = 0;
    }
    // Quirk (TERAMATI): the array dtor is registered BEFORE
    // m_colDiamond is constructed, with a null argument.
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(
                     &GlobalArrayDtor_specialfx),
                 nullptr, __dso_handle);
    CRGBA_ctor(&m_colDiamond, 255, 255, 255, 255);
}

// _GLOBAL__sub_I_weather.cpp @ 0x239CA0.
void GlobalSubI_weather_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_weather,
                            COLMISSIONARROW_weather,
                            COLMISSIONTUBE_weather,
                            COLMISSIONTORUS_weather);
    // Inlined CAEWeatherAudioEntity ctor, original store order:
    // +0x20, vtable, +0x90 (TERAMATI). No other field is written.
    m_WeatherAudioEntity.scratchPhysical = nullptr;
    m_WeatherAudioEntity.vtable = CAEWeatherAudioEntity_vtable + 0x10;
    m_WeatherAudioEntity.lastThunderIndex = 0;
    __cxa_atexit(&CAEAudioEntity_dtor, &m_WeatherAudioEntity,
                 __dso_handle);
}

// _GLOBAL__sub_I_MemoryMgr.cpp @ 0x239D50. No atexit registration.
void GlobalSubI_MemoryMgr_cpp() {
    CMemoryHeap_ctor(&gMainHeap);
    CMemoryHeap_ctor(&gSmallHeap);
    CMemoryHeap_ctor(&gScratchPadHeap);
    m_idStack.count = 0;
}

// _GLOBAL__sub_I_ProjectileInfo.cpp @ 0x239DC4: colours only.
void GlobalSubI_ProjectileInfo_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_ProjectileInfo,
                            COLMISSIONARROW_ProjectileInfo,
                            COLMISSIONTUBE_ProjectileInfo,
                            COLMISSIONTORUS_ProjectileInfo);
}

// _GLOBAL__sub_I_Weapon.cpp @ 0x239E40.
void GlobalSubI_Weapon_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Weapon,
                            COLMISSIONARROW_Weapon,
                            COLMISSIONTUBE_Weapon,
                            COLMISSIONTORUS_Weapon);
    CColModel_ctor(&ms_PelletTestCol);
    __cxa_atexit(&CColModel_dtor, &ms_PelletTestCol, __dso_handle);
}

// __cxx_global_array_dtor @ 0x239EEC / 0x239F08: bare `ret`.
void GlobalArrayDtor_WeaponEffects() { asm volatile("" ::: "memory"); }
void GlobalArrayDtor_WeaponInfo() { asm volatile("" ::: "memory"); }

// _GLOBAL__sub_I_WeaponEffects.cpp @ 0x239EF0.
void GlobalSubI_WeaponEffects_cpp() {
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(
                     &GlobalArrayDtor_WeaponEffects),
                 nullptr, __dso_handle);
}

// _GLOBAL__sub_I_WeaponInfo.cpp @ 0x239F0C.
void GlobalSubI_WeaponInfo_cpp() {
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(
                     &GlobalArrayDtor_WeaponInfo),
                 nullptr, __dso_handle);
}

// _GLOBAL__sub_I_osw.cpp @ 0x239F24. Store order as in the
// original: entry 0 fields, entry 1 fields, then the matrix.
void GlobalSubI_osw_cpp() {
    AllValidWinJoys[0].field06 = 0;
    AllValidWinJoys[0].field04 = 0;
    AllValidWinJoys[0].field00 = 0;
    AllValidWinJoys[1].field06 = 0;
    AllValidWinJoys[1].field04 = 0;
    AllValidWinJoys[1].field00 = 0;
    // Inlined CMatrix ctor for MarketingCamBaseRotation.
    MarketingCamBaseRotation.m_pRwMat = nullptr;
    MarketingCamBaseRotation.m_owner = 0;
    __cxa_atexit(&CMatrix_dtor, &MarketingCamBaseRotation, __dso_handle);
}

} // namespace gtasa_lib_l06
