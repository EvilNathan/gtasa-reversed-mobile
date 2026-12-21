// L04 global constructors — see L04GlobalCtors.h for provenance.
// Store/call order in every function follows the original
// disassembly instruction for instruction; comments give the
// original address and what is constructed. Float constants are
// written as their exact bit patterns (TERAMATI immediates /
// .rodata words) with the decoded value in the comment.

#include "L04GlobalCtors.h"

#include <cstdlib>
#include <cstring>

extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* dso);
extern "C" void* __dso_handle;

namespace gtasa_lib_l04 {

#define L04_DEFINE_COLOURS(tu)                                           \
    CRGBA COLMISSIONMARKER_##tu, COLMISSIONARROW_##tu,                   \
        COLMISSIONTUBE_##tu, COLMISSIONTORUS_##tu
L04_DEFINE_COLOURS(trafficlights);
L04_DEFINE_COLOURS(Entity);
L04_DEFINE_COLOURS(Game);
L04_DEFINE_COLOURS(Main);
L04_DEFINE_COLOURS(player);
L04_DEFINE_COLOURS(Renderer);
L04_DEFINE_COLOURS(Timer);
L04_DEFINE_COLOURS(Radar);
L04_DEFINE_COLOURS(NetMessages);
L04_DEFINE_COLOURS(network);
L04_DEFINE_COLOURS(HandObject);
L04_DEFINE_COLOURS(Object);
#undef L04_DEFINE_COLOURS

Storage<1008008> ms_atomicModelStore;
Storage<5608> ms_damageAtomicModelStore;
Storage<88> ms_lodModelStore;
Storage<13528> ms_timeModelStore;
Storage<88> ms_lodTimeModelStore;
Storage<4496> ms_weaponModelStore;
Storage<7368> ms_clumpModelStore;
Storage<362952> ms_vehicleModelStore;
Storage<33368> ms_pedModelStore;
Storage<6408> ms_2dEffectStore;
Storage<12> vecPedPosEst;
Storage<12> vecPedPosTrend;
Storage<12> vecHeadCamOffset;
Storage<8> vecDebug;
Storage<12> NullVec;
Storage<8> writeBuf;
Storage<120> gOldClothesState;
Storage<56> gOctTree;
Storage<24> gPlayerImageDir;
Storage<32> gOctTreePool;
// Storage global game yang definisinya tidak ada di TU game
// mana pun (TERAMATI: simbol undefined di libgtarev.a, sehingga
// referensi chunk mengikat objek libGTASA.so asli saat link
// libdtrev). Didefinisikan di sini dengan ukuran symtab persis;
// inisial .bss nol seperti aslinya.
Storage<12112> AudioEngine;
Storage<8> circleTex;
Storage<3368> gFireManager;
Storage<16624> g_furnitureMan;
Storage<7168> g_subGroupStore;
Storage<8192> g_furnitureStore;
Storage<21312> g_interiorMan;
Storage<31776> g_procObjMan;
// Sisa kelas yang sama (audit storage rev tak terdefinisi):
// direferensi chunk ini + adapter wave26 (rev_HudColour,
// rev_g_breakMan) tetapi belum terdefinisi di TU mana pun.
// Ukuran/alamat symtab asli: CloudColor 0xC1DE38/4,
// HudColour 0xC20E91/64 (asli tak sejajar; storage rev
// alignas(8) dari Storage<>), LookatOffset 0xBBB808/12,
// StoreMatrixForMirror 0xBBB9B8/80, g_breakMan 0xC31CF0/2560.
Storage<4> CloudColor;
Storage<64> HudColour;
Storage<12> LookatOffset;
Storage<80> StoreMatrixForMirror;
Storage<2560> g_breakMan;

namespace {

template <std::size_t N>
char* B(Storage<N>& s) {
    return s.bytes;
}
void Put8(char* base, std::size_t off, std::uint8_t v) {
    std::memcpy(base + off, &v, 1);
}
void Put16(char* base, std::size_t off, std::uint16_t v) {
    std::memcpy(base + off, &v, 2);
}
void Put32(char* base, std::size_t off, std::uint32_t v) {
    std::memcpy(base + off, &v, 4);
}
void Put64(char* base, std::size_t off, std::uint64_t v) {
    std::memcpy(base + off, &v, 8);
}
void PutPtr(char* base, std::size_t off, const void* v) {
    std::memcpy(base + off, &v, sizeof(v));
}
void PutBytes(char* base, std::size_t off, const void* src, std::size_t n) {
    std::memcpy(base + off, src, n);
}
// Four consecutive float bit patterns (one 16-byte NEON store).
void PutF32x4(char* base, std::size_t off, std::uint32_t a, std::uint32_t b,
              std::uint32_t c, std::uint32_t d) {
    Put32(base, off, a);
    Put32(base, off + 4, b);
    Put32(base, off + 8, c);
    Put32(base, off + 12, d);
}
void Atexit(void (*fn)(void*), void* arg) {
    __cxa_atexit(fn, arg, __dso_handle);
}
void AtexitArray(void (*fn)()) {
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(fn), nullptr,
                 __dso_handle);
}
void ConstructMissionColours(CRGBA& marker, CRGBA& arrow, CRGBA& tube,
                             CRGBA& torus) {
    CRGBA_ctor(&marker, 255, 0, 0, 255);
    CRGBA_ctor(&arrow, 255, 255, 0, 255);
    CRGBA_ctor(&tube, 255, 0, 0, 100);
    CRGBA_ctor(&torus, 255, 0, 0, 255);
}

} // namespace

// _GLOBAL__sub_I_trafficlights.cpp @ 0x233BBC: colours only,
// no atexit registration (TERAMATI).
void GlobalSubI_trafficlights_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_trafficlights,
                            COLMISSIONARROW_trafficlights,
                            COLMISSIONTUBE_trafficlights,
                            COLMISSIONTORUS_trafficlights);
}

// _GLOBAL__sub_I_fx.cpp @ 0x233C38: inlined Fx_c ctor — only the
// List_c subobject at g_fx+0x88 is constructed (TERAMATI); the
// rest of the 168-byte object is left as BSS. Fx_c D2 registered.
void GlobalSubI_fx_cpp() {
    List_c_ctor(B(g_fx) + 0x88);
    Atexit(&Fx_c_dtor, B(g_fx));
}

// _GLOBAL__sub_I_fxManager.cpp @ 0x233C74: inlined FxManager_c
// ctor — List_c at +0x00/+0x18/+0x38, FxSphere_c at +0x68,
// FxMemoryPool_c at +0x100, qword at +0x30 zeroed AFTER those
// constructions (TERAMATI order). FxManager_c D2 registered.
void GlobalSubI_fxManager_cpp() {
    List_c_ctor(B(g_fxMan) + 0x00);
    List_c_ctor(B(g_fxMan) + 0x18);
    List_c_ctor(B(g_fxMan) + 0x38);
    FxSphere_c_ctor(B(g_fxMan) + 0x68);
    FxMemoryPool_c_ctor(B(g_fxMan) + 0x100);
    Put64(B(g_fxMan), 0x30, 0);
    Atexit(&FxManager_c_dtor, B(g_fxMan));
}

