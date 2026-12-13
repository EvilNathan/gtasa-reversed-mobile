#pragma once

#include <cstdlib>
#include <cstring>

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "../Maths/Matrix.h" // CMatrix

// CPedAttractorManager -- Peds/PedAttractor.cpp in the original
// (DWARF decl PedAttractor.h:502, size 0xa0). All 27 ledger rows
// reimplemented in PedAttractorManager.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - C2dEffect/CPedQueueAttr below are layout-exact stand-ins;
//   ModelInfo/ModelInfo.h defines C2dEffect with a raw attr[0x30]
//   and Core/Entity.cpp redefines it again. Only one may survive.
// - SArray<T> (Core/SArray.h in the original) is defined here
//   because no reversed header carries it yet; other TUs that
//   need it must dedupe against this definition.
// - CPedAttractor/CPedTaskPair layouts are DWARF-exact but their
//   member functions belong to the CPedAttractor batch; only the
//   declarations this manager calls are present. The ten
//   subclasses are NOT defined: RegisterPed constructs them the
//   way the original inlined code does (pool operator new + base
//   ctor + vtable store, TERAMATI 0x5A1C18..0x5A2434).

class CPed;
class CEntity;
class CTask;

// CPedQueueAttr -- C2dEffect attr union member "q" (DWARF, size
// 0x30). m_type is the attractor subtype 0..9 (TERAMATI: switch
// in RegisterPedWithAttractor 0x5A1418).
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
    uint8 m_type;   // 0x0C (3 = ped attractor, TERAMATI)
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
// (TERAMATI 0x5A2438): when full, newAlloc =
// ((numEntries+1)*4*0xAAAAAAAB >> 33) + 3, malloc, memmove, free.
// A failed malloc is not checked (quirk kept). The return value
// (index added) is INFERENSI; no caller here reads it.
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

// CPedTaskPair (DWARF size 0x20).
class CPedTaskPair {
public:
    CPed* m_pPed = nullptr;   // 0x00
    CTask* m_pTask = nullptr; // 0x08
    int32 m_iSlot = 0;        // 0x10
    int32 m_matchID = 0;      // 0x14
    bool m_bUsedTask = false; // 0x18
    char m_pad19[7];
    // Flush() 0x59F838 belongs to the CPedAttractor batch; the
    // manager only ever sees it inlined (RemoveEffect).
    void Flush();
};

VALIDATE_SIZE(CPedTaskPair, 0x20);
VALIDATE_OFFSET(CPedTaskPair, m_pPed, 0x0);
VALIDATE_OFFSET(CPedTaskPair, m_pTask, 0x8);
VALIDATE_OFFSET(CPedTaskPair, m_iSlot, 0x10);
VALIDATE_OFFSET(CPedTaskPair, m_matchID, 0x14);
VALIDATE_OFFSET(CPedTaskPair, m_bUsedTask, 0x18);

// CPedAttractor (DWARF size 0xD0, pool slot 0xEC TERAMATI).
// Vtable _ZTV13CPedAttractor (address point +0x10): slot 0
// GetType (pure), 1 ~CPedAttractor D2, 2 D0, 3 IsAtHeadOfQueue,
// 4 ComputeAttractPos, 5 ComputeAttractHeading, 6
// BroadcastDeparture (TERAMATI via ABS64 relocations). Member
// functions are declared only; they are the CPedAttractor batch.
class CPedAttractor {
public:
    C2dEffect* m_pEffect;                    // 0x08
    CEntity* m_pEntity;                      // 0x10
    SArray<CPed*> m_attractPeds;             // 0x18
    SArray<CPed*> m_arrivedPeds;             // 0x28
    SArray<CPedTaskPair> m_pedTaskPairs;     // 0x38
    int32 m_iMaxNoOfPeds;                    // 0x48
    float m_fSpacing;                        // 0x4C
    float m_fAchieveQueueTime;               // 0x50
    float m_fAchieveQueueShuffleTime;        // 0x54
    float m_fArriveRange;                    // 0x58
    float m_fHeadingRange;                   // 0x5C
    float m_fDeltaPos;                       // 0x60
    float m_fDeltaHeading;                   // 0x64
    CVector m_vPos;                          // 0x68
    CVector m_vQueueDir;                     // 0x74
    CVector m_vUseDir;                       // 0x80
    int32 m_iMoveState;                      // 0x8C
    char m_scriptName[64];                   // 0x90

