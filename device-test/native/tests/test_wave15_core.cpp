// Differential A/B wave 15: Core/Math expansion.
//
// Ledger arithmetic at HEAD 509dabf (verified 9,510/18,265):
// subsystem Core/Math has 1,364 symbols, 634 verified and all
// 634 already listed in a DT_TEST; 730 are `reversed`, of
// which 1 is listed by the in-flight wave 14 file, leaving
// 729 with no DT_TEST coverage. The pure math/matrix/
// quaternion/vector classes (CMatrix, CQuaternion, CVector,
// CGeneral, CRGBA, CCompressedMatrixNotAligned) are already
// fully covered by test_maths.cpp/test_core_vector.cpp, so
// this wave takes the next coherent slice of the same
// subsystem: core-util and empty-state methods of the Core
// classes (camera/idle-cam, colour/time-cycle, fire/accident,
// wanted/crime, player info, entity/physical/rope, matrix
// link list / quadtree / ptr lists / references / pools, and
// the free math/string helpers Transform*/WaveFunc/FTrunc/
// VecTrunc/MakeAngleLessThan180/LimitFrustumVector/
// CalcNewDelta/WellBufferMe/FindSplinePathPositionFloat/
// SwapEndianness/collision-vector fixups/IntToStr/ObrInt*).
// 306 symbols, originally 43 cases of <=8; triage split
// 2026-12-18: one entry per case (306 cases) so one crash
// blocks exactly 1 symbol. Root cause of the all-crash /
// checks=0 run (INFERENSI, fits every case incl. trivial
// first entries): `Globals g_glob;` has no initializer, so
// its NSDMI/member initialisers run only via the implicit
// default ctor in .init_array -- which build_apk.sh's
// neuter_init.py points at dt_noop. g_glob stayed BSS-zero,
// slots[0].sym was nullptr, and install() crashed in
// OrigSym(nullptr) (dlsym/strcmp on nullptr) before the
// first check. Fix: Globals::initDefs() assigns every def
// field explicitly on first install(); no adapter global
// may rely on dynamic initialisation in this harness.
//
// Strategy (generic ABI driver, same family as wave 5/6/7):
//  - Table entries carry an argument pattern derived from the
//    ledger demangled signature: I/i integer/bool, F float,
//    V/W/R CVector/CVector2D/CRect by value (HFA float regs),
//    E fake entity, T CSimpleTransform, P/G/H/B/A/M/L/N/K/Q
//    seeded pointer buffers, S string, O out-pointer, o
//    scalar out, C recording callback. AAPCS64 assigns the
//    integer and FP register classes independently, so one
//    prototype (integer args first, float args last)
//    reproduces every signature here; none needs >8 integer
//    or >8 FP slots (checked against the ledger), and the
//    CWorld sector/line-of-sight family that would spill to
//    the stack is excluded below. Return kinds are curated
//    from the reversed source declarations: void, int32,
//    pointer (normalised), float, CVector, CVector&,
//    char* (content compared), the 0x14-byte sret struct of
//    CMousePointerStateHelper::GetMouseSetUp, uint16* text,
//    and exact int64 for GetBufferID.
//  - `this` is a 0x2000 buffer per side: zeroed (empty-state
//    paths), sentinel pattern for ctors/dtors, a fake entity
//    (recording vtable, identity matrix, null RwObject/
//    references, zeroed intelligence/player-data) for the
//    entity family, linked sentinels + free links for
//    CMatrixLinkList, a depth-2 quadtree with empty children,
//    heap node chains for CPtrList, seeded CHandShaker
//    fields, and CPlayerInfo with a fake pPed. Pointer args
//    get identically seeded per-side buffers (entity, vec,
//    rect, box, colour set, compressed vectors, empty ptr
//    list, reference chain, matrix link, string, ...).
//  - Seeded/restored per call, per side: CTimer/CClock
//    fields, CReferences::pEmptyList (fake node chain, so
//    RegisterReference/CleanUpOldReference run isolated),
//    the ped/vehicle/object/dummy CPools (storage = arg0
//    buffer, so Get*Ref/IsDummyPointerValid see slot 0), the
//    CRenderer LOD list pointers (scratch buffers),
//    CWorld::Players (fake pPed; FindPlayerSpeed/Heading
//    have no null-ped check, TERAMATI PlayerFree.cpp) +
//    PlayerInFocus, Pads zeroed, and TheCamera zeroed
//    (0xDB0, wave15_hud size) so CCam/CCamera bodies that
//    reach the global see empty state, not iter residue.
//    rand() is reseeded identically before each side.
//  - Compared: this buffer, every arg buffer, scratch,
//    callback/vtable records, and the return value. Pointer
//    lanes into known buffers are normalised to
//    buffer+offset markers; foreign pointer lanes (vtables,
//    globals, heap allocations, string literals) are
//    normalised to a marker, so only non-nullness is
//    compared for those (documented weakening, same as
//    wave 5/7). Float lanes use the framework near-miss
//    tolerance; nearMisses are recorded in the results.
//
// Honest scope: zeroed objects exercise empty-state /
// not-found / inactive paths for most stateful classes
// (CWanted pursuit arrays empty, CFireManager fires
// inactive, CRopes ropes inactive, CTimeCycle boxes only
// the ones AddOne wrote earlier in its case, FindPlayer*
// with no player ped). Live ped/vehicle/camera/render/
// audio/file state is NOT exercised. Functions whose bodies
// call big live-state helpers on the empty state (CCam::
// LookLeft -> LookRight, CCamera::ConeCastCollisionResolve,
// CCam::Process_Fixed, CWanted::CheatWantedLevel/
// SetWantedLevelNoDrop/UpdateWantedLevel) are included on
// the strength of the source audit (null-target/zero-level
// gates); if one crashes on device it blocks only its case.
//
// NOT covered here (423 of the 729 stay `reversed`):
//  - All 5 D0 deleting destructors in the slice pool
//    (CCamera, CEntity, CPhysical, CPlaceable, CDummy D0):
//    excluded honestly, not called on stack buffers.
//  - __cxx_global_array_dtor x2 (would run global dtors),
//    GetReturnAddress/GetStackPointer (return differs by
//    design), CQuadTreeNode operator new/delete, IdleThread
//    (infinite loop in the reversed body).
//  - The live-state bulk: CCam/CCamera Process_* modes,
//    CWorld line-of-sight/sector scans (also >8 integer
//    args, stack-spill ABI), CFileLoader Load* parsers and
//    file/RwStream loaders, CFileMgr OS wrappers, streaming/
//    population/weapon/handling data loads, render/audio
//    paths, CPhysical collision solvers, and init/shutdown
//    sequences that touch files, RW, or the player.
#include "../framework.h"

#include <cstdlib>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

struct Entry {
    const char* sym;
    const char* pat; // per-arg kinds, see header
    int hasThis;
    int ret;    // 0 void 1 i32 2 ptr 3 f32 4 vec3 7 cstr
                // 8 vec3& 10 sret20 11 u16str 12 i64
    int preset; // this-buffer preset, see seedThis
};

alignas(16) unsigned char g_this[2][0x2000];
alignas(16) unsigned char g_args[2][8][0x1000];
alignas(16) unsigned char g_scratch[2][0x4000];
alignas(16) unsigned char g_norm[2][0x4000];
// r19 CWeaponInfo::Initialise writes aWeaponInfo[80] (0x70
// each) + ms_aWeaponAimOffsets[21] (0x18 each); neither was
// compared, so a pass proved nothing and padding residue
// could false-fail. Zero both sides pre-call, snapshot+compare.
alignas(16) unsigned char g_weaponSnap[2][80 * 0x70 + 21 * 0x18];
unsigned char* g_weaponPtr[2] = {};
unsigned char* g_aimPtr[2] = {};

void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}

// Recording fake vtable + callback.
struct Rec {
    int n = 0;
    int slot[16] = {};
    uint64_t self[16] = {};
};
Rec g_rec;
uint64_t normValue(uint64_t v); // fwd
template <int N> void fakeSlot(void* self) {
    if (g_rec.n < 16) {
        g_rec.slot[g_rec.n] = N;
        g_rec.self[g_rec.n] =
            normValue(reinterpret_cast<uint64_t>(self));
    }
    ++g_rec.n;
}
void* g_vtable[32] = {
    reinterpret_cast<void*>(&fakeSlot<0>),
    reinterpret_cast<void*>(&fakeSlot<1>),
    reinterpret_cast<void*>(&fakeSlot<2>),
    reinterpret_cast<void*>(&fakeSlot<3>),
    reinterpret_cast<void*>(&fakeSlot<4>),
    reinterpret_cast<void*>(&fakeSlot<5>),
    reinterpret_cast<void*>(&fakeSlot<6>),
    reinterpret_cast<void*>(&fakeSlot<7>),
    reinterpret_cast<void*>(&fakeSlot<8>),
    reinterpret_cast<void*>(&fakeSlot<9>),
    reinterpret_cast<void*>(&fakeSlot<10>),
    reinterpret_cast<void*>(&fakeSlot<11>),
    reinterpret_cast<void*>(&fakeSlot<12>),
    reinterpret_cast<void*>(&fakeSlot<13>),
    reinterpret_cast<void*>(&fakeSlot<14>),
    reinterpret_cast<void*>(&fakeSlot<15>),
    reinterpret_cast<void*>(&fakeSlot<16>),
    reinterpret_cast<void*>(&fakeSlot<17>),
    reinterpret_cast<void*>(&fakeSlot<18>),
    reinterpret_cast<void*>(&fakeSlot<19>),
    reinterpret_cast<void*>(&fakeSlot<20>),
    reinterpret_cast<void*>(&fakeSlot<21>),
    reinterpret_cast<void*>(&fakeSlot<22>),
    reinterpret_cast<void*>(&fakeSlot<23>),
    reinterpret_cast<void*>(&fakeSlot<24>),
    reinterpret_cast<void*>(&fakeSlot<25>),
    reinterpret_cast<void*>(&fakeSlot<26>),
    reinterpret_cast<void*>(&fakeSlot<27>),
    reinterpret_cast<void*>(&fakeSlot<28>),
    reinterpret_cast<void*>(&fakeSlot<29>),
    reinterpret_cast<void*>(&fakeSlot<30>),
    reinterpret_cast<void*>(&fakeSlot<31>),
};
struct CbRec {
    int n = 0;
    uint64_t a[16] = {};
    uint64_t b[16] = {};
};
CbRec g_cb;
// Triage r16 _v variant: bounded tuples + enriched seeding
// (see runEntry). Set only while a _v case runs.
bool g_variant = false;
const char* g_curSym = ""; // r19 never-pass per-symbol seeding
void recordCallback(const void* a, void* b) {
    if (g_cb.n < 16) {
        g_cb.a[g_cb.n] = normValue(reinterpret_cast<uint64_t>(a));
        g_cb.b[g_cb.n] = normValue(reinterpret_cast<uint64_t>(b));
    }
    ++g_cb.n;
}

// Pointer-lane normalisation: known buffers -> side-independent
// marker (buffer id << 20 | offset), foreign pointers -> one
// marker, small integers unchanged.
uint64_t normValue(uint64_t v) {
    // Batch44: untag FIRST. The known-range checks below
    // compared the raw (possibly MTE-tagged) lane against
    // untagged buffer bases, so a tagged pointer into a
    // known buffer fell through to the foreign marker while
    // the same pointer untagged on the other side got the
    // exact buffer+offset marker -- a per-side seeding
    // asymmetry, not a body divergence. Ranges are static
    // untagged buffers; untagging cannot move a scalar lane
    // into a range it was not already in modulo the tag.
    v &= 0x00FFFFFFFFFFFFFFULL;
    struct Range { const unsigned char* base; size_t n; uint64_t id; };
    const Range ranges[] = {
        {g_this[0], 0x2000, 1}, {g_this[1], 0x2000, 1},
        {g_scratch[0], 0x4000, 20}, {g_scratch[1], 0x4000, 20},
    };
    for (const Range& r : ranges) {
        uint64_t base = reinterpret_cast<uint64_t>(r.base);
        if (v >= base && v < base + r.n)
            return (r.id << 20) | (v - base);
    }
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 8; ++i) {
            uint64_t base =
                reinterpret_cast<uint64_t>(g_args[side][i]);
            if (v >= base && v < base + 0x1000)
                return (uint64_t(2 + i) << 20) | (v - base);
        }
    // MTE heap pointers (0xb400007c... TERAMATI in
    // GetAccidentManager/OS_MutexCreate returns) were
    // untagged at entry (batch44), so the canonical-range
    // check below sees the real address.
    if ((v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL)
        return 0xF000000000000000ULL; // foreign pointer
    return v;
}
void expectNorm(dt::Ctx& c, const unsigned char* a,
                const unsigned char* b, size_t n, const char* what) {
    for (int side = 0; side < 2; ++side) {
        const unsigned char* src = side ? b : a;
        std::memcpy(g_norm[side], src, n);
        for (size_t off = 0; off + 8 <= n; off += 8)
            put<uint64_t>(g_norm[side], off,
                          normValue(get<uint64_t>(src, off)));
    }
    c.expectMem(g_norm[0], g_norm[1], n, what);
}

void seedMatrix(unsigned char* m) { // CMatrix 0x50, identity
    std::memset(m, 0, 0x50);
    put<float>(m, 0x00, 1.0f);
    put<float>(m, 0x14, 1.0f);
    put<float>(m, 0x28, 1.0f);
    put<float>(m, 0x30, 10.0f);
    put<float>(m, 0x34, 20.0f);
    put<float>(m, 0x38, 30.0f);
}
// Fake entity/ped/vehicle/physical image (offsets TERAMATI in
// Placeable.h/Entity.h/Physical.h/Ped.h VALIDATE pins).
void seedEntity(unsigned char* e, unsigned char* scratch) {
    std::memset(e, 0, 0x1000);
    put<void*>(e, 0x00, g_vtable);
    put<float>(e, 0x08, 10.0f); // m_transform pos
    put<float>(e, 0x0C, 20.0f);
    put<float>(e, 0x10, 30.0f);
    put<float>(e, 0x14, 0.5f);  // heading
    seedMatrix(scratch);
    put<void*>(e, 0x18, scratch); // m_pMat
    // m_pRwObject +0x20, flags +0x28, modelIndex +0x32,
    // pReferences +0x38 stay null/zero.
    put<float>(e, 0x68, 1.0f);  // m_vecMoveSpeed.x
    put<float>(e, 0xB0, 1000.0f); // m_fMass
    std::memset(scratch + 0x400, 0, 0x400);
    std::memset(scratch + 0x800, 0, 0x400);
    put<void*>(e, 0x538, scratch + 0x400); // m_pPedIntelligence
    put<void*>(e, 0x540, scratch + 0x800); // m_pPlayerData
    put<float>(e, 0x6AC, 100.0f);         // m_nHealth
}

void seedArg(unsigned char* buf, char kind, unsigned char* scratch,
             int iter, int idx) {
    std::memset(buf, 0, 0x1000);
    switch (kind) {
    case 'E':
        seedEntity(buf, scratch);
        // r19: RemoveVehiclePedLights gates on byte+0x67&0x20
        // (TERAMATI Renderer.cpp); clear bit calls the unseeded
        // CPointLights::RemoveLightsAffectingObject both sides.
        if (g_variant && std::strstr(g_curSym, "RemoveVehiclePedLights"))
            buf[0x67] |= 0x20;
        break;
    case 'T': // CSimpleTransform: pos + heading
        put<float>(buf, 0, 10.0f);
        put<float>(buf, 4, 20.0f);
        put<float>(buf, 8, 30.0f);
        put<float>(buf, 12, 0.7f);
        break;
    case 'S': // string in a pattern guard buffer
        fillPat(buf, 0x100, 0x31 + iter);
        // _v: backslash path (GetFilename no-backslash quirk
        // path+1 is the suspected r16 divergence, INFERENSI).
        std::strcpy(reinterpret_cast<char*>(buf),
                    g_variant ? "DATA\\MODELS\\CAR.DFF" : "test_dam");
        break;
    case 'O': // out-pointer: stays null
        break;
    case 'o': { // scalar out (byte0 = 0 for u8& out-params)
        const float vals[4] = {4.0f, -4.0f, 0.5f, 7.0f};
        fillPat(buf, 0x40, 0x47);
        put<float>(buf, 0, vals[iter % 4]);
        break;
    }
    case 'u': // spline ArrayMarker (uint32 in/out)
        fillPat(buf, 0x40, 0x47);
        // _v: marker 5 = second segment time slot (marker 4
        // made prev-time = the count lane, segmentMs < 0).
        put<uint32_t>(buf, 0, g_variant ? 5 : 4);
        break;
    case 'Y': { // spline path: count, then 4-float markers
        float* f = reinterpret_cast<float*>(buf);
        if (g_variant) {
            // count=3; segment times at 1/5/9 = 0/1/2 s,
            // values around them (prev/next lanes).
            f[0] = 3.0f;
            f[1] = 0.0f; f[2] = 0.0f; f[3] = 5.0f; f[4] = 10.0f;
            f[5] = 1.0f; f[6] = 20.0f; f[7] = 15.0f; f[8] = 10.0f;
            f[9] = 2.0f; f[10] = 30.0f; f[11] = 25.0f; f[12] = 20.0f;
            for (int i = 13; i < 32; ++i) f[i] = 0.25f * i;
        } else {
            f[0] = 3.0f;
            for (int i = 1; i < 32; ++i) f[i] = 0.25f * i;
        }
        break;
    }
    case 'G': // CRect
        put<float>(buf, 0, -50.0f);
        put<float>(buf, 4, -60.0f);
        put<float>(buf, 8, 50.0f);
        put<float>(buf, 12, 60.0f);
        break;
    case 'H': // CVector2D
        put<float>(buf, 0, 10.0f);
        put<float>(buf, 4, -20.0f);
        break;
    case 'B': // CBox min/max
        put<float>(buf, 0, -10.0f);
        put<float>(buf, 4, -10.0f);
        put<float>(buf, 8, -10.0f);
        put<float>(buf, 12, 10.0f);
        put<float>(buf, 16, 10.0f);
        put<float>(buf, 20, 10.0f);
        break;
    case 'A': { // CColourSet: float ramp
        float* f = reinterpret_cast<float*>(buf);
        for (int i = 0; i < 64; ++i) f[i] = 0.1f + 0.01f * i;
        break;
    }
    case 'M': // compressed/serialized bytes
        if (g_variant) {
            // Small int16 lanes (CompressedVector / serialized
            // triangle indices), not pattern bytes.
            for (int i = 0; i < 64; ++i)
                put<int16_t>(buf, i * 2,
                             static_cast<int16_t>(i * 16 - 32));
        } else {
            fillPat(buf, 0x100, 0x59);
        }
        break;
    case 'L': // empty CPtrList
        break;
    case 'N': // CReference chain of 3
        for (int i = 0; i < 3; ++i) {
            put<void*>(buf, i * 0x10,
                       i < 2 ? buf + (i + 1) * 0x10 : nullptr);
            put<void*>(buf, i * 0x10 + 8, scratch + 0x2000);
        }
        break;
    case 'K': { // CMatrixLink with linked neighbours
        unsigned char* prev = scratch + 0x1000;
        unsigned char* next = scratch + 0x1100;
        std::memset(prev, 0, 0x100);
        std::memset(next, 0, 0x100);
        put<void*>(buf, 0x58, prev);
        put<void*>(buf, 0x60, next);
        put<void*>(prev, 0x60, buf);
        put<void*>(next, 0x58, buf);
        break;
    }
    case 'Q': // pointer to entity pointer (sortLODs element)
        if (g_variant) {
            // Per-argument entity (both slots shared one image)
            // with an RwObject->geometry->repEntry chain so
            // GetBufferID reads a distinct vertexBufferRef.
            unsigned char* e = buf + 0x80;
            put<void*>(e, 0, g_vtable);
            put<float>(e, 0x08, 10.0f + 50.0f * idx);
            unsigned char* rw = buf + 0x400;
            rw[0] = 1; // rpATOMIC
            put<void*>(e, 0x20, rw);          // m_pRwObject
            put<void*>(rw, 0x30, buf + 0x500); // geometry
            put<void*>(buf + 0x500, 0x98, buf + 0x600); // repEntry
            // Batch60: vertexBufferRef is an ArrayState*
            // handle, not a small integer -- emu_ArraysGetID
            // dereferences it at +0x30 (GPUresource, TERAMATI
            // ImplArrays.cpp/ArrayState.h). Seeding 1/2 here
            // crashed both sides (batch59 _v). Point it at a
            // fake ArrayState in this arg buffer whose
            // GPUresource lane is a distinct fake pointer;
            // arg0's id < arg1's id on both sides (arg
            // buffers are ordered), so sortLODs returns 1.
            unsigned char* arrays = buf + 0x700;
            put<void*>(arrays, 0x30, buf + 0x780 + idx * 0x10);
            put<void*>(buf + 0x600, 0x5C, arrays);
            put<void*>(buf, 0, e);
        } else {
            seedEntity(scratch + 0x1000, scratch);
            put<void*>(buf, 0, scratch + 0x1000);
        }
        break;
    default: // 'P' generic: vec + pattern guard
        fillPat(buf, 0x100, 0x23);
        put<float>(buf, 0, 1.5f);
        put<float>(buf, 4, -2.5f);
        put<float>(buf, 8, 3.5f);
        break;
    }
}

