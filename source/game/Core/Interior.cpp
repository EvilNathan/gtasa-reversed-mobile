// Interior_c + InteriorGroup_c (+ pool aliases) — see Interior.h.
// Bodies from the arm64 disassembly of the locked target build,
// 0x52ADD4..0x536C7C. Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks kept as-is (TERAMATI): ctor only writes the low halfwords
// of m_exitAddr/m_doorAddr; Init seed arithmetic; CalcMatrix passes
// a null RwMatrixTag* to RwMatrixMultiply when the group entity has
// no RwObject; SetTilesStatus aborts the whole rect on a 3-over-3
// tile; GetTileStatus bounds are signed-x / unsigned-y;
// GetNumEmptyTiles/FindFirstEmptyTile loop forever on degenerate
// input; PlaceObject steal-data append has no bounds check and
// FindStealableObjectId is called twice; FindInteriorInfo collects
// into 64-entry stack arrays with no bounds check; CalcIsVisible
// walks m_numInteriors slots (null slot dereferences);
// InteriorGroup_c::Init leaves m_id/m_groupType/m_numPeds/
// m_pEntryExit untouched; anim index for groupType outside 0..2 is
// an uninitialised register in the original (BELUM TERBUKTI) — 0 is
// used here so the behaviour is at least defined.

#include "Interior.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <cstdint>

#include "../Maths/Maths.h" // CMatrix, operator*(CMatrix, CVector)
#include "Streaming.h"      // CStreaming
#include "World.h"          // CWorld

// ---- external declarations (minimal, original mangled names) ----
// Classes owned by other batches; only what this TU calls. Where a
// repo header already defines the class incompatibly with a minimal
// declaration, an asm label binds the call to the original symbol.

enum RwOpCombineType : int32;
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                            float angle, RwOpCombineType combine);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix, const RwV3d* pos,
                               RwOpCombineType combine);
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b);
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                            const RwMatrixTag* matrix);
RwV3d* RwV3dTransformVectors(RwV3d* out, const RwV3d* in, int32 count,
                             const RwMatrixTag* matrix);
CMatrix operator*(const CMatrix& a, const CMatrix& b); // 0x5382B0

// Furniture_c / FurnitureEntity_c layouts are forward-declared in
// DWARF; field offsets below are TERAMATI from use, names INFERENSI.
struct FurnitureFields {
    uint8 pad0[0x10];
    uint16 modelId;   // 0x10
    int16 id;         // 0x12 (passed to GetFurniture as id)
    uint8 width;      // 0x14
    uint8 depth;      // 0x15
    uint8 pad16[2];
    uint8 allowWindow; // 0x18, tile 9 allowed when placing
    uint8 markMode;    // 0x19, 0 = status 5, else status 6
    uint8 pad1A;
    uint8 rotRange;    // 0x1B, random rotation range (degrees)
};
struct FurnitureEntityFields {
    ListItem_c item;   // 0x00
    CEntity* entity;   // 0x10
    int16 tileX;       // 0x18
    int16 tileY;       // 0x1A
};

class FurnitureManager_c {
public:
    Furniture_c* GetFurniture(int32 group, int32 subGroup, int16 id,
                              uint8 status);
    uint8 GetRandomId(int32 group, int32 subGroup, uint8 status);
    // Free-list reached at +0x40D8; padding only so offset
    // access stays inside the declared object.
    uint8 m_pad[0x40F0];
};
extern FurnitureManager_c g_furnitureMan;

class InteriorManager_c {
public:
    uint8 HasInteriorHadStealDataSetup(Interior_c* interior);
    void ReturnInteriorToPool(Interior_c* interior);
    int32 FindStealableObjectId(int32 interiorId, int32 modelId,
                                CVector pos);
    // Fields reached by offset up to +0x533C (see Interior.h).
    uint8 m_pad[0x5340];
};
extern InteriorManager_c g_interiorMan;

class CBuilding : public CEntity {
public:
    CBuilding();
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
};
class CObject : public CEntity {
public:
    CObject(int32 modelId, bool b);
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    static int16 nNoTempObjects;
    // batch52 TERAMATI A/B batch51: operator new asli
    // menerima 504=0x1F8 (VALIDATE_SIZE CObject di
    // Objects/Object.h); stub lokal tanpa padding
    // hanya sizeof(CEntity)=96 sehingga new di
    // PlaceObject meminta ukuran salah.
    uint8 m_pad[0x1F8 - sizeof(CEntity)];
};

enum eWeaponType : int32;
class CPickups {
public:
    static void GenerateNewOne(CVector pos, uint32 modelId, uint8 type,
                               uint32 value, uint32 a, bool b, char* c);
    static void GenerateNewOne_WeaponType(CVector pos, eWeaponType weaponType,
                                          uint8 type, uint32 ammo,
                                          bool b, char* c);
    static void RemovePickUpsInArea(float x1, float x2, float y1,
                                    float y2, float z1, float z2);
};

class CTimer {
public:
    static int32 m_snTimeInMilliseconds;
};
extern int16 MI_MONEY;

class CPedGeometryAnalyser {
public:
    static float ms_fPedNominalRadius;
};

// CModelInfo::ms_modelInfoPtrs entries: +0x30 = col model ptr,
// +0x54 = ped type (TERAMATI offsets; full class is another batch).
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[]; // array (r8 ArePathsLoaded)
};

// CAnimManager minimal (AnimManager.h collides with Streaming.h on
// CLink in one TU — integration conflict, dedupe later).
struct CAnimBlockMin {
    char name[16];
    uint8 loaded; // 0x10
    uint8 pad[0xF];
};
class CAnimManager {
public:
    static CAnimBlockMin ms_aAnimBlocks[180];
    static int32 GetAnimationBlockIndex(const char* name);
    static void AddAnimBlockRef(int32 block);
    static void RemoveAnimBlockRef(int32 block);
};

// TheCamera reached by offset (Camera.h owns the real type).
extern char TheCamera[];

class CPathFind {
public:
    void StartNewInterior(uint32 id);
    CNodeAddress AddNodeToNewInterior(float x, float y, float z, bool b,
                                      int8 a1, int8 a2, int8 a3, int8 a4,
                                      int8 a5, int8 a6);
    void AddInteriorLink(int32 a, int32 b);
    void AddInteriorLinkToExternalNode(int32 node, CNodeAddress addr);
    CNodeAddress FindNearestExteriorNodeToInteriorNode(int32 node);
    void RemoveInterior(uint32 id);
    void RemoveInteriorLinks(int32 node);
    void CompleteNewInterior(CNodeAddress* addr);
    uint8 AreNodesLoadedForArea(float x1, float x2, float y1, float y2);
};
extern CPathFind ThePaths;

// CPed minimal definition (Physical.h owns the full class;
// including it here would collide with this definition, which
// only declares the methods this TU calls so their mangled
// names match the originals).
class CPed {
public:
    CEntity* GetEntityThatThisPedIsHolding();
    uint8 IsPointerValid();
    uint8 IsAlive() const;
    void SetCharCreatedBy(uint8 createdBy);
};
CPed* FindPlayerPed(int32 player);

enum ePedType : int32;
class CPopulation {
public:
    static void RemovePed(CPed* ped);
    static CPed* AddPed(ePedType pedType, uint32 modelId,
                        const CVector& pos, bool b);
    static int32 ChooseGangOccupation(int32 gang);
};
class CPopCycle {
public:
    static void* m_pCurrZoneInfo;
    static int32 PickGangToCreateMembersOf();
};
class CClock {
public:
    static uint8 GetIsTimeInRange(uint8 from, uint8 to);
};
class CPedIntelligence {
public:
    void SetPedDecisionMakerType(int32 type);
};
class CTask {
public:
    static void* operator new(std::size_t size);
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 type, bool b);
};
class CTaskInteriorBeInHouse : public CTask {
public:
    CTaskInteriorBeInHouse(InteriorGroup_c* group);
};
class CTaskInteriorBeInOffice : public CTask {
public:
    CTaskInteriorBeInOffice(InteriorGroup_c* group);
};
class CTaskInteriorBeInShop : public CTask {
public:
    CTaskInteriorBeInShop(InteriorGroup_c* group);
};
class CTaskInteriorShopKeeper : public CTask {
public:
    CTaskInteriorShopKeeper(InteriorGroup_c* group, uint8 a);
};
class CScriptsForBrains {
public:
    void StartOrRequestNewStreamedScriptBrainWithThisName(
        const char* name, CEntity* entity, int8 priority);
};
extern CScriptsForBrains CTheScripts_ScriptsForBrains
    asm("_ZN11CTheScripts16ScriptsForBrainsE");

namespace {

// rand() scaled by 1/65536 (TERAMATI constant 0x71354C).
constexpr float kRandFactor = 1.52587890625e-05f;
int32 RandScaled(float scale) {
    return static_cast<int32>(static_cast<float>(
               static_cast<uint16>(std::rand())) *
           kRandFactor * scale);
}

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

FurnitureFields& Furn(Furniture_c* f) {
    return *reinterpret_cast<FurnitureFields*>(f);
}
FurnitureEntityFields& FurnEnt(ListItem_c* item) {
    return *reinterpret_cast<FurnitureEntityFields*>(item);
}
List_c& FurnitureFreeList() {
    return At<List_c>(&g_furnitureMan, 0x40D8);
}
char& InteriorManByte(std::size_t offset) {
    return At<char>(&g_interiorMan, offset);
}

// Entity matrix, allocating like the original inline GetMatrix.
CMatrix* EntityMatrix(CEntity* entity) {
    if (!entity->m_pMat) {
        entity->AllocateMatrix();
        entity->m_transform.UpdateMatrix(entity->m_pMat);
    }
    return entity->m_pMat;
}

// One tile of SetTilesStatus logic; returns true on the 3-over-3
// abort quirk.
bool SetOneTile(uint8& tile, int32 status, uint8 flag) {
    if (status == 5 && tile == 9) {
        tile = 10;
    } else if (!flag) {
        if (tile == 0) {
            tile = static_cast<uint8>(status);
        } else if (tile == 3) {
            if (status == 4) {
                tile = static_cast<uint8>(status);
            } else if (status == 3) {
                return true;
            }
        }
    } else if (tile > 8 || ((1u << (tile & 0x1F)) & 0x1A0u) == 0) {
        tile = static_cast<uint8>(status);
    }
    return false;
}

// Status-based clutter density shared by bedroom/kitchen/lounge.
int32 ClutterDensity(uint8 status) {
    if (status < 0x4B) {
        if (status < 0x32) {
            return RandScaled(50.0f) + 0x32;
        }
        return RandScaled(30.0f) + 0x14;
    }
    return RandScaled(20.0f);
}

const char* const kAnimBlockNames[3] = {"int_house", "int_shop",
                                        "int_office"};
int32 AnimBlockIndex(int8 groupType) {
    if (static_cast<uint32>(static_cast<int32>(groupType)) < 3) {
        return CAnimManager::GetAnimationBlockIndex(
            kAnimBlockNames[groupType]);
    }
    return 0; // original: uninitialised register (BELUM TERBUKTI)
}

} // namespace

// ---- Interior_c core ----

Interior_c::Interior_c() {
    // Only the low halfwords are written (quirk).
    At<uint16>(this, 0x414) = 0xFFFF;
    At<uint16>(this, 0x418) = 0xFFFF;
}

Interior_c::~Interior_c() = default;

int32 Interior_c::Init(RwV3d* pos) {
    CalcMatrix(pos);
    ResetTiles();
    CEntity* entity = m_pInteriorGroup->GetEntity();
    CMatrix mat(*EntityMatrix(entity));
    if (m_box->m_type != 'c') {
        void* seedPtr = At<void*>(&g_interiorMan, 0x5320);
        int32 seed;
        if (!seedPtr) {
            seed = static_cast<int32>(
                static_cast<float>(m_box->m_seed) + mat.tz * mat.tx *
                                                       mat.ty);
        } else {
            seed = static_cast<int32>(mat.ty) *
                       static_cast<int32>(mat.tx) *
                       static_cast<int32>(mat.tz) +
                   static_cast<int32>(At<float>(seedPtr, 0x14)) *
                       static_cast<int32>(At<float>(seedPtr, 0x08)) *
                       static_cast<int32>(At<float>(seedPtr, 0x18)) +
                   m_box->m_seed;
        }
        std::srand(static_cast<uint32>(seed));
    }
    At<uint16>(this, 0x434) = 0; // m_numGotoPts + m_numInteriorInfos
    switch (m_box->m_type) {
    case 0: FurnishShop(0); break;
    case 1: FurnishOffice(); break;
    case 2: FurnishLounge(); break;
    case 3: FurnishBedroom(); break;
    case 4: FurnishKitchen(); break;
    default: break;
    }
    CalcExitPts();
    if (!g_interiorMan.HasInteriorHadStealDataSetup(this)) {
        int32& count = At<int32>(&g_interiorMan, 0x4E08);
        if (count < 0x40) {
            At<int32>(&g_interiorMan, 0x4E0C + count * 4) = m_id;
            count++;
        }
    }
    if ((m_box->m_type & 0xFE) == 2) {
        AddPickups();
    }
    return 1;
}

void Interior_c::CalcMatrix(RwV3d* pos) {
    m_mat.right = {1.0f, 0.0f, 0.0f};
    m_mat.up = {0.0f, 1.0f, 0.0f};
    m_mat.at = {0.0f, 0.0f, 1.0f};
    m_mat.pos = {0.0f, 0.0f, 0.0f};
    m_mat.flags |= 0x20003; // OR, not assign (quirk)
    const RwV3d axis{0.0f, 0.0f, 1.0f};
    RwMatrixRotate(&m_mat, &axis, m_box->m_rot,
                   static_cast<RwOpCombineType>(0));
    RwMatrixTranslate(&m_mat, pos, static_cast<RwOpCombineType>(2));
    RwMatrixTag copy = m_mat;
    CEntity* entity = m_pInteriorGroup->GetEntity();
    // m_pRwObject (+0x20) -> +8 -> +0x20 matrix (field names
    // BELUM TERBUKTI); null RwObject passes null on (quirk).
    const RwMatrixTag* entityMat = nullptr;
    void* rwObject = At<void*>(entity, 0x20);
    if (rwObject) {
        entityMat = reinterpret_cast<const RwMatrixTag*>(
            At<char*>(rwObject, 0x08) + 0x20);
    }
    RwMatrixMultiply(&m_mat, &copy, entityMat);
}

void Interior_c::ResetTiles() {
    std::memset(m_tiles, 0, sizeof(m_tiles));
    const CInteriorAttr& b = *m_box;
    // Doors (8), windows (9), no-go (11); inlined SetTilesStatus
    // with flag 0 in the original.
    if (b.m_lDoorStart >= 0) {
        SetTilesStatus(0, b.m_lDoorStart, 1,
                       b.m_lDoorEnd - b.m_lDoorStart, 8, 0);
    }
    if (b.m_rDoorStart >= 0) {
        SetTilesStatus(b.m_width - 1, b.m_rDoorStart, 1,
                       b.m_rDoorEnd - b.m_rDoorStart, 8, 0);
    }
    if (b.m_tDoorStart >= 0) {
        SetTilesStatus(b.m_tDoorStart, b.m_depth - 1,
                       b.m_tDoorEnd - b.m_tDoorStart, 1, 8, 0);
    }
    if (b.m_lWindowStart >= 0) {
        SetTilesStatus(0, b.m_lWindowStart, 1,
                       b.m_lWindowEnd - b.m_lWindowStart, 9, 0);
    }
    if (b.m_rWindowStart >= 0) {
        SetTilesStatus(b.m_width - 1, b.m_rWindowStart, 1,
                       b.m_rWindowEnd - b.m_rWindowStart, 9, 0);
    }
    if (b.m_tWindowStart >= 0) {
        SetTilesStatus(b.m_tWindowStart, b.m_depth - 1,
                       b.m_tWindowEnd - b.m_tWindowStart, 1, 9, 0);
    }
    for (int32 i = 0; i < 3; i++) {
        if (b.m_noGoLeft[i] != -1 && b.m_noGoBottom[i] != -1) {
            SetTilesStatus(b.m_noGoLeft[i], b.m_noGoBottom[i],
                           b.m_noGoWidth[i], b.m_noGoDepth[i], 11, 0);
        }
    }
}

