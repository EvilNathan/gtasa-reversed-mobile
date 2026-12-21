#include "FileLoader.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Animation/RpAnimBlend.h" // RwFrame/RpClump/RpAtomic
#include "../Buildings/Building.h"    // CBuilding/CDummyObject
#include "../Collision/ColModel.h"    // CColModel/CCollisionData
#include "../Maths/Matrix.h"          // CMatrix
#include "../Maths/Quaternion.h"      // CQuaternion
#include "../ModelInfo/ModelInfo.h"   // CModelInfo + all model infos
#include "Entity.h"                   // CEntity/CRect
#include "KeyGen.h"
#include "MemoryMgr.h"
#include "Streaming.h" // CStreaming
#include "World.h"     // CWorld::Add

// CFileLoader bodies, reversed from the arm64 disassembly of the
// locked target. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

// ---- External dependencies, not yet reversed --------------------
// Mangled names/addresses TERAMATI from the locked binary.
struct RwStream;
struct RwTexDictionary;
struct RwTexture;

// RenderWare stream/clump/texture API (C++ mangled in the
// binary; RpClumpDestroy/ForAllAtomics/RemoveAtomic,
// RpAtomicSetFrame, RwFrameCreate and RwTextureRead are already
// declared by the ModelInfo headers).
enum RwStreamType : int32;
enum RwStreamAccessType : int32;
RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType access,
                       const void* data); // _Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv @ 0x280E44
int32 RwStreamClose(RwStream* stream, void* data); // _Z13RwStreamCloseP8RwStreamPv @ 0x280D24
int32 RwStreamFindChunk(RwStream* stream, uint32 type,
                        uint32* length, uint32* version);
RpClump* RpClumpStreamRead(RwStream* stream);
RpClump* RpClumpCreate(); // _Z13RpClumpCreatev @ 0x2BA4AC
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RwFrame* _rwFrameCloneAndLinkClones(RwFrame* frame);
RwTexDictionary* RwTexDictionaryCreate();
RwTexDictionary* RwTexDictionaryGetCurrent();
RwTexDictionary* RwTexDictionarySetCurrent(RwTexDictionary* dict);
RwTexDictionary* RwTexDictionaryGtaStreamRead(RwStream* stream);
int32 RwTexDictionaryStreamWrite(const RwTexDictionary* dict,
                                 RwStream* stream);
int32 RwTexDictionaryDestroy(RwTexDictionary* dict);
RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data);

inline RwStream* RwStreamOpenFile(const char* name, int32 access) {
    return RwStreamOpen(static_cast<RwStreamType>(2),
                        static_cast<RwStreamAccessType>(access),
                        name);
}

// CFileMgr methods used here. FileMgr.h cannot be included:
// ModelInfo.h carries a placeholder CFileMgr definition
// (integration conflict; delete the placeholder to migrate).
extern bool CFileMgr_ReadLine(unsigned long long file, char* buf,
                              int32 size)
    asm("_ZN8CFileMgr8ReadLineEyPci");
extern unsigned long long CFileMgr_OpenFile(const char* name,
                                            const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
extern int32 CFileMgr_CloseFile(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy");
extern int32 CFileMgr_ReadBytes(unsigned long long file, char* buf,
                                int32 size)
    asm("_ZN8CFileMgr9ReadBytesEyPci");
extern int32 CFileMgr_Read_old(unsigned long long file, char* buf,
                               int32 size)
    asm("_ZN8CFileMgr8Read_oldEyPci");

// _Z12CheckForPumpv @ 0x285140
void CheckForPump();
// _Z16GetNameAndDamagePKcPcRb @ 0x4D022C
void GetNameAndDamage(const char* name, char* outName, bool& damaged);
// _Z12GetFrameNodeNameP7RwFrame (PLT; frame node name plugin)
const char* GetFrameNodeName(RwFrame* frame);
// _Z19RpClumpGtaStreamRead1P8RwStream / ...2... (PLT)
bool RpClumpGtaStreamRead1(RwStream* stream);
RpClump* RpClumpGtaStreamRead2(RwStream* stream);

// File-local statics of the original (TERAMATI addresses/sizes).
static int32 gpRelatedModelInfoIndex;      // 0xBC11C4
static CEntity* gpLoadedBuildings[0x1000]; // 0xC45B70, 0x8000 bytes
static int32 gNumLoadedBuildings;          // 0xC45B68
// _ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv @ 0x4D06D0
static RpAtomic* ClumpAtomicCloneAndAttach(RpAtomic* atomic,
                                           void* data);
// _ZL14MoveTexturesCBP9RwTexturePv @ 0x55469C
static RwTexture* MoveTexturesCB(RwTexture* texture, void* data);

// TheCamera @ 0xBBA8D0; LODDistMultiplier at +0xF4 (TERAMATI).
// Camera.h cannot be included here: BaseModelInfo.h carries a
// placeholder CCamera definition (integration conflict).
extern uint8 TheCameraRaw[] asm("TheCamera");
inline float& LODDistMultiplier() {
    return *reinterpret_cast<float*>(TheCameraRaw + 0xF4);
}

extern char PC_Scratch[0x10000]; // 0xD2D638
extern char gString[0x160];      // 0xBC0CE8
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
alignas(16) char PC_ScratchStorage[0x10000]
    asm("PC_Scratch"); // 0xD2D638 .bss
char gStringStorage[0x160] asm("gString"); // 0xBC0CE8 .bss
extern uint16 MI_TRAINCROSSING;  // 0x8862B0

// Asm-label externals whose placeholder classes would collide
// with the real headers included above.
extern void* RwEngineInstance; // RenderWare engine singleton
// _ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici
extern void SetModelInfoIndex(RpAtomic* atomic, int32 index)
    asm("_ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici");
// _ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo
extern void CCollisionPlugin_SetModelInfo(CClumpModelInfo* info)
    asm("_ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo");
// _ZN9CPlantMgr30SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo
extern void CPlantMgr_SetPlantFriendlyFlag(CAtomicModelInfo* info)
    asm("_ZN9CPlantMgr30SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo");

char CFileLoader::ms_line[512];

namespace {
// RwFree through the engine function table (+0x250, TERAMATI in
// LoadCollisionModel); the original only calls it for non-null.
void RwFreeArray(void* ptr) {
    if (ptr) {
        auto* table = static_cast<char*>(RwEngineInstance);
        auto fn = *reinterpret_cast<void (**)(void*)>(table + 0x250);
        fn(ptr);
    }
}
} // namespace

// 0x4D007C
char* CFileLoader::LoadLine(unsigned long long file) {
    if (!CFileMgr_ReadLine(file, ms_line, 0x200))
        return nullptr;
    CheckForPump();
    for (char* p = ms_line; *p; p++) {
        if (static_cast<uint8>(*p) < 0x20 || *p == ',')
            *p = ' ';
    }
    char* line = ms_line;
    while (static_cast<uint8>(*line - 1) < 0x20)
        line++;
    return line;
}

// 0x4D0108. ',' and control chars become ' ' like the file
// version (ccmp, TERAMATI disasm + device A/B); size counts
// down per copied character and, when it runs out, one extra
// source character is skipped (quirk); the NUL still terminates
// the copied text exactly.
char* CFileLoader::LoadLine(uint8** buffer, int32& size) {
    if (size < 1 || **buffer == 0)
        return nullptr;
    uint8* src = *buffer;
    char* dst = PC_Scratch;
    int32 i = 0;
    int32 j = 0;
    for (;;) {
        uint8 c = src[i];
        if (c == 0 || c == '\n') {
            *buffer = src + i + 1;
            break;
        }
        dst[j++] = (c < 0x20 || c == ',') ? ' '
                                          : static_cast<char>(c);
        int32 oldSize = size;
        size = oldSize - 1;
        if (oldSize < 2) {
            *buffer = src + i + 2;
            break;
        }
        i++;
    }
    // NUL lands at dst[j] even when size ran out (TERAMATI
    // @0x4D0184 x10+1 from pre-store cursor); only the source
    // cursor skips an extra character in that case.
    dst[j] = 0;
    char* line = dst;
    while (static_cast<uint8>(*line - 1) < 0x20)
        line++;
    return line;
}

// 0x4D01C4. The stream is not null-checked (TERAMATI).
RpClump* CFileLoader::LoadAtomicFile2Return(const char* name) {
    RwStream* stream = RwStreamOpenFile(name, 1);
    RpClump* clump = nullptr;
    if (RwStreamFindChunk(stream, 0x10, nullptr, nullptr))
        clump = RpClumpStreamRead(stream);
    RwStreamClose(stream, nullptr);
    return clump;
}

// 0x4D0364
RpAtomic* CFileLoader::SetRelatedModelInfoCB(RpAtomic* atomic,
                                             void* data) {
    CAtomicModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[gpRelatedModelInfoIndex]
            ->AsAtomicModelInfoPtr();
    char name[0x18];
    bool damaged;
    // RpAtomic::frame is at +0x08 (pad in RpAnimBlend.h).
    RwFrame* frame =
        *reinterpret_cast<RwFrame**>(reinterpret_cast<char*>(atomic) +
                                     0x8);
    GetNameAndDamage(GetFrameNodeName(frame), name, damaged);
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, nullptr);
    if (damaged)
        modelInfo->AsDamageAtomicModelInfoPtr()->SetDamagedAtomic(
            atomic);
    else
        modelInfo->SetAtomic(atomic);
    RpClumpRemoveAtomic(static_cast<RpClump*>(data), atomic);
    RpAtomicSetFrame(atomic, RwFrameCreate());
    SetModelInfoIndex(atomic, gpRelatedModelInfoIndex);
    return atomic;
}

// 0x4D046C
bool CFileLoader::LoadAtomicFile(RwStream* stream, uint32 modelId) {
    CAtomicModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[modelId]
            ->AsAtomicModelInfoPtr();
    bool useCommon = false;
    if (modelInfo &&
        static_cast<int16>(modelInfo->m_flags) < 0) {
        CVehicleModelInfo::UseCommonVehicleTexDicationary();
        useCommon = true;
    }
    if (RwStreamFindChunk(stream, 0x10, nullptr, nullptr)) {
        RpClump* clump = RpClumpStreamRead(stream);
        if (!clump) {
            if (useCommon)
                CVehicleModelInfo::
                    StopUsingCommonVehicleTexDicationary();
            return false;
        }
        gpRelatedModelInfoIndex = static_cast<int32>(modelId);
        RpClumpForAllAtomics(clump, SetRelatedModelInfoCB, clump);
        RpClumpDestroy(clump);
    }
    // Quirk: when no chunk was found the common dictionary stays
    // in use, and modelInfo is dereferenced unchecked here.
    bool loaded = modelInfo->m_pRwObject != nullptr;
    if (loaded && useCommon)
        CVehicleModelInfo::StopUsingCommonVehicleTexDicationary();
    return loaded;
}

// 0x4D054C
bool CFileLoader::LoadClumpFile(RwStream* stream, uint32 modelId) {
    CBaseModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[modelId];
    uint8 modelType = modelInfo->GetModelType();
    if (modelInfo->m_flags & 0x200) {
        // Multi-clump hierarchy: merge every clump chunk into one.
        RpClump* clump = RpClumpCreate();
        RwFrame* frame = RwFrameCreate();
        clump->frame = frame;
        while (RwStreamFindChunk(stream, 0x10, nullptr, nullptr)) {
            RpClump* sub = RpClumpStreamRead(stream);
            if (!sub)
                return false; // SetClump skipped (TERAMATI)
            RwFrameAddChild(
                frame, _rwFrameCloneAndLinkClones(sub->frame));
            RpClumpForAllAtomics(sub, ClumpAtomicCloneAndAttach,
                                 clump);
            RpClumpDestroy(sub);
        }
        static_cast<CClumpModelInfo*>(modelInfo)->SetClump(clump);
        return true;
    }
    if (!RwStreamFindChunk(stream, 0x10, nullptr, nullptr))
        return true; // quirk: missing chunk is success
    RpClump* clump;
    if (modelType == 6) {
        CCollisionPlugin_SetModelInfo(
            static_cast<CClumpModelInfo*>(modelInfo));
        CVehicleModelInfo::UseCommonVehicleTexDicationary();
        clump = RpClumpStreamRead(stream);
        CCollisionPlugin_SetModelInfo(nullptr);
        CVehicleModelInfo::StopUsingCommonVehicleTexDicationary();
    } else {
        clump = RpClumpStreamRead(stream);
    }
    if (!clump)
        return false;
    static_cast<CClumpModelInfo*>(modelInfo)->SetClump(clump);
    if (modelId == 508)
        reinterpret_cast<uint8*>(modelInfo)[0x7C] = 2;
    return true;
}

// 0x4D071C
bool CFileLoader::StartLoadClumpFile(RwStream* stream,
                                     uint32 modelId) {
    uint8 modelType =
        CModelInfo::ms_modelInfoPtrs[modelId]->GetModelType();
    if (!RwStreamFindChunk(stream, 0x10, nullptr, nullptr))
        return false; // leftover FindChunk result (TERAMATI)
    if (modelType == 6) {
        CVehicleModelInfo::UseCommonVehicleTexDicationary();
        bool result = RpClumpGtaStreamRead1(stream);
        CVehicleModelInfo::StopUsingCommonVehicleTexDicationary();
        return result;
    }
    return RpClumpGtaStreamRead1(stream);
}

// 0x4D07A4
bool CFileLoader::FinishLoadClumpFile(RwStream* stream,
                                      uint32 modelId) {
    uint8 modelType =
        CModelInfo::ms_modelInfoPtrs[modelId]->GetModelType();
    RpClump* clump;
    if (modelType == 6) {
        CVehicleModelInfo::UseCommonVehicleTexDicationary();
        clump = RpClumpGtaStreamRead2(stream);
        CVehicleModelInfo::StopUsingCommonVehicleTexDicationary();
    } else {
        clump = RpClumpGtaStreamRead2(stream);
    }
    if (!clump)
        return false;
    static_cast<CClumpModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[modelId])
        ->SetClump(clump);
    return true;
}

// CColStore::ms_pColPool (asm-label: ColStore.h redefines
// CBaseModelInfo/CClumpModelInfo stubs, integration conflict).
// Pool objects pointer at +0x00; ColDef size 0x2C with
// firstModel int16 +0x22, lastModel +0x24 (TERAMATI).
extern void* CColStore_ms_pColPool
    asm("_ZN9CColStore11ms_pColPoolE");

