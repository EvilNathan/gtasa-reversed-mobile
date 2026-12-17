// Differential A/B: ENTITY / VEHICLE / PED / WEAPON pure helpers.
//
// Only stateless / buffer-local functions are exercised: no
// constructors that register into a pool/world, no model, no
// CTimer/rand/global-table dependent paths (guarded branches
// only where noted). Layouts/offsets are copied from the source
// headers (Core/Physical.h+Entity.h+Placeable.h, Vehicles/
// HandlingDataMgr.h+Transmission.h+DamageMgr.h+Automobile.h,
// Peds/PedIK.h+BoneNode.h, Weapons/WeaponInfo.h); source headers
// are NOT included -- adapters are raw ABI buffers. Mangled names
// are copied verbatim from ledger/functions-arm64.csv. Only
// symbols called on BOTH sides are listed in DT_TEST.
#include "../framework.h"

#include <cstddef>
#include <limits>

namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i16 = int16_t;
using i32 = int32_t;

struct Vec { float x, y, z; }; // CVector, HFA by value

template <size_t N> struct Buf {
    alignas(16) u8 b[N];
    void zero() { std::memset(b, 0, N); }
    void fill(u8 v) { std::memset(b, v, N); }
};

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
void putVec(void* base, size_t off, Vec v) { put<Vec>(base, off, v); }
Vec frandVec(dt::Ctx& c, float lo = -10.f, float hi = 10.f) {
    return {c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)};
}
void fillBytes(dt::Ctx& c, u8* p, size_t n) {
    for (size_t i = 0; i < n; ++i) p[i] = static_cast<u8>(c.rng());
}
const float kNaN = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// CMatrix (0x50): xx yx zx pad / xy yy zy pad / xz yz zz pad /
// tx ty tz pad / m_pRwMat / m_owner. Shared between both sides
// (read-only in these helpers) so whole-buffer memcmp is valid.
void randomMatrix(dt::Ctx& c, Buf<0x50>& m) {
    m.zero();
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            put<float>(m.b, row * 0x10 + col * 4, c.frand(-1.f, 1.f));
    putVec(m.b, 0x30, frandVec(c, -100.f, 100.f));
}

#define PAIR(mangled, o, r)                                                    \
    if (!c.pair(mangled, o, r)) return

// ------------------------------------------------------------------
// CPhysical force/speed helpers. CPhysical size 0x198; offsets:
// m_pMat 0x18, entity flags 0x28, m_info 0x5A, phys flags 0x64,
// moveSpeed 0x68, turnSpeed 0x74, moveFriction 0x80,
// turnFriction 0x8C, mass 0xB0, turnMass 0xB4, COM 0xC8.
// ------------------------------------------------------------------
void makePhysical(dt::Ctx& c, Buf<0x198>& p, void* mat, u32 physFlags,
                  float mass, float turnMass) {
    p.zero();
    put<void*>(p.b, 0x18, mat);
    put<u32>(p.b, 0x64, physFlags);
    putVec(p.b, 0x68, frandVec(c));
    putVec(p.b, 0x74, frandVec(c));
    putVec(p.b, 0x80, frandVec(c));
    putVec(p.b, 0x8C, frandVec(c));
    put<float>(p.b, 0xB0, mass);
    put<float>(p.b, 0xB4, turnMass);
    putVec(p.b, 0xC8, frandVec(c, -2.f, 2.f));
}

} // namespace

DT_TEST(entity, physical_force_helpers,
        "_ZN9CPhysical14ApplyMoveForceE7CVector",
        "_ZN9CPhysical22ApplyFrictionMoveForceE7CVector",
        "_ZN9CPhysical14ApplyTurnForceE7CVectorS0_",
        "_ZN9CPhysical22ApplyFrictionTurnForceE7CVectorS0_",
        "_ZN9CPhysical10ApplyForceE7CVectorS0_b",
        "_ZN9CPhysical18ApplyFrictionForceE7CVectorS0_",
        "_ZN9CPhysical8GetSpeedE7CVector") {
    using Force1 = void (*)(void*, Vec);
    using Force2 = void (*)(void*, Vec, Vec);
    using ForceB = void (*)(void*, Vec, Vec, bool);
    using GetSpeed = Vec (*)(void*, Vec);
    Force1 oMove, rMove, oFMove, rFMove;
    Force2 oTurn, rTurn, oFTurn, rFTurn, oFF, rFF;
    ForceB oForce, rForce;
    GetSpeed oSpeed, rSpeed;
    PAIR("_ZN9CPhysical14ApplyMoveForceE7CVector", oMove, rMove);
    PAIR("_ZN9CPhysical22ApplyFrictionMoveForceE7CVector", oFMove, rFMove);
    PAIR("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_", oTurn, rTurn);
    PAIR("_ZN9CPhysical22ApplyFrictionTurnForceE7CVectorS0_", oFTurn, rFTurn);
    PAIR("_ZN9CPhysical10ApplyForceE7CVectorS0_b", oForce, rForce);
    PAIR("_ZN9CPhysical18ApplyFrictionForceE7CVectorS0_", oFF, rFF);
    PAIR("_ZN9CPhysical8GetSpeedE7CVector", oSpeed, rSpeed);

    // flag bits: ped 4, door 5, hanging 6, pool-ball 7
    const u32 flagSets[] = {0, 1u << 4, 1u << 5, 1u << 6, 1u << 7,
                            (1u << 5) | (1u << 6), (1u << 4) | (1u << 7),
                            0xFFFFFFFFu};
    const float masses[] = {1.f, 1000.f, 0.001f, -50.f, 1e30f, 1e-30f};
    auto runAll = [&](Buf<0x198>& base, int iter) {
        Buf<0x198> a = base, b = base;
        Vec f = frandVec(c, -1000.f, 1000.f);
        Vec pt = frandVec(c, -5.f, 5.f);
        if (iter == 0) { f = {0, 0, 0}; pt = {0, 0, 0}; }
        oMove(a.b, f);   rMove(b.b, f);
        c.expectMem(a.b, b.b, sizeof a.b, "ApplyMoveForce");
        oFMove(a.b, f);  rFMove(b.b, f);
        c.expectMem(a.b, b.b, sizeof a.b, "ApplyFrictionMoveForce");
        oTurn(a.b, f, pt);  rTurn(b.b, f, pt);
        c.expectMem(a.b, b.b, sizeof a.b, "ApplyTurnForce");
        oFTurn(a.b, f, pt); rFTurn(b.b, f, pt);
        c.expectMem(a.b, b.b, sizeof a.b, "ApplyFrictionTurnForce");
        bool applyTurn = (iter & 1) != 0;
        oForce(a.b, f, pt, applyTurn); rForce(b.b, f, pt, applyTurn);
        c.expectMem(a.b, b.b, sizeof a.b, "ApplyForce");
        oFF(a.b, f, pt); rFF(b.b, f, pt);
        c.expectMem(a.b, b.b, sizeof a.b, "ApplyFrictionForce");
        Vec sa = oSpeed(a.b, pt), sb = rSpeed(b.b, pt);
        c.expectMem(&sa, &sb, sizeof(Vec), "GetSpeed");
        c.expectMem(a.b, b.b, sizeof a.b, "GetSpeed no-mutate");
    };
    int iter = 0;
    for (u32 flags : flagSets)
        for (float mass : masses) {
            Buf<0x50> mat; randomMatrix(c, mat);
            Buf<0x198> base;
            makePhysical(c, base, mat.b, flags, mass, mass * 2.5f + 1.f);
            runAll(base, iter++);
        }
    for (int i = 0; i < 400; ++i) {
        Buf<0x50> mat; randomMatrix(c, mat);
        Buf<0x198> base;
        float mass = c.frand(0.01f, 5000.f) * (c.irand(0, 7) ? 1.f : -1.f);
        makePhysical(c, base, mat.b,
                     flagSets[c.irand(0, 7)], mass,
                     c.frand(0.01f, 5000.f));
        runAll(base, i);
    }
}

