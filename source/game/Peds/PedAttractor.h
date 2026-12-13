#pragma once

#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "../../core/Types.h"
#include "../Core/Entity.h" // CEntity (reversed), fwd-declares C2dEffect
#include "../Core/Vector.h" // CVector
#include "../Maths/Matrix.h" // CMatrix

// CPedAttractor -- Peds/PedAttractor.cpp in the original (DWARF
// decl PedAttractor.h, size 0xD0, pool slot 0xEC). All 24 ledger
// rows reimplemented in PedAttractor.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - PedAttractorManager.h carries its own copies of CPedQueueAttr,
//   C2dEffect, SArray, CPedTaskPair and a partial CPedAttractor
//   declaration. Only one set may survive; this header is the
//   complete one. Its RegisterPed/BroadcastArrival/
//   BroadcastDeparture were declared void there; the disassembly
//   returns bool in all three (TERAMATI), mangling is unchanged.
// - ModelInfo/ModelInfo.h and Core/Entity.cpp also define
//   C2dEffect. Only one may survive.
// - The ten subclasses (CPedAtmAttractor etc.) are not defined
//   here; they only override GetType in the original (INFERENSI
//   from the manager's construction pattern).
// - CPedTaskPair::Flush (0x59F838) is a separate ledger row of
//   another class, not one of the 24; it is only declared here
//   and its inlined body is reproduced where the original
//   inlines it (AbortPedTasks).

class CPed;
class CTask;

// CPedQueueAttr -- C2dEffect attr union member "q" (DWARF, size
// 0x30). m_type is the attractor subtype 0..9.
struct CPedQueueAttr {
    CVector m_queueDir;   // 0x00
    CVector m_useDir;     // 0x0C
    CVector m_forwardDir; // 0x18
    uint8 m_type;         // 0x24
    uint8 m_interest;     // 0x25
    uint8 m_lookAt;       // 0x26
    uint8 m_flags;        // 0x27
    char m_scriptName[8]; // 0x28
};

VALIDATE_SIZE(CPedQueueAttr, 0x30);
VALIDATE_OFFSET(CPedQueueAttr, m_queueDir, 0x0);
VALIDATE_OFFSET(CPedQueueAttr, m_useDir, 0xC);
VALIDATE_OFFSET(CPedQueueAttr, m_forwardDir, 0x18);
VALIDATE_OFFSET(CPedQueueAttr, m_type, 0x24);
VALIDATE_OFFSET(CPedQueueAttr, m_scriptName, 0x28);

// C2dEffect (DWARF size 0x40). Only the ped-queue attr view is
// named; the other union members are BELUM TERBUKTI here.
class C2dEffect {
public:
    CVector m_posn; // 0x00
    uint8 m_type;   // 0x0C (3 = ped attractor)
    char m_pad0D[3];
    union {
        CPedQueueAttr q; // 0x10
        uint8 raw[0x30];
    } attr;
};

VALIDATE_SIZE(C2dEffect, 0x40);
VALIDATE_OFFSET(C2dEffect, m_posn, 0x0);
VALIDATE_OFFSET(C2dEffect, m_type, 0xC);
VALIDATE_OFFSET(C2dEffect, attr, 0x10);

// SArray<T> (DWARF size 0x10). Add growth is the inlined original
// (TERAMATI in SetTaskForPed 0x59FBA8 and elsewhere): when full,
// newAlloc = ((numEntries+1)*4*0xAAAAAAAB >> 33) + 3, malloc,
// memmove, free. A failed malloc is not checked (quirk kept).
// The return value (index added) is INFERENSI; no caller here
// reads it. There is no destructor: owners free dataPtr by hand
// (TERAMATI in ~CPedAttractor).
template <typename T>
class SArray {
public:
    uint32 numAlloced = 0; // 0x00
    uint32 numEntries = 0; // 0x04
    T* dataPtr = nullptr;  // 0x08

    uint32 Add(const T& value);
};

