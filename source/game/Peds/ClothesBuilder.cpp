#include "ClothesBuilder.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// CClothesBuilder bodies from the arm64 disassembly of the
// locked target (0x541B10..0x546598). Reversed, NOT verified.
// Quirks are kept and marked; see the header for conflicts.

// ---- external declarations (asm labels, original mangling) ----

class CDirectory {
public:
    void Init(int32 size, void* buffer);
    void ReadDirFile(const char* name);
    bool FindItem(uint32 hash, uint32& posn, uint32& size);
private:
    uint8 m_pad[0x18];
};
VALIDATE_SIZE(CDirectory, 0x18);

// CBaseModelInfo fields touched here (DWARF offsets).
struct ModelInfoFields {
    uint8 pad00[0x2C];
    uint16 m_flags; // 0x2C
    uint8 pad2E[0x40 - 0x2E];
    RpClump* m_pRwObject; // 0x40
};
extern ModelInfoFields* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

class CKeyGen {
public:
    static uint32 AppendStringToKey(uint32 key, const char* str);
    static uint32 GetUppercaseKey(const char* str);
};
class CStreaming {
public:
    static void RequestFile(int32 modelId, int32 posn, int32 size,
                            int32 imageId, int32 flags);
    static void LoadAllRequestedModels(bool priority);
    static void LoadRequestedModels();
    static void RemoveModel(int32 modelId);
    static void SetModelIsDeletable(int32 modelId);
};
class CClothes {
public:
    static uint32 ms_clothesRules[600];
    static uint32 ms_numRuleTags;
    static int32 ms_clothesImageId;
    static int32 GetDependentTexture(int32 part);
};
class CStats {
public:
    static float GetStatValue(uint16 stat);
};
class CTimer {
public:
    static void Suspend();
    static void Resume();
};
class CMemoryMgr {
public:
    static void LockScratchPad();
    static void ReleaseScratchPad();
};
// CRGBA (Renderer/color.h, size 4); only the ctor is called.
// Conflicts with Renderer/Sprite2d.h's definition if included
// together (dedupe at integration).
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
VALIDATE_SIZE(CRGBA, 0x4);

// TextureDatabaseRuntime minimal layout (batexdb.h): entries
// TDBArray at +0x20 (numEntries +0x24, dataPtr +0x28), entry
// stride 0x1F with name first (TERAMATI; full definition in
// Renderer/TextureDatabaseRuntime.h, not includable here).
class TextureDatabaseRuntime {
public:
    static TextureDatabaseRuntime* GetDatabase(const char* name);
    static void Register(TextureDatabaseRuntime* db);
    static void Unregister(TextureDatabaseRuntime* db);
    static RwTexture* GetTexture(const char* name);
    uint8 m_pad[0x24];
    uint32 m_numEntries;   // 0x24
    uint8* m_entries;      // 0x28, stride 0x1F, name at +0
};
bool UseHiDetailPlayer();
RpAtomic* GetFirstAtomic(RpClump* clump);
char* GetFrameNodeName(RwFrame* frame);

// RenderWare. TERAMATI (nm, both libs): every symbol below
// except the RpSkin plugin is C++-mangled in the target, not
// a plain C symbol. The old extern "C" declarations bound to
// undefined plain names, which the device-test build stubs as
// BSS slots -- calling one crashes (batch46 _y texture/bone
// root). Asm labels pin the original mangling; RpSkin stays
// plain (unmangled in the binary).
void RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
extern "C" {
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags)
    asm("_Z14RwRasterCreateiiii");
void RwRasterSetKeepCPU(bool keep)
    asm("_Z18RwRasterSetKeepCPUb");
uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 mode)
    asm("_Z12RwRasterLockP8RwRasterhi");
void RwRasterUnlock(RwRaster* raster)
    asm("_Z14RwRasterUnlockP8RwRaster");
uint8* RwRasterLockPalette(RwRaster* raster, int32 mode)
    asm("_Z19RwRasterLockPaletteP8RwRasteri");
void RwRasterUnlockPalette(RwRaster* raster)
    asm("_Z21RwRasterUnlockPaletteP8RwRaster");
RwTexture* RwTextureCreate(RwRaster* raster)
    asm("_Z15RwTextureCreateP8RwRaster");
void RwTextureSetName(RwTexture* texture, const char* name)
    asm("_Z16RwTextureSetNameP9RwTexturePKc");
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                     RwTexture* texture)
    asm("_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture");
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture)
    asm("_Z28RwTexDictionaryRemoveTextureP9RwTexture");
const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data)
    asm("_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_");
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name)
    asm("_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc");
RwTexDictionary* RwTexDictionarySetCurrent(RwTexDictionary* dict)
    asm("_Z25RwTexDictionarySetCurrentP15RwTexDictionary");
RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* RpClumpCreate()
    asm("_Z13RpClumpCreatev");
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic)
    asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic");
RpAtomic* RpAtomicCreate()
    asm("_Z14RpAtomicCreatev");
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic,
                              RpGeometry* geometry, uint32 flags)
    asm("_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj");
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
RpGeometry* RpGeometryCreate(int32 numVertices, int32 numTriangles,
                             uint32 flags)
    asm("_Z16RpGeometryCreateiij");
void RpGeometryDestroy(RpGeometry* geometry)
    asm("_Z17RpGeometryDestroyP10RpGeometry");
RpGeometry* RpGeometryLock(RpGeometry* geometry, int32 flags)
    asm("_Z14RpGeometryLockP10RpGeometryi");
RpGeometry* RpGeometryUnlock(RpGeometry* geometry)
    asm("_Z16RpGeometryUnlockP10RpGeometry");
void RpGeometryTriangleSetVertexIndices(const RpGeometry* geometry,
                                        RpTriangle* triangle,
                                        uint16 a, uint16 b, uint16 c)
    asm("_Z34RpGeometryTriangleSetVertexIndicesPK10RpGeometryP10RpTrianglettt");
void RpGeometryTriangleSetMaterial(const RpGeometry* geometry,
                                   RpTriangle* triangle,
                                   RpMaterial* material)
    asm("_Z29RpGeometryTriangleSetMaterialP10RpGeometryP10RpTriangleP10RpMaterial");
RwSphere* RpMorphTargetCalcBoundingSphere(
    const RpMorphTarget* target, RwSphere* sphere)
    asm("_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere");
RpGeometry* _rpGeometryAddRef(RpGeometry* geometry)
    asm("_Z17_rpGeometryAddRefP10RpGeometry");
RwFrame* RwFrameCreate()
    asm("_Z13RwFrameCreatev");
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child)
    asm("_Z15RwFrameAddChildP7RwFrameS0_");
RpHAnimHierarchy* RpHAnimFrameSetHierarchy(
    RwFrame* frame, RpHAnimHierarchy* hierarchy)
    asm("_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy");
RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(
    RpHAnimHierarchy* hierarchy, int32 flags, int32 keyFrameSize)
    asm("_Z35RpHAnimHierarchyCreateFromHierarchyP16RpHAnimHierarchy20RpHAnimHierarchyFlagi");
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RpMaterial* RpMaterialCreate()
    asm("_Z16RpMaterialCreatev");
void RpMaterialDestroy(RpMaterial* material)
    asm("_Z17RpMaterialDestroyP10RpMaterial");
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
// RpSkin plugin (unmangled in the binary).
RpSkin* RpSkinGeometryGetSkin(RpGeometry* geometry);
RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(RpAtomic* atomic);
int32 RpSkinGetNumBones(RpSkin* skin);
void* RpSkinGetSkinToBoneMatrices(RpSkin* skin);
RpSkin* RpSkinCreate(int32 numVertices, int32 numBones,
                     RwMatrixWeights* weights, uint32* indices,
                     void* matrices);
RpGeometry* RpSkinGeometrySetSkin(RpGeometry* geometry,
                                  RpSkin* skin);
RpAtomic* RpSkinAtomicSetHAnimHierarchy(RpAtomic* atomic,
                                        RpHAnimHierarchy* hierarchy);
RpAtomic* RpSkinAtomicSetType(RpAtomic* atomic, int32 type);
uint8* RpSkinGetVertexBoneIndices(RpSkin* skin);
RwMatrixWeights* RpSkinGetVertexBoneWeights(RpSkin* skin);
}

// COctTree / COctTreeBase (Clothes/OctTree.cpp, not reversed
// yet). gOctTree is file-static in the original (_ZL8gOctTree,
// 0xC3EC18, size 0x38); the vtable pointer is left zero here
// because the original's static construction is outside this
// TU's symbols (BELUM TERBUKTI who constructs it; the palette
// entry points below only call non-virtual methods except
// Insert, which the original inlines through the vtable —
// calling COctTreeBase::Insert directly is INFERENSI-equivalent).
class COctTree {
public:
    static void InitPool(void* pool, int32 size);
    static void ShutdownPool();
    uint8 FindNearestColour(uint8 r, uint8 g, uint8 b);
private:
    uint8 m_pad[0x30];
};
class COctTreeBase : public COctTree {
public:
    void Init(int32 colors);
    bool Insert(uint8 r, uint8 g, uint8 b);
    void ReduceBranches(int32 colors);
    void FillPalette(uint8* palette);
    int32 m_includeAlpha; // 0x30 (noOfColsLeft at 0x2C is
                          // inside the base padding, DWARF)
    uint8 m_pad34[4];
};
VALIDATE_SIZE(COctTree, 0x30);
VALIDATE_SIZE(COctTreeBase, 0x38);

// Globals defined in the CClothes TU (extern, original names).
extern const char* ext_torsoDffName asm("torsoDffName");
extern const char* ext_headDffName asm("headDffName");
extern const char* ext_handsDffName asm("handsDffName");
extern const char* ext_legsDffName asm("legsDffName");
extern const char* ext_feetDffName asm("feetDffName");
extern const char* ext_torsoTxdName asm("torsoTxdName");
extern const char* ext_legsTxdName asm("legsTxdName");
extern const char* ext_faceTxdName asm("faceTxdName");
extern const char* ext_feetTxdName asm("feetTxdName");
extern const char* ext_torsoTex asm("torsoTex");
extern const char* ext_fatTorsoTex asm("fatTorsoTex");
extern const char* ext_rippedTorsoTex asm("rippedTorsoTex");
extern const char* ext_legsTex asm("legsTex");
extern const char* ext_fatLegsTex asm("fatLegsTex");
extern const char* ext_rippedLegsTex asm("rippedLegsTex");
extern const char* ext_faceTex asm("faceTex");
extern const char* ext_fatFaceTex asm("fatFaceTex");
extern const char* ext_clothesTextureNames[10]
    asm("clothesTextureNames");
extern uint8 ext_PC_Scratch[] asm("PC_Scratch");

// clothesIDs entry (TERAMATI stride 0x10, name/hash, null-name
// terminated).
struct ClothesId {
    const char* name; // 0x00
    uint32 hash;      // 0x08
    uint32 pad0C;
};
extern ClothesId ext_clothesIDs[] asm("clothesIDs");

// File statics of the original TU (TERAMATI sizes).
static CDirectory gPlayerImageDir;                    // 0xC3EC50
static uint8 directoryBuffer[0x226 * 0x20];           // 0xC3F170
static COctTreeBase gOctTree;                         // 0xC3EC18
int16 gBoneIndices[10][64];                           // 0xC3EC68

const CPedClothesDesc* CClothesBuilder::ms_pOldClothesState =
    nullptr;
bool CClothesBuilder::ms_ratiosHaveChanged = true;
bool CClothesBuilder::ms_geometryHasChanged = true;
bool CClothesBuilder::ms_textureHasChanged = true;

namespace {

// Same-TU helpers (original symbols not in this batch; static
// copies, TERAMATI bodies).
RwTexture* RemoveTexturesCB(RwTexture* texture, void*) {
    RwTexDictionaryRemoveTexture(texture);
    RwTextureDestroy(texture);
    return texture;
}
struct FindAtomicData {
    const char* name;
    RpAtomic* atomic;
};
RpAtomic* FindAtomicFromNameCB(RpAtomic* atomic, void* data) {
    auto* find = static_cast<FindAtomicData*>(data);
    if (strcasecmp(find->name, GetFrameNodeName(atomic->frame)) ==
        0) {
        find->atomic = atomic;
        return nullptr;
    }
    return atomic;
}
RpAtomic* GetAtomicWithName(RpClump* clump, const char* name) {
    FindAtomicData find{name, nullptr};
    RpClumpForAllAtomics(clump, FindAtomicFromNameCB, &find);
    return find.atomic;
}
void ResolveClothesIDs() {
    for (ClothesId* id = ext_clothesIDs; id->name; ++id)
        id->hash = CKeyGen::GetUppercaseKey(id->name);
}
// AddPlayerTexture in the original is a 4-byte tail jump to
// RwTexDictionaryAddTexture (TERAMATI 0x543770).
void AddPlayerTexture(RwTexDictionary* dict, RwTexture* texture) {
    RwTexDictionaryAddTexture(dict, texture);
}

} // namespace

void CClothesBuilder::LoadCdDirectory() {
    gPlayerImageDir.Init(0x226, directoryBuffer);
    gPlayerImageDir.ReadDirFile("TEXDB\\PLAYER.IMG");
}

void CClothesBuilder::RequestGeometry(int32 modelId,
                                     uint32 modelKey) {
    ext_modelInfoPtrs[modelId]->m_flags |= 0x200;
    uint32 key = CKeyGen::AppendStringToKey(modelKey, ".DFF");
    uint32 posn = 0, size = 0;
    gPlayerImageDir.FindItem(key, posn, size);
    CStreaming::RequestFile(modelId, (int32)posn, (int32)size,
                            CClothes::ms_clothesImageId, 0x12);
}

