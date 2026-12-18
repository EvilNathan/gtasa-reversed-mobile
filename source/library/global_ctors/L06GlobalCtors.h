#pragma once

// L06 global constructors — reimplementation of the 8 remaining
// _GLOBAL__sub_I_* functions of chunk L06_global_ctors from the
// arm64 disassembly of libGTASA.so (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/nm/relocations) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Each function below mirrors one TU's static-initialisation
// function, in the exact store/call order of the original:
//   GlobalSubI_specialfx_cpp      0x239A14 (440 B)
//   GlobalSubI_weather_cpp        0x239CA0 (176 B)
//   GlobalSubI_MemoryMgr_cpp      0x239D50 ( 64 B)
//   GlobalSubI_ProjectileInfo_cpp 0x239DC4 (124 B)
//   GlobalSubI_Weapon_cpp         0x239E40 (172 B)
//   GlobalSubI_WeaponEffects_cpp  0x239EF0 ( 24 B)
//   GlobalSubI_WeaponInfo_cpp     0x239F0C ( 24 B)
//   GlobalSubI_osw_cpp            0x239F24 ( 68 B)
//
// shortcut: objects/ctors already reversed in source/game are
// declared extern here as opaque storage with the exact sizes and
// field offsets the disassembly touches, instead of including the
// game headers (several define conflicting placeholders for the
// same class); upgrade when integrating, by including the canonical
// headers and deleting these declarations.

#include <cstddef>
#include <cstdint>

