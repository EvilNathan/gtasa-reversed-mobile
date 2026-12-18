#pragma once

#include "ColModel.h"

// CColAccel — original in Collision/ColAccel.cpp (DWARF decl
// ColAccel.h:66, byte_size 1: every member/function is static).
// All 11 ledger symbols reimplemented in ColAccel.cpp from the
// arm64 disassembly at 0x5511E0..0x551C68. Status: reversed, NOT
// yet verified on device (see ledger).
//
// The cache file (mp_cCacheName, init "CINFO.BIN" TERAMATI via
// relocation addend 0x757565) is a raw dump, in order:
//   int32 m_iNumColItems, CColAccelItem[], int32 m_iNumSections,
//   int32 m_iSectionSize[], IplDef[256], int32 m_iNumColBounds,
//   CColDefAccelItem[], int32 m_iNumIPLItems, CIplAccelItem[].

// CRect (Maths/Rect.h:12, size 0x10). Only the default ctor is
// needed here: Init() sets left/top/right/bottom to
// 1e6/-1e6/-1e6/1e6 (TERAMATI rodata 0x739080, inlined into
// startCache's array construction). Move to Maths/Rect.h when
// that class is reversed.
class CRect {
public:
    float left;    // 0x00
    float top;     // 0x04
    float right;   // 0x08
    float bottom;  // 0x0C

    CRect() : left(1000000.0f), top(-1000000.0f),
              right(-1000000.0f), bottom(1000000.0f) {}
};

VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// ColDef (Collision/ColStore.h:22, size 0x2C) and IplDef
// (Buildings/IplStore.h:21, size 0x34): DWARF layouts only, their
// owning stores are separate classes. Neither has a user ctor;
// IplDef's artificial ctor runs CRect's, leaving the rest
// uninitialised (TERAMATI in startCache).
struct ColDef {
    CRect bb;              // 0x00
    char name[18];         // 0x10
    int16 firstModel;      // 0x22
    int16 lastModel;       // 0x24
    int16 refCount;        // 0x26
    bool loaded;           // 0x28
    bool required;         // 0x29
    bool inMemoryAlways;   // 0x2A
    bool interior;         // 0x2B
};

VALIDATE_SIZE(ColDef, 0x2C);
VALIDATE_OFFSET(ColDef, bb, 0x0);
VALIDATE_OFFSET(ColDef, name, 0x10);
VALIDATE_OFFSET(ColDef, firstModel, 0x22);
VALIDATE_OFFSET(ColDef, lastModel, 0x24);
VALIDATE_OFFSET(ColDef, refCount, 0x26);
VALIDATE_OFFSET(ColDef, loaded, 0x28);
VALIDATE_OFFSET(ColDef, required, 0x29);
VALIDATE_OFFSET(ColDef, inMemoryAlways, 0x2A);
VALIDATE_OFFSET(ColDef, interior, 0x2B);

struct IplDef {
    CRect bb;              // 0x00
    char name[18];         // 0x10
    int16 firstBuilding;   // 0x22
    int16 lastBuilding;    // 0x24
    int16 firstDummy;      // 0x26
    int16 lastDummy;       // 0x28
    int16 staticIplIndex;  // 0x2A
    bool interior;         // 0x2C
    bool loaded;           // 0x2D
    bool required;         // 0x2E
    bool ignore;           // 0x2F
    bool ignoreWhenDeleted;  // 0x30
    bool largeIpl;         // 0x31
};

VALIDATE_SIZE(IplDef, 0x34);
VALIDATE_OFFSET(IplDef, bb, 0x0);
VALIDATE_OFFSET(IplDef, name, 0x10);
VALIDATE_OFFSET(IplDef, firstBuilding, 0x22);
VALIDATE_OFFSET(IplDef, lastBuilding, 0x24);
VALIDATE_OFFSET(IplDef, firstDummy, 0x26);
VALIDATE_OFFSET(IplDef, lastDummy, 0x28);
VALIDATE_OFFSET(IplDef, staticIplIndex, 0x2A);
VALIDATE_OFFSET(IplDef, interior, 0x2C);
VALIDATE_OFFSET(IplDef, loaded, 0x2D);
VALIDATE_OFFSET(IplDef, required, 0x2E);
VALIDATE_OFFSET(IplDef, ignore, 0x2F);
VALIDATE_OFFSET(IplDef, ignoreWhenDeleted, 0x30);
VALIDATE_OFFSET(IplDef, largeIpl, 0x31);