// Events.cpp array destructors @ 0x233CD4 / 0x233E94. Element
// layout (TERAMATI): friends 8 x 0x18 {ptr@0, ptr@8, int32@0x10},
// group 8 x 0x20 {ptr@0, ptr@0x10, int32@0x18}. Reverse order;
// per element: CEntity::CleanUpOldReference(ptr, &ptr) if ptr,
// virtual call through (*ptr)[1] if second ptr, both fields
// zeroed, int32 set to -1 — with the original's delayed -1 store
// (element i+1's -1 is written just before element i is cleaned
// up, element 0's after the loop).
namespace {
void DestroyInformEvents(char* base, std::size_t stride,
                         std::size_t secondPtrOff, std::size_t intOff) {
    for (int i = 7; i >= 0; --i) {
        char* elem = base + static_cast<std::size_t>(i) * stride;
        if (i < 7)
            Put32(elem + stride, intOff, 0xFFFFFFFFu); // -1
        void* first = nullptr;
        std::memcpy(&first, elem, sizeof(first));
        if (first) {
            CEntity_CleanUpOldReference(
                first, reinterpret_cast<void**>(elem));
            PutPtr(elem, 0, nullptr);
        }
        void* second = nullptr;
        std::memcpy(&second, elem + secondPtrOff, sizeof(second));
        if (second) {
            // blr through vtable slot at +8 (TERAMATI).
            void* vtable = nullptr;
            std::memcpy(&vtable, second, sizeof(vtable));
            void (*fn)(void*) = nullptr;
            std::memcpy(&fn, static_cast<char*>(vtable) + 8, sizeof(fn));
            fn(second);
            PutPtr(elem, secondPtrOff, nullptr);
        }
    }
    Put32(base, intOff, 0xFFFFFFFFu); // -1
}
} // namespace
void GlobalArrayDtor_Events_friends() {
    DestroyInformEvents(B(ms_informFriendsEvents), 0x18, 0x8, 0x10);
}
void GlobalArrayDtor_Events_group() {
    DestroyInformEvents(B(ms_informGroupEvents), 0x20, 0x10, 0x18);
}

// _GLOBAL__sub_I_Events.cpp @ 0x234054: both queues value-init
// inlined. Friends: per element qwords @0/@8 zero, int32@0x10=-1
// (unrolled, TERAMATI). Group: int32@0x18=-1 for all 8 first,
// then qword@0 zero for all 8; qword@0x10 is NOT written (quirk:
// left as BSS zero). Each array dtor registered right after its
// array is initialised, with a null argument.
void GlobalSubI_Events_cpp() {
    for (int i = 0; i < 8; ++i) {
        char* elem = B(ms_informFriendsEvents) + i * 0x18;
        Put64(elem, 0x00, 0);
        Put64(elem, 0x08, 0);
        Put32(elem, 0x10, 0xFFFFFFFFu); // -1
    }
    AtexitArray(&GlobalArrayDtor_Events_friends);
    for (int i = 0; i < 8; ++i)
        Put32(B(ms_informGroupEvents) + i * 0x20, 0x18, 0xFFFFFFFFu);
    for (int i = 0; i < 8; ++i)
        Put64(B(ms_informGroupEvents) + i * 0x20, 0x00, 0);
    AtexitArray(&GlobalArrayDtor_Events_group);
}

// _GLOBAL__sub_I_ModelInfo.cpp @ 0x23414C: nine CStore<T,N>
// objects, in this order (TERAMATI). Per store: element ctor
// (CBaseModelInfo C2, except CVehicleModelInfo C1) on each of the
// N elements at store+8+i*stride, vtable ptr overwritten with
// the derived vtable+0x10 (except vehicle, whose ctor sets it),
// extra field writes noted below, count int32 at store+0 zeroed
// AFTER the elements, then the CStore dtor registered atexit
// with the store as argument.
namespace {
template <std::size_t N>
void ConstructModelStore(Storage<N>& store, int count, std::size_t stride,
                         const char* vtable, void (*dtor)(void*),
                         int extraKind) {
    for (int i = 0; i < count; ++i) {
        char* elem = B(store) + 8 + static_cast<std::size_t>(i) * stride;
        if (extraKind == 3) { // vehicle: full ctor, no vtable store
            CVehicleModelInfo_ctor(elem);
            continue;
        }
        CBaseModelInfo_ctor(elem);
        PutPtr(elem, 0, vtable + 0x10);
        if (extraKind == 1) // time/lod-time: int16 @+0x4A = -1
            Put16(elem, 0x4A, 0xFFFFu);
        if (extraKind == 2) // ped: qword @+0x60 = 0
            Put64(elem, 0x60, 0);
    }
    Put32(B(store), 0, 0); // count
    Atexit(dtor, B(store));
}
} // namespace
void GlobalSubI_ModelInfo_cpp() {
    ConstructModelStore(ms_atomicModelStore, 14000, 0x48,
                        vtable_CAtomicModelInfo,
                        &CStore_CAtomicModelInfo_dtor, 0);
    ConstructModelStore(ms_damageAtomicModelStore, 70, 0x50,
                        vtable_CDamageAtomicModelInfo,
                        &CStore_CDamageAtomicModelInfo_dtor, 0);
    // lod store (1 element): original order is ctor, then
    // int32@+0x50=0, count=0, vtable store (TERAMATI).
    CBaseModelInfo_ctor(B(ms_lodModelStore) + 8);
    Put32(B(ms_lodModelStore), 0x50, 0);
    Put32(B(ms_lodModelStore), 0, 0);
    PutPtr(B(ms_lodModelStore), 8, vtable_CLodAtomicModelInfo + 0x10);
    Atexit(&CStore_CLodAtomicModelInfo_dtor, B(ms_lodModelStore));
    ConstructModelStore(ms_timeModelStore, 169, 0x50,
                        vtable_CTimeModelInfo, &CStore_CTimeModelInfo_dtor,
                        1);
    // lod-time store (1 element): ctor, int32@+0x50=0,
    // int16@+0x56=-1 (element+0x4A), count=0, vtable (TERAMATI).
    CBaseModelInfo_ctor(B(ms_lodTimeModelStore) + 8);
    Put32(B(ms_lodTimeModelStore), 0x50, 0);
    Put16(B(ms_lodTimeModelStore), 0x56, 0xFFFFu);
    Put32(B(ms_lodTimeModelStore), 0, 0);
    PutPtr(B(ms_lodTimeModelStore), 8, vtable_CLodTimeModelInfo + 0x10);
    Atexit(&CStore_CLodTimeModelInfo_dtor, B(ms_lodTimeModelStore));
    ConstructModelStore(ms_weaponModelStore, 51, 0x58,
                        vtable_CWeaponModelInfo,
                        &CStore_CWeaponModelInfo_dtor, 0);
    ConstructModelStore(ms_clumpModelStore, 92, 0x50,
                        vtable_CClumpModelInfo,
                        &CStore_CClumpModelInfo_dtor, 0);
    ConstructModelStore(ms_vehicleModelStore, 212, 0x6B0, nullptr,
                        &CStore_CVehicleModelInfo_dtor, 3);
    ConstructModelStore(ms_pedModelStore, 278, 0x78,
                        vtable_CPedModelInfo, &CStore_CPedModelInfo_dtor,
                        2);
    // Finally only the count of ms_2dEffectStore is zeroed; its
    // elements are not constructed and no dtor is registered
    // (TERAMATI — trivially destructible elements, INFERENSI).
    Put32(B(ms_2dEffectStore), 0, 0);
}

// _GLOBAL__sub_I_ModelInfoAccel.cpp @ 0x234430: inlined ctor of
// gModelInfoAccelerator (32 B): int16@+8, int16@+0x1E, qword@0,
// int8@+0xA zeroed, in that order; rest untouched. No atexit.
void GlobalSubI_ModelInfoAccel_cpp() {
    Put16(B(gModelInfoAccelerator), 0x08, 0);
    Put16(B(gModelInfoAccelerator), 0x1E, 0);
    Put64(B(gModelInfoAccelerator), 0x00, 0);
    Put8(B(gModelInfoAccelerator), 0x0A, 0);
}

// _GLOBAL__sub_I_VehicleModelInfo.cpp @ 0x23444C: only the
// dword at ms_linkedUpgrades+0x78 is zeroed (str wzr; object is
// 0x7C bytes, so a qword store would write 4B past it). No atexit.
void GlobalSubI_VehicleModelInfo_cpp() {
    Put32(B(ms_linkedUpgrades), 0x78, 0);
}

// AnimManager array dtor @ 0x23445C: CAnimBlendHierarchy D1 on
// ms_aAnimations[2499..0], stride 0x28 (TERAMATI).
void GlobalArrayDtor_AnimManager() {
    for (int i = 2499; i >= 0; --i)
        CAnimBlendHierarchy_dtor(B(ms_aAnimations) + i * 0x28);
}