namespace {
uint32 ReadU32(const uint8* p) {
    uint32 v;
    std::memcpy(&v, p, 4);
    return v;
}
float ReadF32(const uint8* p) {
    float v;
    std::memcpy(&v, p, 4);
    return v;
}
} // namespace

// 0x4D0840. Always returns true. The name argument of the
// per-version loaders is never set by this function in the
// original (register pass-through, TERAMATI); the header name is
// passed here as the obvious intent (INFERENSI).
bool CFileLoader::LoadCollisionFile(uint8* buffer, uint32 size,
                                    uint8 area) {
    CBaseModelInfo* modelInfo = nullptr;
    while (size > 8) {
        uint32 magic = ReadU32(buffer);
        uint32 sizeField = ReadU32(buffer + 4);
        int32 version;
        if (magic == 0x4C4C4F43)      // "COLL"
            version = 0;
        else if (magic == 0x324C4F43) // "COL2"
            version = 1;
        else if (magic == 0x334C4F43) // "COL3"
            version = 2;
        else if (magic == 0x344C4F43) // "COL4"
            version = 3;
        else
            break;
        char name[24];
        std::memcpy(name, buffer + 8, 24);
        uint16 id;
        std::memcpy(&id, buffer + 0x1E, 2);
        if ((id >> 5) <= 624)
            modelInfo = CModelInfo::ms_modelInfoPtrs[id];
        // else modelInfo keeps its previous value (quirk).
        if (!modelInfo ||
            modelInfo->m_hashKey !=
                CKeyGen::GetUppercaseKey(name)) {
            char* colDefs = *static_cast<char**>(
                CColStore_ms_pColPool);
            char* colDef = colDefs + area * 0x2C;
            int16 firstModel, lastModel;
            std::memcpy(&firstModel, colDef + 0x22, 2);
            std::memcpy(&lastModel, colDef + 0x24, 2);
            modelInfo = CModelInfo::GetModelInfo(name, firstModel,
                                                 lastModel);
        }
        if (modelInfo && (modelInfo->m_flags & 0x80)) {
            CColModel* colModel = modelInfo->m_pColModel;
            if (!colModel) {
                colModel = new CColModel();
                modelInfo->SetColModel(colModel, true);
            }
            uint8* data = buffer + 0x20;
            switch (version) {
            case 1:
                LoadCollisionModelVer2(data, sizeField - 0x18,
                                       *colModel, name);
                break;
            case 2:
                LoadCollisionModelVer3(data, sizeField - 0x18,
                                       *colModel, name);
                break;
            case 3:
                LoadCollisionModelVer4(data, sizeField - 0x18,
                                       *colModel, name);
                break;
            default:
                LoadCollisionModel(data, *colModel, name);
                break;
            }
            colModel->m_level = area;
            if (modelInfo->GetModelType() == 1)
                CPlantMgr_SetPlantFriendlyFlag(
                    static_cast<CAtomicModelInfo*>(modelInfo));
        }
        buffer += sizeField + 8;
        size = size - 0x20 + (0x18 - sizeField);
    }
    return true;
}

// 0x4D0AA0 (COL v1). The old CCollisionData is leaked, lines are
// dropped, and the vertex array is allocated at half the copied
// size (count*6 bytes for count*12 copied — heap overflow in the
// original, kept and noted, TERAMATI).
void CFileLoader::LoadCollisionModel(uint8* buffer,
                                     CColModel& model,
                                     const char* /*name*/) {
    model.m_sphereBound.m_fRadius = ReadF32(buffer);
    model.m_sphereBound.m_vecCentre = {
        ReadF32(buffer + 4), ReadF32(buffer + 8),
        ReadF32(buffer + 0xC)};
    model.m_boxBound.m_vecMin = {ReadF32(buffer + 0x10),
                                 ReadF32(buffer + 0x14),
                                 ReadF32(buffer + 0x18)};
    model.m_boxBound.m_vecMax = {ReadF32(buffer + 0x1C),
                                 ReadF32(buffer + 0x20),
                                 ReadF32(buffer + 0x24)};
    CCollisionData* data = new CCollisionData();
    model.m_pColData = data;
    uint8* ptr = buffer + 0x28;

    int32 numSpheres = static_cast<int32>(ReadU32(ptr));
    ptr += 4;
    data->m_nNoOfSpheres = static_cast<int16>(numSpheres);
    if (data->m_nNoOfSpheres < 1) {
        data->m_pSphereArray = nullptr;
    } else {
        RwFreeArray(data->m_pSphereArray);
        data->m_pSphereArray = static_cast<CColSphere*>(
            CMemoryMgr::Malloc(data->m_nNoOfSpheres * 0x14));
        for (int32 i = 0; i < data->m_nNoOfSpheres; i++) {
            uint8* sphere = ptr + i * 0x14;
            CVector centre{ReadF32(sphere + 4), ReadF32(sphere + 8),
                           ReadF32(sphere + 0xC)};
            data->m_pSphereArray[i].Set(ReadF32(sphere), centre,
                                        sphere[0x10], sphere[0x11],
                                        sphere[0x13]);
        }
        ptr += data->m_nNoOfSpheres * 0x14;
    }

    // Lines: counted, skipped, then discarded.
    uint8* lineCountPtr = ptr;
    int32 numLines =
        static_cast<int8>(static_cast<int32>(ReadU32(ptr)));
    ptr += 4;
    if (numLines >= 1)
        ptr = lineCountPtr + (numLines > 1 ? numLines : 0) * 0x18 +
              0x1C;
    data->m_nNoOfLines = 0;
    data->m_pLineArray = nullptr;

    int32 numBoxes = static_cast<int32>(ReadU32(ptr));
    ptr += 4;
    data->m_nNoOfBoxes = static_cast<int16>(numBoxes);
    if (data->m_nNoOfBoxes < 1) {
        data->m_pBoxArray = nullptr;
    } else {
        RwFreeArray(data->m_pBoxArray);
        data->m_pBoxArray = static_cast<CColBox*>(
            CMemoryMgr::Malloc(data->m_nNoOfBoxes * 0x1C));
        for (int32 i = 0; i < data->m_nNoOfBoxes; i++) {
            uint8* box = ptr + i * 0x1C;
            CVector min{ReadF32(box), ReadF32(box + 4),
                        ReadF32(box + 8)};
            CVector max{ReadF32(box + 0xC), ReadF32(box + 0x10),
                        ReadF32(box + 0x14)};
            data->m_pBoxArray[i].Set(min, max, box[0x18], box[0x19],
                                     box[0x1B]);
        }
        ptr += data->m_nNoOfBoxes * 0x1C + 4;
    }

    int32 numVertices = static_cast<int32>(ReadU32(ptr));
    ptr += 4;
    if (numVertices < 1) {
        data->m_pTriCompressedVectorArray = nullptr;
    } else {
        RwFreeArray(data->m_pTriCompressedVectorArray);
        data->m_pTriCompressedVectorArray =
            static_cast<CVector*>(
                CMemoryMgr::Malloc(numVertices * 6));
        std::memcpy(data->m_pTriCompressedVectorArray, ptr,
                    numVertices * 12);
        ptr += (numVertices - 1) * 12 + 0x10;
    }

    int32 numTriangles = static_cast<int32>(ReadU32(ptr));
    ptr += 4;
    data->m_nNoOfTriangles = static_cast<int16>(numTriangles);
    if (data->m_nNoOfTriangles < 1) {
        data->m_pTriangleArray = nullptr;
        if (numTriangles >= 1)
            data->m_nNoOfTriangles = 0;
    } else {
        RwFreeArray(data->m_pTriangleArray);
        data->m_pTriangleArray = static_cast<CColTriangle*>(
            CMemoryMgr::Malloc(data->m_nNoOfTriangles * 0x10));
        for (int32 i = 0; i < data->m_nNoOfTriangles; i++) {
            uint8* tri = ptr + i * 0x10;
            CColTriangle& out = data->m_pTriangleArray[i];
            out.m_nIndex1 = static_cast<int32>(ReadU32(tri));
            out.m_nIndex2 = static_cast<int32>(ReadU32(tri + 4));
            out.m_nIndex3 = static_cast<int32>(ReadU32(tri + 8));
            out.m_nSurfaceType = tri[0xC];
            out.m_nLighting = tri[0xF];
        }
    }

    data->m_hasShadowTris = 0;
    data->m_pTriCompressedShadVectorArray = nullptr;
    data->m_pShadTriangleArray = nullptr;
    data->m_nNoOfShadTriangleVerts = 0;
    if (data->m_nNoOfSpheres != 0 || data->m_nNoOfBoxes != 0 ||
        data->m_nNoOfTriangles != 0)
        model.m_hasCollisionVolumes = 1;
}

namespace {
// Shared COL2/3/4 body. Header: bounding box 0x28, counts
// spheres/boxes/triangles int16 +0x28/+0x2A/+0x2C, lines int8
// +0x2E, flags +0x30; then offsets (u32 in Ver2/3 at
// +0x34..+0x44, u64 in Ver4 at +0x38..+0x58). Ver3/4 add
// shadowTriCount +0x4C/+0x68 and shadow offsets. The payload is
// copied behind a fresh CCollisionData in one allocation; the
// array pointers are rebased by baseAdjust (TERAMATI).
void LoadCollisionModelVer234(uint8* buffer, uint32 size,
                              CColModel& model, int32 headerSize,
                              int32 baseAdjust, int32 modelSecAdjust,
                              bool wideOffsets, bool shadow) {
    std::memcpy(static_cast<void*>(&model), buffer, 0x28);
    uint8 headerFlags = buffer[0x30];
    model.m_useSingleAlloc = (headerFlags >> 1) & 1;
    if (size == static_cast<uint32>(headerSize))
        return;
    uint32 payloadSize = size - headerSize;
    char* alloc = static_cast<char*>(
        CMemoryMgr::Malloc(payloadSize + 0x58));
    std::memcpy(alloc + 0x58, buffer + headerSize, payloadSize);
    CCollisionData* data = reinterpret_cast<CCollisionData*>(alloc);
    model.m_pColData = data;
    char* base = alloc + baseAdjust;
    auto offsetAt = [&](int32 at) -> int64 {
        if (wideOffsets) {
            int64 v;
            std::memcpy(&v, buffer + at, 8);
            return v;
        }
        return static_cast<int32>(ReadU32(buffer + at));
    };
    int32 offSpheres = wideOffsets ? 0x38 : 0x34;
    int32 offBoxes = offSpheres + (wideOffsets ? 8 : 4);
    int32 offLines = offBoxes + (wideOffsets ? 8 : 4);
    int32 offVertices = offLines + (wideOffsets ? 8 : 4);
    int32 offTriangles = offVertices + (wideOffsets ? 8 : 4);

    std::memcpy(&data->m_nNoOfSpheres, buffer + 0x28, 2);
    std::memcpy(&data->m_nNoOfBoxes, buffer + 0x2A, 2);
    std::memcpy(&data->m_nNoOfTriangles, buffer + 0x2C, 2);
    data->m_nNoOfLines = static_cast<int8>(buffer[0x2E]);
    data->m_useDisksNotLines = 0;
    data->m_useColModelSections = (headerFlags >> 3) & 1;
    if (shadow)
        data->m_nNoOfShadTriangles = static_cast<int32>(
            ReadU32(buffer + (wideOffsets ? 0x68 : 0x4C)));

    auto rebase = [&](int64 offset) -> void* {
        return offset ? base + offset : nullptr;
    };
    data->m_pSphereArray =
        static_cast<CColSphere*>(rebase(offsetAt(offSpheres)));
    data->m_pBoxArray =
        static_cast<CColBox*>(rebase(offsetAt(offBoxes)));
    data->m_pLineArray =
        static_cast<CColLine*>(rebase(offsetAt(offLines)));

    auto convertTriangles = [&](int64 offset,
                                int32 count) -> CColTriangle* {
        if (!offset)
            return nullptr;
        auto* triangles = static_cast<CColTriangle*>(
            std::malloc(static_cast<std::size_t>(count) * 0x10));
        const uint8* src =
            reinterpret_cast<const uint8*>(base + offset);
        for (int32 i = 0; i < count; i++) {
            const uint8* tri = src + i * 8;
            uint16 a, b, c;
            std::memcpy(&a, tri, 2);
            std::memcpy(&b, tri + 2, 2);
            std::memcpy(&c, tri + 4, 2);
            triangles[i].m_nIndex1 = a;
            triangles[i].m_nIndex2 = b;
            triangles[i].m_nIndex3 = c;
            triangles[i].m_nSurfaceType = tri[6];
            triangles[i].m_nLighting = tri[7];
        }
        return triangles;
    };
    auto convertVertices = [&](int64 offset,
                               int32 count) -> CVector* {
        if (!offset)
            return nullptr;
        auto* vertices = static_cast<CVector*>(
            std::malloc(static_cast<std::size_t>(count) * 12));
        const uint8* src =
            reinterpret_cast<const uint8*>(base + offset);
        for (int32 i = 0; i < count; i++) {
            for (int32 axis = 0; axis < 3; axis++) {
                int16 v;
                std::memcpy(&v, src + i * 6 + axis * 2, 2);
                (&vertices[i].x)[axis] = v * 0.0078125f;
            }
        }
        return vertices;
    };

    data->m_pTriangleArray = convertTriangles(
        offsetAt(offTriangles), data->m_nNoOfTriangles);
    int64 shadowVertsOffset = 0;
    int64 shadowTrisOffset = 0;
    if (shadow) {
        shadowVertsOffset =
            offsetAt(wideOffsets ? 0x70 : 0x50);
        shadowTrisOffset = offsetAt(wideOffsets ? 0x78 : 0x54);
        data->m_pShadTriangleArray = convertTriangles(
            shadowTrisOffset, data->m_nNoOfShadTriangles);
    }
    data->m_pTriCompressedVectorArray = convertVertices(
        offsetAt(offVertices), data->GetNoVectors());
    if (shadow) {
        data->m_pTriCompressedShadVectorArray = convertVertices(
            shadowVertsOffset, data->GetNoShadVectors());
    }
    data->m_modelSec = reinterpret_cast<int32*>(
        alloc + offsetAt(offTriangles) + modelSecAdjust);
    data->m_pTrianglePlaneArray = nullptr;
    if (!shadow) {
        data->m_hasShadowTris = 0;
        data->m_pTriCompressedShadVectorArray = nullptr;
        data->m_pShadTriangleArray = nullptr;
        data->m_nNoOfShadTriangles = 0;
        data->m_nNoOfShadTriangleVerts = 0;
    } else {
        data->m_hasShadowTris =
            data->m_nNoOfShadTriangles > 0 &&
            shadowVertsOffset > 0 && shadowTrisOffset != 0;
        int32 vertCount = 0;
        if (data->m_hasShadowTris) {
            if (data->m_nNoOfShadTriangles == 0) {
                vertCount = 0;
            } else if (data->m_nNoOfShadTriangles < 1) {
                vertCount = 1;
            } else {
                uint32 maxIndex = 0;
                for (int32 i = 0; i < data->m_nNoOfShadTriangles;
                     i++) {
                    const CColTriangle& tri =
                        data->m_pShadTriangleArray[i];
                    uint32 indices[3] = {
                        static_cast<uint32>(tri.m_nIndex1),
                        static_cast<uint32>(tri.m_nIndex2),
                        static_cast<uint32>(tri.m_nIndex3)};
                    for (uint32 index : indices)
                        if (index > maxIndex)
                            maxIndex = index;
                }
                vertCount = static_cast<int32>(maxIndex) + 1;
            }
        }
        data->m_nNoOfShadTriangleVerts = vertCount;
    }
    model.m_useSingleAlloc = 1;
    model.m_deleteUncompressed = 1;
}
} // namespace