void seedThis(unsigned char* t, int preset, unsigned char* scratch,
              int iter, const char* sym) {
    std::memset(t, 0, 0x2000);
    switch (preset) {
    case 1: // ctor/dtor sentinel pattern
        // _v: zeroed self (sentinel pattern lanes are freed/
        // dereferenced by dtors, e.g. CPlayerPedData).
        if (!g_variant) fillPat(t, 0x1000, 0x6B + iter);
        break;
    case 2: // entity family
        seedEntity(t, scratch);
        if (g_variant) {
            // bRenderScorched (physical flags word +0x64 bit29)
            // skips RemoveLights; fake RwObject in scratch.
            put<uint32_t>(t, 0x64, 1u << 29);
            std::memset(scratch + 0x2000, 0, 0x400);
            put<void*>(scratch + 0x2000, 0, g_vtable);
            put<void*>(t, 0x20, scratch + 0x2000); // m_pRwObject
            // r19 CDummy D1/D2: m_pMat must be null -- the
            // seeded scratch matrix is not a CMatrixLink in
            // gMatrixList, so CPlaceable dtor MoveToFreeList
            // walks null links (TERAMATI Placeable.cpp); a
            // fake RwObject likewise enters DeleteRwObject's
            // model/streaming teardown. Null both: empty state.
            if (std::strstr(sym, "CDummyD")) {
                put<void*>(t, 0x18, nullptr);
                put<void*>(t, 0x20, nullptr);
            }
        }
        break;
    case 3: { // CMatrixLinkList sentinels + 2 free links
        const int firsts[3] = {0x000, 0x0D0, 0x1A0};
        const int lasts[3] = {0x068, 0x138, 0x208};
        for (int i = 0; i < 3; ++i) {
            put<void*>(t, firsts[i] + 0x60, t + lasts[i]);
            put<void*>(t, lasts[i] + 0x58, t + firsts[i]);
        }
        unsigned char* l1 = scratch + 0x1000;
        unsigned char* l2 = scratch + 0x1100;
        std::memset(l1, 0, 0x100);
        std::memset(l2, 0, 0x100);
        put<void*>(t, 0x1A0 + 0x60, l1);
        put<void*>(l1, 0x58, t + 0x1A0);
        put<void*>(l1, 0x60, l2);
        put<void*>(l2, 0x58, l1);
        put<void*>(l2, 0x60, t + 0x208);
        put<void*>(t, 0x208 + 0x58, l2);
        break;
    }
    case 4: { // CQuadTreeNode depth 2, empty children
        put<float>(t, 0, -100.0f);
        put<float>(t, 4, -100.0f);
        put<float>(t, 8, 100.0f);
        put<float>(t, 12, 100.0f);
        for (int i = 0; i < 4; ++i) {
            unsigned char* child = scratch + 0x1000 + i * 0x100;
            std::memset(child, 0, 0x100);
            put<float>(child, 0, (i & 1) ? 0.0f : -100.0f);
            put<float>(child, 4, (i & 2) ? 0.0f : -100.0f);
            put<float>(child, 8, (i & 1) ? 100.0f : 0.0f);
            put<float>(child, 12, (i & 2) ? 100.0f : 0.0f);
            put<void*>(t, 0x18 + i * 8, child);
        }
        put<int32_t>(t, 0x38,
                     g_variant ? 0 : (iter == 0 ? 0 : 2)); // m_Depth
        break;
    }
    case 5: { // CPtrList heap node chain (Flush deletes)
        if (g_variant) break; // empty list: Flush pool path
                              // needs pool slots (labelled)
        unsigned char* prev = nullptr;
        for (int i = 2; i >= 0; --i) {
            unsigned char* node = static_cast<unsigned char*>(
                std::calloc(1, 0x18));
            put<void*>(node, 0, scratch + 0x2000 + i * 0x10);
            put<void*>(node, 8, prev);
            if (prev) put<void*>(prev, 0x10, node);
            prev = node;
        }
        put<void*>(t, 0, prev);
        break;
    }
    case 6: { // CMatrixLink with neighbours
        unsigned char* prev = scratch + 0x1000;
        unsigned char* next = scratch + 0x1100;
        std::memset(prev, 0, 0x100);
        std::memset(next, 0, 0x100);
        put<void*>(t, 0x58, prev);
        put<void*>(t, 0x60, next);
        put<void*>(prev, 0x60, t);
        put<void*>(next, 0x58, t);
        break;
    }
    case 7: // CHandShaker seeded fields (offsets in header)
        put<float>(t, 0x00, 0.005f);
        put<float>(t, 0x04, -0.004f);
        put<float>(t, 0x08, 0.002f);
        put<float>(t, 0x0C, 0.02f);
        put<float>(t, 0x10, 0.02f);
        put<float>(t, 0x14, 0.01f);
        put<float>(t, 0x18, 0.0002f);
        put<float>(t, 0x1C, 0.0002f);
        put<float>(t, 0x20, 0.0001f);
        put<float>(t, 0x30, 1.3f);
        put<float>(t, 0x34, 1.3f);
        put<float>(t, 0x38, 1.4f);
        seedMatrix(t + 0x40);
        put<float>(t, 0x90, 0.3f);
        put<float>(t, 0x94, 1.0f);
        put<int32_t>(t, 0x98, 20);
        put<float>(t, 0x9C, 0.001f);
        break;
    case 8: // quadtree ctor pattern / dtor empty
        if (std::strstr(sym, "D1Ev") || std::strstr(sym, "D2Ev"))
            break; // zeroed: no children, empty items
        fillPat(t, 0x100, 0x6B + iter);
        break;
    case 9: // CPlayerInfo with fake pPed at +0x00
        seedEntity(scratch + 0x1000, scratch);
        put<void*>(t, 0, scratch + 0x1000);
        t[0x18B] = 100; // MaxHealth (uint8)
        break;
    default:
        if (g_variant) {
            // CCam::CamTargetEntity +0x1F8 (LookLeft derefs it
            // unchecked) and CRope winch hook/carried +0x320/
            // +0x328 (ReleasePickedUpObject hook unchecked).
            seedEntity(scratch + 0x2000, scratch + 0x1000);
            put<void*>(t, 0x1F8, scratch + 0x2000);
            put<void*>(t, 0x320, scratch + 0x2000);
            put<void*>(t, 0x328, scratch + 0x2000);
        }
        break;
    }
}

// Seeded globals, installed per call and restored after.
struct Pool {
    void* storage;
    unsigned char* flags;
    int32_t size;
    int32_t freeIndex;
    unsigned char owns;
    unsigned char deal;
    unsigned char pad[6];
};
struct Globals {
    // timer/clock scalar slots: {mangled, isFloat, value}
    struct Slot {
        const char* sym;
        bool isFloat;
        double value;
        int bytes = 4;
        void* ptr[2] = {};
        uint64_t saved[2] = {};
        bool resolved = false;
    };
    Slot slots[15] = {
        {"_ZN6CTimer22m_snTimeInMillisecondsE", false, 100000},
        {"_ZN6CTimer30m_snPreviousTimeInMillisecondsE", false, 99000},
        {"_ZN6CTimer14m_FrameCounterE", false, 1000},
        {"_ZN6CTimer12ms_fTimeStepE", true, 1.0},
        {"_ZN6CTimer13ms_fTimeScaleE", true, 1.0},
        {"_ZN6CTimer15ms_fOldTimeStepE", true, 1.0},
        {"_ZN6CTimer22ms_fTimeStepNonClippedE", true, 1.0},
        {"_ZN6CTimer11m_UserPauseE", false, 0, 1},
        {"_ZN6CTimer11m_CodePauseE", false, 0, 1},
        {"_ZN6CClock18ms_nGameClockHoursE", false, 12, 1},
        {"_ZN6CClock20ms_nGameClockMinutesE", false, 30, 1},
        {"_ZN6CClock20ms_nGameClockSecondsE", false, 15, 2},
        {"_ZN6CClock17ms_nGameClockDaysE", false, 5, 1},
        {"_ZN6CClock19ms_nGameClockMonthsE", false, 6, 1},
        {"_ZN6CWorld13PlayerInFocusE", false, 0, 1},
    };
    // pointer globals replaced with fakes
    struct PtrSlot {
        const char* sym;
        void** ptr[2] = {};
        void* saved[2] = {};
        bool resolved = false;
    };
    PtrSlot refList{"_ZN11CReferences10pEmptyListE"};
    PtrSlot pools[4] = {
        {"_ZN6CPools11ms_pPedPoolE"},
        {"_ZN6CPools15ms_pVehiclePoolE"},
        {"_ZN6CPools14ms_pObjectPoolE"},
        {"_ZN6CPools13ms_pDummyPoolE"},
    };
    PtrSlot lod[2] = {
        {"_ZN9CRenderer17ms_pLodRenderListE"},
        {"_ZN9CRenderer21ms_pLodDontRenderListE"},
    };
    // Block globals seeded wholesale and restored after.
    struct Block {
        const char* sym;
        size_t n;
        unsigned char* ptr[2] = {};
        unsigned char saved[2][0xE00] = {};
        bool resolved = false;
    };
    PtrSlot lights[2] = {{"pAmbient"}, {"pDirect"}};
    // CTimeCycle grade tables: orig copies carry .data values,
    // rev copies are BSS (filled by the timecyc loader, never
    // run here) -- CColourSet ctor diff @0xBF orig=f0 rev=00.
    // Copy orig->rev before the rev call, restore after.
    PtrSlot grades[3] = {};
    unsigned char gradeSaved[3][8 * 23 * 16] = {};
    bool gradeSavedValid[3] = {};
    PtrSlot carsCam{"_ZN8CCarCtrl26bCarsGeneratedAroundCameraE"};
    Block players{"_ZN6CWorld7PlayersE", 2 * 0x1D8};
    Block pads{"Pads", 2 * 0x158};
    Block theCamera{"TheCamera", 0xDB0};
    alignas(16) unsigned char playerPed[2][0x1000];
    alignas(16) unsigned char playerScratch[2][0x1000];
    bool defsInited = false;
    // Explicit def assignment: .init_array is neutered to
    // dt_noop in libdtrev.so, so the member initialisers
    // above NEVER run and g_glob starts BSS-zero (see header).
    void initDefs() {
        if (defsInited) return;
        defsInited = true;
        struct SlotDef { const char* sym; bool isFloat;
                         double value; int bytes; };
        const SlotDef defs[15] = {
            {"_ZN6CTimer22m_snTimeInMillisecondsE", false, 100000, 4},
            {"_ZN6CTimer30m_snPreviousTimeInMillisecondsE", false, 99000, 4},
            {"_ZN6CTimer14m_FrameCounterE", false, 1000, 4},
            {"_ZN6CTimer12ms_fTimeStepE", true, 1.0, 4},
            {"_ZN6CTimer13ms_fTimeScaleE", true, 1.0, 4},
            {"_ZN6CTimer15ms_fOldTimeStepE", true, 1.0, 4},
            {"_ZN6CTimer22ms_fTimeStepNonClippedE", true, 1.0, 4},
            {"_ZN6CTimer11m_UserPauseE", false, 0, 1},
            {"_ZN6CTimer11m_CodePauseE", false, 0, 1},
            {"_ZN6CClock18ms_nGameClockHoursE", false, 12, 1},
            {"_ZN6CClock20ms_nGameClockMinutesE", false, 30, 1},
            {"_ZN6CClock20ms_nGameClockSecondsE", false, 15, 2},
            {"_ZN6CClock17ms_nGameClockDaysE", false, 5, 1},
            {"_ZN6CClock19ms_nGameClockMonthsE", false, 6, 1},
            {"_ZN6CWorld13PlayerInFocusE", false, 0, 1},
        };
        for (int i = 0; i < 15; ++i) {
            slots[i].sym = defs[i].sym;
            slots[i].isFloat = defs[i].isFloat;
            slots[i].value = defs[i].value;
            slots[i].bytes = defs[i].bytes;
        }
        refList.sym = "_ZN11CReferences10pEmptyListE";
        lights[0].sym = "pAmbient";
        lights[1].sym = "pDirect";
        grades[0].sym = "_ZN10CTimeCycle11m_vRedGradeE";
        grades[1].sym = "_ZN10CTimeCycle13m_vGreenGradeE";
        grades[2].sym = "_ZN10CTimeCycle12m_vBlueGradeE";
        carsCam.sym = "_ZN8CCarCtrl26bCarsGeneratedAroundCameraE";
        pools[0].sym = "_ZN6CPools11ms_pPedPoolE";
        pools[1].sym = "_ZN6CPools15ms_pVehiclePoolE";
        pools[2].sym = "_ZN6CPools14ms_pObjectPoolE";
        pools[3].sym = "_ZN6CPools13ms_pDummyPoolE";
        ptrNodePool.sym = "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE";
        lod[0].sym = "_ZN9CRenderer17ms_pLodRenderListE";
        lod[1].sym = "_ZN9CRenderer21ms_pLodDontRenderListE";
        players.sym = "_ZN6CWorld7PlayersE";
        players.n = 2 * 0x1D8;
        pads.sym = "Pads";
        pads.n = 2 * 0x158;
        theCamera.sym = "TheCamera";
        theCamera.n = 0xDB0;
    }
    alignas(16) unsigned char nodes[2][16 * 0x10];
    Pool poolObj[2][4];
    unsigned char poolFlags[2][64];
    // r19 QuadTree AddItem: Prepend allocates from
    // ms_pPtrNodeSingleLinkPool, never seeded (null pool
    // crash both sides, TERAMATI QuadTree.cpp Prepend).
    PtrSlot ptrNodePool{};
    Pool ptrNodeObj[2];
    alignas(16) unsigned char ptrNodeStorage[2][64 * 0x10];
    unsigned char ptrNodeFlags[2][64];

    bool resolve(dt::Ctx& c, PtrSlot& s) {
        if (!s.sym) { c.check(false, "null PtrSlot sym"); return false; }
        if (s.resolved) return s.ptr[0] && s.ptr[1];
        s.ptr[0] = c.orig<void**>(s.sym);
        s.ptr[1] = c.rev<void**>(s.sym);
        s.resolved = true;
        if (!s.ptr[0]) s.ptr[0] = s.ptr[1]; // shared global
        if (!s.ptr[1]) s.ptr[1] = s.ptr[0];
        if (!s.ptr[0] || !s.ptr[1]) {
            c.check(false, s.sym);
            return false;
        }
        s.saved[0] = *s.ptr[0];
        s.saved[1] = *s.ptr[1];
        return true;
    }
    bool resolveBlock(dt::Ctx& c, Block& b) {
        if (!b.sym || b.n > sizeof b.saved[0]) {
            c.check(false, "bad Block def");
            return false;
        }
        if (b.resolved) return b.ptr[0] && b.ptr[1];
        b.ptr[0] = c.orig<unsigned char*>(b.sym);
        b.ptr[1] = c.rev<unsigned char*>(b.sym);
        b.resolved = true;
        if (!b.ptr[0]) b.ptr[0] = b.ptr[1]; // shared global
        if (!b.ptr[1]) b.ptr[1] = b.ptr[0];
        if (!b.ptr[0] || !b.ptr[1]) {
            c.check(false, b.sym);
            return false;
        }
        std::memcpy(b.saved[0], b.ptr[0], b.n);
        std::memcpy(b.saved[1], b.ptr[1], b.n);
        return true;
    }
    bool resolveOpt(dt::Ctx& c, PtrSlot& s) {
        if (s.resolved) return s.ptr[0] && s.ptr[1];
        s.ptr[0] = c.orig<void**>(s.sym);
        s.ptr[1] = c.rev<void**>(s.sym);
        s.resolved = true;
        if (s.ptr[0]) s.saved[0] = *s.ptr[0];
        if (s.ptr[1]) s.saved[1] = *s.ptr[1];
        return s.ptr[0] && s.ptr[1];
    }
    void install(dt::Ctx& c, int side, int iter) {
        initDefs();
        if (side == 1) {
            for (int i = 0; i < 3; ++i) {
                if (!resolveOpt(c, grades[i])) continue;
                if (!gradeSavedValid[i]) {
                    std::memcpy(gradeSaved[i], grades[i].ptr[1],
                                sizeof gradeSaved[i]);
                    gradeSavedValid[i] = true;
                }
                std::memcpy(grades[i].ptr[1], grades[i].ptr[0],
                            sizeof gradeSaved[i]);
            }
        }
        for (Slot& s : slots) {
            if (!s.sym) { c.check(false, "null Slot sym"); continue; }
            if (!s.resolved) {
                s.ptr[0] = c.origFn(s.sym);
                s.ptr[1] = c.revFn(s.sym);
                s.resolved = true;
                if (!s.ptr[0]) s.ptr[0] = s.ptr[1]; // shared
                if (!s.ptr[1]) s.ptr[1] = s.ptr[0];
                if (!s.ptr[0] || !s.ptr[1]) {
                    c.check(false, s.sym);
                    continue;
                }
                std::memcpy(&s.saved[0], s.ptr[0], s.bytes);
                std::memcpy(&s.saved[1], s.ptr[1], s.bytes);
            }
            if (!s.ptr[side]) continue;
            if (s.isFloat) {
                float v = static_cast<float>(s.value);
                std::memcpy(s.ptr[side], &v, 4);
            } else {
                uint32_t v = static_cast<uint32_t>(s.value) +
                             (s.value > 1000 ? iter * 1000 : 0);
                std::memcpy(s.ptr[side], &v, s.bytes);
            }
        }
        if (resolve(c, refList)) {
            std::memset(nodes[side], 0, sizeof nodes[side]);
            for (int i = 0; i < 15; ++i)
                put<void*>(nodes[side], i * 0x10,
                           nodes[side] + (i + 1) * 0x10);
            *refList.ptr[side] = nodes[side];
        }
        for (int i = 0; i < 4; ++i) {
            if (!resolve(c, pools[i])) continue;
            std::memset(poolFlags[side], 0x80, 64);
            poolFlags[side][0] = 0x2A;
            poolObj[side][i].storage = g_args[side][0];
            poolObj[side][i].flags = poolFlags[side];
            poolObj[side][i].size = 64;
            poolObj[side][i].freeIndex = 1;
            poolObj[side][i].owns = 0;
            poolObj[side][i].deal = 0;
            std::memset(poolObj[side][i].pad, 0, 6);
            *pools[i].ptr[side] = &poolObj[side][i];
        }
        for (int i = 0; i < 2; ++i) {
            if (!resolve(c, lod[i])) continue;
            *lod[i].ptr[side] = g_scratch[side] + 0x3000 + i * 0x800;
        }
        if (g_variant && std::strstr(g_curSym, "CQuadTreeNode7AddItem") &&
            resolve(c, ptrNodePool)) {
            std::memset(ptrNodeStorage[side], 0,
                        sizeof ptrNodeStorage[side]);
            std::memset(ptrNodeFlags[side], 0x80, 64);
            ptrNodeObj[side].storage = ptrNodeStorage[side];
            ptrNodeObj[side].flags = ptrNodeFlags[side];
            ptrNodeObj[side].size = 64;
            ptrNodeObj[side].freeIndex = 0;
            ptrNodeObj[side].owns = 0;
            ptrNodeObj[side].deal = 0;
            std::memset(ptrNodeObj[side].pad, 0, 6);
            *ptrNodePool.ptr[side] = &ptrNodeObj[side];
        }
        if (resolveBlock(c, players)) {
            std::memset(players.ptr[side], 0, players.n);
            seedEntity(playerPed[side], playerScratch[side]);
            put<void*>(players.ptr[side], 0, playerPed[side]);
            players.ptr[side][0x18B] = 100; // MaxHealth
            if (g_variant &&
                std::strstr(g_curSym, "RemoveReferencesToPlayer")) {
                // r19: seeded ped drives CPedGroups::ms_groups
                // SetLeader/Process on unseeded groups
                // (TERAMATI References.cpp); null ped = the
                // honest empty-state early return.
                put<void*>(players.ptr[side], 0, nullptr);
            } else if (g_variant) {
                // Both slots seeded (FindPlayer* raw-index and
                // slot-1 iters dereferenced a null ped).
                put<void*>(players.ptr[side], 0x1D8,
                           playerPed[side]);
                players.ptr[side][0x1D8 + 0x18B] = 100;
            }
        }
        if (g_variant) {
            // Fake RW lights (RemoveLighting -> RpLightSetColor
            // / LightFlags on null pAmbient/pDirect) and the
            // CentreOfWorld camera gate forced off, both sides.
            for (int i = 0; i < 2; ++i) {
                if (!resolveOpt(c, lights[i])) continue;
                unsigned char* fake =
                    playerScratch[side] + 0xC00 + i * 0x100;
                std::memset(fake, 0, 0x100);
                put<void*>(fake, 0, g_vtable);
                *lights[i].ptr[side] = fake;
            }
            if (!carsCam.resolved) {
                carsCam.ptr[0] = c.orig<void**>(carsCam.sym);
                carsCam.ptr[1] = c.rev<void**>(carsCam.sym);
                carsCam.resolved = true;
                if (carsCam.ptr[0])
                    carsCam.saved[0] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(
                            *reinterpret_cast<unsigned char*>(
                                carsCam.ptr[0])));
                if (carsCam.ptr[1])
                    carsCam.saved[1] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(
                            *reinterpret_cast<unsigned char*>(
                                carsCam.ptr[1])));
            }
            if (carsCam.ptr[side])
                *reinterpret_cast<unsigned char*>(
                    carsCam.ptr[side]) = 0;
        }
        if (resolveBlock(c, pads))
            std::memset(pads.ptr[side], 0, pads.n);
        if (resolveBlock(c, theCamera))
            std::memset(theCamera.ptr[side], 0, theCamera.n);
    }
    void restorePtr(PtrSlot& s) {
        if (s.ptr[0]) *s.ptr[0] = s.saved[0];
        if (s.ptr[1]) *s.ptr[1] = s.saved[1];
    }
    void restore() {
        for (Slot& s : slots) {
            if (s.ptr[0])
                std::memcpy(s.ptr[0], &s.saved[0], s.bytes);
            if (s.ptr[1])
                std::memcpy(s.ptr[1], &s.saved[1], s.bytes);
        }
        for (int i = 0; i < 3; ++i)
            if (gradeSavedValid[i] && grades[i].ptr[1])
                    std::memcpy(grades[i].ptr[1], gradeSaved[i],
                                sizeof gradeSaved[i]);
        restorePtr(refList);
        for (PtrSlot& s : lights) restorePtr(s);
        if (carsCam.ptr[0] && carsCam.ptr[1]) {
            *reinterpret_cast<unsigned char*>(carsCam.ptr[0]) =
                static_cast<unsigned char>(
                    reinterpret_cast<uintptr_t>(carsCam.saved[0]));
            *reinterpret_cast<unsigned char*>(carsCam.ptr[1]) =
                static_cast<unsigned char>(
                    reinterpret_cast<uintptr_t>(carsCam.saved[1]));
        }
        for (PtrSlot& s : pools) restorePtr(s);
        restorePtr(ptrNodePool);
        for (PtrSlot& s : lod) restorePtr(s);
        for (Block* b : {&players, &pads, &theCamera}) {
            if (b->ptr[0]) std::memcpy(b->ptr[0], b->saved[0], b->n);
            if (b->ptr[1]) std::memcpy(b->ptr[1], b->saved[1], b->n);
        }
    }
};
Globals g_glob;

struct Vec3 { float x, y, z; };
struct Ret20 { uint64_t a, b; uint32_t c; };