void Interior_c::Furnish() {
    switch (m_box->m_type) {
    case 0: FurnishShop(0); break;
    case 1: FurnishOffice(); break;
    case 2: FurnishLounge(); break;
    case 3: FurnishBedroom(); break;
    case 4: FurnishKitchen(); break;
    default: break;
    }
}

void Interior_c::CalcExitPts() {
    const CInteriorAttr& b = *m_box;
    auto store = [this](int32 idx, float x, float y) {
        RwV3d p{x + static_cast<float>(-static_cast<int32>(m_box->m_width)) * 0.5f + 0.5f,
                y + static_cast<float>(-static_cast<int32>(m_box->m_depth)) * 0.5f + 0.5f,
                static_cast<float>(-static_cast<int32>(m_box->m_height)) * 0.5f};
        RwV3dTransformPoints(&p, &p, 1, &m_mat);
        m_exitPts[idx].pos = p;
    };
    if (b.m_door >= 0) {
        float doorX = static_cast<float>(b.m_door) - 0.5f;
        float y;
        if (m_numGotoPts < 3) {
            m_exitPts[0].link1 = -1;
            m_exitPts[0].link2 = -1;
            y = 0.0f;
        } else {
            int32 i = 0;
            while (i < m_numGotoPts &&
                   !(doorX < static_cast<float>(m_gotoPts[i].tileX))) {
                i += 2;
            }
            if (i == 0) {
                m_exitPts[0].link1 = 0;
                m_exitPts[0].link2 = -1;
            } else if (i == m_numGotoPts) {
                m_exitPts[0].link1 = static_cast<int8>(m_numGotoPts - 2);
                m_exitPts[0].link2 = -1;
            } else {
                m_exitPts[0].link1 = static_cast<int8>(i);
                m_exitPts[0].link2 = static_cast<int8>(i - 2);
            }
            y = static_cast<float>(m_gotoPts[0].tileY) - 0.25f;
        }
        store(0, doorX, y);
        store(1, doorX, -0.25f);
    }
    if (b.m_lDoorStart >= 0) {
        float doorY = static_cast<float>(b.m_lDoorStart) +
                      static_cast<float>(b.m_lDoorEnd - b.m_lDoorStart) *
                          0.5f -
                      0.5f;
        float x;
        if (m_numGotoPts < 3) {
            m_exitPts[2].link1 = -1;
            m_exitPts[2].link2 = -1;
            x = 0.0f;
        } else {
            bool link1 = false;
            int8 link2 = -1;
            if (static_cast<float>(m_gotoPts[0].tileY) <= doorY) {
                link1 = static_cast<float>(m_gotoPts[1].tileY) < doorY;
                if (doorY <= static_cast<float>(m_gotoPts[1].tileY)) {
                    link2 = 1;
                }
            }
            m_exitPts[2].link1 = link1 ? 1 : 0;
            m_exitPts[2].link2 = link2;
            x = static_cast<float>(m_gotoPts[0].tileX) - 0.25f;
        }
        store(2, x, doorY);
        store(3, -0.25f, doorY);
    }
    if (b.m_tDoorStart >= 0) {
        float doorX = static_cast<float>(b.m_tDoorStart) +
                      static_cast<float>(b.m_tDoorEnd - b.m_tDoorStart) *
                          0.5f -
                      0.5f;
        float y;
        if (m_numGotoPts < 3) {
            m_exitPts[4].link1 = -1;
            m_exitPts[4].link2 = -1;
            y = static_cast<float>(b.m_depth - 1);
        } else {
            int32 i = 1;
            while (i < m_numGotoPts &&
                   !(doorX < static_cast<float>(m_gotoPts[i].tileX))) {
                i += 2;
            }
            if (i == m_numGotoPts) {
                m_exitPts[4].link1 = static_cast<int8>(m_numGotoPts - 1);
                m_exitPts[4].link2 = -1;
            } else {
                m_exitPts[4].link1 = static_cast<int8>(i);
                m_exitPts[4].link2 = static_cast<int8>(i - 2);
            }
            y = static_cast<float>(m_gotoPts[1].tileY) + 0.25f;
        }
        store(4, doorX, y);
        store(5, doorX, static_cast<float>(b.m_depth - 1) + 0.25f);
    }
    if (b.m_rDoorStart >= 0) {
        float doorY = static_cast<float>(b.m_rDoorStart) +
                      static_cast<float>(b.m_rDoorEnd - b.m_rDoorStart) *
                          0.5f -
                      0.5f;
        float x;
        if (m_numGotoPts < 3) {
            m_exitPts[6].link1 = -1;
            m_exitPts[6].link2 = -1;
            x = static_cast<float>(b.m_width - 1);
        } else {
            int32 num = m_numGotoPts;
            if (static_cast<float>(m_gotoPts[num - 2].tileY) <= doorY) {
                m_exitPts[6].link1 = static_cast<int8>(num - 1);
                m_exitPts[6].link2 =
                    doorY <= static_cast<float>(m_gotoPts[num - 1].tileY)
                        ? static_cast<int8>(num - 2)
                        : static_cast<int8>(-1);
            } else {
                m_exitPts[6].link1 = static_cast<int8>(num - 2);
                m_exitPts[6].link2 = -1;
            }
            // Quirk: x from gotoPts[num].tileX bytes (past the used
            // entries, into m_exitPts tile bytes) + 0.25.
            x = static_cast<float>(
                    At<int8>(this, 0x438 + num * 0x10)) +
                0.25f;
        }
        store(6, x, doorY);
        store(7, static_cast<float>(b.m_width - 1) + 0.25f, doorY);
    }
}

void Interior_c::AddPickups() {
    if (static_cast<uint32>(CTimer::m_snTimeInMilliseconds -
                            At<int32>(&g_interiorMan, 0x533C)) <=
        179999u) {
        return;
    }
    int32 placed = 0;
    for (int32 tries = 0; tries < 100 && placed < 1; tries++) {
        int32 x = RandScaled(static_cast<float>(m_box->m_width - 1));
        int32 y = RandScaled(static_cast<float>(m_box->m_depth - 1));
        if (x < 0 || x >= m_box->m_width ||
            static_cast<uint32>(y) >= m_box->m_depth) {
            continue;
        }
        uint8 tile = m_tiles[x][y];
        if (tile >= 5 || ((1u << tile) & 0x19u) == 0) {
            continue;
        }
        RwV3d p;
        GetTileCentre(static_cast<float>(x), static_cast<float>(y), &p);
        if (RandScaled(100.0f) < 0x4B) {
            CPickups::GenerateNewOne(
                CVector(p.x, p.y, p.z),
                static_cast<uint32>(static_cast<uint16>(MI_MONEY)), 8,
                static_cast<uint32>(RandScaled(40.0f) + 10), 0, false,
                nullptr);
        } else {
            p.z += 0.5f;
            int32 roll = RandScaled(100.0f);
            int32 weapon = roll < 0x28 ? 5
                           : roll < 0x50 ? 0x16
                           : roll <= 0x59 ? 4
                                          : 0x19;
            CPickups::GenerateNewOne_WeaponType(
                CVector(p.x, p.y, p.z), static_cast<eWeaponType>(weapon), 3,
                static_cast<uint32>(RandScaled(15.0f) + 3), false,
                nullptr);
        }
        placed++;
    }
}

void Interior_c::Exit() {
    CPickups::RemovePickUpsInArea(m_mat.pos.x - 50.0f, m_mat.pos.x + 50.0f,
                                 m_mat.pos.y - 50.0f, m_mat.pos.y + 50.0f,
                                 m_mat.pos.z - 50.0f, m_mat.pos.z + 50.0f);
    Unfurnish();
}

void Interior_c::Unfurnish() {
    ListItem_c* item = m_furnitureEntityList.m_head;
    while (item) {
        ListItem_c* next = item->m_next;
        CEntity* entity = FurnEnt(item).entity;
        CPed* player = FindPlayerPed(-1);
        CEntity* held =
            player ? player->GetEntityThatThisPedIsHolding() : nullptr;
        bool keep = held && held == entity &&
                    (At<uint8>(held, 0x5A) & 7) == 4 &&
                    ((At<uint8>(held, 0x1A5) >> 5) & 1) != 0;
        if (!keep) {
            CWorld::Remove(entity);
            if (entity) {
                // Deleting destructor, vtable slot 1.
                using Dtor = void (*)(CEntity*);
                Dtor dtor = At<Dtor>(At<void*>(entity, 0), 0x08);
                dtor(entity);
            }
        } else {
            CObject::nNoTempObjects++;
            At<uint8>(held, 0x1A0) = 3;
            At<int32>(held, 0x1B4) =
                CTimer::m_snTimeInMilliseconds + 99999999;
        }
        FurnEnt(item).entity = nullptr;
        m_furnitureEntityList.RemoveItem(item);
        FurnitureFreeList().AddItem(item);
        item = next;
    }
}

FurnitureEntity_c* Interior_c::GetFurnitureEntity(CEntity* entity) {
    for (ListItem_c* item = m_furnitureEntityList.m_head; item;
         item = item->m_next) {
        if (FurnEnt(item).entity == entity) {
            return reinterpret_cast<FurnitureEntity_c*>(item);
        }
    }
    return nullptr;
}

uint8 Interior_c::GetBoundingBox(FurnitureEntity_c* furniture,
                                 CVector* corners) {
    if (m_box->m_type >= 7 ||
        ((1u << (m_box->m_type & 0x1F)) & 0x43u) == 0) {
        return 0;
    }
    auto& fe = *reinterpret_cast<FurnitureEntityFields*>(furniture);
    int32 minX = static_cast<uint16>(fe.tileX);
    int32 maxX = minX;
    int32 minY = static_cast<uint16>(fe.tileY);
    int32 maxY = minY;
    int32 visited[900];
    std::memset(visited, 0, sizeof(visited));
    visited[minX * 30 + minY] = 1;
    FindBoundingBox(minX, minY, &minX, &maxX, &minY, &maxY, visited);
    float radius = CPedGeometryAnalyser::ms_fPedNominalRadius;
    float xs[2] = {static_cast<float>(minX) - 0.5f - radius,
                   radius + static_cast<float>(maxX) + 0.5f};
    float ys[2] = {static_cast<float>(minY) - 0.5f - radius,
                   radius + static_cast<float>(maxY) + 0.5f};
    const int32 order[4][2] = {{0, 1}, {0, 0}, {1, 0}, {1, 1}};
    for (int32 i = 0; i < 4; i++) {
        RwV3d p{xs[order[i][0]] +
                    static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                        0.5f +
                    0.5f,
                ys[order[i][1]] +
                    static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                        0.5f +
                    0.5f,
                static_cast<float>(-static_cast<int32>(m_box->m_height)) *
                    0.5f};
        RwV3dTransformPoints(&p, &p, 1, &m_mat);
        corners[i] = CVector(p.x, p.y, p.z);
    }
    return 1;
}

void Interior_c::FindBoundingBox(int32 x, int32 y, int32* minX,
                                 int32* maxX, int32* minY, int32* maxY,
                                 int32* visited) {
    int32 curY = y;
    while (true) {
        if (x > 0 && x <= m_box->m_width &&
            static_cast<uint32>(curY) < m_box->m_depth &&
            m_tiles[x - 1][curY] == 5 && !visited[(x - 1) * 30 + curY]) {
            visited[(x - 1) * 30 + curY] = 1;
            if (x <= *minX) {
                *minX = x - 1;
            }
            FindBoundingBox(x - 1, curY, minX, maxX, minY, maxY, visited);
        }
        if (curY < 29 && x < m_box->m_width && x > -1 &&
            static_cast<uint32>(curY + 1) < m_box->m_depth &&
            m_tiles[x][curY + 1] == 5 && !visited[x * 30 + curY + 1]) {
            visited[x * 30 + curY + 1] = 1;
            if (*maxY <= curY) {
                *maxY = curY + 1;
            }
            FindBoundingBox(x, curY + 1, minX, maxX, minY, maxY, visited);
        }
        if (x < 29 && x + 1 < m_box->m_width && x > -2 &&
            static_cast<uint32>(curY) < m_box->m_depth &&
            m_tiles[x + 1][curY] == 5 && !visited[(x + 1) * 30 + curY]) {
            visited[(x + 1) * 30 + curY] = 1;
            if (*maxX <= x) {
                *maxX = x + 1;
            }
            FindBoundingBox(x + 1, curY, minX, maxX, minY, maxY, visited);
        }
        if (curY < 1 || m_box->m_width <= x || x < 0 ||
            m_box->m_depth <= static_cast<uint32>(curY - 1) ||
            m_tiles[x][curY - 1] != 5 || visited[x * 30 + curY - 1]) {
            break;
        }
        visited[x * 30 + curY - 1] = 1;
        if (*minY >= curY) {
            *minY = curY - 1;
        }
        curY--;
    }
}

void Interior_c::GetTileCentre(float x, float y, RwV3d* out) {
    out->x = x + static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                     0.5f +
             0.5f;
    out->y = y + static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                     0.5f +
             0.5f;
    out->z = static_cast<float>(-static_cast<int32>(m_box->m_height)) *
             0.5f;
    RwV3dTransformPoints(out, out, 1, &m_mat);
}

int32 Interior_c::GetTileStatus(int32 x, int32 y) {
    // Signed x bound, unsigned y bound (quirk).
    if (x < m_box->m_width && x >= 0 &&
        static_cast<uint32>(y) < m_box->m_depth) {
        return m_tiles[x][y];
    }
    return 1;
}

uint8 Interior_c::IsPtInside(RwV3d* pt, float x, float y, float z) {
    RwV3d d{pt->x - m_mat.pos.x, pt->y - m_mat.pos.y,
            pt->z - m_mat.pos.z};
    auto dot = [&d](const RwV3d& axis) {
        return d.y * axis.y + axis.x * d.x + d.z * axis.z;
    };
    if (x + static_cast<float>(m_box->m_width) * 0.5f <
        std::fabs(dot(m_mat.right))) {
        return 0;
    }
    if (y + static_cast<float>(m_box->m_depth) * 0.5f <
        std::fabs(dot(m_mat.up))) {
        return 0;
    }
    if (z + static_cast<float>(m_box->m_height) * 0.5f <
        std::fabs(dot(m_mat.at))) {
        return 0;
    }
    return 1;
}

uint8 Interior_c::IsVisible() {
    const RwV3d* camPos;
    void* camMat = At<void*>(TheCamera, 0x18);
    if (camMat) {
        camPos = &At<RwV3d>(camMat, 0x30);
    } else {
        camPos = &At<RwV3d>(TheCamera, 0x08);
    }
    RwV3d d{camPos->x - m_mat.pos.x, camPos->y - m_mat.pos.y,
            camPos->z - m_mat.pos.z};
    auto dot = [&d](const RwV3d& axis) {
        return d.y * axis.y + axis.x * d.x + d.z * axis.z;
    };
    if (std::fabs(dot(m_mat.right)) <=
            static_cast<float>(m_box->m_width) * 0.5f + 5.0f &&
        std::fabs(dot(m_mat.up)) <=
            static_cast<float>(m_box->m_depth) * 0.5f + 5.0f &&
        std::fabs(dot(m_mat.at)) <=
            static_cast<float>(m_box->m_height) * 0.5f + 0.0f) {
        return 1;
    }
    if (m_box->m_door > 0) {
        float dx = camPos->x - m_doorPos.x;
        float dy = camPos->y - m_doorPos.y;
        if (dy * dy + dx * dx + 0.0f < 100.0f) {
            return 1;
        }
    }
    return 0;
}