// 0x4D0E74
void CFileLoader::LoadCollisionModelVer2(uint8* buffer, uint32 size,
                                         CColModel& model,
                                         const char* /*name*/) {
    LoadCollisionModelVer234(buffer, size, model, 0x4C, -0x10,
                             -0x14, false, false);
}

// 0x4D1294
void CFileLoader::LoadCollisionModelVer3(uint8* buffer, uint32 size,
                                         CColModel& model,
                                         const char* /*name*/) {
    LoadCollisionModelVer234(buffer, size, model, 0x58, -0x1C,
                             -0x20, false, true);
}

// 0x4D1928
void CFileLoader::LoadCollisionModelVer4(uint8* buffer, uint32 size,
                                         CColModel& model,
                                         const char* /*name*/) {
    LoadCollisionModelVer234(buffer, size, model, 0x88, -0x4C,
                             -0x50, true, true);
}

// 0x4D1E98. File order: radius, centre, min, max.
void CFileLoader::LoadBoundingBox(uint8* buffer,
                                  CBoundingBox& box) {
    box.m_sphereBound.m_fRadius = ReadF32(buffer);
    box.m_sphereBound.m_vecCentre = {ReadF32(buffer + 4),
                                     ReadF32(buffer + 8),
                                     ReadF32(buffer + 0xC)};
    box.m_boxBound.m_vecMin = {ReadF32(buffer + 0x10),
                               ReadF32(buffer + 0x14),
                               ReadF32(buffer + 0x18)};
    box.m_boxBound.m_vecMax = {ReadF32(buffer + 0x1C),
                               ReadF32(buffer + 0x20),
                               ReadF32(buffer + 0x24)};
}

// _ZN9CColStore14GetBoundingBoxEi (PLT)
extern CRect* CColStore_GetBoundingBox(int32 level)
    asm("_ZN9CColStore14GetBoundingBoxEi");
// _ZN7CObject25SetMatrixForTrainCrossingEP7CMatrixf (PLT);
// static in effect: first argument is the matrix (TERAMATI).
extern void CObject_SetMatrixForTrainCrossing(CMatrix* matrix,
                                              float angle)
    asm("_ZN7CObject25SetMatrixForTrainCrossingEP7CMatrixf");
// _ZN17CTheCarGenerators18CreateCarGeneratorEffffisshhhtthh (PLT,
// exact mangling BELUM TERBUKTI; signature TERAMATI from call)
extern int32 CTheCarGenerators_CreateCarGenerator(
    float x, float y, float z, float angle, int32 modelId,
    int16 col1, int16 col2, uint8 forceSpawn, uint8 alarmChance,
    uint8 lockedChance, uint16 minDelay, uint16 maxDelay,
    uint8 area, uint8 unknown)
    asm("_ZN17CTheCarGenerators18CreateCarGeneratorEffffisshhhtthh");
// _ZN17CTheCarGenerators17CarGeneratorArrayE, element size 0x20
extern uint8 CTheCarGenerators_CarGeneratorArray[]
    asm("_ZN17CTheCarGenerators17CarGeneratorArrayE");
// _ZN13CCarGenerator8SwitchOnEv (PLT)
extern void CCarGenerator_SwitchOn(void* generator)
    asm("_ZN13CCarGenerator8SwitchOnEv");

namespace {
// CPlaceable::GetMatrix inline (TERAMATI at every use site).
CMatrix* GetMatrix(CEntity* entity) {
    if (!entity->m_pMat) {
        entity->AllocateMatrix();
        entity->m_transform.UpdateMatrix(entity->m_pMat);
    }
    return entity->m_pMat;
}
} // namespace

// 0x4D206C. sscanf result ignored (TERAMATI).
CEntity* CFileLoader::LoadObjectInstance(const char* line) {
    CFileObjectInstance instance;
    char name[0x30];
    std::sscanf(line, "%d %s %d %f %f %f %f %f %f %f %d",
                &instance.instanceIndex, name,
                &instance.areaCodeAndFlags, &instance.posx,
                &instance.posy, &instance.posz, &instance.quatx,
                &instance.quaty, &instance.quatz, &instance.quatw,
                &instance.lodIndex);
    return LoadObjectInstance(&instance, name);
}

// 0x4D20FC. The name parameter is never used (TERAMATI).
CEntity* CFileLoader::LoadObjectInstance(
    CFileObjectInstance* instance, const char* /*name*/) {
    CBaseModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[instance->instanceIndex];
    if (!modelInfo)
        return nullptr;
    // Hard-coded position fixes for three models (TERAMATI).
    if (instance->instanceIndex == 0x45DE &&
        std::fabs(instance->posx - 2264.0390625f) < 0.01f)
        instance->posx += 2.0f;
    else if (instance->instanceIndex == 0x28CA &&
             std::fabs(instance->posx + 2573.1796875f) < 0.01f)
        instance->posz -= 0.2f;
    else if (instance->instanceIndex == 0x317 &&
             std::fabs(instance->posx + 607.875f) < 0.01f)
        instance->posz -= 2.0f;

    CEntity* entity;
    if (modelInfo->m_dynamicIndex != -1) {
        entity = new CDummyObject();
        entity->SetModelIndexNoCreate(
            static_cast<uint32>(instance->instanceIndex));
        if (entity->m_info.nType == 4) {
            CAtomicModelInfo* atomicInfo =
                CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex]
                    ->AsAtomicModelInfoPtr();
            if (atomicInfo &&
                ((atomicInfo->m_flags & 0x7000) | 0x800) ==
                    0x2800 &&
                (CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex]
                     ->m_flags &
                 0x7800) != 0x2800)
                entity->m_nFlags.bIsVisible = 0;
        }
    } else {
        if (modelInfo->GetModelType() == 5 &&
            (modelInfo->m_flags & 0x100))
            entity = new CAnimatedBuilding();
        else
            entity = new CBuilding();
        entity->SetModelIndexNoCreate(
            static_cast<uint32>(instance->instanceIndex));
        if (modelInfo->m_flags & 0x10)
            entity->m_nFlags.bDontCastShadowsOn = 1;
        if (modelInfo->m_lodDistance < 2.0f)
            entity->m_nFlags.bIsVisible = 0;
    }

    if (std::fabs(instance->quaty) > 0.05f ||
        std::fabs(instance->quatx) > 0.05f ||
        (instance->quatx != 0.0f && instance->quaty != 0.0f &&
         (instance->areaCodeAndFlags & 0x200))) {
        // Negated in place, written back to the instance.
        instance->quatx = -instance->quatx;
        instance->quaty = -instance->quaty;
        instance->quatz = -instance->quatz;
        entity->AllocateStaticMatrix();
        CQuaternion quat{instance->quatx, instance->quaty,
                         instance->quatz, instance->quatw};
        GetMatrix(entity)->SetRotate(quat);
    } else {
        float heading = std::acos(instance->quatw);
        float angle =
            instance->quatz < 0.0f ? 2.0f * heading : -2.0f * heading;
        if (entity->m_pMat)
            entity->m_pMat->SetRotateZOnly(angle);
        else
            entity->m_transform.m_heading = angle;
    }
    if (entity->m_pMat) {
        entity->m_pMat->tx = instance->posx;
        entity->m_pMat->ty = instance->posy;
        entity->m_pMat->tz = instance->posz;
    } else {
        entity->m_transform.m_translate = {instance->posx,
                                           instance->posy,
                                           instance->posz};
    }
    if (instance->areaCodeAndFlags & 0x400)
        entity->m_nFlags.bUnderwater = 1;
    if (instance->areaCodeAndFlags & 0x800)
        entity->m_nFlags.bTunnel = 1;
    if (instance->areaCodeAndFlags & 0x1000)
        entity->m_nFlags.bTunnelTransition = 1;
    if (instance->areaCodeAndFlags & 0x100)
        entity->m_nFlags.bLightObject = 1;
    entity->m_areaCode =
        static_cast<uint8>(instance->areaCodeAndFlags);
    entity->m_pLod =
        reinterpret_cast<CEntity*>(static_cast<int64>(
            instance->lodIndex));

    if (instance->instanceIndex == MI_TRAINCROSSING) {
        GetMatrix(entity);
        entity->AllocateStaticMatrix();
        CObject_SetMatrixForTrainCrossing(GetMatrix(entity),
                                          1.3508849f);
    }

    CColModel* colModel =
        CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex]
            ->m_pColModel;
    if (!colModel)
        return entity;
    if (!colModel->m_hasCollisionVolumes) {
        entity->m_nFlags.bUsesCollision = 0;
    } else if (colModel->m_level != 0) {
        CRect rect = entity->GetBoundRect();
        CRect* bounds = CColStore_GetBoundingBox(colModel->m_level);
        if (rect.left < bounds->left)
            bounds->left = rect.left;
        if (rect.right > bounds->right)
            bounds->right = rect.right;
        if (rect.bottom < bounds->bottom)
            bounds->bottom = rect.bottom;
        if (rect.top > bounds->top)
            bounds->top = rect.top;
    }
    float posZ = entity->m_pMat ? entity->m_pMat->tz
                                : entity->m_transform.m_translate.z;
    if (posZ + modelInfo->m_pColModel->m_boxBound.m_vecMin.z <
        0.0f)
        entity->m_nFlags.bUnderwater = 1;
    return entity;
}

// 0x4D25F0
void CFileLoader::LoadCarGenerator(CFileCarGenerator* generator,
                                   int32 area) {
    int32 index = CTheCarGenerators_CreateCarGenerator(
        generator->m_x, generator->m_y, generator->m_z,
        generator->m_r * 180.0f / 3.1415927f, generator->m_modelID,
        static_cast<int16>(generator->m_col1),
        static_cast<int16>(generator->m_col2),
        static_cast<uint8>(generator->m_flagVal & 1),
        static_cast<uint8>(generator->m_alarmChance),
        static_cast<uint8>(generator->m_lockedChance),
        static_cast<uint16>(generator->m_minDelay),
        static_cast<uint16>(generator->m_maxDelay),
        static_cast<uint8>(area),
        static_cast<uint8>(generator->m_flagVal & 2));
    if (index >= 0)
        CCarGenerator_SwitchOn(
            CTheCarGenerators_CarGeneratorArray +
            (index & 0xFFFF) * 0x20);
}

// External helpers for LoadLevel (mangled TERAMATI).
void LoadingScreen(const char* title, const char* text,
                   const char* unused); // _Z13LoadingScreenPKcS0_S0_ @ 0x4D85AC
void MatchAllModelStrings();             // _Z20MatchAllModelStringsv @ 0x55295C
extern void CObjectData_Initialise(const char* name, bool unknown)
    asm("_ZN11CObjectData10InitialiseEPcb");
extern void CVehicleModelInfo_SetupCommonData()
    asm("_ZN17CVehicleModelInfo15SetupCommonDataEv");
extern void CLoadingScreen_NewChunkLoaded()
    asm("_ZN14CLoadingScreen14NewChunkLoadedEv");
extern void CColStore_LoadAllBoundingBoxes()
    asm("_ZN9CColStore20LoadAllBoundingBoxesEv");
extern void CIplStore_LoadAllRemainingIpls()
    asm("_ZN9CIplStore20LoadAllRemainingIplsEv");
extern void CColStore_BoundingBoxesPostProcess()
    asm("_ZN9CColStore24BoundingBoxesPostProcessEv");
extern void CTrain_InitTrains() asm("_ZN6CTrain10InitTrainsEv");
extern void CColStore_RemoveAllCollision()
    asm("_ZN9CColStore18RemoveAllCollisionEv");
extern int32 OS_FileRead(void* handle, void* buf, int32 size)
    asm("_Z11OS_FileReadPvS_i");

namespace {
// "Loading <basename>" splash; without a backslash the first
// character is dropped (csinc quirk, TERAMATI).
void LoadingScreenFile(const char* path) {
    const char* slash = std::strrchr(path, '\\');
    std::sprintf(gString, "Loading %s", slash ? slash + 1 : path + 1);
    LoadingScreen("Loading the Game", gString, nullptr);
}
void LoadingScreenText(const char* text) {
    std::sprintf(gString, "Loading %s", text);
    LoadingScreen("Loading the Game", gString, nullptr);
}
} // namespace