// CColAccelItem (ColAccel.h:18, size 0x30). m_level is the low
// byte at 0x2C, m_hasCollisionVols bit 0 of byte 0x2D (TERAMATI
// 0x551744..0x551754 bfi, 0x551804..0x551818).
struct CColAccelItem {
    CBoundingBox m_bounds;        // 0x00
    int32 m_iModelIndex;          // 0x28
    uint16 m_level : 8;           // 0x2C
    uint16 m_hasCollisionVols : 8;  // 0x2C + 1 byte
};

VALIDATE_SIZE(CColAccelItem, 0x30);
VALIDATE_OFFSET(CColAccelItem, m_bounds, 0x0);
VALIDATE_OFFSET(CColAccelItem, m_iModelIndex, 0x28);

// CIplAccelItem (ColAccel.h:34, size 0x14). m_iActions bits
// (TERAMATI 0x551A10..0x551AB0 / 0x551B90..0x551C28):
//   1: set bit 20 of entities[m_iLodIndex]->m_nFlags
//   2: model takes the LOD model's collision model
//   4: model m_lodDistance = 400.0f
//   8: model m_flags |= 0x20
struct CIplAccelItem {
    int32 m_iIndex;         // 0x00
    int32 m_iLodIndex;      // 0x04
    int32 m_iModelIndex;    // 0x08
    int32 m_iLodModelIndex;  // 0x0C
    int32 m_iActions;       // 0x10
};

VALIDATE_SIZE(CIplAccelItem, 0x14);
VALIDATE_OFFSET(CIplAccelItem, m_iIndex, 0x0);
VALIDATE_OFFSET(CIplAccelItem, m_iLodIndex, 0x4);
VALIDATE_OFFSET(CIplAccelItem, m_iModelIndex, 0x8);
VALIDATE_OFFSET(CIplAccelItem, m_iLodModelIndex, 0xC);
VALIDATE_OFFSET(CIplAccelItem, m_iActions, 0x10);

// CColDefAccelItem (ColAccel.h:51, size 0x18).
struct CColDefAccelItem {
    CRect bb;              // 0x00
    int16 firstModel;      // 0x10
    int16 lastModel;       // 0x12
    bool inMemoryAlways;   // 0x14
    bool interior;         // 0x15
};

VALIDATE_SIZE(CColDefAccelItem, 0x18);
VALIDATE_OFFSET(CColDefAccelItem, bb, 0x0);
VALIDATE_OFFSET(CColDefAccelItem, firstModel, 0x10);
VALIDATE_OFFSET(CColDefAccelItem, lastModel, 0x12);
VALIDATE_OFFSET(CColDefAccelItem, inMemoryAlways, 0x14);
VALIDATE_OFFSET(CColDefAccelItem, interior, 0x15);

// External dependencies, not yet reversed in this repo; declared
// here only so this class links (dedupe CFileMgr against
// Animation/MemoryHeap.h's copy when FileMgr is reversed).
//   CFileMgr::OpenFile          _ZN8CFileMgr8OpenFileEPKcS1_   @ 0x4D2B74
//   CFileMgr::OpenFileForWriting _ZN8CFileMgr18OpenFileForWritingEPKc @ 0x4D2C4C
//   CFileMgr::Write             _ZN8CFileMgr5WriteEyPci       @ 0x4D2CB4
//   CFileMgr::CloseFile         _ZN8CFileMgr9CloseFileEy      @ 0x4D2F4C
//   OS_FileRead                 _Z11OS_FileReadPvS_i          @ 0x31C190
//   CBaseModelInfo::SetColModel _ZN14CBaseModelInfo11SetColModelEP9CColModelb @ 0x45B550
//   CBaseModelInfo::DeleteCollisionModel
//                               _ZN14CBaseModelInfo20DeleteCollisionModelEv @ 0x45B474
//   CColStore::IncludeModelIndex _ZN9CColStore17IncludeModelIndexEii @ 0x3A58B0
//   CModelInfo::ms_modelInfoPtrs _ZN10CModelInfo16ms_modelInfoPtrsE @ 0xB666E0
//   TheCamera                   @ 0xBBA8D0 (LODDistMultiplier at +0xF4, DWARF)
//   bDontBuildPaths             @ 0x98B668 (byte; loading the cache
//                               requires it set, TERAMATI 0x5512C0)
// CPools::ms_pColModelPool comes from ColModel.h.
class CFileMgr {
public:
    static unsigned long long OpenFile(const char* filename,
                                       const char* mode);
    static unsigned long long OpenFileForWriting(const char* filename);
    static void Write(unsigned long long file, char* data, int32 size);
    static void CloseFile(unsigned long long file);
};