void CClothesBuilder::PreprocessClothesDesc(CPedClothesDesc& desc,
                                            bool force) {
    // Rule stream in CClothes::ms_clothesRules (TERAMATI tags):
    // 0: model, value          1: model, part, value, texture
    // 2: model, texture        3: model, part
    // 4: clear condition==id, not=true
    // 5: set free condition=id, not=true
    // 6: clear condition==id, not=false
    // 7: set free condition=id, not=false
    // Unknown tags consume one word. Quirk: tags 5/7 with no
    // free slot also consume only the tag, so the operand is
    // reinterpreted as the next tag.
    int32 condition[8];
    bool conditionNot[8] = {};
    for (int32& c : condition)
        c = -1;
    int32 value = 0;   // rule operand, persists across rules
    int32 texture = 0; // rule operand, persists across rules
    uint32 i = 0;
    while (i < CClothes::ms_numRuleTags) {
        uint32 tag = CClothes::ms_clothesRules[i];
        int32 model = -1;
        int32 part = -1; // texture part to test, -1 = loop part
        switch (tag) {
        case 0:
            model = (int32)CClothes::ms_clothesRules[i + 1];
            value = (int32)CClothes::ms_clothesRules[i + 2];
            i += 3;
            break;
        case 1:
            model = (int32)CClothes::ms_clothesRules[i + 1];
            part = (int32)CClothes::ms_clothesRules[i + 2];
            value = (int32)CClothes::ms_clothesRules[i + 3];
            texture = (int32)CClothes::ms_clothesRules[i + 4];
            i += 5;
            break;
        case 2:
            model = (int32)CClothes::ms_clothesRules[i + 1];
            texture = (int32)CClothes::ms_clothesRules[i + 2];
            i += 3;
            break;
        case 3:
            model = (int32)CClothes::ms_clothesRules[i + 1];
            part = (int32)CClothes::ms_clothesRules[i + 2];
            i += 3;
            break;
        case 4:
        case 6: {
            int32 id = (int32)CClothes::ms_clothesRules[i + 1];
            i += 2;
            for (int32 s = 0; s < 8; ++s) {
                if (condition[s] == id) {
                    condition[s] = -1;
                    conditionNot[s] = (tag == 4);
                    break;
                }
            }
            break;
        }
        case 5:
        case 7: {
            int32 id = (int32)CClothes::ms_clothesRules[i + 1];
            bool placed = false;
            for (int32 s = 0; s < 8; ++s) {
                if (condition[s] == -1) {
                    condition[s] = id;
                    conditionNot[s] = (tag == 5);
                    placed = true;
                    break;
                }
            }
            i += placed ? 2 : 1; // quirk, see above
            break;
        }
        default:
            i += 1;
            break;
        }
        for (int32 p = 0; p < 10; ++p) {
            int32 checkPart = part != -1 ? part : p;
            bool pass = true;
            for (int32 s = 0; s < 8; ++s) {
                if (condition[s] != -1 &&
                    ((int32)desc.modelsKeyArray[checkPart] ==
                     condition[s]) == conditionNot[s]) {
                    pass = false;
                    break;
                }
            }
            if (!pass)
                continue;
            switch (tag) {
            case 0:
                if (force &&
                    (int32)desc.modelsKeyArray[p] == model)
                    desc.SetModel((uint32)value, p);
                break;
            case 1:
                if ((int32)desc.modelsKeyArray[p] == model) {
                    if (part == 2) {
                        desc.SetModel((uint32)value, 2);
                    } else {
                        // value/texture are mutated in place and
                        // carry over to later parts (quirk).
                        if (texture == 0)
                            texture = (int32)desc.texturesKeyArray
                                [CClothes::GetDependentTexture(part)];
                        if (value == 0)
                            value =
                                (int32)desc.modelsKeyArray[part];
                        desc.SetTextureAndModel(
                            (uint32)texture, (uint32)value,
                            CClothes::GetDependentTexture(part));
                    }
                }
                break;
            case 2:
                if ((int32)desc.modelsKeyArray[p] == model)
                    desc.SetTextureAndModel(
                        (uint32)texture, (uint32)model,
                        CClothes::GetDependentTexture(p));
                break;
            case 3:
                if ((int32)desc.modelsKeyArray[p] == model)
                    desc.SetModel((uint32)0, part);
                break;
            default:
                break;
            }
        }
    }
}