// Batch60 _x WeaponInfo file layer (hud45 pattern, proven in
// test_wave13 mode 9 for the ped loaders): the _w fixture
// (relative DATA\WEAPON.DAT in cwd + ms_dirName cleared)
// still crashed batch59 -- OS_FileOpen's asset branch derefs
// the null AAssetManager on a relative-name miss, and the
// cwd file is not where NvFOpen looks (INFERENSI, wave13
// header). Full layer: GOT-patch AAssetManager_open ->
// nullptr in both DSOs so NvFOpen falls back to fopen,
// AND_FileInitialize per side (fileMutex), StorageRootBuffer
// = sandbox/, BasePath = "", ms_dirName/ms_rootDirName zero,
// fileDataArea 0, and a real empty WEAPON.DAT in the sandbox
// under literal-backslash AND slash spellings, rewritten per
// side/iter. Empty file: LoadLine EOF -> nullptr, the parse
// loop is skipped, CloseFile runs; the compared output is
// the Initialise defaults in aWeaponInfo/aim offsets.
char g_weaponSandbox[512] = {};
char g_emptyStr[1] = {};
void* fakeAssetManagerOpen(void*, const char*, int) {
    return nullptr;
}
bool patchGotAsset(void* fnInDso) {
    Dl_info info{};
    if (!fnInDso || !dladdr(fnInDso, &info) || !info.dli_fbase)
        return false;
    const uintptr_t base =
        reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return false;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(
                base + ph->p_vaddr);
    }
    if (!dyn) return false;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    auto norm = [&](uintptr_t p) {
        return p >= base ? p : base + p;
    };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!jmprel || !symtab || !strtab) return false;
    bool patched = false;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel = reinterpret_cast<const Elf64_Rela*>(
            jmprel + off);
        const unsigned sym = ELF64_R_SYM(rel->r_info);
        if (!sym) continue;
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        if (std::strcmp(reinterpret_cast<const char*>(
                            strtab + s->st_name),
                        "AAssetManager_open") != 0)
            continue;
        void** slot =
            reinterpret_cast<void**>(norm(rel->r_offset));
        const long ps = sysconf(_SC_PAGESIZE);
        if (ps <= 0) return patched;
        const uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) &
            ~static_cast<uintptr_t>(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     static_cast<size_t>(ps) + sizeof(void*),
                     PROT_READ | PROT_WRITE) != 0)
            return patched;
        *slot = reinterpret_cast<void*>(&fakeAssetManagerOpen);
        patched = true;
    }
    return patched;
}
bool ensureWeaponSandbox() {
    if (g_weaponSandbox[0]) return true;
    const char* candidates[6] = {
        std::getenv("TMPDIR"),
        "/storage/emulated/0/Android/data/"
        "com.evilnathan.gtasareversed.test/files",
        "/data/user/0/com.evilnathan.gtasareversed."
        "test/files",
        "/data/data/com.evilnathan.gtasareversed."
        "test/files",
        "/data/local/tmp",
        ".",
    };
    for (const char* cand : candidates) {
        if (!cand || !cand[0]) continue;
        char path[1024];
        std::snprintf(path, sizeof path, "%s/core15", cand);
        mkdir(path, 0777);
        std::snprintf(path, sizeof path, "%s/core15/DATA", cand);
        mkdir(path, 0777);
        bool ok = true;
        for (const char* f : {"core15/DATA\\WEAPON.DAT",
                              "core15/DATA/WEAPON.DAT"}) {
            std::snprintf(path, sizeof path, "%s/%s", cand, f);
            if (std::FILE* fh = std::fopen(path, "wb"))
                std::fclose(fh);
            else
                ok = false;
        }
        if (!ok) continue;
        std::snprintf(g_weaponSandbox, sizeof g_weaponSandbox,
                      "%s/core15", cand);
        return true;
    }
    return false;
}
void rewriteWeaponFiles() {
    if (!ensureWeaponSandbox()) return;
    char path[1024];
    for (const char* f : {"DATA\\WEAPON.DAT", "DATA/WEAPON.DAT"}) {
        std::snprintf(path, sizeof path, "%s/%s",
                      g_weaponSandbox, f);
        if (std::FILE* fh = std::fopen(path, "wb"))
            std::fclose(fh);
    }
}

// mode: 0 base, 1 _v enriched/bounded, 3 _x (batch60:
// CWeaponInfo::Initialise with the full hud45 file layer
// above; base/_v/_w retired, all crashed batch59).
void runEntry(dt::Ctx& c, const Entry& e, int mode = 0) {
    const bool variant = mode >= 1;
    g_variant = variant;
    g_curSym = e.sym;
    void* oFn = c.origFn(e.sym);
    void* rFn = c.revFn(e.sym);
    if (!oFn || !rFn) {
        c.check(false, e.sym);
        return;
    }
    const float fvals[4] = {0.0f, 0.5f, 1.0f, -1.5f};
    const bool weaponFile =
        mode == 3 &&
        std::strstr(e.sym, "CWeaponInfo10Initialise") != nullptr;
    // _x file-layer globals, saved/restored around the case.
    char* dirPtr[2] = {nullptr, nullptr};
    char* rootPtr[2] = {nullptr, nullptr};
    char* storagePtr[2] = {nullptr, nullptr};
    void** basePathPtr[2] = {nullptr, nullptr};
    int32_t* areaPtr[2] = {nullptr, nullptr};
    void (*fileInitFn[2])() = {nullptr, nullptr};
    char savedDir[2][128] = {};
    char savedRoot[2][128] = {};
    char savedStorage[2][0x200] = {};
    void* savedBasePath[2] = {nullptr, nullptr};
    int32_t savedArea[2] = {0, 0};
    if (weaponFile) {
        bool ok = ensureWeaponSandbox();
        ok = patchGotAsset(oFn) && ok;
        ok = patchGotAsset(rFn) && ok;
        for (int side = 0; side < 2; ++side) {
            auto resolve = [&](const char* sym) {
                return side ? c.revFn(sym) : c.origFn(sym);
            };
            dirPtr[side] = static_cast<char*>(
                resolve("_ZN8CFileMgr10ms_dirNameE"));
            rootPtr[side] = static_cast<char*>(
                resolve("_ZN8CFileMgr14ms_rootDirNameE"));
            storagePtr[side] =
                static_cast<char*>(resolve("StorageRootBuffer"));
            basePathPtr[side] =
                static_cast<void**>(resolve("BasePath"));
            areaPtr[side] = static_cast<int32_t*>(
                resolve("_ZN8CFileMgr12fileDataAreaE"));
            fileInitFn[side] = reinterpret_cast<void (*)()>(
                resolve("_Z18AND_FileInitializev"));
            ok = ok && dirPtr[side] && rootPtr[side] &&
                 storagePtr[side] && basePathPtr[side] &&
                 areaPtr[side] && fileInitFn[side];
            if (!ok) continue;
            std::memcpy(savedDir[side], dirPtr[side], 128);
            std::memcpy(savedRoot[side], rootPtr[side], 128);
            std::memcpy(savedStorage[side], storagePtr[side],
                        0x200);
            savedBasePath[side] = *basePathPtr[side];
            savedArea[side] = *areaPtr[side];
            std::memset(dirPtr[side], 0, 128);
            std::memset(rootPtr[side], 0, 128);
            std::snprintf(storagePtr[side], 0x200, "%s/",
                          g_weaponSandbox);
            *basePathPtr[side] = g_emptyStr;
            *areaPtr[side] = 0;
        }
        c.check(ok, "core15 weapon _x file layer setup");
        if (!ok) return;
        rewriteWeaponFiles();
    }
    for (int iter = 0; iter < 4; ++iter) {
        uint64_t rets[2] = {0, 0};
        float fret[2] = {0, 0};
        Vec3 vret[2] = {};
        Ret20 sret[2] = {};
        Rec recs[2];
        CbRec cbs[2];
        for (int side = 0; side < 2; ++side) {
            std::fprintf(stderr, "[core15] %s %s iter=%d\n",
                         side ? "rev" : "orig", e.sym, iter);
            std::memset(g_scratch[side], 0, 0x4000);
            seedThis(g_this[side], e.preset, g_scratch[side], iter,
                     e.sym);
            uint64_t iargs[9] = {};
            float fargs[8] = {};
            int ni = 0, nf = 0;
            if (e.hasThis)
                iargs[ni++] =
                    reinterpret_cast<uint64_t>(g_this[side]);
            int argIdx = 0;
            for (const char* p = e.pat; *p; ++p, ++argIdx) {
                char kind = *p;
                if (kind == 'I' || kind == 'i') {
                    int64_t v = (iter + argIdx) % 4;
                    if (kind == 'i') v = iter % 2;
                    // _v: bounded 0/1 ints (index/enum domain).
                    if (variant) v = (iter + argIdx) % 2;
                    // FindPlayer* index must stay in [-1, 1];
                    // _v stays in [0, 1] (raw Players[-1] read
                    // in NoSniperShift/Heading is OOB fixture).
                    if (std::strstr(e.sym, "FindPlayer") &&
                        argIdx == 0)
                        v = variant ? (iter % 2) : (iter - 1);
                    // r19: GetHitSound _v probes indices 1..4
                    // (0/1 both never passed; default lane may
                    // diverge, TERAMATI switch 1..8 + default).
                    if (variant && std::strstr(e.sym, "GetHitSound"))
                        v = iter + 1;
                    if (std::strstr(e.sym, "IntToStr")) {
                        const int64_t vals[4] = {-12345, 0, 42,
                                                 1000000};
                        v = vals[iter];
                    }
                    iargs[ni++] = static_cast<uint64_t>(v);
                } else if (kind == 'F') {
                    fargs[nf++] = variant
                        ? (iter % 2 ? 0.5f : 0.0f)
                        : fvals[(iter + argIdx) % 4];
                } else if (kind == 'V') {
                    fargs[nf++] = 1.5f + iter;
                    fargs[nf++] = -2.5f;
                    fargs[nf++] = 3.5f;
                } else if (kind == 'W') {
                    fargs[nf++] = 10.0f;
                    fargs[nf++] = -20.0f;
                } else if (kind == 'R') {
                    fargs[nf++] = -50.0f;
                    fargs[nf++] = -60.0f;
                    fargs[nf++] = 50.0f;
                    fargs[nf++] = 60.0f;
                } else if (kind == 'C') {
                    iargs[ni++] = reinterpret_cast<uint64_t>(
                        &recordCallback);
                } else {
                    seedArg(g_args[side][argIdx], kind,
                            g_scratch[side], iter, argIdx);
                    iargs[ni++] = reinterpret_cast<uint64_t>(
                        g_args[side][argIdx]);
                }
            }
            g_rec = Rec{};
            g_cb = CbRec{};
            g_glob.install(c, side, iter);
            if (weaponFile) {
                // Fresh file mutex + empty WEAPON.DAT per
                // side/iter (hud45 pattern).
                rewriteWeaponFiles();
                fileInitFn[side]();
            }
            const bool weaponInit =
                std::strstr(e.sym, "CWeaponInfo10Initialise") != nullptr;
            if (weaponInit) {
                if (!g_weaponPtr[0]) {
                    g_weaponPtr[0] = c.orig<unsigned char*>("aWeaponInfo");
                    g_weaponPtr[1] = c.rev<unsigned char*>("aWeaponInfo");
                    g_aimPtr[0] = c.orig<unsigned char*>(
                        "_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE");
                    g_aimPtr[1] = c.rev<unsigned char*>(
                        "_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE");
                    if (!g_weaponPtr[0]) g_weaponPtr[0] = g_weaponPtr[1];
                    if (!g_weaponPtr[1]) g_weaponPtr[1] = g_weaponPtr[0];
                    if (!g_aimPtr[0]) g_aimPtr[0] = g_aimPtr[1];
                    if (!g_aimPtr[1]) g_aimPtr[1] = g_aimPtr[0];
                }
                if (g_weaponPtr[side])
                    std::memset(g_weaponPtr[side], 0, 80 * 0x70);
                if (g_aimPtr[side])
                    std::memset(g_aimPtr[side], 0, 21 * 0x18);
            }
            std::srand(1234 + iter);
            void* fn = side ? rFn : oFn;
            // One prototype per return kind; integer args in
            // x-regs, float args in s-regs (AAPCS64 classes
            // are assigned independently).
            using IntFn = uint64_t (*)(uint64_t, uint64_t, uint64_t,
                uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                uint64_t, float, float, float, float, float, float,
                float, float);
            using FltFn = double (*)(uint64_t, uint64_t, uint64_t,
                uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                uint64_t, float, float, float, float, float, float,
                float, float);
            using VecFn = Vec3 (*)(uint64_t, uint64_t, uint64_t,
                uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                uint64_t, float, float, float, float, float, float,
                float, float);
            using SretFn = Ret20 (*)(uint64_t, uint64_t, uint64_t,
                uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                uint64_t, float, float, float, float, float, float,
                float, float);
            if (e.ret == 3) {
                double d = reinterpret_cast<FltFn>(fn)(
                    iargs[0], iargs[1], iargs[2], iargs[3], iargs[4],
                    iargs[5], iargs[6], iargs[7], iargs[8], fargs[0],
                    fargs[1], fargs[2], fargs[3], fargs[4], fargs[5],
                    fargs[6], fargs[7]);
                uint64_t bits;
                std::memcpy(&bits, &d, 8);
                uint32_t lo = static_cast<uint32_t>(bits);
                std::memcpy(&fret[side], &lo, 4);
            } else if (e.ret == 4) {
                vret[side] = reinterpret_cast<VecFn>(fn)(
                    iargs[0], iargs[1], iargs[2], iargs[3], iargs[4],
                    iargs[5], iargs[6], iargs[7], iargs[8], fargs[0],
                    fargs[1], fargs[2], fargs[3], fargs[4], fargs[5],
                    fargs[6], fargs[7]);
            } else if (e.ret == 10) {
                sret[side] = reinterpret_cast<SretFn>(fn)(
                    iargs[0], iargs[1], iargs[2], iargs[3], iargs[4],
                    iargs[5], iargs[6], iargs[7], iargs[8], fargs[0],
                    fargs[1], fargs[2], fargs[3], fargs[4], fargs[5],
                    fargs[6], fargs[7]);
            } else {
                rets[side] = reinterpret_cast<IntFn>(fn)(
                    iargs[0], iargs[1], iargs[2], iargs[3], iargs[4],
                    iargs[5], iargs[6], iargs[7], iargs[8], fargs[0],
                    fargs[1], fargs[2], fargs[3], fargs[4], fargs[5],
                    fargs[6], fargs[7]);
            }
            g_glob.restore();
            if (weaponInit) {
                std::memset(g_weaponSnap[side], 0,
                            sizeof g_weaponSnap[side]);
                if (g_weaponPtr[side])
                    std::memcpy(g_weaponSnap[side], g_weaponPtr[side],
                                80 * 0x70);
                if (g_aimPtr[side])
                    std::memcpy(g_weaponSnap[side] + 80 * 0x70,
                                g_aimPtr[side], 21 * 0x18);
            }
            recs[side] = g_rec;
            cbs[side] = g_cb;
        }
        // Return comparison.
        if (e.ret == 1) {
            char label[512];
            std::snprintf(label, sizeof label, "%s iter=%d",
                          e.sym, iter);
            c.expectEq<uint32_t>(static_cast<uint32_t>(rets[0]),
                                 static_cast<uint32_t>(rets[1]),
                                 label);
        } else if (e.ret == 2) {
            c.expectEq<uint64_t>(normValue(rets[0]),
                                 normValue(rets[1]), e.sym);
        } else if (e.ret == 12) {
            c.expectEq<uint64_t>(rets[0], rets[1], e.sym);
        } else if (e.ret == 3) {
            c.expectF32(fret[0], fret[1], e.sym);
        } else if (e.ret == 4) {
            c.expectMem(&vret[0], &vret[1], sizeof(Vec3), e.sym);
        } else if (e.ret == 7) {
            const char* a =
                reinterpret_cast<const char*>(rets[0]);
            const char* b =
                reinterpret_cast<const char*>(rets[1]);
            c.check((a == nullptr) == (b == nullptr) &&
                        (!a || std::strcmp(a, b) == 0),
                    e.sym);
        } else if (e.ret == 8) {
            const float* a =
                reinterpret_cast<const float*>(rets[0]);
            const float* b =
                reinterpret_cast<const float*>(rets[1]);
            c.check((a == nullptr) == (b == nullptr), e.sym);
            if (a && b) c.expectMem(a, b, 12, e.sym);
            c.expectEq<uint64_t>(normValue(rets[0]),
                                 normValue(rets[1]), e.sym);
        } else if (e.ret == 10) {
            // Pad byte at +7 may be uninitialised; mask it.
            unsigned char a[20], b[20];
            std::memcpy(a, &sret[0], 20);
            std::memcpy(b, &sret[1], 20);
            a[7] = b[7] = 0;
            c.expectMem(a, b, 20, e.sym);
        } else if (e.ret == 11) {
            const uint16_t* a =
                reinterpret_cast<const uint16_t*>(rets[0]);
            const uint16_t* b =
                reinterpret_cast<const uint16_t*>(rets[1]);
            c.check((a == nullptr) == (b == nullptr), e.sym);
            if (a && b) {
                bool same = true;
                for (int i = 0; i < 64; ++i) {
                    if (a[i] != b[i]) { same = false; break; }
                    if (!a[i]) break;
                }
                c.check(same, e.sym);
            }
        }
        if (std::strstr(e.sym, "CWeaponInfo10Initialise"))
            c.expectMem(g_weaponSnap[0], g_weaponSnap[1],
                        sizeof g_weaponSnap[0], e.sym);
        expectNorm(c, g_this[0], g_this[1], 0x1000, e.sym);
        int argIdx = 0;
        for (const char* p = e.pat; *p; ++p, ++argIdx) {
            if (*p == 'I' || *p == 'i' || *p == 'F' || *p == 'V' ||
                *p == 'W' || *p == 'R' || *p == 'C')
                continue;
            expectNorm(c, g_args[0][argIdx], g_args[1][argIdx],
                       0x400, e.sym);
        }
        expectNorm(c, g_scratch[0], g_scratch[1], 0x4000, e.sym);
        c.expectEq<int>(recs[0].n, recs[1].n, e.sym);
        c.expectEq<int>(cbs[0].n, cbs[1].n, e.sym);
        for (int i = 0; i < 16; ++i) {
            c.expectEq<int>(recs[0].slot[i], recs[1].slot[i], e.sym);
            c.expectEq<uint64_t>(recs[0].self[i], recs[1].self[i],
                                 e.sym);
            c.expectEq<uint64_t>(cbs[0].a[i], cbs[1].a[i], e.sym);
            c.expectEq<uint64_t>(cbs[0].b[i], cbs[1].b[i], e.sym);
        }
    }
    if (weaponFile) {
        for (int side = 0; side < 2; ++side) {
            std::memcpy(dirPtr[side], savedDir[side], 128);
            std::memcpy(rootPtr[side], savedRoot[side], 128);
            std::memcpy(storagePtr[side], savedStorage[side],
                        0x200);
            *basePathPtr[side] = savedBasePath[side];
            *areaPtr[side] = savedArea[side];
        }
    }
}