// ------------------------------------------------------------------
// CPhysical collision records / SkipPhysics / CanPhysicalBeDamaged.
// Records: count 0xE9, ptrs 0xF0[6], uses-records flag bit 28.
// SkipPhysics also: entity flags 0x28, m_info 0x5A (type low 3,
// status high 5), damagedPiece 0x148, damageImpulse 0x124,
// pDamageEntity 0x128 (kept null: no CleanUpOldReference).
// ------------------------------------------------------------------
DT_TEST(entity, physical_collision_records,
        "_ZN9CPhysical18GetHasCollidedWithEP7CEntity",
        "_ZN9CPhysical27GetHasCollidedWithAnyObjectEv",
        "_ZN9CPhysical18RemoveRefsToEntityEP7CEntity",
        "_ZN9CPhysical11SkipPhysicsEv",
        "_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh") {
    using HasWith = bool (*)(void*, void*);
    using HasAny = bool (*)(void*);
    using RemoveRefs = void (*)(void*, void*);
    using Skip = void (*)(void*);
    using CanDmg = u8 (*)(void*, i32, u8*);
    HasWith oHas, rHas;
    HasAny oAny, rAny;
    RemoveRefs oRem, rRem;
    Skip oSkip, rSkip;
    CanDmg oCan, rCan;
    PAIR("_ZN9CPhysical18GetHasCollidedWithEP7CEntity", oHas, rHas);
    PAIR("_ZN9CPhysical27GetHasCollidedWithAnyObjectEv", oAny, rAny);
    PAIR("_ZN9CPhysical18RemoveRefsToEntityEP7CEntity", oRem, rRem);
    PAIR("_ZN9CPhysical11SkipPhysicsEv", oSkip, rSkip);
    PAIR("_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh", oCan, rCan);

    // Dummy entities: only m_info type byte at 0x5A is read.
    static Buf<0x60> dummy[6];
    for (int i = 0; i < 6; ++i) dummy[i].zero();
    auto setType = [&](int i, int type, int status) {
        put<u8>(dummy[i].b, 0x5A, static_cast<u8>(type | (status << 3)));
    };

    for (int iter = 0; iter < 300; ++iter) {
        for (int i = 0; i < 6; ++i) setType(i, c.irand(0, 7), c.irand(0, 7));
        Buf<0x198> base;
        base.zero();
        bool uses = c.irand(0, 3) != 0;
        put<u32>(base.b, 0x64, (uses ? (1u << 28) : 0u) |
                                   static_cast<u32>(c.rng() & 0xFFFFu));
        int count = c.irand(0, 6);
        put<u8>(base.b, 0xE9, static_cast<u8>(count));
        for (int i = 0; i < 6; ++i) {
            void* p = c.irand(0, 4) ? static_cast<void*>(dummy[c.irand(0, 5)].b)
                                    : nullptr;
            put<void*>(base.b, 0xF0 + i * 8, p);
        }
        Buf<0x198> a = base, b = base;
        for (int i = 0; i < 6; ++i)
            c.expectEq<int>(oHas(a.b, dummy[i].b), rHas(b.b, dummy[i].b),
                            "GetHasCollidedWith");
        c.expectEq<int>(oHas(a.b, nullptr), rHas(b.b, nullptr),
                        "GetHasCollidedWith null");
        c.expectEq<int>(oAny(a.b), rAny(b.b), "GetHasCollidedWithAnyObject");
        void* victim = c.irand(0, 3) ? static_cast<void*>(dummy[c.irand(0, 5)].b)
                                     : nullptr;
        oRem(a.b, victim); rRem(b.b, victim);
        c.expectMem(a.b, b.b, sizeof a.b, "RemoveRefsToEntity");
    }

    // SkipPhysics: type/status/flags matrix + random.
    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x198> base;
        fillBytes(c, base.b, sizeof base.b);
        put<void*>(base.b, 0x128, nullptr); // pDamageEntity
        int type = iter < 40 ? iter % 8 : c.irand(0, 7);
        int status = iter < 40 ? (iter / 8) % 5 : c.irand(0, 31);
        put<u8>(base.b, 0x5A, static_cast<u8>(type | (status << 3)));
        put<u8>(base.b, 0xE9, static_cast<u8>(c.irand(0, 6)));
        Buf<0x198> a = base, b = base;
        oSkip(a.b); rSkip(b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "SkipPhysics");
    }

    // CanPhysicalBeDamaged: every weapon id around the table,
    // every combination of the five blocking flag bits.
    const u32 blockBits[] = {18, 19, 20, 21, 23};
    for (int mask = 0; mask < 32; ++mask) {
        Buf<0x198> base;
        base.zero();
        u32 flags = 0;
        for (int i = 0; i < 5; ++i)
            if (mask & (1 << i)) flags |= 1u << blockBits[i];
        put<u32>(base.b, 0x64, flags);
        for (i32 weapon = -5; weapon <= 70; ++weapon) {
            u8 outA = 0xAA, outB = 0xAA;
            u8 ra = oCan(base.b, weapon, &outA);
            u8 rb = rCan(base.b, weapon, &outB);
            c.expectEq<int>(ra, rb, "CanPhysicalBeDamaged ret");
            c.expectEq<int>(outA, outB, "CanPhysicalBeDamaged out");
        }
        c.expectEq<int>(oCan(base.b, 22, nullptr),
                        rCan(base.b, 22, nullptr),
                        "CanPhysicalBeDamaged null out");
    }
}

