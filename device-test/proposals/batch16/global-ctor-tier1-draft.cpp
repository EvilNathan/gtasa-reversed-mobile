// Draft spec batch16: 23 global-ctor colours-only tier 1.
// REFERENSI AUDIT SAJA — JANGAN DAFTARKAN. Ke-23 case ini SUDAH
// terintegrasi berklaim DT_TEST di
// device-test/native/tests/test_wave26.cpp (w26_*_colours,
// RunColMissionL03/RunColMissionL04). File ini ekstraksi tabel
// pemetaannya untuk ditinjau; mendaftarkannya lagi = klaim ganda.
// Bukti per ctor: global-ctor-tier1.md di folder ini (disasm
// 124B identik 23/23, 4x CRGBA PLT, tanpa baca state mutable,
// tanpa registrasi; alamat lib ab39a4ce, BUKAN target terkunci
// 12527bfd). Tanpa DT_TEST, tanpa framework — tabel data saja,
// bisa di-syntax-check host mandiri.
#include <cstddef>

namespace batch16_global_ctor_tier1 {

// Urutan warna bersama: MARKER (255,0,0,255), ARROW
// (255,255,0,255), TUBE (255,0,0,100), TORUS (255,0,0,255).
// Objek asli: _ZL16COLMISSIONMARKER +0, _ZL15COLMISSIONARROW +4,
// _ZL14COLMISSIONTUBE +8, _ZL15COLMISSIONTORUS +12 (4B tiap,
// .bss). Normalisasi pointer: tidak ada pointer tersimpan;
// ekspektasi registrasi atexit kosong kedua sisi (teramati via
// GOT patch wave26).
struct L03Spec {
    const char* ctor;          // nama klaim ledger
    unsigned ctorVaddr;        // alamat ctor asli (124B)
    unsigned origObjVaddr;     // MARKER asli; blok kontigu 16B
    std::size_t revGlobalsOffset;  // offsetof Globals colMission*
    // rev: rev__ZN13gtasa_lib_l039g_globalsE + offset, 16B,
    // hook crgbaCtor direkam (expColMissionSeq wave26).
};
struct L04Spec {
    const char* ctor;
    unsigned ctorVaddr;        // 124B
    unsigned origObjVaddr;     // MARKER asli; +4/+8/+12 berikutnya
    const char* revMarker;     // ekspor rev_ penuh, ObjSpec 4B
    const char* revArrow;
    const char* revTube;
    const char* revTorus;
    // rev CRGBA ctor langsung (asm-label _ZN5CRGBAC1Ehhhh).
};

inline constexpr L03Spec kL03[] = {
    {"_GLOBAL__sub_I_CustomBuildingDNPipeline.cpp", 0x232CE8, 0x8EABC8, 76952},
    {"_GLOBAL__sub_I_CustomCarEnvMapPipeline.cpp", 0x232D64, 0x8EABF8, 76968},
    {"_GLOBAL__sub_I_carctrl.cpp", 0x2331A8, 0x976800, 76984},
    {"_GLOBAL__sub_I_entryexits.cpp", 0x233224, 0x981F48, 77000},
    {"_GLOBAL__sub_I_pickups.cpp", 0x2335A0, 0x991AA8, 77016},
    {"_GLOBAL__sub_I_script11.cpp", 0x2337B0, 0xA00231, 77048},
    {"_GLOBAL__sub_I_script12.cpp", 0x23382C, 0xA00241, 77064},
    {"_GLOBAL__sub_I_script13.cpp", 0x2338A8, 0xA00254, 77080},
    {"_GLOBAL__sub_I_script4.cpp", 0x233924, 0xA00274, 77096},
    {"_GLOBAL__sub_I_script6.cpp", 0x2339A0, 0xA00810, 77112},
    {"_GLOBAL__sub_I_script7.cpp", 0x233A1C, 0xA00820, 77128},
    {"_GLOBAL__sub_I_script8.cpp", 0x233A98, 0xA00830, 77144},
    {"_GLOBAL__sub_I_script9.cpp", 0x233B14, 0xA00840, 77160},
};
inline constexpr L04Spec kL04[] = {
    {"_GLOBAL__sub_I_trafficlights.cpp", 0x233BBC, 0xA06238,
     "rev__ZN13gtasa_lib_l0430COLMISSIONMARKER_trafficlightsE",
     "rev__ZN13gtasa_lib_l0429COLMISSIONARROW_trafficlightsE", "rev__ZN13gtasa_lib_l0428COLMISSIONTUBE_trafficlightsE",
     "rev__ZN13gtasa_lib_l0429COLMISSIONTORUS_trafficlightsE"},
    {"_GLOBAL__sub_I_Entity.cpp", 0x234CD4, 0xBC0FAC,
     "rev__ZN13gtasa_lib_l0423COLMISSIONMARKER_EntityE",
     "rev__ZN13gtasa_lib_l0422COLMISSIONARROW_EntityE", "rev__ZN13gtasa_lib_l0421COLMISSIONTUBE_EntityE",
     "rev__ZN13gtasa_lib_l0422COLMISSIONTORUS_EntityE"},
    {"_GLOBAL__sub_I_Game.cpp", 0x234E18, 0xBC2400,
     "rev__ZN13gtasa_lib_l0421COLMISSIONMARKER_GameE",
     "rev__ZN13gtasa_lib_l0420COLMISSIONARROW_GameE", "rev__ZN13gtasa_lib_l0419COLMISSIONTUBE_GameE",
     "rev__ZN13gtasa_lib_l0420COLMISSIONTORUS_GameE"},
    {"_GLOBAL__sub_I_Main.cpp", 0x234F04, 0xBC2764,
     "rev__ZN13gtasa_lib_l0421COLMISSIONMARKER_MainE",
     "rev__ZN13gtasa_lib_l0420COLMISSIONARROW_MainE", "rev__ZN13gtasa_lib_l0419COLMISSIONTUBE_MainE",
     "rev__ZN13gtasa_lib_l0420COLMISSIONTORUS_MainE"},
    {"_GLOBAL__sub_I_Renderer.cpp", 0x235240, 0xBCF8C0,
     "rev__ZN13gtasa_lib_l0425COLMISSIONMARKER_RendererE",
     "rev__ZN13gtasa_lib_l0424COLMISSIONARROW_RendererE", "rev__ZN13gtasa_lib_l0423COLMISSIONTUBE_RendererE",
     "rev__ZN13gtasa_lib_l0424COLMISSIONTORUS_RendererE"},
    {"_GLOBAL__sub_I_Timer.cpp", 0x235A2C, 0xBDC548,
     "rev__ZN13gtasa_lib_l0422COLMISSIONMARKER_TimerE",
     "rev__ZN13gtasa_lib_l0421COLMISSIONARROW_TimerE", "rev__ZN13gtasa_lib_l0420COLMISSIONTUBE_TimerE",
     "rev__ZN13gtasa_lib_l0421COLMISSIONTORUS_TimerE"},
    {"_GLOBAL__sub_I_NetMessages.cpp", 0x2365BC, 0xC31CCC,
     "rev__ZN13gtasa_lib_l0428COLMISSIONMARKER_NetMessagesE",
     "rev__ZN13gtasa_lib_l0427COLMISSIONARROW_NetMessagesE", "rev__ZN13gtasa_lib_l0426COLMISSIONTUBE_NetMessagesE",
     "rev__ZN13gtasa_lib_l0427COLMISSIONTORUS_NetMessagesE"},
    {"_GLOBAL__sub_I_network.cpp", 0x236638, 0xC31CDC,
     "rev__ZN13gtasa_lib_l0424COLMISSIONMARKER_networkE",
     "rev__ZN13gtasa_lib_l0423COLMISSIONARROW_networkE", "rev__ZN13gtasa_lib_l0422COLMISSIONTUBE_networkE",
     "rev__ZN13gtasa_lib_l0423COLMISSIONTORUS_networkE"},
    {"_GLOBAL__sub_I_HandObject.cpp", 0x2366F4, 0xC326F4,
     "rev__ZN13gtasa_lib_l0427COLMISSIONMARKER_HandObjectE",
     "rev__ZN13gtasa_lib_l0426COLMISSIONARROW_HandObjectE", "rev__ZN13gtasa_lib_l0425COLMISSIONTUBE_HandObjectE",
     "rev__ZN13gtasa_lib_l0426COLMISSIONTORUS_HandObjectE"},
    {"_GLOBAL__sub_I_Object.cpp", 0x236770, 0xC32704,
     "rev__ZN13gtasa_lib_l0423COLMISSIONMARKER_ObjectE",
     "rev__ZN13gtasa_lib_l0422COLMISSIONARROW_ObjectE", "rev__ZN13gtasa_lib_l0421COLMISSIONTUBE_ObjectE",
     "rev__ZN13gtasa_lib_l0422COLMISSIONTORUS_ObjectE"},
};
static_assert(sizeof(kL03) / sizeof(kL03[0]) == 13, "L03 13");
static_assert(sizeof(kL04) / sizeof(kL04[0]) == 10, "L04 10");

}  // namespace batch16_global_ctor_tier1