    // 0x59F878. Argument roles INFERENSI from member order.
    CPedAttractor(C2dEffect* effect, CEntity* entity, int32 moveState,
                  int32 maxNoOfPeds, float spacing,
                  float achieveQueueTime, float achieveQueueShuffleTime,
                  float arriveRange, float headingRange, float deltaPos,
                  float deltaHeading);
    virtual int32 GetType() const = 0; // slot 0, pure in base
    virtual ~CPedAttractor();          // D2 0x5A5020, slots 1/2
    virtual bool IsAtHeadOfQueue(CPed* ped) const;          // 0x5A0430
    virtual void ComputeAttractPos(int32 slot,
                                   CVector& pos) const;     // 0x59FF9C
    virtual void ComputeAttractHeading(int32 slot,
                                       float& heading) const; // 0x5A008C
    virtual void BroadcastDeparture(CPed* ped);             // 0x5A0480

    void RegisterPed(CPed* ped);       // 0x59FDE4
    void BroadcastArrival(CPed* ped);  // 0x5A014C

    static void* operator new(std::size_t size); // 0x5A0884, pool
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
VALIDATE_OFFSET(CPedAttractor, m_vPos, 0x68);
VALIDATE_OFFSET(CPedAttractor, m_iMoveState, 0x8C);
VALIDATE_OFFSET(CPedAttractor, m_scriptName, 0x90);
#pragma GCC diagnostic pop

class CPedAttractorManager {
public:
    // Static consts (TERAMATI .rodata): 15.0 / 10.0 / 0.25.
    static const float ms_fSearchDistance;     // 0x75D3F0
    static const float ms_fInfluenceDistance;  // 0x75D3F4
    static const float ms_fInfluenceCosTheta;  // 0x75D2AC

    SArray<CPedAttractor*> m_seats;          // 0x00, subtype 1
    SArray<CPedAttractor*> m_atms;           // 0x10, subtype 0
    SArray<CPedAttractor*> m_stops;          // 0x20, subtype 2
    SArray<CPedAttractor*> m_pizzas;         // 0x30, subtype 3
    SArray<CPedAttractor*> m_shelters;       // 0x40, subtype 4
    SArray<CPedAttractor*> m_triggerScripts; // 0x50, subtype 5
    SArray<CPedAttractor*> m_lookAts;        // 0x60, subtype 6
    SArray<CPedAttractor*> m_scripted;       // 0x70, subtype 7
    SArray<CPedAttractor*> m_parks;          // 0x80, subtype 8
    SArray<CPedAttractor*> m_steps;          // 0x90, subtype 9

    // ---- 27 ledger functions ----
    void RestoreStuffFromMem(); // 0x5A0DA8
    CPedAttractor* RegisterPedWithAttractor(CPed* ped, C2dEffect* effect,
                                            CEntity* entity,
                                            int32 moveState); // 0x5A13B0
    bool IsPedRegisteredWithEffect(CPed* ped, const C2dEffect* effect,
                                   const CEntity* entity) const; // 0x5A14D0
    bool IsPedRegisteredWithEffect(CPed* ped) const;             // 0x5A27B8
    bool BroadcastArrival(CPed* ped, CPedAttractor* attractor);  // 0x5A24DC
    bool BroadcastDeparture(CPed* ped, CPedAttractor* attractor); // 0x5A3888
    bool DeRegisterPed(CPed* ped, CPedAttractor* attractor);     // 0x5A2DA8
    bool RemoveEffect(const C2dEffect* effect) const;            // 0x5A302C
    bool HasEmptySlot(const C2dEffect* effect,
                      const CEntity* entity) const;              // 0x5A3620
    bool HasQueueTailArrivedAtSlot(const C2dEffect* effect,
                                   const CEntity* entity);       // 0x5A3758
    CPed* GetPedUsingEffect(const C2dEffect* effect,
                            const CEntity* entity);              // 0x5A4248
    const CPedAttractor* GetRelevantAttractor(
        const CPed* ped, const C2dEffect* effect,
        const CEntity* entity) const;                            // 0x5A435C

