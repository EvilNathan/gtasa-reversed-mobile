#pragma once

#include "../../core/Types.h"

// CPools + CPool<T, U> — originals in Core/Pools.h (DWARF decl
// Pools.h:104, CPool in Templates/Pool.h:17) and Core/Pools.cpp /
// SaveLoad/savegame_overlay.cpp. All 21 ledger CPools symbols
// (0x4F1364..0x4F258C, 0x579548..0x57C03C) are reimplemented in
// Pools.cpp from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CPools is static-only (DWARF byte_size 1). The 17 pool statics
// sit at 0xBC3BA0..0xBC3C20 in declaration order (TERAMATI, nm).
// CPool is 0x20 bytes for every instantiation (DWARF): storage,
// flag bytes (bit 7 = free, low 7 bits = generation), size, free
// index, owns-arrays, deal-with-no-memory. Storage stride is
// sizeof(U), which can exceed sizeof(T) (e.g. CObjectPool stride
// 0x220 vs sizeof(CObject) 0x1F8; quirk TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/ColModel.h defines a minimal `class CPools` and a
//   struct CColModelPool; it cannot be included with this header.
// - Objects/Object.h, Peds/Ped.h, Vehicles/Vehicle.h etc. define
//   the element classes forward-declared below; including them
//   together with this header is fine (forward declarations), but
//   Pools.cpp deliberately reaches element fields by raw offset
//   and external methods by asm label so it stays standalone.

class CPtrNodeSingleLink;
class CPtrNodeDoubleLink;
class CEntryInfoNode;
class CPed;
class CCopPed;
class CVehicle;
class CPlane;
class CBuilding;
class CObject;
class CCutsceneObject;
class CDummy;
class CColModel;
class CTask;
class CEvent;
class CPointRoute;
class CPatrolRoute;
class CNodeRoute;
class CTaskAllocator;
class CTaskAllocatorPlayerCommandAttack;
class CPedIntelligence;
class CPedAttractor;

// CPool<T, U> (Templates/Pool.h:17, size 0x20, DWARF). Members
// are protected in the original; public here so Pools.cpp and
// tests can reach them without a friend list (layout unchanged).
// DWARF StorageType is uint8[sizeof(U)]; U* has the same layout
// and stride and does not need U complete.
template <typename T, typename U = T>
class CPool {
public:
    using StorageType = U;

    StorageType* m_aStorage;   // 0x00
    uint8* m_aFlags;           // 0x08
    int32 m_nSize;             // 0x10
    int32 m_nFreeIndex;        // 0x14
    bool m_bOwnsArrays;        // 0x18
    bool m_bDealWithNoMemory;  // 0x19
    // 0x1A..0x1F tail padding
};

// Pool typedefs (Pools.h:40..102 in DWARF; element pairs TERAMATI).
using CPtrNodeSingleLinkPool = CPool<CPtrNodeSingleLink>;
using CPtrNodeDoubleLinkPool = CPool<CPtrNodeDoubleLink>;
using CEntryInfoNodePool = CPool<CEntryInfoNode>;
using CPedPool = CPool<CPed, CCopPed>;
using CVehiclePool = CPool<CVehicle, CPlane>;
using CBuildingPool = CPool<CBuilding>;
using CObjectPool = CPool<CObject, CCutsceneObject>;
using CDummyPool = CPool<CDummy>;
using CColModelPool = CPool<CColModel>;
using CTaskPool = CPool<CTask, char[168]>;
using CEventPool = CPool<CEvent, char[88]>;
using CPointRoutePool = CPool<CPointRoute>;
using CPatrolRoutePool = CPool<CPatrolRoute>;
using CNodeRoutePool = CPool<CNodeRoute>;
using CTaskAllocatorPool =
    CPool<CTaskAllocator, CTaskAllocatorPlayerCommandAttack>;
using CPedIntelligencePool = CPool<CPedIntelligence>;
using CPedAttractorPool = CPool<CPedAttractor, char[236]>;

VALIDATE_SIZE(CPedPool, 0x20);
VALIDATE_OFFSET(CPedPool, m_aStorage, 0x0);
VALIDATE_OFFSET(CPedPool, m_aFlags, 0x8);
VALIDATE_OFFSET(CPedPool, m_nSize, 0x10);
VALIDATE_OFFSET(CPedPool, m_nFreeIndex, 0x14);
VALIDATE_OFFSET(CPedPool, m_bOwnsArrays, 0x18);
VALIDATE_OFFSET(CPedPool, m_bDealWithNoMemory, 0x19);