RpClump* CClothesBuilder::CreateSkinnedClump(
    RpClump* clump, RwTexDictionary* dict, CPedClothesDesc& desc,
    const CPedClothesDesc* oldDesc, bool force) {
    CPedClothesDesc newDesc;
    LoadCdDirectory(); // inlined in the original
    if (desc.modelsKeyArray[0] == 0)
        desc.SetModel(ext_torsoDffName, 0);
    if (desc.modelsKeyArray[1] == 0)
        desc.SetModel(ext_headDffName, 1);
    if (desc.modelsKeyArray[2] == 0)
        desc.SetModel(ext_handsDffName, 2);
    if (desc.modelsKeyArray[3] == 0)
        desc.SetModel(ext_legsDffName, 3);
    if (desc.modelsKeyArray[4] == 0)
        desc.SetModel(ext_feetDffName, 4);
    ms_pOldClothesState = oldDesc;

    bool geometryChanged;
    bool ratiosChanged;
    bool textureChanged;
    if (!oldDesc) {
        ms_ratiosHaveChanged = true;
        ms_geometryHasChanged = true;
        ms_textureHasChanged = true;
        geometryChanged = ratiosChanged = textureChanged = true;
    } else {
        ms_geometryHasChanged = false;
        ms_textureHasChanged = false;
        if (desc.m_fatStat == oldDesc->m_fatStat &&
            desc.m_strengthStat == oldDesc->m_strengthStat) {
            ms_ratiosHaveChanged = false;
            ratiosChanged = false;
        } else {
            ms_geometryHasChanged = true;
            ms_ratiosHaveChanged = true;
            ratiosChanged = true;
        }
        geometryChanged = ratiosChanged;
        for (int32 i = 0; i < 10; ++i) {
            if (desc.modelsKeyArray[i] !=
                oldDesc->modelsKeyArray[i]) {
                ms_geometryHasChanged = true;
                geometryChanged = true;
                break;
            }
        }
        textureChanged = false;
        for (int32 i = 0; i < 18; ++i) {
            if (desc.texturesKeyArray[i] !=
                oldDesc->texturesKeyArray[i]) {
                textureChanged = true;
                break;
            }
        }
        if (textureChanged)
            ms_textureHasChanged = true;
    }
    if (!geometryChanged && !ratiosChanged && !textureChanged)
        return nullptr;

    newDesc = desc;
    PreprocessClothesDesc(newDesc, force);
    float fatStat = CStats::GetStatValue(23);
    float descFat = newDesc.m_fatStat - 200.0f;
    if (descFat <= 0.0f)
        descFat = 0.0f;
    if (fatStat <= 0.0f)
        fatStat = 0.0f;
    // Divisor 1600 arm is dead after the clamp (quirk kept as
    // written in the binary: descFat < 0 selects 1600).
    float fatRatio = std::fmin(
        descFat / (descFat < 0.0f ? 1600.0f : 800.0f), 1.0f);
    float rippedRatio = std::fmin(fatStat / 1000.0f, 1.0f);
    float normalRatio = 0.0f;
    if (fatRatio + rippedRatio <= 1.0f) {
        normalRatio = 1.0f - (fatRatio + rippedRatio);
    } else {
        float sum = fatRatio + rippedRatio;
        fatRatio /= sum;
        rippedRatio /= sum;
    }
    if ((ms_ratiosHaveChanged || ms_textureHasChanged) && !force) {
        RwTexDictionaryForAllTextures(dict, RemoveTexturesCB,
                                      nullptr);
        ConstructTextures(dict, newDesc.texturesKeyArray,
                          normalRatio, fatRatio, rippedRatio);
    }
    RpMaterial* materials[10];
    for (int32 i = 0; i < 10; ++i) {
        RwTexture* texture = RwTexDictionaryFindNamedTexture(
            dict, ext_clothesTextureNames[i]);
        if (!texture) {
            materials[i] = nullptr;
        } else {
            CRGBA white(255, 255, 255, 255);
            materials[i] = RpMaterialCreate();
            std::memcpy(&materials[i]->color, &white, sizeof(white));
            RpMaterialSetTexture(materials[i], texture);
        }
    }
    RpGeometry* geometries[10];
    ConstructGeometryArray(geometries, newDesc.modelsKeyArray,
                           normalRatio, fatRatio, rippedRatio);
    RpAtomic* atomic = GetFirstAtomic(clump);
    RpSkin* skin = RpSkinGeometryGetSkin(atomic->geometry);
    RpHAnimHierarchy* hierarchy =
        RpSkinAtomicGetHAnimHierarchy(atomic);
    RpGeometry* geometry = nullptr;
    RwMatrixWeights* weights = nullptr;
    uint32* indices = nullptr;
    ConstructGeometryAndSkinArrays(hierarchy, &geometry, &weights,
                                   &indices, 10, geometries,
                                   materials);
    RpSkin* newSkin = RpSkinCreate(
        geometry->numVertices, RpSkinGetNumBones(skin), weights,
        indices, RpSkinGetSkinToBoneMatrices(skin));
    RpSkinGeometrySetSkin(geometry, newSkin);
    delete[] weights;
    delete[] indices;
    // currentAnim + 0x40 read verbatim (TERAMATI offset; field
    // name BELUM TERBUKTI).
    int32 keyFrameSize =
        *reinterpret_cast<int32*>(
            static_cast<uint8*>(hierarchy->currentAnim) + 0x40);
    RpHAnimHierarchy* newHierarchy =
        RpHAnimHierarchyCreateFromHierarchy(hierarchy,
                                            hierarchy->flags,
                                            keyFrameSize);
    RwFrame* frame = RwFrameCreate();
    RpHAnimFrameSetHierarchy(frame, newHierarchy);
    RpAtomic* newAtomic = RpAtomicCreate();
    RpAtomicSetGeometry(newAtomic, geometry, 0);
    RpSkinAtomicSetHAnimHierarchy(newAtomic, newHierarchy);
    RpAtomicSetFrame(newAtomic, frame);
    RpSkinAtomicSetType(newAtomic, 1);
    RwFrame* rootFrame = RwFrameCreate();
    RwFrameAddChild(rootFrame, frame);
    RpClump* newClump = RpClumpCreate();
    newClump->object.parent = rootFrame;
    RpClumpAddAtomic(newClump, newAtomic);
    RpGeometryDestroy(geometry);
    geometry->flags |= 2; // after destroy (quirk order)
    RwTexDictionarySetCurrent(dict);
    for (int32 i = 0; i < 10; ++i) {
        if (geometries[i])
            RpGeometryDestroy(geometries[i]);
        if (materials[i])
            RpMaterialDestroy(materials[i]);
    }
    return newClump;
}

void CClothesBuilder::ConstructTextures(RwTexDictionary* dict,
                                        uint32* textures,
                                        float normal, float fat,
                                        float ripped) {
    // Tattoos (texture slots 4..12) composited first.
    RwTexture* tattoo = nullptr;
    for (int32 i = 4; i < 13; ++i) {
        RwTexture* texture = GetClothesTexture(textures[i], nullptr);
        if (texture) {
            if (!tattoo)
                tattoo = CopyTexture(texture);
            else
                PlaceTextureOnTopOfTexture(tattoo, texture, true);
        }
    }
    // Negative fat folds into normal (TERAMATI fcsel/fmaxnm).
    float normalRatio = fat < 0.0f ? normal + fat : normal;
    float fatRatio = fat > 0.0f ? fat : 0.0f;

    RwTexture* torso = CopyTexture(GetClothesTexture(
        CKeyGen::GetUppercaseKey(ext_torsoTxdName), ext_torsoTex));
    RwTexture* fatTorso = GetClothesTexture(
        CKeyGen::GetUppercaseKey(ext_torsoTxdName), ext_fatTorsoTex);
    RwTexture* rippedTorso = GetClothesTexture(
        CKeyGen::GetUppercaseKey(ext_torsoTxdName),
        ext_rippedTorsoTex);
    if (tattoo) {
        BlendTextures(torso, fatTorso, rippedTorso, normalRatio,
                      fatRatio, ripped, 0, tattoo);
        RwTextureDestroy(tattoo);
    } else {
        BlendTextures(torso, fatTorso, rippedTorso, normalRatio,
                      fatRatio, ripped, 0);
    }
    if (RwTexture* texture = GetClothesTexture(textures[0], nullptr)) {
        if (torso)
            PlaceTextureOnTopOfTexture(torso, texture, false);
        else
            CopyTexture(texture); // result dropped (quirk)
    }
    RwTextureSetName(torso, ext_clothesTextureNames[0]);
    AddPlayerTexture(dict, torso);

    RwTexture* legs = CopyTexture(GetClothesTexture(
        CKeyGen::GetUppercaseKey(ext_legsTxdName), ext_legsTex));
    RwTexture* fatLegs = GetClothesTexture(
        CKeyGen::GetUppercaseKey(ext_legsTxdName), ext_fatLegsTex);
    RwTexture* rippedLegs = GetClothesTexture(
        CKeyGen::GetUppercaseKey(ext_legsTxdName),
        ext_rippedLegsTex);
    BlendTextures(legs, fatLegs, rippedLegs, normalRatio, fatRatio,
                  ripped, 0);
    if (RwTexture* texture = GetClothesTexture(textures[2], nullptr)) {
        if (legs)
            PlaceTextureOnTopOfTexture(legs, texture, false);
        else
            CopyTexture(texture); // result dropped (quirk)
    }
    RwTextureSetName(legs, ext_clothesTextureNames[3]);
    AddPlayerTexture(dict, legs);

    uint32 faceKey = textures[1];
    if (faceKey == 0)
        faceKey = CKeyGen::GetUppercaseKey(ext_faceTxdName);
    RwTexture* faceTex = GetClothesTexture(faceKey, ext_faceTex);
    RwTexture* fatFaceTex =
        GetClothesTexture(faceKey, ext_fatFaceTex);
    RwTexture* face;
    if (faceTex) {
        face = CopyTexture(faceTex);
        if (fatFaceTex) {
            float sum = normalRatio + fatRatio + ripped;
            BlendTextures(face, fatFaceTex,
                          (normalRatio + ripped) / sum,
                          fatRatio / sum, 0);
        }
    } else {
        face = CopyTexture(GetClothesTexture(faceKey, nullptr));
    }
    RwTextureSetName(face, ext_clothesTextureNames[1]);
    AddPlayerTexture(dict, face);

    uint32 feetKey = textures[3];
    if (feetKey == 0)
        feetKey = CKeyGen::GetUppercaseKey(ext_feetTxdName);
    RwTexture* feetTex = GetClothesTexture(feetKey, nullptr);
    RwTexture* feet = feetTex ? CopyTexture(feetTex) : nullptr;
    RwTextureSetName(feet, ext_clothesTextureNames[4]);
    AddPlayerTexture(dict, feet); // even when null (quirk)

    for (int32 i = 13; i < 18; ++i) {
        RwTexture* texture = GetClothesTexture(textures[i], nullptr);
        if (!texture)
            continue;
        RwTexture* copy = CopyTexture(texture);
        if (!copy)
            continue;
        RwTextureSetName(copy, ext_clothesTextureNames[i - 8]);
        AddPlayerTexture(dict, copy);
    }
}