// 0x551CEC
void CFileLoader::LoadLevel(const char* name) {
    RwTexDictionary* texDict = RwTexDictionaryGetCurrent();
    if (!texDict) {
        texDict = RwTexDictionaryCreate();
        RwTexDictionarySetCurrent(texDict);
    }
    unsigned long long file = CFileMgr_OpenFile(name, "r");
    char* line = LoadLine(file);
    bool loadScene = false;
    char buffer[0x40];
    while (line) {
        if (line[0] == '#') {
            // comment
        } else if (std::strncmp("EXIT", line, 4) == 0) {
            break;
        } else if (std::strncmp("TEXDICTION", line, 10) == 0) {
            std::strcpy(buffer, line + 11);
            LoadingScreenFile(buffer);
            RwTexDictionary* dict = LoadTexDictionary(buffer);
            RwTexDictionaryForAllTextures(dict, MoveTexturesCB,
                                          texDict);
            RwTexDictionaryDestroy(dict);
        } else if (std::strncmp("IMG", line, 3) == 0) {
            char* path = line + 4;
            if (std::strcmp(path, "MODELS\\GTA_INT.IMG") != 0) {
                if (std::strncmp(path, "MODELS", 6) == 0) {
                    // Rewrite MODELS\... to TEXDB\... in place.
                    std::memcpy(line + 5, "TEXD", 4);
                    line[9] = 'B';
                    path = line + 5;
                }
                if (std::strcmp(path, "DATA\\SCRIPT\\SCRIPT.IMG") ==
                    0)
                    CStreaming::AddImageToList(
                        "DATA\\SCRIPT\\SCRIPTV1.IMG", true);
                else
                    CStreaming::AddImageToList(path, true);
            }
        } else if (std::strncmp("COLFILE", line, 7) == 0) {
            LoadingScreenFile(line + 10);
            LoadCollisionFile(line + 10, 0);
        } else if (std::strncmp("MODELFILE", line, 9) == 0) {
            LoadingScreenFile(line + 10);
            LoadAtomicFile(line + 10);
        } else if (std::strncmp("HIERFILE", line, 8) == 0) {
            LoadingScreenFile(line + 9);
            LoadClumpFile(line + 9);
        } else if (std::strncmp("IDE", line, 3) == 0) {
            LoadingScreenFile(line + 4);
            LoadObjectTypes(line + 4);
        } else if (std::strncmp("IPL", line, 3) == 0) {
            if (!loadScene) {
                MatchAllModelStrings();
                std::strcpy(buffer, line + 4);
                LoadingScreenText("Object Data");
                CObjectData_Initialise("DATA\\OBJECT.DAT", false);
                LoadingScreenText("Setup vehicle info data");
                CVehicleModelInfo_SetupCommonData();
                LoadingScreenText("Streaming Init");
                CStreaming::Init2();
                CLoadingScreen_NewChunkLoaded();
                LoadingScreenText("Collision");
                CColStore_LoadAllBoundingBoxes();
                for (int32 i = 0; i < 20000; i++) {
                    if (CModelInfo::ms_modelInfoPtrs[i])
                        CModelInfo::ms_modelInfoPtrs[i]
                            ->ConvertAnimFileIndex();
                }
            } else {
                std::strcpy(buffer, line + 4);
            }
            LoadingScreenFile(buffer);
            LoadScene(buffer);
            loadScene = true;
        }
        line = LoadLine(file);
    }
    CFileMgr_CloseFile(file);
    RwTexDictionarySetCurrent(texDict);
    if (loadScene) {
        CIplStore_LoadAllRemainingIpls();
        CColStore_BoundingBoxesPostProcess();
        CTrain_InitTrains();
        CColStore_RemoveAllCollision();
    }
}

// 0x55223C
RwTexDictionary* CFileLoader::LoadTexDictionary(const char* name) {
    RwStream* stream = RwStreamOpenFile(name, 1);
    if (stream) {
        if (RwStreamFindChunk(stream, 0x16, nullptr, nullptr)) {
            RwTexDictionary* dict =
                RwTexDictionaryGtaStreamRead(stream);
            RwStreamClose(stream, nullptr);
            if (dict)
                return dict;
        } else {
            RwStreamClose(stream, nullptr);
        }
    }
    return RwTexDictionaryCreate();
}

// 0x5522C0. Note the swapped argument order (TERAMATI).
void CFileLoader::AddTexDictionaries(RwTexDictionary* dst,
                                     RwTexDictionary* src) {
    RwTexDictionaryForAllTextures(src, MoveTexturesCB, dst);
}

// 0x5522DC. Quirks (TERAMATI): an unknown magic (including
// COL4) leaves the version from the previous entry (uninitialised
// on the first); when the model had no collision model, the
// freshly created one is discarded and the load writes through
// a null CColModel.
void CFileLoader::LoadCollisionFile(const char* name, uint8 area) {
    static uint8 tempBuffer[0x8000]; // 0xC4DB70
    unsigned long long file = CFileMgr_OpenFile(name, "rb");
    uint8 header[8];
    // The original leaves this uninitialised (unknown magic
    // reuses the previous version); 0 only differs for an
    // unknown first entry, which is UB there.
    int32 version = 0;
    while (OS_FileRead(reinterpret_cast<void*>(file), header, 8) ==
           0) {
        uint32 magic = ReadU32(header);
        uint32 sizeField = ReadU32(header + 4);
        if (magic == 0x324C4F43)      // "COL2"
            version = 1;
        else if (magic == 0x334C4F43) // "COL3"
            version = 2;
        else if (magic == 0x4C4C4F43) // "COLL"
            version = 0;
        char modelName[0x18];
        CFileMgr_ReadBytes(file, modelName, 0x18);
        CFileMgr_Read_old(file,
                          reinterpret_cast<char*>(tempBuffer),
                          static_cast<int32>(sizeField) - 0x18);
        CBaseModelInfo* modelInfo =
            CModelInfo::GetModelInfo(modelName, nullptr);
        if (modelInfo && (modelInfo->m_flags & 0x80)) {
            CColModel* colModel = modelInfo->m_pColModel;
            if (!colModel) {
                CColModel* created = new CColModel();
                modelInfo->SetColModel(created, true);
                colModel = nullptr; // quirk, see above
            }
            if (version == 2)
                LoadCollisionModelVer3(
                    tempBuffer, sizeField - 0x18, *colModel,
                    modelName);
            else if (version == 1)
                LoadCollisionModelVer2(
                    tempBuffer, sizeField - 0x18, *colModel,
                    modelName);
            else if (version == 0)
                LoadCollisionModel(tempBuffer, *colModel,
                                   modelName);
            colModel->m_level = area;
        }
    }
    CFileMgr_CloseFile(file);
}

// 0x5524A0
void CFileLoader::LoadAtomicFile(const char* name) {
    RwStream* stream = RwStreamOpenFile(name, 1);
    if (RwStreamFindChunk(stream, 0x10, nullptr, nullptr)) {
        RpClump* clump = RpClumpStreamRead(stream);
        if (clump) {
            RpClumpForAllAtomics(clump, FindRelatedModelInfoCB,
                                 clump);
            RpClumpDestroy(clump);
        }
    }
    RwStreamClose(stream, nullptr);
}

// 0x552518
void CFileLoader::LoadClumpFile(const char* name) {
    RwStream* stream = RwStreamOpenFile(name, 1);
    while (RwStreamFindChunk(stream, 0x10, nullptr, nullptr)) {
        RpClump* clump = RpClumpStreamRead(stream);
        if (!clump)
            continue;
        CBaseModelInfo* modelInfo = CModelInfo::GetModelInfo(
            GetFrameNodeName(clump->frame), nullptr);
        if (modelInfo)
            static_cast<CClumpModelInfo*>(modelInfo)
                ->SetClump(clump);
        else
            RpClumpDestroy(clump);
    }
    RwStreamClose(stream, nullptr);
}

// External helpers for LoadScene (mangled TERAMATI).
extern int32 CIplStore_GetNewIplEntityIndexArray(int32 count)
    asm("_ZN9CIplStore25GetNewIplEntityIndexArrayEi");
extern CEntity** CIplStore_GetIplEntityIndexArray(int32 index)
    asm("_ZN9CIplStore22GetIplEntityIndexArrayEi");
extern int32 CIplStore_SetupRelatedIpls(const char* name,
                                        int32 index,
                                        CEntity** entities)
    asm("_ZN9CIplStore16SetupRelatedIplsEPKciPP7CEntity");
extern void CIplStore_RemoveRelatedIpls(int32 index)
    asm("_ZN9CIplStore17RemoveRelatedIplsEi");
extern bool CColAccel_isCacheLoading()
    asm("_ZN9CColAccel14isCacheLoadingEv");
extern void CColAccel_addIPLEntity(CEntity** entities, int32 count,
                                   int32 index)
    asm("_ZN9CColAccel12addIPLEntityEPP7CEntityii");
extern void CColAccel_cacheIPLSection(CEntity** entities, int32 count)
    asm("_ZN9CColAccel15cacheIPLSectionEPP7CEntityi");
enum eZoneType : int32; // eLevelName from Core/World.h
extern void CTheZones_CreateZone(char* name, eZoneType type,
                                 float x1, float y1, float z1,
                                 float x2, float y2, float z2,
                                 eLevelName level, char* text)
    asm("_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_");

// 0x5525AC
void CFileLoader::LoadObjectTypes(const char* name) {
    unsigned long long file = CFileMgr_OpenFile(name, "rb");
    char filename[0x48]; // copied but never read (TERAMATI)
    std::strcpy(filename, name);
    int32 section = 0;
    int32 pathNode = -1;
    int32 pathType = 0;
    int32 pathGroup = 0;
    char* line = LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (section != 0 && line[0] == 'e' && line[1] == 'n' &&
                line[2] == 'd') {
                section = 0;
            } else if (section != 0) {
                switch (section) {
                case 1:
                    LoadObject(line);
                    break;
                case 2:
                    break;
                case 3:
                    LoadTimeObject(line);
                    break;
                case 4:
                    LoadWeaponObject(line);
                    break;
                case 5:
                    LoadClumpObject(line);
                    break;
                case 6:
                    LoadAnimatedClumpObject(line);
                    break;
                case 7:
                    LoadVehicleObject(line);
                    break;
                case 8:
                    LoadPedObject(line);
                    break;
                case 9:
                    if (pathNode == -1) {
                        char pathName[0xA8];
                        std::sscanf(line, "%d %d %s", &pathType,
                                    &pathGroup, pathName);
                        pathNode = 0;
                    } else {
                        if (pathType == 0)
                            LoadPedPathNode(line, pathGroup,
                                            pathNode);
                        else if (pathType == 1)
                            LoadCarPathNode(line, pathGroup,
                                            pathNode, false);
                        else if (pathType == 2)
                            LoadCarPathNode(line, pathGroup,
                                            pathNode, true);
                        pathNode = pathNode + 1 == 12 ? -1
                                                      : pathNode + 1;
                    }
                    break;
                case 10:
                    Load2dEffect(line);
                    break;
                case 11:
                    LoadTXDParent(line);
                    break;
                default:
                    break;
                }
            } else {
                // Section headers matched on the first 4 chars.
                if (std::strncmp(line, "2dfx", 4) == 0)
                    section = 10;
                else if (std::strncmp(line, "anim", 4) == 0)
                    section = 6;
                else if (std::strncmp(line, "cars", 4) == 0)
                    section = 7;
                else if (std::strncmp(line, "hier", 4) == 0)
                    section = 5;
                else if (std::strncmp(line, "objs", 4) == 0)
                    section = 1;
                else if (std::strncmp(line, "path", 4) == 0)
                    section = 9;
                else if (std::strncmp(line, "peds", 4) == 0)
                    section = 8;
                else if (std::strncmp(line, "tobj", 4) == 0)
                    section = 3;
                else if (std::strncmp(line, "txdp", 4) == 0)
                    section = 11;
                else if (std::strncmp(line, "weap", 4) == 0)
                    section = 4;
                else
                    section = 0;
            }
        }
        line = LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}

// 0x553DBC. Quirk (TERAMATI): a "path" header sets section 1,
// whose handler falls through to the post-processing; the path
// node section 7 is only reachable from its own handler, so IPL
// path sections truncate the file.
void CFileLoader::LoadScene(const char* name) {
    gNumLoadedBuildings = 0;
    unsigned long long file = CFileMgr_OpenFile(name, "rb");
    int32 section = 0;
    int32 pathNode = -1;
    int32 pathType = 0;
    char* line = LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (section != 0 && line[0] == 'e' && line[1] == 'n' &&
                line[2] == 'd') {
                section = 0;
            } else if (section != 0) {
                switch (section) {
                case 1:
                    goto postProcess; // quirk, see above
                case 2:
                    gpLoadedBuildings[gNumLoadedBuildings] =
                        LoadObjectInstance(line);
                    gNumLoadedBuildings++;
                    section = 2;
                    break;
                case 3:
                    section = 3;
                    break;
                case 4: {
                    char zoneName[0x20];
                    char zoneText[0x20];
                    int32 type, level;
                    float f[6];
                    if (std::sscanf(line,
                                    "%s %d %f %f %f %f %f %f %d %s",
                                    zoneName, &type, &f[0], &f[1],
                                    &f[2], &f[3], &f[4], &f[5],
                                    &level, zoneText) == 10)
                        CTheZones_CreateZone(
                            zoneName,
                            static_cast<eZoneType>(type), f[0], f[1],
                            f[2], f[3], f[4], f[5],
                            static_cast<eLevelName>(level),
                            zoneText);
                    section = 4;
                    break;
                }
                case 5:
                    LoadCullZone(line);
                    section = 5;
                    break;
                case 6:
                    LoadOcclusionVolume(line, name);
                    section = 6;
                    break;
                case 7:
                    if (pathNode == -1) {
                        char pathName[0x30];
                        int32 pathGroupUnused;
                        std::sscanf(line, "%d %d %s", &pathType,
                                    &pathGroupUnused, pathName);
                        pathNode = 0;
                    } else {
                        if (pathType == 0)
                            LoadPedPathNode(line, -1, pathNode);
                        else if (pathType == 1)
                            LoadCarPathNode(line, -1, pathNode,
                                            false);
                        else if (pathType == 2)
                            LoadCarPathNode(line, -1, pathNode,
                                            true);
                        pathNode = pathNode + 1 == 12 ? -1
                                                      : pathNode + 1;
                    }
                    section = 7;
                    break;
                case 8:
                    LoadGarage(line);
                    section = 8;
                    break;
                case 9:
                    LoadEntryExit(line);
                    section = 9;
                    break;
                case 10:
                    LoadPickup(line);
                    section = 10;
                    break;
                case 11: {
                    CFileCarGenerator gen;
                    if (std::sscanf(
                            line,
                            "%f %f %f %f %d %d %d %d %d %d %d %d",
                            &gen.m_x, &gen.m_y, &gen.m_z, &gen.m_r,
                            &gen.m_modelID, &gen.m_col1, &gen.m_col2,
                            &gen.m_flagVal, &gen.m_alarmChance,
                            &gen.m_lockedChance, &gen.m_minDelay,
                            &gen.m_maxDelay) == 12)
                        LoadCarGenerator(&gen, 0);
                    section = 11;
                    break;
                }
                case 12:
                    LoadStuntJump(line);
                    section = 12;
                    break;
                case 13:
                    LoadTimeCyclesModifier(line);
                    section = 13;
                    break;
                case 14:
                    LoadAudioZone(line);
                    section = 14;
                    break;
                default:
                    break;
                }
            } else {
                if (std::strncmp(line, "cull", 4) == 0)
                    section = 5;
                else if (std::strncmp(line, "inst", 4) == 0)
                    section = 2;
                else if (std::strncmp(line, "mult", 4) == 0)
                    section = 3;
                else if (std::strncmp(line, "zone", 4) == 0) {
                    // The header line itself is parsed as a zone.
                    char zoneName[0x20];
                    char zoneText[0x20];
                    int32 type, level;
                    float f[6];
                    if (std::sscanf(line,
                                    "%s %d %f %f %f %f %f %f %d %s",
                                    zoneName, &type, &f[0], &f[1],
                                    &f[2], &f[3], &f[4], &f[5],
                                    &level, zoneText) == 10)
                        CTheZones_CreateZone(
                            zoneName,
                            static_cast<eZoneType>(type), f[0], f[1],
                            f[2], f[3], f[4], f[5],
                            static_cast<eLevelName>(level),
                            zoneText);
                    section = 4;
                } else if (std::strncmp(line, "enex", 4) == 0)
                    section = 9;
                else if (std::strncmp(line, "cars", 4) == 0)
                    section = 11;
                else if (std::strncmp(line, "grge", 4) == 0)
                    section = 8;
                else if (std::strncmp(line, "occl", 4) == 0)
                    section = 6;
                else if (std::strncmp(line, "path", 4) == 0)
                    section = 1; // quirk, see above
                else if (std::strncmp(line, "pick", 4) == 0)
                    section = 10;
                else if (std::strncmp(line, "jump", 4) == 0)
                    section = 12;
                else if (std::strncmp(line, "auzo", 4) == 0)
                    section = 14;
                else if (std::strncmp(line, "tcyc", 4) == 0)
                    section = 13;
                // Unknown headers leave the section unchanged.
            }
        }
        line = LoadLine(file);
    }