// _GLOBAL__sub_I_AnimManager.cpp @ 0x2344A4: 2500
// CAnimBlendHierarchy ctors (stride 0x28), array dtor registered
// (null arg), then ms_aAnimBlocks: 180 entries stride 0x20 with
// int8@0 and int16@0x12 zeroed, then qword at ms_animCache+0x60
// zeroed. No other atexit registration (TERAMATI).
void GlobalSubI_AnimManager_cpp() {
    for (int i = 0; i < 2500; ++i)
        CAnimBlendHierarchy_ctor(B(ms_aAnimations) + i * 0x28);
    AtexitArray(&GlobalArrayDtor_AnimManager);
    for (int i = 0; i < 180; ++i) {
        char* elem = B(ms_aAnimBlocks) + i * 0x20;
        Put8(elem, 0x00, 0);
        Put16(elem, 0x12, 0);
    }
    Put64(B(ms_animCache), 0x60, 0);
}

// _GLOBAL__sub_I_AEAudioHardwarePC.cpp @ 0x234528: inlined
// CAEAudioHardware ctor (3480 B) then AESmoothFadeThread.
// Order (TERAMATI): CAEStreamThread ctor at +0xBA0 first; then
// the field stores below (floats: -1000.0f = 0xC47A0000,
// 1.0f = 0x3F800000); memset(+0x210, 0xFF, 0x4B0) in the middle
// of the stores; CAEAudioHardware D2 registered; then
// CAESmoothFadeThread ctor + its D1 registered.
void GlobalSubI_AEAudioHardwarePC_cpp() {
    char* hw = B(AEAudioHardware);
    CAEStreamThread_ctor(hw + 0xBA0);
    Put64(hw, 0x36, 0);
    Put32(hw, 0x3E, 0);
    Put64(hw, 0x7C, 0);
    Put32(hw, 0x84, 0);
    // 16-byte zero stores at +0x26/+0x16/+0x06/+0x6C/+0x5C/+0x4C.
    PutF32x4(hw, 0x26, 0, 0, 0, 0);
    PutF32x4(hw, 0x16, 0, 0, 0, 0);
    PutF32x4(hw, 0x06, 0, 0, 0, 0);
    PutF32x4(hw, 0x6C, 0, 0, 0, 0);
    PutF32x4(hw, 0x5C, 0, 0, 0, 0);
    PutF32x4(hw, 0x4C, 0, 0, 0, 0);
    // Seven {-1000,-1000,-1000,-1000} at +0x88..+0xE8 step 0x10,
    // interleaved with seven {1,1,1,1} at +0x178..+0x1D8.
    for (int i = 0; i < 7; ++i) {
        PutF32x4(hw, 0x88 + i * 0x10, 0xC47A0000u, 0xC47A0000u,
                 0xC47A0000u, 0xC47A0000u);
        PutF32x4(hw, 0x178 + i * 0x10, 0x3F800000u, 0x3F800000u,
                 0x3F800000u, 0x3F800000u);
    }
    Put32(hw, 0x1E8, 0x3F800000u); // 1.0f
    Put32(hw, 0x0F8, 0xC47A0000u); // -1000.0f
    Put32(hw, 0x0FC, 0xC47A0000u);
    Put32(hw, 0x1EC, 0x3F800000u);
    std::memset(hw + 0x210, 0xFF, 0x4B0);
    Put16(hw, 0x48, 0);
    Put8(hw, 0x05, 0xFF);
    PutF32x4(hw, 0x1F0, 0x3F800000u, 0x3F800000u, 0x3F800000u,
             0x3F800000u);
    Put32(hw, 0x200, 0x3F800000u);
    Put32(hw, 0x204, 0x3F800000u);
    Put32(hw, 0x44, 0xFFFFD8F0u); // -10000
    Put16(hw, 0x00, 0);
    Atexit(&CAEAudioHardware_dtor, hw);
    CAESmoothFadeThread_ctor(B(AESmoothFadeThread));
    Atexit(&CAESmoothFadeThread_dtor, B(AESmoothFadeThread));
}

// _GLOBAL__sub_I_AEDataStream.cpp @ 0x23466C (12 B): tail call
// AEStreamTransformer.Initialise() — the object is not
// constructed here and nothing is registered (TERAMATI).
void GlobalSubI_AEDataStream_cpp() {
    CAEStreamTransformer_Initialise(B(AEStreamTransformer));
}

// _GLOBAL__sub_I_AEPedSpeechAudioEntity.cpp @ 0x23467C: only
// registers its __cxx_global_array_dtor @ 0x234678 (bare ret)
// with a null argument; no object is constructed (TERAMATI).
// Which array it belongs to is BELUM TERBUKTI.
void GlobalArrayDtor_AEPedSpeech() { asm volatile("" ::: "memory"); }
void GlobalSubI_AEPedSpeechAudioEntity_cpp() {
    AtexitArray(&GlobalArrayDtor_AEPedSpeech);
}

// _GLOBAL__sub_I_AESoundManager.cpp @ 0x234694: inlined ctor —
// 150 iterations zeroing qwords at +0x18+i*0x100 and
// +0x98+i*0x100 (300 slots stride 0x80, INFERENSI); nothing
// else in the 39648-byte object is written. D2 registered.
void GlobalSubI_AESoundManager_cpp() {
    for (int i = 0; i < 150; ++i) {
        Put64(B(AESoundManager), 0x18 + i * 0x100, 0);
        Put64(B(AESoundManager), 0x98 + i * 0x100, 0);
    }
    Atexit(&CAESoundManager_dtor, B(AESoundManager));
}

// _GLOBAL__sub_I_AEStreamingChannel.cpp @ 0x2346D4:
// writeBuf = malloc(0x90000); result stored unchecked
// (TERAMATI). No atexit registration.
void GlobalSubI_AEStreamingChannel_cpp() {
    void* buf = std::malloc(0x90000);
    PutPtr(B(writeBuf), 0, buf);
}

// _GLOBAL__sub_I_AEWeatherAudioEntity.cpp @ 0x2346F4: inlined
// CAETwinLoopSoundEntity ctor for m_sRainSoundL then R, in
// original store order per object: qword@+0x20=0, int16@+0xA0=0,
// vtable@0 = _ZTV22CAETwinLoopSoundEntity+0x10, qwords@+0xB8/
// +0xC0=0; the D1 dtor is registered after each object
// (TERAMATI). Rest of each 200-byte object untouched.
namespace {
void ConstructTwinLoopSound(char* obj) {
    Put64(obj, 0x20, 0);
    Put16(obj, 0xA0, 0);
    PutPtr(obj, 0x00, vtable_CAETwinLoopSoundEntity + 0x10);
    Put64(obj, 0xB8, 0);
    Put64(obj, 0xC0, 0);
}
} // namespace
void GlobalSubI_AEWeatherAudioEntity_cpp() {
    ConstructTwinLoopSound(B(m_sRainSoundL));
    Atexit(&CAETwinLoopSoundEntity_dtor, B(m_sRainSoundL));
    ConstructTwinLoopSound(B(m_sRainSoundR));
    Atexit(&CAETwinLoopSoundEntity_dtor, B(m_sRainSoundR));
}