CEntity* Interior_c::PlaceFurniture(Furniture_c* furniture, int32 x,
                                    int32 y, float z, int32 mode,
                                    int32 dir, int32* outWidth,
                                    int32* outDepth, uint8 flag) {
    if (FurnitureFreeList().GetNumItems() < 1) {
        *outWidth = 0;
        *outDepth = 0;
        return nullptr;
    }
    FurnitureFields& furn = Furn(furniture);
    int32 width = (dir | 2) == 3 ? furn.depth : furn.width;
    int32 depth = (dir | 2) == 3 ? furn.width : furn.depth;
    if (mode == 1 && !flag) {
        if ((x | y) < 0 || m_box->m_width < width + x ||
            m_box->m_depth < depth + y) {
            *outWidth = 0;
            *outDepth = 0;
            return nullptr;
        }
        for (int32 i = 0; i < width; i++) {
            for (int32 j = 0; j < depth; j++) {
                uint8 tile = m_tiles[x + i][y + j];
                if (tile != 0 && (!furn.allowWindow || tile != 9)) {
                    *outWidth = 0;
                    *outDepth = 0;
                    return nullptr;
                }
            }
        }
    }
    CMatrix jitter;
    if (furn.rotRange == 0) {
        jitter.SetUnity();
    } else {
        float fw = static_cast<float>(furn.width);
        float fd = static_cast<float>(furn.depth);
        CMatrix t1;
        t1.SetUnity();
        t1.SetTranslate(0.5f - fw * 0.5f, 0.5f - fd * 0.5f, 0.0f);
        CMatrix rot;
        rot.SetUnity();
        int32 range = furn.rotRange;
        rot.RotateZ(static_cast<float>(
                        RandScaled(static_cast<float>(range << 1)) -
                        range) *
                    0.01745329238474369f);
        CMatrix t2;
        t2.SetUnity();
        t2.SetTranslate(fw * 0.5f - 0.5f, fd * 0.5f - 0.5f, -0.0f);
        jitter = (t2 * rot) * t1;
    }
    CMatrix interiorMat(&m_mat, false);
    CMatrix rotMat;
    rotMat.SetUnity();
    rotMat.RotateZ(static_cast<float>(dir) * 3.1415927410125732f * 0.5f);
    int32 ox = 0, oy = 0;
    if (dir == 3) {
        oy = depth - 1;
    } else if (dir == 2) {
        ox = width - 1;
        oy = depth - 1;
    } else if (dir == 1) {
        ox = width - 1;
    }
    if (mode == 1 || mode == 2) {
        float tx = static_cast<float>(x) +
                   static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                       0.5f +
                   static_cast<float>(ox);
        float ty = static_cast<float>(y) +
                   static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                       0.5f +
                   static_cast<float>(oy);
        float tz = z + static_cast<float>(
                           -static_cast<int32>(m_box->m_height)) *
                           0.5f;
        rotMat.tx += tx + 0.5f;
        rotMat.ty += ty + 0.5f;
        rotMat.tz += tz;
    } else if (mode == 0) {
        float tx = static_cast<float>(x) +
                   static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                       0.5f +
                   static_cast<float>(ox);
        float ty = static_cast<float>(y) +
                   static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                       0.5f +
                   static_cast<float>(oy);
        float tz = static_cast<float>(m_box->m_height) * 0.5f - z;
        rotMat.tx += tx + 0.5f;
        rotMat.ty += ty + 0.5f;
        rotMat.tz += tz;
    }
    // batch51 TERAMATI A/B: orig CMatrixAssign sesudah
    // MatrixMulMatrix, rev copy-init langsung dtor.
    CMatrix finalMat;
    finalMat = (interiorMat * rotMat) * jitter;
    ListItem_c* item = FurnitureFreeList().RemoveHead();
    if (!item) {
        *outWidth = 0;
        *outDepth = 0;
        return nullptr;
    }
    CBuilding* building = new CBuilding();
    FurnEnt(item).entity = building;
    building->SetModelIndexNoCreate(furn.modelId);
    building->SetMatrix(finalMat);
    building->m_areaCode = static_cast<uint8>(m_areaCode);
    At<uint64>(building, 0x28) |= 0x10000;
    At<uint64>(building, 0x28) |= 0x400000;
    CWorld::Add(building);
    FurnEnt(item).tileX = static_cast<int16>(x);
    FurnEnt(item).tileY = static_cast<int16>(y);
    m_furnitureEntityList.AddItem(item);
    if (mode == 1 && (x | y) >= 0 && x + width <= m_box->m_width &&
        width != 0 && y + depth <= m_box->m_depth) {
        for (int32 i = 0; i < width; i++) {
            for (int32 j = 0; j < depth; j++) {
                uint8& tile = m_tiles[x + i][y + j];
                if (furn.markMode == 0) {
                    if ((tile < 7 || tile > 8) && tile != 5) {
                        tile = tile == 9 ? 10 : 5;
                    }
                } else if (tile > 8 ||
                           ((1u << (tile & 0x1F)) & 0x1A0u) == 0) {
                    tile = 6;
                }
            }
        }
    }
    *outWidth = width;
    *outDepth = depth;
    return building;
}

CEntity* Interior_c::PlaceFurnitureOnWall(
    int32 group, int32 subGroup, int32 id, float z, int32 mode,
    int32 wall, int32 along, int32 offset, int32* outDir,
    int32* outAlong, int32* outX, int32* outY, int32* outWidth,
    int32* outDepth) {
    Furniture_c* furn = g_furnitureMan.GetFurniture(
        group, subGroup, static_cast<int16>(id), m_box->m_status);
    int32 tries = (along == -1 || wall == -1) ? 100 : 1;
    if (!furn) {
        return nullptr;
    }
    int32 curAlong = along;
    int32 curWall = wall;
    for (int32 i = 0; i < tries; i++) {
        if (wall == -1) {
            curWall = RandScaled(4.0f);
        }
        int32 x, y;
        if ((curWall | 2) == 3) {
            if (along == -1) {
                curAlong = RandScaled(static_cast<float>(
                    m_box->m_depth - Furn(furn).width));
            }
            y = curAlong;
            x = curWall == 1
                    ? offset
                    : m_box->m_width - offset - Furn(furn).depth;
        } else {
            if (along == -1) {
                curAlong = RandScaled(static_cast<float>(
                    m_box->m_width - Furn(furn).width));
            }
            x = curAlong;
            y = curWall == 2
                    ? offset
                    : m_box->m_depth - offset - Furn(furn).depth;
        }
        int32 w, d;
        CEntity* entity = PlaceFurniture(furn, x, y, z, mode, curWall,
                                         &w, &d, 0);
        if (entity) {
            if (outDir) *outDir = curWall;
            if (outAlong) *outAlong = curAlong;
            if (outX) *outX = x;
            if (outY) *outY = y;
            if (outWidth) *outWidth = w;
            if (outDepth) *outDepth = d;
            return entity;
        }
    }
    return nullptr;
}

CEntity* Interior_c::PlaceFurnitureInCorner(
    int32 group, int32 subGroup, int32 id, float z, int32 mode,
    int32 corner, int32 offset, int32* outDir, int32* outX,
    int32* outY, int32* outWidth, int32* outDepth) {
    Furniture_c* furn = g_furnitureMan.GetFurniture(
        group, subGroup, static_cast<int16>(id), m_box->m_status);
    int32 tries = corner == -1 ? 20 : 1;
    if (!furn) {
        return nullptr;
    }
    int32 curCorner = corner;
    for (int32 i = 0; i < tries; i++) {
        if (corner == -1) {
            curCorner = RandScaled(4.0f);
        }
        int32 x, y;
        switch (curCorner) {
        case 0:
            x = 0;
            y = m_box->m_depth - offset - Furn(furn).depth;
            break;
        case 2:
            x = m_box->m_width - Furn(furn).width;
            y = offset;
            break;
        case 3:
            x = m_box->m_width - offset - Furn(furn).depth;
            y = m_box->m_depth - Furn(furn).width;
            break;
        default: // 1 and anything else
            x = offset;
            y = 0;
            break;
        }
        int32 w, d;
        CEntity* entity = PlaceFurniture(furn, x, y, z, mode, curCorner,
                                         &w, &d, 0);
        if (entity) {
            if (outDir) *outDir = curCorner;
            if (outX) *outX = x;
            if (outY) *outY = y;
            if (outWidth) *outWidth = w;
            if (outDepth) *outDepth = d;
            return entity;
        }
    }
    return nullptr;
}

CEntity* Interior_c::PlaceObject(uint8 stealable, Furniture_c* furniture,
                                 float x, float y, float z,
                                 float rotDeg) {
    FurnitureFields& furn = Furn(furniture);
    void* colModel = At<void*>(CModelInfo::ms_modelInfoPtrs[furn.modelId],
                               0x30);
    float colZ = At<float>(colModel, 0x08);
    if (FurnitureFreeList().GetNumItems() < 1) {
        return nullptr;
    }
    float lx = x + static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                       0.5f;
    float ly = y + static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                       0.5f;
    float lz = z + static_cast<float>(
                       -static_cast<int32>(m_box->m_height)) *
                       0.5f -
               colZ;
    CMatrix interiorMat(&m_mat, false);
    CMatrix rotMat;
    rotMat.SetUnity();
    rotMat.RotateZ(rotDeg * 3.1415927410125732f / 180.0f);
    rotMat.tx += lx;
    rotMat.ty += ly;
    rotMat.tz += lz;
    CMatrix finalMat;
    finalMat = interiorMat * rotMat;
    ListItem_c* item = FurnitureFreeList().RemoveHead();
    if (!item) {
        return nullptr;
    }
    CObject* object = new CObject(furn.modelId, false);
    FurnEnt(item).entity = object;
    object->SetMatrix(finalMat);
    object->m_areaCode = static_cast<uint8>(m_areaCode);
    At<uint64>(object, 0x28) |= 0x10000;
    At<uint8>(object, 0x1A0) = 5;
    object->SetIsStatic(true);
    CWorld::Add(object);
    FurnEnt(item).tileX = static_cast<int16>(static_cast<int32>(x));
    FurnEnt(item).tileY = static_cast<int16>(static_cast<int32>(y));
    m_furnitureEntityList.AddItem(item);
    if (stealable) {
        At<uint32>(object, 0x1A4) |= 0x2000;
        if (!g_interiorMan.HasInteriorHadStealDataSetup(this)) {
            // No bounds check (quirk).
            int32& count = At<int32>(&g_interiorMan, 0x4F0C);
            char* entry = reinterpret_cast<char*>(&g_interiorMan) +
                          0x4F10 + count * 0x20;
            At<CEntity*>(entry, 0x00) = object;
            At<uint32>(entry, 0x08) = furn.modelId;
            At<int32>(entry, 0x0C) = m_id;
            At<float>(entry, 0x10) = lx;
            At<float>(entry, 0x14) = ly;
            At<float>(entry, 0x18) = lz;
            At<uint8>(entry, 0x1C) = 0;
            count++;
        } else {
            CVector local(lx, ly, lz);
            int32 id = g_interiorMan.FindStealableObjectId(
                m_id, furn.modelId, local);
            if (id >= 0 &&
                InteriorManByte(0x4F2C + id * 0x20) != 0) {
                CWorld::Remove(object);
                using Dtor = void (*)(CEntity*);
                At<Dtor>(At<void*>(object, 0), 0x08)(object);
                FurnEnt(item).entity = nullptr;
                m_furnitureEntityList.RemoveItem(item);
                FurnitureFreeList().AddItem(item);
                return nullptr;
            }
            // Called again (quirk).
            id = g_interiorMan.FindStealableObjectId(m_id, furn.modelId,
                                                    local);
            if (id >= 0) {
                At<CEntity*>(&g_interiorMan, 0x4F10 + id * 0x20) = object;
            }
        }
    }
    return object;
}

uint8 Interior_c::CheckTilesEmpty(int32 x, int32 y, int32 width,
                                  int32 depth, uint8 allowWindow) {
    if ((x | y) < 0 || m_box->m_width < x + width ||
        m_box->m_depth < y + depth) {
        return 0;
    }
    if (width < 1) {
        return 1;
    }
    for (int32 i = 0; i < width; i++) {
        for (int32 j = 0; j < depth; j++) {
            uint8 tile = m_tiles[x + i][y + j];
            if (tile != 0 && (!allowWindow || tile != 9)) {
                return 0;
            }
        }
    }
    return 1;
}

void Interior_c::SetTilesStatus(int32 x, int32 y, int32 width,
                                int32 depth, int32 status, uint8 flag) {
    if ((x | y) < 0 || x + width > m_box->m_width ||
        y + depth > m_box->m_depth || width <= 0) {
        return;
    }
    for (int32 i = 0; i < width; i++) {
        for (int32 j = 0; j < depth; j++) {
            if (SetOneTile(m_tiles[x + i][y + j], status, flag)) {
                return; // 3-over-3 abort (quirk)
            }
        }
    }
}

void Interior_c::SetCornerTiles(int32 corner, int32 length,
                                int32 status, uint8 flag) {
    const CInteriorAttr& b = *m_box;
    // Two strips per corner; first strip abort breaks to the second,
    // second strip abort returns (quirk, from inlined SetTilesStatus).
    auto stripX = [this, length, status, flag](int32 x0, int32 y) {
        for (int32 i = 0; i < length; i++) {
            if (SetOneTile(m_tiles[x0 + i][y], status, flag)) break;
        }
    };
    auto stripY = [this, length, status, flag](int32 x, int32 y0) {
        for (int32 i = 0; i < length; i++) {
            if (SetOneTile(m_tiles[x][y0 + i], status, flag)) break;
        }
    };
    switch (corner) {
    case 0:
        if (b.m_depth != 0 && length > 0 && length <= b.m_width) {
            stripX(0, b.m_depth - 1);
        }
        if (b.m_depth - length >= 0 && b.m_width != 0 && length > 0) {
            stripY(0, b.m_depth - length);
        }
        break;
    case 1:
        if (length <= b.m_width && length > 0 && b.m_depth != 0) {
            stripX(0, 0);
        }
        if (b.m_width != 0 && length <= b.m_depth && length > 0) {
            stripY(0, 0);
        }
        break;
    case 2:
        if (b.m_width - length >= 0 && length > 0 && b.m_depth != 0) {
            stripX(b.m_width - length, 0);
        }
        if (b.m_width != 0 && length <= b.m_depth && length > 0) {
            stripY(b.m_width - 1, 0);
        }
        break;
    case 3:
        if (length > 0 &&
            ((b.m_depth - 1) | (b.m_width - length)) >= 0) {
            stripX(b.m_width - length, b.m_depth - 1);
        }
        if (((b.m_depth - length) | (b.m_width - 1)) >= 0 &&
            length > 0) {
            stripY(b.m_width - 1, b.m_depth - length);
        }
        break;
    default:
        break;
    }
}

