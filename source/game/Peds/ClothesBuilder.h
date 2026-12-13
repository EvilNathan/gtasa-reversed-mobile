#pragma once

#include "../../core/Types.h"

// CClothesBuilder — original in Clothes/ClothesBuilder.cpp
// (DWARF decl Clothes/ClothesBuilder.h:18, size 0x01: all-static
// utility class, no instances). All 28 ledger CClothesBuilder
// symbols (0x541B10..0x546598) reimplemented in
// ClothesBuilder.cpp from the arm64 disassembly/DWARF of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - The RenderWare layouts below (RwTexture/RwRaster/RpClump/
//   RpAtomic/RpHAnimHierarchy/RwV3d/RwRGBA) duplicate minimal
//   definitions in Renderer/Sprite2d.h, Animation/RpAnimBlend.h,
//   Maths/Quaternion.h, Renderer/PostEffects.h and others; do
//   not include them together until one definition wins.
//   RpGeometry/RpMaterial/RwTexDictionary/RwMatrixWeights/
//   RpTriangle/RpMorphTarget/RwTexCoords have no full definition
//   elsewhere yet (only forward declarations).
// - CPedClothesDesc is defined here (DWARF clothes.h:82, size
//   0x78) because no header owns it yet; Core/Cheat.cpp,
//   Core/Shopping.cpp and Core/GameLogic.cpp carry incompatible
//   minimal stand-ins, Core/PlayerInfo.h and Peds/Ped.h only
//   forward-declare it. Its methods stay external (CClothes
//   batch owns them).
// - CDirectory/CClothes/COctTreeBase/CStreaming/CKeyGen/CStats/
//   CTimer/CMemoryMgr/TextureDatabaseRuntime are reached via
//   asm-label declarations in the .cpp (their headers either do
//   not exist yet or cannot coexist with the layouts above).
//   Core/Streaming.h already declares CDirectory compatibly.
// - Free helpers in the same original TU (WriteRaster,
//   PreInstanceClump, InstanceAtomicCB, RemoveTexturesCB,
//   AddPlayerTexture, FindAtomicFromNameCB, GetAtomicWithName,
//   ResolveClothesIDs) are not CClothesBuilder ledger symbols;
//   the ones used here are file-static copies in the .cpp, so
//   their original symbols remain unmapped for their own batch.

// ---- RenderWare layouts (DWARF, arm64) ----