postProcess:
    CFileMgr_CloseFile(file);
    int32 iplIndex = -1;
    if (gNumLoadedBuildings >= 1) {
        iplIndex =
            CIplStore_GetNewIplEntityIndexArray(gNumLoadedBuildings);
        CEntity** array =
            CIplStore_GetIplEntityIndexArray(iplIndex);
        if (gNumLoadedBuildings >= 1)
            std::memcpy(array, gpLoadedBuildings,
                        gNumLoadedBuildings * sizeof(CEntity*));
    }
    int32 numRelated = CIplStore_SetupRelatedIpls(
        name, iplIndex, &gpLoadedBuildings[gNumLoadedBuildings]);
    if (gNumLoadedBuildings >= 1) {
        for (int32 i = 0; i < gNumLoadedBuildings; i++) {
            CEntity* entity = gpLoadedBuildings[i];
            int64 lodIndex =
                reinterpret_cast<int64>(entity->m_pLod);
            if (lodIndex == -1) {
                entity->m_pLod = nullptr;
            } else {
                CEntity* lod = gpLoadedBuildings[lodIndex];
                entity->m_pLod = lod;
                lod->numLodChildren++;
            }
        }
    }
    int32 total = gNumLoadedBuildings + numRelated;
    for (int32 i = 0; i < total; i++) {
        if (i >= gNumLoadedBuildings &&
            CColAccel_isCacheLoading())
            continue;
        if (i >= gNumLoadedBuildings)
            CColAccel_addIPLEntity(gpLoadedBuildings,
                                   gNumLoadedBuildings, i);
        CEntity* entity = gpLoadedBuildings[i];
        CBaseModelInfo* modelInfo =
            CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex];
        if (entity->numLodChildren != 0 ||
            modelInfo->m_lodDistance * LODDistMultiplier() > 300.0f)
            entity->SetupBigBuilding();
        CEntity* lod = entity->m_pLod;
        if (!lod)
            continue;
        if (lod->numLodChildren - 1 != 0) {
            if (!(modelInfo->m_flags & 0x20)) {
                lod->numLodChildren--;
                entity->m_pLod = nullptr;
            } else {
                modelInfo->m_lodDistance = 400.0f;
            }
            continue;
        }
        if (entity->m_nFlags.bUnderwater)
            lod->m_nFlags.bUnderwater = true;
        CBaseModelInfo* lodModelInfo =
            CModelInfo::ms_modelInfoPtrs[lod->m_nModelIndex];
        CColModel* colModel = modelInfo->m_pColModel;
        if (colModel &&
            lodModelInfo->m_pColModel != colModel) {
            lodModelInfo->DeleteCollisionModel();
            lodModelInfo->SetColModel(colModel, false);
        }
    }
    CColAccel_cacheIPLSection(gpLoadedBuildings,
                              gNumLoadedBuildings);
    for (int32 i = 0; i < gNumLoadedBuildings; i++)
        CWorld::Add(gpLoadedBuildings[i]);
    CIplStore_RemoveRelatedIpls(iplIndex);
}

// 0x554644
void CFileLoader::SaveTexDictionary(RwTexDictionary* dict,
                                    const char* name) {
    RwStream* stream = RwStreamOpenFile(name, 2);
    if (stream) {
        RwTexDictionaryStreamWrite(dict, stream);
        RwStreamClose(stream, nullptr);
    }
}

// 0x5546C8
RpAtomic* CFileLoader::FindRelatedModelInfoCB(RpAtomic* atomic,
                                              void* data) {
    char name[0x18];
    bool damaged;
    GetNameAndDamage(
        GetFrameNodeName(
            *reinterpret_cast<RwFrame**>(
                reinterpret_cast<char*>(atomic) + 0x8)),
        name, damaged);
    int32 index;
    CBaseModelInfo* modelInfo =
        CModelInfo::GetModelInfo(name, &index);
    if (!modelInfo)
        return atomic;
    CAtomicModelInfo* atomicModelInfo = modelInfo->AsAtomicModelInfoPtr();
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, nullptr);
    if (damaged)
        atomicModelInfo->AsDamageAtomicModelInfoPtr()->SetDamagedAtomic(atomic);
    else
        atomicModelInfo->SetAtomic(atomic);
    RpClumpRemoveAtomic(static_cast<RpClump*>(data), atomic);
    RpAtomicSetFrame(atomic, RwFrameCreate());
    SetModelInfoIndex(atomic, index);
    return atomic;
}

// External helpers for the IDE object loaders (mangled TERAMATI).
void SetAtomicModelInfoFlags(CAtomicModelInfo* modelInfo,
                             uint32 flags); // _Z23SetAtomicModelInfoFlagsP16CAtomicModelInfoj @ 0x556530
extern CColModel CTempColModels_ms_colModelWeapon
    asm("_ZN14CTempColModels17ms_colModelWeaponE");
extern CColModel CTempColModels_ms_colModelBBox
    asm("_ZN14CTempColModels15ms_colModelBBoxE");
extern CColModel CTempColModels_ms_colModelPed1
    asm("_ZN14CTempColModels15ms_colModelPed1E");

namespace {
// Shared tail of the IDE loaders: hash, name, tex dictionary.
void InitModelInfo(CBaseModelInfo* modelInfo, int32 id,
                   const char* name, const char* txdName) {
    modelInfo->m_hashKey = CKeyGen::GetUppercaseKey(name);
    std::strcpy(modelInfo->m_modelName, name);
    modelInfo->SetTexDictionary(txdName,
                                CStreaming::GetModelCDName(id));
}
} // namespace

// 0x5547BC
int32 CFileLoader::LoadObject(const char* line) {
    int32 id;
    char name[0x18];
    char txdName[0x18];
    float lodDistance;
    int32 flags;
    int32 numLodDistances;
    float extraLod[2];
    if (std::sscanf(line, "%d %s %s %f %d", &id, name, txdName,
                    &lodDistance, &flags) != 5 ||
        lodDistance < 4.0f) {
        if (std::sscanf(line, "%d %s %s %d", &id, name, txdName,
                        &numLodDistances) != 4)
            return -1;
        if (numLodDistances == 1)
            std::sscanf(line, "%d %s %s %d %f %d", &id, name,
                        txdName, &numLodDistances, &lodDistance,
                        &flags);
        else if (numLodDistances == 2)
            std::sscanf(line, "%d %s %s %d %f %f %d", &id, name,
                        txdName, &numLodDistances, &lodDistance,
                        &extraLod[0], &flags); // batch48 A/B: lod pertama
        else if (numLodDistances == 3)
            std::sscanf(line, "%d %s %s %d %f %f %f %d", &id, name,
                        txdName, &numLodDistances, &lodDistance,
                        &extraLod[0], &extraLod[1], &flags);
    }
    CAtomicModelInfo* modelInfo =
        (flags & 0x1000) ? CModelInfo::AddDamageAtomicModel(id)
                         : CModelInfo::AddAtomicModel(id);
    modelInfo->m_lodDistance = lodDistance;
    InitModelInfo(modelInfo, id, name, txdName);
    SetAtomicModelInfoFlags(modelInfo, flags);
    return id;
}

// 0x554970
int32 CFileLoader::LoadTimeObject(const char* line) {
    int32 id;
    char name[0x18];
    char txdName[0x18];
    float lodDistance;
    int32 flags;
    int32 timeOn;
    int32 timeOff;
    int32 numLodDistances;
    float extraLod[2];
    if (std::sscanf(line, "%d %s %s %f %d %d %d", &id, name,
                    txdName, &lodDistance, &flags, &timeOn,
                    &timeOff) != 7 ||
        lodDistance < 4.0f) {
        if (std::sscanf(line, "%d %s %s %d", &id, name, txdName,
                        &numLodDistances) != 4)
            return -1;
        if (numLodDistances == 1)
            std::sscanf(line, "%d %s %s %d %f %d %d %d", &id, name,
                        txdName, &numLodDistances, &lodDistance,
                        &flags, &timeOn, &timeOff);
        else if (numLodDistances == 2)
            std::sscanf(line, "%d %s %s %d %f %f %d %d %d", &id,
                        name, txdName, &numLodDistances,
                        &lodDistance, &extraLod[0], &flags,
                        &timeOn, &timeOff);
        else if (numLodDistances == 3)
            std::sscanf(line, "%d %s %s %d %f %f %f %d %d %d", &id,
                        name, txdName, &numLodDistances,
                        &lodDistance, &extraLod[0], &extraLod[1],
                        &flags, &timeOn, &timeOff);
    }
    CAtomicModelInfo* modelInfo = CModelInfo::AddTimeModel(id);
    CTimeInfo* timeInfo = modelInfo->GetTimeInfo();
    modelInfo->m_lodDistance = lodDistance;
    InitModelInfo(modelInfo, id, name, txdName);
    timeInfo->m_on = static_cast<uint8>(timeOn);
    timeInfo->m_off = static_cast<uint8>(timeOff);
    SetAtomicModelInfoFlags(modelInfo, flags);
    CTimeInfo* other = timeInfo->FindOtherTimeModel(name);
    if (other)
        other->m_otherModel = static_cast<int16>(id);
    return id;
}

// 0x554B80. The sscanf result is ignored (TERAMATI).
int32 CFileLoader::LoadWeaponObject(const char* line) {
    int32 id;
    char name[0x18];
    char txdName[0x18];
    char animName[0x10];
    int32 unused;
    float lodDistance;
    std::sscanf(line, "%d %s %s %s %d %f", &id, name, txdName,
                animName, &unused, &lodDistance);
    CBaseModelInfo* modelInfo = CModelInfo::AddWeaponModel(id);
    modelInfo->m_hashKey = CKeyGen::GetUppercaseKey(name);
    std::strcpy(modelInfo->m_modelName, name);
    modelInfo->m_lodDistance = lodDistance;
    modelInfo->SetTexDictionary(txdName,
                                CStreaming::GetModelCDName(id));
    modelInfo->SetAnimFile(animName);
    modelInfo->SetColModel(&CTempColModels_ms_colModelWeapon,
                           false);
    return id;
}

// 0x554C54
int32 CFileLoader::LoadClumpObject(const char* line) {
    int32 id = -1;
    char name[0x18];
    char txdName[0x18];
    if (std::sscanf(line, "%d %s %s", &id, name, txdName) != 3)
        return -1; // A/B batch43: "123" orig ret=-1, bukan id
    CBaseModelInfo* modelInfo = CModelInfo::AddClumpModel(id);
    InitModelInfo(modelInfo, id, name, txdName);
    modelInfo->SetColModel(&CTempColModels_ms_colModelBBox, false);
    return id;
}

// 0x554D14
int32 CFileLoader::LoadAnimatedClumpObject(const char* line) {
    int32 id = -1;
    char name[0x18];
    char txdName[0x18];
    char animName[0x18] = "null";
    float lodDistance = 2000.0f;
    int32 flags = -1;
    if (std::sscanf(line, "%d %s %s %s %f %d", &id, name, txdName,
                    animName, &lodDistance, &flags) != 6)
        return -1; // pola LoadClumpObject (A/B batch43)
    CBaseModelInfo* modelInfo = CModelInfo::AddClumpModel(id);
    InitModelInfo(modelInfo, id, name, txdName);
    modelInfo->m_lodDistance = lodDistance;
    modelInfo->SetAnimFile(animName);
    uint16 modelFlags = modelInfo->m_flags;
    // batch47 disasm 0x554DD4: csel ne memilih versi orr
    // — empat flag pertama SET bila bit flags ada,
    // CLEAR bila tidak (rev lama terbalik; batch46
    // modeldef animated m_flags orig 0xfbb7 rev 0xfba9).
    modelFlags = (flags & 0xC)
                     ? (modelFlags | 0x2)
                     : (modelFlags & ~0x2);   // drawLast
    modelFlags = (flags & 0x8)
                     ? (modelFlags | 0x4)
                     : (modelFlags & ~0x4);   // drawAdditive
    modelFlags = (flags & 0x40)
                     ? (modelFlags | 0x8)
                     : (modelFlags & ~0x8);   // dontWriteZBuffer
    modelFlags = (flags & 0x80)
                     ? (modelFlags | 0x10)
                     : (modelFlags & ~0x10);  // dontCastShadowsOn
    modelFlags = (flags & 0x200000)
                     ? (modelFlags & ~0x40)
                     : (modelFlags | 0x40);  // isBackFaceCulled
    modelFlags = (flags & 0x20)
                     ? (modelFlags | 0x400)
                     : (modelFlags & ~0x400); // dontCollideWithFlyer
    modelInfo->m_flags = modelFlags;
    if (std::strcmp(animName, "null") != 0)
        modelInfo->m_flags |= 0x100;
    return id;
}