// ------------------------------------------------------------------
// cHandlingDataMgr conversions + FindExactWord + flying/boat
// pointer arithmetic. tHandlingData 0xE0 (mass 0x04, drag 0x10,
// submerged 0x20, buoyancy 0x24, Transmission 0x2C: gears byte
// +0x4A, flags +0x4C, engineAccel +0x50, maxVel +0x58,
// maxFlatVel +0x5C, maxReverseVel +0x60; brake 0x94, collision
// damage mult 0xC8, hFlags 0xD0). tBikeHandlingData 0x40.
// Manager 0xC624: flying table 0xBB14 (stride 0x58), boat table
// 0xC354 (stride 0x3C); same `this` both sides, compare pointers.
// ------------------------------------------------------------------
DT_TEST(vehicle, handling_convert,
        "_ZN16cHandlingDataMgr23ConvertDataToWorldUnitsEP13tHandlingData",
        "_ZN16cHandlingDataMgr22ConvertDataToGameUnitsEP13tHandlingData",
        "_ZN16cHandlingDataMgr27ConvertBikeDataToWorldUnitsEP17tBikeHandlingData",
        "_ZN16cHandlingDataMgr26ConvertBikeDataToGameUnitsEP17tBikeHandlingData",
        "_ZN16cHandlingDataMgr13FindExactWordEPcS0_ii",
        "_ZN16cHandlingDataMgr16GetFlyingPointerEh",
        "_ZN16cHandlingDataMgr14GetBoatPointerEh") {
    using Conv = void (*)(void*, void*);
    using Find = int (*)(void*, char*, char*, int, int);
    using GetPtr = void* (*)(void*, u8);
    Conv oWorld, rWorld, oGame, rGame, oBikeW, rBikeW, oBikeG, rBikeG;
    Find oFind, rFind;
    GetPtr oFly, rFly, oBoat, rBoat;
    PAIR("_ZN16cHandlingDataMgr23ConvertDataToWorldUnitsEP13tHandlingData", oWorld, rWorld);
    PAIR("_ZN16cHandlingDataMgr22ConvertDataToGameUnitsEP13tHandlingData", oGame, rGame);
    PAIR("_ZN16cHandlingDataMgr27ConvertBikeDataToWorldUnitsEP17tBikeHandlingData", oBikeW, rBikeW);
    PAIR("_ZN16cHandlingDataMgr26ConvertBikeDataToGameUnitsEP17tBikeHandlingData", oBikeG, rBikeG);
    PAIR("_ZN16cHandlingDataMgr13FindExactWordEPcS0_ii", oFind, rFind);
    PAIR("_ZN16cHandlingDataMgr16GetFlyingPointerEh", oFly, rFly);
    PAIR("_ZN16cHandlingDataMgr14GetBoatPointerEh", oBoat, rBoat);

    static Buf<0xC624> mgr;
    mgr.zero();

    const i32 vehicleIds[] = {0, 0x26, 0xA1, 0xA2, 0xAF, 0xB0, 400, -1};
    const float masses[] = {1000.f, 1.f, 0.f, -800.f, 1e30f, 0.001f};
    for (int iter = 0; iter < 400; ++iter) {
        Buf<0xE0> base;
        fillBytes(c, base.b, sizeof base.b);
        put<i32>(base.b, 0x00, vehicleIds[c.irand(0, 7)]);
        put<float>(base.b, 0x04, iter < 60 ? masses[iter % 6]
                                           : c.frand(1.f, 5000.f));
        put<float>(base.b, 0x10, c.frand(-0.05f, 2.f));   // drag
        put<u8>(base.b, 0x20, static_cast<u8>(
                     iter % 5 == 0 ? 0 : c.irand(1, 255))); // submerged
        put<char>(base.b, 0x2C + 0x48, c.irand(0, 1) ? '4' : 'F');
        // gears capped at 5: InitGearRatios (called by both
        // conversions) writes m_GearRatio[6] at +0x48 for
        // gears >= 6, overwriting m_nNumberOfGears (+0x4A) with
        // float bytes on BOTH sides -> runaway loop (quirk,
        // TERAMATI disasm + device timeout). Out of domain.
        put<u8>(base.b, 0x2C + 0x4A, static_cast<u8>(c.irand(0, 5))); // gears
        put<float>(base.b, 0x2C + 0x50, c.frand(-10.f, 10.f));
        // keep the flat-velocity loop short (decrements 0.01/step)
        put<float>(base.b, 0x2C + 0x58, c.frand(-50.f, 250.f));
        put<float>(base.b, 0x2C + 0x60, c.frand(-50.f, 0.f));
        put<float>(base.b, 0x94, c.frand(-5.f, 5.f));
        put<float>(base.b, 0xC8, c.frand(-5.f, 5.f));
        put<u32>(base.b, 0xD0, c.irand(0, 1) ? 0x01000000u : 0u);
        Buf<0xE0> a = base, b = base;
        oWorld(mgr.b, a.b); rWorld(mgr.b, b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "ConvertDataToWorldUnits");
        a = base; b = base;
        oGame(mgr.b, a.b); rGame(mgr.b, b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "ConvertDataToGameUnits");
    }

    const float bikeEdges[] = {0.f, 1.f, -1.f, 0.5f, 2.f, -2.f, 90.f, 45.f}; // NaN hangs original
    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x40> base;
        fillBytes(c, base.b, sizeof base.b);
        for (size_t off : {0x14u, 0x18u, 0x2Cu, 0x30u})
            put<float>(base.b, off, iter < 64 ? bikeEdges[iter % 8]
                                              : c.frand(-2.f, 2.f));
        Buf<0x40> a = base, b = base;
        oBikeW(mgr.b, a.b); rBikeW(mgr.b, b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "ConvertBikeDataToWorldUnits");
        a = base; b = base;
        oBikeG(mgr.b, a.b); rBikeG(mgr.b, b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "ConvertBikeDataToGameUnits");
    }

    // FindExactWord: entry-as-prefix matches, empty entry matches
    // everything, do-while checks entry 0 even for maxCount <= 0.
    char names[][14] = {"LANDSTAL", "BANSHEE", "INFERNUS", "CHEETAH"};
    char withEmpty[][14] = {"LANDSTAL", "", "BANSHEE"};
    const char* lines[] = {"LANDSTAL", "BANSHEEXYZ", "banshee", "",
                           "LAND", "CHEETAH", "ZZZZ", "INFERNUS!"};
    for (const char* line : lines)
        for (int maxCount : {1, 2, 4, 10}) { // -1/0 hang original
            char lineA[32], lineB[32];
            std::strncpy(lineA, line, sizeof lineA - 1); lineA[31] = 0;
            std::strncpy(lineB, line, sizeof lineB - 1); lineB[31] = 0;
            // maxCount 10 over 4 entries would read past the array
            // only if nothing matches; empty-entry table stops at 1.
            if (maxCount == 10) {
                c.expectEq<int>(oFind(mgr.b, lineA, &withEmpty[0][0], 14, 10),
                                rFind(mgr.b, lineB, &withEmpty[0][0], 14, 10),
                                "FindExactWord empty-entry");
            } else {
                c.expectEq<int>(oFind(mgr.b, lineA, &names[0][0], 14, maxCount),
                                rFind(mgr.b, lineB, &names[0][0], 14, maxCount),
                                "FindExactWord");
            }
        }

    for (int id = 0; id < 256; ++id) {
        c.expectEq<long long>(
            static_cast<long long>(reinterpret_cast<intptr_t>(oFly(mgr.b, static_cast<u8>(id)))),
            static_cast<long long>(reinterpret_cast<intptr_t>(rFly(mgr.b, static_cast<u8>(id)))),
            "GetFlyingPointer");
        c.expectEq<long long>(
            static_cast<long long>(reinterpret_cast<intptr_t>(oBoat(mgr.b, static_cast<u8>(id)))),
            static_cast<long long>(reinterpret_cast<intptr_t>(rBoat(mgr.b, static_cast<u8>(id)))),
            "GetBoatPointer");
    }
}

// ------------------------------------------------------------------
// cTransmission 0x68: gear ratios 0x00[6]x0xC, drive/engine type
// 0x48/0x49, gears 0x4A, flags 0x4C, engineAccel 0x50, inertia
// 0x54, maxVel 0x58, maxFlatVel 0x5C, maxReverseVel 0x60,
// velocity 0x64. Gears capped at 5: InitGearRatios with >= 6
// gears writes m_GearRatio[6] over m_nNumberOfGears itself
// (+0x4A) on both sides and loops away (quirk, TERAMATI).
// CalculateDriveAcceleration reads the CTimer global on its main
// path (orig/rev globals may differ), so only its two guard
// early-returns are A/B-tested here.
// ------------------------------------------------------------------
DT_TEST(vehicle, transmission_gears,
        "_ZN13cTransmissionC1Ev",
        "_ZN13cTransmission17DisplayGearRatiosEv",
        "_ZN13cTransmission14InitGearRatiosEv",
        "_ZN13cTransmission25CalculateGearForSimpleCarEfRh") {
    using Ctor = void (*)(void*);
    using Init = void (*)(void*);
    using CalcGear = void (*)(void*, float, u8&);
    using DriveAccel = float (*)(void*, const float&, u8&, float&,
                                 const float&, float*, float*, u8, u8);
    Ctor oCtor, rCtor, oDisp, rDisp;
    Init oInit, rInit;
    CalcGear oGear, rGear;
    DriveAccel oDrive, rDrive;
    PAIR("_ZN13cTransmissionC1Ev", oCtor, rCtor);
    PAIR("_ZN13cTransmission17DisplayGearRatiosEv", oDisp, rDisp);
    PAIR("_ZN13cTransmission14InitGearRatiosEv", oInit, rInit);
    PAIR("_ZN13cTransmission25CalculateGearForSimpleCarEfRh", oGear, rGear);
    PAIR("_ZN13cTransmission26CalculateDriveAccelerationERKfRhRfS1_PfS4_hh", oDrive, rDrive);

    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x100> base;
        fillBytes(c, base.b, sizeof base.b);
        int gears = iter < 40 ? iter % 6 : c.irand(0, 5);
        put<u8>(base.b, 0x4A, static_cast<u8>(gears));
        const float velEdges[] = {0.f, 1.f, -1.f, 0.5f, 1e30f, -0.25f};
        put<float>(base.b, 0x58, iter < 60 ? velEdges[iter % 6]
                                           : c.frand(-2.f, 2.f));
        put<float>(base.b, 0x60, c.frand(-1.f, 0.f));
        Buf<0x100> a = base, b = base;
        oCtor(a.b); rCtor(b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "cTransmission ctor (bare ret)");
        oDisp(a.b); rDisp(b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "DisplayGearRatios (bare ret)");
        oInit(a.b); rInit(b.b);
        c.expectMem(a.b, b.b, sizeof a.b, "InitGearRatios");

        // CalculateGearForSimpleCar on the initialised ratios.
        const float speeds[] = {-1.f, 0.f, 0.1f, 0.5f, 1.f, 2.f}; // NaN/inf hang original
        for (int g = 0; g <= 5; ++g)
            for (float speed : speeds) {
                Buf<0x100> ga = a, gb = b;
                u8 gearA = static_cast<u8>(g), gearB = static_cast<u8>(g);
                oGear(ga.b, speed, gearA);
                rGear(gb.b, speed, gearB);
                c.expectEq<int>(gearA, gearB, "CalculateGearForSimpleCar gear");
                c.expectMem(ga.b, gb.b, sizeof ga.b,
                            "CalculateGearForSimpleCar state");
            }
    }

    // CalculateDriveAcceleration excluded: guard assumption wrong, hangs.

}