// _GLOBAL__sub_I_AudioEngine.cpp @ 0x234774: inlined
// CAudioEngine ctor (12112 B). Sub-object vtables (TERAMATI):
// +0xB8 CAEFrontendAudioEntity, +0x170/+0x238
// CAETwinLoopSoundEntity, +0x300 CAEScriptAudioEntity,
// +0x470/+0x2EB0 CAEDoorAudioEntity, +0x510
// CAEExplosionAudioEntity, +0x5A8 CAECollisionAudioEntity
// (all stored as vtable+0x10); CAEPedlessSpeechAudioEntity ctor
// at +0x2D50; the zero stores and the 1.0f pair at +0x398 below
// are the only other writes. CAudioEngine D2 registered last.
void GlobalSubI_AudioEngine_cpp() {
    char* e = B(AudioEngine);
    Put64(e, 0x398, 0x3F80000000000000ull); // {0.0f, 1.0f} pair
    PutPtr(e, 0x0B8, vtable_CAEFrontendAudioEntity + 0x10);
    PutPtr(e, 0x170, vtable_CAETwinLoopSoundEntity + 0x10);
    PutPtr(e, 0x238, vtable_CAETwinLoopSoundEntity + 0x10);
    PutPtr(e, 0x300, vtable_CAEScriptAudioEntity + 0x10);
    PutPtr(e, 0x510, vtable_CAEExplosionAudioEntity + 0x10);
    Put64(e, 0x0D8, 0);
    Put64(e, 0x190, 0);
    Put16(e, 0x210, 0);
    PutPtr(e, 0x5A8, vtable_CAECollisionAudioEntity + 0x10);
    Put64(e, 0x230, 0);
    Put64(e, 0x228, 0);
    Put64(e, 0x258, 0);
    Put16(e, 0x2D8, 0);
    Put64(e, 0x2F8, 0);
    Put64(e, 0x2F0, 0);
    Put64(e, 0x320, 0);
    Put64(e, 0x490, 0);
    Put64(e, 0x500, 0);
    Put32(e, 0x508, 0);
    Put64(e, 0x530, 0);
    Put8(e, 0x5A0, 0);
    Put32(e, 0x394, 0);
    Put8(e, 0x392, 0);
    Put16(e, 0x390, 0);
    Put64(e, 0x468, 0);
    Put32(e, 0x3A0, 0);
    Put64(e, 0x5C8, 0);
    PutPtr(e, 0x470, vtable_CAEDoorAudioEntity + 0x10);
    CAEPedlessSpeechAudioEntity_ctor(e + 0x2D50);
    Put64(e, 0x2ED0, 0);
    PutPtr(e, 0x2EB0, vtable_CAEDoorAudioEntity + 0x10);
    Put64(e, 0x2F40, 0);
    Put32(e, 0x2F48, 0);
    Atexit(&CAudioEngine_dtor, e);
}

// Camera.cpp array dtors: @ 0x234884 CMatrix D1 on the matrix
// subobject (+0x40) of gHandShaker[5..0] (stride 0xA0);
// @ 0x2348D0 bare ret (registered last, null arg).
// Batch47: badan dtor kosong diberi asm volatile kosong --
// tanpa itu clang mengelisikan registrasi __cxa_atexit
// dtor trivial/kosong (terbukti host clang -O2: reg_empty
// jadi ret polos, reg_opaque tetap call __cxa_atexit),
// sehingga batch46 orig mencatat atexit camColVars dan
// rev tidak. Asm kosong tidak mengeluarkan instruksi;
// badan tetap bare ret seperti orig. Pola sama untuk
// dtor array kosong terdaftar lain di file ini + L06.
void GlobalArrayDtor_Camera_handShaker() {
    for (int i = 5; i >= 0; --i)
        CMatrix_dtor(B(gHandShaker) + i * 0xA0 + 0x40);
}
void GlobalArrayDtor_Camera_camColVars() { asm volatile("" ::: "memory"); }

// _GLOBAL__sub_I_Camera.cpp @ 0x2348D4. In order (TERAMATI):
// 1. gHandShaker[6] (stride 0xA0), inlined ctor per element:
//    qword@+0x80=0, int32@+0x88=0, floats @+0x1C=0.0002f,
//    +0x20=0.0001f, +0x30/+0x34=1.3f, +0x38=1.4f,
//    16 B @+0xC = {0.02f,0.02f,0.01f,0.0002f} (.rodata
//    0x74EEC0), +0x90=0.3f, +0x94=1.0f, int32@+0x98=20,
//    +0x9C=0.001f, qword@0=0, int32@+8=0; then three rand()
//    calls: +0x24 = rand()*2^-31*0.0002f, +0x28 =
//    0.0002f*(rand()*2^-31), +0x2C = 0.0001f*(rand()*2^-31)
//    (fmadd with 0.0f addend; scale bits 0x30000000 @ .rodata
//    0x70C0E0, multiplier bits 0x3951B717 @ 0x744494).
// 2. HandShaker array dtor registered (null arg).
// 3. currentPad = CPad::GetPad(0); TheCamera CCamera ctor;
//    CCamera D2 registered.
// 4. vecWheelCamBoatOffset = {-0.5f,-0.8f,0.3f}; gIdleCam
//    inlined ctor stores (below; floats decoded in comments);
//    vecPedPosEst = {0,0,10000.0f}, vecPedPosTrend = {0,0,0},
//    LookatOffset = {0,0,0.326f}, vecHeadCamOffset =
//    {0.06f,0.05f,0}, vecWheelCamBoatOffsetAlt =
//    {0.2f,-0.2f,-0.3f}; StoreMatrixForMirror matrix fields
//    +0x40/+0x48 zeroed; CMatrix D1 registered for
//    StoreMatrixForMirror (arg = its base).
// 5. gHCM inlined ctor stores (below);
//    gpCamColVars = gCamColVars + gCurCamColVars[0]*0x18
//    (byte read at runtime, TERAMATI).
// 6. Bare-ret array dtor registered (null arg).
void GlobalSubI_Camera_cpp() {
    for (int i = 0; i < 6; ++i) {
        char* e = B(gHandShaker) + i * 0xA0;
        Put64(e, 0x80, 0);
        Put32(e, 0x88, 0);
        Put32(e, 0x1C, 0x3951B717u); // 0.0002f
        Put32(e, 0x20, 0x38D1B717u); // 0.0001f
        Put32(e, 0x30, 0x3FA66666u); // 1.3f
        Put32(e, 0x34, 0x3FA66666u);
        Put32(e, 0x38, 0x3FB33333u); // 1.4f
        PutF32x4(e, 0x0C, 0x3CA3D70Au, 0x3CA3D70Au, 0x3C23D70Au,
                 0x3951B717u); // 0.02, 0.02, 0.01, 0.0002
        Put32(e, 0x90, 0x3E99999Au); // 0.3f
        Put32(e, 0x94, 0x3F800000u); // 1.0f
        Put32(e, 0x98, 20);
        Put32(e, 0x9C, 0x3A83126Fu); // 0.001f
        Put64(e, 0x00, 0);
        Put32(e, 0x08, 0);
        // Original reads +0x1C/+0x20 back as the multipliers.
        float scale;
        std::uint32_t scaleBits = 0x30000000u; // 2^-31
        std::memcpy(&scale, &scaleBits, 4);
        float mult;
        std::uint32_t multBits = 0x3951B717u; // 0.0002f
        std::memcpy(&mult, &multBits, 4);
        float f24 = static_cast<float>(std::rand()) * scale * mult;
        float m1c, m20;
        std::memcpy(&m1c, e + 0x1C, 4);
        float f28 = m1c * (static_cast<float>(std::rand()) * scale);
        std::memcpy(&m20, e + 0x20, 4);
        float f2c = m20 * (static_cast<float>(std::rand()) * scale);
        std::memcpy(e + 0x24, &f24, 4);
        std::memcpy(e + 0x28, &f28, 4);
        std::memcpy(e + 0x2C, &f2c, 4);
    }
    AtexitArray(&GlobalArrayDtor_Camera_handShaker);
    void* pad = CPad_GetPad(0);
    PutPtr(B(currentPad), 0, pad);
    CCamera_ctor(B(TheCamera));
    Atexit(&CCamera_dtor, B(TheCamera));

    Put32(B(vecWheelCamBoatOffset), 0x00, 0xBF000000u); // -0.5f
    Put32(B(vecWheelCamBoatOffset), 0x04, 0xBF4CCCCDu); // -0.8f
    Put32(B(vecWheelCamBoatOffset), 0x08, 0x3E99999Au); // 0.3f
    char* idle = B(gIdleCam);
    Put32(idle, 0x10, 0x00000000u); // 0.0f (low half of the qword)
    Put32(idle, 0x14, 0xBF800000u); // -1.0f
    Put32(idle, 0x18, 0x44FA0000u); // 2000.0f
    Put32(idle, 0x1C, 0x00000000u);
    Put32(idle, 0x88, 0x40000000u); // 2.0f
    Put32(idle, 0x8C, 0x3F800000u); // 1.0f
    Put32(idle, 0x6C, 0x41700000u); // 15.0f
    Put32(idle, 0x70, 0x428C0000u); // 70.0f
    Put32(idle, 0x74, 0x428C0000u);
    Put32(idle, 0x78, 0x447A0000u); // 1000.0f
    Put32(idle, 0x38, 0xBF800000u); // -1.0f
    Put32(idle, 0x3C, 0x459C4000u); // 5000.0f
    Put32(idle, 0x30, 0xBF800000u);
    Put32(idle, 0x5C, 3);
    Put32(idle, 0x60, 0xBF800000u);
    Put32(idle, 0x64, 0xBF800000u);
    Put32(idle, 0x68, 0xBF800000u);
    Put32(idle, 0x40, 0xBF800000u);
    Put32(idle, 0x80, 0x463B8000u); // 12000.0f
    Put32(idle, 0x84, 0xBF800000u);
    Put64(idle, 0x20, 0);
    Put32(idle, 0x28, 0x3F800000u); // 1.0f
    Put32(idle, 0x2C, 0x47AFC800u); // 90000.0f
    Put32(B(vecPedPosEst), 0x08, 0x461C4000u); // 10000.0f
    Put64(B(vecPedPosEst), 0x00, 0);
    Put64(B(vecPedPosTrend), 0x00, 0);
    Put32(B(vecPedPosTrend), 0x08, 0);
    Put32(B(LookatOffset), 0x08, 0x3EA6E979u); // 0.326f
    Put64(B(LookatOffset), 0x00, 0);
    Put32(B(vecHeadCamOffset), 0x00, 0x3D75C28Fu); // 0.06f
    Put32(B(vecHeadCamOffset), 0x04, 0x3D4CCCCDu); // 0.05f
    Put32(B(vecHeadCamOffset), 0x08, 0);
    Put32(B(vecWheelCamBoatOffsetAlt), 0x00, 0x3E4CCCCDu); // 0.2f
    Put32(B(vecWheelCamBoatOffsetAlt), 0x04, 0xBE4CCCCDu); // -0.2f
    Put32(B(vecWheelCamBoatOffsetAlt), 0x08, 0xBE99999Au); // -0.3f
    Put32(idle, 0x90, 0x453B8000u); // 3000.0f
    Put32(idle, 0x94, 0);
    Put32(idle, 0x98, 0);
    Put64(idle, 0x00, 0);
    Put64(idle, 0x08, 0);
    Put16(idle, 0x7C, 0);
    Put32(idle, 0x54, 14);
    Put32(idle, 0x58, 0);
    Put64(B(StoreMatrixForMirror), 0x40, 0);
    // 16 B @ gIdleCam+0x44 from .rodata 0x74EE80:
    // {3000.0f, 4.0f, 15.0f, 80.0f}.
    PutF32x4(idle, 0x44, 0x453B8000u, 0x40800000u, 0x41700000u,
             0x42A00000u);
    Put32(B(StoreMatrixForMirror), 0x48, 0);
    Atexit(&CMatrix_dtor, B(StoreMatrixForMirror));

    char* hcm = B(gHCM);
    // 16 B @+0x18 from .rodata 0x74EE60: {50,30,55,50}f.
    PutF32x4(hcm, 0x18, 0x42480000u, 0x41F00000u, 0x425C0000u,
             0x42480000u);
    Put32(hcm, 0x38, 0);
    Put32(hcm, 0x3C, 0x41200000u); // 10.0f
    Put32(hcm, 0x58, 8);
    Put32(hcm, 0x68, 0x42C80000u); // 100.0f
    Put32(hcm, 0x6C, 0x42DC0000u); // 110.0f
    Put32(hcm, 0x70, 0x41200000u); // 10.0f
    Put32(hcm, 0x74, 0x40A00000u); // 5.0f
    Put32(hcm, 0x44, 30);
    Put32(hcm, 0x48, 30);
    Put32(hcm, 0x94, 0x3F400000u); // 0.75f
    Put32(hcm, 0x98, 4000);
    Put32(hcm, 0x78, 0x41400000u); // 12.0f
    Put32(hcm, 0x7C, 0x42400000u); // 48.0f
    Put32(hcm, 0x60, 60);
    Put32(hcm, 0x64, 60);
    Put8(hcm, 0x40, 0);
    Put8(hcm, 0x5C, 0);
    Put16(hcm, 0x80, 0);
    // 16 B @+0x28 from .rodata 0x74EE70: {0.05f,70,22,1}f.
    PutF32x4(hcm, 0x28, 0x3D4CCCCDu, 0x428C0000u, 0x41B00000u,
             0x3F800000u);
    std::uint8_t cur = 0;
    std::memcpy(&cur, B(gCurCamColVars), 1);
    PutPtr(B(gpCamColVars), 0, B(gCamColVars) + cur * 0x18);
    Put8(hcm, 0x88, 0);
    AtexitArray(&GlobalArrayDtor_Camera_camColVars);
}