template <typename T>
uint32 SArray<T>::Add(const T& value) {
    if (numAlloced < numEntries + 1) {
        const uint32 newAlloc = static_cast<uint32>(
            ((static_cast<uint64>(numEntries + 1) * 4 * 0xAAAAAAABu) >>
             33) +
            3);
        T* newData = static_cast<T*>(
            std::malloc(static_cast<uint64>(newAlloc) * sizeof(T)));
        if (dataPtr) {
            std::memmove(newData, dataPtr,
                         static_cast<uint64>(numEntries) * sizeof(T));
            std::free(dataPtr);
        }
        numAlloced = newAlloc;
        dataPtr = newData;
    }
    dataPtr[numEntries] = value;
    return numEntries++;
}

VALIDATE_SIZE(SArray<void*>, 0x10);
VALIDATE_OFFSET(SArray<void*>, numAlloced, 0x0);
VALIDATE_OFFSET(SArray<void*>, numEntries, 0x4);
VALIDATE_OFFSET(SArray<void*>, dataPtr, 0x8);

// CPedTaskPair (DWARF size 0x20). m_bUsedTask is set by
// GetTaskForPed once the ped has taken the task; SetTaskForPed
// only destroys a replaced task that was never used.
class CPedTaskPair {
public:
    CPed* m_pPed = nullptr;   // 0x00
    CTask* m_pTask = nullptr; // 0x08
    int32 m_iSlot = 0;        // 0x10
    int32 m_matchID = 0;      // 0x14
    bool m_bUsedTask = false; // 0x18
    char m_pad19[7];

    void Flush(); // 0x59F838, separate ledger row, not defined here
};

VALIDATE_SIZE(CPedTaskPair, 0x20);
VALIDATE_OFFSET(CPedTaskPair, m_pPed, 0x0);
VALIDATE_OFFSET(CPedTaskPair, m_pTask, 0x8);
VALIDATE_OFFSET(CPedTaskPair, m_iSlot, 0x10);
VALIDATE_OFFSET(CPedTaskPair, m_matchID, 0x14);
VALIDATE_OFFSET(CPedTaskPair, m_bUsedTask, 0x18);

// CPedAttractor (DWARF size 0xD0, pool slot 0xEC TERAMATI).
// Vtable _ZTV13CPedAttractor @ 0x8322D0 (address point +0x10),
// slots TERAMATI from relocations: 0 GetType (__cxa_pure_virtual),
// 1 ~CPedAttractor D2 (0x5A5020), 2 D0 (0x5A4E64, a bare
// `brk #1` in the original -- deleting through the base traps;
// the C++-generated D0 here calls the pool operator delete
// instead, a known deviation), 3 IsAtHeadOfQueue, 4
// ComputeAttractPos, 5 ComputeAttractHeading, 6
// BroadcastDeparture. Declaration order below reproduces it.
//
// m_attractPeds are walking to the attractor, m_arrivedPeds are
// queued at it (head = using the effect). RegisterPed queues a
// ped in m_attractPeds with a GoTo task; BroadcastArrival moves
// it to m_arrivedPeds and gives the head a Use task (Wait for
// the rest); BroadcastDeparture removes it and shuffles everyone
// behind it one slot forward.
class CPedAttractor {
public:
    // Every task handed out by SetTaskForPed is also tracked here
    // (.bss 0xC89BD0); GetTaskForPed/SetTaskForPed remove a task
    // from it when the ped takes/replaces it unused.
    static SArray<CTask*> ms_tasks;

    C2dEffect* m_pEffect;                // 0x08
    CEntity* m_pEntity;                  // 0x10
    SArray<CPed*> m_attractPeds;         // 0x18
    SArray<CPed*> m_arrivedPeds;         // 0x28
    SArray<CPedTaskPair> m_pedTaskPairs; // 0x38
    int32 m_iMaxNoOfPeds;                // 0x48
    float m_fSpacing;                    // 0x4C
    float m_fAchieveQueueTime;           // 0x50
    float m_fAchieveQueueShuffleTime;    // 0x54
    float m_fArriveRange;                // 0x58
    float m_fHeadingRange;               // 0x5C
    float m_fDeltaPos;                   // 0x60
    float m_fDeltaHeading;               // 0x64
    CVector m_vPos;                      // 0x68
    CVector m_vQueueDir;                 // 0x74
    CVector m_vUseDir;                   // 0x80
    int32 m_iMoveState;                  // 0x8C
    char m_scriptName[64];               // 0x90