void CClothesBuilder::ConstructGeometryArray(RpGeometry** geometries,
                                             uint32* models,
                                             float normal, float fat,
                                             float ripped) {
    for (int32 i = 0; i < 10; ++i) {
        if (models[i] == 0) {
            geometries[i] = nullptr;
            continue;
        }
        int32 modelId = i + 0x180;
        RequestGeometry(modelId, models[i]); // inlined original
        CStreaming::LoadAllRequestedModels(true);
        if (i < 9 && models[i + 1] != 0) {
            RequestGeometry(modelId + 1, models[i + 1]);
            CStreaming::LoadRequestedModels();
        }
        RpClump* clump = ext_modelInfoPtrs[modelId]->m_pRwObject;
        geometries[i] = BlendGeometry(clump, "normal", "fat",
                                      "ripped", normal, fat, ripped);
        StoreBoneArray(clump, i); // inlined original
        CStreaming::RemoveModel(modelId);
    }
}

void CClothesBuilder::ConstructGeometryAndSkinArrays(
    RpHAnimHierarchy* hierarchy, RpGeometry** outGeometry,
    RwMatrixWeights** outWeights, uint32** outIndices, uint32 count,
    RpGeometry** geometries, RpMaterial** materials) {
    int32 numVertices = 0;
    int32 numTriangles = 0;
    for (uint32 i = 0; i < count; ++i) {
        if (geometries[i]) {
            numVertices += geometries[i]->numVertices;
            numTriangles += geometries[i]->numTriangles;
        }
    }
    RpGeometry* geometry =
        RpGeometryCreate(numVertices, numTriangles, 0x35);
    *outGeometry = geometry;
    RpMorphTarget* target = geometry->morphTarget;
    RwV3d* verts = target->verts;
    RwV3d* normals = target->normals;
    RwTexCoords* texCoords = geometry->texCoords[0];
    RpTriangle* triangles = geometry->triangles;
    int32 vertexOffset = 0;
    for (uint32 i = 0; i < count; ++i) {
        RpGeometry* src = geometries[i];
        if (!src)
            continue;
        for (int32 v = 0; v < src->numVertices; ++v) {
            verts[v] = src->morphTarget->verts[v];
            normals[v] = src->morphTarget->normals[v];
            texCoords[v] = src->texCoords[0][v];
        }
        verts += src->numVertices;
        normals += src->numVertices;
        texCoords += src->numVertices;
        for (int32 t = 0; t < src->numTriangles; ++t) {
            RpGeometryTriangleSetVertexIndices(
                geometry, &triangles[t],
                (uint16)(vertexOffset + src->triangles[t].vertIndex[0]),
                (uint16)(vertexOffset + src->triangles[t].vertIndex[1]),
                (uint16)(vertexOffset + src->triangles[t].vertIndex[2]));
            RpGeometryTriangleSetMaterial(geometry, &triangles[t],
                                          materials[i]);
        }
        triangles += src->numTriangles;
        vertexOffset += src->numVertices;
    }
    RpMorphTargetCalcBoundingSphere(target, &target->boundingSphere);
    RpGeometryUnlock(geometry);

    RwMatrixWeights* weights = new RwMatrixWeights[numVertices];
    uint32* indices = new uint32[numVertices];
    *outWeights = weights;
    *outIndices = indices;
    for (uint32 i = 0; i < count; ++i) {
        RpGeometry* src = geometries[i];
        if (!src)
            continue;
        RpSkin* skin = RpSkinGeometryGetSkin(src);
        uint8 table[64];
        BuildBoneIndexConversionTable(table, hierarchy, (int32)i);
        uint8* srcIndices = RpSkinGetVertexBoneIndices(skin);
        RwMatrixWeights* srcWeights =
            RpSkinGetVertexBoneWeights(skin);
        for (int32 v = 0; v < src->numVertices; ++v) {
            uint8* dst = reinterpret_cast<uint8*>(&indices[v]);
            uint8* s = &srcIndices[v * 4];
            dst[0] = table[s[0]];
            dst[1] = table[s[1]];
            dst[2] = table[s[2]];
            dst[3] = table[s[3]];
            weights[v] = srcWeights[v];
        }
        weights += src->numVertices;
        indices += src->numVertices;
    }
}

void CClothesBuilder::DestroySkinArrays(RwMatrixWeights* weights,
                                        uint32* indices) {
    delete[] weights;
    delete[] indices;
}

void CClothesBuilder::ReleaseGeometry(int32 count) {
    // Releases model ids 0x180..0x17F+count (TERAMATI loop).
    for (int32 modelId = count + 0x17F; modelId != 0x17F; --modelId)
        CStreaming::SetModelIsDeletable(modelId);
}