// _GLOBAL__sub_I_ControllerConfig.cpp @ 0x234C80: inlined
// CControllerConfigManager ctor: memset(ControlsManager+0x3910,
// 0, 0x16C0), byte@0=0, byte@+0x4FE0=0, then
// MakeControllerActionsBlank(), InitDefaultControlConfiguration(),
// InitialiseControllerActionNameArray() (tail call). No atexit.
void GlobalSubI_ControllerConfig_cpp() {
    std::memset(B(ControlsManager) + 0x3910, 0, 0x16C0);
    Put8(B(ControlsManager), 0x0000, 0);
    Put8(B(ControlsManager), 0x4FE0, 0);
    CControllerConfigManager_MakeControllerActionsBlank(
        B(ControlsManager));
    CControllerConfigManager_InitDefaultControlConfiguration(
        B(ControlsManager));
    CControllerConfigManager_InitialiseControllerActionNameArray(
        B(ControlsManager));
}

// _GLOBAL__sub_I_Entity.cpp @ 0x234CD4: colours only.
void GlobalSubI_Entity_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Entity,
                            COLMISSIONARROW_Entity, COLMISSIONTUBE_Entity,
                            COLMISSIONTORUS_Entity);
}

// _GLOBAL__sub_I_Fire.cpp @ 0x234D50: inlined CFireManager ctor.
// Quirk (TERAMATI): the same 56-element array (stride 0x38,
// gFireManager+0..+0xD20) is initialised TWICE, by two
// near-identical loops; both are reproduced. Per element:
// byte@0 = (old & 0xE0) | 20, int16@+2=1, qwords@+4/+0xC/
// +0x14/+0x1C=0 (second loop: 16 B @+4 and @+0x14), float@+0x24
// =1.0f, int16@+0x28=0x3C64 (15460), qword@+0x30=0. Then
// int32@+0xD20 = 0x000F423F (999999) and CFireManager D2
// registered with gFireManager as argument.
namespace {
void ConstructFires(char* base) {
    for (int i = 0; i < 56; ++i) {
        char* e = base + i * 0x38;
        std::uint8_t old = 0;
        std::memcpy(&old, e, 1);
        Put16(e, 0x02, 1);
        Put64(e, 0x1C, 0);
        Put64(e, 0x04, 0);
        Put64(e, 0x14, 0);
        Put64(e, 0x0C, 0);
        Put32(e, 0x24, 0x3F800000u); // 1.0f
        Put64(e, 0x30, 0);
        Put16(e, 0x28, 0x3C64u);
        Put8(e, 0x00, static_cast<std::uint8_t>((old & 0xE0) | 20));
    }
}
} // namespace
void GlobalSubI_Fire_cpp() {
    ConstructFires(B(gFireManager));
    ConstructFires(B(gFireManager)); // second loop, see quirk above
    Put32(B(gFireManager), 0xD20, 0x000F423Fu); // 999999
    Atexit(&CFireManager_dtor, B(gFireManager));
}

// _GLOBAL__sub_I_Game.cpp @ 0x234E18: colours only.
void GlobalSubI_Game_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Game, COLMISSIONARROW_Game,
                            COLMISSIONTUBE_Game, COLMISSIONTORUS_Game);
}