// External helpers for LoadVehicleObject / LoadTXDParent
// (mangled TERAMATI).
extern int32 CTxdStore_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
extern int32 CTxdStore_AddTxdSlot(const char* name,
                                  const char* archive, bool unknown)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
extern void* CTxdStore_ms_pTxdPool asm("_ZN9CTxdStore11ms_pTxdPoolE");
extern int32 cHandlingDataMgr_GetHandlingId(void* mgr,
                                            const char* name)
    asm("_ZN16cHandlingDataMgr13GetHandlingIdEPKc");
extern uint8 mod_HandlingManager[] asm("mod_HandlingManager");

namespace {
// Txd pool entries are 0x40 bytes; the parent slot is the int16
// at +0x0A (TERAMATI). The pool object pointer is at +0x00.
void SetTxdParent(int32 slot, int32 parentSlot) {
    char* objects =
        *reinterpret_cast<char**>(CTxdStore_ms_pTxdPool);
    *reinterpret_cast<int16*>(objects + slot * 0x40 + 0xA) =
        static_cast<int16>(parentSlot);
}
} // namespace

// 0x554EA4. The sscanf result is ignored (TERAMATI).
int32 CFileLoader::LoadVehicleObject(const char* line) {
    int32 vehicleTxd = CTxdStore_FindTxdSlot("vehicle");
    if (vehicleTxd == -1)
        vehicleTxd = CTxdStore_AddTxdSlot("vehicle", "txd", true);
    int32 id = -1;
    char name[0x18];
    char txdName[0x18];
    char typeName[0x10];
    char handlingName[0x10];
    char gameName[0x10];
    char animGroup[0x10];
    char className[0x10];
    int32 freq;
    int32 flags;
    uint32 compRules;
    int32 wheelId = 0;
    float wheelScale = 1.0f;
    float wheelScaleRear = 1.0f;
    int32 wheelUpgradeClass = -1;
    std::sscanf(line, "%d %s %s %s %s %s %s %s %d %d %x %d %f %f %d",
                &id, name, txdName, typeName, handlingName,
                gameName, animGroup, className, &freq, &flags,
                &compRules, &wheelId, &wheelScale, &wheelScaleRear,
                &wheelUpgradeClass);
    CVehicleModelInfo* modelInfo =
        CModelInfo::AddVehicleModel(id);
    InitModelInfo(modelInfo, id, name, txdName);
    SetTxdParent(modelInfo->m_txdIndex, vehicleTxd);
    modelInfo->SetAnimFile(animGroup);
    for (char* p = gameName + 1; *p; p++) {
        if (*p == '_')
            *p = ' ';
    }
    std::strncpy(modelInfo->m_gameName, gameName, 8);
    modelInfo->m_flags = static_cast<int8>(flags);
    modelInfo->m_compRules = compRules;
    if (std::strcmp(typeName, "car") == 0 ||
        std::strcmp(typeName, "mtruck") == 0 ||
        std::strcmp(typeName, "quad") == 0 ||
        std::strcmp(typeName, "heli") == 0 ||
        std::strcmp(typeName, "plane") == 0 ||
        std::strcmp(typeName, "trailer") == 0) {
        modelInfo->m_wheelScale = wheelScale;
        modelInfo->m_wheelScaleRear = wheelScaleRear;
        modelInfo->m_wheelId = static_cast<int16>(wheelId);
        modelInfo->m_vehicleType =
            std::strcmp(typeName, "car") == 0
                ? VEHICLE_TYPE_CAR
                : std::strcmp(typeName, "mtruck") == 0
                      ? VEHICLE_TYPE_MONSTERTRUCK
                      : std::strcmp(typeName, "quad") == 0
                            ? VEHICLE_TYPE_QUADBIKE
                            : std::strcmp(typeName, "heli") == 0
                                  ? VEHICLE_TYPE_HELI
                                  : std::strcmp(typeName, "plane") ==
                                            0
                                        ? VEHICLE_TYPE_PLANE
                                        : VEHICLE_TYPE_TRAILER;
    } else if (std::strcmp(typeName, "boat") == 0) {
        modelInfo->m_vehicleType = VEHICLE_TYPE_BOAT;
    } else if (std::strcmp(typeName, "train") == 0) {
        modelInfo->m_vehicleType = VEHICLE_TYPE_TRAIN;
    } else if (std::strcmp(typeName, "f_heli") == 0) {
        modelInfo->m_vehicleType = VEHICLE_TYPE_HELI;
    } else if (std::strcmp(typeName, "f_plane") == 0) {
        modelInfo->m_wheelScale = 1.0f;
        modelInfo->m_wheelScaleRear = 1.0f;
        modelInfo->m_wheelId = static_cast<int16>(wheelId);
        modelInfo->m_vehicleType = VEHICLE_TYPE_FAKE_PLANE;
    } else if (std::strcmp(typeName, "bike") == 0 ||
               std::strcmp(typeName, "bmx") == 0) {
        modelInfo->m_wheelScale = wheelScale;
        modelInfo->m_wheelScaleRear = wheelScaleRear;
        modelInfo->m_steerAngle = static_cast<float>(wheelId);
        modelInfo->m_vehicleType =
            std::strcmp(typeName, "bike") == 0 ? VEHICLE_TYPE_BIKE
                                               : VEHICLE_TYPE_BMX;
    }
    // Unknown types leave m_vehicleType untouched (TERAMATI).
    modelInfo->m_handlingId = static_cast<int16>(
        cHandlingDataMgr_GetHandlingId(mod_HandlingManager,
                                       handlingName));
    modelInfo->m_wheelUpgradeClass =
        static_cast<int8>(wheelUpgradeClass);
    static const struct {
        const char* name;
        int8 inList;
    } kClasses[] = {
        {"normal", 0},     {"poorfamily", 1}, {"richfamily", 2},
        {"executive", 3},  {"worker", 4},     {"big", 5},
        {"taxi", 6},       {"moped", 7},      {"motorbike", 8},
        {"leisureboat", 9},{"workerboat", 10},{"bicycle", 11},
        {"ignore", -1},
    };
    for (const auto& cls : kClasses) {
        if (std::strcmp(className, cls.name) == 0) {
            modelInfo->m_inList = cls.inList;
            break;
        }
    }
    modelInfo->m_freq = static_cast<int16>(freq);
    return id;
}

// External helpers for LoadPedObject (mangled TERAMATI).
extern int32 CPedType_FindPedType(char* name)
    asm("_ZN8CPedType11FindPedTypeEPc");
extern int32 CPedStats_GetPedStatType(char* name)
    asm("_ZN9CPedStats14GetPedStatTypeEPc");
extern int32 CAnimManager_ms_numAnimAssocDefinitions
    asm("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE");