int32 OS_FileRead(void* file, void* data, int32 size);

// CEntity: only the fields ColAccel.cpp touches, at their DWARF
// offsets. Full layout is a separate class; size not pinned.
class CEntity {
public:
    char m_pad0[0x28];
    uint64 m_nFlags;        // 0x28, bit 20 read/set here
    char m_pad1[0x32 - 0x30];
    int16 m_nModelIndex;    // 0x32
    char m_pad2[0x50 - 0x34];
    CEntity* m_pLod;        // 0x50
    uint8 numLodChildren;   // 0x58, byte load TERAMATI; type INFERENSI
};

VALIDATE_OFFSET(CEntity, m_nFlags, 0x28);
VALIDATE_OFFSET(CEntity, m_nModelIndex, 0x32);
VALIDATE_OFFSET(CEntity, m_pLod, 0x50);
VALIDATE_OFFSET(CEntity, numLodChildren, 0x58);

// CBaseModelInfo: same partial-layout deal as CEntity.
class CBaseModelInfo {
public:
    char m_pad0[0x2C];
    uint16 m_flags;         // 0x2C, bit 0x20 read/set here
    char m_pad1[0x30 - 0x2E];
    CColModel* m_pColModel;  // 0x30
    float m_lodDistance;    // 0x38

    void SetColModel(CColModel* model, bool updateStreamer);
    void DeleteCollisionModel();
};

VALIDATE_OFFSET(CBaseModelInfo, m_flags, 0x2C);
VALIDATE_OFFSET(CBaseModelInfo, m_pColModel, 0x30);
VALIDATE_OFFSET(CBaseModelInfo, m_lodDistance, 0x38);

class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};

class CColStore {
public:
    static void IncludeModelIndex(int32 level, int32 modelIndex);
};

class CCamera {
public:
    char m_pad0[0xF4];
    float LODDistMultiplier;  // 0xF4
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only in source/, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_padF8[0xDB0 - 0xF8];
};
VALIDATE_SIZE(CCamera, 0xDB0);

VALIDATE_OFFSET(CCamera, LODDistMultiplier, 0xF4);

extern CCamera TheCamera;
extern bool bDontBuildPaths;

class CColAccel {
public:
    enum CacheState {
        STATE_NONE = 0,
        STATE_SAVING = 1,
        STATE_LOADING = 2,
    };
    enum { MAX_IPLDEFS = 256 };

    static bool isCacheLoading();  // 0x55151C
    static void startCache();      // 0x5511E0
    static void endCache();        // 0x551534
    static void cacheLoadCol();    // 0x551760
    static void addCacheCol(int32 modelIndex,
                            const CColModel& model);  // 0x5516F0
    // Second argument is never read (TERAMATI 0x551988).
    static void cacheIPLSection(CEntity** entities,
                                int32 unused);  // 0x551988
    static void addIPLEntity(CEntity** entities, int32 count,
                             int32 index);  // 0x551B30
    static void setIplDef(int32 index, IplDef def);  // 0x551910
    static IplDef getIplDef(int32 index);            // 0x55194C
    static void addColDef(ColDef def);               // 0x551860
    static void getColDef(ColDef& def);              // 0x5518B8

protected:
    static CacheState m_iCacheState;       // @ 0xC45B20
    static char* mp_cCacheName;            // @ 0x88B7B0, "CINFO.BIN"
    static CColAccelItem* mp_caccColItems;  // @ 0xC45B28
    static int32 m_iNumColItems;           // @ 0xC45B30
    static int32 m_iCachingColSize;        // @ 0xC45B34
    static CIplAccelItem* mp_caccIPLItems;  // @ 0xC45B38
    static int32 m_iNumIPLItems;           // @ 0xC45B40
    static int32 m_iCachingIPLSize;        // @ 0x88B7B8, init 20000
    static int32* m_iSectionSize;          // @ 0xC45B48
    static int32 m_iNumSections;           // @ 0xC45B44
    static IplDef* m_iplDefs;              // @ 0xC45B50
    static CColDefAccelItem* m_colBounds;  // @ 0xC45B58
    static int32 m_iNumColBounds;          // @ 0xC45B60
};

VALIDATE_SIZE(CColAccel, 0x1);