int32 Interior_c::GetNumEmptyTiles(int32 x, int32 y, int32 dir,
                                   int32 count) {
    int32 step = (dir == 0 || dir == 3) ? -1 : 1;
    int32 result = 0;
    if ((dir | 2) == 3) { // move in x, strip along y
        int32 curX = x;
        while (true) {
            for (int32 j = 0; j < count; j++) {
                if (curX >= m_box->m_width || curX < 0 ||
                    static_cast<uint32>(y + j) >= m_box->m_depth ||
                    m_tiles[curX][y + j] != 0) {
                    return result;
                }
            }
            result++;
            curX += step;
        }
    }
    int32 curY = y;
    while (true) {
        for (int32 i = 0; i < count; i++) {
            if (x + i >= m_box->m_width || x + i < 0 ||
                static_cast<uint32>(curY) >= m_box->m_depth ||
                m_tiles[x + i][curY] != 0) {
                return result;
            }
        }
        result++;
        curY += step;
    }
}

int32 Interior_c::FindFirstEmptyTile(int32 x, int32 y, int32 dir) {
    int32 step = (dir == 0 || dir == 3) ? -1 : 1;
    if ((dir | 2) == 3) {
        int32 curX = x;
        while (static_cast<uint32>(curX) >= m_box->m_width ||
               static_cast<uint32>(y) >= m_box->m_depth ||
               m_tiles[curX][y] != 0) {
            curX += step;
        }
        return curX;
    }
    int32 curY = y;
    while (static_cast<uint32>(x) >= m_box->m_width ||
           static_cast<uint32>(curY) >= m_box->m_depth ||
           m_tiles[x][curY] != 0) {
        curY += step;
    }
    return curY;
}

void Interior_c::GetRandomTile(int32 status, int32* outX, int32* outY) {
    int32 x, y;
    do {
        x = RandScaled(static_cast<float>(m_box->m_width));
        y = RandScaled(static_cast<float>(m_box->m_depth));
    } while (GetTileStatus(x, y) != status);
    *outX = x;
    *outY = y;
}

uint8 Interior_c::FindEmptyTiles(int32 width, int32 depth, int32* outX,
                                 int32* outY) {
    for (int32 tries = 0;; tries++) {
        int32 x = RandScaled(
            static_cast<float>(static_cast<int32>(m_box->m_width) - width));
        int32 y = RandScaled(static_cast<float>(
            static_cast<int32>(m_box->m_depth) - depth));
        bool ok = (x | y) >= 0 && x + width <= m_box->m_width &&
                  y + depth <= m_box->m_depth;
        if (ok) {
            for (int32 i = 0; i < width && ok; i++) {
                for (int32 j = 0; j < depth; j++) {
                    uint8 tile = m_tiles[x + i][y + j];
                    if (tile != 9 && tile != 0) {
                        ok = false;
                        break;
                    }
                }
            }
        }
        if (ok) {
            *outX = x;
            *outY = y;
            return 1;
        }
        if (tries > 0x62) {
            return 0;
        }
    }
}

void Interior_c::AddGotoPt(int32 x, int32 y, float dx, float dy) {
    if (m_numGotoPts >= 16) {
        return;
    }
    int32 status = GetTileStatus(x, y);
    // Original checks bounds inline; GetTileStatus default 1 never
    // matches 3/7, so this is equivalent.
    if (status != 3 && status != 7) {
        return;
    }
    RwV3d p{static_cast<float>(x) + dx +
                static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                    0.5f +
                0.5f,
            static_cast<float>(y) + dy +
                static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                    0.5f +
                0.5f,
            static_cast<float>(-static_cast<int32>(m_box->m_height)) *
                0.5f};
    RwV3dTransformPoints(&p, &p, 1, &m_mat);
    GotoPt_t& pt = m_gotoPts[m_numGotoPts];
    pt.pos = p;
    pt.tileX = static_cast<int8>(x);
    pt.tileY = static_cast<int8>(y);
    if ((x | y) >= 0 && x < m_box->m_width && y < m_box->m_depth) {
        uint8& tile = m_tiles[x][y];
        if (tile == 3 || tile == 0) {
            tile = 4;
        }
    }
    m_numGotoPts++;
}

uint8 Interior_c::AddInteriorInfo(int32 type, float x, float y,
                                  int32 dir, CEntity* entity) {
    if (m_numInteriorInfos > 15) {
        return 0;
    }
    RwV3d p{x + static_cast<float>(-static_cast<int32>(m_box->m_width)) *
                     0.5f +
                 0.5f,
            y + static_cast<float>(-static_cast<int32>(m_box->m_depth)) *
                    0.5f +
                0.5f,
            static_cast<float>(-static_cast<int32>(m_box->m_height)) *
                0.5f};
    RwV3dTransformPoints(&p, &p, 1, &m_mat);
    p.z += 0.8f;
    RwV3d dirVec{0.0f, 0.0f, 0.0f};
    switch (dir) {
    case 0: dirVec.y = -1.0f; break;
    case 1: dirVec.x = 1.0f; break;
    case 2: dirVec.y = 1.0f; break;
    case 3: dirVec.x = -1.0f; break;
    default: break;
    }
    if (dir != -1) {
        RwV3dTransformVectors(&dirVec, &dirVec, 1, &m_mat);
    }
    InteriorInfo_t& info = m_interiorInfos[m_numInteriorInfos];
    info.type = static_cast<int8>(type);
    info.pos = p;
    info.dir = dirVec;
    info.beingUsed = 0;
    info.pNoCollisionEntity = entity;
    m_numInteriorInfos++;
    return 1;
}

// ---- furnishers ----

namespace {
// Place a stealable table item on a wall-placed unit (bedroom /
// lounge pattern): position nudged by dir, z 0.5, rot dir*90.
void PlaceTableItem(Interior_c* interior, int32 group, int32 subGroup,
                    int32 dir, int32 x, int32 y) {
    float fx = static_cast<float>(x);
    float fy = static_cast<float>(y);
    if ((dir | 2) == 2) {
        fx += 0.5f;
    } else if ((dir | 2) == 3) {
        fy += 0.5f;
    }
    Furniture_c* furn = g_furnitureMan.GetFurniture(
        group, subGroup, -1, interior->m_box->m_status);
    interior->PlaceObject(1, furn, fx + 0.5f, fy + 0.5f, 0.5f,
                          static_cast<float>(dir & 3) * 90.0f);
}

// Centre rug/table shared by bedroom/kitchen/lounge.
void PlaceCentrePiece(Interior_c* interior) {
    Furniture_c* furn = g_furnitureMan.GetFurniture(
        8, 1, -1, interior->m_box->m_status);
    int32 w, d;
    interior->PlaceFurniture(
        furn,
        static_cast<int32>(static_cast<float>(Furn(furn).width) * -0.5f +
                           static_cast<float>(interior->m_box->m_width) *
                               0.5f),
        static_cast<int32>(static_cast<float>(Furn(furn).depth) * -0.5f +
                           static_cast<float>(interior->m_box->m_depth) *
                               0.5f),
        0.0f, 0, 0, &w, &d, 0);
}

// Random clutter objects (bedroom/lounge pattern).
void PlaceClutter(Interior_c* interior, int32 density, int32 subGroup,
                  int32 width, int32 depth, int32 markWidth,
                  int32 markDepth, float scale) {
    if (RandScaled(scale) >= density) {
        return;
    }
    int32 x, y;
    if (!interior->FindEmptyTiles(width, depth, &x, &y)) {
        return;
    }
    Furniture_c* furn = g_furnitureMan.GetFurniture(
        8, subGroup, -1, interior->m_box->m_status);
    interior->PlaceObject(0, furn, static_cast<float>(x) + 0.5f,
                          static_cast<float>(y) + 0.5f, 0.05f, 0.0f);
    interior->SetTilesStatus(x, y, markWidth, markDepth, 2, 0);
}
} // namespace

void Interior_c::FurnishBedroom() {
    m_style = static_cast<int8>(
        g_furnitureMan.GetRandomId(3, 1, m_box->m_status));
    SetTilesStatus(m_box->m_door - 1, 0, 2, 2, 7, 0);
    int32 dir = 0, along = 0;
    PlaceFurnitureOnWall(3, 0, -1, 0.0f, 1, -1, -1, 0, &dir, &along,
                         nullptr, nullptr, nullptr, nullptr);
    if (along >= 1) {
        CEntity* entity = PlaceFurnitureOnWall(
            3, 1, m_style, 0.0f, 1, dir, along - 1, 0, nullptr, nullptr,
            nullptr, nullptr, nullptr, nullptr);
        if (entity) {
            int32 type, infoDir, ix, iy, tx, ty;
            switch (dir) {
            case 0:
                type = 3; infoDir = 1;
                ix = along - 1; iy = m_box->m_depth - 2;
                tx = along - 1; ty = m_box->m_depth - 3;
                break;
            case 1:
                type = 3; infoDir = 2;
                ix = 1; iy = along - 1; tx = 2; ty = along - 1;
                break;
            case 2:
                type = 4; infoDir = 1;
                ix = along - 1; iy = 1; tx = along - 1; ty = 2;
                break;
            default:
                type = 4; infoDir = 2;
                ix = m_box->m_width - 2; iy = along - 1;
                tx = m_box->m_width - 3; ty = along - 1;
                break;
            }
            AddInteriorInfo(type, static_cast<float>(ix),
                            static_cast<float>(iy), infoDir, entity);
            SetTilesStatus(tx, ty, 1, 1, 2, 0);
        }
    }
    {
        CEntity* entity = PlaceFurnitureOnWall(
            3, 1, m_style, 0.0f, 1, dir, along + 2, 0, nullptr, nullptr,
            nullptr, nullptr, nullptr, nullptr);
        if (entity) {
            int32 type, infoDir, ix, iy, tx, ty;
            switch (dir) {
            case 0:
                type = 4; infoDir = 3; // batch48 disasm 0x52EEF8
                ix = along + 2; iy = m_box->m_depth - 2;
                tx = along + 2; ty = m_box->m_depth - 3;
                break;
            case 1:
                type = 4; infoDir = 0; // batch48 disasm 0x52EF1C
                ix = 1; iy = along + 2; tx = 2; ty = along + 2;
                break;
            case 2:
                type = 3; infoDir = 3; // batch48 disasm 0x52EF40
                ix = along + 2; iy = 1; tx = along + 2; ty = 2;
                break;
            default:
                type = 3; infoDir = 0; // batch48 disasm 0x52EF5C
                ix = m_box->m_width - 2; iy = along + 2;
                tx = m_box->m_width - 3; ty = along + 2;
                break;
            }
            AddInteriorInfo(type, static_cast<float>(ix),
                            static_cast<float>(iy), infoDir, entity);
            SetTilesStatus(tx, ty, 1, 1, 2, 0);
        }
    }
    PlaceFurnitureOnWall(3, 3, m_style, 0.0f, 1, -1, -1, 0, nullptr,
                         nullptr, nullptr, nullptr, nullptr, nullptr);
    PlaceFurnitureOnWall(3, 2, m_style, 0.0f, 1, -1, -1, 0, nullptr,
                         nullptr, nullptr, nullptr, nullptr, nullptr);
    int32 roll = RandScaled(100.0f);
    if (roll < 0x19) {
        int32 x, y;
        if (PlaceFurnitureOnWall(2, 6, -1, 0.0f, 1, -1, -1, 0, &dir,
                                 nullptr, &x, &y, nullptr, nullptr)) {
            PlaceTableItem(this, 2, 8, dir, x, y);
        }
    } else if (roll < 0x32) {
        int32 x, y;
        if (PlaceFurnitureOnWall(2, 6, -1, 0.0f, 1, -1, -1, 0, &dir,
                                 nullptr, &x, &y, nullptr, nullptr)) {
            PlaceTableItem(this, 2, 3, dir, x, y);
        }
    } else if (roll <= 0x4A) {
        int32 x, y;
        if (PlaceFurnitureOnWall(2, 6, -1, 0.0f, 1, -1, -1, 0, &dir,
                                 nullptr, &x, &y, nullptr, nullptr)) {
            PlaceTableItem(this, 2, 8, dir, x, y);
        }
        if (PlaceFurnitureOnWall(2, 6, -1, 0.0f, 1, -1, -1, 0, &dir,
                                 nullptr, &x, &y, nullptr, nullptr)) {
            PlaceTableItem(this, 2, 3, dir, x, y);
        }
    }
    int32 density = ClutterDensity(m_box->m_status);
    PlaceClutter(this, density, 2, 2, 2, 2, 2, 60.0f);
    PlaceClutter(this, density, 5, 1, 1, 1, 1, 100.0f);
    PlaceClutter(this, density, 4, 1, 1, 1, 1, 100.0f);
    PlaceClutter(this, density, 3, 1, 1, 1, 1, 100.0f);
    PlaceClutter(this, density, 6, 2, 2, 1, 2, 100.0f);
    PlaceCentrePiece(this);
}

void Interior_c::Bedroom_AddTableItem(int32 group, int32 subGroup,
                                      int32 dir, int32 x, int32 y,
                                      int32 rotDir) {
    float fx = static_cast<float>(x);
    float fy = static_cast<float>(y);
    if ((dir | 2) == 2) {
        fx += 0.5f;
    } else if ((dir | 2) == 3) {
        fy += 0.5f;
    }
    Furniture_c* furn =
        g_furnitureMan.GetFurniture(group, subGroup, -1, m_box->m_status);
    PlaceObject(1, furn, fx + 0.5f, fy + 0.5f, 0.5f,
                static_cast<float>(rotDir) * 90.0f);
}

void Interior_c::FurnishKitchen() {
    SetTilesStatus(m_box->m_door - 1, 0, 2, 1, 7, 0);
    int32 depth2 = m_box->m_depth - 2;
    int32 width2 = m_box->m_width - 2;
    if (m_box->m_width > 2) {
        for (int32 i = 1; i <= width2; i++) {
            SetTilesStatus(i, depth2, 1, 1, 3, 0);
            SetTilesStatus(i, 0, 1, 1, 3, 0);
            if (i == width2) break;
        }
    }
    if (m_box->m_depth > 1) {
        for (int32 i = 0; i < m_box->m_depth - 1; i++) {
            SetTilesStatus(1, i, 1, 1, 3, 0);
            SetTilesStatus(width2, i, 1, 1, 3, 0);
        }
    }
    AddGotoPt(1, 1, 0.0f, 0.0f);
    AddGotoPt(1, depth2, 0.0f, 0.0f);
    AddGotoPt(width2, 1, 0.0f, 0.0f);
    AddGotoPt(width2, depth2, 0.0f, 0.0f);
    m_style = static_cast<int8>(
        g_furnitureMan.GetRandomId(4, 0, m_box->m_status));
    Kitchen_FurnishEdges();
    PlaceCentrePiece(this);
}