RwTexture* CClothesBuilder::PutOnClothes(RwTexture* texture,
                                         RwTexture* clothes,
                                         bool alpha) {
    if (!clothes)
        return texture;
    if (!texture)
        return CopyTexture(clothes); // inlined original
    PlaceTextureOnTopOfTexture(texture, clothes, alpha);
    return texture;
}

RwTexture* CClothesBuilder::GetClothesTexture(uint32 key,
                                              const char* name) {
    if (ext_clothesIDs[0].hash == 0)
        ResolveClothesIDs(); // inlined original
    if (key == 0)
        return nullptr;
    const char* idName = nullptr;
    for (ClothesId* id = ext_clothesIDs; id->hash != 0; ++id) {
        if (id->hash == key) {
            idName = id->name;
            break;
        }
    }
    TextureDatabaseRuntime* db = TextureDatabaseRuntime::GetDatabase(
        UseHiDetailPlayer() ? "playerhi" : "player");
    TextureDatabaseRuntime::Register(db);
    RwTexture* texture = nullptr;
    if (name) {
        char buffer[256];
        std::snprintf(buffer, sizeof(buffer), "%s_%s", idName, name);
        texture = TextureDatabaseRuntime::GetTexture(buffer);
    } else {
        std::size_t length = std::strlen(idName);
        for (uint32 i = 0; i < db->m_numEntries; ++i) {
            const char* entryName = *reinterpret_cast<const char**>(
                db->m_entries + i * 0x1F);
            if (std::strncmp(entryName, idName, length) == 0 &&
                entryName[length] == '_') {
                texture =
                    TextureDatabaseRuntime::GetTexture(entryName);
                break;
            }
        }
    }
    TextureDatabaseRuntime::Unregister(db);
    return texture;
}

RwTexture* CClothesBuilder::CopyTexture(RwTexture* texture) {
    RwRaster* raster = texture->raster;
    RwRasterSetKeepCPU(true);
    RwRaster* newRaster = RwRasterCreate(
        raster->width, raster->height, raster->depth,
        ((raster->cFormat & 0x6F) << 8) | 4);
    RwRasterSetKeepCPU(false);
    uint8* src = RwRasterLock(raster, 0, 2);
    uint8* dst = RwRasterLock(newRaster, 0, 1);
    std::memcpy(dst, src,
                (std::size_t)raster->height * raster->stride);
    RwRasterUnlock(raster);
    RwRasterUnlock(newRaster);
    RwTexture* copy = RwTextureCreate(newRaster);
    // filterAddressing low byte = 2 (TERAMATI byte store).
    reinterpret_cast<uint8*>(&copy->filterAddressing)[0] = 2;
    return copy;
}

namespace {
float BlendChannel(uint8 dst, uint8 fat, uint8 ripped,
                   float normalRatio, float fatRatio,
                   float rippedRatio) {
    // fmadd chain TERAMATI: fma(ripped, rippedRatio,
    // fma(dst, normalRatio, fat * fatRatio)).
    return std::fma((float)ripped, rippedRatio,
                    std::fma((float)dst, normalRatio,
                             (float)fat * fatRatio));
}
} // namespace

void CClothesBuilder::BlendTextures(RwTexture* texture,
                                    RwTexture* fat,
                                    RwTexture* ripped,
                                    float normalRatio, float fatRatio,
                                    float rippedRatio, int32,
                                    RwTexture* tattoo) {
    RwRaster* dstRaster = texture->raster;
    RwRaster* fatRaster = fat->raster;
    RwRaster* rippedRaster = ripped->raster;
    RwRaster* tattooRaster = tattoo->raster;
    CTimer::Suspend();
    uint8* fatPixels = RwRasterLock(fatRaster, 0, 2);
    uint8* rippedPixels = RwRasterLock(rippedRaster, 0, 2);
    uint8* dstPixels = RwRasterLock(dstRaster, 0, 3);
    uint8* tattooPixels = RwRasterLock(tattooRaster, 0, 2);
    int32 count = fatRaster->height * fatRaster->width;
    for (int32 i = 0; i < count; ++i) {
        uint8* dst = dstPixels + i * 4;
        uint8* f = fatPixels + i * 4;
        uint8* r = rippedPixels + i * 4;
        uint8* t = tattooPixels + i * 4;
        for (int32 c = 0; c < 3; ++c) {
            uint32 value = (uint32)BlendChannel(
                dst[c], f[c], r[c], normalRatio, fatRatio,
                rippedRatio);
            dst[c] = (uint8)(int32)(
                (float)(int32)((t[c] - value) * (uint32)t[3]) /
                    255.0f +
                (float)value);
        }
    }
    RwRasterUnlock(fatRaster);
    RwRasterUnlock(rippedRaster);
    RwRasterUnlock(dstRaster);
    RwRasterUnlock(tattooRaster);
    CTimer::Resume(); // inlined in the original
}

void CClothesBuilder::BlendTextures(RwTexture* texture,
                                    RwTexture* fat,
                                    RwTexture* ripped,
                                    float normalRatio, float fatRatio,
                                    float rippedRatio, int32) {
    RwRaster* dstRaster = texture->raster;
    RwRaster* fatRaster = fat->raster;
    RwRaster* rippedRaster = ripped->raster;
    CTimer::Suspend();
    uint8* fatPixels = RwRasterLock(fatRaster, 0, 2);
    uint8* rippedPixels = fatPixels;
    if (fat != ripped)
        rippedPixels = RwRasterLock(rippedRaster, 0, 2);
    uint8* dstPixels = RwRasterLock(dstRaster, 0, 3);
    int32 count = fatRaster->height * fatRaster->width;
    for (int32 i = 0; i < count; ++i) {
        uint8* dst = dstPixels + i * 4;
        uint8* f = fatPixels + i * 4;
        uint8* r = rippedPixels + i * 4;
        for (int32 c = 0; c < 3; ++c)
            dst[c] = (uint8)(int32)BlendChannel(
                dst[c], f[c], r[c], normalRatio, fatRatio,
                rippedRatio);
    }
    RwRasterUnlock(fatRaster);
    if (fat != ripped)
        RwRasterUnlock(rippedRaster);
    RwRasterUnlock(dstRaster);
    CTimer::Resume();
}

void CClothesBuilder::BlendTextures(RwTexture* texture,
                                    RwTexture* fat,
                                    float normalRatio, float fatRatio,
                                    int32) {
    RwRaster* dstRaster = texture->raster;
    RwRaster* fatRaster = fat->raster;
    CTimer::Suspend();
    uint8* fatPixels = RwRasterLock(fatRaster, 0, 2);
    uint8* dstPixels = RwRasterLock(dstRaster, 0, 3);
    int32 count = fatRaster->height * fatRaster->width;
    for (int32 i = 0; i < count; ++i) {
        uint8* dst = dstPixels + i * 4;
        uint8* f = fatPixels + i * 4;
        // Alpha of every pixel becomes the first pixel's alpha
        // (quirk, TERAMATI base-pointer load in the loop).
        dst[3] = dstPixels[3];
        for (int32 c = 0; c < 3; ++c)
            dst[c] = (uint8)(int32)std::fma(
                (float)dst[c], normalRatio, (float)f[c] * fatRatio);
    }
    RwRasterUnlock(fatRaster);
    RwRasterUnlock(dstRaster);
    CTimer::Resume();
}