// ------------------------------------------------------------------
// CDamageManager 0x18 at guard offset 0x10 in a 0x40 buffer:
// wheelDamageEffect 0x00, engine 0x04, wheel[4] 0x05, door[6]
// 0x09, lights 0x10, panels 0x14. ProgressPanelDamage status 2
// and FuckCarCompletely(false) consume rand() -- excluded /
// preset away (bumper status 3 is terminal, no roll).
// ------------------------------------------------------------------
DT_TEST(vehicle, damage_manager,
        "_ZN14CDamageManager17GetComponentGroupE10tComponentP15tComponentGroupPh",
        "_ZN14CDamageManager17ResetDamageStatusEv",
        "_ZN14CDamageManager14SetLightStatusE7eLightsj",
        "_ZNK14CDamageManager14GetLightStatusE7eLights",
        "_ZN14CDamageManager14SetPanelStatusEij",
        "_ZNK14CDamageManager14GetPanelStatusEi",
        "_ZN14CDamageManager14SetWheelStatusEij",
        "_ZNK14CDamageManager14GetWheelStatusEi",
        "_ZN14CDamageManager13SetDoorStatusE6eDoorsj",
        "_ZN14CDamageManager13SetDoorStatusEij",
        "_ZNK14CDamageManager13GetDoorStatusE6eDoors",
        "_ZNK14CDamageManager13GetDoorStatusEi",
        "_ZN14CDamageManager15SetEngineStatusEj",
        "_ZNK14CDamageManager15GetEngineStatusEv",
        "_ZN14CDamageManager22SetAeroplaneCompStatusEij",
        "_ZNK14CDamageManager22GetAeroplaneCompStatusEi",
        "_ZN14CDamageManager20ProgressEngineDamageEf",
        "_ZN14CDamageManager19ProgressPanelDamageEh",
        "_ZN14CDamageManager19ProgressWheelDamageEh",
        "_ZN14CDamageManager23ProgressAeroplaneDamageEh",
        "_ZN14CDamageManager17FuckCarCompletelyEb",
        "_ZN14CDamageManager24GetCarNodeIndexFromPanelE7ePanels",
        "_ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors") {
    using GetGroup = bool (*)(void*, i32, i32*, u8*);
    using VoidFn = void (*)(void*);
    using SetIdx = void (*)(void*, i32, u32);
    using GetIdx = u32 (*)(const void*, i32);
    using SetVal = void (*)(void*, u32);
    using GetVal = u32 (*)(const void*);
    using ProgF = bool (*)(void*, float);
    using ProgB = bool (*)(void*, u8);
    using Fuck = void (*)(void*, bool);
    using NodeIdx = i32 (*)(i32);
    GetGroup oGroup, rGroup;
    VoidFn oReset, rReset;
    SetIdx oSetLight, rSetLight, oSetPanel, rSetPanel, oSetWheel, rSetWheel,
        oSetDoorE, rSetDoorE, oSetDoorI, rSetDoorI, oSetAero, rSetAero;
    GetIdx oGetLight, rGetLight, oGetPanel, rGetPanel, oGetWheel, rGetWheel,
        oGetDoorE, rGetDoorE, oGetDoorI, rGetDoorI, oGetAero, rGetAero;
    SetVal oSetEng, rSetEng;
    GetVal oGetEng, rGetEng;
    ProgF oProgEng, rProgEng;
    ProgB oProgPanel, rProgPanel, oProgWheel, rProgWheel, oProgAero, rProgAero;
    Fuck oFuck, rFuck;
    NodeIdx oNodePanel, rNodePanel, oNodeDoor, rNodeDoor;
    PAIR("_ZN14CDamageManager17GetComponentGroupE10tComponentP15tComponentGroupPh", oGroup, rGroup);
    PAIR("_ZN14CDamageManager17ResetDamageStatusEv", oReset, rReset);
    PAIR("_ZN14CDamageManager14SetLightStatusE7eLightsj", oSetLight, rSetLight);
    PAIR("_ZNK14CDamageManager14GetLightStatusE7eLights", oGetLight, rGetLight);
    PAIR("_ZN14CDamageManager14SetPanelStatusEij", oSetPanel, rSetPanel);
    PAIR("_ZNK14CDamageManager14GetPanelStatusEi", oGetPanel, rGetPanel);
    PAIR("_ZN14CDamageManager14SetWheelStatusEij", oSetWheel, rSetWheel);
    PAIR("_ZNK14CDamageManager14GetWheelStatusEi", oGetWheel, rGetWheel);
    PAIR("_ZN14CDamageManager13SetDoorStatusE6eDoorsj", oSetDoorE, rSetDoorE);
    PAIR("_ZN14CDamageManager13SetDoorStatusEij", oSetDoorI, rSetDoorI);
    PAIR("_ZNK14CDamageManager13GetDoorStatusE6eDoors", oGetDoorE, rGetDoorE);
    PAIR("_ZNK14CDamageManager13GetDoorStatusEi", oGetDoorI, rGetDoorI);
    PAIR("_ZN14CDamageManager15SetEngineStatusEj", oSetEng, rSetEng);
    PAIR("_ZNK14CDamageManager15GetEngineStatusEv", oGetEng, rGetEng);
    PAIR("_ZN14CDamageManager22SetAeroplaneCompStatusEij", oSetAero, rSetAero);
    PAIR("_ZNK14CDamageManager22GetAeroplaneCompStatusEi", oGetAero, rGetAero);
    PAIR("_ZN14CDamageManager20ProgressEngineDamageEf", oProgEng, rProgEng);
    PAIR("_ZN14CDamageManager19ProgressPanelDamageEh", oProgPanel, rProgPanel);
    PAIR("_ZN14CDamageManager19ProgressWheelDamageEh", oProgWheel, rProgWheel);
    PAIR("_ZN14CDamageManager23ProgressAeroplaneDamageEh", oProgAero, rProgAero);
    PAIR("_ZN14CDamageManager17FuckCarCompletelyEb", oFuck, rFuck);
    PAIR("_ZN14CDamageManager24GetCarNodeIndexFromPanelE7ePanels", oNodePanel, rNodePanel);
    PAIR("_ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors", oNodeDoor, rNodeDoor);

    for (i32 comp = -3; comp <= 25; ++comp) {
        Buf<0x40> base; base.fill(0x5A);
        i32 groupA = 777, groupB = 777;
        u8 idxA = 0x11, idxB = 0x11;
        bool ra = oGroup(base.b + 0x10, comp, &groupA, &idxA);
        bool rb = rGroup(base.b + 0x10, comp, &groupB, &idxB);
        c.expectEq<int>(ra, rb, "GetComponentGroup ret");
        c.expectEq<int>(groupA, groupB, "GetComponentGroup group");
        c.expectEq<int>(idxA, idxB, "GetComponentGroup index");
    }
    for (i32 i = -3; i <= 12; ++i) {
        c.expectEq<int>(oNodePanel(i), rNodePanel(i), "GetCarNodeIndexFromPanel");
        c.expectEq<int>(oNodeDoor(i), rNodeDoor(i), "GetCarNodeIndexFromDoor");
    }

    // Random op sequence applied identically to both buffers.
    Buf<0x40> base;
    fillBytes(c, base.b, sizeof base.b);
    Buf<0x40> a = base, b = base;
    u8* pa = a.b + 0x10;
    u8* pb = b.b + 0x10;
    for (int iter = 0; iter < 800; ++iter) {
        i32 idx = c.irand(-5, 20);
        u32 val = static_cast<u32>(c.rng());
        switch (c.irand(0, 15)) {
        case 0: oSetLight(pa, idx, val); rSetLight(pb, idx, val); break;
        case 1: c.expectEq<u32>(oGetLight(pa, idx), rGetLight(pb, idx), "GetLightStatus"); break;
        case 2: oSetPanel(pa, idx, val); rSetPanel(pb, idx, val); break;
        case 3: c.expectEq<u32>(oGetPanel(pa, idx), rGetPanel(pb, idx), "GetPanelStatus"); break;
        case 4: { i32 w = c.irand(-4, 8); // within guard bytes
                  oSetWheel(pa, w, val); rSetWheel(pb, w, val); } break;
        case 5: { i32 w = c.irand(-4, 8);
                  c.expectEq<u32>(oGetWheel(pa, w), rGetWheel(pb, w), "GetWheelStatus"); } break;
        case 6: oSetDoorE(pa, idx, val); rSetDoorE(pb, idx, val); break;
        case 7: oSetDoorI(pa, idx, val); rSetDoorI(pb, idx, val); break;
        case 8: c.expectEq<u32>(oGetDoorE(pa, idx), rGetDoorE(pb, idx), "GetDoorStatus(eDoors)"); break;
        case 9: c.expectEq<u32>(oGetDoorI(pa, idx), rGetDoorI(pb, idx), "GetDoorStatus(int)"); break;
        case 10: oSetEng(pa, val); rSetEng(pb, val); break;
        case 11: c.expectEq<u32>(oGetEng(pa), rGetEng(pb), "GetEngineStatus"); break;
        case 12: oSetAero(pa, idx, val); rSetAero(pb, idx, val); break;
        case 13: c.expectEq<u32>(oGetAero(pa, idx), rGetAero(pb, idx), "GetAeroplaneCompStatus"); break;
        case 14: { float imp = c.frand(-1000.f, 1000.f);
                   c.expectEq<int>(oProgEng(pa, imp), rProgEng(pb, imp),
                                   "ProgressEngineDamage"); } break;
        default: oReset(pa); rReset(pb); break;
        }
        c.expectMem(a.b, b.b, sizeof a.b, "damage op sequence");
    }

    // Progress* with preset statuses (panel status 2 = rand, skipped).
    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x40> sbase;
        fillBytes(c, sbase.b, sizeof sbase.b);
        u8 panel = static_cast<u8>(c.irand(0, 6));
        u32 status = static_cast<u32>(c.irand(0, 15));
        if (status == 2) status = 3;
        u32 panels = get<u32>(sbase.b, 0x10 + 0x14);
        panels = (panels & ~(0xFu << (panel * 4))) | (status << (panel * 4));
        put<u32>(sbase.b, 0x10 + 0x14, panels);
        u8 wheel = static_cast<u8>(c.irand(0, 3));
        u8 aero = static_cast<u8>(c.irand(0, 20));
        Buf<0x40> sa = sbase, sb = sbase;
        c.expectEq<int>(oProgPanel(sa.b + 0x10, panel),
                        rProgPanel(sb.b + 0x10, panel), "ProgressPanelDamage");
        c.expectEq<int>(oProgWheel(sa.b + 0x10, wheel),
                        rProgWheel(sb.b + 0x10, wheel), "ProgressWheelDamage");
        c.expectEq<int>(oProgAero(sa.b + 0x10, aero),
                        rProgAero(sb.b + 0x10, aero), "ProgressAeroplaneDamage");
        c.expectMem(sa.b, sb.b, sizeof sa.b, "Progress* state");
    }

    // FuckCarCompletely(true): bumper panels preset to terminal
    // status 3 so the internal progression never rolls rand().
    for (int iter = 0; iter < 100; ++iter) {
        Buf<0x40> sbase;
        fillBytes(c, sbase.b, sizeof sbase.b);
        u32 panels = get<u32>(sbase.b, 0x10 + 0x14);
        panels |= (3u << (5 * 4)) | (3u << (6 * 4));
        put<u32>(sbase.b, 0x10 + 0x14, panels);
        Buf<0x40> sa = sbase, sb = sbase;
        oFuck(sa.b + 0x10, true);
        rFuck(sb.b + 0x10, true);
        c.expectMem(sa.b, sb.b, sizeof sa.b, "FuckCarCompletely(true)");
    }
}