void Interior_c::Kitchen_FurnishEdges() {
    // batch53 TERAMATI disasm 0x532050/0x532054/0x532064:
    // width/depth dimuat sekali dan disimpan di stack
    // sebelum GetFurniture pertama; semua pemakaian
    // berikutnya memakai salinan itu (mutasi box di
    // tengah jalan tidak mengubah batas loop, A/B
    // batch52 mutasi kitchen/furnish_kitchen).
    const int32 width = m_box->m_width;
    const int32 depth = m_box->m_depth;
    int32 width1 = width - 1;
    int32 depth1 = depth - 1;
    Furniture_c* corner = g_furnitureMan.GetFurniture(
        4, 7, m_style, m_box->m_status);
    int32 w, d;
    CEntity* leftCorner =
        PlaceFurniture(corner, 0, depth1, 0.0f, 1, 1, &w, &d, 0);
    CEntity* rightCorner =
        PlaceFurniture(corner, width1, depth1, 0.0f, 1, 0, &w, &d, 0);
    int32 leftEnd = m_box->m_lDoorEnd > m_box->m_lWindowEnd
                        ? m_box->m_lDoorEnd
                        : m_box->m_lWindowEnd;
    int32 rightEnd = m_box->m_rDoorEnd > m_box->m_rWindowEnd
                         ? m_box->m_rDoorEnd
                         : m_box->m_rWindowEnd;
    int32 leftLen = leftEnd < 1 ? 0 : leftEnd;
    int32 rightLen = rightEnd < 1 ? 0 : rightEnd;
    if (leftEnd < 1 && rightEnd < 1) {
        leftLen = RandScaled(static_cast<float>(depth1));
        rightLen = RandScaled(static_cast<float>(depth1));
    } else if (rightEnd < 1) {
        // leftLen stays
    } else if (leftEnd < 1) {
        leftLen = 0;
    }
    if (leftLen > 0) {
        SetTilesStatus(0, 0, 1, leftLen, 2, 0);
    }
    if (rightLen > 0) {
        SetTilesStatus(width1, 0, 1, rightLen, 2, 0);
    }
    Furniture_c* unit = g_furnitureMan.GetFurniture(
        4, 0, m_style, m_box->m_status);
    PlaceFurniture(unit, 0, leftLen, 0.0f, 1, 1, &w, &d, 0);
    unit = g_furnitureMan.GetFurniture(4, 2, m_style, m_box->m_status);
    PlaceFurniture(unit, width1, rightLen, 0.0f, 1, 3, &w, &d, 0);
    int32 dir, along;
    if (PlaceFurnitureOnWall(4, 3, m_style, 0.0f, 1, 0,
                             m_box->m_tWindowStart, 0, &dir, &along,
                             nullptr, nullptr, nullptr, nullptr)) {
        AddInteriorInfo(5, static_cast<float>(along + 1),
                        static_cast<float>(depth) - 1.5f, 2,
                        nullptr);
    }
    PlaceFurnitureOnWall(4, 5, m_style, 0.0f, 1, -1, -1, 0, &dir, &along,
                         nullptr, nullptr, nullptr, nullptr);
    PlaceFurnitureOnWall(4, 4, m_style, 0.0f, 1, -1, -1, 0, &dir, &along,
                         nullptr, nullptr, nullptr, nullptr);
    PlaceFurnitureOnWall(4, 6, m_style, 0.0f, 1, -1, -1, 0, &dir, &along,
                         nullptr, nullptr, nullptr, nullptr);
    unit = g_furnitureMan.GetFurniture(4, 1, m_style, m_box->m_status);
    float spotsX[32] = {};
    float spotsY[32] = {};
    float spotsRot[32] = {};
    float used[32] = {};
    int32 numSpots = 0;
    while (++leftLen < depth1) {
        if (PlaceFurniture(unit, 0, leftLen, 0.0f, 1, 1, &w, &d, 0)) {
            spotsX[numSpots] = 0.5f;
            spotsRot[numSpots] = 90.0f;
            spotsY[numSpots] = static_cast<float>(leftLen) + 0.5f;
            numSpots++;
        }
    }
    if (width > 2) {
        for (int32 i = 1; i <= width - 2; i++) {
            if (PlaceFurniture(unit, i, depth1, 0.0f, 1, 0, &w, &d, 0)) {
                spotsY[numSpots] = static_cast<float>(depth1) + 0.5f;
                spotsRot[numSpots] = 0.0f;
                spotsX[numSpots] = static_cast<float>(i) + 0.5f;
                numSpots++;
            }
            if (i == width - 2) break;
        }
    }
    while (rightLen < depth - 2) {
        rightLen++;
        if (PlaceFurniture(unit, width1, rightLen, 0.0f, 1, 3, &w, &d,
                           0)) {
            spotsX[numSpots] = static_cast<float>(width1) + 0.5f;
            spotsRot[numSpots] = 270.0f;
            spotsY[numSpots] = static_cast<float>(rightLen) + 0.5f;
            numSpots++;
        }
    }
    Furniture_c* topUnit =
        g_furnitureMan.GetFurniture(4, 10, -1, m_box->m_status);
    // batch51 TERAMATI disasm 0x532554: rand tanpa
    // syarat sebelum cek leftCorner (cbz sesudah rand).
    int32 topRoll = std::rand();
    if (leftCorner && (topRoll & 1)) {
        PlaceObject(1, topUnit, 0.5f,
                    static_cast<float>(depth) - 0.5f, 1.05f,
                    45.0f);
    } else if (rightCorner) {
        PlaceObject(1, topUnit,
                    static_cast<float>(width) - 0.5f,
                    static_cast<float>(depth) - 0.5f, 1.05f,
                    315.0f);
    }
    if (numSpots > 0) {
        int32 first = RandScaled(static_cast<float>(numSpots));
        used[first] = 1.0f;
        int32 second =
            static_cast<int32>(RandScaled(static_cast<float>(numSpots)));
        if (used[second] == 1.0f) {
            // batch52 TERAMATI disasm 0x532638..0x532678:
            // rand dulu, cek tries sesudahnya; jalur
            // jenuh mengonsumsi 30 rand lalu second=-1.
            // Pola lama hanya 29 rand dan tak pernah
            // mencapai tries==0x1E.
            int32 tries = 0;
            for (;;) {
                second = RandScaled(static_cast<float>(numSpots));
                if (tries > 0x1C) {
                    second = -1;
                    break;
                }
                ++tries;
                if (used[second] != 1.0f)
                    break;
            }
        }
        int32 density = ClutterDensity(m_box->m_status);
        for (int32 i = 0; i < numSpots; i++) {
            if (used[i] == 0.0f && RandScaled(100.0f) < density) {
                Furniture_c* clutter = g_furnitureMan.GetFurniture(
                    8, 4 - (std::rand() & 1), -1, m_box->m_status);
                if (clutter) {
                    PlaceObject(0, clutter, spotsX[i], spotsY[i], 1.05f,
                                spotsRot[i]);
                }
            }
        }
        if (first != -1) {
            Furniture_c* sink = g_furnitureMan.GetFurniture(
                4, 8, -1, m_box->m_status);
            PlaceObject(1, sink, spotsX[first], spotsY[first], 1.05f,
                        spotsRot[first]);
        }
        if (second != -1) {
            Furniture_c* cooker = g_furnitureMan.GetFurniture(
                4, 9, -1, m_box->m_status);
            PlaceObject(1, cooker, spotsX[second], spotsY[second], 1.05f,
                        spotsRot[second]);
        }
    }
}

void Interior_c::FurnishLounge() {
    SetTilesStatus(m_box->m_door - 1, 0, 2, 1, 7, 0);
    SetTilesStatus(m_box->m_door - 2, 0, 1, 1, 2, 0);
    SetTilesStatus(m_box->m_door + 1, 0, 1, 1, 2, 0);
    int32 corner = -1, x, y, w, d;
    int32 tvCorner = -1;
    if (PlaceFurnitureInCorner(2, 2, -1, 0.0f, 1, -1, 0, &corner, &x, &y,
                               &w, &d)) {
        Lounge_AddTV(corner, 0, 0, 0);
        tvCorner = corner;
    }
    SetCornerTiles(corner, 2, 2, 1);
    int32 depth2 = m_box->m_depth - 2;
    int32 width2 = m_box->m_width - 2;
    if (m_box->m_width > 2) {
        for (int32 i = 1; i <= width2; i++) {
            SetTilesStatus(i, depth2, 1, 1, 3, 0);
            SetTilesStatus(i, 1, 1, 1, 3, 0);
            if (i == width2) break;
        }
    }
    if (m_box->m_depth > 2) {
        for (int32 i = 1; i <= depth2; i++) {
            SetTilesStatus(1, i, 1, 1, 3, 0);
            SetTilesStatus(width2, i, 1, 1, 3, 0);
            if (i == depth2) break;
        }
    }
    AddGotoPt(1, 1, 0.0f, 0.0f);
    AddGotoPt(1, depth2, 0.0f, 0.0f);
    AddGotoPt(width2, 1, 0.0f, 0.0f);
    AddGotoPt(width2, depth2, 0.0f, 0.0f);
    SetCornerTiles(0, 2, 2, 0);
    SetCornerTiles(2, 2, 2, 0);
    SetCornerTiles(1, 2, 2, 0);
    SetCornerTiles(3, 2, 2, 0);
    m_style = static_cast<int8>(
        g_furnitureMan.GetRandomId(2, 0, m_box->m_status));
    int32 dir, along;
    CEntity* sofa = PlaceFurnitureOnWall(
        2, 0, m_style, 0.0f, 1, -1, -1, 0, &dir, &along, nullptr,
        nullptr, nullptr, nullptr);
    if (sofa) {
        Lounge_AddSofaInfo(dir, along, sofa);
        if (!PlaceFurnitureOnWall(2, 4, -1, 0.0f, 1, dir, along, 2,
                                  nullptr, nullptr, nullptr, nullptr,
                                  nullptr, nullptr)) {
            PlaceFurnitureOnWall(2, 4, -1, 0.0f, 1, dir, along, 3,
                                 nullptr, nullptr, nullptr, nullptr,
                                 nullptr, nullptr);
        }
    }
    for (int32 i = 0; i < 2; i++) {
        CEntity* chair = PlaceFurnitureOnWall(
            2, 1, m_style, 0.0f, 1, -1, -1, 0, &dir, &along, nullptr,
            nullptr, nullptr, nullptr);
        if (chair) {
            Lounge_AddChairInfo(dir, along, chair);
        }
    }
    if (m_box->m_width + m_box->m_depth > 14) {
        CEntity* chair = PlaceFurnitureOnWall(
            2, 1, m_style, 0.0f, 1, -1, -1, 0, &dir, &along, nullptr,
            nullptr, nullptr, nullptr);
        if (chair) {
            Lounge_AddChairInfo(dir, along, chair);
        }
    }
    // Clear corner markers except the TV corner.
    for (int32 c = 0; c < 4; c++) {
        if (c != tvCorner) {
            SetCornerTiles(c, 2, 0, 0);
        }
    }
    if (PlaceFurnitureOnWall(2, 6, -1, 0.0f, 1, -1, -1, 0, &dir, nullptr,
                             &x, &y, nullptr, nullptr)) {
        PlaceTableItem(this, 2, 8, dir, x, y);
    }
    PlaceFurnitureOnWall(2, 5, -1, 0.0f, 1, -1, -1, 0, nullptr, nullptr,
                         nullptr, nullptr, nullptr, nullptr);
    PlaceFurnitureOnWall(8, 0, -1, 0.0f, 1, -1, -1, 0, nullptr, nullptr,
                         nullptr, nullptr, nullptr, nullptr);
    PlaceFurnitureOnWall(8, 0, -1, 0.0f, 1, -1, -1, 0, nullptr, nullptr,
                         nullptr, nullptr, nullptr, nullptr);
    int32 density = ClutterDensity(m_box->m_status);
    PlaceClutter(this, density, 2, 2, 2, 2, 2, 60.0f);
    PlaceClutter(this, density, 5, 1, 1, 1, 1, 100.0f);
    PlaceClutter(this, density, 4, 1, 1, 1, 1, 100.0f);
    PlaceCentrePiece(this);
    if (m_box->m_width > 1) {
        for (int32 i = 0; i < m_box->m_width - 1; i++) {
            if ((GetTileStatus(i, 0) | 2) == 2) {
                AddInteriorInfo(2, static_cast<float>(i), 0.0f, 2,
                                nullptr);
            }
            if ((GetTileStatus(i, m_box->m_depth - 1) | 2) == 2) {
                AddInteriorInfo(
                    2, static_cast<float>(i),
                    static_cast<float>(m_box->m_depth - 1), 0, nullptr);
            }
        }
    }
    if (m_box->m_depth > 3) {
        for (int32 i = 1; i < m_box->m_depth - 2; i++) {
            if ((GetTileStatus(0, i) | 2) == 2) {
                AddInteriorInfo(2, 0.0f, static_cast<float>(i), 1,
                                nullptr);
            }
            if ((GetTileStatus(m_box->m_width - 1, i) | 2) == 2) {
                AddInteriorInfo(
                    2, static_cast<float>(m_box->m_width - 1),
                    static_cast<float>(i), 3, nullptr);
            }
        }
    }
}

void Interior_c::Lounge_AddTV(int32 corner, int32, int32, int32) {
    // batch49 TERAMATI disasm 0x5333E4: sesudah TV ada
    // penempatan kedua di tile sebelahnya sepanjang
    // dinding, subGroup 7/9 menurut rand()&1 (PLT rand
    // 0x229460, tbnz bit0). Rev lama hilang seluruhnya.
    float x = 0.5f, y = 0.5f, x2 = 0.5f, y2 = 0.5f;
    switch (corner) {
    case 0:
        y = static_cast<float>(m_box->m_depth) - 0.5f;
        x2 = 1.5f;
        y2 = y;
        AddInteriorInfo(0, 1.0f, static_cast<float>(m_box->m_depth) - 2.0f,
                        -1, nullptr);
        break;
    case 1:
        y2 = 1.5f;
        AddInteriorInfo(0, 1.0f, 1.0f, -1, nullptr);
        break;
    case 2:
        x = static_cast<float>(m_box->m_width) - 0.5f;
        x2 = x - 1.0f;
        AddInteriorInfo(0, static_cast<float>(m_box->m_width) - 2.0f,
                        1.0f, -1, nullptr);
        break;
    case 3:
        x = static_cast<float>(m_box->m_width) - 0.5f;
        y = static_cast<float>(m_box->m_depth) - 0.5f;
        x2 = x;
        y2 = y - 1.0f;
        AddInteriorInfo(0, static_cast<float>(m_box->m_width) - 2.0f,
                        static_cast<float>(m_box->m_depth) - 2.0f, -1,
                        nullptr);
        break;
    default:
        break;
    }
    Furniture_c* furn =
        g_furnitureMan.GetFurniture(2, 3, -1, m_box->m_status);
    PlaceObject(1, furn, x, y, 0.5f,
                static_cast<float>(corner & 3) * 90.0f + 45.0f);
    Furniture_c* furn2 = g_furnitureMan.GetFurniture(
        2, (std::rand() & 1) ? 7 : 9, -1, m_box->m_status);
    PlaceObject(1, furn2, x2, y2, 0.5f,
                static_cast<float>(corner & 3) * 90.0f + 45.0f);
}

void Interior_c::Lounge_AddHifi(int32 dir, int32 x, int32 y, int32) {
    float fx = static_cast<float>(x);
    float fy = static_cast<float>(y);
    if ((dir | 2) == 2) {
        fx += 0.5f;
    } else if ((dir | 2) == 3) {
        fy += 0.5f;
    }
    Furniture_c* furn =
        g_furnitureMan.GetFurniture(2, 8, -1, m_box->m_status);
    PlaceObject(1, furn, fx + 0.5f, fy + 0.5f, 0.5f,
                static_cast<float>(dir & 3) * 90.0f);
}

void Interior_c::Lounge_AddSofaInfo(int32 dir, int32 along,
                                    CEntity* entity) {
    if (static_cast<uint32>(dir) > 3) {
        return;
    }
    int32 infoDir = (dir + 2) & 3;
    float x, y;
    switch (dir) {
    case 0:
        x = static_cast<float>(along) + 0.5f;
        y = static_cast<float>(m_box->m_depth - 2);
        AddInteriorInfo(1, x, y, infoDir, entity);
        x += 1.0f;
        break;
    case 1:
        x = 1.0f;
        y = static_cast<float>(along) + 0.5f;
        AddInteriorInfo(1, x, y, infoDir, entity);
        y += 1.0f;
        break;
    case 2:
        x = static_cast<float>(along) + 0.5f;
        y = 1.0f;
        AddInteriorInfo(1, x, y, infoDir, entity);
        x += 1.0f;
        break;
    default:
        x = static_cast<float>(m_box->m_width - 2);
        y = static_cast<float>(along) + 0.5f;
        AddInteriorInfo(1, x, y, infoDir, entity);
        y += 1.0f;
        break;
    }
    AddInteriorInfo(1, x, y, infoDir, entity);
}