struct RwRGBA { // bacolor.h:60, size 0x04
    uint8 r;    // 0x00
    uint8 g;    // 0x01
    uint8 b;    // 0x02
    uint8 a;    // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, a, 0x3);

struct RwV3d { // batypes.h, size 0x0C
    float x;   // 0x00
    float y;   // 0x04
    float z;   // 0x08
};
VALIDATE_SIZE(RwV3d, 0xC);
VALIDATE_OFFSET(RwV3d, z, 0x8);

struct RwTexCoords { // size 0x08
    float u;         // 0x00
    float v;         // 0x04
};
VALIDATE_SIZE(RwTexCoords, 0x8);

struct RwLLLink {  // size 0x10
    RwLLLink* next; // 0x00
    RwLLLink* prev; // 0x08
};
VALIDATE_SIZE(RwLLLink, 0x10);

struct RwObject {  // size 0x10
    uint8 type;         // 0x00
    uint8 subType;      // 0x01
    uint8 flags;        // 0x02
    uint8 privateFlags; // 0x03
    uint8 pad04[4];
    void* parent;       // 0x08
};
VALIDATE_SIZE(RwObject, 0x10);
VALIDATE_OFFSET(RwObject, parent, 0x8);

struct RwRaster; // baraster.h:188, size 0x48
struct RwRaster {
    RwRaster* parent;      // 0x00
    uint8* cpPixels;       // 0x08
    uint8* palette;        // 0x10
    int32 width;           // 0x18
    int32 height;          // 0x1C
    int32 depth;           // 0x20
    int32 stride;          // 0x24
    int16 nOffsetX;        // 0x28
    int16 nOffsetY;        // 0x2A
    uint8 cType;           // 0x2C
    uint8 cFlags;          // 0x2D
    uint8 cFormat;         // 0x2E
    uint8 pad2F;
    int32 originalWidth;   // 0x30
    int32 originalHeight;  // 0x34
    void* dbEntry;         // 0x38 (TextureDatabaseEntry*)
    uint16 privateFlags;   // 0x40
    uint8 pad42[6];
};
VALIDATE_SIZE(RwRaster, 0x48);
VALIDATE_OFFSET(RwRaster, width, 0x18);
VALIDATE_OFFSET(RwRaster, stride, 0x24);
VALIDATE_OFFSET(RwRaster, cFormat, 0x2E);
VALIDATE_OFFSET(RwRaster, privateFlags, 0x40);

struct RwTexDictionary { // batextur.h:61, size 0x30
    RwObject object;     // 0x00
    RwLLLink texturesInDict; // 0x10 (RwLinkList)
    RwLLLink lInInstance;    // 0x20
};
VALIDATE_SIZE(RwTexDictionary, 0x30);
VALIDATE_OFFSET(RwTexDictionary, texturesInDict, 0x10);

struct RwTexture {          // batextur.h:86, size 0x68
    RwRaster* raster;       // 0x00
    RwTexDictionary* dict;  // 0x08
    RwLLLink lInDictionary; // 0x10
    char name[32];          // 0x20
    char mask[32];          // 0x40
    uint32 filterAddressing; // 0x60
    int32 refCount;          // 0x64
};
VALIDATE_SIZE(RwTexture, 0x68);
VALIDATE_OFFSET(RwTexture, dict, 0x8);
VALIDATE_OFFSET(RwTexture, name, 0x20);
VALIDATE_OFFSET(RwTexture, filterAddressing, 0x60);
VALIDATE_OFFSET(RwTexture, refCount, 0x64);

struct RwFrame { // baframe.h, size 0xC8; only the object parent
                 // slot is touched here, rest is padding
    uint8 pad00[0xC8];
};
VALIDATE_SIZE(RwFrame, 0xC8);

struct RpClump {   // baclump.h:156, size 0x60
    RwObject object; // 0x00 (object.parent is the frame)
    uint8 pad10[0x50];
};
VALIDATE_SIZE(RpClump, 0x60);
VALIDATE_OFFSET(RpClump, object, 0x0);

struct RpGeometry;
struct RpAtomic { // size 0xA8
    uint8 pad00[0x08];
    RwFrame* frame;      // 0x08 (object.object.parent)
    uint8 pad10[0x20];
    RpGeometry* geometry; // 0x30
    uint8 pad38[0x70];
};
VALIDATE_SIZE(RpAtomic, 0xA8);
VALIDATE_OFFSET(RpAtomic, frame, 0x8);
VALIDATE_OFFSET(RpAtomic, geometry, 0x30);

struct RpMaterial { // bamateri.h:71, size 0x28
    RwTexture* texture; // 0x00
    RwRGBA color;       // 0x08
    uint8 pad0C[4];
    void* pipeline;     // 0x10 (RxPipeline*)
    float ambient;      // 0x18 (surfaceProps)
    float specular;     // 0x1C
    float diffuse;      // 0x20
    int16 refCount;     // 0x24
    int16 pad26;
};
VALIDATE_SIZE(RpMaterial, 0x28);
VALIDATE_OFFSET(RpMaterial, color, 0x8);
VALIDATE_OFFSET(RpMaterial, refCount, 0x24);

struct RpTriangle {      // size 0x08
    uint16 vertIndex[3]; // 0x00
    int16 matIndex;      // 0x06
};
VALIDATE_SIZE(RpTriangle, 0x8);
VALIDATE_OFFSET(RpTriangle, matIndex, 0x6);

struct RwSphere { // size 0x10
    RwV3d center; // 0x00
    float radius; // 0x0C
};
VALIDATE_SIZE(RwSphere, 0x10);

struct RpMorphTarget {   // size 0x28
    RpGeometry* parentGeom; // 0x00
    RwSphere boundingSphere; // 0x08
    RwV3d* verts;           // 0x18
    RwV3d* normals;         // 0x20
};
VALIDATE_SIZE(RpMorphTarget, 0x28);
VALIDATE_OFFSET(RpMorphTarget, verts, 0x18);
VALIDATE_OFFSET(RpMorphTarget, normals, 0x20);

struct RpGeometry { // bageomet.h:145, size 0xA8
    RwObject object;          // 0x00
    uint32 flags;             // 0x10
    uint16 lockedSinceLastInst; // 0x14
    int16 refCount;           // 0x16
    int32 numTriangles;       // 0x18
    int32 numVertices;        // 0x1C
    int32 numMorphTargets;    // 0x20
    int32 numTexCoordSets;    // 0x24
    RpMaterial** materials;   // 0x28 (matList.materials)
    int32 numMaterials;       // 0x30 (matList.numMaterials)
    int32 matListSpace;       // 0x34 (matList.space)
    RpTriangle* triangles;    // 0x38
    RwRGBA* preLitLum;        // 0x40
    RwTexCoords* texCoords[8]; // 0x48
    void* vertexBuffer;       // 0x88 (u_native)
    void* mesh;               // 0x90 (RpMeshHeader*)
    void* repEntry;           // 0x98 (RwResEntry*)
    RpMorphTarget* morphTarget; // 0xA0
};
VALIDATE_SIZE(RpGeometry, 0xA8);
VALIDATE_OFFSET(RpGeometry, flags, 0x10);
VALIDATE_OFFSET(RpGeometry, numTriangles, 0x18);
VALIDATE_OFFSET(RpGeometry, numVertices, 0x1C);
VALIDATE_OFFSET(RpGeometry, triangles, 0x38);
VALIDATE_OFFSET(RpGeometry, texCoords, 0x48);
VALIDATE_OFFSET(RpGeometry, morphTarget, 0xA0);

struct RpHAnimNodeInfo { // rphanim.h, size 0x18
    int32 nodeID;    // 0x00
    int32 nodeIndex; // 0x04
    int32 flags;     // 0x08
    uint8 pad0C[4];
    RwFrame* pFrame; // 0x10
};
VALIDATE_SIZE(RpHAnimNodeInfo, 0x18);
VALIDATE_OFFSET(RpHAnimNodeInfo, pFrame, 0x10);

struct RpHAnimHierarchy { // rphanim.h:149, size 0x40
    int32 flags;    // 0x00
    int32 numNodes; // 0x04
    void* pMatrixArray;          // 0x08 (RwMatrix*)
    void* pMatrixArrayUnaligned; // 0x10
    RpHAnimNodeInfo* pNodeInfo;  // 0x18
    RwFrame* parentFrame;        // 0x20
    RpHAnimHierarchy* parentHierarchy; // 0x28
    int32 rootParentOffset;      // 0x30
    uint8 pad34[4];
    void* currentAnim;           // 0x38 (RtAnimInterpolator*)
};
VALIDATE_SIZE(RpHAnimHierarchy, 0x40);
VALIDATE_OFFSET(RpHAnimHierarchy, numNodes, 0x4);
VALIDATE_OFFSET(RpHAnimHierarchy, pNodeInfo, 0x18);
VALIDATE_OFFSET(RpHAnimHierarchy, currentAnim, 0x38);

struct RwMatrixWeights { // rpskin.h:26, size 0x10
    float w0; // 0x00
    float w1; // 0x04
    float w2; // 0x08
    float w3; // 0x0C
};
VALIDATE_SIZE(RwMatrixWeights, 0x10);
VALIDATE_OFFSET(RwMatrixWeights, w3, 0xC);

struct RpSkin; // incomplete, RenderWare plugin

// CPedClothesDesc (Clothes/clothes.h:82, size 0x78, DWARF).
// Methods are external (owned by the CClothes batch); only the
// layout and the declarations this TU calls are given.
class CPedClothesDesc {
public:
    uint32 modelsKeyArray[10];   // 0x00
    uint32 texturesKeyArray[18]; // 0x28
    float m_fatStat;             // 0x70
    float m_strengthStat;        // 0x74