    static void ComputeEffectPos(const C2dEffect* effect,
                                 const CMatrix& matrix,
                                 CVector& pos);                  // 0x59F9BC
    static void ComputeEffectQueueDir(const C2dEffect* effect,
                                      const CMatrix& matrix,
                                      CVector& dir);             // 0x59F9CC
    static void ComputeEffectUseDir(const C2dEffect* effect,
                                    const CMatrix& matrix,
                                    CVector& dir);               // 0x59FA18
    static void ComputeEffectForwardDir(const C2dEffect* effect,
                                        const CMatrix& matrix,
                                        CVector& dir);           // 0x5A4A78
    // moveState argument is unused in the original (TERAMATI).
    static bool IsApproachable(C2dEffect* effect, const CMatrix& matrix,
                               int32 moveState, CPed* ped);      // 0x5A4AC4

private:
    CPedAttractor* RegisterPed(CPed* ped, C2dEffect* effect,
                               CEntity* entity, int32 moveState,
                               SArray<CPedAttractor*>& array);   // 0x5A1B98
    bool BroadcastArrival(CPed* ped, CPedAttractor* attractor,
                          SArray<CPedAttractor*>& array);        // 0x5A2D40
    bool BroadcastDeparture(CPed* ped, CPedAttractor* attractor,
                            SArray<CPedAttractor*>& array);      // 0x5A4018
    bool DeRegisterPed(CPed* ped, CPedAttractor* attractor,
                       SArray<CPedAttractor*>& array);           // 0x5A2E88
    bool RemoveEffect(const C2dEffect* effect,
                      const SArray<CPedAttractor*>& array) const; // 0x5A3564
    CPedAttractor* FindAssociatedAttractor(
        const C2dEffect* effect, const CEntity* entity,
        const SArray<CPedAttractor*>& array) const;              // 0x5A3714
    bool IsPedRegistered(CPed* ped,
                         const SArray<CPedAttractor*>& array) const; // 0x5A4100
    bool IsPedRegisteredWithEffect(
        CPed* ped, const C2dEffect* effect, const CEntity* entity,
        const SArray<CPedAttractor*>& array) const;              // 0x5A4194
    CPed* GetPedUsingEffect(const C2dEffect* effect,
                            const CEntity* entity,
                            const SArray<CPedAttractor*>& array); // 0x5A4304
    const CPedAttractor* GetRelevantAttractor(
        const CPed* ped, const C2dEffect* effect, const CEntity* entity,
        const SArray<CPedAttractor*>& array) const;              // 0x5A49D4
};

VALIDATE_SIZE(CPedAttractorManager, 0xA0);
VALIDATE_OFFSET(CPedAttractorManager, m_seats, 0x0);
VALIDATE_OFFSET(CPedAttractorManager, m_atms, 0x10);
VALIDATE_OFFSET(CPedAttractorManager, m_stops, 0x20);
VALIDATE_OFFSET(CPedAttractorManager, m_pizzas, 0x30);
VALIDATE_OFFSET(CPedAttractorManager, m_shelters, 0x40);
VALIDATE_OFFSET(CPedAttractorManager, m_triggerScripts, 0x50);
VALIDATE_OFFSET(CPedAttractorManager, m_lookAts, 0x60);
VALIDATE_OFFSET(CPedAttractorManager, m_scripted, 0x70);
VALIDATE_OFFSET(CPedAttractorManager, m_parks, 0x80);
VALIDATE_OFFSET(CPedAttractorManager, m_steps, 0x90);