void CClothesBuilder::StoreBoneArray(RpClump* clump, int32 part) {
    RpAtomic* atomic = GetAtomicWithName(clump, "normal");
    RpHAnimHierarchy* hierarchy =
        RpSkinAtomicGetHAnimHierarchy(atomic);
    int32 i = 0;
    for (; i < hierarchy->numNodes; ++i)
        gBoneIndices[part][i] =
            (int16)hierarchy->pNodeInfo[i].nodeID;
    if (i <= 0x3F)
        gBoneIndices[part][i] = -1;
}

namespace {
// Bone-weight accumulation shared by both BlendGeometry
// overloads (inlined in the original): first empty or matching
// slot of 8 wins; a 9th distinct bone lands in slot 8, which
// the original writes past its 8-entry arrays (quirk; sized 12
// here so the write stays in bounds, output unchanged).
struct BoneAccumulator {
    float weights[12] = {};
    uint8 bones[12] = {};
    void Add(uint8 bone, float weight) {
        if (weight == 0.0f)
            return;
        int32 slot = 8;
        for (int32 i = 0; i < 8; ++i) {
            if (weights[i] == 0.0f || bones[i] == bone) {
                slot = i;
                break;
            }
        }
        bones[slot] = bone;
        weights[slot] += weight;
    }
    void Store(uint8* dstBones, RwMatrixWeights* dstWeights) {
        dstBones[0] = bones[0];
        dstBones[1] = bones[1];
        dstBones[2] = bones[2];
        dstBones[3] = bones[3];
        float w[4] = {weights[0], weights[1], weights[2],
                      weights[3]};
        if (weights[4] != 0.0f) {
            float sum = w[0] + w[1] + w[2] + w[3];
            w[0] /= sum;
            w[1] /= sum;
            w[2] /= sum;
            w[3] /= sum;
        }
        dstWeights->w0 = w[0];
        dstWeights->w1 = w[1];
        dstWeights->w2 = w[2];
        dstWeights->w3 = w[3];
    }
};

struct GeometryData {
    RpGeometry* geometry;
    RwV3d* verts;
    RwV3d* normals;
    RwTexCoords* texCoords;
    uint8* boneIndices;
    RwMatrixWeights* boneWeights;
};
GeometryData GetGeometryData(RpClump* clump, const char* name) {
    RpAtomic* atomic = GetAtomicWithName(clump, name);
    RpGeometry* geometry = atomic->geometry;
    RpSkin* skin = RpSkinGeometryGetSkin(geometry);
    return {geometry,
            geometry->morphTarget->verts,
            geometry->morphTarget->normals,
            geometry->texCoords[0],
            RpSkinGetVertexBoneIndices(skin),
            RpSkinGetVertexBoneWeights(skin)};
}
float BlendFloat(float dst, float src, float dstRatio,
                 float srcRatio) {
    return std::fma(src, srcRatio, dstRatio * dst);
}
} // namespace

RpGeometry* CClothesBuilder::BlendGeometry(RpClump* clump,
                                           const char* normal,
                                           const char* fat,
                                           const char* ripped,
                                           float normalRatio,
                                           float fatRatio,
                                           float rippedRatio) {
    GeometryData dst = GetGeometryData(clump, normal);
    GeometryData fatData = GetGeometryData(clump, fat);
    GeometryData rippedData = GetGeometryData(clump, ripped);
    RpGeometryLock(dst.geometry, 0xFFF);
    for (int32 v = 0; v < dst.geometry->numVertices; ++v) {
        // fmadd order TERAMATI: fat*fatRatio + normal*dst,
        // then + ripped*rippedRatio.
        auto blend3 = [&](float d, float f, float r) {
            return std::fma(r, rippedRatio,
                            std::fma(f, fatRatio, normalRatio * d));
        };
        dst.verts[v].x = blend3(dst.verts[v].x, fatData.verts[v].x,
                                rippedData.verts[v].x);
        dst.verts[v].y = blend3(dst.verts[v].y, fatData.verts[v].y,
                                rippedData.verts[v].y);
        dst.verts[v].z = blend3(dst.verts[v].z, fatData.verts[v].z,
                                rippedData.verts[v].z);
        dst.normals[v].x = blend3(dst.normals[v].x,
                                  fatData.normals[v].x,
                                  rippedData.normals[v].x);
        dst.normals[v].y = blend3(dst.normals[v].y,
                                  fatData.normals[v].y,
                                  rippedData.normals[v].y);
        dst.normals[v].z = blend3(dst.normals[v].z,
                                  fatData.normals[v].z,
                                  rippedData.normals[v].z);
        RwV3dNormalize(&dst.normals[v], &dst.normals[v]);
        dst.texCoords[v].u = blend3(dst.texCoords[v].u,
                                    fatData.texCoords[v].u,
                                    rippedData.texCoords[v].u);
        dst.texCoords[v].v = blend3(dst.texCoords[v].v,
                                    fatData.texCoords[v].v,
                                    rippedData.texCoords[v].v);
        BoneAccumulator acc;
        const GeometryData* sources[3] = {&dst, &fatData,
                                          &rippedData};
        float ratios[3] = {normalRatio, fatRatio, rippedRatio};
        for (int32 s = 0; s < 3; ++s) {
            const float* w = &sources[s]->boneWeights[v].w0;
            const uint8* b = sources[s]->boneIndices + v * 4;
            for (int32 k = 0; k < 4; ++k)
                acc.Add(b[k], w[k] * ratios[s]);
        }
        acc.Store(dst.boneIndices + v * 4, &dst.boneWeights[v]);
    }
    RpGeometryUnlock(dst.geometry);
    _rpGeometryAddRef(dst.geometry);
    return dst.geometry;
}