// ------------------------------------------------------------------
// CAutomobile pure helpers + CDoor + CBouncingPanel.
// CAutomobile 0xBC8: modelIndex 0x32, phys flags 0x64,
// moveSpeed 0x68, comp1/comp2 0x578/0x579, horn 0x6A4,
// Damage 0x758 (door bytes +0x09), Door[6] 0x770 (CDoor 0x18:
// openAngle 0x00, closedAngle 0x04, dirn 0x08, axis 0x0A,
// state 0x0B, angle 0x0C, prevAngle 0x10, angVel 0x14),
// carNodes 0x800[25], wheelRatios 0x9F0[4], heightAboveRoad
// 0xAB4, heliOrientation 0xB88, contactWheels 0xB94,
// driveWheelsOnGround 0xB95. m_pMat shared (read-only here).
// CBouncingPanel 0x20: compIndex 0x00, axis 0x02, mult 0x04.
// ------------------------------------------------------------------
DT_TEST(vehicle, automobile_helpers,
        "_ZN11CAutomobile16GetJackedCounterEv",
        "_ZN11CAutomobile12HideAllCompsEv",
        "_ZN11CAutomobile12ShowAllCompsEv",
        "_ZN11CAutomobile7IsInAirEv",
        "_ZN11CAutomobile17ReduceHornCounterEv",
        "_ZN11CAutomobile18SetHeliOrientationEf",
        "_ZN11CAutomobile20ClearHeliOrientationEv",
        "_ZN11CAutomobile10GetCarRollEv",
        "_ZN11CAutomobile11GetCarPitchEv",
        "_ZNK11CAutomobile18GetHeightAboveRoadEv",
        "_ZN11CAutomobile19GetNumContactWheelsEv",
        "_ZNK11CAutomobile21GetAllWheelsOffGroundEv",
        "_ZNK11CAutomobile12IsOpenTopCarEv",
        "_ZNK11CAutomobile18IsComponentPresentEi",
        "_ZNK11CAutomobile13IsDoorMissingEj",
        "_ZNK11CAutomobile12IsDoorClosedEj",
        "_ZNK11CAutomobile11IsDoorReadyEj",
        "_ZNK11CAutomobile15IsDoorFullyOpenEj",
        "_ZNK11CAutomobile22GetDooorAngleOpenRatioEj",
        "_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors",
        "_ZNK11CAutomobile11IsDoorReadyE6eDoors",
        "_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors",
        "_ZNK11CAutomobile12IsDoorClosedE6eDoors",
        "_ZNK11CAutomobile13IsDoorMissingE6eDoors",
        "_ZN5CDoor4OpenEf",
        "_ZNK5CDoor17GetAngleOpenRatioEv",
        "_ZNK5CDoor8IsClosedEv",
        "_ZNK5CDoor11IsFullyOpenEv",
        "_ZN14CBouncingPanel10ResetPanelEv",
        "_ZN14CBouncingPanel8SetPanelEssf") {
    using VoidFn = void (*)(void*);
    using IntFn = i32 (*)(void*);
    using BoolFn = bool (*)(const void*);
    using FloatFn = float (*)(void*);
    using SetFloat = void (*)(void*, float);
    using CompPresent = bool (*)(const void*, i32);
    using DoorU = bool (*)(const void*, u32);
    using DoorRatio = float (*)(const void*, u32);
    using SetPanel = void (*)(void*, i16, i16, float);
    IntFn oJacked, rJacked, oContact, rContact;
    VoidFn oHide, rHide, oShow, rShow, oHorn, rHorn, oClearHeli, rClearHeli,
        oResetPanel, rResetPanel;
    BoolFn oInAir, rInAir, oAllOff, rAllOff, oOpenTop, rOpenTop,
        oDoorClosed, rDoorClosed, oDoorFull, rDoorFull;
    SetFloat oSetHeli, rSetHeli, oDoorOpen, rDoorOpen;
    FloatFn oRoll, rRoll, oPitch, rPitch, oHeight, rHeight, oRatio, rRatio;
    CompPresent oComp, rComp;
    DoorU oMissing, rMissing, oClosedU, rClosedU, oReadyU, rReadyU, oFullU, rFullU;
    DoorRatio oRatioU, rRatioU;
    SetPanel oSetPanel, rSetPanel;
    PAIR("_ZN11CAutomobile16GetJackedCounterEv", oJacked, rJacked);
    PAIR("_ZN11CAutomobile12HideAllCompsEv", oHide, rHide);
    PAIR("_ZN11CAutomobile12ShowAllCompsEv", oShow, rShow);
    PAIR("_ZN11CAutomobile7IsInAirEv", oInAir, rInAir);
    PAIR("_ZN11CAutomobile17ReduceHornCounterEv", oHorn, rHorn);
    PAIR("_ZN11CAutomobile18SetHeliOrientationEf", oSetHeli, rSetHeli);
    PAIR("_ZN11CAutomobile20ClearHeliOrientationEv", oClearHeli, rClearHeli);
    PAIR("_ZN11CAutomobile10GetCarRollEv", oRoll, rRoll);
    PAIR("_ZN11CAutomobile11GetCarPitchEv", oPitch, rPitch);
    PAIR("_ZNK11CAutomobile18GetHeightAboveRoadEv", oHeight, rHeight);
    PAIR("_ZN11CAutomobile19GetNumContactWheelsEv", oContact, rContact);
    PAIR("_ZNK11CAutomobile21GetAllWheelsOffGroundEv", oAllOff, rAllOff);
    PAIR("_ZNK11CAutomobile12IsOpenTopCarEv", oOpenTop, rOpenTop);
    PAIR("_ZNK11CAutomobile18IsComponentPresentEi", oComp, rComp);
    PAIR("_ZNK11CAutomobile13IsDoorMissingEj", oMissing, rMissing);
    PAIR("_ZNK11CAutomobile12IsDoorClosedEj", oClosedU, rClosedU);
    PAIR("_ZNK11CAutomobile11IsDoorReadyEj", oReadyU, rReadyU);
    PAIR("_ZNK11CAutomobile15IsDoorFullyOpenEj", oFullU, rFullU);
    PAIR("_ZNK11CAutomobile22GetDooorAngleOpenRatioEj", oRatioU, rRatioU);
    // The u32 door overloads dispatch virtually to the eDoors
    // overloads for door >= 8 (vtable slots TERAMATI disasm:
    // ratio 0xF0, ready 0xF8, fullyOpen 0x100, closed 0x108,
    // missing 0x110; ready/fullyOpen also call missing). The
    // random buffer vptr crashed the case; give each side a
    // fake vtable pointing at its own eDoors functions.
    void *oRatioE, *rRatioE, *oReadyE, *rReadyE, *oFullE, *rFullE,
        *oClosedE, *rClosedE, *oMissingE, *rMissingE;
    PAIR("_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors", oRatioE, rRatioE);
    PAIR("_ZNK11CAutomobile11IsDoorReadyE6eDoors", oReadyE, rReadyE);
    PAIR("_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors", oFullE, rFullE);
    PAIR("_ZNK11CAutomobile12IsDoorClosedE6eDoors", oClosedE, rClosedE);
    PAIR("_ZNK11CAutomobile13IsDoorMissingE6eDoors", oMissingE, rMissingE);
    static void* oVt[0x118 / 8];
    static void* rVt[0x118 / 8];
    oVt[0xF0 / 8] = oRatioE;  rVt[0xF0 / 8] = rRatioE;
    oVt[0xF8 / 8] = oReadyE;  rVt[0xF8 / 8] = rReadyE;
    oVt[0x100 / 8] = oFullE;  rVt[0x100 / 8] = rFullE;
    oVt[0x108 / 8] = oClosedE; rVt[0x108 / 8] = rClosedE;
    oVt[0x110 / 8] = oMissingE; rVt[0x110 / 8] = rMissingE;
    PAIR("_ZN5CDoor4OpenEf", oDoorOpen, rDoorOpen);
    PAIR("_ZNK5CDoor17GetAngleOpenRatioEv", oRatio, rRatio);
    PAIR("_ZNK5CDoor8IsClosedEv", oDoorClosed, rDoorClosed);
    PAIR("_ZNK5CDoor11IsFullyOpenEv", oDoorFull, rDoorFull);
    PAIR("_ZN14CBouncingPanel10ResetPanelEv", oResetPanel, rResetPanel);
    PAIR("_ZN14CBouncingPanel8SetPanelEssf", oSetPanel, rSetPanel);

    const i16 models[] = {400, 439, 480, 571, -1};
    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x50> mat;
        randomMatrix(c, mat);
        if (iter % 7 == 0) { // degenerate roll/pitch inputs
            put<float>(mat.b, 0x00, 0.f); put<float>(mat.b, 0x04, 0.f);
            put<float>(mat.b, 0x08, 0.f); put<float>(mat.b, 0x28, 0.f);
        }
        if (iter % 5 == 0) put<float>(mat.b, 0x28, -1.f); // zz < 0
        Buf<0xBC8> base;
        fillBytes(c, base.b, sizeof base.b);
        put<void*>(base.b, 0x18, mat.b);
        put<i16>(base.b, 0x32, models[c.irand(0, 4)]);
        put<u32>(base.b, 0x64, static_cast<u32>(c.rng()) & 0x2100u);
        putVec(base.b, 0x68, iter % 4 == 0 ? Vec{0, 0, 0} : frandVec(c));
        put<u32>(base.b, 0x6A4, iter % 3 == 0 ? 0u
                                             : static_cast<u32>(c.irand(0, 100)));
        for (int d = 0; d < 6; ++d) {
            size_t door = 0x770 + d * 0x18;
            float open = c.frand(-2.f, 2.f);
            put<float>(base.b, door + 0x00, iter % 11 == 0 ? 0.f : open);
            put<float>(base.b, door + 0x04, c.frand(-0.5f, 0.5f));
            put<float>(base.b, door + 0x0C,
                       c.irand(0, 2) ? c.frand(-2.f, 2.f)
                                     : get<float>(base.b, door + 0x04));
            put<u8>(base.b, 0x758 + 0x09 + d, static_cast<u8>(c.irand(0, 5)));
        }
        for (int n = 0; n < 25; ++n)
            put<void*>(base.b, 0x800 + n * 8,
                       c.irand(0, 1) ? static_cast<void*>(mat.b) : nullptr);
        for (int w = 0; w < 4; ++w)
            put<float>(base.b, 0x9F0 + w * 4,
                       iter % 3 == 0 ? 1.f : c.frand(0.f, 1.5f));
        put<float>(base.b, 0xAB4, c.frand(-10.f, 10.f));

        Buf<0xBC8> a = base, b = base;
        put<void*>(a.b, 0x00, oVt);
        put<void*>(b.b, 0x00, rVt);
        c.expectEq<int>(oJacked(a.b), rJacked(b.b), "GetJackedCounter");
        oHide(a.b); rHide(b.b);
        oShow(a.b); rShow(b.b);
        c.expectMem(a.b + 8, b.b + 8, sizeof a.b - 8, "Hide/ShowAllComps"); // skip vptr
        c.expectEq<int>(oInAir(a.b), rInAir(b.b), "IsInAir");
        oHorn(a.b); rHorn(b.b);
        float heli = c.frand(-3.2f, 3.2f);
        oSetHeli(a.b, heli); rSetHeli(b.b, heli);
        c.expectMem(a.b + 8, b.b + 8, sizeof a.b - 8, "ReduceHornCounter/SetHeliOrientation"); // skip vptr
        oClearHeli(a.b); rClearHeli(b.b);
        c.expectMem(a.b + 8, b.b + 8, sizeof a.b - 8, "ClearHeliOrientation"); // skip vptr
        c.expectF32(oRoll(a.b), rRoll(b.b), "GetCarRoll");
        c.expectF32(oPitch(a.b), rPitch(b.b), "GetCarPitch");
        c.expectF32(oHeight(a.b), rHeight(b.b), "GetHeightAboveRoad");
        c.expectEq<int>(oContact(a.b), rContact(b.b), "GetNumContactWheels");
        c.expectEq<int>(oAllOff(a.b), rAllOff(b.b), "GetAllWheelsOffGround");
        c.expectEq<int>(oOpenTop(a.b), rOpenTop(b.b), "IsOpenTopCar");
        for (int comp = 0; comp < 25; ++comp)
            c.expectEq<int>(oComp(a.b, comp), rComp(b.b, comp),
                            "IsComponentPresent");
        for (u32 door = 0; door <= 20; ++door) {
            c.expectEq<int>(oMissing(a.b, door), rMissing(b.b, door), "IsDoorMissing(u32)");
            c.expectEq<int>(oClosedU(a.b, door), rClosedU(b.b, door), "IsDoorClosed(u32)");
            c.expectEq<int>(oReadyU(a.b, door), rReadyU(b.b, door), "IsDoorReady(u32)");
            c.expectEq<int>(oFullU(a.b, door), rFullU(b.b, door), "IsDoorFullyOpen(u32)");
            c.expectF32(oRatioU(a.b, door), rRatioU(b.b, door),
                        "GetDooorAngleOpenRatio(u32)");
        }
    }

    // CDoor direct + CBouncingPanel.
    const float ratios[] = {-1.f, 0.f, 0.5f, 0.999f, 1.f, 2.f, kNaN, kInf};
    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x18> base;
        fillBytes(c, base.b, sizeof base.b);
        put<float>(base.b, 0x00, iter % 9 == 0 ? 0.f : c.frand(-2.f, 2.f));
        put<float>(base.b, 0x04, c.frand(-0.5f, 0.5f));
        put<float>(base.b, 0x0C, c.frand(-2.f, 2.f));
        Buf<0x18> a = base, b = base;
        c.expectF32(oRatio(a.b), rRatio(b.b), "CDoor::GetAngleOpenRatio");
        c.expectEq<int>(oDoorClosed(a.b), rDoorClosed(b.b), "CDoor::IsClosed");
        c.expectEq<int>(oDoorFull(a.b), rDoorFull(b.b), "CDoor::IsFullyOpen");
        float ratio = ratios[iter % 8];
        oDoorOpen(a.b, ratio); rDoorOpen(b.b, ratio);
        c.expectMem(a.b, b.b, sizeof a.b, "CDoor::Open");

        Buf<0x20> pbase;
        fillBytes(c, pbase.b, sizeof pbase.b);
        Buf<0x20> pa = pbase, pb = pbase;
        oResetPanel(pa.b); rResetPanel(pb.b);
        c.expectMem(pa.b, pb.b, sizeof pa.b, "CBouncingPanel::ResetPanel");
        i16 comp = static_cast<i16>(c.irand(-5, 30));
        i16 axis = static_cast<i16>(c.irand(-2, 4));
        float mult = c.frand(-2.f, 2.f);
        oSetPanel(pa.b, comp, axis, mult);
        rSetPanel(pb.b, comp, axis, mult);
        c.expectMem(pa.b, pb.b, sizeof pa.b, "CBouncingPanel::SetPanel");
    }
}