    CPedClothesDesc(); // external
    void SetModel(uint32 model, int32 part);              // external
    void SetModel(const char* model, int32 part);         // external
    void SetTextureAndModel(uint32 texture, uint32 model,
                            int32 part);                  // external
};
VALIDATE_SIZE(CPedClothesDesc, 0x78);
VALIDATE_OFFSET(CPedClothesDesc, modelsKeyArray, 0x0);
VALIDATE_OFFSET(CPedClothesDesc, texturesKeyArray, 0x28);
VALIDATE_OFFSET(CPedClothesDesc, m_fatStat, 0x70);
VALIDATE_OFFSET(CPedClothesDesc, m_strengthStat, 0x74);

class CClothesBuilder {
public:
    // Statics (TERAMATI addresses/initial values; the three
    // bools start true in .data).
    static const CPedClothesDesc* ms_pOldClothesState; // 0xC3F168
    static bool ms_ratiosHaveChanged;                  // 0x889F30
    static bool ms_geometryHasChanged;                 // 0x889F31
    static bool ms_textureHasChanged;                  // 0x889F32

    static void LoadCdDirectory(); // 0x541B10
    static void RequestGeometry(int32 modelId,
                                uint32 modelKey); // 0x541B50
    static void PreprocessClothesDesc(CPedClothesDesc& desc,
                                      bool force); // 0x541D20
    static RpClump* CreateSkinnedClump(
        RpClump* clump, RwTexDictionary* dict,
        CPedClothesDesc& desc, const CPedClothesDesc* oldDesc,
        bool force); // 0x5424F0
    static void ConstructTextures(RwTexDictionary* dict,
                                  uint32* textures, float normal,
                                  float fat,
                                  float ripped); // 0x542C98
    static void ConstructGeometryArray(RpGeometry** geometries,
                                       uint32* models,
                                       float normal, float fat,
                                       float ripped); // 0x543128
    static void ConstructGeometryAndSkinArrays(
        RpHAnimHierarchy* hierarchy, RpGeometry** geometry,
        RwMatrixWeights** weights, uint32** indices,
        uint32 count, RpGeometry** geometries,
        RpMaterial** materials); // 0x543344
    static void DestroySkinArrays(RwMatrixWeights* weights,
                                  uint32* indices); // 0x543704
    static void ReleaseGeometry(int32 count);       // 0x54373C
    static RwTexture* PutOnClothes(RwTexture* texture,
                                   RwTexture* clothes,
                                   bool alpha); // 0x543774
    static RwTexture* GetClothesTexture(uint32 key,
                                        const char* name); // 0x5437B8
    static RwTexture* CopyTexture(RwTexture* texture); // 0x543950
    // The trailing int32 is never read in any overload
    // (TERAMATI); callers in this TU pass 0 (INFERENSI, the
    // original leaves the register unset).
    static void BlendTextures(RwTexture* texture,
                              RwTexture* fat, RwTexture* ripped,
                              float normalRatio, float fatRatio,
                              float rippedRatio, int32 unused,
                              RwTexture* tattoo); // 0x5439FC
    static void BlendTextures(RwTexture* texture,
                              RwTexture* fat, RwTexture* ripped,
                              float normalRatio, float fatRatio,
                              float rippedRatio,
                              int32 unused); // 0x543BF0
    static void BlendTextures(RwTexture* texture,
                              RwTexture* fat, float normalRatio,
                              float fatRatio,
                              int32 unused); // 0x543D70
    static void StoreBoneArray(RpClump* clump,
                               int32 part); // 0x543EFC
    static RpGeometry* BlendGeometry(RpClump* clump,
                                     const char* normal,
                                     const char* fat,
                                     const char* ripped,
                                     float normalRatio,
                                     float fatRatio,
                                     float rippedRatio); // 0x543FB4
    static RpGeometry* BlendGeometry(RpClump* clump,
                                     const char* normal,
                                     const char* fat,
                                     float normalRatio,
                                     float fatRatio); // 0x545254
    static RpGeometry* CopyGeometry(RpClump* clump,
                                    const char* dst,
                                    const char* src); // 0x545E64
    static void BuildBoneIndexConversionTable(
        uint8* table, RpHAnimHierarchy* hierarchy,
        int32 part); // 0x546120
    static void PlaceTextureOnTopOfTexture(RwTexture* texture,
                                           RwTexture* top,
                                           bool alpha); // 0x546198
    static void ReducePaletteSize(RwTexture* texture,
                                  int32 colors); // 0x5462E8
    static void InitPaletteOctTree(int32 colors); // 0x5464D0
    static bool AddColour(RwRGBA* color);         // 0x54650C
    static void ReducePaletteOctTree(int32 colors); // 0x54653C
    static void FillPalette(RwRGBA* palette);       // 0x546554
    static uint8 FindNearestColour(RwRGBA* color);  // 0x54656C
    static void ShutdownPaletteOctTree();           // 0x546594
};

VALIDATE_SIZE(CClothesBuilder, 0x1);