extern const char* CAnimManager_GetAnimGroupName(int32 group)
    asm("_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
extern int16 CAEPedSpeechAudioEntity_GetAudioPedType(char* name)
    asm("_ZN23CAEPedSpeechAudioEntity15GetAudioPedTypeEPc");
extern int16 CAEPedSpeechAudioEntity_GetVoice(char* name,
                                              int16 audioPedType)
    asm("_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs");

// 0x5553E4. The sscanf result is ignored (TERAMATI).
int32 CFileLoader::LoadPedObject(const char* line) {
    int32 id = -1;
    char name[0x18];
    char txdName[0x18];
    char pedTypeName[0x18];
    char statName[0x18];
    char animGroupName[0x18];
    uint32 drivesWhichCars;
    uint32 flags;
    char animFile[0x18];
    int32 radio1;
    int32 radio2;
    char audioTypeName[0x18];
    char firstVoiceName[0x18];
    char lastVoiceName[0x18];
    std::sscanf(line, "%d %s %s %s %s %s %x %x %s %d %d %s %s %s",
                &id, name, txdName, pedTypeName, statName,
                animGroupName, &drivesWhichCars, &flags, animFile,
                &radio1, &radio2, audioTypeName, firstVoiceName,
                lastVoiceName);
    CPedModelInfo* modelInfo = CModelInfo::AddPedModel(id);
    InitModelInfo(modelInfo, id, name, txdName);
    modelInfo->SetAnimFile(animFile);
    modelInfo->SetColModel(&CTempColModels_ms_colModelPed1, false);
    modelInfo->m_defaultPedType = static_cast<ePedType>(
        CPedType_FindPedType(pedTypeName));
    modelInfo->m_defaultPedStats = static_cast<ePedStats>(
        CPedStats_GetPedStatType(statName));
    int32 animGroup = CAnimManager_ms_numAnimAssocDefinitions;
    for (int32 i = 0;
         i < CAnimManager_ms_numAnimAssocDefinitions; i++) {
        if (std::strcmp(animGroupName,
                        CAnimManager_GetAnimGroupName(i)) == 0) {
            animGroup = i;
            break;
        }
    }
    modelInfo->m_motionAnimGroup =
        static_cast<AssocGroupId>(animGroup);
    modelInfo->m_drivesWhichCars =
        static_cast<uint16>(drivesWhichCars);
    modelInfo->m_flags = static_cast<uint16>(flags);
    modelInfo->m_radio1 = static_cast<int8>(radio1 + 1);
    modelInfo->m_radio2 = static_cast<int8>(radio2 + 1);
    // Race from the first two letters of the model name.
    auto raceOf = [](char c) -> int32 {
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
        switch (c) {
        case 'B': return 1;
        case 'H': return 4;
        case 'I': return 3;
        case 'O': return 3;
        case 'W': return 2;
        default: return -1;
        }
    };
    int32 race = raceOf(name[0]);
    if (race < 0) {
        race = raceOf(name[1]);
        if (race < 0)
            race = 0;
    }
    modelInfo->m_Race = static_cast<uint8>(race);
    modelInfo->m_AudioPedType =
        CAEPedSpeechAudioEntity_GetAudioPedType(audioTypeName);
    modelInfo->m_FirstVoice = CAEPedSpeechAudioEntity_GetVoice(
        firstVoiceName, modelInfo->m_AudioPedType);
    modelInfo->m_LastVoice = CAEPedSpeechAudioEntity_GetVoice(
        lastVoiceName, modelInfo->m_AudioPedType);
    modelInfo->m_NextVoice = modelInfo->m_FirstVoice;
    return id;
}

// 0x55565C. Note the field order differs from the inline path
// header parse in LoadObjectTypes (TERAMATI).
int32 CFileLoader::LoadPathHeader(const char* line, int32& group) {
    int32 type;
    char name[0xA8];
    std::sscanf(line, "%d %d %s", &group, &type, name);
    return type;
}

// External CPathFind helpers (mangled TERAMATI).
extern uint8 ThePaths[] asm("ThePaths");
extern void CPathFind_StoreNodeInfoPed(
    void* self, int16 group, int16 node, int8 f1, int8 f2,
    int16 x, int16 y, int16 z, float f7, bool f3, uint8 width,
    bool f13, uint8 zero)
    asm("_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh");
extern void CPathFind_StoreDetachedNodeInfoPed(
    void* self, int32 node, int8 f1, int32 f2, float x, float y,
    float z, float f7, bool f3, bool flag0, bool flag2,
    uint8 width, bool flag11, uint8 f13, bool zero)
    asm("_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb");
extern void CPathFind_StoreNodeInfoCar(
    void* self, int16 group, int16 node, int8 f1, int8 f2,
    int16 x, int16 y, int16 z, float f7, int8 f8, int8 f9,
    bool flag0, bool flag2, uint8 f10, bool flag1, bool boat,
    uint8 width, uint8 f13)
    asm("_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh");
extern void CPathFind_StoreDetachedNodeInfoCar(
    void* self, int32 node, int8 f1, int32 f2, float x, float y,
    float z, float f7, int8 f8, int8 f9, bool flag0, bool flag2,
    uint8 f10, bool zero, bool flag1, uint8 width, bool boat,
    uint8 f13)
    asm("_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh");
extern void CPathFind_AllocatePathFindInfoMem(void* self)
    asm("_ZN9CPathFind23AllocatePathFindInfoMemEv");

namespace {
// Path node line fields (names INFERENSI).
struct PathNodeFields {
    int32 f1, f2, f3;
    float x, y, z, f7;
    int32 f8, f9, f10, flags;
    float width;
    int32 f13;
};
void LoadPathNodeFields(const char* line, PathNodeFields& f) {
    f.width = 1.0f;
    f.f13 = 0;
    std::sscanf(line, "%d %d %d %f %f %f %f %d %d %d %d %f %d",
                &f.f1, &f.f2, &f.f3, &f.x, &f.y, &f.z, &f.f7,
                &f.f8, &f.f9, &f.f10, &f.flags, &f.width, &f.f13);
}
} // namespace

// 0x555694
void CFileLoader::LoadPedPathNode(const char* line, int32 group,
                                  int32 node) {
    PathNodeFields f;
    LoadPathNodeFields(line, f);
    if (group != -1) {
        CPathFind_StoreNodeInfoPed(
            ThePaths, static_cast<int16>(group),
            static_cast<int16>(node), static_cast<int8>(f.f1),
            static_cast<int8>(f.f2),
            static_cast<int16>(static_cast<int32>(f.x)),
            static_cast<int16>(static_cast<int32>(f.y)),
            static_cast<int16>(static_cast<int32>(f.z)), f.f7,
            f.f3 != 0,
            static_cast<uint8>(static_cast<int32>(f.width * 15.0f)),
            f.f13 != 0, 0);
    } else {
        CPathFind_StoreDetachedNodeInfoPed(
            ThePaths, node, static_cast<int8>(f.f1), f.f2,
            static_cast<float>(static_cast<int32>(f.x)),
            static_cast<float>(static_cast<int32>(f.y)),
            static_cast<float>(static_cast<int32>(f.z)), f.f7,
            f.f3 != 0, (f.flags & 1) != 0, (f.flags & 4) != 0,
            static_cast<uint8>(static_cast<int32>(f.width * 15.0f)),
            (f.flags & 0x800) != 0, static_cast<uint8>(f.f13),
            false);
    }
}

// 0x5557F8
void CFileLoader::LoadCarPathNode(const char* line, int32 group,
                                  int32 node, bool boat) {
    PathNodeFields f;
    LoadPathNodeFields(line, f);
    if (group != -1) {
        CPathFind_StoreNodeInfoCar(
            ThePaths, static_cast<int16>(group),
            static_cast<int16>(node), static_cast<int8>(f.f1),
            static_cast<int8>(f.f2),
            static_cast<int16>(static_cast<int32>(f.x)),
            static_cast<int16>(static_cast<int32>(f.y)),
            static_cast<int16>(static_cast<int32>(f.z)), f.f7,
            static_cast<int8>(f.f8), static_cast<int8>(f.f9),
            (f.flags & 1) != 0, (f.flags & 4) != 0,
            static_cast<uint8>(f.f10), (f.flags & 2) != 0, boat,
            static_cast<uint8>(static_cast<int32>(f.width * 15.0f)),
            static_cast<uint8>(f.f13));
    } else {
        CPathFind_StoreDetachedNodeInfoCar(
            ThePaths, node, static_cast<int8>(f.f1), f.f2,
            static_cast<float>(static_cast<int32>(f.x)),
            static_cast<float>(static_cast<int32>(f.y)),
            static_cast<float>(static_cast<int32>(f.z)), f.f7,
            static_cast<int8>(f.f8), static_cast<int8>(f.f9),
            (f.flags & 1) != 0, (f.flags & 4) != 0,
            // A/B batch43: orig ...,6(f10),0,0,30(width),0,9;
            // urutan lama width sebelum f10 terbukti tertukar.
            static_cast<uint8>(f.f10), false, (f.flags & 2) != 0,
            static_cast<uint8>(static_cast<int32>(f.width * 15.0f)),
            boat,
            static_cast<uint8>(f.f13));
    }
}

// External helpers for Load2dEffect (mangled TERAMATI).
extern void CTxdStore_PushCurrentTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv");
extern void CTxdStore_PopCurrentTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv");
extern void CTxdStore_SetCurrentTxd(int32 slot, const char* name)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");

// 0x55598C. The attr union is written at raw offsets (TERAMATI);
// member names are BELUM TERBUKTI. sscanf results are ignored.
void CFileLoader::Load2dEffect(const char* line) {
    int32 id;
    float x, y, z;
    int32 type;
    std::sscanf(line, "%d %f %f %f %d", &id, &x, &y, &z, &type);
    CTxdStore_PushCurrentTxd();
    CTxdStore_SetCurrentTxd(CTxdStore_FindTxdSlot("particle"),
                            nullptr);
    CStore<C2dEffect, 100>& store = CModelInfo::Get2dEffectStore();
    C2dEffect* effect = &store.m_items[store.m_count++];
    CModelInfo::ms_modelInfoPtrs[id]->Add2dEffect(effect);
    effect->m_posn = CVector(x, y, z);
    effect->m_type = static_cast<uint8>(type);
    uint8* attr = effect->attr;
    auto putByte = [&](int32 offset, int32 value) {
        attr[offset] = static_cast<uint8>(value);
    };
    auto putFloat = [&](int32 offset, float value) {
        std::memcpy(attr + offset, &value, 4);
    };
    switch (type) {
    case 0: { // light
        int32 r, g, b, a;
        std::sscanf(line, "%d %f %f %f %d %d %d %d %d", &id, &x,
                    &y, &z, &type, &r, &g, &b, &a);
        // Two quoted texture names, extracted by hand.
        char texName[2][0x40];
        const char* p = line;
        for (int32 i = 0; i < 2; i++) {
            while (*p != '"')
                p++;
            p++;
            int32 len = 0;
            while (p[len] != '"') {
                texName[i][len] = p[len];
                len++;
            }
            texName[i][len] = '\0';
            p += len + 1;
        }
        float f[4];
        int32 v[9];
        std::sscanf(p, "%f %f %f %f %d %d %d %d %d %d %d %d %d",
                    &f[0], &f[1], &f[2], &f[3], &v[0], &v[1], &v[2],
                    &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]);
        putByte(0x00, r);
        putByte(0x01, g);
        putByte(0x02, b);
        putByte(0x03, a);
        for (int32 i = 0; i < 4; i++)
            putFloat(0x04 + i * 4, f[i]);
        *reinterpret_cast<int16*>(attr + 0x14) =
            static_cast<int16>(v[4]);
        putByte(0x16, v[1]);
        putByte(0x17, v[2]);
        putByte(0x18, v[3]);
        putByte(0x19, v[0]);
        putByte(0x1A, v[5]);
        putByte(0x1B, v[6]);
        putByte(0x1C, v[7]);
        putByte(0x1D, v[8]);
        *reinterpret_cast<RwTexture**>(attr + 0x20) =
            RwTextureRead(texName[0], nullptr);
        *reinterpret_cast<RwTexture**>(attr + 0x28) =
            RwTextureRead(texName[1], nullptr);
        if (v[4] & 4)
            *reinterpret_cast<int16*>(attr + 0x14) &= ~2;
        break;
    }
    case 1: // particle
        std::sscanf(line, "%d %f %f %f %d %s", &id, &x, &y, &z,
                    &type, reinterpret_cast<char*>(attr));
        break;
    case 3: { // ped attractor
        int32 v0, v1, v2;
        float f[9];
        char name[0x20];
        std::sscanf(line,
                    "%d %f %f %f %d %d %f %f %f %f %f %f %f %f %f "
                    "%d %d %s",
                    &id, &x, &y, &z, &type, &v0, &f[0], &f[1],
                    &f[2], &f[3], &f[4], &f[5], &f[6], &f[7], &f[8],
                    &v1, &v2, name);
        for (int32 i = 0; i < 9; i++)
            putFloat(i * 4, f[i]);
        putByte(0x24, v0);
        std::strcpy(reinterpret_cast<char*>(attr + 0x28), name);
        putByte(0x25, v1);
        putByte(0x26, v2);
        break;
    }
    case 5: { // enter/exit; w[field] for sscanf fields 6..38
        int32 w[39];
        float fx, fy, fz, f10;
        for (int32 i = 0; i < 39; i++)
            w[i] = -1;
        w[6] = 0;
        w[14] = 50;
        std::sscanf(
            line,
            "%d %f %f %f %d %d %f %f %f %f %d %d %d %d %d %d %d "
            "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
            "%d %d %d %d",
            &id, &x, &y, &z, &type, &w[6], &fx, &fy, &fz, &f10,
            &w[11], &w[12], &w[13], &w[14], &w[15], &w[16], &w[17],
            &w[18], &w[19], &w[20], &w[21], &w[22], &w[23], &w[24],
            &w[25], &w[26], &w[27], &w[28], &w[29], &w[30], &w[31],
            &w[32], &w[33], &w[34], &w[35], &w[36], &w[37], &w[38]);
        putByte(0x00, w[6]);
        putByte(0x01, w[13]);
        putByte(0x02, static_cast<int32>(fx));
        putByte(0x03, static_cast<int32>(fy));
        putByte(0x04, static_cast<int32>(fz));
        putByte(0x05, w[11]);
        putByte(0x06, w[15]);
        putByte(0x07, w[16]);
        putByte(0x08, w[19]);
        putByte(0x09, w[20]);
        putByte(0x0A, w[17]);
        putByte(0x0B, w[18]);
        putByte(0x0C, w[21]);
        putByte(0x0D, w[22]);
        putByte(0x0E, w[25]);
        putByte(0x0F, w[26]);
        putByte(0x10, w[23]);
        putByte(0x11, w[24]);
        putByte(0x12, w[27]);
        putByte(0x13, w[31]);
        putByte(0x14, w[35]);
        putByte(0x15, w[28]);
        putByte(0x16, w[32]);
        putByte(0x17, w[36]);
        putByte(0x18, w[29]);
        putByte(0x19, w[33]);
        putByte(0x1A, w[37]);
        putByte(0x1B, w[30]);
        putByte(0x1C, w[34]);
        putByte(0x1E, w[12]);
        putByte(0x1F, w[14]);
        putFloat(0x20, f10);
        break;
    }
    case 6: { // roadsign
        float f[7];
        int32 v0, v1, v2;
        char name[0x20];
        std::sscanf(line,
                    "%d %f %f %f %d %f %f %f %f %f %f %f %d %d %s "
                    "%d",
                    &id, &x, &y, &z, &type, &f[0], &f[1], &f[2],
                    &f[3], &f[4], &f[5], &f[6], &v0, &v1, name,
                    &v2);
        for (int32 i = 0; i < 7; i++)
            putFloat(i * 4, f[i]);
        *reinterpret_cast<int16*>(attr + 0x1C) =
            static_cast<int16>(v0);
        putByte(0x1E, v1);
        putByte(0x1F, v2);
        std::strncpy(reinterpret_cast<char*>(attr + 0x20), name,
                     8);
        break;
    }
    case 7: { // trigger point
        float f[5];
        int32 v;
        char names[4][0x28];
        for (int32 i = 0; i < 4; i++)
            std::strcpy(names[i], " ");
        std::sscanf(line, "%d %f %f %f %d %f %f %f %f %f %d %s %s "
                          "%s %s",
                    &id, &x, &y, &z, &type, &f[0], &f[1], &f[2],
                    &f[3], &f[4], &v, names[0], names[1], names[2],
                    names[3]);
        for (int32 i = 0; i < 5; i++)
            putFloat(i * 4, f[i]);
        *reinterpret_cast<int16*>(attr + 0x14) =
            static_cast<int16>(v);
        char* strings = static_cast<char*>(CMemoryMgr::Malloc(0x40));
        *reinterpret_cast<char**>(attr + 0x18) = strings;
        for (int32 i = 0; i < 4; i++)
            std::memcpy(strings + i * 0x10, names[i], 0x10);
        *reinterpret_cast<void**>(attr + 0x20) = nullptr;
        break;
    }
    case 8: { // cover point
        int32 v;
        std::sscanf(line, "%d %f %f %f %d %d", &id, &x, &y, &z,
                    &type, &v);
        *reinterpret_cast<int32*>(attr) = v;
        break;
    }
    case 9: { // escalator
        float f0, f1;
        int32 v;
        std::sscanf(line, "%d %f %f %f %d %f %f %d", &id, &x, &y,
                    &z, &type, &f0, &f1, &v);
        putFloat(0x00, f0);
        putFloat(0x04, f1);
        putByte(0x08, v);
        break;
    }
    case 10: { // lockable door
        float f[9];
        int32 v;
        std::sscanf(line,
                    "%d %f %f %f %d %f %f %f %f %f %f %f %f %f %d",
                    &id, &x, &y, &z, &type, &f[0], &f[1], &f[2],
                    &f[3], &f[4], &f[5], &f[6], &f[7], &f[8], &v);
        for (int32 i = 0; i < 9; i++)
            putFloat(i * 4, f[i]);
        putByte(0x24, v != 0 ? 1 : 0);
        break;
    }
    default:
        break;
    }
    CTxdStore_PopCurrentTxd();
}

// 0x556280
void CFileLoader::LoadTXDParent(const char* line) {
    char child[0x20];
    char parent[0x20];
    std::sscanf(line, "%s %s", child, parent);
    int32 slot = CTxdStore_FindTxdSlot(child);
    if (slot == -1)
        slot = CTxdStore_AddTxdSlot(child, "cutscene", false);
    int32 parentSlot = CTxdStore_FindTxdSlot(parent);
    if (parentSlot == -1)
        parentSlot = CTxdStore_AddTxdSlot(parent, "gta3", false);
    SetTxdParent(slot, parentSlot);
}

// 0x556340. Empty in the original (bare ret, TERAMATI).
void CFileLoader::ReloadObjectTypes(const char*) {}

// 0x556344
void CFileLoader::ReloadPaths(const char* name) {
    unsigned long long file = CFileMgr_OpenFile(name, "r");
    bool inPathSection = false;
    int32 pathNode = -1;
    int32 pathType = 0;
    int32 pathGroup = 0;
    char* line = LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (!inPathSection) {
                if (std::strncmp(line, "path", 4) == 0) {
                    CPathFind_AllocatePathFindInfoMem(ThePaths);
                    inPathSection = true;
                }
            } else if (line[0] == 'e' && line[1] == 'n' &&
                       line[2] == 'd') {
                inPathSection = false;
            } else if (pathNode == -1) {
                char pathName[0x80];
                std::sscanf(line, "%d %d %s", &pathType, &pathGroup,
                            pathName);
                pathNode = 0;
            } else {
                if (pathType == 0)
                    LoadPedPathNode(line, pathGroup, pathNode);
                else if (pathType == 1)
                    LoadCarPathNode(line, pathGroup, pathNode,
                                    false);
                else if (pathType == 2)
                    LoadCarPathNode(line, pathGroup, pathNode, true);
                pathNode = pathNode + 1 == 12 ? -1 : pathNode + 1;
            }
        }
        line = LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}

// 0x556794
void CFileLoader::LoadZone(const char* line) {
    char name[0x20];
    char text[0x20];
    int32 type, level;
    float f[6];
    if (std::sscanf(line, "%s %d %f %f %f %f %f %f %d %s", name,
                    &type, &f[0], &f[1], &f[2], &f[3], &f[4],
                    &f[5], &level, text) == 10)
        CTheZones_CreateZone(name, static_cast<eZoneType>(type),
                             f[0], f[1], f[2], f[3], f[4], f[5],
                             static_cast<eLevelName>(level), text);
}

// External helpers for the IPL section loaders (mangled TERAMATI).
extern void CCullZones_AddCullZone(const CVector& pos, float f0,
                                   float f1, float f2, float f3,
                                   float f4, float f5, uint16 flags,
                                   int16 extra)
    asm("_ZN10CCullZones11AddCullZoneERK7CVectorffffffts");
extern void CCullZones_AddMirrorAttributeZone(
    const CVector& pos, float f0, float f1, float f2, float f3,
    float f4, float f5, uint16 flags, float f6, float f7,
    float f8, float f9)
    asm("_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff");
extern void COcclusion_AddOne(float x, float y, float z, float f3,
                              float f4, float f5, float f6,
                              float f7, float f8, uint32 flags,
                              bool interior)
    asm("_ZN10COcclusion6AddOneEfffffffffjb");
extern void CAudioZones_RegisterAudioBox(char* name, int32 id,
                                         bool active, float f0,
                                         float f1, float f2,
                                         float f3, float f4,
                                         float f5)
    asm("_ZN11CAudioZones16RegisterAudioBoxEPcibffffff");