// _GLOBAL__sub_I_LoadMonitor.cpp @ 0x234E94: inlined ctor, in
// original store order: qword@0 = 0x0000000100000000,
// int32@+0x14=0, byte@+0x1C=1, int32s@+0x24/+0x28=0,
// qword@+0x54=0, int32@+0x20 = CTimer::m_snTimeInMilliseconds
// (read at runtime), qword@+0x4C=0, memset(+0x8C,0,0x90),
// qword@+0xC=0, 16 B @+0x6C = {15,20,10,50}f (.rodata
// 0x7502B0). No atexit registration (TERAMATI).
void GlobalSubI_LoadMonitor_cpp() {
    char* m = B(g_LoadMonitor);
    Put64(m, 0x00, 0x0000000100000000ull);
    std::uint32_t now = 0;
    std::memcpy(&now, B(m_snTimeInMilliseconds), 4);
    Put32(m, 0x14, 0);
    Put8(m, 0x1C, 1);
    Put32(m, 0x24, 0);
    Put32(m, 0x28, 0);
    Put64(m, 0x54, 0);
    Put32(m, 0x20, now);
    Put64(m, 0x4C, 0);
    std::memset(m + 0x8C, 0, 0x90);
    Put64(m, 0x0C, 0);
    PutF32x4(m, 0x6C, 0x41700000u, 0x41A00000u, 0x41200000u,
             0x42480000u); // 15, 20, 10, 50
}

// _GLOBAL__sub_I_Main.cpp @ 0x234F04: colours only.
void GlobalSubI_Main_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Main, COLMISSIONARROW_Main,
                            COLMISSIONTUBE_Main, COLMISSIONTORUS_Main);
}

// Pad.cpp array dtor @ 0x234F80: bare ret.
void GlobalArrayDtor_Pad() { asm volatile("" ::: "memory"); }

// _GLOBAL__sub_I_Pad.cpp @ 0x234F84: inlined ctors of the three
// mouse states, vecMouseDelta/vecLastMouse, and Pads[2]
// (stride 0x158; the two CPad constructions are interleaved by
// the compiler — stores/memsets below are in exact original
// order). Bare-ret array dtor registered (null arg) after the
// Pads stores; vecDebug qword zeroed last.
void GlobalSubI_Pad_cpp() {
    Put64(B(vecMouseDelta), 0, 0);
    Put64(B(vecLastMouse), 0, 0);
    Put64(B(PCTempMouseControllerState), 0x08, 0);
    Put32(B(PCTempMouseControllerState), 0x10, 0);
    Put64(B(NewMouseControllerState), 0x08, 0);
    Put32(B(NewMouseControllerState), 0x10, 0);
    Put64(B(OldMouseControllerState), 0x08, 0);
    Put32(B(OldMouseControllerState), 0x10, 0);
    char* p = B(Pads);
    std::memset(p, 0, 0x60);
    Put16(p, 0x11D, 0);
    Put8(p, 0x11F, 0);
    Put8(p, 0x122, 0);
    Put8(p, 0x149, 0);
    Put8(p, 0x14A, 0);
    Put64(p, 0x114, 0);
    Put64(p, 0x10E, 0);
    Put64(p, 0x13D, 0);
    Put64(p, 0x130, 0);
    Put64(p, 0x138, 0);
    Put64(p, 0x128, 0);
    std::memset(p + 0x1D4, 0, 0x90);
    std::memset(p + 0x14C, 0, 0x6C);
    std::memset(p + 0x064, 0, 0xA9);
    Put8(p, 0x264, 0);
    Put64(p, 0x1CC, 0);
    Put64(p, 0x1C4, 0);
    Put64(p, 0x1BC, 0);
    Put16(p, 0x275, 0);
    Put8(p, 0x277, 0);
    Put8(p, 0x27A, 0);
    Put8(p, 0x2A1, 0);
    Put8(p, 0x2A2, 0);
    Put64(p, 0x2A4, 0);
    Put8(B(NewMouseControllerState), 0x06, 0);
    Put16(B(NewMouseControllerState), 0x04, 0);
    Put32(B(NewMouseControllerState), 0x00, 0);
    Put8(B(OldMouseControllerState), 0x06, 0);
    Put16(B(OldMouseControllerState), 0x04, 0);
    Put32(B(OldMouseControllerState), 0x00, 0);
    Put16(B(PCTempMouseControllerState), 0x04, 0);
    Put32(B(PCTempMouseControllerState), 0x00, 0);
    Put8(B(PCTempMouseControllerState), 0x06, 0);
    Put32(p, 0x2AC, 0);
    Put64(p, 0x26C, 0);
    Put64(p, 0x266, 0);
    Put64(p, 0x295, 0);
    Put64(p, 0x290, 0);
    Put64(p, 0x288, 0);
    Put64(p, 0x280, 0);
    AtexitArray(&GlobalArrayDtor_Pad);
    Put64(B(vecDebug), 0, 0);
}

// _GLOBAL__sub_I_Placeable.cpp @ 0x235118: gDummyMatrix
// inlined CMatrix ctor (qword@+0x40=0, int32@+0x48=0) then
// SetScale(1.0f); CMatrix D1 registered for it. Then
// gMatrixList inlined ctor: six matrix subobjects at
// +0x00/+0x68/+0xD0/+0x138/+0x1A0/+0x208 (stride 0x68,
// INFERENSI) each get qword@+0x40=0, int32@+0x48=0, plus
// qword@+0x270=0; CMatrixLinkList D2 registered. Store order
// below is the original's.
void GlobalSubI_Placeable_cpp() {
    Put64(B(gDummyMatrix), 0x40, 0);
    Put32(B(gDummyMatrix), 0x48, 0);
    CMatrix_SetScale(B(gDummyMatrix), 1.0f);
    Atexit(&CMatrix_dtor, B(gDummyMatrix));
    char* list = B(gMatrixList);
    Put64(list, 0x040, 0);
    Put32(list, 0x048, 0);
    Put64(list, 0x0A8, 0);
    Put32(list, 0x0B0, 0);
    Put64(list, 0x110, 0);
    Put32(list, 0x118, 0);
    Put64(list, 0x178, 0);
    Put32(list, 0x180, 0);
    Put64(list, 0x1E0, 0);
    Put32(list, 0x1E8, 0);
    Put64(list, 0x248, 0);
    Put32(list, 0x250, 0);
    Put64(list, 0x270, 0);
    Atexit(&CMatrixLinkList_dtor, list);
}

// _GLOBAL__sub_I_player.cpp @ 0x2351B0: colours, then
// NullVec = {0,0,0}. No atexit.
void GlobalSubI_player_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_player,
                            COLMISSIONARROW_player, COLMISSIONTUBE_player,
                            COLMISSIONTORUS_player);
    Put64(B(NullVec), 0x00, 0);
    Put32(B(NullVec), 0x08, 0);
}

// _GLOBAL__sub_I_Renderer.cpp @ 0x235240: colours only.
void GlobalSubI_Renderer_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Renderer,
                            COLMISSIONARROW_Renderer,
                            COLMISSIONTUBE_Renderer,
                            COLMISSIONTORUS_Renderer);
}

// _GLOBAL__sub_I_TimeCycle.cpp @ 0x2352BC: zero stores only,
// then a tail CRGBA ctor (TERAMATI): m_CurrentColours+0xAC..
// +0xDC (48 B) zeroed, m_vRedGrade/m_vGreenGrade/m_vBlueGrade
// fully zeroed (2944 B each, unrolled NEON stores in the
// original), then m_BelowHorizonGrey = CRGBA(70,70,70,255).
// No atexit registration.
void GlobalSubI_TimeCycle_cpp() {
    std::memset(B(m_CurrentColours) + 0xAC, 0, 48);
    std::memset(B(m_vRedGrade), 0, 2944);
    std::memset(B(m_vGreenGrade), 0, 2944);
    std::memset(B(m_vBlueGrade), 0, 2944);
    CRGBA_ctor(B(m_BelowHorizonGrey), 70, 70, 70, 255);
}

// _GLOBAL__sub_I_Timer.cpp @ 0x235A2C: colours only.
void GlobalSubI_Timer_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Timer,
                            COLMISSIONARROW_Timer, COLMISSIONTUBE_Timer,
                            COLMISSIONTORUS_Timer);
}

