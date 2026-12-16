#include "StoreTemplate.h"

// The nine CStore<T, N> base-object destructors (Templates/
// Store.h). See StoreTemplate.h for the evidence and for why
// these are weak asm-label definitions: the canonical CStore
// has only an implicit destructor, which explicit instantiation
// does not emit on the current toolchain, while the locked
// target carries all nine as weak D2 symbols (no D1).
// Status: reversed, NOT yet verified on device.

// Explicit instantiations of the nine stores. These emit no
// code today (no declared members to instantiate, probed with
// NDK clang at -O2/-O3); they pin the instantiation set this TU
// is responsible for if the canonical template grows members.
template class CStore<CAtomicModelInfo, 14000>;
template class CStore<CDamageAtomicModelInfo, 70>;
template class CStore<CLodAtomicModelInfo, 1>;
template class CStore<CTimeModelInfo, 169>;
template class CStore<CLodTimeModelInfo, 1>;
template class CStore<CWeaponModelInfo, 51>;
template class CStore<CClumpModelInfo, 92>;
template class CStore<CVehicleModelInfo, 212>;
template class CStore<CPedModelInfo, 278>;

// Eight bare-`ret` destructors (TERAMATI 0x45D124..0x45D143):
// element destructors are defaulted/empty, the array-destroy
// loop is eliminated entirely and `this` is never dereferenced.
#define STORE_D2_RET(name, store, mangled)                              \
    extern "C" __attribute__((weak)) void name(store*) asm(mangled);    \
    extern "C" __attribute__((weak)) void name(store*) {}

STORE_D2_RET(CStoreAtomicD2, CAtomicModelStore,
             "_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev") // 0x45D124
STORE_D2_RET(CStoreDamageAtomicD2, CDamageAtomicModelStore,
             "_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev") // 0x45D128
STORE_D2_RET(CStoreLodAtomicD2, CLodAtomicModelStore,
             "_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev") // 0x45D12C
STORE_D2_RET(CStoreTimeD2, CTimeModelStore,
             "_ZN6CStoreI14CTimeModelInfoLi169EED2Ev") // 0x45D130
STORE_D2_RET(CStoreLodTimeD2, CLodTimeModelStore,
             "_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev") // 0x45D134
STORE_D2_RET(CStoreWeaponD2, CWeaponModelStore,
             "_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev") // 0x45D138
STORE_D2_RET(CStoreClumpD2, CClumpModelStore,
             "_ZN6CStoreI15CClumpModelInfoLi92EED2Ev") // 0x45D13C
STORE_D2_RET(CStoreVehicleD2, CVehicleModelStore,
             "_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev") // 0x45D140

#undef STORE_D2_RET

// CStore<CPedModelInfo, 278>::~CStore() (TERAMATI 0x45D144,
// 92 bytes): destroys all 278 elements in reverse order;
// m_count is never read. The original inlines
// CPedModelInfo::~CPedModelInfo (vptr store + null-checked
// `delete m_pHitColModel` through CColModel's destructor and
// class operator delete); here the already-reversed element
// destructor is called instead, which is the same behaviour
// without depending on cross-TU inlining.
extern "C" __attribute__((weak)) void
CStorePedD2(CPedModelStore* store)
    asm("_ZN6CStoreI13CPedModelInfoLi278EED2Ev");
extern "C" __attribute__((weak)) void
CStorePedD2(CPedModelStore* store) {
    for (int32 i = 278 - 1; i >= 0; --i)
        // Qualified-id: non-virtual call, as in the original
        // (an unqualified ~CPedModelInfo() would dispatch
        // through the vptr).
        store->m_items[i].CPedModelInfo::~CPedModelInfo();
}