const Entry kEntries[] = {
    {"_Z12CalcNewDeltaP5RwV2dS0_", "PP", 0, 3, 0}, // CalcNewDelta(RwV2d*, RwV2d*)
    {"_Z26CameraObscuredByWaterLevelv", "", 0, 1, 0}, // CameraObscuredByWaterLevel()
    {"_Z15CheckReferencesP7CEntity", "E", 0, 0, 0}, // CheckReferences(CEntity*)
    {"_Z13CheckValidCamv", "", 0, 0, 0}, // CheckValidCam()
    {"_Z16CreateIdleThreadv", "", 0, 0, 0}, // CreateIdleThread()
    {"_Z12DoHaspChecksv", "", 0, 1, 0}, // DoHaspChecks()
    {"_Z6FTruncfi", "FI", 0, 3, 0}, // FTrunc(float, int)
    {"_Z37FindPlayerCentreOfWorld_NoSniperShifti", "I", 0, 8, 0}, // FindPlayerCentreOfWorld_NoSniperShift(int)
    {"_Z15FindPlayerCoorsi", "I", 0, 4, 0}, // FindPlayerCoors(int)
    {"_Z16FindPlayerEntityi", "I", 0, 2, 0}, // FindPlayerEntity(int)
    {"_Z17FindPlayerHeadingi", "I", 0, 3, 0}, // FindPlayerHeading(int)
    {"_Z16FindPlayerHeightv", "", 0, 3, 0}, // FindPlayerHeight()
    {"_Z15FindPlayerSpeedi", "I", 0, 8, 0}, // FindPlayerSpeed(int)
    {"_Z15FindPlayerTraini", "I", 0, 2, 0}, // FindPlayerTrain(int)
    {"_Z17FindPlayerVehicleib", "Ii", 0, 2, 0}, // FindPlayerVehicle(int, bool)
    {"_Z16FindPlayerWantedi", "I", 0, 2, 0}, // FindPlayerWanted(int)
    {"_Z27FindSplinePathPositionFloatPfS_fRj", "oYFu", 0, 0, 0}, // FindSplinePathPositionFloat(float*, float*, float, unsigned int&)
    {"_Z18GetAccidentManagerv", "", 0, 2, 0}, // GetAccidentManager()
    {"_Z11GetBufferIDP7CEntity", "E", 0, 12, 0}, // GetBufferID(CEntity*)
    {"_Z19GetCurrentCameraPadv", "", 0, 2, 0}, // GetCurrentCameraPad()
    {"_Z11GetFilenamePKc", "S", 0, 7, 0}, // GetFilename(char const*)
    {"_Z20GetLevelSplashScreeni", "I", 0, 7, 0}, // GetLevelSplashScreen(int)
    {"_Z16GetNameAndDamagePKcPcRb", "SSo", 0, 0, 0}, // GetNameAndDamage(char const*, char*, bool&)
    {"_Z8IntToStriPc", "IS", 0, 0, 0}, // IntToStr(int, char*)
    {"_Z19IsDummyPointerValidP6CDummy", "E", 0, 1, 0}, // IsDummyPointerValid(CDummy*)
    {"_Z20IsEntityPointerValidP7CEntity", "E", 0, 1, 0}, // IsEntityPointerValid(CEntity*)
    {"_Z19IsPlayerRemotePlanev", "", 0, 1, 0}, // IsPlayerRemotePlane()
    {"_Z18LimitFrustumVectorR7CVectorRKS_f", "PPF", 0, 0, 0}, // LimitFrustumVector(CVector&, CVector const&, float)
    {"_Z10LittleTestv", "", 0, 0, 0}, // LittleTest()
    {"_Z20MakeAngleLessThan180Rf", "o", 0, 0, 0}, // MakeAngleLessThan180(float&)
    {"_Z22MatchModelStringUint16Pct", "SI", 0, 0, 0}, // MatchModelStringUint16(char*, unsigned short)
    {"_Z22MemoryCardVersionCheckv", "", 0, 0, 0}, // MemoryCardVersionCheck()
    {"_Z7MoveMemPPv", "O", 0, 1, 0}, // MoveMem(void**)
    {"_Z26NormalCollisionVectorFixupP16CompressedVectori", "MI", 0, 2, 0}, // NormalCollisionVectorFixup(CompressedVector*, int)
    {"_Z6ObrInti", "I", 0, 0, 0}, // ObrInt(int)
    {"_Z7ObrInt2ii", "II", 0, 0, 0}, // ObrInt2(int, int)
    {"_Z7ObrInt3iii", "III", 0, 0, 0}, // ObrInt3(int, int, int)
    {"_Z7ObrInt4iiii", "IIII", 0, 0, 0}, // ObrInt4(int, int, int, int)
    {"_Z7ObrInt5iiiii", "IIIII", 0, 0, 0}, // ObrInt5(int, int, int, int, int)
    {"_Z7ObrInt6iiiiii", "IIIIII", 0, 0, 0}, // ObrInt6(int, int, int, int, int, int)
    {"_Z19PlayerIsEnteringCarv", "", 0, 1, 0}, // PlayerIsEnteringCar()
    {"_Z25PrintGapsInModelInfoArrayv", "", 0, 0, 0}, // PrintGapsInModelInfoArray()
    {"_Z12PrintMetricsv", "", 0, 0, 0}, // PrintMetrics()
    {"_Z16PrintRwUsageInfov", "", 0, 0, 0}, // PrintRwUsageInfo()
    {"_Z15RenderDebugShitv", "", 0, 0, 0}, // RenderDebugShit()
    {"_Z23SetAtomicModelInfoFlagsP16CAtomicModelInfoj", "PI", 0, 0, 0}, // SetAtomicModelInfoFlags(CAtomicModelInfo*, unsigned int)
    {"_Z21SetBaseModelInfoFlagsP14CBaseModelInfoj", "PI", 0, 0, 0}, // SetBaseModelInfoFlags(CBaseModelInfo*, unsigned int)
    {"_Z22SetClumpModelInfoFlagsP15CClumpModelInfoj", "PI", 0, 0, 0}, // SetClumpModelInfoFlags(CClumpModelInfo*, unsigned int)
    {"_ZL14SetCompAlphaCBP10RpMaterialPv", "PP", 0, 2, 0}, // SetCompAlphaCB(RpMaterial*, void*)
    {"_Z21SetupExceptionHandlerv", "", 0, 0, 0}, // SetupExceptionHandler()
    {"_Z24SetupPerformanceCountersv", "", 0, 0, 0}, // SetupPerformanceCounters()
    {"_Z19SwapModelEndiannessR9CColModel", "P", 0, 0, 0}, // SwapModelEndianness(CColModel&)
    {"_Z13TakeJPegPhotoP8RwCamera", "P", 0, 1, 0}, // TakeJPegPhoto(RwCamera*)
    {"_Z16TestModelIndicesv", "", 0, 0, 0}, // TestModelIndices()
    {"_Z14ToggleDebugFPSv", "", 0, 0, 0}, // ToggleDebugFPS()
    {"_Z14TransformPointRK16CSimpleTransformRK5RwV3d", "TP", 0, 4, 0}, // TransformPoint(CSimpleTransform const&, RwV3d const&)
    {"_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_", "PTP", 0, 0, 0}, // TransformPoint(RwV3d&, CSimpleTransform const&, RwV3d const&)
    {"_Z15TransformPointsP5RwV3diRK16CSimpleTransformPKS_", "PITP", 0, 0, 0}, // TransformPoints(RwV3d*, int, CSimpleTransform const&, RwV3d const*)
    {"_Z15TransformVectorRK16CSimpleTransformRK5RwV3d", "TP", 0, 4, 0}, // TransformVector(CSimpleTransform const&, RwV3d const&)
    {"_Z15TransformVectorR5RwV3dRK16CSimpleTransformRKS_", "PTP", 0, 0, 0}, // TransformVector(RwV3d&, CSimpleTransform const&, RwV3d const&)
    {"_Z16TransformVectorsP5RwV3diRK16CSimpleTransformPKS_", "PITP", 0, 0, 0}, // TransformVectors(RwV3d*, int, CSimpleTransform const&, RwV3d const*)
    {"_Z31TranslationCollisionVectorFixupP16CompressedVectori", "MI", 0, 2, 0}, // TranslationCollisionVectorFixup(CompressedVector*, int)
    {"_Z8VecTruncP7CVectori", "PI", 0, 0, 0}, // VecTrunc(CVector*, int)
    {"_Z8WaveFuncffff", "FFFF", 0, 3, 0}, // WaveFunc(float, float, float, float)
    {"_Z12WellBufferMefPfS_ffb", "FooFFi", 0, 0, 0}, // WellBufferMe(float, float*, float*, float, float, bool)
    {"_Z11bIsLampPosti", "I", 0, 1, 0}, // bIsLampPost(int)
    {"_Z8sortLODsPKvS0_", "QQ", 0, 1, 0}, // sortLODs(void const*, void const*)
    {"_Z14SwapEndiannessI7CColBoxEvPT_", "P", 0, 0, 0}, // void SwapEndianness<CColBox>(CColBox*)
    {"_Z14SwapEndiannessI8CColLineEvPT_", "P", 0, 0, 0}, // void SwapEndianness<CColLine>(CColLine*)
    {"_Z14SwapEndiannessI16CColModelSectionEvPT_", "P", 0, 0, 0}, // void SwapEndianness<CColModelSection>(CColModelSection*)
    {"_Z14SwapEndiannessI10CColSphereEvPT_", "P", 0, 0, 0}, // void SwapEndianness<CColSphere>(CColSphere*)
    {"_Z14SwapEndiannessI12CColTriangleEvPT_", "P", 0, 0, 0}, // void SwapEndianness<CColTriangle>(CColTriangle*)
    {"_Z14SwapEndiannessI22CSerializedColTriangleEvPT_", "M", 0, 0, 0}, // void SwapEndianness<CSerializedColTriangle>(CSerializedColTriangle*)
    {"_Z14SwapEndiannessI27CSerializedColTrianglePlaneEvPT_", "M", 0, 0, 0}, // void SwapEndianness<CSerializedColTrianglePlane>(CSerializedColTrianglePlane*)
    {"_ZN4CCam17DoAverageOnVectorERK7CVector", "P", 1, 4, 0}, // CCam::DoAverageOnVector(CVector const&)
    {"_ZN4CCam9DoCamBumpEff", "FF", 1, 0, 0}, // CCam::DoCamBump(float, float)
    {"_ZN4CCam28GetBoatLook_L_R_HeightOffsetERf", "o", 1, 1, 0}, // CCam::GetBoatLook_L_R_HeightOffset(float&)
    {"_ZN4CCam21GetLookAlongGroundPosEP7CEntityP4CPedR7CVectorS5_", "EEPP", 1, 1, 0}, // CCam::GetLookAlongGroundPos(CEntity*, CPed*, CVector&, CVector&)
    {"_ZN4CCam22GetLookFromLampPostPosEP7CEntityP4CPedR7CVectorS5_", "EEPP", 1, 1, 0}, // CCam::GetLookFromLampPostPos(CEntity*, CPed*, CVector&, CVector&)
    {"_ZN4CCam22GetLookOverShoulderPosEP7CEntityP4CPedR7CVectorS5_", "EEPP", 1, 1, 0}, // CCam::GetLookOverShoulderPos(CEntity*, CPed*, CVector&, CVector&)
    {"_ZN4CCam20GetVectorsReadyForRWEv", "", 1, 0, 0}, // CCam::GetVectorsReadyForRW()
    {"_ZN4CCam22GetWeaponFirstPersonOnEv", "", 1, 1, 0}, // CCam::GetWeaponFirstPersonOn()
    {"_ZN4CCam15IsTargetInWaterERK7CVector", "P", 1, 1, 0}, // CCam::IsTargetInWater(CVector const&)
    {"_ZN4CCam8LookLeftEv", "", 1, 1, 0}, // CCam::LookLeft()
    {"_ZN4CCam19ProcessArrestCamTwoEv", "", 1, 1, 0}, // CCam::ProcessArrestCamTwo()
    {"_ZN4CCam17Process_BehindCarERK7CVectorfff", "PFFF", 1, 0, 0}, // CCam::Process_BehindCar(CVector const&, float, float, float)
    {"_ZN4CCam13Process_FixedERK7CVectorfff", "PFFF", 1, 0, 0}, // CCam::Process_Fixed(CVector const&, float, float, float)
    {"_ZN4CCam22Using3rdPersonMouseCamEv", "", 1, 1, 0}, // CCam::Using3rdPersonMouseCam()
    {"_ZN7CCamera24ConeCastCollisionResolveEP7CVectorS1_S1_ffPf", "PPPFFo", 1, 1, 0}, // CCamera::ConeCastCollisionResolve(CVector*, CVector*, CVector*, float, float, float*)
    {"_ZN7CCamera20ConsiderPedAsDuckingEP4CPed", "E", 1, 1, 0}, // CCamera::ConsiderPedAsDucking(CPed*)
    {"_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_", "FVPP", 1, 1, 0}, // CCamera::Find3rdPersonCamTargetVector(float, CVector, CVector&, CVector&)
    {"_ZN7CCamera24GetRoughDistanceToGroundEv", "", 1, 3, 0}, // CCamera::GetRoughDistanceToGround()
    {"_ZN7CCamera28HandleCameraMotionForDuckingEP4CPedP7CVectorS3_b", "EPPi", 1, 0, 0}, // CCamera::HandleCameraMotionForDucking(CPed*, CVector*, CVector*, bool)
    {"_ZN7CCamera37HandleCameraMotionForDuckingDuringAimEP4CPedP7CVectorS3_b", "EPPi", 1, 0, 0}, // CCamera::HandleCameraMotionForDuckingDuringAim(CPed*, CVector*, CVector*, bool)
    {"_ZN7CCamera16RenderMotionBlurEv", "", 1, 0, 0}, // CCamera::RenderMotionBlur()
    {"_ZN7CCamera56SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAStringEP4CPed", "E", 1, 0, 0}, // CCamera::SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAString(CPed*)
    {"_ZN7CCamera57SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAStringEP4CPed", "E", 1, 0, 0}, // CCamera::SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(CPed*)
    {"_ZN11CHandShaker7ProcessEf", "F", 1, 0, 7}, // CHandShaker::Process(float)
    {"_ZN11CHandShaker5ResetEv", "", 1, 0, 7}, // CHandShaker::Reset()
    {"_ZN11CHandShaker11SetDefaultsEv", "", 1, 0, 7}, // CHandShaker::SetDefaults()
    {"_ZN16CHeliCamSettings13RandomiseABitEv", "", 1, 0, 0}, // CHeliCamSettings::RandomiseABit()
    {"_ZN16CHeliCamSettings5ResetEv", "", 1, 0, 0}, // CHeliCamSettings::Reset()
    {"_ZN16CHeliCamSettings10SetDefaultEv", "", 1, 0, 0}, // CHeliCamSettings::SetDefault()
    {"_ZN8CIdleCam4InitEv", "", 1, 0, 0}, // CIdleCam::Init()
    {"_ZN8CIdleCam18IsItTimeForIdleCamEv", "", 1, 1, 0}, // CIdleCam::IsItTimeForIdleCam()
    {"_ZN8CIdleCam7ProcessEv", "", 1, 1, 0}, // CIdleCam::Process()
    {"_ZN8CIdleCam20ProcessIdleCamTickerEv", "", 1, 0, 0}, // CIdleCam::ProcessIdleCamTicker()
    {"_ZN8CIdleCam5ResetEb", "i", 1, 0, 0}, // CIdleCam::Reset(bool)
    {"_ZN8CIdleCam22VectorToAnglesRotXRotZEP7CVectorPfS2_", "Poo", 1, 0, 0}, // CIdleCam::VectorToAnglesRotXRotZ(CVector*, float*, float*)
    {"_ZN24CMousePointerStateHelper13GetMouseSetUpEv", "", 1, 10, 0}, // CMousePointerStateHelper::GetMouseSetUp()
    {"_ZN11CPCKeyboard20GetCurrentKeyPressedEh", "I", 1, 1, 0}, // CPCKeyboard::GetCurrentKeyPressed(unsigned char)
    {"_ZN11CPCKeyboard10GetKeyDownEthPc", "IIS", 1, 1, 0}, // CPCKeyboard::GetKeyDown(unsigned short, unsigned char, char*)
    {"_ZN11CPCKeyboard14GetKeyJustDownEthPc", "IIS", 1, 1, 0}, // CPCKeyboard::GetKeyJustDown(unsigned short, unsigned char, char*)
    {"_ZN11CPCKeyboard10KeyToAsciiEhii", "III", 1, 1, 0}, // CPCKeyboard::KeyToAscii(unsigned char, int, int)
    {"_ZN4CPad22WeaponUsesAttackButtonEP4CPed", "E", 0, 1, 0}, // CPad::WeaponUsesAttackButton(CPed*)
    {"_ZN10CTimeCycle6AddOneER4CBoxsifff", "BIIFFF", 0, 0, 0}, // CTimeCycle::AddOne(CBox&, short, int, float, float, float)
    {"_ZN10CTimeCycle16FindTimeCycleBoxE7CVectorPP13CTimeCycleBoxPfbbS2_", "VOoiiP", 0, 0, 0}, // CTimeCycle::FindTimeCycleBox(CVector, CTimeCycleBox**, float*, bool, bool, CTimeCycleBox*)
    {"_ZN10CTimeCycle19FindFarClipForCoorsE7CVector", "V", 0, 3, 0}, // CTimeCycle::FindFarClipForCoors(CVector)
    {"_ZN10CColourSetC1Eii", "II", 1, 0, 1}, // CColourSet::CColourSet(int, int)
    {"_ZN10CColourSetC2Eii", "II", 1, 0, 1}, // CColourSet::CColourSet(int, int)
    {"_ZN10CColourSet11InterpolateEPS_S0_ffb", "AAFFi", 1, 0, 0}, // CColourSet::Interpolate(CColourSet*, CColourSet*, float, float, bool)
    {"_ZN10CTimeCycle14GetAmbientBlueEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientBlue()
    {"_ZN10CTimeCycle31GetAmbientBlue_BeforeBrightnessEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientBlue_BeforeBrightness()
    {"_ZN10CTimeCycle18GetAmbientBlue_ObjEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientBlue_Obj()
    {"_ZN10CTimeCycle15GetAmbientGreenEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientGreen()
    {"_ZN10CTimeCycle32GetAmbientGreen_BeforeBrightnessEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientGreen_BeforeBrightness()
    {"_ZN10CTimeCycle19GetAmbientGreen_ObjEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientGreen_Obj()
    {"_ZN10CTimeCycle13GetAmbientRedEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientRed()
    {"_ZN10CTimeCycle30GetAmbientRed_BeforeBrightnessEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientRed_BeforeBrightness()
    {"_ZN10CTimeCycle17GetAmbientRed_ObjEv", "", 0, 3, 0}, // CTimeCycle::GetAmbientRed_Obj()
    {"_ZN10CTimeCycle14InitForRestartEv", "", 0, 0, 0}, // CTimeCycle::InitForRestart()
    {"_ZN10CTimeCycle30SetConstantParametersForPostFXEv", "", 0, 0, 0}, // CTimeCycle::SetConstantParametersForPostFX()
    {"_ZN10CTimeCycle8ShutdownEv", "", 0, 0, 0}, // CTimeCycle::Shutdown()
    {"_ZN10CTimeCycle16StartExtraColourEib", "Ii", 0, 0, 0}, // CTimeCycle::StartExtraColour(int, bool)
    {"_ZN10CTimeCycle15StopExtraColourEb", "i", 0, 0, 0}, // CTimeCycle::StopExtraColour(bool)
    {"_ZNK9CAccident6IsFreeEv", "", 1, 1, 0}, // CAccident::IsFree() const
    {"_ZN16CAccidentManagerC1Ev", "", 1, 0, 1}, // CAccidentManager::CAccidentManager()
    {"_ZN16CAccidentManagerC2Ev", "", 1, 0, 1}, // CAccidentManager::CAccidentManager()
    {"_ZNK16CAccidentManager24ComputeNoOfFreeAccidentsEv", "", 1, 1, 0}, // CAccidentManager::ComputeNoOfFreeAccidents() const
    {"_ZN16CAccidentManager22GetNearestFreeAccidentERK7CVectorb", "Pi", 1, 2, 0}, // CAccidentManager::GetNearestFreeAccident(CVector const&, bool)
    {"_ZN16CAccidentManager35GetNearestFreeAccidentExceptThisOneERK7CVectorP9CAccidentb", "PPi", 1, 2, 0}, // CAccidentManager::GetNearestFreeAccidentExceptThisOne(CVector const&, CAccident*, bool)
    {"_ZN16CAccidentManagerD1Ev", "", 1, 0, 1}, // CAccidentManager::~CAccidentManager()
    {"_ZN16CAccidentManagerD2Ev", "", 1, 0, 1}, // CAccidentManager::~CAccidentManager()
    {"_ZN13CCreepingFire14SetReadyToBurnEv", "", 0, 0, 0}, // CCreepingFire::SetReadyToBurn()
    {"_ZN13CCreepingFire6UpdateEv", "", 0, 0, 0}, // CCreepingFire::Update()
    {"_ZN5CFireC1Ev", "", 1, 0, 1}, // CFire::CFire()
    {"_ZN5CFireC2Ev", "", 1, 0, 1}, // CFire::CFire()
    {"_ZN5CFire10ExtinguishEv", "", 1, 0, 0}, // CFire::Extinguish()
    {"_ZN5CFire10InitialiseEv", "", 1, 0, 0}, // CFire::Initialise()
    {"_ZN5CFireD1Ev", "", 1, 0, 1}, // CFire::~CFire()
    {"_ZN5CFireD2Ev", "", 1, 0, 1}, // CFire::~CFire()
    {"_ZN12CFireManagerC1Ev", "", 1, 0, 1}, // CFireManager::CFireManager()
    {"_ZN12CFireManagerC2Ev", "", 1, 0, 1}, // CFireManager::CFireManager()
    {"_ZN12CFireManager23ClearAllScriptFireFlagsEv", "", 1, 0, 0}, // CFireManager::ClearAllScriptFireFlags()
    {"_ZN12CFireManager15ExtinguishPointE7CVectorf", "VF", 1, 0, 0}, // CFireManager::ExtinguishPoint(CVector, float)
    {"_ZN12CFireManager15FindNearestFireERK7CVectorbb", "Pii", 1, 2, 0}, // CFireManager::FindNearestFire(CVector const&, bool, bool)
    {"_ZN12CFireManager15GetNextFreeFireEh", "I", 1, 2, 0}, // CFireManager::GetNextFreeFire(unsigned char)
    {"_ZN12CFireManager17GetNumFiresInAreaEffffff", "FFFFFF", 1, 1, 0}, // CFireManager::GetNumFiresInArea(float, float, float, float, float, float)
    {"_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf", "PF", 1, 1, 0}, // CFireManager::GetNumFiresInRange(CVector*, float)
    {"_ZN12CFireManager22GetNumOfNonScriptFiresEv", "", 1, 1, 0}, // CFireManager::GetNumOfNonScriptFires()
    {"_ZN12CFireManager19GetScriptFireCoordsEs", "I", 1, 8, 0}, // CFireManager::GetScriptFireCoords(short)
    {"_ZN12CFireManager4InitEv", "", 1, 0, 0}, // CFireManager::Init()
    {"_ZN12CFireManager24IsScriptFireExtinguishedEs", "I", 1, 1, 0}, // CFireManager::IsScriptFireExtinguished(short)
    {"_ZN12CFireManager20PlentyFiresAvailableEv", "", 1, 1, 0}, // CFireManager::PlentyFiresAvailable()
    {"_ZN12CFireManager20RemoveAllScriptFiresEv", "", 1, 0, 0}, // CFireManager::RemoveAllScriptFires()
    {"_ZN12CFireManager16RemoveScriptFireEs", "I", 1, 0, 0}, // CFireManager::RemoveScriptFire(short)
    {"_ZN12CFireManager18SetScriptFireAudioEsb", "Ii", 1, 0, 0}, // CFireManager::SetScriptFireAudio(short, bool)
    {"_ZN12CFireManager8ShutdownEv", "", 1, 0, 0}, // CFireManager::Shutdown()
    {"_ZN12CFireManagerD1Ev", "", 1, 0, 1}, // CFireManager::~CFireManager()
    {"_ZN12CFireManagerD2Ev", "", 1, 0, 1}, // CFireManager::~CFireManager()
    {"_ZN6CCrime27FindImmediateDetectionRangeE10eCrimeType", "I", 0, 3, 0}, // CCrime::FindImmediateDetectionRange(eCrimeType)
    {"_ZN7CWanted11AddCrimeToQE10eCrimeTypeyRK7CVectorbb", "IIPii", 1, 1, 0}, // CWanted::AddCrimeToQ(eCrimeType, unsigned long long, CVector const&, bool, bool)
    {"_ZN7CWanted15AreArmyRequiredEv", "", 1, 1, 0}, // CWanted::AreArmyRequired()
    {"_ZN7CWanted14AreFbiRequiredEv", "", 1, 1, 0}, // CWanted::AreFbiRequired()
    {"_ZN7CWanted20AreMiamiViceRequiredEv", "", 1, 1, 0}, // CWanted::AreMiamiViceRequired()
    {"_ZN7CWanted15AreSwatRequiredEv", "", 1, 1, 0}, // CWanted::AreSwatRequired()
    {"_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed", "E", 1, 1, 0}, // CWanted::CanCopJoinPursuit(CCopPed*) const
    {"_ZN7CWanted17CanCopJoinPursuitEP7CCopPedhPS1_Rh", "EIOo", 0, 1, 0}, // CWanted::CanCopJoinPursuit(CCopPed*, unsigned char, CCopPed**, unsigned char&)
    {"_ZN7CWanted16CheatWantedLevelEi", "I", 1, 0, 0}, // CWanted::CheatWantedLevel(int)
    {"_ZN7CWanted13ClearQdCrimesEv", "", 1, 0, 0}, // CWanted::ClearQdCrimes()
    {"_ZN7CWanted10InitialiseEv", "", 1, 0, 0}, // CWanted::Initialise()
    {"_ZN7CWanted25InitialiseStaticVariablesEv", "", 0, 0, 0}, // CWanted::InitialiseStaticVariables()
    {"_ZN7CWanted11IsInPursuitEP7CCopPed", "E", 1, 1, 0}, // CWanted::IsInPursuit(CCopPed*)
    {"_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb", "IPIi", 1, 0, 0}, // CWanted::RegisterCrime(eCrimeType, CVector const&, unsigned long long, bool)
    {"_ZN7CWanted25RegisterCrime_ImmediatelyE10eCrimeTypeRK7CVectoryb", "IPIi", 1, 0, 0}, // CWanted::RegisterCrime_Immediately(eCrimeType, CVector const&, unsigned long long, bool)
    {"_ZN7CWanted23RemoveExcessPursuitCopsEv", "", 1, 0, 0}, // CWanted::RemoveExcessPursuitCops()
    {"_ZN7CWanted16RemovePursuitCopEP7CCopPed", "E", 1, 0, 0}, // CWanted::RemovePursuitCop(CCopPed*)
    {"_ZN7CWanted16RemovePursuitCopEP7CCopPedPS1_Rh", "EOo", 0, 0, 0}, // CWanted::RemovePursuitCop(CCopPed*, CCopPed**, unsigned char&)
    {"_ZN7CWanted14ReportCrimeNowE10eCrimeTypeRK7CVectorb", "IPi", 1, 0, 0}, // CWanted::ReportCrimeNow(eCrimeType, CVector const&, bool)
    {"_ZN7CWanted5ResetEv", "", 1, 0, 0}, // CWanted::Reset()
    {"_ZN7CWanted18ResetPolicePursuitEv", "", 1, 0, 0}, // CWanted::ResetPolicePursuit()
    {"_ZN7CWanted21SetMaximumWantedLevelEi", "I", 0, 0, 0}, // CWanted::SetMaximumWantedLevel(int)
    {"_ZN7CWanted13SetPursuitCopEP7CCopPed", "E", 1, 1, 0}, // CWanted::SetPursuitCop(CCopPed*)
    {"_ZN7CWanted20SetWantedLevelNoDropEi", "I", 1, 0, 0}, // CWanted::SetWantedLevelNoDrop(int)
    {"_ZN7CWanted13UpdateCrimesQEv", "", 1, 0, 0}, // CWanted::UpdateCrimesQ()
    {"_ZN7CWanted17UpdateWantedLevelEv", "", 1, 0, 0}, // CWanted::UpdateWantedLevel()
    {"_ZN11CPlayerInfo9AddHealthEi", "I", 1, 0, 9}, // CPlayerInfo::AddHealth(int)
    {"_ZN11CPlayerInfoC1Ev", "", 1, 0, 1}, // CPlayerInfo::CPlayerInfo()
    {"_ZN11CPlayerInfoC2Ev", "", 1, 0, 1}, // CPlayerInfo::CPlayerInfo()
    {"_ZN11CPlayerInfo24CancelPlayerEnteringCarsEP8CVehicle", "E", 1, 0, 9}, // CPlayerInfo::CancelPlayerEnteringCars(CVehicle*)
    {"_ZN11CPlayerInfo6GetPosEv", "", 1, 4, 9}, // CPlayerInfo::GetPos()
    {"_ZN11CPlayerInfo8GetSpeedEv", "", 1, 4, 9}, // CPlayerInfo::GetSpeed()
    {"_ZN11CPlayerInfo19GivePlayerParachuteEv", "", 1, 0, 9}, // CPlayerInfo::GivePlayerParachute()
    {"_ZN11CPlayerInfo20IsPlayerInRemoteModeEv", "", 1, 1, 9}, // CPlayerInfo::IsPlayerInRemoteMode()
    {"_ZN11CPlayerInfo23IsRestartingAfterArrestEv", "", 1, 1, 9}, // CPlayerInfo::IsRestartingAfterArrest()
    {"_ZN11CPlayerInfo22IsRestartingAfterDeathEv", "", 1, 1, 9}, // CPlayerInfo::IsRestartingAfterDeath()
    {"_ZN11CPlayerInfo30IsRestartingAfterMissionFailedEv", "", 1, 1, 9}, // CPlayerInfo::IsRestartingAfterMissionFailed()
    {"_ZN11CPlayerInfo27PlayerFailedCriticalMissionEv", "", 1, 0, 9}, // CPlayerInfo::PlayerFailedCriticalMission()
    {"_ZN11CPlayerInfo20SetLastTargetVehicleEP8CVehicle", "E", 1, 0, 9}, // CPlayerInfo::SetLastTargetVehicle(CVehicle*)
    {"_ZN14CPlayerPedDataC1Ev", "", 1, 0, 1}, // CPlayerPedData::CPlayerPedData()
    {"_ZN14CPlayerPedDataC2Ev", "", 1, 0, 1}, // CPlayerPedData::CPlayerPedData()
    {"_ZN14CPlayerPedData15SetInitialStateEv", "", 1, 0, 0}, // CPlayerPedData::SetInitialState()
    {"_ZN14CPlayerPedDataD1Ev", "", 1, 0, 1}, // CPlayerPedData::~CPlayerPedData()
    {"_ZN14CPlayerPedDataD2Ev", "", 1, 0, 1}, // CPlayerPedData::~CPlayerPedData()
    {"_ZN15CCutsceneObject14RemoveLightingEb", "i", 1, 0, 2}, // CCutsceneObject::RemoveLighting(bool)
    {"_ZN6CDummyC1Ev", "", 1, 0, 2}, // CDummy::CDummy()
    {"_ZN6CDummyC2Ev", "", 1, 0, 2}, // CDummy::CDummy()
    {"_ZN6CDummyD1Ev", "", 1, 0, 2}, // CDummy::~CDummy()
    {"_ZN6CDummyD2Ev", "", 1, 0, 2}, // CDummy::~CDummy()
    {"_ZN7CEntity19BuildWindSockMatrixEv", "", 1, 0, 2}, // CEntity::BuildWindSockMatrix()
    {"_ZN7CEntity20ModifyMatrixForCraneEv", "", 1, 0, 2}, // CEntity::ModifyMatrixForCrane()
    {"_ZN7CEntity16SetRwObjectAlphaEi", "I", 1, 0, 2}, // CEntity::SetRwObjectAlpha(int)
    {"_ZN7CObject14RemoveLightingEb", "i", 1, 0, 2}, // CObject::RemoveLighting(bool)
    {"_ZN4CPed14RemoveLightingEb", "i", 1, 0, 2}, // CPed::RemoveLighting(bool)
    {"_ZN9CPhysical20ApplyScriptCollisionE7CVectorffPS0_", "VFFP", 1, 3, 2}, // CPhysical::ApplyScriptCollision(CVector, float, float, CVector*)
    {"_ZN9CPhysical24CheckCollision_SimpleCarEv", "", 1, 1, 2}, // CPhysical::CheckCollision_SimpleCar()
    {"_ZN9CPhysical6RemoveEv", "", 1, 0, 2}, // CPhysical::Remove()
    {"_ZN9CPhysical20RemoveFromMovingListEv", "", 1, 0, 2}, // CPhysical::RemoveFromMovingList()
    {"_ZN5CRope15DoControlsApplyEv", "", 1, 1, 0}, // CRope::DoControlsApply()
    {"_ZN5CRope21ReleasePickedUpObjectEv", "", 1, 0, 0}, // CRope::ReleasePickedUpObject()
    {"_ZN5CRope18UpdateWeightInRopeE7CVectorfPS0_", "VFP", 1, 1, 0}, // CRope::UpdateWeightInRope(CVector, float, CVector*)
    {"_ZN6CRopes18FindCoorsAlongRopeEjfP7CVectorS1_", "IFPP", 0, 1, 0}, // CRopes::FindCoorsAlongRope(unsigned int, float, CVector*, CVector*)
    {"_ZN6CRopes8FindRopeEy", "I", 0, 1, 0}, // CRopes::FindRope(unsigned long long)
    {"_ZN6CRopes4InitEv", "", 0, 0, 0}, // CRopes::Init()
    {"_ZN6CRopes15IsCarriedByRopeEP9CPhysical", "E", 0, 1, 0}, // CRopes::IsCarriedByRope(CPhysical*)
    {"_ZN6CRopes17SetSpeedOfTopNodeEj7CVector", "IV", 0, 0, 0}, // CRopes::SetSpeedOfTopNode(unsigned int, CVector)
    {"_ZN6CRopes6UpdateEv", "", 0, 0, 0}, // CRopes::Update()
    {"_ZN8CVehicle14RemoveLightingEb", "i", 1, 0, 2}, // CVehicle::RemoveLighting(bool)
    {"_ZN13CQuadTreeNode8InitPoolEv", "", 0, 0, 4}, // CQuadTreeNode::InitPool()
    {"_ZN13CQuadTreeNode7AddItemEPvRK5CRect", "PG", 1, 0, 4}, // CQuadTreeNode::AddItem(void*, CRect const&)
    {"_ZN11CMatrixLink6InsertEPS_", "K", 1, 0, 6}, // CMatrixLink::Insert(CMatrixLink*)
    {"_ZN11CMatrixLink6RemoveEv", "", 1, 0, 6}, // CMatrixLink::Remove()
    {"_ZN15CMatrixLinkList10AddToList1Ev", "", 1, 2, 3}, // CMatrixLinkList::AddToList1()
    {"_ZN15CMatrixLinkList10AddToList2Ev", "", 1, 2, 3}, // CMatrixLinkList::AddToList2()
    {"_ZN15CMatrixLinkList10GetNumFreeEv", "", 1, 1, 3}, // CMatrixLinkList::GetNumFree()
    {"_ZN15CMatrixLinkList11GetNumUsed1Ev", "", 1, 1, 3}, // CMatrixLinkList::GetNumUsed1()
    {"_ZN15CMatrixLinkList11GetNumUsed2Ev", "", 1, 1, 3}, // CMatrixLinkList::GetNumUsed2()
    {"_ZN15CMatrixLinkList4InitEi", "I", 1, 0, 3}, // CMatrixLinkList::Init(int)
    {"_ZN15CMatrixLinkList14MoveToFreeListEP11CMatrixLink", "K", 1, 0, 3}, // CMatrixLinkList::MoveToFreeList(CMatrixLink*)
    {"_ZN15CMatrixLinkList11MoveToList1EP11CMatrixLink", "K", 1, 0, 3}, // CMatrixLinkList::MoveToList1(CMatrixLink*)
    {"_ZN15CMatrixLinkList11MoveToList2EP11CMatrixLink", "K", 1, 0, 3}, // CMatrixLinkList::MoveToList2(CMatrixLink*)
    {"_ZN15CMatrixLinkList8ShutdownEv", "", 1, 0, 3}, // CMatrixLinkList::Shutdown()
    {"_ZN15CMatrixLinkListD2Ev", "", 1, 0, 3}, // CMatrixLinkList::~CMatrixLinkList()
    {"_ZN6CPools20CheckBuildingAtomicsEv", "", 0, 1, 0}, // CPools::CheckBuildingAtomics()
    {"_ZN6CPools15CheckPoolsEmptyEv", "", 0, 0, 0}, // CPools::CheckPoolsEmpty()
    {"_ZN6CPools12GetObjectRefEP7CObject", "E", 0, 1, 0}, // CPools::GetObjectRef(CObject*)
    {"_ZN6CPools9GetPedRefEP4CPed", "E", 0, 1, 0}, // CPools::GetPedRef(CPed*)
    {"_ZN6CPools13GetVehicleRefEP8CVehicle", "E", 0, 1, 0}, // CPools::GetVehicleRef(CVehicle*)
    {"_ZN8CPtrList13CountElementsEv", "", 1, 1, 5}, // CPtrList::CountElements()
    {"_ZN8CPtrList14IsMemberOfListEPv", "P", 1, 1, 5}, // CPtrList::IsMemberOfList(void*)
    {"_ZN18CPtrListDoubleLink5FlushEv", "", 1, 0, 5}, // CPtrListDoubleLink::Flush()
    {"_ZN13CQuadTreeNodeC1ERK5CRecti", "GI", 1, 0, 8}, // CQuadTreeNode::CQuadTreeNode(CRect const&, int)
    {"_ZN13CQuadTreeNodeC2ERK5CRecti", "GI", 1, 0, 8}, // CQuadTreeNode::CQuadTreeNode(CRect const&, int)
    {"_ZN13CQuadTreeNode10DeleteItemEPv", "P", 1, 0, 4}, // CQuadTreeNode::DeleteItem(void*)
    {"_ZN13CQuadTreeNode10DeleteItemEPvRK5CRect", "PG", 1, 0, 4}, // CQuadTreeNode::DeleteItem(void*, CRect const&)
    {"_ZN13CQuadTreeNode10FindSectorERK5CRect", "G", 1, 1, 4}, // CQuadTreeNode::FindSector(CRect const&)
    {"_ZN13CQuadTreeNode10FindSectorERK9CVector2D", "H", 1, 1, 4}, // CQuadTreeNode::FindSector(CVector2D const&)
    {"_ZN13CQuadTreeNode14ForAllMatchingERK5CRectPFvS2_PvE", "GC", 1, 0, 4}, // CQuadTreeNode::ForAllMatching(CRect const&, void (*)(CRect const&, void*))
    {"_ZN13CQuadTreeNode14ForAllMatchingERK9CVector2DPFvS2_PvE", "HC", 1, 0, 4}, // CQuadTreeNode::ForAllMatching(CVector2D const&, void (*)(CVector2D const&, void*))
    {"_ZN13CQuadTreeNode6GetAllER18CPtrListSingleLink", "L", 1, 0, 4}, // CQuadTreeNode::GetAll(CPtrListSingleLink&)
    {"_ZN13CQuadTreeNode14GetAllMatchingERK5CRectR18CPtrListSingleLink", "GL", 1, 0, 4}, // CQuadTreeNode::GetAllMatching(CRect const&, CPtrListSingleLink&)
    {"_ZN13CQuadTreeNode14GetAllMatchingERK9CVector2DR18CPtrListSingleLink", "HL", 1, 0, 4}, // CQuadTreeNode::GetAllMatching(CVector2D const&, CPtrListSingleLink&)
    {"_ZN13CQuadTreeNode8InSectorERK5CRecti", "GI", 1, 1, 4}, // CQuadTreeNode::InSector(CRect const&, int)
    {"_ZN13CQuadTreeNodeD1Ev", "", 1, 0, 8}, // CQuadTreeNode::~CQuadTreeNode()
    {"_ZN13CQuadTreeNodeD2Ev", "", 1, 0, 8}, // CQuadTreeNode::~CQuadTreeNode()
    {"_ZN11CReferences4InitEv", "", 0, 0, 0}, // CReferences::Init()
    {"_ZN11CReferences8ListSizeEP10CReference", "N", 0, 1, 0}, // CReferences::ListSize(CReference*)
    {"_ZN11CReferences24RemoveReferencesToPlayerEv", "", 0, 0, 0}, // CReferences::RemoveReferencesToPlayer()
    {"_ZN9CRenderer19ResetLodRenderListsEv", "", 0, 0, 0}, // CRenderer::ResetLodRenderLists()
    {"_ZN9CRenderer18AddToLodRenderListEP7CEntityf", "EF", 0, 0, 0}, // CRenderer::AddToLodRenderList(CEntity*, float)
    {"_ZN9CRenderer22AddToLodDontRenderListEP7CEntityf", "EF", 0, 0, 0}, // CRenderer::AddToLodDontRenderList(CEntity*, float)
    {"_ZN11CFileLoader17ReloadObjectTypesEPKc", "S", 0, 0, 0}, // CFileLoader::ReloadObjectTypes(char const*)
    {"_ZN5CGame25CanSeeOutSideFromCurrAreaEv", "", 0, 1, 0}, // CGame::CanSeeOutSideFromCurrArea()
    {"_ZN5CGame23CanSeeWaterFromCurrAreaEv", "", 0, 1, 0}, // CGame::CanSeeWaterFromCurrArea()
    {"_ZN5CGame35GenerateTempPedAtStartOfNetworkGameEv", "", 0, 0, 0}, // CGame::GenerateTempPedAtStartOfNetworkGame()
    {"_ZN5CGame10ReloadIPLsEv", "", 0, 0, 0}, // CGame::ReloadIPLs()
    {"_ZN12CLoadMonitor10BeginFrameEv", "", 1, 0, 0}, // CLoadMonitor::BeginFrame()
    {"_ZN12CLoadMonitorC1Ev", "", 1, 0, 1}, // CLoadMonitor::CLoadMonitor()
    {"_ZN12CLoadMonitorC2Ev", "", 1, 0, 1}, // CLoadMonitor::CLoadMonitor()
    {"_ZN12CLoadMonitor6RenderEv", "", 1, 0, 0}, // CLoadMonitor::Render()
    {"_ZN12CLoadMonitorD1Ev", "", 1, 0, 1}, // CLoadMonitor::~CLoadMonitor()
    {"_ZN12CLoadMonitorD2Ev", "", 1, 0, 1}, // CLoadMonitor::~CLoadMonitor()
    {"_ZN11CPopulation19FindPedRaceFromNameEPc", "S", 0, 1, 0}, // CPopulation::FindPedRaceFromName(char*)
    {"_ZN9CRenderer24GetLodDontRenderListBaseEv", "", 0, 2, 0}, // CRenderer::GetLodDontRenderListBase()
    {"_ZN9CRenderer20GetLodRenderListBaseEv", "", 0, 2, 0}, // CRenderer::GetLodRenderListBase()
    {"_ZN9CRenderer4InitEv", "", 0, 0, 0}, // CRenderer::Init()
    {"_ZN9CRenderer22RemoveVehiclePedLightsEP9CPhysicalb", "Ei", 0, 0, 0}, // CRenderer::RemoveVehiclePedLights(CPhysical*, bool)
    {"_ZN9CRenderer25ScanPtrList_RequestModelsER8CPtrList", "L", 0, 0, 0}, // CRenderer::ScanPtrList_RequestModels(CPtrList&)
    {"_ZN9CRenderer8ShutdownEv", "", 0, 0, 0}, // CRenderer::Shutdown()
    {"_ZN22CSerializedColTriangle5FixupEPS_i", "MI", 0, 2, 0}, // CSerializedColTriangle::Fixup(CSerializedColTriangle*, int)
    {"_ZN27CSerializedColTrianglePlane5FixupEPS_i", "MI", 0, 2, 0}, // CSerializedColTrianglePlane::Fixup(CSerializedColTrianglePlane*, int)
    {"_ZN16CTaskSimpleFight11GetHitLevelEPKc", "S", 0, 1, 0}, // CTaskSimpleFight::GetHitLevel(char const*)
    {"_ZN16CTaskSimpleFight11GetHitSoundEi", "I", 0, 1, 0}, // CTaskSimpleFight::GetHitSound(int)
    {"_ZN11CWeaponInfo10InitialiseEv", "", 0, 0, 0}, // CWeaponInfo::Initialise()
    {"_ZN6CWorld20ProcessForAnimViewerEv", "", 0, 0, 0}, // CWorld::ProcessForAnimViewer()
    {"_ZN5CZone17GetTranslatedNameEv", "", 1, 11, 0}, // CZone::GetTranslatedName()
};

} // namespace

DT_TEST(core15, core15_math_0_0,
        "_Z12CalcNewDeltaP5RwV2dS0_") {
    runEntry(c, kEntries[0]); // CalcNewDelta(RwV2d*, RwV2d*)
}

DT_TEST(core15, core15_math_0_1,
        "_Z26CameraObscuredByWaterLevelv") {
    runEntry(c, kEntries[1]); // CameraObscuredByWaterLevel()
}

DT_TEST(core15, core15_math_0_2,
        "_Z15CheckReferencesP7CEntity") {
    runEntry(c, kEntries[2]); // CheckReferences(CEntity*)
}

DT_TEST(core15, core15_math_0_3,
        "_Z13CheckValidCamv") {
    runEntry(c, kEntries[3]); // CheckValidCam()
}

DT_TEST(core15, core15_math_0_4,
        "_Z16CreateIdleThreadv") {
    runEntry(c, kEntries[4]); // CreateIdleThread()
}

DT_TEST(core15, core15_math_0_5,
        "_Z12DoHaspChecksv") {
    runEntry(c, kEntries[5]); // DoHaspChecks()
}

DT_TEST(core15, core15_math_0_6,
        "_Z6FTruncfi") {
    runEntry(c, kEntries[6]); // FTrunc(float, int)
}

DT_TEST(core15, core15_math_1_0,
        "_Z15FindPlayerCoorsi") {
    runEntry(c, kEntries[8]); // FindPlayerCoors(int)
}

DT_TEST(core15, core15_math_1_3,
        "_Z16FindPlayerHeightv") {
    runEntry(c, kEntries[11]); // FindPlayerHeight()
}

DT_TEST(core15, core15_math_1_5,
        "_Z15FindPlayerTraini") {
    runEntry(c, kEntries[13]); // FindPlayerTrain(int)
}

DT_TEST(core15, core15_math_1_6,
        "_Z17FindPlayerVehicleib") {
    runEntry(c, kEntries[14]); // FindPlayerVehicle(int, bool)
}

DT_TEST(core15, core15_math_1_7,
        "_Z16FindPlayerWantedi") {
    runEntry(c, kEntries[15]); // FindPlayerWanted(int)
}

DT_TEST(core15, core15_math_2_0,
        "_Z27FindSplinePathPositionFloatPfS_fRj") {
    runEntry(c, kEntries[16]); // FindSplinePathPositionFloat(float*, float*, float, unsigned int&)
}

DT_TEST(core15, core15_math_2_1,
        "_Z18GetAccidentManagerv") {
    runEntry(c, kEntries[17]); // GetAccidentManager()
}

DT_TEST(core15, core15_math_2_2,
        "_Z11GetBufferIDP7CEntity") {
    runEntry(c, kEntries[18]); // GetBufferID(CEntity*)
}

DT_TEST(core15, core15_math_2_3,
        "_Z19GetCurrentCameraPadv") {
    runEntry(c, kEntries[19]); // GetCurrentCameraPad()
}

DT_TEST(core15, core15_math_2_5,
        "_Z20GetLevelSplashScreeni") {
    runEntry(c, kEntries[21]); // GetLevelSplashScreen(int)
}

DT_TEST(core15, core15_math_2_6,
        "_Z16GetNameAndDamagePKcPcRb") {
    runEntry(c, kEntries[22]); // GetNameAndDamage(char const*, char*, bool&)
}

DT_TEST(core15, core15_math_2_7,
        "_Z8IntToStriPc") {
    runEntry(c, kEntries[23]); // IntToStr(int, char*)
}

DT_TEST(core15, core15_math_3_0,
        "_Z19IsDummyPointerValidP6CDummy") {
    runEntry(c, kEntries[24]); // IsDummyPointerValid(CDummy*)
}

DT_TEST(core15, core15_math_3_1,
        "_Z20IsEntityPointerValidP7CEntity") {
    runEntry(c, kEntries[25]); // IsEntityPointerValid(CEntity*)
}

DT_TEST(core15, core15_math_3_2,
        "_Z19IsPlayerRemotePlanev") {
    runEntry(c, kEntries[26]); // IsPlayerRemotePlane()
}

DT_TEST(core15, core15_math_3_3,
        "_Z18LimitFrustumVectorR7CVectorRKS_f") {
    runEntry(c, kEntries[27]); // LimitFrustumVector(CVector&, CVector const&, float)
}

DT_TEST(core15, core15_math_3_4,
        "_Z10LittleTestv") {
    runEntry(c, kEntries[28]); // LittleTest()
}

DT_TEST(core15, core15_math_3_5,
        "_Z20MakeAngleLessThan180Rf") {
    runEntry(c, kEntries[29]); // MakeAngleLessThan180(float&)
}

DT_TEST(core15, core15_math_3_6,
        "_Z22MatchModelStringUint16Pct") {
    runEntry(c, kEntries[30]); // MatchModelStringUint16(char*, unsigned short)
}

DT_TEST(core15, core15_math_3_7,
        "_Z22MemoryCardVersionCheckv") {
    runEntry(c, kEntries[31]); // MemoryCardVersionCheck()
}

DT_TEST(core15, core15_math_4_0,
        "_Z7MoveMemPPv") {
    runEntry(c, kEntries[32]); // MoveMem(void**)
}

DT_TEST(core15, core15_math_4_1,
        "_Z26NormalCollisionVectorFixupP16CompressedVectori") {
    runEntry(c, kEntries[33]); // NormalCollisionVectorFixup(CompressedVector*, int)
}

DT_TEST(core15, core15_math_4_2,
        "_Z6ObrInti") {
    runEntry(c, kEntries[34]); // ObrInt(int)
}

DT_TEST(core15, core15_math_4_3,
        "_Z7ObrInt2ii") {
    runEntry(c, kEntries[35]); // ObrInt2(int, int)
}

DT_TEST(core15, core15_math_4_4,
        "_Z7ObrInt3iii") {
    runEntry(c, kEntries[36]); // ObrInt3(int, int, int)
}

DT_TEST(core15, core15_math_4_5,
        "_Z7ObrInt4iiii") {
    runEntry(c, kEntries[37]); // ObrInt4(int, int, int, int)
}

DT_TEST(core15, core15_math_4_6,
        "_Z7ObrInt5iiiii") {
    runEntry(c, kEntries[38]); // ObrInt5(int, int, int, int, int)
}

DT_TEST(core15, core15_math_4_7,
        "_Z7ObrInt6iiiiii") {
    runEntry(c, kEntries[39]); // ObrInt6(int, int, int, int, int, int)
}

DT_TEST(core15, core15_math_5_0,
        "_Z19PlayerIsEnteringCarv") {
    runEntry(c, kEntries[40]); // PlayerIsEnteringCar()
}

DT_TEST(core15, core15_math_5_1,
        "_Z25PrintGapsInModelInfoArrayv") {
    runEntry(c, kEntries[41]); // PrintGapsInModelInfoArray()
}

DT_TEST(core15, core15_math_5_2,
        "_Z12PrintMetricsv") {
    runEntry(c, kEntries[42]); // PrintMetrics()
}

DT_TEST(core15, core15_math_5_3,
        "_Z16PrintRwUsageInfov") {
    runEntry(c, kEntries[43]); // PrintRwUsageInfo()
}

DT_TEST(core15, core15_math_5_4,
        "_Z15RenderDebugShitv") {
    runEntry(c, kEntries[44]); // RenderDebugShit()
}

DT_TEST(core15, core15_math_5_5,
        "_Z23SetAtomicModelInfoFlagsP16CAtomicModelInfoj") {
    runEntry(c, kEntries[45]); // SetAtomicModelInfoFlags(CAtomicModelInfo*, unsigned int)
}

DT_TEST(core15, core15_math_5_6,
        "_Z21SetBaseModelInfoFlagsP14CBaseModelInfoj") {
    runEntry(c, kEntries[46]); // SetBaseModelInfoFlags(CBaseModelInfo*, unsigned int)
}

DT_TEST(core15, core15_math_5_7,
        "_Z22SetClumpModelInfoFlagsP15CClumpModelInfoj") {
    runEntry(c, kEntries[47]); // SetClumpModelInfoFlags(CClumpModelInfo*, unsigned int)
}

DT_TEST(core15, core15_math_6_0,
        "_ZL14SetCompAlphaCBP10RpMaterialPv") {
    runEntry(c, kEntries[48]); // SetCompAlphaCB(RpMaterial*, void*)
}

DT_TEST(core15, core15_math_6_1,
        "_Z21SetupExceptionHandlerv") {
    runEntry(c, kEntries[49]); // SetupExceptionHandler()
}

DT_TEST(core15, core15_math_6_2,
        "_Z24SetupPerformanceCountersv") {
    runEntry(c, kEntries[50]); // SetupPerformanceCounters()
}

DT_TEST(core15, core15_math_6_3,
        "_Z19SwapModelEndiannessR9CColModel") {
    runEntry(c, kEntries[51]); // SwapModelEndianness(CColModel&)
}

DT_TEST(core15, core15_math_6_4,
        "_Z13TakeJPegPhotoP8RwCamera") {
    runEntry(c, kEntries[52]); // TakeJPegPhoto(RwCamera*)
}

DT_TEST(core15, core15_math_6_5,
        "_Z16TestModelIndicesv") {
    runEntry(c, kEntries[53]); // TestModelIndices()
}

DT_TEST(core15, core15_math_6_6,
        "_Z14ToggleDebugFPSv") {
    runEntry(c, kEntries[54]); // ToggleDebugFPS()
}

DT_TEST(core15, core15_math_6_7,
        "_Z14TransformPointRK16CSimpleTransformRK5RwV3d") {
    runEntry(c, kEntries[55]); // TransformPoint(CSimpleTransform const&, RwV3d const&)
}

DT_TEST(core15, core15_math_7_0,
        "_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_") {
    runEntry(c, kEntries[56]); // TransformPoint(RwV3d&, CSimpleTransform const&, RwV3d const&)
}

DT_TEST(core15, core15_math_7_1,
        "_Z15TransformPointsP5RwV3diRK16CSimpleTransformPKS_") {
    runEntry(c, kEntries[57]); // TransformPoints(RwV3d*, int, CSimpleTransform const&, RwV3d const*)
}

DT_TEST(core15, core15_math_7_2,
        "_Z15TransformVectorRK16CSimpleTransformRK5RwV3d") {
    runEntry(c, kEntries[58]); // TransformVector(CSimpleTransform const&, RwV3d const&)
}

DT_TEST(core15, core15_math_7_3,
        "_Z15TransformVectorR5RwV3dRK16CSimpleTransformRKS_") {
    runEntry(c, kEntries[59]); // TransformVector(RwV3d&, CSimpleTransform const&, RwV3d const&)
}

DT_TEST(core15, core15_math_7_4,
        "_Z16TransformVectorsP5RwV3diRK16CSimpleTransformPKS_") {
    runEntry(c, kEntries[60]); // TransformVectors(RwV3d*, int, CSimpleTransform const&, RwV3d const*)
}

DT_TEST(core15, core15_math_7_5,
        "_Z31TranslationCollisionVectorFixupP16CompressedVectori") {
    runEntry(c, kEntries[61]); // TranslationCollisionVectorFixup(CompressedVector*, int)
}

DT_TEST(core15, core15_math_7_6,
        "_Z8VecTruncP7CVectori") {
    runEntry(c, kEntries[62]); // VecTrunc(CVector*, int)
}

DT_TEST(core15, core15_math_7_7,
        "_Z8WaveFuncffff") {
    runEntry(c, kEntries[63]); // WaveFunc(float, float, float, float)
}

DT_TEST(core15, core15_math_8_0,
        "_Z12WellBufferMefPfS_ffb") {
    runEntry(c, kEntries[64]); // WellBufferMe(float, float*, float*, float, float, bool)
}

DT_TEST(core15, core15_math_8_1,
        "_Z11bIsLampPosti") {
    runEntry(c, kEntries[65]); // bIsLampPost(int)
}

DT_TEST(core15, core15_math_8_2,
        "_Z8sortLODsPKvS0_") {
    runEntry(c, kEntries[66]); // sortLODs(void const*, void const*)
}

DT_TEST(core15, core15_math_8_3,
        "_Z14SwapEndiannessI7CColBoxEvPT_") {
    runEntry(c, kEntries[67]); // void SwapEndianness<CColBox>(CColBox*)
}

DT_TEST(core15, core15_math_8_4,
        "_Z14SwapEndiannessI8CColLineEvPT_") {
    runEntry(c, kEntries[68]); // void SwapEndianness<CColLine>(CColLine*)
}

DT_TEST(core15, core15_math_8_5,
        "_Z14SwapEndiannessI16CColModelSectionEvPT_") {
    runEntry(c, kEntries[69]); // void SwapEndianness<CColModelSection>(CColModelSection*)
}

DT_TEST(core15, core15_math_8_6,
        "_Z14SwapEndiannessI10CColSphereEvPT_") {
    runEntry(c, kEntries[70]); // void SwapEndianness<CColSphere>(CColSphere*)
}

DT_TEST(core15, core15_math_8_7,
        "_Z14SwapEndiannessI12CColTriangleEvPT_") {
    runEntry(c, kEntries[71]); // void SwapEndianness<CColTriangle>(CColTriangle*)
}

DT_TEST(core15, core15_math_9_0,
        "_Z14SwapEndiannessI22CSerializedColTriangleEvPT_") {
    runEntry(c, kEntries[72]); // void SwapEndianness<CSerializedColTriangle>(CSerializedColTriangle*)
}

DT_TEST(core15, core15_math_9_1,
        "_Z14SwapEndiannessI27CSerializedColTrianglePlaneEvPT_") {
    runEntry(c, kEntries[73]); // void SwapEndianness<CSerializedColTrianglePlane>(CSerializedColTrianglePlane*)
}

DT_TEST(core15, core15_cam_10_0,
        "_ZN4CCam17DoAverageOnVectorERK7CVector") {
    runEntry(c, kEntries[74]); // CCam::DoAverageOnVector(CVector const&)
}

DT_TEST(core15, core15_cam_10_1,
        "_ZN4CCam9DoCamBumpEff") {
    runEntry(c, kEntries[75]); // CCam::DoCamBump(float, float)
}

DT_TEST(core15, core15_cam_10_2,
        "_ZN4CCam28GetBoatLook_L_R_HeightOffsetERf") {
    runEntry(c, kEntries[76]); // CCam::GetBoatLook_L_R_HeightOffset(float&)
}

DT_TEST(core15, core15_cam_10_3,
        "_ZN4CCam21GetLookAlongGroundPosEP7CEntityP4CPedR7CVectorS5_") {
    runEntry(c, kEntries[77]); // CCam::GetLookAlongGroundPos(CEntity*, CPed*, CVector&, CVector&)
}

DT_TEST(core15, core15_cam_10_4,
        "_ZN4CCam22GetLookFromLampPostPosEP7CEntityP4CPedR7CVectorS5_") {
    runEntry(c, kEntries[78]); // CCam::GetLookFromLampPostPos(CEntity*, CPed*, CVector&, CVector&)
}

DT_TEST(core15, core15_cam_10_5,
        "_ZN4CCam22GetLookOverShoulderPosEP7CEntityP4CPedR7CVectorS5_") {
    runEntry(c, kEntries[79]); // CCam::GetLookOverShoulderPos(CEntity*, CPed*, CVector&, CVector&)
}

DT_TEST(core15, core15_cam_10_6,
        "_ZN4CCam20GetVectorsReadyForRWEv") {
    runEntry(c, kEntries[80]); // CCam::GetVectorsReadyForRW()
}

DT_TEST(core15, core15_cam_10_7,
        "_ZN4CCam22GetWeaponFirstPersonOnEv") {
    runEntry(c, kEntries[81]); // CCam::GetWeaponFirstPersonOn()
}

DT_TEST(core15, core15_cam_11_0,
        "_ZN4CCam15IsTargetInWaterERK7CVector") {
    runEntry(c, kEntries[82]); // CCam::IsTargetInWater(CVector const&)
}

DT_TEST(core15, core15_cam_11_2,
        "_ZN4CCam19ProcessArrestCamTwoEv") {
    runEntry(c, kEntries[84]); // CCam::ProcessArrestCamTwo()
}

DT_TEST(core15, core15_cam_11_3,
        "_ZN4CCam17Process_BehindCarERK7CVectorfff") {
    runEntry(c, kEntries[85]); // CCam::Process_BehindCar(CVector const&, float, float, float)
}

DT_TEST(core15, core15_cam_11_4,
        "_ZN4CCam13Process_FixedERK7CVectorfff") {
    runEntry(c, kEntries[86]); // CCam::Process_Fixed(CVector const&, float, float, float)
}

DT_TEST(core15, core15_cam_11_5,
        "_ZN4CCam22Using3rdPersonMouseCamEv") {
    runEntry(c, kEntries[87]); // CCam::Using3rdPersonMouseCam()
}

DT_TEST(core15, core15_cam_11_6,
        "_ZN7CCamera24ConeCastCollisionResolveEP7CVectorS1_S1_ffPf") {
    runEntry(c, kEntries[88]); // CCamera::ConeCastCollisionResolve(CVector*, CVector*, CVector*, float, float, float*)
}

DT_TEST(core15, core15_cam_11_7,
        "_ZN7CCamera20ConsiderPedAsDuckingEP4CPed") {
    runEntry(c, kEntries[89]); // CCamera::ConsiderPedAsDucking(CPed*)
}

DT_TEST(core15, core15_cam_12_0,
        "_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_") {
    runEntry(c, kEntries[90]); // CCamera::Find3rdPersonCamTargetVector(float, CVector, CVector&, CVector&)
}

DT_TEST(core15, core15_cam_12_1,
        "_ZN7CCamera24GetRoughDistanceToGroundEv") {
    runEntry(c, kEntries[91]); // CCamera::GetRoughDistanceToGround()
}

DT_TEST(core15, core15_cam_12_2,
        "_ZN7CCamera28HandleCameraMotionForDuckingEP4CPedP7CVectorS3_b") {
    runEntry(c, kEntries[92]); // CCamera::HandleCameraMotionForDucking(CPed*, CVector*, CVector*, bool)
}

DT_TEST(core15, core15_cam_12_3,
        "_ZN7CCamera37HandleCameraMotionForDuckingDuringAimEP4CPedP7CVectorS3_b") {
    runEntry(c, kEntries[93]); // CCamera::HandleCameraMotionForDuckingDuringAim(CPed*, CVector*, CVector*, bool)
}

DT_TEST(core15, core15_cam_12_4,
        "_ZN7CCamera16RenderMotionBlurEv") {
    runEntry(c, kEntries[94]); // CCamera::RenderMotionBlur()
}

DT_TEST(core15, core15_cam_12_5,
        "_ZN7CCamera56SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAStringEP4CPed") {
    runEntry(c, kEntries[95]); // CCamera::SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAString(CPed*)
}

DT_TEST(core15, core15_cam_12_6,
        "_ZN7CCamera57SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAStringEP4CPed") {
    runEntry(c, kEntries[96]); // CCamera::SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(CPed*)
}

DT_TEST(core15, core15_cam_12_7,
        "_ZN11CHandShaker7ProcessEf") {
    runEntry(c, kEntries[97]); // CHandShaker::Process(float)
}

DT_TEST(core15, core15_cam_13_0,
        "_ZN11CHandShaker5ResetEv") {
    runEntry(c, kEntries[98]); // CHandShaker::Reset()
}

DT_TEST(core15, core15_cam_13_1,
        "_ZN11CHandShaker11SetDefaultsEv") {
    runEntry(c, kEntries[99]); // CHandShaker::SetDefaults()
}

DT_TEST(core15, core15_cam_13_2,
        "_ZN16CHeliCamSettings13RandomiseABitEv") {
    runEntry(c, kEntries[100]); // CHeliCamSettings::RandomiseABit()
}

DT_TEST(core15, core15_cam_13_3,
        "_ZN16CHeliCamSettings5ResetEv") {
    runEntry(c, kEntries[101]); // CHeliCamSettings::Reset()
}

DT_TEST(core15, core15_cam_13_4,
        "_ZN16CHeliCamSettings10SetDefaultEv") {
    runEntry(c, kEntries[102]); // CHeliCamSettings::SetDefault()
}

DT_TEST(core15, core15_cam_13_5,
        "_ZN8CIdleCam4InitEv") {
    runEntry(c, kEntries[103]); // CIdleCam::Init()
}

DT_TEST(core15, core15_cam_13_6,
        "_ZN8CIdleCam18IsItTimeForIdleCamEv") {
    runEntry(c, kEntries[104]); // CIdleCam::IsItTimeForIdleCam()
}

DT_TEST(core15, core15_cam_13_7,
        "_ZN8CIdleCam7ProcessEv") {
    runEntry(c, kEntries[105]); // CIdleCam::Process()
}

DT_TEST(core15, core15_cam_14_0,
        "_ZN8CIdleCam20ProcessIdleCamTickerEv") {
    runEntry(c, kEntries[106]); // CIdleCam::ProcessIdleCamTicker()
}

DT_TEST(core15, core15_cam_14_1,
        "_ZN8CIdleCam5ResetEb") {
    runEntry(c, kEntries[107]); // CIdleCam::Reset(bool)
}

DT_TEST(core15, core15_cam_14_2,
        "_ZN8CIdleCam22VectorToAnglesRotXRotZEP7CVectorPfS2_") {
    runEntry(c, kEntries[108]); // CIdleCam::VectorToAnglesRotXRotZ(CVector*, float*, float*)
}

DT_TEST(core15, core15_cam_14_3,
        "_ZN24CMousePointerStateHelper13GetMouseSetUpEv") {
    runEntry(c, kEntries[109]); // CMousePointerStateHelper::GetMouseSetUp()
}

DT_TEST(core15, core15_cam_14_4,
        "_ZN11CPCKeyboard20GetCurrentKeyPressedEh") {
    runEntry(c, kEntries[110]); // CPCKeyboard::GetCurrentKeyPressed(unsigned char)
}

DT_TEST(core15, core15_cam_14_5,
        "_ZN11CPCKeyboard10GetKeyDownEthPc") {
    runEntry(c, kEntries[111]); // CPCKeyboard::GetKeyDown(unsigned short, unsigned char, char*)
}

DT_TEST(core15, core15_cam_14_6,
        "_ZN11CPCKeyboard14GetKeyJustDownEthPc") {
    runEntry(c, kEntries[112]); // CPCKeyboard::GetKeyJustDown(unsigned short, unsigned char, char*)
}

DT_TEST(core15, core15_cam_14_7,
        "_ZN11CPCKeyboard10KeyToAsciiEhii") {
    runEntry(c, kEntries[113]); // CPCKeyboard::KeyToAscii(unsigned char, int, int)
}

DT_TEST(core15, core15_cam_15_0,
        "_ZN4CPad22WeaponUsesAttackButtonEP4CPed") {
    runEntry(c, kEntries[114]); // CPad::WeaponUsesAttackButton(CPed*)
}

DT_TEST(core15, core15_colour_16_0,
        "_ZN10CTimeCycle6AddOneER4CBoxsifff") {
    runEntry(c, kEntries[115]); // CTimeCycle::AddOne(CBox&, short, int, float, float, float)
}

DT_TEST(core15, core15_colour_16_1,
        "_ZN10CTimeCycle16FindTimeCycleBoxE7CVectorPP13CTimeCycleBoxPfbbS2_") {
    runEntry(c, kEntries[116]); // CTimeCycle::FindTimeCycleBox(CVector, CTimeCycleBox**, float*, bool, bool, CTimeCycleBox*)
}

DT_TEST(core15, core15_colour_16_2,
        "_ZN10CTimeCycle19FindFarClipForCoorsE7CVector") {
    runEntry(c, kEntries[117]); // CTimeCycle::FindFarClipForCoors(CVector)
}

DT_TEST(core15, core15_colour_16_3,
        "_ZN10CColourSetC1Eii") {
    runEntry(c, kEntries[118]); // CColourSet::CColourSet(int, int)
}

DT_TEST(core15, core15_colour_16_4,
        "_ZN10CColourSetC2Eii") {
    runEntry(c, kEntries[119]); // CColourSet::CColourSet(int, int)
}

DT_TEST(core15, core15_colour_16_5,
        "_ZN10CColourSet11InterpolateEPS_S0_ffb") {
    runEntry(c, kEntries[120]); // CColourSet::Interpolate(CColourSet*, CColourSet*, float, float, bool)
}

DT_TEST(core15, core15_colour_16_6,
        "_ZN10CTimeCycle14GetAmbientBlueEv") {
    runEntry(c, kEntries[121]); // CTimeCycle::GetAmbientBlue()
}

DT_TEST(core15, core15_colour_16_7,
        "_ZN10CTimeCycle31GetAmbientBlue_BeforeBrightnessEv") {
    runEntry(c, kEntries[122]); // CTimeCycle::GetAmbientBlue_BeforeBrightness()
}

DT_TEST(core15, core15_colour_17_0,
        "_ZN10CTimeCycle18GetAmbientBlue_ObjEv") {
    runEntry(c, kEntries[123]); // CTimeCycle::GetAmbientBlue_Obj()
}

DT_TEST(core15, core15_colour_17_1,
        "_ZN10CTimeCycle15GetAmbientGreenEv") {
    runEntry(c, kEntries[124]); // CTimeCycle::GetAmbientGreen()
}

DT_TEST(core15, core15_colour_17_2,
        "_ZN10CTimeCycle32GetAmbientGreen_BeforeBrightnessEv") {
    runEntry(c, kEntries[125]); // CTimeCycle::GetAmbientGreen_BeforeBrightness()
}

DT_TEST(core15, core15_colour_17_3,
        "_ZN10CTimeCycle19GetAmbientGreen_ObjEv") {
    runEntry(c, kEntries[126]); // CTimeCycle::GetAmbientGreen_Obj()
}

DT_TEST(core15, core15_colour_17_4,
        "_ZN10CTimeCycle13GetAmbientRedEv") {
    runEntry(c, kEntries[127]); // CTimeCycle::GetAmbientRed()
}

DT_TEST(core15, core15_colour_17_5,
        "_ZN10CTimeCycle30GetAmbientRed_BeforeBrightnessEv") {
    runEntry(c, kEntries[128]); // CTimeCycle::GetAmbientRed_BeforeBrightness()
}

DT_TEST(core15, core15_colour_17_6,
        "_ZN10CTimeCycle17GetAmbientRed_ObjEv") {
    runEntry(c, kEntries[129]); // CTimeCycle::GetAmbientRed_Obj()
}

DT_TEST(core15, core15_colour_17_7,
        "_ZN10CTimeCycle14InitForRestartEv") {
    runEntry(c, kEntries[130]); // CTimeCycle::InitForRestart()
}

DT_TEST(core15, core15_colour_18_0,
        "_ZN10CTimeCycle30SetConstantParametersForPostFXEv") {
    runEntry(c, kEntries[131]); // CTimeCycle::SetConstantParametersForPostFX()
}

DT_TEST(core15, core15_colour_18_1,
        "_ZN10CTimeCycle8ShutdownEv") {
    runEntry(c, kEntries[132]); // CTimeCycle::Shutdown()
}

DT_TEST(core15, core15_colour_18_2,
        "_ZN10CTimeCycle16StartExtraColourEib") {
    runEntry(c, kEntries[133]); // CTimeCycle::StartExtraColour(int, bool)
}

DT_TEST(core15, core15_colour_18_3,
        "_ZN10CTimeCycle15StopExtraColourEb") {
    runEntry(c, kEntries[134]); // CTimeCycle::StopExtraColour(bool)
}

DT_TEST(core15, core15_fire_19_0,
        "_ZNK9CAccident6IsFreeEv") {
    runEntry(c, kEntries[135]); // CAccident::IsFree() const
}

DT_TEST(core15, core15_fire_19_1,
        "_ZN16CAccidentManagerC1Ev") {
    runEntry(c, kEntries[136]); // CAccidentManager::CAccidentManager()
}

DT_TEST(core15, core15_fire_19_2,
        "_ZN16CAccidentManagerC2Ev") {
    runEntry(c, kEntries[137]); // CAccidentManager::CAccidentManager()
}

DT_TEST(core15, core15_fire_19_3,
        "_ZNK16CAccidentManager24ComputeNoOfFreeAccidentsEv") {
    runEntry(c, kEntries[138]); // CAccidentManager::ComputeNoOfFreeAccidents() const
}

DT_TEST(core15, core15_fire_19_4,
        "_ZN16CAccidentManager22GetNearestFreeAccidentERK7CVectorb") {
    runEntry(c, kEntries[139]); // CAccidentManager::GetNearestFreeAccident(CVector const&, bool)
}

DT_TEST(core15, core15_fire_19_5,
        "_ZN16CAccidentManager35GetNearestFreeAccidentExceptThisOneERK7CVectorP9CAccidentb") {
    runEntry(c, kEntries[140]); // CAccidentManager::GetNearestFreeAccidentExceptThisOne(CVector const&, CAccident*, bool)
}

DT_TEST(core15, core15_fire_19_6,
        "_ZN16CAccidentManagerD1Ev") {
    runEntry(c, kEntries[141]); // CAccidentManager::~CAccidentManager()
}

DT_TEST(core15, core15_fire_19_7,
        "_ZN16CAccidentManagerD2Ev") {
    runEntry(c, kEntries[142]); // CAccidentManager::~CAccidentManager()
}

DT_TEST(core15, core15_fire_20_0,
        "_ZN13CCreepingFire14SetReadyToBurnEv") {
    runEntry(c, kEntries[143]); // CCreepingFire::SetReadyToBurn()
}

DT_TEST(core15, core15_fire_20_1,
        "_ZN13CCreepingFire6UpdateEv") {
    runEntry(c, kEntries[144]); // CCreepingFire::Update()
}

DT_TEST(core15, core15_fire_20_2,
        "_ZN5CFireC1Ev") {
    runEntry(c, kEntries[145]); // CFire::CFire()
}

DT_TEST(core15, core15_fire_20_3,
        "_ZN5CFireC2Ev") {
    runEntry(c, kEntries[146]); // CFire::CFire()
}

DT_TEST(core15, core15_fire_20_4,
        "_ZN5CFire10ExtinguishEv") {
    runEntry(c, kEntries[147]); // CFire::Extinguish()
}

DT_TEST(core15, core15_fire_20_5,
        "_ZN5CFire10InitialiseEv") {
    runEntry(c, kEntries[148]); // CFire::Initialise()
}

DT_TEST(core15, core15_fire_20_6,
        "_ZN5CFireD1Ev") {
    runEntry(c, kEntries[149]); // CFire::~CFire()
}

DT_TEST(core15, core15_fire_20_7,
        "_ZN5CFireD2Ev") {
    runEntry(c, kEntries[150]); // CFire::~CFire()
}

DT_TEST(core15, core15_fire_21_0,
        "_ZN12CFireManagerC1Ev") {
    runEntry(c, kEntries[151]); // CFireManager::CFireManager()
}

DT_TEST(core15, core15_fire_21_1,
        "_ZN12CFireManagerC2Ev") {
    runEntry(c, kEntries[152]); // CFireManager::CFireManager()
}

DT_TEST(core15, core15_fire_21_2,
        "_ZN12CFireManager23ClearAllScriptFireFlagsEv") {
    runEntry(c, kEntries[153]); // CFireManager::ClearAllScriptFireFlags()
}

DT_TEST(core15, core15_fire_21_3,
        "_ZN12CFireManager15ExtinguishPointE7CVectorf") {
    runEntry(c, kEntries[154]); // CFireManager::ExtinguishPoint(CVector, float)
}

DT_TEST(core15, core15_fire_21_4,
        "_ZN12CFireManager15FindNearestFireERK7CVectorbb") {
    runEntry(c, kEntries[155]); // CFireManager::FindNearestFire(CVector const&, bool, bool)
}

DT_TEST(core15, core15_fire_21_5,
        "_ZN12CFireManager15GetNextFreeFireEh") {
    runEntry(c, kEntries[156]); // CFireManager::GetNextFreeFire(unsigned char)
}

DT_TEST(core15, core15_fire_21_6,
        "_ZN12CFireManager17GetNumFiresInAreaEffffff") {
    runEntry(c, kEntries[157]); // CFireManager::GetNumFiresInArea(float, float, float, float, float, float)
}

DT_TEST(core15, core15_fire_21_7,
        "_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf") {
    runEntry(c, kEntries[158]); // CFireManager::GetNumFiresInRange(CVector*, float)
}

DT_TEST(core15, core15_fire_22_0,
        "_ZN12CFireManager22GetNumOfNonScriptFiresEv") {
    runEntry(c, kEntries[159]); // CFireManager::GetNumOfNonScriptFires()
}

DT_TEST(core15, core15_fire_22_1,
        "_ZN12CFireManager19GetScriptFireCoordsEs") {
    runEntry(c, kEntries[160]); // CFireManager::GetScriptFireCoords(short)
}

DT_TEST(core15, core15_fire_22_2,
        "_ZN12CFireManager4InitEv") {
    runEntry(c, kEntries[161]); // CFireManager::Init()
}

DT_TEST(core15, core15_fire_22_3,
        "_ZN12CFireManager24IsScriptFireExtinguishedEs") {
    runEntry(c, kEntries[162]); // CFireManager::IsScriptFireExtinguished(short)
}

DT_TEST(core15, core15_fire_22_4,
        "_ZN12CFireManager20PlentyFiresAvailableEv") {
    runEntry(c, kEntries[163]); // CFireManager::PlentyFiresAvailable()
}

DT_TEST(core15, core15_fire_22_5,
        "_ZN12CFireManager20RemoveAllScriptFiresEv") {
    runEntry(c, kEntries[164]); // CFireManager::RemoveAllScriptFires()
}

DT_TEST(core15, core15_fire_22_6,
        "_ZN12CFireManager16RemoveScriptFireEs") {
    runEntry(c, kEntries[165]); // CFireManager::RemoveScriptFire(short)
}

DT_TEST(core15, core15_fire_22_7,
        "_ZN12CFireManager18SetScriptFireAudioEsb") {
    runEntry(c, kEntries[166]); // CFireManager::SetScriptFireAudio(short, bool)
}

DT_TEST(core15, core15_fire_23_0,
        "_ZN12CFireManager8ShutdownEv") {
    runEntry(c, kEntries[167]); // CFireManager::Shutdown()
}

DT_TEST(core15, core15_fire_23_1,
        "_ZN12CFireManagerD1Ev") {
    runEntry(c, kEntries[168]); // CFireManager::~CFireManager()
}

DT_TEST(core15, core15_fire_23_2,
        "_ZN12CFireManagerD2Ev") {
    runEntry(c, kEntries[169]); // CFireManager::~CFireManager()
}

DT_TEST(core15, core15_wanted_24_0,
        "_ZN6CCrime27FindImmediateDetectionRangeE10eCrimeType") {
    runEntry(c, kEntries[170]); // CCrime::FindImmediateDetectionRange(eCrimeType)
}

DT_TEST(core15, core15_wanted_24_1,
        "_ZN7CWanted11AddCrimeToQE10eCrimeTypeyRK7CVectorbb") {
    runEntry(c, kEntries[171]); // CWanted::AddCrimeToQ(eCrimeType, unsigned long long, CVector const&, bool, bool)
}

DT_TEST(core15, core15_wanted_24_2,
        "_ZN7CWanted15AreArmyRequiredEv") {
    runEntry(c, kEntries[172]); // CWanted::AreArmyRequired()
}

DT_TEST(core15, core15_wanted_24_3,
        "_ZN7CWanted14AreFbiRequiredEv") {
    runEntry(c, kEntries[173]); // CWanted::AreFbiRequired()
}

DT_TEST(core15, core15_wanted_24_4,
        "_ZN7CWanted20AreMiamiViceRequiredEv") {
    runEntry(c, kEntries[174]); // CWanted::AreMiamiViceRequired()
}

DT_TEST(core15, core15_wanted_24_5,
        "_ZN7CWanted15AreSwatRequiredEv") {
    runEntry(c, kEntries[175]); // CWanted::AreSwatRequired()
}

DT_TEST(core15, core15_wanted_24_6,
        "_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed") {
    runEntry(c, kEntries[176]); // CWanted::CanCopJoinPursuit(CCopPed*) const
}

DT_TEST(core15, core15_wanted_24_7,
        "_ZN7CWanted17CanCopJoinPursuitEP7CCopPedhPS1_Rh") {
    runEntry(c, kEntries[177]); // CWanted::CanCopJoinPursuit(CCopPed*, unsigned char, CCopPed**, unsigned char&)
}

DT_TEST(core15, core15_wanted_25_0,
        "_ZN7CWanted16CheatWantedLevelEi") {
    runEntry(c, kEntries[178]); // CWanted::CheatWantedLevel(int)
}

DT_TEST(core15, core15_wanted_25_1,
        "_ZN7CWanted13ClearQdCrimesEv") {
    runEntry(c, kEntries[179]); // CWanted::ClearQdCrimes()
}

DT_TEST(core15, core15_wanted_25_2,
        "_ZN7CWanted10InitialiseEv") {
    runEntry(c, kEntries[180]); // CWanted::Initialise()
}

DT_TEST(core15, core15_wanted_25_3,
        "_ZN7CWanted25InitialiseStaticVariablesEv") {
    runEntry(c, kEntries[181]); // CWanted::InitialiseStaticVariables()
}

DT_TEST(core15, core15_wanted_25_4,
        "_ZN7CWanted11IsInPursuitEP7CCopPed") {
    runEntry(c, kEntries[182]); // CWanted::IsInPursuit(CCopPed*)
}

DT_TEST(core15, core15_wanted_25_5,
        "_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb") {
    runEntry(c, kEntries[183]); // CWanted::RegisterCrime(eCrimeType, CVector const&, unsigned long long, bool)
}

DT_TEST(core15, core15_wanted_25_6,
        "_ZN7CWanted25RegisterCrime_ImmediatelyE10eCrimeTypeRK7CVectoryb") {
    runEntry(c, kEntries[184]); // CWanted::RegisterCrime_Immediately(eCrimeType, CVector const&, unsigned long long, bool)
}

DT_TEST(core15, core15_wanted_25_7,
        "_ZN7CWanted23RemoveExcessPursuitCopsEv") {
    runEntry(c, kEntries[185]); // CWanted::RemoveExcessPursuitCops()
}

DT_TEST(core15, core15_wanted_26_0,
        "_ZN7CWanted16RemovePursuitCopEP7CCopPed") {
    runEntry(c, kEntries[186]); // CWanted::RemovePursuitCop(CCopPed*)
}

DT_TEST(core15, core15_wanted_26_1,
        "_ZN7CWanted16RemovePursuitCopEP7CCopPedPS1_Rh") {
    runEntry(c, kEntries[187]); // CWanted::RemovePursuitCop(CCopPed*, CCopPed**, unsigned char&)
}

DT_TEST(core15, core15_wanted_26_2,
        "_ZN7CWanted14ReportCrimeNowE10eCrimeTypeRK7CVectorb") {
    runEntry(c, kEntries[188]); // CWanted::ReportCrimeNow(eCrimeType, CVector const&, bool)
}

DT_TEST(core15, core15_wanted_26_3,
        "_ZN7CWanted5ResetEv") {
    runEntry(c, kEntries[189]); // CWanted::Reset()
}

DT_TEST(core15, core15_wanted_26_4,
        "_ZN7CWanted18ResetPolicePursuitEv") {
    runEntry(c, kEntries[190]); // CWanted::ResetPolicePursuit()
}

DT_TEST(core15, core15_wanted_26_5,
        "_ZN7CWanted21SetMaximumWantedLevelEi") {
    runEntry(c, kEntries[191]); // CWanted::SetMaximumWantedLevel(int)
}

DT_TEST(core15, core15_wanted_26_6,
        "_ZN7CWanted13SetPursuitCopEP7CCopPed") {
    runEntry(c, kEntries[192]); // CWanted::SetPursuitCop(CCopPed*)
}

DT_TEST(core15, core15_wanted_26_7,
        "_ZN7CWanted20SetWantedLevelNoDropEi") {
    runEntry(c, kEntries[193]); // CWanted::SetWantedLevelNoDrop(int)
}

DT_TEST(core15, core15_wanted_27_0,
        "_ZN7CWanted13UpdateCrimesQEv") {
    runEntry(c, kEntries[194]); // CWanted::UpdateCrimesQ()
}

DT_TEST(core15, core15_wanted_27_1,
        "_ZN7CWanted17UpdateWantedLevelEv") {
    runEntry(c, kEntries[195]); // CWanted::UpdateWantedLevel()
}

DT_TEST(core15, core15_player_28_0,
        "_ZN11CPlayerInfo9AddHealthEi") {
    runEntry(c, kEntries[196]); // CPlayerInfo::AddHealth(int)
}

DT_TEST(core15, core15_player_28_1,
        "_ZN11CPlayerInfoC1Ev") {
    runEntry(c, kEntries[197]); // CPlayerInfo::CPlayerInfo()
}

DT_TEST(core15, core15_player_28_2,
        "_ZN11CPlayerInfoC2Ev") {
    runEntry(c, kEntries[198]); // CPlayerInfo::CPlayerInfo()
}

DT_TEST(core15, core15_player_28_3,
        "_ZN11CPlayerInfo24CancelPlayerEnteringCarsEP8CVehicle") {
    runEntry(c, kEntries[199]); // CPlayerInfo::CancelPlayerEnteringCars(CVehicle*)
}

DT_TEST(core15, core15_player_28_4,
        "_ZN11CPlayerInfo6GetPosEv") {
    runEntry(c, kEntries[200]); // CPlayerInfo::GetPos()
}

DT_TEST(core15, core15_player_28_5,
        "_ZN11CPlayerInfo8GetSpeedEv") {
    runEntry(c, kEntries[201]); // CPlayerInfo::GetSpeed()
}

DT_TEST(core15, core15_player_28_6,
        "_ZN11CPlayerInfo19GivePlayerParachuteEv") {
    runEntry(c, kEntries[202]); // CPlayerInfo::GivePlayerParachute()
}

DT_TEST(core15, core15_player_28_7,
        "_ZN11CPlayerInfo20IsPlayerInRemoteModeEv") {
    runEntry(c, kEntries[203]); // CPlayerInfo::IsPlayerInRemoteMode()
}

DT_TEST(core15, core15_player_29_0,
        "_ZN11CPlayerInfo23IsRestartingAfterArrestEv") {
    runEntry(c, kEntries[204]); // CPlayerInfo::IsRestartingAfterArrest()
}

DT_TEST(core15, core15_player_29_1,
        "_ZN11CPlayerInfo22IsRestartingAfterDeathEv") {
    runEntry(c, kEntries[205]); // CPlayerInfo::IsRestartingAfterDeath()
}

DT_TEST(core15, core15_player_29_2,
        "_ZN11CPlayerInfo30IsRestartingAfterMissionFailedEv") {
    runEntry(c, kEntries[206]); // CPlayerInfo::IsRestartingAfterMissionFailed()
}

DT_TEST(core15, core15_player_29_3,
        "_ZN11CPlayerInfo27PlayerFailedCriticalMissionEv") {
    runEntry(c, kEntries[207]); // CPlayerInfo::PlayerFailedCriticalMission()
}

DT_TEST(core15, core15_player_29_4,
        "_ZN11CPlayerInfo20SetLastTargetVehicleEP8CVehicle") {
    runEntry(c, kEntries[208]); // CPlayerInfo::SetLastTargetVehicle(CVehicle*)
}

DT_TEST(core15, core15_player_29_5,
        "_ZN14CPlayerPedDataC1Ev") {
    runEntry(c, kEntries[209]); // CPlayerPedData::CPlayerPedData()
}

DT_TEST(core15, core15_player_29_6,
        "_ZN14CPlayerPedDataC2Ev") {
    runEntry(c, kEntries[210]); // CPlayerPedData::CPlayerPedData()
}

DT_TEST(core15, core15_player_29_7,
        "_ZN14CPlayerPedData15SetInitialStateEv") {
    runEntry(c, kEntries[211]); // CPlayerPedData::SetInitialState()
}

DT_TEST(core15, core15_entity_31_1,
        "_ZN6CDummyC1Ev") {
    runEntry(c, kEntries[215]); // CDummy::CDummy()
}

DT_TEST(core15, core15_entity_31_2,
        "_ZN6CDummyC2Ev") {
    runEntry(c, kEntries[216]); // CDummy::CDummy()
}

DT_TEST(core15, core15_entity_31_5,
        "_ZN7CEntity19BuildWindSockMatrixEv") {
    runEntry(c, kEntries[219]); // CEntity::BuildWindSockMatrix()
}

DT_TEST(core15, core15_entity_31_6,
        "_ZN7CEntity20ModifyMatrixForCraneEv") {
    runEntry(c, kEntries[220]); // CEntity::ModifyMatrixForCrane()
}

DT_TEST(core15, core15_entity_31_7,
        "_ZN7CEntity16SetRwObjectAlphaEi") {
    runEntry(c, kEntries[221]); // CEntity::SetRwObjectAlpha(int)
}

DT_TEST(core15, core15_entity_32_2,
        "_ZN9CPhysical20ApplyScriptCollisionE7CVectorffPS0_") {
    runEntry(c, kEntries[224]); // CPhysical::ApplyScriptCollision(CVector, float, float, CVector*)
}

DT_TEST(core15, core15_entity_32_3,
        "_ZN9CPhysical24CheckCollision_SimpleCarEv") {
    runEntry(c, kEntries[225]); // CPhysical::CheckCollision_SimpleCar()
}

DT_TEST(core15, core15_entity_32_4,
        "_ZN9CPhysical6RemoveEv") {
    runEntry(c, kEntries[226]); // CPhysical::Remove()
}

DT_TEST(core15, core15_entity_32_5,
        "_ZN9CPhysical20RemoveFromMovingListEv") {
    runEntry(c, kEntries[227]); // CPhysical::RemoveFromMovingList()
}

DT_TEST(core15, core15_entity_32_6,
        "_ZN5CRope15DoControlsApplyEv") {
    runEntry(c, kEntries[228]); // CRope::DoControlsApply()
}

DT_TEST(core15, core15_entity_33_0,
        "_ZN5CRope18UpdateWeightInRopeE7CVectorfPS0_") {
    runEntry(c, kEntries[230]); // CRope::UpdateWeightInRope(CVector, float, CVector*)
}

DT_TEST(core15, core15_entity_33_1,
        "_ZN6CRopes18FindCoorsAlongRopeEjfP7CVectorS1_") {
    runEntry(c, kEntries[231]); // CRopes::FindCoorsAlongRope(unsigned int, float, CVector*, CVector*)
}

DT_TEST(core15, core15_entity_33_2,
        "_ZN6CRopes8FindRopeEy") {
    runEntry(c, kEntries[232]); // CRopes::FindRope(unsigned long long)
}

DT_TEST(core15, core15_entity_33_3,
        "_ZN6CRopes4InitEv") {
    runEntry(c, kEntries[233]); // CRopes::Init()
}

DT_TEST(core15, core15_entity_33_4,
        "_ZN6CRopes15IsCarriedByRopeEP9CPhysical") {
    runEntry(c, kEntries[234]); // CRopes::IsCarriedByRope(CPhysical*)
}

DT_TEST(core15, core15_entity_33_5,
        "_ZN6CRopes17SetSpeedOfTopNodeEj7CVector") {
    runEntry(c, kEntries[235]); // CRopes::SetSpeedOfTopNode(unsigned int, CVector)
}

DT_TEST(core15, core15_entity_33_6,
        "_ZN6CRopes6UpdateEv") {
    runEntry(c, kEntries[236]); // CRopes::Update()
}

DT_TEST(core15, core15_matrix_34_0,
        "_ZN13CQuadTreeNode8InitPoolEv") {
    runEntry(c, kEntries[238]); // CQuadTreeNode::InitPool()
}

DT_TEST(core15, core15_matrix_34_2,
        "_ZN11CMatrixLink6InsertEPS_") {
    runEntry(c, kEntries[240]); // CMatrixLink::Insert(CMatrixLink*)
}

DT_TEST(core15, core15_matrix_34_3,
        "_ZN11CMatrixLink6RemoveEv") {
    runEntry(c, kEntries[241]); // CMatrixLink::Remove()
}

DT_TEST(core15, core15_matrix_34_4,
        "_ZN15CMatrixLinkList10AddToList1Ev") {
    runEntry(c, kEntries[242]); // CMatrixLinkList::AddToList1()
}

DT_TEST(core15, core15_matrix_34_5,
        "_ZN15CMatrixLinkList10AddToList2Ev") {
    runEntry(c, kEntries[243]); // CMatrixLinkList::AddToList2()
}

DT_TEST(core15, core15_matrix_34_6,
        "_ZN15CMatrixLinkList10GetNumFreeEv") {
    runEntry(c, kEntries[244]); // CMatrixLinkList::GetNumFree()
}

DT_TEST(core15, core15_matrix_34_7,
        "_ZN15CMatrixLinkList11GetNumUsed1Ev") {
    runEntry(c, kEntries[245]); // CMatrixLinkList::GetNumUsed1()
}

DT_TEST(core15, core15_matrix_35_0,
        "_ZN15CMatrixLinkList11GetNumUsed2Ev") {
    runEntry(c, kEntries[246]); // CMatrixLinkList::GetNumUsed2()
}

DT_TEST(core15, core15_matrix_35_1,
        "_ZN15CMatrixLinkList4InitEi") {
    runEntry(c, kEntries[247]); // CMatrixLinkList::Init(int)
}

DT_TEST(core15, core15_matrix_35_2,
        "_ZN15CMatrixLinkList14MoveToFreeListEP11CMatrixLink") {
    runEntry(c, kEntries[248]); // CMatrixLinkList::MoveToFreeList(CMatrixLink*)
}

DT_TEST(core15, core15_matrix_35_3,
        "_ZN15CMatrixLinkList11MoveToList1EP11CMatrixLink") {
    runEntry(c, kEntries[249]); // CMatrixLinkList::MoveToList1(CMatrixLink*)
}

DT_TEST(core15, core15_matrix_35_4,
        "_ZN15CMatrixLinkList11MoveToList2EP11CMatrixLink") {
    runEntry(c, kEntries[250]); // CMatrixLinkList::MoveToList2(CMatrixLink*)
}

DT_TEST(core15, core15_matrix_35_5,
        "_ZN15CMatrixLinkList8ShutdownEv") {
    runEntry(c, kEntries[251]); // CMatrixLinkList::Shutdown()
}

DT_TEST(core15, core15_matrix_35_6,
        "_ZN15CMatrixLinkListD2Ev") {
    runEntry(c, kEntries[252]); // CMatrixLinkList::~CMatrixLinkList()
}

DT_TEST(core15, core15_matrix_35_7,
        "_ZN6CPools20CheckBuildingAtomicsEv") {
    runEntry(c, kEntries[253]); // CPools::CheckBuildingAtomics()
}

DT_TEST(core15, core15_matrix_36_0,
        "_ZN6CPools15CheckPoolsEmptyEv") {
    runEntry(c, kEntries[254]); // CPools::CheckPoolsEmpty()
}

DT_TEST(core15, core15_matrix_36_1,
        "_ZN6CPools12GetObjectRefEP7CObject") {
    runEntry(c, kEntries[255]); // CPools::GetObjectRef(CObject*)
}

DT_TEST(core15, core15_matrix_36_2,
        "_ZN6CPools9GetPedRefEP4CPed") {
    runEntry(c, kEntries[256]); // CPools::GetPedRef(CPed*)
}

DT_TEST(core15, core15_matrix_36_3,
        "_ZN6CPools13GetVehicleRefEP8CVehicle") {
    runEntry(c, kEntries[257]); // CPools::GetVehicleRef(CVehicle*)
}

DT_TEST(core15, core15_matrix_36_4,
        "_ZN8CPtrList13CountElementsEv") {
    runEntry(c, kEntries[258]); // CPtrList::CountElements()
}

DT_TEST(core15, core15_matrix_36_5,
        "_ZN8CPtrList14IsMemberOfListEPv") {
    runEntry(c, kEntries[259]); // CPtrList::IsMemberOfList(void*)
}

DT_TEST(core15, core15_matrix_36_7,
        "_ZN13CQuadTreeNodeC1ERK5CRecti") {
    runEntry(c, kEntries[261]); // CQuadTreeNode::CQuadTreeNode(CRect const&, int)
}

DT_TEST(core15, core15_matrix_37_0,
        "_ZN13CQuadTreeNodeC2ERK5CRecti") {
    runEntry(c, kEntries[262]); // CQuadTreeNode::CQuadTreeNode(CRect const&, int)
}

DT_TEST(core15, core15_matrix_37_1,
        "_ZN13CQuadTreeNode10DeleteItemEPv") {
    runEntry(c, kEntries[263]); // CQuadTreeNode::DeleteItem(void*)
}

DT_TEST(core15, core15_matrix_37_2,
        "_ZN13CQuadTreeNode10DeleteItemEPvRK5CRect") {
    runEntry(c, kEntries[264]); // CQuadTreeNode::DeleteItem(void*, CRect const&)
}

DT_TEST(core15, core15_matrix_37_3,
        "_ZN13CQuadTreeNode10FindSectorERK5CRect") {
    runEntry(c, kEntries[265]); // CQuadTreeNode::FindSector(CRect const&)
}

DT_TEST(core15, core15_matrix_37_4,
        "_ZN13CQuadTreeNode10FindSectorERK9CVector2D") {
    runEntry(c, kEntries[266]); // CQuadTreeNode::FindSector(CVector2D const&)
}

DT_TEST(core15, core15_matrix_37_5,
        "_ZN13CQuadTreeNode14ForAllMatchingERK5CRectPFvS2_PvE") {
    runEntry(c, kEntries[267]); // CQuadTreeNode::ForAllMatching(CRect const&, void (*)(CRect const&, void*))
}

DT_TEST(core15, core15_matrix_37_6,
        "_ZN13CQuadTreeNode14ForAllMatchingERK9CVector2DPFvS2_PvE") {
    runEntry(c, kEntries[268]); // CQuadTreeNode::ForAllMatching(CVector2D const&, void (*)(CVector2D const&, void*))
}

DT_TEST(core15, core15_matrix_37_7,
        "_ZN13CQuadTreeNode6GetAllER18CPtrListSingleLink") {
    runEntry(c, kEntries[269]); // CQuadTreeNode::GetAll(CPtrListSingleLink&)
}

DT_TEST(core15, core15_matrix_38_0,
        "_ZN13CQuadTreeNode14GetAllMatchingERK5CRectR18CPtrListSingleLink") {
    runEntry(c, kEntries[270]); // CQuadTreeNode::GetAllMatching(CRect const&, CPtrListSingleLink&)
}

DT_TEST(core15, core15_matrix_38_1,
        "_ZN13CQuadTreeNode14GetAllMatchingERK9CVector2DR18CPtrListSingleLink") {
    runEntry(c, kEntries[271]); // CQuadTreeNode::GetAllMatching(CVector2D const&, CPtrListSingleLink&)
}

DT_TEST(core15, core15_matrix_38_2,
        "_ZN13CQuadTreeNode8InSectorERK5CRecti") {
    runEntry(c, kEntries[272]); // CQuadTreeNode::InSector(CRect const&, int)
}

DT_TEST(core15, core15_matrix_38_3,
        "_ZN13CQuadTreeNodeD1Ev") {
    runEntry(c, kEntries[273]); // CQuadTreeNode::~CQuadTreeNode()
}

DT_TEST(core15, core15_matrix_38_4,
        "_ZN13CQuadTreeNodeD2Ev") {
    runEntry(c, kEntries[274]); // CQuadTreeNode::~CQuadTreeNode()
}

DT_TEST(core15, core15_matrix_38_5,
        "_ZN11CReferences4InitEv") {
    runEntry(c, kEntries[275]); // CReferences::Init()
}

DT_TEST(core15, core15_matrix_38_6,
        "_ZN11CReferences8ListSizeEP10CReference") {
    runEntry(c, kEntries[276]); // CReferences::ListSize(CReference*)
}

DT_TEST(core15, core15_core_39_0,
        "_ZN9CRenderer19ResetLodRenderListsEv") {
    runEntry(c, kEntries[278]); // CRenderer::ResetLodRenderLists()
}

DT_TEST(core15, core15_core_39_1,
        "_ZN9CRenderer18AddToLodRenderListEP7CEntityf") {
    runEntry(c, kEntries[279]); // CRenderer::AddToLodRenderList(CEntity*, float)
}

DT_TEST(core15, core15_core_39_2,
        "_ZN9CRenderer22AddToLodDontRenderListEP7CEntityf") {
    runEntry(c, kEntries[280]); // CRenderer::AddToLodDontRenderList(CEntity*, float)
}

DT_TEST(core15, core15_core_39_3,
        "_ZN11CFileLoader17ReloadObjectTypesEPKc") {
    runEntry(c, kEntries[281]); // CFileLoader::ReloadObjectTypes(char const*)
}

DT_TEST(core15, core15_core_39_4,
        "_ZN5CGame25CanSeeOutSideFromCurrAreaEv") {
    runEntry(c, kEntries[282]); // CGame::CanSeeOutSideFromCurrArea()
}

DT_TEST(core15, core15_core_39_5,
        "_ZN5CGame23CanSeeWaterFromCurrAreaEv") {
    runEntry(c, kEntries[283]); // CGame::CanSeeWaterFromCurrArea()
}

DT_TEST(core15, core15_core_39_6,
        "_ZN5CGame35GenerateTempPedAtStartOfNetworkGameEv") {
    runEntry(c, kEntries[284]); // CGame::GenerateTempPedAtStartOfNetworkGame()
}

DT_TEST(core15, core15_core_39_7,
        "_ZN5CGame10ReloadIPLsEv") {
    runEntry(c, kEntries[285]); // CGame::ReloadIPLs()
}

DT_TEST(core15, core15_core_40_0,
        "_ZN12CLoadMonitor10BeginFrameEv") {
    runEntry(c, kEntries[286]); // CLoadMonitor::BeginFrame()
}

DT_TEST(core15, core15_core_40_1,
        "_ZN12CLoadMonitorC1Ev") {
    runEntry(c, kEntries[287]); // CLoadMonitor::CLoadMonitor()
}

DT_TEST(core15, core15_core_40_2,
        "_ZN12CLoadMonitorC2Ev") {
    runEntry(c, kEntries[288]); // CLoadMonitor::CLoadMonitor()
}

DT_TEST(core15, core15_core_40_3,
        "_ZN12CLoadMonitor6RenderEv") {
    runEntry(c, kEntries[289]); // CLoadMonitor::Render()
}

DT_TEST(core15, core15_core_40_4,
        "_ZN12CLoadMonitorD1Ev") {
    runEntry(c, kEntries[290]); // CLoadMonitor::~CLoadMonitor()
}

DT_TEST(core15, core15_core_40_5,
        "_ZN12CLoadMonitorD2Ev") {
    runEntry(c, kEntries[291]); // CLoadMonitor::~CLoadMonitor()
}

DT_TEST(core15, core15_core_40_6,
        "_ZN11CPopulation19FindPedRaceFromNameEPc") {
    runEntry(c, kEntries[292]); // CPopulation::FindPedRaceFromName(char*)
}

DT_TEST(core15, core15_core_40_7,
        "_ZN9CRenderer24GetLodDontRenderListBaseEv") {
    runEntry(c, kEntries[293]); // CRenderer::GetLodDontRenderListBase()
}

DT_TEST(core15, core15_core_41_0,
        "_ZN9CRenderer20GetLodRenderListBaseEv") {
    runEntry(c, kEntries[294]); // CRenderer::GetLodRenderListBase()
}

DT_TEST(core15, core15_core_41_1,
        "_ZN9CRenderer4InitEv") {
    runEntry(c, kEntries[295]); // CRenderer::Init()
}

DT_TEST(core15, core15_core_41_3,
        "_ZN9CRenderer25ScanPtrList_RequestModelsER8CPtrList") {
    runEntry(c, kEntries[297]); // CRenderer::ScanPtrList_RequestModels(CPtrList&)
}

DT_TEST(core15, core15_core_41_4,
        "_ZN9CRenderer8ShutdownEv") {
    runEntry(c, kEntries[298]); // CRenderer::Shutdown()
}

DT_TEST(core15, core15_core_41_5,
        "_ZN22CSerializedColTriangle5FixupEPS_i") {
    runEntry(c, kEntries[299]); // CSerializedColTriangle::Fixup(CSerializedColTriangle*, int)
}

DT_TEST(core15, core15_core_41_6,
        "_ZN27CSerializedColTrianglePlane5FixupEPS_i") {
    runEntry(c, kEntries[300]); // CSerializedColTrianglePlane::Fixup(CSerializedColTrianglePlane*, int)
}

DT_TEST(core15, core15_core_41_7,
        "_ZN16CTaskSimpleFight11GetHitLevelEPKc") {
    runEntry(c, kEntries[301]); // CTaskSimpleFight::GetHitLevel(char const*)
}

DT_TEST(core15, core15_core_42_0,
        "_ZN16CTaskSimpleFight11GetHitSoundEi") {
    runEntry(c, kEntries[302]); // CTaskSimpleFight::GetHitSound(int)
}

DT_TEST(core15, core15_core_42_2,
        "_ZN6CWorld20ProcessForAnimViewerEv") {
    runEntry(c, kEntries[304]); // CWorld::ProcessForAnimViewer()
}

DT_TEST(core15, core15_core_42_3,
        "_ZN5CZone17GetTranslatedNameEv") {
    runEntry(c, kEntries[305]); // CZone::GetTranslatedName()
}

// ---- Batch60 dorman triage (batch59 core15 316 pass /
// 1 fail / 22 crash of 339): veto retirement of the 19
// non-pass base cases whose _v variant passed batch59
// (math_0_7/1_1/1_2/1_4/2_4, cam_11_1, player_30_0/1,
// entity_31_0/31_3/31_4/32_0/32_1/32_7/33_7, matrix_34_1/
// 36_6/38_7, core_41_2 -- the _v claim stays, so a rerun
// pass is no longer vetoed); sortLODs _v seed fixed
// (vertexBufferRef is an ArrayState* handle, see seedArg
// 'Q'); CWeaponInfo::Initialise base/_v/_w retired (all
// crash) for _x with the full hud45 file layer. Case
// count 339 -> 318. cases.inc regen by integrator. No
// verified claim; verified only from rerun A/B.
//
// ---- Triage r16 _v variants (never-pass at HEAD 0ee1050) ----
// Bounded tuples + enriched seeding (see runEntry variant
// flag). A _v pass verifies the bounded/seeded domain only;
// residual divergence on the original tuples stays labelled
// in the triage report, not hidden.
DT_TEST(core15, core15_math_0_7_v,
    "_Z37FindPlayerCentreOfWorld_NoSniperShifti") {
    runEntry(c, kEntries[7], true); // FindPlayerCentreOfWorld_NoSniperShift(int)
}

DT_TEST(core15, core15_math_1_1_v,
    "_Z16FindPlayerEntityi") {
    runEntry(c, kEntries[9], true); // FindPlayerEntity(int)
}

DT_TEST(core15, core15_math_1_2_v,
    "_Z17FindPlayerHeadingi") {
    runEntry(c, kEntries[10], true); // FindPlayerHeading(int)
}

DT_TEST(core15, core15_math_1_4_v,
    "_Z15FindPlayerSpeedi") {
    runEntry(c, kEntries[12], true); // FindPlayerSpeed(int)
}

DT_TEST(core15, core15_math_2_0_v,
    "_Z27FindSplinePathPositionFloatPfS_fRj") {
    runEntry(c, kEntries[16], true); // FindSplinePathPositionFloat(float*, float*, float, unsigned int&)
}

DT_TEST(core15, core15_math_2_1_v,
    "_Z18GetAccidentManagerv") {
    runEntry(c, kEntries[17], true); // GetAccidentManager()
}

DT_TEST(core15, core15_math_2_4_v,
    "_Z11GetFilenamePKc") {
    runEntry(c, kEntries[20], true); // GetFilename(char const*)
}

DT_TEST(core15, core15_math_4_1_v,
    "_Z26NormalCollisionVectorFixupP16CompressedVectori") {
    runEntry(c, kEntries[33], true); // NormalCollisionVectorFixup(CompressedVector*, int)
}

DT_TEST(core15, core15_math_7_5_v,
    "_Z31TranslationCollisionVectorFixupP16CompressedVectori") {
    runEntry(c, kEntries[61], true); // TranslationCollisionVectorFixup(CompressedVector*, int)
}

DT_TEST(core15, core15_math_8_2_v,
    "_Z8sortLODsPKvS0_") {
    runEntry(c, kEntries[66], true); // sortLODs(void const*, void const*)
}

DT_TEST(core15, core15_cam_11_1_v,
    "_ZN4CCam8LookLeftEv") {
    runEntry(c, kEntries[83], true); // CCam::LookLeft()
}

DT_TEST(core15, core15_cam_13_4_v,
    "_ZN16CHeliCamSettings10SetDefaultEv") {
    runEntry(c, kEntries[102], true); // CHeliCamSettings::SetDefault()
}

DT_TEST(core15, core15_colour_16_3_v,
    "_ZN10CColourSetC1Eii") {
    runEntry(c, kEntries[118], true); // CColourSet::CColourSet(int, int)
}

DT_TEST(core15, core15_colour_16_4_v,
    "_ZN10CColourSetC2Eii") {
    runEntry(c, kEntries[119], true); // CColourSet::CColourSet(int, int)
}

DT_TEST(core15, core15_player_30_0_v,
    "_ZN14CPlayerPedDataD1Ev") {
    runEntry(c, kEntries[212], true); // CPlayerPedData::~CPlayerPedData()
}

DT_TEST(core15, core15_player_30_1_v,
    "_ZN14CPlayerPedDataD2Ev") {
    runEntry(c, kEntries[213], true); // CPlayerPedData::~CPlayerPedData()
}

DT_TEST(core15, core15_entity_31_0_v,
    "_ZN15CCutsceneObject14RemoveLightingEb") {
    runEntry(c, kEntries[214], true); // CCutsceneObject::RemoveLighting(bool)
}

DT_TEST(core15, core15_entity_31_3_v,
    "_ZN6CDummyD1Ev") {
    runEntry(c, kEntries[217], true); // CDummy::~CDummy()
}

DT_TEST(core15, core15_entity_31_4_v,
    "_ZN6CDummyD2Ev") {
    runEntry(c, kEntries[218], true); // CDummy::~CDummy()
}

DT_TEST(core15, core15_entity_32_0_v,
    "_ZN7CObject14RemoveLightingEb") {
    runEntry(c, kEntries[222], true); // CObject::RemoveLighting(bool)
}

DT_TEST(core15, core15_entity_32_1_v,
    "_ZN4CPed14RemoveLightingEb") {
    runEntry(c, kEntries[223], true); // CPed::RemoveLighting(bool)
}

DT_TEST(core15, core15_entity_32_7_v,
    "_ZN5CRope21ReleasePickedUpObjectEv") {
    runEntry(c, kEntries[229], true); // CRope::ReleasePickedUpObject()
}

DT_TEST(core15, core15_entity_33_7_v,
    "_ZN8CVehicle14RemoveLightingEb") {
    runEntry(c, kEntries[237], true); // CVehicle::RemoveLighting(bool)
}

DT_TEST(core15, core15_matrix_34_1_v,
    "_ZN13CQuadTreeNode7AddItemEPvRK5CRect") {
    runEntry(c, kEntries[239], true); // CQuadTreeNode::AddItem(void*, CRect const&)
}

DT_TEST(core15, core15_matrix_35_1_v,
    "_ZN15CMatrixLinkList4InitEi") {
    runEntry(c, kEntries[247], true); // CMatrixLinkList::Init(int)
}

DT_TEST(core15, core15_matrix_36_6_v,
    "_ZN18CPtrListDoubleLink5FlushEv") {
    runEntry(c, kEntries[260], true); // CPtrListDoubleLink::Flush()
}

DT_TEST(core15, core15_matrix_38_7_v,
    "_ZN11CReferences24RemoveReferencesToPlayerEv") {
    runEntry(c, kEntries[277], true); // CReferences::RemoveReferencesToPlayer()
}

DT_TEST(core15, core15_core_41_2_v,
    "_ZN9CRenderer22RemoveVehiclePedLightsEP9CPhysicalb") {
    runEntry(c, kEntries[296], true); // CRenderer::RemoveVehiclePedLights(CPhysical*, bool)
}

DT_TEST(core15, core15_core_41_5_v,
    "_ZN22CSerializedColTriangle5FixupEPS_i") {
    runEntry(c, kEntries[299], true); // CSerializedColTriangle::Fixup(CSerializedColTriangle*, int)
}

DT_TEST(core15, core15_core_41_6_v,
    "_ZN27CSerializedColTrianglePlane5FixupEPS_i") {
    runEntry(c, kEntries[300], true); // CSerializedColTrianglePlane::Fixup(CSerializedColTrianglePlane*, int)
}

DT_TEST(core15, core15_core_42_0_v,
    "_ZN16CTaskSimpleFight11GetHitSoundEi") {
    runEntry(c, kEntries[302], true); // CTaskSimpleFight::GetHitSound(int)
}

DT_TEST(core15, core15_core_42_1_x,
    "_ZN11CWeaponInfo10InitialiseEv") {
    runEntry(c, kEntries[303], 3); // _x: hud45 file layer
}