RpGeometry* CClothesBuilder::BlendGeometry(RpClump* clump,
                                           const char* normal,
                                           const char* fat,
                                           float normalRatio,
                                           float fatRatio) {
    GeometryData dst = GetGeometryData(clump, normal);
    GeometryData fatData = GetGeometryData(clump, fat);
    RpGeometryLock(dst.geometry, 0xFFF);
    for (int32 v = 0; v < dst.geometry->numVertices; ++v) {
        dst.verts[v].x = BlendFloat(dst.verts[v].x,
                                    fatData.verts[v].x,
                                    normalRatio, fatRatio);
        dst.verts[v].y = BlendFloat(dst.verts[v].y,
                                    fatData.verts[v].y,
                                    normalRatio, fatRatio);
        dst.verts[v].z = BlendFloat(dst.verts[v].z,
                                    fatData.verts[v].z,
                                    normalRatio, fatRatio);
        dst.normals[v].x = BlendFloat(dst.normals[v].x,
                                      fatData.normals[v].x,
                                      normalRatio, fatRatio);
        dst.normals[v].y = BlendFloat(dst.normals[v].y,
                                      fatData.normals[v].y,
                                      normalRatio, fatRatio);
        dst.normals[v].z = BlendFloat(dst.normals[v].z,
                                      fatData.normals[v].z,
                                      normalRatio, fatRatio);
        RwV3dNormalize(&dst.normals[v], &dst.normals[v]);
        dst.texCoords[v].u = BlendFloat(dst.texCoords[v].u,
                                        fatData.texCoords[v].u,
                                        normalRatio, fatRatio);
        dst.texCoords[v].v = BlendFloat(dst.texCoords[v].v,
                                        fatData.texCoords[v].v,
                                        normalRatio, fatRatio);
        BoneAccumulator acc;
        const GeometryData* sources[2] = {&dst, &fatData};
        float ratios[2] = {normalRatio, fatRatio};
        for (int32 s = 0; s < 2; ++s) {
            const float* w = &sources[s]->boneWeights[v].w0;
            const uint8* b = sources[s]->boneIndices + v * 4;
            for (int32 k = 0; k < 4; ++k)
                acc.Add(b[k], w[k] * ratios[s]);
        }
        acc.Store(dst.boneIndices + v * 4, &dst.boneWeights[v]);
    }
    RpGeometryUnlock(dst.geometry);
    _rpGeometryAddRef(dst.geometry);
    return dst.geometry;
}

RpGeometry* CClothesBuilder::CopyGeometry(RpClump* clump,
                                          const char* dstName,
                                          const char* srcName) {
    GeometryData dst = GetGeometryData(clump, dstName);
    GeometryData src = GetGeometryData(clump, srcName);
    RpGeometryLock(dst.geometry, 0xFFF);
    for (int32 v = 0; v < dst.geometry->numVertices; ++v) {
        dst.verts[v] = src.verts[v];
        dst.normals[v] = src.normals[v];
        dst.texCoords[v] = src.texCoords[v];
        std::memcpy(dst.boneIndices + v * 4,
                    src.boneIndices + v * 4, 4);
        dst.boneWeights[v] = src.boneWeights[v];
    }
    RpGeometryUnlock(dst.geometry);
    // The original re-fetches both geometries' data pointers and
    // advances them past the last vertex before returning
    // (dead code, TERAMATI); no observable effect, omitted.
    _rpGeometryAddRef(dst.geometry);
    return dst.geometry;
}

void CClothesBuilder::BuildBoneIndexConversionTable(
    uint8* table, RpHAnimHierarchy* hierarchy, int32 part) {
    for (int32 i = 0; i < 64; ++i) {
        int16 boneId = gBoneIndices[part][i];
        if (boneId == -1)
            return;
        int32 index = RpHAnimIDGetIndex(hierarchy, boneId);
        table[i] = index == -1 ? 0 : (uint8)index;
    }
}

void CClothesBuilder::PlaceTextureOnTopOfTexture(RwTexture* texture,
                                                 RwTexture* top,
                                                 bool alpha) {
    RwRaster* dstRaster = texture->raster;
    RwRaster* topRaster = top->raster;
    uint8* topPixels = RwRasterLock(topRaster, 0, 3);
    uint8* dstPixels = RwRasterLock(dstRaster, 0, 3);
    int32 count = topRaster->height * topRaster->width;
    for (int32 i = 0; i < count; ++i) {
        uint8* dst = dstPixels + i * 4;
        uint8* t = topPixels + i * 4;
        float alphaRatio = (float)t[3] / 255.0f;
        if (alphaRatio > 0.98f || (alpha && alphaRatio > 0.0f)) {
            std::memcpy(dst, t, 4);
        } else if (alphaRatio != 0.0f) {
            float inv = 1.0f - alphaRatio;
            for (int32 c = 0; c < 3; ++c) {
                float value = std::fma((float)dst[c], inv,
                                       alphaRatio * (float)t[c]);
                dst[c] = (uint8)(int32)std::fmin(value, 255.0f);
            }
        }
    }
    RwRasterUnlock(topRaster);
    RwRasterUnlock(dstRaster);
}

void CClothesBuilder::ReducePaletteSize(RwTexture* texture,
                                        int32 colors) {
    RwRaster* raster = texture->raster;
    CTimer::Suspend();
    CMemoryMgr::LockScratchPad();
    uint8* pixels = RwRasterLock(raster, 0, 2);
    uint8* palette = RwRasterLockPalette(raster, 2);
    COctTree::InitPool(ext_PC_Scratch + 0x1000, 0x3C00);
    gOctTree.Init(0x100);
    int32 count = raster->height * raster->stride;
    for (int32 i = 0; i < count; ++i) {
        uint8* color = palette + pixels[i] * 4;
        if (color[3] == 0)
            gOctTree.m_includeAlpha = 1;
        gOctTree.Insert(color[0], color[1], color[2]);
    }
    gOctTree.ReduceBranches(0x100 - colors);
    gOctTree.FillPalette(ext_PC_Scratch);
    for (int32 i = 0; i < count; ++i) {
        uint8* color = palette + pixels[i] * 4;
        pixels[i] = color[3] == 0
                        ? 0
                        : gOctTree.FindNearestColour(
                              color[0], color[1], color[2]);
    }
    std::memcpy(palette, ext_PC_Scratch, 0x400);
    RwRasterUnlock(raster);
    RwRasterUnlockPalette(raster);
    COctTree::ShutdownPool();
    CMemoryMgr::ReleaseScratchPad();
    CTimer::Resume();
}

void CClothesBuilder::InitPaletteOctTree(int32 colors) {
    COctTree::InitPool(ext_PC_Scratch + 0x1000, 0x3C00);
    gOctTree.Init(colors); // inlined in the original
}

bool CClothesBuilder::AddColour(RwRGBA* color) {
    if (color->a == 0)
        gOctTree.m_includeAlpha = 1;
    return gOctTree.Insert(color->r, color->g, color->b);
}

void CClothesBuilder::ReducePaletteOctTree(int32 colors) {
    gOctTree.ReduceBranches(colors);
}

void CClothesBuilder::FillPalette(RwRGBA* palette) {
    gOctTree.FillPalette(reinterpret_cast<uint8*>(palette));
}

uint8 CClothesBuilder::FindNearestColour(RwRGBA* color) {
    if (color->a == 0)
        return 0;
    return gOctTree.FindNearestColour(color->r, color->g, color->b);
}

void CClothesBuilder::ShutdownPaletteOctTree() {
    COctTree::ShutdownPool();
}