void Interior_c::Lounge_AddChairInfo(int32 dir, int32 along,
                                     CEntity* entity) {
    if (static_cast<uint32>(dir) > 3) {
        return;
    }
    float x, y;
    switch (dir) {
    case 0:
        x = static_cast<float>(along) + 0.5f;
        y = static_cast<float>(m_box->m_depth - 2);
        break;
    case 1:
        x = 1.0f;
        y = static_cast<float>(along) + 0.5f;
        break;
    case 2:
        x = static_cast<float>(along) + 0.5f;
        y = 1.0f;
        break;
    default:
        x = static_cast<float>(m_box->m_width - 2);
        y = static_cast<float>(along) + 0.5f;
        break;
    }
    AddInteriorInfo(1, x, y, (dir + 2) & 3, entity);
}

void Interior_c::FurnishOffice() {
    SetTilesStatus(0, 0, 2, 2, 2, 0);
    SetTilesStatus(0, m_box->m_depth - 2, 2, 2, 2, 0);
    SetTilesStatus(m_box->m_width - 2, 0, 2, 2, 2, 0);
    SetTilesStatus(m_box->m_width - 2, m_box->m_depth - 2, 2, 2, 2, 0);
    m_style = static_cast<int8>(
        g_furnitureMan.GetRandomId(1, 0, m_box->m_status));
    m_style2 = static_cast<int8>(
        g_furnitureMan.GetRandomId(1, 1, m_box->m_status));
    Office_FurnishEdges();
    Office_FurnishCenter();
}

void Interior_c::Office_FurnishCenter() {
    if (m_box->m_width <= 11 || m_box->m_depth <= 6) {
        return;
    }
    int32 innerW = m_box->m_width - 6;
    int32 innerD = m_box->m_depth - 6;
    int32 remD = innerD % 6;
    int32 remW = innerW % 6;
    if (remD < 0) remD++;
    if (remW < 0) remW++;
    for (int32 i = 0; i < innerW / 6; i++) {
        if (m_box->m_depth > 11) {
            int32 y = remD >> 1;
            for (int32 j = 0; j < innerD / 6; j++) {
                y += 6;
                Office_PlaceDeskQuad(0, (remW >> 1) + 6 + i * 6, y,
                                     m_style);
            }
        }
    }
}

void Interior_c::Office_FurnishEdges() {
    int32 depth3 = m_box->m_depth - 3;
    int32 width3 = m_box->m_width - 3;
    if (m_box->m_width > 4) {
        for (int32 i = 0; i < m_box->m_width - 4; i++) {
            SetTilesStatus(i + 2, depth3, 1, 1, 3, 0);
            SetTilesStatus(i + 2, 2, 1, 1, 3, 0);
        }
    }
    if (m_box->m_depth > 4) {
        for (int32 i = 0; i < m_box->m_depth - 4; i++) {
            SetTilesStatus(2, i + 2, 1, 1, 3, 0);
            SetTilesStatus(width3, i + 2, 1, 1, 3, 0);
        }
    }
    AddGotoPt(2, 2, 0.5f, 0.5f);
    AddGotoPt(2, depth3, 0.5f, -0.5f);
    AddGotoPt(width3, 2, -0.5f, 0.5f);
    AddGotoPt(width3, depth3, -0.5f, -0.5f);
    int32 width1 = m_box->m_width - 1;
    int32 depth1 = m_box->m_depth - 1;
    SetTilesStatus(m_box->m_door - 2, 0, 4, 2, 7, 0);
    if (m_box->m_width > 2) {
        for (int32 x = 1; x < width1;) {
            x += Office_PlaceEdgeDesks(0, x, 0, 2, 2);
        }
        for (int32 x = 1; x < width1;) {
            x += Office_PlaceEdgeDesks(0, x, depth1, 0, 0);
        }
    }
    if (m_box->m_depth > 2) {
        for (int32 y = 1; y <= m_box->m_depth - 2;) {
            y += Office_PlaceEdgeDesks(0, 0, y, 1, 1);
        }
        for (int32 y = 1; y <= m_box->m_depth - 2;) {
            y += Office_PlaceEdgeDesks(0, width1, y, 3, 3);
        }
    }
    if (m_box->m_width > 2) {
        for (int32 x = 1; x < width1;) {
            x += Office_PlaceEdgeFillers(-1, x, 0, 2, 0);
        }
        for (int32 x = 1; x < width1;) {
            x += Office_PlaceEdgeFillers(-1, x, depth1, 0, 0);
        }
    }
    if (m_box->m_depth > 2) {
        for (int32 y = 1; y <= m_box->m_depth - 2;) {
            y += Office_PlaceEdgeFillers(-1, 0, y, 1, 0);
        }
        for (int32 y = 1; y <= m_box->m_depth - 2;) {
            y += Office_PlaceEdgeFillers(-1, width1, y, 3, 0);
        }
    }
}

int32 Interior_c::Office_PlaceEdgeDesks(int32, int32 x, int32 y,
                                        int32 dir, int32 deskDir) {
    int32 roll1 = RandScaled(100.0f);
    int32 roll2 = RandScaled(40.0f);
    int32 emptyDir = (dir | 2) == 2 ? 1 : 2;
    int32 empty = GetNumEmptyTiles(x, y, emptyDir, 1);
    if (empty <= 1) {
        return 1;
    }
    int32 count = empty >> 1;
    if (RandScaled(2.0f) + 2 <= count) {
        count = RandScaled(2.0f) + 2;
    }
    if (roll2 + 0x1E < roll1) {
        return 1;
    }
    int32 advance = 0;
    for (int32 i = 0; i < count; i++) {
        int32 deskX, deskY;
        switch (deskDir) {
        case 0: deskX = advance + x; deskY = y - 1; break;
        case 1: deskX = x; deskY = advance + y; break;
        case 2: deskX = advance + x; deskY = y; break;
        case 3: deskX = x - 1; deskY = advance + y; break;
        default: continue;
        }
        advance += Office_PlaceDesk(deskX, deskY, (dir + 2) & 3, 0, 0,
                                    m_style);
    }
    return advance + 1;
}

int32 Interior_c::Office_PlaceDesk(int32 x, int32 y, int32 dir, int32,
                                   uint8, int32 style) {
    int32 deskX = x + (dir == 1 ? 1 : 0);
    int32 deskY = y + (dir == 2 ? 1 : 0);
    int32 placeDir = (dir + 2) & 3;
    Furniture_c* desk =
        g_furnitureMan.GetFurniture(1, 0, static_cast<int16>(style),
                                    m_box->m_status);
    int32 w, d;
    if (!PlaceFurniture(desk, deskX, deskY, 0.0f, 1, placeDir, &w, &d,
                        0)) {
        return 1;
    }
    int32 chairX, chairY, markX, markY;
    if (dir == 2) {
        chairX = x + 1; chairY = y; markX = x; markY = y;
    } else if (dir == 0) {
        // batch50 TERAMATI disasm 0x535794: chair (x,y+1),
        // mark (x+1,y+1); rev lama chairX=x+1.
        chairX = x; chairY = y + 1; markX = x + 1; markY = y + 1;
    } else if (dir == 3) {
        chairX = x + 1; chairY = y + 1; markX = x + 1; markY = y;
    } else if (dir == 1) {
        // batch50 TERAMATI disasm 0x5357A4: chair (x,y),
        // mark (x,y+1); rev lama chairY=y+1.
        chairX = x; chairY = y; markX = x; markY = y + 1;
    } else {
        chairX = x; chairY = y; markX = x; markY = y;
    }
    Furniture_c* chair =
        g_furnitureMan.GetFurniture(1, 1, m_style2, m_box->m_status);
    CEntity* chairEntity =
        PlaceFurniture(chair, chairX, chairY, 0.0f, 1, placeDir, &w, &d,
                       1);
    float infoX = static_cast<float>(chairX);
    float infoY = static_cast<float>(chairY);
    if (placeDir == 0) {
        infoY -= 0.5f;
    } else if (placeDir == 1) {
        infoX += 0.5f;
    } else if (placeDir == 3) {
        infoX -= 0.5f;
    } else {
        infoY += 0.5f;
    }
    AddInteriorInfo(6, infoX, infoY, dir & 3, chairEntity);
    SetTilesStatus(markX, markY, 1, 1, 2, 1);
    return 2;
}

int32 Interior_c::Office_PlaceEdgeFillers(int32 subGroup, int32 x,
                                          int32 y, int32 dir, int32) {
    int32 roll = RandScaled(100.0f);
    int32 emptyDir = (dir | 2) == 2 ? 1 : 2;
    if (GetNumEmptyTiles(x, y, emptyDir, 1) < 1) {
        return 1;
    }
    int32 infoX = x, infoY = y;
    switch (dir) {
    case 0: infoY = y - 1; break;
    case 1: infoX = x + 1; break;
    case 2: infoY = y + 1; break;
    case 3: infoX = x - 1; break;
    default: break;
    }
    Furniture_c* furn = nullptr;
    int32 placeDir = dir;
    if (subGroup == -1) {
        static bool placedWater = false; // function-local in original
        if (roll > 0x5A && !placedWater) {
            furn = g_furnitureMan.GetFurniture(1, 2, -1, m_box->m_status);
            if (furn) {
                AddInteriorInfo(7, static_cast<float>(infoX),
                                static_cast<float>(infoY), (dir + 2) & 3,
                                nullptr);
            }
            placedWater = true;
        } else if (roll < 0x4C) {
            if (roll < 0x1A) {
                return 1;
            }
            furn = g_furnitureMan.GetFurniture(1, 3, -1, m_box->m_status);
            if (furn) {
                AddInteriorInfo(7, static_cast<float>(infoX),
                                static_cast<float>(infoY), (dir + 2) & 3,
                                nullptr);
            }
        } else {
            placeDir = RandScaled(5.0f);
            furn = g_furnitureMan.GetFurniture(8, 0, -1, m_box->m_status);
        }
    } else {
        furn = g_furnitureMan.GetFurniture(1, subGroup, -1,
                                           m_box->m_status);
    }
    int32 w, d;
    PlaceFurniture(furn, x, y, 0.0f, 1, placeDir, &w, &d, 0);
    return w;
}

int32 Interior_c::Office_PlaceDeskQuad(int32, int32 x, int32 y,
                                       int32 style) {
    Office_PlaceDesk(x, y - 2, 2, 0, 0, style);
    Office_PlaceDesk(x, y, 0, 0, 0, style);
    Office_PlaceDesk(x - 2, y, 0, 0, 0, style);
    Office_PlaceDesk(x - 2, y - 2, 2, 0, 0, style);
    SetTilesStatus(x - 3, y - 3, 6, 1, 3, 0);
    SetTilesStatus(x - 3, y + 2, 6, 1, 3, 0);
    SetTilesStatus(x - 3, y - 2, 1, 4, 3, 0);
    SetTilesStatus(x + 2, y - 2, 1, 4, 3, 0);
    return 6;
}

void Interior_c::FurnishShop(int32 subType) {
    m_shopSubType = static_cast<int8>(subType);
    if (m_box->m_door < 7 &&
        static_cast<int32>(m_box->m_width) - m_box->m_door < 6) {
        return;
    }
    SetTilesStatus(0, 0, 1, 1, 2, 0);
    SetTilesStatus(0, m_box->m_depth - 1, 1, 1, 2, 0);
    SetTilesStatus(m_box->m_width - 1, 0, 1, 1, 2, 0);
    SetTilesStatus(m_box->m_width - 1, m_box->m_depth - 1, 1, 1, 2, 0);
    Shop_PlaceFixedUnits();
    Shop_FurnishEdges();
    Shop_FurnishAisles();
}

void Interior_c::Shop_PlaceFixedUnits() {
    if (m_box->m_door == -1) {
        return;
    }
    SetTilesStatus(m_box->m_door - 1, 0, 2, 1, 7, 0);
    int32 rightSpace = static_cast<int32>(m_box->m_width) - m_box->m_door;
    float counterX = 0.0f;
    bool place = true;
    uint8 leftSide = 0;
    if (m_box->m_door >= 8 && rightSpace >= 8) {
        leftSide = static_cast<uint8>(std::rand() & 1);
    } else if (m_box->m_door < 8 && rightSpace < 8) {
        place = false;
    } else {
        leftSide = rightSpace < 8 ? 1 : 0;
    }
    if (place) {
        counterX = static_cast<float>(Shop_PlaceCounter(leftSide));
    }
    AddInteriorInfo(9, counterX, 2.0f, 0, nullptr);
    AddInteriorInfo(10, counterX, 0.0f, 2, nullptr);
}

int32 Interior_c::Shop_PlaceCounter(uint8 leftSide) {
    Furniture_c* counter =
        g_furnitureMan.GetFurniture(0, 12, -1, m_box->m_status);
    Furniture_c* till =
        g_furnitureMan.GetFurniture(0, 13, -1, m_box->m_status);
    int32 tillDir = RandScaled(4.0f);
    int32 door = m_box->m_door;
    int32 w, d;
    if (!leftSide) {
        PlaceFurniture(counter, door + 2, 1, 0.0f, 1, 0, &w, &d, 0);
        SetTilesStatus(door + 2, 0, w + 1, 1, 2, 0);
        PlaceFurniture(till, door - 2, 0, 0.0f, 1, tillDir, &w, &d, 1);
        return door + 4;
    }
    PlaceFurniture(counter, door - 5, 1, 0.0f, 1, 0, &w, &d, 0);
    SetTilesStatus(door - 6, 0, w + 1, 1, 2, 0);
    PlaceFurniture(till, door + 1, 0, 0.0f, 1, tillDir, &w, &d, 1);
    return door - 3;
}

int32 Interior_c::Shop_GetRandomUnitType() {
    int32 roll = RandScaled(100.0f);
    if (roll > 0x32) return 0;
    if (roll > 0x19) return 3;
    return roll < 0x0B ? 9 : 6;
}

void Interior_c::Shop_AddShelfInfo(int32 x, int32 y, int32 dir) {
    static int32 lastPlacement = 0; // function-local in original
    if (lastPlacement > 1 && RandScaled(100.0f) > 0x3C) {
        AddInteriorInfo(8, static_cast<float>(x), static_cast<float>(y),
                        dir, nullptr);
        lastPlacement = 0;
    }
    lastPlacement++;
}