class CPools {
public:
    static CPtrNodeSingleLinkPool* ms_pPtrNodeSingleLinkPool; // 0xBC3BA0
    static CPtrNodeDoubleLinkPool* ms_pPtrNodeDoubleLinkPool; // 0xBC3BA8
    static CEntryInfoNodePool* ms_pEntryInfoNodePool;         // 0xBC3BB0
    static CPedPool* ms_pPedPool;                             // 0xBC3BB8
    static CVehiclePool* ms_pVehiclePool;                     // 0xBC3BC0
    static CBuildingPool* ms_pBuildingPool;                   // 0xBC3BC8
    static CObjectPool* ms_pObjectPool;                       // 0xBC3BD0
    static CDummyPool* ms_pDummyPool;                         // 0xBC3BD8
    static CColModelPool* ms_pColModelPool;                   // 0xBC3BE0
    static CTaskPool* ms_pTaskPool;                           // 0xBC3BE8
    static CEventPool* ms_pEventPool;                         // 0xBC3BF0
    static CPointRoutePool* ms_pPointRoutePool;               // 0xBC3BF8
    static CPatrolRoutePool* ms_pPatrolRoutePool;             // 0xBC3C00
    static CNodeRoutePool* ms_pNodeRoutePool;                 // 0xBC3C08
    static CTaskAllocatorPool* ms_pTaskAllocatorPool;         // 0xBC3C10
    static CPedIntelligencePool* ms_pPedIntelligencePool;     // 0xBC3C18
    static CPedAttractorPool* ms_pPedAttractorPool;           // 0xBC3C20

    static bool Save();              // 0x57A9F8
    static bool Load();              // 0x57BD48
    static bool SavePedPool();       // 0x57AC84
    static bool LoadPedPool();       // 0x57BE6C
    static bool SaveVehiclePool();   // 0x579548
    static bool LoadVehiclePool();   // 0x579D9C
    static bool SaveObjectPool();    // 0x57A35C
    static bool LoadObjectPool();    // 0x57A650
    static bool SavePedTasks();      // 0x57AEDC
    static bool LoadPedTasks();      // 0x57C03C
    static void MakeSureSlotInObjectPoolIsEmpty(int32 slot); // 0x4F24AC
    static int32 CheckBuildingAtomics(); // 0x4F258C, always -1
    static void Initialise();        // 0x4F1364
    static void ShutDown();          // 0x4F1D44
    static void CheckPoolsEmpty();   // 0x4F233C, empty body

    // Get*Pool accessors are declared in DWARF (Pools.h:155..178)
    // but have no out-of-line symbol (inlined); bodies INFERENSI.
    static CPtrNodeSingleLinkPool& GetPtrNodeSingleLinkPool() {
        return *ms_pPtrNodeSingleLinkPool;
    }
    static CPtrNodeDoubleLinkPool& GetPtrNodeDoubleLinkPool() {
        return *ms_pPtrNodeDoubleLinkPool;
    }
    static CEntryInfoNodePool& GetEntryInfoNodePool() {
        return *ms_pEntryInfoNodePool;
    }
    static CPedPool& GetPedPool() { return *ms_pPedPool; }
    static CVehiclePool& GetVehiclePool() { return *ms_pVehiclePool; }
    static CBuildingPool& GetBuildingPool() { return *ms_pBuildingPool; }
    static CObjectPool& GetObjectPool() { return *ms_pObjectPool; }
    static CDummyPool& GetDummyPool() { return *ms_pDummyPool; }
    static CColModelPool& GetColModelPool() { return *ms_pColModelPool; }
    static CTaskPool& GetTaskPool() { return *ms_pTaskPool; }
    static CEventPool& GetEventPool() { return *ms_pEventPool; }
    static CPointRoutePool& GetPointRoutePool() {
        return *ms_pPointRoutePool;
    }
    static CPatrolRoutePool& GetPatrolRoutePool() {
        return *ms_pPatrolRoutePool;
    }
    static CNodeRoutePool& GetNodeRoutePool() { return *ms_pNodeRoutePool; }
    static CTaskAllocatorPool& GetTaskAllocatorPool() {
        return *ms_pTaskAllocatorPool;
    }
    static CPedIntelligencePool& GetPedIntelligencePool() {
        return *ms_pPedIntelligencePool;
    }
    static CPedAttractorPool& GetPedAttractorPool() {
        return *ms_pPedAttractorPool;
    }

    // Ref = (slot index << 8) | flag byte; no bounds check
    // (quirk TERAMATI). Get* returns nullptr for a negative ref
    // or a generation mismatch, also without a bounds check.
    static int32 GetPedRef(CPed* ped);              // 0x4F2340
    static CPed* GetPed(int32 ref);                 // 0x4F2378
    static int32 GetVehicleRef(CVehicle* vehicle);  // 0x4F23BC
    static CVehicle* GetVehicle(int32 ref);         // 0x4F23F4
    static int32 GetObjectRef(CObject* object);     // 0x4F2438
    static CObject* GetObject(int32 ref);           // 0x4F2468
};

VALIDATE_SIZE(CPools, 0x1);