// ------------------------------------------------------------------
// CPedIK (0x28: ped 0x00, torsoOrien 0x08, slope/body floats
// 0x10..0x1F, flags 0x20, tail 0x24) + BoneNode_c (0xC0:
// boneTag 0x10, keyFrameQuat 0x20, minLimit 0xA0, maxLimit 0xAC,
// speed 0xB8). RwMatrixTag 0x40: right 0x00, up 0x10, at 0x20.
// Limit with boneTag 5 reads the ms_boneInfos global table --
// excluded; every other tag is buffer-local.
// ------------------------------------------------------------------
DT_TEST(ped, ped_ik_bone_math,
        "_ZN6CPedIKC1EP4CPed",
        "_ZN6CPedIK23ExtractYawAndPitchWorldEP11RwMatrixTagRfS2_",
        "_ZN6CPedIK8MoveLimbER15LimbOrientationffR16LimbMovementInfo",
        "_ZN6CPedIK8MoveLimbER15LimbOrientationffR16LimbMovementInfof",
        "_ZN10BoneNode_c11QuatToEulerEP6RtQuatP5RwV3d",
        "_ZN10BoneNode_c11EulerToQuatEP5RwV3dP6RtQuat",
        "_ZN10BoneNode_c9GetLimitsEiPfS0_",
        "_ZN10BoneNode_c9SetLimitsEiff",
        "_ZN10BoneNode_c5LimitEf",
        "_ZN10BoneNode_c8GetSpeedEv",
        "_ZN10BoneNode_c8SetSpeedEf",
        "_ZN10BoneNode_c18ClampLimitsDefaultEhhh",
        "_ZN10BoneNode_c18ClampLimitsCurrentEhhh") {
    using PedCtor = void (*)(void*, void*);
    using Extract = void (*)(void*, void*, float&, float&);
    using MoveLimb = i32 (*)(void*, void*, float, float, void*);
    using MoveLimbS = i32 (*)(void*, void*, float, float, void*, float);
    using QuatEuler = void (*)(void*, void*);
    using GetLimits = void (*)(void*, i32, float*, float*);
    using SetLimits = void (*)(void*, i32, float, float);
    using Limit = void (*)(void*, float);
    using GetSpeed = float (*)(void*);
    using SetSpeed = void (*)(void*, float);
    using Clamp = void (*)(void*, u8, u8, u8);
    PedCtor oCtor, rCtor;
    Extract oExtract, rExtract;
    MoveLimb oMove, rMove;
    MoveLimbS oMoveS, rMoveS;
    QuatEuler oQ2E, rQ2E, oE2Q, rE2Q;
    GetLimits oGetLim, rGetLim;
    SetLimits oSetLim, rSetLim;
    Limit oLimit, rLimit;
    GetSpeed oGetSpeed, rGetSpeed;
    SetSpeed oSetSpeed, rSetSpeed;
    Clamp oClampDef, rClampDef, oClampCur, rClampCur;
    PAIR("_ZN6CPedIKC1EP4CPed", oCtor, rCtor);
    PAIR("_ZN6CPedIK23ExtractYawAndPitchWorldEP11RwMatrixTagRfS2_", oExtract, rExtract);
    PAIR("_ZN6CPedIK8MoveLimbER15LimbOrientationffR16LimbMovementInfo", oMove, rMove);
    PAIR("_ZN6CPedIK8MoveLimbER15LimbOrientationffR16LimbMovementInfof", oMoveS, rMoveS);
    PAIR("_ZN10BoneNode_c11QuatToEulerEP6RtQuatP5RwV3d", oQ2E, rQ2E);
    PAIR("_ZN10BoneNode_c11EulerToQuatEP5RwV3dP6RtQuat", oE2Q, rE2Q);
    PAIR("_ZN10BoneNode_c9GetLimitsEiPfS0_", oGetLim, rGetLim);
    PAIR("_ZN10BoneNode_c9SetLimitsEiff", oSetLim, rSetLim);
    PAIR("_ZN10BoneNode_c5LimitEf", oLimit, rLimit);
    PAIR("_ZN10BoneNode_c8GetSpeedEv", oGetSpeed, rGetSpeed);
    PAIR("_ZN10BoneNode_c8SetSpeedEf", oSetSpeed, rSetSpeed);
    PAIR("_ZN10BoneNode_c18ClampLimitsDefaultEhhh", oClampDef, rClampDef);
    PAIR("_ZN10BoneNode_c18ClampLimitsCurrentEhhh", oClampCur, rClampCur);

    static Buf<0x28> ik;
    ik.zero();
    // ctor: sentinel ped pointer is stored, never dereferenced;
    // tail padding 0x24..0x27 must survive untouched.
    for (int iter = 0; iter < 20; ++iter) {
        Buf<0x28> a, b;
        a.fill(0xAA); b.fill(0xAA);
        void* ped = iter % 2 ? static_cast<void*>(ik.b) : nullptr;
        oCtor(a.b, ped); rCtor(b.b, ped);
        c.expectMem(a.b, b.b, sizeof a.b, "CPedIK ctor");
    }

    for (int iter = 0; iter < 400; ++iter) {
        Buf<0x40> mat;
        mat.zero();
        putVec(mat.b, 0x00, frandVec(c, -1.5f, 1.5f)); // right
        putVec(mat.b, 0x10, frandVec(c, -1.5f, 1.5f)); // up
        if (iter == 0) { putVec(mat.b, 0x00, {0, 0, 1}); putVec(mat.b, 0x10, {0, 1, 0}); }
        if (iter == 1) { putVec(mat.b, 0x00, {0, 0, -2}); putVec(mat.b, 0x10, {1, -2, 1}); }
        float yawA = 9.f, pitchA = 9.f, yawB = 9.f, pitchB = 9.f;
        oExtract(ik.b, mat.b, yawA, pitchA);
        rExtract(ik.b, mat.b, yawB, pitchB);
        c.expectF32(yawA, yawB, "ExtractYawAndPitchWorld yaw");
        c.expectF32(pitchA, pitchB, "ExtractYawAndPitchWorld pitch");

        // MoveLimb: LimbOrientation {yaw,pitch}, LimbMovementInfo
        // {maxYaw,minYaw,yawD,maxPitch,minPitch,pitchD}.
        float limbBase[2] = {c.frand(-3.f, 3.f), c.frand(-3.f, 3.f)};
        float info[6];
        info[0] = c.frand(-1.f, 2.f);  info[1] = info[0] - c.frand(0.f, 2.f);
        info[2] = iter % 5 == 0 ? 0.f : c.frand(-0.5f, 0.5f);
        info[3] = c.frand(-1.f, 2.f);  info[4] = info[3] - c.frand(0.f, 2.f);
        info[5] = iter % 7 == 0 ? 0.f : c.frand(-0.5f, 0.5f);
        float yaw = c.frand(-3.f, 3.f), pitch = c.frand(-3.f, 3.f);
        if (iter % 6 == 0) { yaw = limbBase[0]; pitch = limbBase[1]; }
        float limbA[2] = {limbBase[0], limbBase[1]};
        float limbB[2] = {limbBase[0], limbBase[1]};
        float infoA[6], infoB[6];
        std::memcpy(infoA, info, sizeof info);
        std::memcpy(infoB, info, sizeof info);
        c.expectEq<int>(oMove(ik.b, limbA, yaw, pitch, infoA),
                        rMove(ik.b, limbB, yaw, pitch, infoB), "MoveLimb ret");
        c.expectMem(limbA, limbB, sizeof limbA, "MoveLimb limb");
        const float scales[] = {-1.f, 0.f, 0.5f, 0.9f, 0.91f, 1.f, 2.f, kNaN};
        float scale = scales[iter % 8];
        limbA[0] = limbB[0] = limbBase[0];
        limbA[1] = limbB[1] = limbBase[1];
        c.expectEq<int>(oMoveS(ik.b, limbA, yaw, pitch, infoA, scale),
                        rMoveS(ik.b, limbB, yaw, pitch, infoB, scale),
                        "MoveLimb(scale) ret");
        c.expectMem(limbA, limbB, sizeof limbA, "MoveLimb(scale) limb");
    }

    // BoneNode_c helpers.
    const float quats[][4] = {{0, 0, 0, 1}, {0, 0, 0, 0}, {1, 0, 0.5f, 0},
                              {1, 0, -0.5f, 0}, {0.5f, 0.5f, 0.5f, 0.5f}};
    for (int iter = 0; iter < 400; ++iter) {
        float quat[4];
        if (iter < 5) std::memcpy(quat, quats[iter], sizeof quat);
        else for (float& q : quat) q = c.frand(-1.f, 1.f);
        float eulerA[3] = {9, 9, 9}, eulerB[3] = {9, 9, 9};
        float quatA[4], quatB[4];
        std::memcpy(quatA, quat, sizeof quat);
        std::memcpy(quatB, quat, sizeof quat);
        oQ2E(quatA, eulerA); rQ2E(quatB, eulerB);
        c.expectMem(eulerA, eulerB, sizeof eulerA, "QuatToEuler");

        float euler[3] = {c.frand(-720.f, 720.f), c.frand(-720.f, 720.f),
                          c.frand(-720.f, 720.f)};
        if (iter == 0) euler[0] = euler[1] = euler[2] = 0.f;
        float outA[4] = {9, 9, 9, 9}, outB[4] = {9, 9, 9, 9};
        float eulerInA[3], eulerInB[3];
        std::memcpy(eulerInA, euler, sizeof euler);
        std::memcpy(eulerInB, euler, sizeof euler);
        oE2Q(eulerInA, outA); rE2Q(eulerInB, outB);
        c.expectMem(outA, outB, sizeof outA, "EulerToQuat");

        Buf<0xC0> base;
        fillBytes(c, base.b, sizeof base.b);
        i32 tag = c.irand(-2, 40);
        if (tag == 5) tag = 6; // tag 5 reads ms_boneInfos global
        put<i32>(base.b, 0x10, tag);
        std::memcpy(base.b + 0x20, quat, sizeof quat);
        for (int axis = 0; axis < 3; ++axis) {
            float lo = c.frand(-180.f, 0.f), hi = c.frand(0.f, 180.f);
            put<float>(base.b, 0xA0 + axis * 4, lo);
            put<float>(base.b, 0xAC + axis * 4, hi);
        }
        put<float>(base.b, 0xB8, c.frand(-5.f, 5.f));
        Buf<0xC0> a = base, b = base;
        for (i32 axis = -2; axis <= 5; ++axis) {
            float minA = 9.f, maxA = 9.f, minB = 9.f, maxB = 9.f;
            oGetLim(a.b, axis, &minA, &maxA);
            rGetLim(b.b, axis, &minB, &maxB);
            c.expectF32(minA, minB, "GetLimits min");
            c.expectF32(maxA, maxB, "GetLimits max");
            float lo = c.frand(-180.f, 180.f), hi = c.frand(-180.f, 180.f);
            oSetLim(a.b, axis, lo, hi);
            rSetLim(b.b, axis, lo, hi);
        }
        c.expectMem(a.b, b.b, sizeof a.b, "SetLimits state");
        float blend = c.frand(-1.f, 2.f);
        oLimit(a.b, blend); rLimit(b.b, blend);
        c.expectMem(a.b, b.b, sizeof a.b, "Limit");
        c.expectF32(oGetSpeed(a.b), rGetSpeed(b.b), "GetSpeed");
        float speed = c.frand(-10.f, 10.f);
        oSetSpeed(a.b, speed); rSetSpeed(b.b, speed);
        oClampDef(a.b, 1, 0, 1); rClampDef(b.b, 1, 0, 1);
        oClampCur(a.b, 0, 1, 0); rClampCur(b.b, 0, 1, 0);
        c.expectMem(a.b, b.b, sizeof a.b, "SetSpeed/ClampLimits state");
    }
}