extern void CAudioZones_RegisterAudioSphere(char* name, int32 id,
                                            bool active, float f0,
                                            float f1, float f2,
                                            float f3)
    asm("_ZN11CAudioZones19RegisterAudioSphereEPcibffff");
extern int32 CEntryExitManager_AddOne(
    float f0, float f1, float f2, float f3, float f4, float f5,
    float f6, float f7, float f8, float f9, float f10, int32 i0,
    int32 i1, int32 i2, int32 i3, int32 i4, int32 i5,
    const char* name)
    asm("_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc");
extern void* CEntryExitManager_mp_poolEntryExits
    asm("_ZN17CEntryExitManager17mp_poolEntryExitsE");
extern void CGarages_AddOne(float f0, float f1, float f2, float f3,
                            float f4, float f5, float f6, float f7,
                            uint8 flags, uint32 zero, char* name,
                            uint32 type)
    asm("_ZN8CGarages6AddOneEffffffffhjPcj");
extern void CPickups_GenerateNewOne(CVector pos, uint32 modelId,
                                    uint8 type, uint32 zero0,
                                    uint32 zero1, bool unknown,
                                    char* name)
    asm("_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc");
struct CBoundBox {
    float m_values[6];
};
extern void CStuntJumpManager_AddOne(const CBoundBox& box1,
                                     const CBoundBox& box2,
                                     const CVector& pos,
                                     int32 reward)
    asm("_ZN17CStuntJumpManager6AddOneERK9CBoundBoxS2_RK7CVectori");
extern void CTimeCycle_AddOne(CBox& box, int16 extra, int32 type,
                              float f0, float f1, float f2)
    asm("_ZN10CTimeCycle6AddOneER4CBoxsifff");
extern void CColStore_IncludeModelIndex(int32 area, int32 modelId)
    asm("_ZN9CColStore17IncludeModelIndexEii");
extern void CColAccel_addCacheCol(int32 modelId,
                                  const CColModel& colModel)
    asm("_ZN9CColAccel11addCacheColEiRK9CColModel");
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                     RwTexture* texture);
RpAtomic* RpAtomicClone(RpAtomic* atomic);
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic);

// 0x55469C (file-local in the original)
static RwTexture* MoveTexturesCB(RwTexture* texture, void* data) {
    RwTexDictionaryAddTexture(static_cast<RwTexDictionary*>(data),
                              texture);
    return texture;
}

// 0x4D06D0 (file-local in the original). The clone keeps the
// frame child at frame+0xC0 (TERAMATI).
static RpAtomic* ClumpAtomicCloneAndAttach(RpAtomic* atomic,
                                           void* data) {
    RpAtomic* clone = RpAtomicClone(atomic);
    RwFrame* frame = *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(atomic) + 0x8);
    RpAtomicSetFrame(clone, *reinterpret_cast<RwFrame**>(
                                reinterpret_cast<char*>(frame) +
                                0xC0));
    RpClumpAddAtomic(static_cast<RpClump*>(data), clone);
    return atomic;
}

// 0x556840. Urutan argumen = urutan field sscanf.
// Batch40 A/B: swap pasangan lama (mis. LoadGarage
// f1,f0,f3,f2) terbukti salah -- orig lurus 1..8;
// loader IPL lain dengan pola swap sama diluruskan.
void CFileLoader::LoadCullZone(const char* line) {
    float f[13];
    int32 flags;
    int32 extra = 0;
    if (std::sscanf(line,
                    "%f %f %f %f %f %f %f %f %f %d %f %f %f %f",
                    &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6],
                    &f[7], &f[8], &flags, &f[9], &f[10], &f[11],
                    &f[12]) == 14) {
        // A/B batch43 (input 1..13): orig arg ekor
        // 13,10,11,12 sesudah flags=300, bukan 10,11,12,13.
        CCullZones_AddMirrorAttributeZone(
            CVector(f[0], f[1], f[2]), f[3], f[4], f[5], f[6],
            f[7], f[8], static_cast<uint16>(flags), f[12], f[9],
            f[10], f[11]);
    } else {
        std::sscanf(line, "%f %f %f %f %f %f %f %f %f %d %d",
                    &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6],
                    &f[7], &f[8], &flags, &extra);
        CCullZones_AddCullZone(CVector(f[0], f[1], f[2]), f[3],
                               f[4], f[5], f[6], f[7], f[8],
                               static_cast<uint16>(flags),
                               static_cast<int16>(extra));
    }
}

// 0x55696C
void CFileLoader::LoadOcclusionVolume(const char* line,
                                      const char* filename) {
    float f[9] = {};
    int32 flags = 0;
    std::sscanf(line, "%f %f %f %f %f %f %f %f %f %d ", &f[0],
                &f[1], &f[2], &f[3], &f[4], &f[5], &f[6], &f[7],
                &f[8], &flags);
    float centreZ = f[5] * 0.5f + f[2];
    std::size_t len = std::strlen(filename);
    // A/B batch44 + disasm 0x5569E4-0x556A40: cek "int"
    // di len-7..len-5 (pola *_int.ipl), bukan ekor nama.
    // Input test "data_int": orig interior=0, rev lama 1.
    bool interior = filename[len - 7] == 'i' &&
                    filename[len - 6] == 'n' &&
                    filename[len - 5] == 't';
    COcclusion_AddOne(f[0], f[1], centreZ, f[3], f[4], f[5], f[6],
                      f[7], f[8], static_cast<uint32>(flags),
                      interior);
}

// 0x556A84. Urutan lurus (lihat LoadCullZone).
void CFileLoader::LoadAudioZone(const char* line) {
    char name[0x20];
    int32 id;
    int32 active;
    float f[6];
    if (std::sscanf(line, "%s %d %d %f %f %f %f %f %f", name, &id,
                    &active, &f[0], &f[1], &f[2], &f[3], &f[4],
                    &f[5]) == 9) {
        CAudioZones_RegisterAudioBox(name, id, active != 0, f[0],
                                     f[1], f[2], f[3], f[4], f[5]);
    } else {
        std::sscanf(line, "%s %d %d %f %f %f %f", name, &id,
                    &active, &f[0], &f[1], &f[2], &f[3]);
        CAudioZones_RegisterAudioSphere(name, id, active != 0,
                                        f[0], f[1], f[2], f[3]);
    }
}

// 0x556B80. Empat int sesudah name TIDAK lurus ke
// AddOne: disasm sscanf menulis trailing (a,b,c,d) ke
// slot sp+0x70/0x6c/0x68/0x64, lalu AddOne membaca
// w2=[sp+0x70]=a, w3=[sp+0x68]=c, w4=[sp+0x64]=d,
// w5=[sp+0x6c]=b (batch46 A/B: input "...24 1 2 3"
// orig AddOne(...,24,2,3,1), rev lama 24,1,2,3).
// Default slot: b=2, c=0, d=24; slot a tidak di-store
// orig (uninit bila trailing absen) — rev pakai 0.
// A null pool entry still receives the flag writes
// (quirk).
void CFileLoader::LoadEntryExit(const char* line) {
    float f[11];
    int32 flags;
    int32 unknown;
    char name[0x20];
    int32 extraColour = 0;
    int32 numRandomPeds = 2;
    int32 openTime = 0;
    int32 shutTime = 24;
    std::sscanf(line,
                "%f %f %f %f %f %f %f %f %f %f %f %d %d %s %d %d "
                "%d %d",
                &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6],
                &f[7], &f[8], &f[9], &f[10], &flags, &unknown, name,
                &extraColour, &numRandomPeds, &openTime, &shutTime);
    char* quote = std::strrchr(name, '"');
    const char* nameArg = nullptr;
    if (quote) {
        *quote = '\0';
        nameArg = name + 1;
    }
    int32 index = CEntryExitManager_AddOne(
        f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8],
        f[9], f[10], flags, unknown, extraColour, openTime,
        shutTime, numRandomPeds, nameArg);
    char* pool = static_cast<char*>(CEntryExitManager_mp_poolEntryExits);
    char* objects = *reinterpret_cast<char**>(pool);
    int8* poolFlags = *reinterpret_cast<int8**>(pool + 8);
    char* entry = poolFlags[index] < 0
                      ? nullptr
                      : objects + index * 0x40;
    for (int32 bit = 0; bit < 8; bit++) {
        if (flags & (1 << bit))
            *reinterpret_cast<uint16*>(entry + 0x30) |=
                static_cast<uint16>(1 << bit);
    }
}

// 0x556D64. Urutan lurus TERAMATI A/B batch40
// (orig 1,2,3,4,5,6,7,8; rev lama 2,1,4,3,...).
void CFileLoader::LoadGarage(const char* line) {
    float f[8];
    int32 type;
    int32 flags;
    char name[0x20];
    if (std::sscanf(line, "%f %f %f %f %f %f %f %f %d %d %s",
                    &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6],
                    &f[7], &type, &flags, name) == 11)
        CGarages_AddOne(f[0], f[1], f[2], f[3], f[4], f[5], f[6],
                        f[7], static_cast<uint8>(flags), 0, name,
                        static_cast<uint32>(type));
}

// 0x556E14. CVector urutan field lurus (A/B batch40:
// swap lama terbukti salah di LoadGarage; pola sama).
void CFileLoader::LoadPickup(const char* line) {
    static const uint32 kModelIds[52] = {
        331, 334, 335, 371, 371, 333, 336, 337, 338, 339, 341,
        344, 342, 363, 346, 347, 348, 349, 351, 372, 352, 353,
        355, 356, 357, 358, 371, 361, 362, 321, 322, 323, 324,
        325, 326, 327, 328, 330, 371, 343, 362, 351, 359, 360,
        364, 365, 366, 367, 368, 369, 370, 371,
    };
    int32 id;
    float x, y, z;
    if (std::sscanf(line, "%d %f %f %f", &id, &x, &y, &z) != 4)
        return;
    uint32 index = static_cast<uint32>(id - 4);
    if (index > 0x33)
        return;
    if (!((0x0FFFBFFFFBFFE7ULL >> index) & 1))
        return;
    CPickups_GenerateNewOne(CVector(x, y, z), kModelIds[index], 2,
                            0, 0, false, nullptr);
}

// 0x556EA8
void CFileLoader::LoadCarGenerator(const char* line, int32 area) {
    CFileCarGenerator gen;
    if (std::sscanf(line, "%f %f %f %f %d %d %d %d %d %d %d %d",
                    &gen.m_x, &gen.m_y, &gen.m_z, &gen.m_r,
                    &gen.m_modelID, &gen.m_col1, &gen.m_col2,
                    &gen.m_flagVal, &gen.m_alarmChance,
                    &gen.m_lockedChance, &gen.m_minDelay,
                    &gen.m_maxDelay) == 12)
        LoadCarGenerator(&gen, area);
}

// 0x556F2C
void CFileLoader::LoadStuntJump(const char* line) {
    float f[15];
    int32 reward;
    if (std::sscanf(line,
                    "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f "
                    "%d",
                    &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6],
                    &f[7], &f[8], &f[9], &f[10], &f[11], &f[12],
                    &f[13], &f[14], &reward) != 16)
        return;
    CBoundBox box1, box2;
    for (int32 i = 0; i < 6; i++) {
        box1.m_values[i] = f[i];
        box2.m_values[i] = f[6 + i];
    }
    CStuntJumpManager_AddOne(box1, box2,
                             CVector(f[12], f[13], f[14]), reward);
}

// 0x557000. Urutan lurus (lihat LoadCullZone).
void CFileLoader::LoadTimeCyclesModifier(const char* line) {
    float f[6];
    int32 type;
    int32 extra;
    float f6;
    float f7 = 100.0f;
    float f8 = 1.0f;
    float f9 = 1.0f;
    if (std::sscanf(line, "%f %f %f %f %f %f %d %d %f %f %f %f",
                    &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &type,
                    &extra, &f6, &f7, &f8, &f9) <= 11)
        f9 = f8;
    CBox box;
    box.Set(CVector(f[0], f[1], f[2]), CVector(f[3], f[4], f[5]));
    // batch46: urutan arg sesuai A/B batch45
    // bcm_ipl_timecycle (input "...6 7 8 9..."): orig
    // AddOne(box,7,8,...) = field sscanf berurutan,
    // rev lama tertukar (extra,type)=(8,7).
    CTimeCycle_AddOne(box, static_cast<int16>(type), extra, f6, f7,
                      f9);
}

// 0x5570C0. Always returns true (TERAMATI). Unlike
// LoadCollisionFile, a fresh CColModel is always created and
// COL4 is not recognised.
bool CFileLoader::LoadCollisionFileFirstTime(uint8* buffer,
                                             uint32 size,
                                             uint8 area) {
    CBaseModelInfo* modelInfo = nullptr;
    while (size > 8) {
        uint32 magic = ReadU32(buffer);
        uint32 sizeField = ReadU32(buffer + 4);
        int32 version;
        if (magic == 0x4C4C4F43)      // "COLL"
            version = 0;
        else if (magic == 0x334C4F43) // "COL3"
            version = 2;
        else if (magic == 0x324C4F43) // "COL2"
            version = 1;
        else
            break;
        char name[0x18];
        std::memcpy(name, buffer + 8, 0x18);
        int32 id = *reinterpret_cast<uint16*>(buffer + 0x1E);
        if ((id >> 5) <= 0x270)
            modelInfo = CModelInfo::ms_modelInfoPtrs[id];
        if (!modelInfo ||
            modelInfo->m_hashKey !=
                CKeyGen::GetUppercaseKey(name)) {
            modelInfo = CModelInfo::GetModelInfo(name, &id);
            if (!modelInfo)
                goto advance;
        }
        CColStore_IncludeModelIndex(area, id);
        if (modelInfo->m_flags & 0x80) {
            CColModel* colModel = new CColModel();
            if (version == 2)
                LoadCollisionModelVer3(buffer + 0x20,
                                       sizeField - 0x18, *colModel,
                                       name);
            else if (version == 1)
                LoadCollisionModelVer2(buffer + 0x20,
                                       sizeField - 0x18, *colModel,
                                       name);
            else
                LoadCollisionModel(buffer + 0x20, *colModel, name);
            colModel->m_level = area;
            modelInfo->SetColModel(colModel, true);
            CColAccel_addCacheCol(id, *colModel);
        }
    advance:
        buffer += sizeField + 8;
        size = size - 0x20 + (0x18 - sizeField);
    }
    return true;
}