void Interior_c::Shop_FurnishEdges() {
    // batch53 TERAMATI disasm 0x535E58/0x535E5C:
    // width/depth dimuat sekali ke w24/w25 di awal;
    // pemakaian berikutnya dari register itu.
    const int32 width = m_box->m_width;
    const int32 depth = m_box->m_depth;
    int32 width1 = width - 1;
    int32 depth2 = depth - 2;
    // batch50 TERAMATI disasm 0x535E60/0x535EF0/0x535F6C:
    // GetRandomUnitType (rand) dipanggil tanpa syarat
    // sebelum cek width/depth tiap dinding.
    {
        int32 type = Shop_GetRandomUnitType();
        if (width > 2) {
            for (int32 x = 1; x < width1;) {
                x += Shop_PlaceEdgeUnits(type, x,
                                         depth - 1, 0);
            }
        }
    }
    {
        int32 type = Shop_GetRandomUnitType();
        if (depth > 2) {
            for (int32 y = 1; y <= depth2;) {
                y += Shop_PlaceEdgeUnits(type, 0, y, 1);
            }
        }
        type = Shop_GetRandomUnitType();
        if (depth > 2) {
            for (int32 y = 1; y <= depth2;) {
                y += Shop_PlaceEdgeUnits(type, width1, y, 3);
            }
        }
    }
    if (width > 2) {
        for (int32 x = 1; x < width - 1; x++) {
            if (m_box->m_tDoorStart == -1 || x < m_box->m_tDoorStart ||
                m_box->m_tDoorEnd < x) {
                Shop_AddShelfInfo(x, depth2, 2);
            }
            if (GetTileStatus(x, 1) == 0) {
                // batch50 TERAMATI disasm 0x5360A0: tanpa
                // return, loop lanjut.
                SetTilesStatus(x, 1, 1, 1, 2, 0);
            }
        }
    }
    if (depth > 4) {
        for (int32 y = 2; y < depth - 2; y++) {
            if (m_box->m_lDoorStart == -1 || y < m_box->m_lDoorStart ||
                m_box->m_lDoorEnd < y) {
                Shop_AddShelfInfo(1, y, 3);
            }
            if (m_box->m_rDoorStart == -1 || y < m_box->m_rDoorStart ||
                m_box->m_rDoorEnd < y) {
                Shop_AddShelfInfo(width - 2, y, 1);
            }
        }
    }
    if (width > 4) {
        for (int32 x = 2; x < width - 2; x++) {
            if (GetTileStatus(x, 2) == 0) {
                // batch50 TERAMATI disasm 0x536224: tanpa
                // return, loop lanjut.
                SetTilesStatus(x, 2, 1, 1, 2, 0);
            }
            SetTilesStatus(x, depth - 3, 1, 1, 3, 0);
        }
    }
    // batch53 TERAMATI disasm 0x536274..0x5362C4 +
    // A/B batch52 fabdiff: depth>=7 loop y=3..depth-4
    // SetTilesStatus(2,y)/(width-3,y) -- w20=width-3
    // sejak 0x535FF4, bukan width-1 (batch50 salah
    // baca); lalu selalu SetTilesStatus(3,3,width-6,1,3,0).
    if (depth >= 7) {
        for (int32 y = 3; y < depth - 3; y++) {
            SetTilesStatus(2, y, 1, 1, 3, 0);
            SetTilesStatus(width - 3, y, 1, 1, 3, 0);
        }
    }
    SetTilesStatus(3, 3, width - 6, 1, 3, 0);
}

int32 Interior_c::Shop_PlaceEdgeUnits(int32 unitType, int32 x, int32 y,
                                      int32 dir) {
    int32 emptyDir = (dir | 2) == 2 ? 1 : 2;
    int32 empty = GetNumEmptyTiles(x, y, emptyDir, 1);
    if (empty < 2) {
        return 1;
    }
    // batch51 TERAMATI disasm 0x536938 csinc
    // w24,w9,w8,ne = diff!=1 ? w9 : w8+1, w9=roll+2:
    // diff==1 -> roll+1, lain -> roll+2 (batch50 salah
    // baca csinc sebagai +1 di kedua cabang; A/B
    // batch50 orig length roll+2 di dua case).
    int32 roll = RandScaled(3.0f);
    int32 length;
    if (empty == 3) {
        length = 3;
    } else if (empty - (roll + 2) < 0) {
        length = empty;
    } else if (empty - (roll + 2) == 1) {
        length = roll + 1;
    } else {
        length = roll + 2;
    }
    if (unitType == -1) {
        unitType = 9;
    }
    Shop_Place3PieceUnit(unitType, x, y, dir, length);
    return length;
}

uint8 Interior_c::Shop_Place3PieceUnit(int32 unitType, int32 x, int32 y,
                                       int32 dir, int32 length) {
    Furniture_c* first;
    Furniture_c* middle;
    Furniture_c* last;
    if ((dir | 1) == 3) {
        first = g_furnitureMan.GetFurniture(m_shopSubType, unitType + 1,
                                            -1, m_box->m_status);
        last = g_furnitureMan.GetFurniture(m_shopSubType, unitType,
                                           Furn(first).id,
                                           m_box->m_status);
    } else {
        first = g_furnitureMan.GetFurniture(m_shopSubType, unitType, -1,
                                            m_box->m_status);
        last = g_furnitureMan.GetFurniture(m_shopSubType, unitType + 1,
                                           Furn(first).id,
                                           m_box->m_status);
    }
    middle = g_furnitureMan.GetFurniture(m_shopSubType, unitType + 2,
                                         Furn(first).id, m_box->m_status);
    int32 w, d;
    PlaceFurniture(first, x, y, 0.0f, 1, dir, &w, &d, 0);
    if ((dir | 2) == 2) {
        x += w;
        for (int32 i = 2; i < length; i++) {
            PlaceFurniture(middle, x, y, 0.0f, 1, dir, &w, &d, 0);
            x += w;
        }
    } else {
        y += d;
        for (int32 i = 2; i < length; i++) {
            PlaceFurniture(middle, x, y, 0.0f, 1, dir, &w, &d, 0);
            y += d;
        }
    }
    PlaceFurniture(last, x, y, 0.0f, 1, dir, &w, &d, 0);
    return 1;
}

void Interior_c::Shop_FurnishAisles() {
    // Badan penuh dari disassembly orig 0x536314 (848 byte);
    // versi sebelumnya hanya AddGotoPt pertama. Switch
    // i % 4 terverifikasi dari jump table 0x754BD4
    // (case 0/1/2/3 -> 0x53645C/0x5364A8/0x5364E8/0x536574),
    // GetRandomUnitType dan AddShelfInfo ter-inline di orig
    // (static lastPlacement yang sama, 0x889CD4).
    if (m_box->m_width < 7 || m_box->m_depth < 8) {
        return;
    }
    AddGotoPt(2, 3, -0.5f, -0.5f);
    AddGotoPt(2, m_box->m_depth - 3, -0.5f, 0.5f);
    for (int32 i = 0; i != m_box->m_width - 6; i++) {
        int32 type = Shop_GetRandomUnitType();
        int32 x = i + 3;
        switch (i % 4) {
        case 0:
            if (i == m_box->m_width - 7) {
                break;
            }
            {
                int32 y = 4;
                for (int32 n = 0; n < m_box->m_depth - 7; n++) {
                    y += Shop_PlaceEdgeUnits(type, x, y, 3);
                }
            }
            break;
        case 1: {
            int32 y = 4;
            for (int32 n = 0; n < m_box->m_depth - 7; n++) {
                y += Shop_PlaceEdgeUnits(type, x, y, 1);
            }
            break;
        }
        case 2:
            for (int32 j = 0; j < m_box->m_depth - 7; j++) {
                Shop_AddShelfInfo(x, j + 4, 3);
            }
            break;
        case 3:
            SetTilesStatus(x, 4, 1, m_box->m_depth - 7, 3, 0);
            AddGotoPt(x, 3, -0.5f, -0.5f);
            AddGotoPt(x, m_box->m_depth - 3, -0.5f, 0.5f);
            break;
        }
    }
    AddGotoPt(m_box->m_width - 3, 3, 0.5f, -0.5f);
    AddGotoPt(m_box->m_width - 3, m_box->m_depth - 3, 0.5f,
              0.5f);
}

void Interior_c::Shop_FurnishCeiling() {}

// ---- InteriorGroup_c ----

namespace {

// Common tail of the ped spawners: created-by, decision maker,
// interior task (task allocated after the decision maker call,
// as in the original).
template <typename MakeTask>
void InitInteriorPed(CPed* ped, MakeTask makeTask) {
    ped->SetCharCreatedBy(2);
    void* intelligence = At<void*>(ped, 0x538);
    reinterpret_cast<CPedIntelligence*>(intelligence)
        ->SetPedDecisionMakerType(7);
    CTask* task = makeTask();
    reinterpret_cast<CTaskManager*>(static_cast<char*>(intelligence) + 8)
        ->SetTask(task, 4, false);
}

CPed* SpawnInteriorPed(InteriorGroup_c* group, int32 modelId,
                       const CVector& pos, int32& slotIndex) {
    slotIndex = group->m_numPeds;
    CPed* ped = CPopulation::AddPed(
        static_cast<ePedType>(
            At<int32>(CModelInfo::ms_modelInfoPtrs[modelId], 0x54)),
        static_cast<uint32>(modelId), pos, false);
    group->m_pPeds[slotIndex] = ped;
    if (ped) {
        group->m_numPeds++;
    }
    return ped;
}

CVector GroupOrigin(InteriorGroup_c* group) {
    return *EntityMatrix(group->m_pEntity) * CVector(0.0f, 0.0f, 0.0f);
}

} // namespace

void InteriorGroup_c::Init(CEntity* entity, int32 groupId) {
    for (int32 i = 0; i < 8; i++) {
        m_pInteriors[i] = nullptr;
    }
    std::memset(m_pPeds, 0, 0x100); // peds + peds-to-remove
    m_pEntity = entity;
    m_groupId = static_cast<int8>(groupId);
    m_numInteriors = 0;
    At<uint16>(this, 0x170) = 0; // m_pathsSetup + m_pedsSetup
    At<uint16>(this, 0x68) = 0;  // m_isVisible + m_lastIsVisible
    m_animsReferenced = 0;
    // m_id/m_groupType/m_numPeds/m_pEntryExit untouched (quirk).
}

void InteriorGroup_c::Exit() {
    for (int32 i = 0; i < 8; i++) {
        if (m_pInteriors[i]) {
            m_pInteriors[i]->Exit();
            g_interiorMan.ReturnInteriorToPool(m_pInteriors[i]);
            // Slot not cleared (quirk).
        }
    }
    for (int32 i = 0; i < 16; i++) {
        if (m_pPeds[i]) {
            if (!m_pPeds[i]->IsPointerValid()) {
                InteriorManByte(0x5310 + i) = 0;
            } else {
                if (!m_pPeds[i]->IsAlive()) {
                    InteriorManByte(0x5310 + i) = 0;
                }
                CPopulation::RemovePed(m_pPeds[i]);
            }
            m_pPeds[i] = nullptr;
        }
    }
    m_numPeds = 0;
    ThePaths.RemoveInterior(
        static_cast<uint32>(static_cast<int32>(m_id)));
    DereferenceAnims();
}

void InteriorGroup_c::DereferenceAnims() {
    if (m_animsReferenced) {
        CAnimManager::RemoveAnimBlockRef(AnimBlockIndex(m_groupType));
        m_animsReferenced = 0;
    }
}

void InteriorGroup_c::ReferenceAnims() {
    if (m_animsReferenced) {
        return;
    }
    int32 index = AnimBlockIndex(m_groupType);
    if (CAnimManager::ms_aAnimBlocks[index].loaded == 1) {
        CAnimManager::AddAnimBlockRef(index);
        m_animsReferenced = 1;
    } else {
        // Inlined CStreaming::RequestModel in the original.
        CStreaming::RequestModel(index + 25575, 8);
    }
}

void InteriorGroup_c::Setup() {
    m_groupType = ContainsInteriorType(2)
                      ? 0
                      : (ContainsInteriorType(0) ||
                         ContainsInteriorType(6))
                            ? 1
                            : ContainsInteriorType(1) ? 2 : -1;
    ReferenceAnims();
}

void InteriorGroup_c::CalcIsVisible() {
    m_lastIsVisible = m_isVisible;
    m_isVisible = 0;
    // Orig 0x52FC34 reloads m_numInteriors (ldrsb +0x1B) after
    // every IsVisible call and compares i against the fresh
    // value; a plain loop lets the optimiser hoist it into a
    // countdown, so read it volatile per iteration (wave140).
    for (int32 i = 0;
         i < *reinterpret_cast<volatile int8*>(&m_numInteriors);
         i++) {
        // Null slot dereferences (quirk).
        if (m_pInteriors[i]->IsVisible()) {
            m_isVisible = 1;
            return;
        }
    }
}

void InteriorGroup_c::Update() {
    CalcIsVisible();
    if (!m_pathsSetup) {
        SetupPaths();
        if (!m_pathsSetup) {
            if (m_pedsSetup) {
                UpdatePeds();
            }
            ReferenceAnims();
            return;
        }
    }
    if (!m_pedsSetup) {
        if (!m_pEntryExit || !InteriorManByte(0x533A)) {
            ReferenceAnims();
            return;
        }
        SetupPeds();
    }
    UpdatePeds();
    ReferenceAnims();
}

void InteriorGroup_c::AddInterior(Interior_c* interior) {
    for (int32 i = 0; i < 8; i++) {
        if (!m_pInteriors[i]) {
            m_pInteriors[i] = interior;
            m_numInteriors++;
            return;
        }
    }
}

uint8 InteriorGroup_c::RemoveInterior(Interior_c* interior) {
    for (int32 i = 0; i < 8; i++) {
        if (m_pInteriors[i] == interior) {
            m_pInteriors[i] = nullptr;
            m_numInteriors--;
            break;
        }
    }
    for (int32 i = 0; i < 8; i++) {
        if (m_pInteriors[i]) {
            return 0;
        }
    }
    return 1;
}

Interior_c* InteriorGroup_c::GetRandomInterior() {
    int32 target = RandScaled(static_cast<float>(m_numInteriors));
    int32 seen = 0;
    for (int32 i = 0; i < 8; i++) {
        if (m_pInteriors[i]) {
            if (seen == target) {
                return m_pInteriors[i];
            }
            seen++;
        }
    }
    return nullptr;
}

int32 InteriorGroup_c::GetNumInteriorInfos(int32 type) {
    int32 count = 0;
    for (int32 i = 0; i < 8; i++) {
        Interior_c* interior = m_pInteriors[i];
        if (interior) {
            for (int32 j = 0; j < interior->m_numInteriorInfos; j++) {
                if (interior->m_interiorInfos[j].type == type) {
                    count++;
                }
            }
        }
    }
    return count;
}

uint8 InteriorGroup_c::FindInteriorInfo(int32 type,
                                        InteriorInfo_t** info,
                                        Interior_c** interior) {
    // 64-entry stack arrays, no bounds check (quirk).
    InteriorInfo_t* infos[64];
    Interior_c* interiors[64];
    int32 count = 0;
    for (int32 i = 0; i < 8; i++) {
        Interior_c* in = m_pInteriors[i];
        if (in) {
            for (int32 j = 0; j < in->m_numInteriorInfos; j++) {
                InteriorInfo_t& candidate = in->m_interiorInfos[j];
                if (candidate.type == type && !candidate.beingUsed) {
                    infos[count] = &candidate;
                    interiors[count] = in;
                    count++;
                }
            }
        }
    }
    if (count < 1) {
        *info = nullptr;
        *interior = nullptr;
        return 0;
    }
    int32 pick = RandScaled(static_cast<float>(count));
    *info = infos[pick];
    *interior = interiors[pick];
    return 1;
}

uint8 InteriorGroup_c::FindClosestInteriorInfo(
    int32 type, CVector pos, float maxDist, InteriorInfo_t** info,
    Interior_c** interior, float* dist) {
    InteriorInfo_t* bestInfo = nullptr;
    Interior_c* bestInterior = nullptr;
    float bestDist = 999999.0f;
    RwV3d pt{pos.x, pos.y, pos.z};
    for (int32 i = 0; i < 8; i++) {
        Interior_c* in = m_pInteriors[i];
        if (in && in->IsPtInside(&pt, 0.0f, 0.0f, 0.0f)) {
            for (int32 j = 0; j < in->m_numInteriorInfos; j++) {
                InteriorInfo_t& candidate = in->m_interiorInfos[j];
                if ((type == -1 || candidate.type == type) &&
                    !candidate.beingUsed) {
                    float dx = pos.x - candidate.pos.x;
                    float dy = pos.y - candidate.pos.y;
                    float dz = pos.z - candidate.pos.z;
                    float distSq = dy * dy + dx * dx + dz * dz;
                    if (distSq < maxDist * maxDist &&
                        distSq < bestDist) {
                        bestDist = distSq;
                        bestInfo = &candidate;
                        bestInterior = in;
                    }
                }
            }
        }
    }
    if (bestInfo) {
        *info = bestInfo;
        *interior = bestInterior;
        *dist = bestDist;
    }
    return bestInfo != nullptr;
}