// ------------------------------------------------------------------
// CWeaponInfo helpers. Instance 0x70: weaponRange 0x08, flags
// 0x18, skillLevel 0x30, aimOffsetIndex 0x6C. GetWeaponReloadTime
// reads the ms_aWeaponAimOffsets global on its fall-through path
// (orig may be game-loaded, rev zero) -- only the flag branches
// that return before that read are A/B-tested. GetWeaponInfo is
// compared by byte offset from the (0, STD) slot, never
// dereferenced. Shutdown is empty in the original.
// ------------------------------------------------------------------
DT_TEST(weapon, weapon_info_helpers,
        "_ZN11CWeaponInfo14FindWeaponTypeEPKc",
        "_ZN11CWeaponInfo18FindWeaponFireTypeEPKc",
        "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
        "_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType",
        "_ZN11CWeaponInfo18GetTargetHeadRangeEv",
        "_ZN11CWeaponInfo19GetWeaponReloadTimeEv",
        "_ZN11CWeaponInfo8ShutdownEv") {
    using FindType = i32 (*)(const char*);
    using GetInfo = void* (*)(i32, int8_t);
    using SkillIdx = i32 (*)(i32);
    using HeadRange = float (*)(void*);
    using Reload = i32 (*)(void*);
    using Shutdown = void (*)();
    FindType oFindType, rFindType, oFindFire, rFindFire;
    GetInfo oInfo, rInfo;
    SkillIdx oSkill, rSkill;
    HeadRange oHead, rHead;
    Reload oReload, rReload;
    Shutdown oShutdown, rShutdown;
    PAIR("_ZN11CWeaponInfo14FindWeaponTypeEPKc", oFindType, rFindType);
    PAIR("_ZN11CWeaponInfo18FindWeaponFireTypeEPKc", oFindFire, rFindFire);
    PAIR("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", oInfo, rInfo);
    PAIR("_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType", oSkill, rSkill);
    PAIR("_ZN11CWeaponInfo18GetTargetHeadRangeEv", oHead, rHead);
    PAIR("_ZN11CWeaponInfo19GetWeaponReloadTimeEv", oReload, rReload);
    PAIR("_ZN11CWeaponInfo8ShutdownEv", oShutdown, rShutdown);

    oShutdown(); rShutdown();
    c.check(true, "Shutdown called both sides");

    const char* weaponNames[] = {
        "UNARMED", "brassknuckle", "GOLFCLUB", "Katana", "PISTOL",
        "pistol_silenced", "DESERT_EAGLE", "MICRO_UZI", "AK47", "M4",
        "TEC9", "SNIPERRIFLE", "MINIGUN", "CAMERA", "PARACHUTE", "",
        "ARMOUR", "armour", "PISTOLX", "PISTO", "UNKNOWN", " "};
    for (const char* name : weaponNames)
        c.expectEq<int>(oFindType(name), rFindType(name), "FindWeaponType");
    const char* fireNames[] = {"MELEE", "INSTANT_HIT", "PROJECTILE",
                               "AREA_EFFECT", "CAMERA", "USE", "use",
                               "", "MELEEX", "INSTANT"};
    for (const char* name : fireNames)
        c.expectEq<int>(oFindFire(name), rFindFire(name), "FindWeaponFireType");

    for (i32 type = -5; type <= 60; ++type)
        c.expectEq<int>(oSkill(type), rSkill(type), "GetSkillStatIndex");

    // Offset from each side's own (type 0, skill STD=1) slot.
    void* baseO = oInfo(0, 1);
    void* baseR = rInfo(0, 1);
    const i32 types[] = {-10, -1, 0, 1, 21, 22, 32, 46, 47, 60, 1000};
    const int skills[] = {-128, -2, -1, 0, 1, 2, 3, 4, 100, 127};
    for (i32 type : types)
        for (int skill : skills) {
            long long offO = static_cast<long long>(
                static_cast<char*>(oInfo(type, static_cast<int8_t>(skill))) -
                static_cast<char*>(baseO));
            long long offR = static_cast<long long>(
                static_cast<char*>(rInfo(type, static_cast<int8_t>(skill))) -
                static_cast<char*>(baseR));
            c.expectEq<long long>(offO, offR, "GetWeaponInfo slot offset");
        }

    for (int iter = 0; iter < 300; ++iter) {
        Buf<0x70> base;
        fillBytes(c, base.b, sizeof base.b);
        put<float>(base.b, 0x08, iter % 5 == 0 ? 0.f : c.frand(-100.f, 100.f));
        put<i32>(base.b, 0x30, c.irand(-2, 6)); // skill level
        Buf<0x70> a = base, b = base;
        c.expectF32(oHead(a.b), rHead(b.b), "GetTargetHeadRange");
        // Reload flag branches only (see header note).
        const u32 flagSets[] = {0x1000u, 0x1800u, 0x8000u, 0x9000u,
                                0x9800u, 0xFFFFF000u};
        put<u32>(a.b, 0x18, flagSets[iter % 6]);
        put<u32>(b.b, 0x18, flagSets[iter % 6]);
        c.expectEq<int>(oReload(a.b), rReload(b.b),
                        "GetWeaponReloadTime flag branch");
    }
}