// World.cpp array dtors (all registered with null arg):
// @ 0x235AA8 CPlayerPedData D1 on Players[1]+8 then Players[0]+8
// (stride 0x1D8). @ 0x235AD4 sectors: 2112 entries stride 0x10,
// reverse; per entry CPtrListDoubleLink::Flush(+8) then
// CPtrListSingleLink::Flush(+0). @ 0x235B24 repeat sectors:
// 256 entries stride 0x18, reverse; Flush double lists at
// +0x10/+8/+0. @ 0x235B74 lod ptr lists: 900 entries stride 8,
// reverse; CPtrListSingleLink::Flush each.
void GlobalArrayDtor_World_players() {
    CPlayerPedData_dtor(B(Players) + 0x1D8 + 8);
    CPlayerPedData_dtor(B(Players) + 8);
}
void GlobalArrayDtor_World_sectors() {
    for (int i = 2111; i >= 0; --i) {
        char* e = B(ms_aSectors) + i * 0x10;
        CPtrListDoubleLink_Flush(e + 8);
        CPtrListSingleLink_Flush(e);
    }
}
void GlobalArrayDtor_World_repeatSectors() {
    for (int i = 255; i >= 0; --i) {
        char* e = B(ms_aRepeatSectors) + i * 0x18;
        CPtrListDoubleLink_Flush(e + 0x10);
        CPtrListDoubleLink_Flush(e + 0x08);
        CPtrListDoubleLink_Flush(e);
    }
}
void GlobalArrayDtor_World_lodPtrLists() {
    for (int i = 899; i >= 0; --i)
        CPtrListSingleLink_Flush(B(ms_aLodPtrLists) + i * 8);
}

// _GLOBAL__sub_I_World.cpp @ 0x235BB4, in order (TERAMATI):
// CPlayerInfo ctor on Players[0] and Players[1] (stride
// 0x1D8); players array dtor registered; SnookerTableMax/Min
// float triples (bit patterns below); memset(ms_aSectors,0,
// 0x38400) + sectors dtor; memset(ms_aRepeatSectors,0,0x1800)
// + repeat dtor; memset(ms_aLodPtrLists,0,0x1C20) + lod dtor;
// ms_listMovingEntityPtrs qword=0, CPtrListDoubleLink D2
// registered for it; same for ms_listObjectsWithControlCode.
void GlobalSubI_World_cpp() {
    CPlayerInfo_ctor(B(Players));
    CPlayerInfo_ctor(B(Players) + 0x1D8);
    AtexitArray(&GlobalArrayDtor_World_players);
    // SnookerTableMax = {0x451C1CAE, 0xC4D0CCCC, 0x41530A3D}
    // SnookerTableMin = {0x451BFDA4, 0xC4D0ED1E, 0x414E6666}
    Put32(B(SnookerTableMax), 0x00, 0x451C1CAEu);
    Put32(B(SnookerTableMax), 0x04, 0xC4D0CCCCu);
    Put32(B(SnookerTableMax), 0x08, 0x41530A3Du);
    Put32(B(SnookerTableMin), 0x00, 0x451BFDA4u);
    Put32(B(SnookerTableMin), 0x04, 0xC4D0ED1Eu);
    Put32(B(SnookerTableMin), 0x08, 0x414E6666u);
    std::memset(B(ms_aSectors), 0, 0x38400);
    AtexitArray(&GlobalArrayDtor_World_sectors);
    std::memset(B(ms_aRepeatSectors), 0, 0x1800);
    AtexitArray(&GlobalArrayDtor_World_repeatSectors);
    std::memset(B(ms_aLodPtrLists), 0, 0x1C20);
    AtexitArray(&GlobalArrayDtor_World_lodPtrLists);
    Put64(B(ms_listMovingEntityPtrs), 0, 0);
    Atexit(&CPtrListDoubleLink_dtor, B(ms_listMovingEntityPtrs));
    Put64(B(ms_listObjectsWithControlCode), 0, 0);
    Atexit(&CPtrListDoubleLink_dtor, B(ms_listObjectsWithControlCode));
}

// _GLOBAL__sub_I_Frontend.cpp @ 0x235D00: CloudColor =
// CRGBA(76,196,232,255); CMenuManager ctor on
// FrontEndMenuManager; its D2 registered.
void GlobalSubI_Frontend_cpp() {
    CRGBA_ctor(B(CloudColor), 76, 196, 232, 255);
    CMenuManager_ctor(B(FrontEndMenuManager));
    Atexit(&CMenuManager_dtor, B(FrontEndMenuManager));
}

// hud.cpp array dtor @ 0x235DA4: CSprite2d D1 on
// CHud::Sprites[5..0], stride 8.
void GlobalArrayDtor_hud() {
    for (int i = 5; i >= 0; --i)
        CSprite2d_dtor(B(HudSprites) + i * 8);
}
// _GLOBAL__sub_I_hud.cpp @ 0x235DA4: constructs Sprites[0..5]
// then registers the array dtor (null arg).
void GlobalSubI_hud_cpp() {
    for (int i = 0; i < 6; ++i)
        CSprite2d_ctor(B(HudSprites) + i * 8);
    AtexitArray(&GlobalArrayDtor_hud);
}

// _GLOBAL__sub_I_hud_colour.cpp @ 0x235E08: inlined CHudColours
// ctor — 64 bytes at the unaligned HudColour (0xC20E91) written
// by the overlapping stores below in exact original order
// (16 B .rodata blocks @ 0x7544D0 / 0x7544E0, TERAMATI bytes);
// CHudColours D2 registered last (tail call).
void GlobalSubI_hud_colour_cpp() {
    char* c = B(HudColour);
    static const std::uint8_t block0[16] = {
        0xB4, 0x19, 0x1D, 0xFF, 0x36, 0x68, 0x2C, 0xFF,
        0x32, 0x3C, 0x7F, 0xFF, 0xAC, 0xCB, 0xF1, 0xFF};
    static const std::uint8_t block1[16] = {
        0x96, 0x96, 0xFF, 0x68, 0x0F, 0x11, 0xFF, 0x26,
        0x47, 0x1F, 0xFF, 0xE2, 0xC0, 0x63, 0xFF, 0x4A};
    Put16(c, 0x11, 0xCC9Cu);
    Put32(c, 0x13, 0xFFFFFFFFu);
    Put8(c, 0x1C, 0x90);
    Put16(c, 0x1D, 0x1062u);
    Put8(c, 0x20, 0xA8);
    Put16(c, 0x21, 0xFC6Eu);
    Put8(c, 0x24, 0x96);
    PutBytes(c, 0x00, block0, 16);
    Put16(c, 0x35, 0x6B5Au);
    Put8(c, 0x38, 0x14);
    Put8(c, 0x10, 0x64);
    Put16(c, 0x39, 0xC819u);
    Put8(c, 0x17, 0xFF);
    Put8(c, 0x1B, 0xFF);
    Put8(c, 0x1F, 0xFF);
    Put8(c, 0x23, 0xFF);
    Put8(c, 0x37, 0xFF);
    Put8(c, 0x3B, 0xFF);
    Put8(c, 0x3C, 0xFF);
    Put16(c, 0x3D, 0x00FFu);
    Put8(c, 0x3F, 0xFF);
    Put8(c, 0x18, 0x00);
    Put16(c, 0x19, 0x0000u);
    PutBytes(c, 0x25, block1, 16);
    Atexit(&CHudColours_dtor, c);
}

// loadingscreen.cpp array dtor @ 0x235EC4: CSprite2d D1 on
// m_aSplashes[1], then [0] (stride 8).
void GlobalArrayDtor_loadingscreen() {
    CSprite2d_dtor(B(m_aSplashes) + 8);
    CSprite2d_dtor(B(m_aSplashes));
}
// _GLOBAL__sub_I_loadingscreen.cpp @ 0x235EF0: CSprite2d ctor
// on m_aSplashes[0..1]; array dtor registered (null arg).
void GlobalSubI_loadingscreen_cpp() {
    CSprite2d_ctor(B(m_aSplashes));
    CSprite2d_ctor(B(m_aSplashes) + 8);
    AtexitArray(&GlobalArrayDtor_loadingscreen);
}