namespace gtasa_lib_l06 {

// ---- CRGBA (size 0x4; ctor _ZN5CRGBAC1Ehhhh @ 0x6C5998) -----------
struct CRGBA {
    std::uint8_t r, g, b, a;
};
static_assert(sizeof(CRGBA) == 0x4, "CRGBA size");
void CRGBA_ctor(CRGBA* self, std::uint8_t r, std::uint8_t g,
                std::uint8_t b, std::uint8_t a)
    asm("_ZN5CRGBAC1Ehhhh");

// The four file-local mission colours exist once per TU (internal
// linkage, same names, different addresses — TERAMATI via nm):
//   specialfx.cpp      0xCFA4F0/0xCFA4F4/0xCFA4F8/0xCFA4FC
//   weather.cpp        0xD21648/0xD2164C/0xD21650/0xD21654
//   ProjectileInfo.cpp 0xD294F8/0xD294FC/0xD29500/0xD29504
//   Weapon.cpp         0xD2B018/0xD2B01C/0xD2B020/0xD2B024
// They are defined in L06GlobalCtors.cpp with TU-suffixed names
// (the original local symbol names would collide in one TU).
extern CRGBA COLMISSIONMARKER_specialfx, COLMISSIONARROW_specialfx,
    COLMISSIONTUBE_specialfx, COLMISSIONTORUS_specialfx;
extern CRGBA COLMISSIONMARKER_weather, COLMISSIONARROW_weather,
    COLMISSIONTUBE_weather, COLMISSIONTORUS_weather;
extern CRGBA COLMISSIONMARKER_ProjectileInfo, COLMISSIONARROW_ProjectileInfo,
    COLMISSIONTUBE_ProjectileInfo, COLMISSIONTORUS_ProjectileInfo;
extern CRGBA COLMISSIONMARKER_Weapon, COLMISSIONARROW_Weapon,
    COLMISSIONTUBE_Weapon, COLMISSIONTORUS_Weapon;

// ---- specialfx.cpp: C3dMarkers statics ------------------------------
// C3dMarker size 0xB8; m_mat (CMatrix) at +0x00, so the only fields
// the inlined array construction writes are m_mat.m_pRwMat (+0x40)
// and m_mat.m_owner (+0x48) — TERAMATI store offsets/widths, field
// names INFERENSI from Renderer/3dMarkers.h layout.
struct C3dMarkerStorage {
    char pad00[0x40];
    void* mat_pRwMat;        // +0x40
    std::uint32_t mat_owner; // +0x48
    char pad4c[0xB8 - 0x4C];
};
static_assert(sizeof(C3dMarkerStorage) == 0xB8, "C3dMarker size");
static_assert(offsetof(C3dMarkerStorage, mat_pRwMat) == 0x40, "offset");
static_assert(offsetof(C3dMarkerStorage, mat_owner) == 0x48, "offset");

// C3dMarkers::m_aMarkerArray[32] @ 0xCFBB60 (size 0x1700 = 32*0xB8).
extern C3dMarkerStorage m_aMarkerArray[32]
    asm("_ZN10C3dMarkers14m_aMarkerArrayE");
// C3dMarkers::m_colDiamond @ 0xCFD264.
extern CRGBA m_colDiamond asm("_ZN10C3dMarkers12m_colDiamondE");
// CMatrix::~CMatrix @ 0x537438 (called per element by the array dtor).
void CMatrix_dtor(void* self) asm("_ZN7CMatrixD1Ev");
// __cxx_global_array_dtor for specialfx.cpp @ 0x2398D4: destroys
// m_aMarkerArray[31..0] (only the CMatrix subobject has a dtor).
void GlobalArrayDtor_specialfx();

// ---- weather.cpp: CWeather::m_WeatherAudioEntity -------------------
// CAEWeatherAudioEntity size 0x98 @ 0xD21658. Inlined ctor writes
// (TERAMATI): vtable ptr = _ZTV21CAEWeatherAudioEntity+0x10,
// +0x20 qword = 0, +0x90 byte = 0. Field names INFERENSI from
// Audio/AEWeatherAudioEntity.h (ScratchSound.m_pPhysicalEntity,
// m_nLastThunderFrequencyIndex); everything else is left
// uninitialised by the original (quirk).
struct CAEWeatherAudioEntityStorage {
    const void* vtable;      // +0x00
    char pad08[0x20 - 0x08];
    void* scratchPhysical;   // +0x20
    char pad28[0x90 - 0x28];
    std::uint8_t lastThunderIndex; // +0x90
    char pad91[0x98 - 0x91];
};
static_assert(sizeof(CAEWeatherAudioEntityStorage) == 0x98, "size");
extern CAEWeatherAudioEntityStorage m_WeatherAudioEntity
    asm("_ZN8CWeather20m_WeatherAudioEntityE");
extern const char CAEWeatherAudioEntity_vtable[]
    asm("_ZTV21CAEWeatherAudioEntity");
// Registered with __cxa_atexit: the BASE dtor CAEAudioEntity::~
// CAEAudioEntity (D2) @ 0x6F2FA4, not a derived one (TERAMATI).
void CAEAudioEntity_dtor(void* self) asm("_ZN14CAEAudioEntityD2Ev");

// ---- MemoryMgr.cpp: three CMemoryHeap statics + m_idStack ----------
// CMemoryHeap size 0x78; ctor _ZN11CMemoryHeapC1Ev @ 0x6F6B2C.
// No __cxa_atexit registration (TERAMATI: none in the function).
struct CMemoryHeapStorage {
    char bytes[0x78];
};
// Definisi rev-nya di anonymous namespace MemoryMgr.cpp
// (_ZN12_GLOBAL__N_1...); asm label mengikat referensi chunk
// ke storage itu. Label _ZL* lama tidak terdefinisi di
// libgtarev.a sehingga chunk mengikat objek libGTASA.so asli.
extern CMemoryHeapStorage gMainHeap
    asm("_ZN12_GLOBAL__N_19gMainHeapE");                        // 0xD28370
extern CMemoryHeapStorage gSmallHeap
    asm("_ZN12_GLOBAL__N_110gSmallHeapE");                      // 0xD283E8
extern CMemoryHeapStorage gScratchPadHeap
    asm("_ZN12_GLOBAL__N_115gScratchPadHeapE");                 // 0xD28460
void CMemoryHeap_ctor(CMemoryHeapStorage* self)
    asm("_ZN11CMemoryHeapC1Ev");
// CMemoryMgr::m_idStack @ 0xD284E8, size 0x44 (CStack<int,16>);
// only the count at +0x40 is zeroed (TERAMATI).
struct MemIdStackStorage {
    char pad00[0x40];
    std::int32_t count; // +0x40
};
static_assert(sizeof(MemIdStackStorage) == 0x44, "m_idStack size");
extern MemIdStackStorage m_idStack asm("_ZN10CMemoryMgr9m_idStackE");

// ---- Weapon.cpp: CWeapon::ms_PelletTestCol -------------------------
// CColModel size 0x38 @ 0xD2B030; ctor _ZN9CColModelC1Ev @
// 0x3A45A4, dtor _ZN9CColModelD1Ev @ 0x3A45D4 registered atexit.
struct CColModelStorage {
    char bytes[0x38];
};
extern CColModelStorage ms_PelletTestCol
    asm("_ZN7CWeapon16ms_PelletTestColE");
void CColModel_ctor(CColModelStorage* self) asm("_ZN9CColModelC1Ev");
void CColModel_dtor(void* self) asm("_ZN9CColModelD1Ev");

// ---- WeaponEffects.cpp / WeaponInfo.cpp ----------------------------
// Each global ctor does exactly one thing (TERAMATI): register its
// __cxx_global_array_dtor (0x239EEC / 0x239F08, both a bare `ret`)
// via __cxa_atexit(dtor, nullptr, __dso_handle). Which array they
// belong to is BELUM TERBUKTI (empty dtor: elements have trivial
// destruction); no object is constructed in either function.
void GlobalArrayDtor_WeaponEffects();
void GlobalArrayDtor_WeaponInfo();

// ---- osw.cpp --------------------------------------------------------
// AllValidWinJoys @ 0xD3D644, size 0x20: two 0x10-byte entries;
// per entry int32@+0, int16@+4, int8@+6 are zeroed (TERAMATI
// widths/offsets; field names BELUM TERBUKTI).
struct WinJoyEntryStorage {
    std::int32_t field00; // +0x00
    std::int16_t field04; // +0x04
    std::int8_t field06;  // +0x06
    char pad07[0x10 - 0x07];
};
static_assert(sizeof(WinJoyEntryStorage) == 0x10, "entry size");
extern WinJoyEntryStorage AllValidWinJoys[2] asm("AllValidWinJoys");
// MarketingCamBaseRotation @ 0xD3D6B8, size 0x50 = CMatrix; ctor
// inlined: only m_pRwMat (+0x40) = nullptr and m_owner (+0x48) = 0
// are written, the 16 basis floats are left as BSS zero (TERAMATI
// stores; field names INFERENSI from Maths/Matrix.h). CMatrix D1
// is registered with __cxa_atexit.
struct CMatrixStorage {
    char pad00[0x40];
    void* m_pRwMat;        // +0x40
    std::uint32_t m_owner; // +0x48
    char pad4c[0x50 - 0x4C];
};
static_assert(sizeof(CMatrixStorage) == 0x50, "CMatrix size");
extern CMatrixStorage MarketingCamBaseRotation
    asm("MarketingCamBaseRotation");

// ---- the 8 global constructors --------------------------------------
void GlobalSubI_specialfx_cpp() asm("_GLOBAL__sub_I_specialfx.cpp");      // _GLOBAL__sub_I_specialfx.cpp
void GlobalSubI_weather_cpp() asm("_GLOBAL__sub_I_weather.cpp");        // _GLOBAL__sub_I_weather.cpp
void GlobalSubI_MemoryMgr_cpp() asm("_GLOBAL__sub_I_MemoryMgr.cpp");      // _GLOBAL__sub_I_MemoryMgr.cpp
void GlobalSubI_ProjectileInfo_cpp() asm("_GLOBAL__sub_I_ProjectileInfo.cpp"); // _GLOBAL__sub_I_ProjectileInfo.cpp
void GlobalSubI_Weapon_cpp() asm("_GLOBAL__sub_I_Weapon.cpp");         // _GLOBAL__sub_I_Weapon.cpp
void GlobalSubI_WeaponEffects_cpp() asm("_GLOBAL__sub_I_WeaponEffects.cpp");  // _GLOBAL__sub_I_WeaponEffects.cpp
void GlobalSubI_WeaponInfo_cpp() asm("_GLOBAL__sub_I_WeaponInfo.cpp");     // _GLOBAL__sub_I_WeaponInfo.cpp
void GlobalSubI_osw_cpp() asm("_GLOBAL__sub_I_osw.cpp");            // _GLOBAL__sub_I_osw.cpp

} // namespace gtasa_lib_l06