    // 0x59F878. Argument roles TERAMATI from the stores.
    CPedAttractor(C2dEffect* effect, CEntity* entity, int32 moveState,
                  int32 maxNoOfPeds, float spacing,
                  float achieveQueueTime, float achieveQueueShuffleTime,
                  float arriveRange, float headingRange, float deltaPos,
                  float deltaHeading);
    virtual int32 GetType() const = 0; // slot 0, pure in base
    virtual ~CPedAttractor();          // D2 0x5A5020, slots 1/2
    virtual bool IsAtHeadOfQueue(CPed* ped) const; // 0x5A0430
    virtual void ComputeAttractPos(int32 slot,
                                   CVector& pos) const; // 0x59FF9C
    virtual void ComputeAttractHeading(int32 slot,
                                       float& heading) const; // 0x5A008C
    virtual bool BroadcastDeparture(CPed* ped); // 0x5A0480

    int32 ComputeFreeSlot() const;       // 0x59FA64
    int32 GetNoOfRegisteredPeds() const; // 0x59FA6C
    CTask* GetTaskForPed(CPed* ped) const; // 0x59FA7C, mutates pair
    void SetTaskForPed(CPed* ped, CTask* task); // 0x59FB4C
    bool IsRegisteredWithPed(const CPed* ped) const; // 0x59FD74
    bool RegisterPed(CPed* ped);                     // 0x59FDE4
    // slot argument is unused in the original (TERAMATI).
    void ComputeAttractTime(int32 slot, bool shuffle,
                            float& time) const; // 0x59FF80
    float ComputeDeltaPos() const;              // 0x5A0054
    float ComputeDeltaHeading() const;          // 0x5A0114
    bool BroadcastArrival(CPed* ped);           // 0x5A014C
    int32 GetQueueSlot(const CPed* ped) const;  // 0x5A03EC
    CPed* GetHeadOfQueue() const;               // 0x5A0444
    CPed* GetTailOfQueue() const;               // 0x5A0460
    bool DeRegisterPed(CPed* ped);              // 0x5A0728
    void AbortPedTasks();                       // 0x5A0810

    static void* operator new(std::size_t size) noexcept; // 0x5A0884, pool
    static void operator delete(void* ptr);      // 0x5A0908, pool
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CPedAttractor, 0xD0);
VALIDATE_OFFSET(CPedAttractor, m_pEffect, 0x8);
VALIDATE_OFFSET(CPedAttractor, m_pEntity, 0x10);
VALIDATE_OFFSET(CPedAttractor, m_attractPeds, 0x18);
VALIDATE_OFFSET(CPedAttractor, m_arrivedPeds, 0x28);
VALIDATE_OFFSET(CPedAttractor, m_pedTaskPairs, 0x38);
VALIDATE_OFFSET(CPedAttractor, m_iMaxNoOfPeds, 0x48);
VALIDATE_OFFSET(CPedAttractor, m_fSpacing, 0x4C);
VALIDATE_OFFSET(CPedAttractor, m_fAchieveQueueTime, 0x50);
VALIDATE_OFFSET(CPedAttractor, m_fAchieveQueueShuffleTime, 0x54);
VALIDATE_OFFSET(CPedAttractor, m_fArriveRange, 0x58);
VALIDATE_OFFSET(CPedAttractor, m_fHeadingRange, 0x5C);
VALIDATE_OFFSET(CPedAttractor, m_fDeltaPos, 0x60);
VALIDATE_OFFSET(CPedAttractor, m_fDeltaHeading, 0x64);
VALIDATE_OFFSET(CPedAttractor, m_vPos, 0x68);
VALIDATE_OFFSET(CPedAttractor, m_vQueueDir, 0x74);
VALIDATE_OFFSET(CPedAttractor, m_vUseDir, 0x80);
VALIDATE_OFFSET(CPedAttractor, m_iMoveState, 0x8C);
VALIDATE_OFFSET(CPedAttractor, m_scriptName, 0x90);
#pragma GCC diagnostic pop