CPed* InteriorGroup_c::GetPed(int32 index) {
    return m_pPeds[index]; // no bounds check (quirk)
}

void InteriorGroup_c::MarkPedForRemoval(CPed* ped) {
    for (int32 i = 0; i < 16; i++) {
        if (!m_pPedsToRemove[i]) {
            m_pPedsToRemove[i] = ped;
            return;
        }
    }
}

CEntity* InteriorGroup_c::GetEntity() { return m_pEntity; }

CEntryExit* InteriorGroup_c::GetEntryExitPtr() { return m_pEntryExit; }

uint8 InteriorGroup_c::ContainsInteriorType(int32 type) {
    for (int32 i = 0; i < 8; i++) {
        if (m_pInteriors[i] &&
            m_pInteriors[i]->m_box->m_type == type) {
            return 1;
        }
    }
    return 0;
}

void InteriorGroup_c::RemovePed(CPed* ped) {
    for (int32 i = 0; i < 16; i++) {
        if (m_pPeds[i] && m_pPeds[i] == ped) {
            CPopulation::RemovePed(ped);
            m_pPeds[i] = nullptr;
            m_numPeds--;
            return;
        }
    }
}

uint8 InteriorGroup_c::ArePathsLoaded() {
    void* colModel = At<void*>(
        CModelInfo::ms_modelInfoPtrs[m_pEntity->m_nModelIndex], 0x30);
    float minX = 999999.0f, minY = 999999.0f;
    float maxX = -999999.0f, maxY = -999999.0f;
    for (int32 i = 0; i < 8; i++) {
        // batch48 disasm 0x531434: array corner orig
        // bit1=y, bit2=x (rev lama terbalik).
        // batch50 TERAMATI disasm 0x531434: tabel corner
        // x=bit1, z=bit2, y=bit0^bit1 (Gray); rev lama
        // y=bit0 -> corner2 y min, orig max.
        CVector corner(
            At<float>(colModel, (i & 2) ? 0x0C : 0x00),
            At<float>(colModel,
                      ((i & 1) ^ ((i >> 1) & 1)) ? 0x10 : 0x04),
            At<float>(colModel, (i & 4) ? 0x14 : 0x08));
        CVector world = *EntityMatrix(m_pEntity) * corner;
        if (world.x < minX) minX = world.x;
        if (world.x > maxX) maxX = world.x;
        if (world.y < minY) minY = world.y;
        if (world.y > maxY) maxY = world.y;
    }
    return ThePaths.AreNodesLoadedForArea(minX, maxX, minY, maxY) & 1;
}

void InteriorGroup_c::SetupPaths() {
    if (!ArePathsLoaded()) {
        return;
    }
    ThePaths.StartNewInterior(
        static_cast<uint32>(static_cast<int32>(m_id)));
    int32 base[8] = {};
    int32 gotoTotal = 0;
    int32 addedTotal = 0;
    for (int32 i = 0; i < 8; i++) {
        Interior_c* interior = m_pInteriors[i];
        if (interior) {
            base[i] = gotoTotal;
            int32 numGoto = interior->m_numGotoPts;
            if (numGoto > 2) {
                auto addGoto = [interior](int32 index) {
                    const RwV3d& pos = interior->m_gotoPts[index].pos;
                    ThePaths.AddNodeToNewInterior(
                        pos.x, pos.y, pos.z, false, -1, -1, -1, -1, -1,
                        -1);
                };
                addGoto(0);
                // Second node index counts added nodes, targets
                // count goto pts: they diverge after an interior
                // with <= 2 goto pts (quirk).
                int32 secondNode = addedTotal + 1;
                addGoto(1);
                ThePaths.AddInteriorLink(secondNode, gotoTotal);
                for (int32 j = 2; j < numGoto; j++) {
                    addGoto(j);
                    ThePaths.AddInteriorLink(addedTotal + j,
                                             gotoTotal + j - 2);
                    if (j & 1) {
                        ThePaths.AddInteriorLink(addedTotal + j,
                                                 gotoTotal + j - 1);
                    }
                }
                addedTotal += numGoto;
            }
            // Total rises even when no nodes were added (quirk).
            gotoTotal += numGoto;
        }
    }
    int32 nextNode = gotoTotal;
    int32 pendingNodes[16];
    RwV3d pendingPos[16];
    uint8 pendingUsed[16];
    int32 numPending = 0;
    for (int32 i = 0; i < 8; i++) {
        Interior_c* interior = m_pInteriors[i];
        if (!interior) {
            continue;
        }
        const CInteriorAttr& box = *interior->m_box;
        bool haveDoor = false;
        int32 innerNode[4] = {-1, -1, -1, -1};
        const int8 doorStart[4] = {box.m_door, box.m_lDoorStart,
                                   box.m_tDoorStart, box.m_rDoorStart};
        for (int32 side = 0; side < 4; side++) {
            if (doorStart[side] < 0) {
                continue;
            }
            const GotoPt_t& inner = interior->m_exitPts[side * 2];
            const GotoPt_t& outer = interior->m_exitPts[side * 2 + 1];
            int32 innerIndex = nextNode;
            int32 outerIndex = nextNode + 1;
            nextNode += 2;
            innerNode[side] = innerIndex;
            CNodeAddress addr = ThePaths.AddNodeToNewInterior(
                inner.pos.x, inner.pos.y, inner.pos.z, false, -1, -1,
                -1, -1, -1, -1);
            // Door side tests > -1, other sides != -1 (quirk).
            if (side == 0 ? inner.link1 > -1 : inner.link1 != -1) {
                ThePaths.AddInteriorLink(innerIndex,
                                         base[i] + inner.link1);
            }
            if (side == 0 ? inner.link2 > -1 : inner.link2 != -1) {
                ThePaths.AddInteriorLink(innerIndex,
                                         base[i] + inner.link2);
            }
            if (!haveDoor) {
                interior->m_doorAddr = addr;
                interior->m_doorPos = inner.pos;
                haveDoor = true;
            }
            ThePaths.AddNodeToNewInterior(
                outer.pos.x, outer.pos.y, outer.pos.z,
                side == 0 && m_groupType != 0, -1, -1, -1, -1, -1, -1);
            ThePaths.AddInteriorLink(outerIndex, innerIndex);
            CNodeAddress ext =
                ThePaths.FindNearestExteriorNodeToInteriorNode(
                    outerIndex);
            if ((ext.m_value & 0xFFFF) == 0xFFFF) {
                // 16-entry arrays, no bounds check (quirk).
                pendingNodes[numPending] = outerIndex;
                pendingPos[numPending] = outer.pos;
                pendingUsed[numPending] = 0;
                numPending++;
            } else {
                interior->m_exitAddr = ext;
                void* area;
                std::memcpy(
                    &area,
                    reinterpret_cast<void*>(
                        reinterpret_cast<std::uintptr_t>(&ThePaths) +
                        0x1008 + (ext.m_value & 0xFFFF) * 8),
                    sizeof(area));
                char* entry = static_cast<char*>(area) +
                              ((ext.m_value >> 16) & 0xFFFF) * 0x28;
                interior->m_exitPos = {
                    static_cast<float>(At<int16>(entry, 0x10)) * 0.125f,
                    static_cast<float>(At<int16>(entry, 0x12)) * 0.125f,
                    static_cast<float>(At<int16>(entry, 0x14)) * 0.125f};
                if (m_groupType == 0) {
                    float dx = interior->m_exitPos.x - outer.pos.x;
                    float dy = interior->m_exitPos.y - outer.pos.y;
                    float dz = interior->m_exitPos.z - outer.pos.z;
                    if (dy * dy + dx * dx + dz * dz <= 9.0f) {
                        ThePaths.AddInteriorLinkToExternalNode(
                            outerIndex, ext);
                    }
                }
            }
        }
        if (interior->m_numGotoPts == 0) {
            if (doorStart[0] >= 0) {
                if (doorStart[1] >= 0) {
                    ThePaths.AddInteriorLink(innerNode[0], innerNode[1]);
                }
                if (doorStart[2] >= 0) {
                    ThePaths.AddInteriorLink(innerNode[0], innerNode[2]);
                }
                if (doorStart[3] >= 0) {
                    ThePaths.AddInteriorLink(innerNode[0], innerNode[3]);
                }
            }
            if (doorStart[2] >= 0) {
                if (doorStart[1] >= 0) {
                    ThePaths.AddInteriorLink(innerNode[2], innerNode[1]);
                }
                if (doorStart[3] >= 0) {
                    ThePaths.AddInteriorLink(innerNode[2], innerNode[3]);
                }
            }
        }
    }
    for (int32 i = 0; i < numPending; i++) {
        if (pendingUsed[i]) {
            continue;
        }
        float bestDist = 1000000000.0f;
        int32 best = -1;
        for (int32 j = i + 1; j < numPending; j++) {
            if (pendingUsed[j]) {
                continue;
            }
            float dx = pendingPos[i].x - pendingPos[j].x;
            float dy = pendingPos[i].y - pendingPos[j].y;
            float dz = pendingPos[i].z - pendingPos[j].z;
            float distSq = dy * dy + dx * dx + dz * dz;
            if (distSq < bestDist) {
                bestDist = distSq;
                best = j;
            }
        }
        if (bestDist >= 3.0f) {
            ThePaths.RemoveInteriorLinks(pendingNodes[i]);
        } else {
            pendingUsed[i] = 1;
            pendingUsed[best] = 1;
            ThePaths.AddInteriorLink(pendingNodes[i],
                                     pendingNodes[best]);
        }
    }
    ThePaths.CompleteNewInterior(nullptr);
    m_pathsSetup = 1;
}

void InteriorGroup_c::SetupPeds() {
    if (m_pEntryExit && InteriorManByte(0x533A)) {
        if (m_groupType == 2) {
            SetupOfficePeds();
        } else if (m_groupType == 1) {
            SetupShopPeds();
        } else if (m_groupType == 0) {
            SetupHousePeds();
        }
        m_pedsSetup = 1;
    }
}

void InteriorGroup_c::UpdatePeds() {
    if (m_pEntryExit && InteriorManByte(0x533A)) {
        for (int32 i = 0; i < 16; i++) {
            if (m_pPedsToRemove[i]) {
                if (m_pPedsToRemove[i]->IsPointerValid()) {
                    RemovePed(m_pPedsToRemove[i]);
                }
                m_pPedsToRemove[i] = nullptr;
            }
        }
        if (m_groupType == 2) {
            UpdateOfficePeds();
        }
    }
}

void InteriorGroup_c::SetupHousePeds() {
    CStreaming::StreamPedsForInterior(0);
    CStreaming::LoadAllRequestedModels(false);
    m_numPeds = 0;
    CVector pos = GroupOrigin(this);
    int32 count = RandScaled(100.0f) < 0x33 ? 2 : 1;
    bool gangMode = false;
    int32 gang = 0;
    if (CPopCycle::m_pCurrZoneInfo) {
        gang = CPopCycle::PickGangToCreateMembersOf();
        if (gang != 0 &&
            CPopulation::ChooseGangOccupation(gang - 7) >= 0 &&
            RandScaled(100.0f) <= 0x0F) {
            count = 4 - (std::rand() & 1);
            if (count == 0) {
                return;
            }
            gangMode = true;
        }
    }
    for (int32 i = 0; i < count; i++) {
        int32 modelId;
        if (gangMode) {
            modelId = CPopulation::ChooseGangOccupation(gang - 7);
        } else {
            int32 slot = count == 1 ? ((std::rand() & 1) == 0 ? 1 : 0)
                                    : i;
            modelId = CStreaming::FindMIPedSlotForInterior(slot);
        }
        int32 slotIndex;
        CPed* ped = SpawnInteriorPed(this, modelId, pos, slotIndex);
        if (ped) {
            CTheScripts_ScriptsForBrains
                .StartOrRequestNewStreamedScriptBrainWithThisName(
                    "house", reinterpret_cast<CEntity*>(ped), 3);
            InitInteriorPed(ped, [this] {
                return static_cast<CTask*>(
                    ::new (CTask::operator new(0x30))
                        CTaskInteriorBeInHouse(this));
            });
        }
        if (!InteriorManByte(0x5310 + i)) {
            RemovePed(m_pPeds[slotIndex]);
        }
    }
}

void InteriorGroup_c::SetupShopPeds() {
    CStreaming::StreamPedsForInterior(1);
    CStreaming::LoadAllRequestedModels(false);
    m_numPeds = 0;
    int32 count = (RandScaled(3.0f) + 2) * m_numInteriors;
    for (int32 i = 0; i <= count; i++) {
        int32 slot = i == 0 ? 0 : RandScaled(7.0f) + 1;
        int32 modelId = CStreaming::FindMIPedSlotForInterior(slot);
        Interior_c* interior = GetRandomInterior();
        int32 tileX, tileY;
        interior->GetRandomTile(3, &tileX, &tileY);
        RwV3d centre;
        interior->GetTileCentre(static_cast<float>(tileX),
                                static_cast<float>(tileY), &centre);
        centre.z += 1.0f;
        int32 slotIndex;
        CPed* ped = SpawnInteriorPed(
            this, modelId, CVector(centre.x, centre.y, centre.z),
            slotIndex);
        if (ped) {
            InitInteriorPed(ped, [this, i] {
                return i == 0
                           ? static_cast<CTask*>(
                                 ::new (CTask::operator new(0x40))
                                     CTaskInteriorShopKeeper(this, 0))
                           : static_cast<CTask*>(
                                 ::new (CTask::operator new(0x50))
                                     CTaskInteriorBeInShop(this));
            });
        }
    }
}

void InteriorGroup_c::SetupOfficePeds() {
    CStreaming::StreamPedsForInterior(2);
    CStreaming::LoadAllRequestedModels(false);
    m_numPeds = 0;
}

void InteriorGroup_c::UpdateHousePeds() {}

void InteriorGroup_c::UpdateShopPeds() {}

void InteriorGroup_c::UpdateOfficePeds() {
    if (!m_isVisible) {
        if (!m_lastIsVisible) {
            return;
        }
        for (int32 i = 0; i < 16; i++) {
            if (m_pPeds[i]) {
                if (m_pPeds[i]->IsPointerValid()) {
                    CPopulation::RemovePed(m_pPeds[i]);
                }
                m_pPeds[i] = nullptr;
            }
        }
        m_numPeds = 0;
        return;
    }
    if (m_lastIsVisible) {
        return;
    }
    CVector pos = GroupOrigin(this);
    int32 count = GetNumInteriorInfos(6);
    int32 numPeds;
    if (CClock::GetIsTimeInRange(9, 0x12)) {
        numPeds = count / 2 + RandScaled(
                                  static_cast<float>(count - count / 2));
    } else if (CClock::GetIsTimeInRange(0x12, 0x16) ||
               CClock::GetIsTimeInRange(6, 9)) {
        numPeds = RandScaled(static_cast<float>(count / 2));
    } else {
        return;
    }
    if (numPeds > 16) {
        numPeds = 16;
    }
    if (numPeds < 1) {
        return;
    }
    for (int32 i = 0; i < numPeds; i++) {
        int32 modelId = CStreaming::FindMIPedSlotForInterior(
            RandScaled(8.0f));
        int32 slotIndex;
        CPed* ped = SpawnInteriorPed(this, modelId, pos, slotIndex);
        if (ped) {
            InitInteriorPed(ped, [this] {
                return static_cast<CTask*>(
                    ::new (CTask::operator new(0x30))
                        CTaskInteriorBeInOffice(this));
            });
        }
    }
}