// Radar.cpp array dtors: @ 0x235F34 bare ret; @ 0x235F38
// CSprite2d D1 on RadarBlipSprites[63..0], stride 8.
void GlobalArrayDtor_Radar_trivial() { asm volatile("" ::: "memory"); }
void GlobalArrayDtor_Radar_blips() {
    for (int i = 63; i >= 0; --i)
        CSprite2d_dtor(B(RadarBlipSprites) + i * 8);
}
// _GLOBAL__sub_I_Radar.cpp @ 0x236154, in order (TERAMATI):
// colours; CSprite2d ctor on circleTex, its D1 registered;
// bare-ret array dtor registered (null arg);
// m_radarRect = {1000000.0f,-1000000.0f,-1000000.0f,1000000.0f}
// (.rodata 0x739080); CSprite2d ctor on RadarBlipSprites[0..63]
// (stride 8, fully unrolled in the original); blips array dtor
// registered (null arg).
void GlobalSubI_Radar_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Radar, COLMISSIONARROW_Radar,
                            COLMISSIONTUBE_Radar, COLMISSIONTORUS_Radar);
    CSprite2d_ctor(B(circleTex));
    Atexit(&CSprite2d_dtor, B(circleTex));
    AtexitArray(&GlobalArrayDtor_Radar_trivial);
    PutF32x4(B(m_radarRect), 0, 0x49742400u, 0xC9742400u, 0xC9742400u,
             0x49742400u);
    for (int i = 0; i < 64; ++i)
        CSprite2d_ctor(B(RadarBlipSprites) + i * 8);
    AtexitArray(&GlobalArrayDtor_Radar_blips);
}

// FurnitureManager.cpp array dtors: @ 0x236448 g_subGroupStore
// 128 entries stride 0x38 reverse: List_c D1 at +0x18, then
// ListItem_c D2 at +0. @ 0x236490 g_furnitureStore 256 entries
// stride 0x20 reverse: ListItem_c D2 each.
void GlobalArrayDtor_Furniture_subGroup() {
    for (int i = 127; i >= 0; --i) {
        char* e = B(g_subGroupStore) + i * 0x38;
        List_c_dtor(e + 0x18);
        ListItem_c_dtor(e);
    }
}
void GlobalArrayDtor_Furniture_store() {
    for (int i = 255; i >= 0; --i)
        ListItem_c_dtor(B(g_furnitureStore) + i * 0x20);
}
// _GLOBAL__sub_I_FurnitureManager.cpp @ 0x2364C8, in order:
// FurnitureManager_c ctor on g_furnitureMan, D2 registered;
// g_subGroupStore[128]: ListItem_c ctor at +0, List_c ctor at
// +0x18 (stride 0x38); array dtor registered (null arg);
// g_furnitureStore[256]: ListItem_c ctor each (stride 0x20);
// array dtor registered (null arg).
void GlobalSubI_FurnitureManager_cpp() {
    FurnitureManager_c_ctor(B(g_furnitureMan));
    Atexit(&FurnitureManager_c_dtor, B(g_furnitureMan));
    for (int i = 0; i < 128; ++i) {
        char* e = B(g_subGroupStore) + i * 0x38;
        ListItem_c_ctor(e);
        List_c_ctor(e + 0x18);
    }
    AtexitArray(&GlobalArrayDtor_Furniture_subGroup);
    for (int i = 0; i < 256; ++i)
        ListItem_c_ctor(B(g_furnitureStore) + i * 0x20);
    AtexitArray(&GlobalArrayDtor_Furniture_store);
}

// _GLOBAL__sub_I_InteriorManager.cpp @ 0x236580:
// InteriorManager_c ctor on g_interiorMan; D2 registered.
void GlobalSubI_InteriorManager_cpp() {
    InteriorManager_c_ctor(B(g_interiorMan));
    Atexit(&InteriorManager_c_dtor, B(g_interiorMan));
}

// _GLOBAL__sub_I_NetMessages.cpp @ 0x2365BC: colours only.
void GlobalSubI_NetMessages_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_NetMessages,
                            COLMISSIONARROW_NetMessages,
                            COLMISSIONTUBE_NetMessages,
                            COLMISSIONTORUS_NetMessages);
}

// _GLOBAL__sub_I_network.cpp @ 0x236638: colours only.
void GlobalSubI_network_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_network,
                            COLMISSIONARROW_network,
                            COLMISSIONTUBE_network,
                            COLMISSIONTORUS_network);
}

// _GLOBAL__sub_I_BreakObject.cpp @ 0x2366B4: inlined
// BreakManager_c ctor: 64 entries stride 0x28 in g_breakMan,
// int16@0 and qword@+8 zeroed per entry (rest untouched);
// BreakManager_c D2 registered.
void GlobalSubI_BreakObject_cpp() {
    for (int i = 0; i < 64; ++i) {
        char* e = B(g_breakMan) + i * 0x28;
        Put16(e, 0x00, 0);
        Put64(e, 0x08, 0);
    }
    Atexit(&BreakManager_c_dtor, B(g_breakMan));
}

// _GLOBAL__sub_I_HandObject.cpp @ 0x2366F4: colours only.
void GlobalSubI_HandObject_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_HandObject,
                            COLMISSIONARROW_HandObject,
                            COLMISSIONTUBE_HandObject,
                            COLMISSIONTORUS_HandObject);
}

// _GLOBAL__sub_I_Object.cpp @ 0x236770: colours only.
void GlobalSubI_Object_cpp() {
    ConstructMissionColours(COLMISSIONMARKER_Object,
                            COLMISSIONARROW_Object,
                            COLMISSIONTUBE_Object,
                            COLMISSIONTORUS_Object);
}

// _GLOBAL__sub_I_ProcObjects.cpp @ 0x2367EC: inlined
// ProcObjectMan_c ctor (TERAMATI): List_c ctor at
// g_procObjMan+0x48+i*0x58 for i in 0..79; ListItem_c ctor at
// +0x2C08+i*0x28 for i in 0..799; List_c ctor at +0x7C08;
// ProcObjectMan_c D2 registered. Nothing else is written.
void GlobalSubI_ProcObjects_cpp() {
    for (int i = 0; i < 80; ++i)
        List_c_ctor(B(g_procObjMan) + 0x48 + i * 0x58);
    for (int i = 0; i < 800; ++i)
        ListItem_c_ctor(B(g_procObjMan) + 0x2C08 + i * 0x28);
    List_c_ctor(B(g_procObjMan) + 0x7C08);
    Atexit(&ProcObjectMan_c_dtor, B(g_procObjMan));
}

// _GLOBAL__sub_I_clothes.cpp @ 0x236870 (20 B): tail call
// memset(gOldClothesState, 0, 120). No atexit.
void GlobalSubI_clothes_cpp() {
    std::memset(B(gOldClothesState), 0, 120);
}

// _GLOBAL__sub_I_ClothesBuilder.cpp @ 0x236884: COctTreeBase
// ctor on gOctTree (56 B; note the registered dtor is the
// derived COctTree D2, TERAMATI), then CDirectory ctor on
// gPlayerImageDir (24 B), CDirectory D1 registered.
void GlobalSubI_ClothesBuilder_cpp() {
    COctTreeBase_ctor(B(gOctTree));
    Atexit(&COctTree_dtor, B(gOctTree));
    CDirectory_ctor(B(gPlayerImageDir));
    Atexit(&CDirectory_dtor, B(gPlayerImageDir));
}

// _GLOBAL__sub_I_OctTree.cpp @ 0x2368E8: inlined
// CPool<COctTree,COctTree> ctor for gOctTreePool (32 B):
// qwords @+8/+0x10/+0 zeroed in that order (rest untouched);
// CPool dtor registered with gOctTreePool as argument.
void GlobalSubI_OctTree_cpp() {
    Put64(B(gOctTreePool), 0x08, 0);
    Put64(B(gOctTreePool), 0x10, 0);
    Put64(B(gOctTreePool), 0x00, 0);
    Atexit(&CPool_COctTree_dtor, B(gOctTreePool));
}

} // namespace gtasa_lib_l04
