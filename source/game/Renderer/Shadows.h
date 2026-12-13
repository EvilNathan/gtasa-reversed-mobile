#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CShadows — original in Renderer/Shadows.cpp (DWARF decl
// Renderer/Shadows.h:179, size 1, all members static). All 31
// ledger CShadows symbols are reimplemented in Shadows.cpp from
// the arm64 disassembly of the locked target at
// 0x6DD170..0x6E2E1C.
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - RwTexture is forward-declared here; Renderer/Sprite2d.h
//   defines it (0x68, raster at 0). Shadows.cpp reads the
//   raster pointer at offset 0 only.
// - CEntity/CVehicle/CPhysical/CRealTimeShadow/CPtrList are
//   forward-declared; canonical definitions live in
//   Core/Entity.h, Vehicles/Vehicle.h, Core/Physical.h and
//   Core/World.h. Shadows.cpp accesses them at raw byte
//   offsets observed in the disassembly.
// - tests/collision_stubs.cpp weak-stubs some CShadows
//   symbols (strong definitions here win) and carries two
//   mis-mangled stubs that match nothing:
//   StoreShadowForVehicle(CVehicle*,int) and
//   StoreShadowForVehicle(CVehicle*,eVehShdType) — the real
//   parameter type is VEH_SHD_TYPE — plus a mis-mangled
//   RenderIndicatorShadow(...,void*,...,float) stub.
// - TempVertexBuffer is declared here as a 0x24-stride vertex
//   array; Sprite2d.cpp declares the same global as
//   RwOpenGLVertex[] and Core/WaterLevel.cpp as its own
//   TempVertex array. One declaration must win.
//
// Quirks preserved (TERAMATI):
// - StoreShadowForTree and PrintDebugPoly are empty (ret).
// - AddPermanentShadow with a full table and no small
//   candidate overwrites slot aPermanentShadows[47].Type if
//   that byte is < 48 (leftover register), else does nothing.
// - StoreRealTimeShadow ignores its six float parameters and
//   returns true even when the stored table is full.
// - RenderIndicatorShadow ignores type/texture/brightness.
// - CastShadowEntityXYZ ignores side/depth/scale/rgb/bunch/
//   lighting parameters and always renders grey = brightness.
// - UpdatePermanentShadows passes scale 1.0f to
//   StoreStaticShadow, not CPermanentShadow::TextureScale.
// - Vehicle moving shadows set OnWater = bIsPlayer.
// - CastShadowEntityXY walks shadow-mesh groups in reverse
//   (group pointer is an end pointer; index ~i).

class CEntity;
class CVehicle;
class CPhysical;
class CRealTimeShadow;
class CPtrList;
struct RwTexture;

// VEH_SHD_TYPE (Renderer/Shadows.h:159).
enum VEH_SHD_TYPE : int32 {
    VEH_SHD_CAR = 0,
    VEH_SHD_BIKE = 1,
    VEH_SHD_HELI = 2,
    VEH_SHD_PLANE = 3,
    VEH_SHD_RCBARON = 4,
    VEH_SHD_HUGEPLANE = 5,
    VEH_SHD_DEFAULT = 0,
};

// CStoredShadow (Renderer/Shadows.h:63, size 0x40).
class CStoredShadow {
public:
    CVector Coors;              // 0x00
    float ForwardX;             // 0x0C
    float ForwardY;             // 0x10
    float SideX;                // 0x14
    float SideY;                // 0x18
    float ShadowDepth;          // 0x1C
    float TextureScale;         // 0x20
    uint32 m_pad24;             // 0x24
    RwTexture* pTex;            // 0x28
    CRealTimeShadow* pRealTimeShadow; // 0x30
    int16 Brightness;           // 0x38
    uint8 Type;                 // 0x3A
    uint8 Red;                  // 0x3B
    uint8 Green;                // 0x3C
    uint8 Blue;                 // 0x3D
    // Bitfield byte (DWARF bit offsets 7/6/5, MSB-first):
    // OnWater bit0, bRendered bit1, bIsPlayer bit2 (TERAMATI
    // from the masks 0xFA/0xFD and bfi in the disassembly).
    uint8 m_flags;              // 0x3E
    uint8 m_pad3F;              // 0x3F
};
VALIDATE_SIZE(CStoredShadow, 0x40);
VALIDATE_OFFSET(CStoredShadow, Coors, 0x0);
VALIDATE_OFFSET(CStoredShadow, ForwardX, 0xC);
VALIDATE_OFFSET(CStoredShadow, ShadowDepth, 0x1C);
VALIDATE_OFFSET(CStoredShadow, pTex, 0x28);
VALIDATE_OFFSET(CStoredShadow, pRealTimeShadow, 0x30);
VALIDATE_OFFSET(CStoredShadow, Brightness, 0x38);
VALIDATE_OFFSET(CStoredShadow, Type, 0x3A);
VALIDATE_OFFSET(CStoredShadow, m_flags, 0x3E);

// CPolyBunch (Renderer/Shadows.h:90, size 0x70).
class CPolyBunch {
public:
    CVector Coors[7];           // 0x00
    uint32 m_pad54;             // 0x54
    CPolyBunch* pNext;          // 0x58
    int16 NumPoints;            // 0x60
    uint8 nTextureX[7];         // 0x62
    uint8 nTextureY[7];         // 0x69
    uint8 m_pad70[0x70 - 0x69 - 7];
};
VALIDATE_SIZE(CPolyBunch, 0x70);
VALIDATE_OFFSET(CPolyBunch, pNext, 0x58);
VALIDATE_OFFSET(CPolyBunch, NumPoints, 0x60);
VALIDATE_OFFSET(CPolyBunch, nTextureX, 0x62);
VALIDATE_OFFSET(CPolyBunch, nTextureY, 0x69);

// CStaticShadow (Renderer/Shadows.h:104, size 0x50).
class CStaticShadow {
public:
    uint64 ID;                  // 0x00
    CPolyBunch* pFirstBunch;    // 0x08
    uint32 TimeAdded;           // 0x10
    CVector Coors;              // 0x14
    float ForwardX;             // 0x20
    float ForwardY;             // 0x24
    float SideX;                // 0x28
    float SideY;                // 0x2C
    float ShadowDepth;          // 0x30
    float TextureScale;         // 0x34
    RwTexture* pTex;            // 0x38
    int16 Brightness;           // 0x40
    uint8 Type;                 // 0x42
    uint8 Red;                  // 0x43
    uint8 Green;                // 0x44
    uint8 Blue;                 // 0x45
    uint8 UpdatedThisFrame;     // 0x46
    bool bRendered;             // 0x47
    bool bFromTree;             // 0x48
    uint8 lightingMult;         // 0x49
    uint8 m_pad4A[0x50 - 0x4A];

    void Free(); // external 0x6DD96C (same TU in original)
};
VALIDATE_SIZE(CStaticShadow, 0x50);
VALIDATE_OFFSET(CStaticShadow, pFirstBunch, 0x8);
VALIDATE_OFFSET(CStaticShadow, TimeAdded, 0x10);
VALIDATE_OFFSET(CStaticShadow, Coors, 0x14);
VALIDATE_OFFSET(CStaticShadow, ForwardX, 0x20);
VALIDATE_OFFSET(CStaticShadow, pTex, 0x38);
VALIDATE_OFFSET(CStaticShadow, Brightness, 0x40);
VALIDATE_OFFSET(CStaticShadow, UpdatedThisFrame, 0x46);
VALIDATE_OFFSET(CStaticShadow, lightingMult, 0x49);

// CPermanentShadow (Renderer/Shadows.h:140, size 0x40).
class CPermanentShadow {
public:
    CVector Coors;              // 0x00
    float ForwardX;             // 0x0C
    float ForwardY;             // 0x10
    float SideX;                // 0x14
    float SideY;                // 0x18
    float ShadowDepth;          // 0x1C
    float TextureScale;         // 0x20
    uint32 StartTime;           // 0x24
    uint32 Duration;            // 0x28
    uint32 m_pad2C;             // 0x2C
    RwTexture* pTex;            // 0x30
    int16 Brightness;           // 0x38
    uint8 Type;                 // 0x3A
    uint8 Red;                  // 0x3B
    uint8 Green;                // 0x3C
    uint8 Blue;                 // 0x3D
    uint8 m_pad3E[2];
};
VALIDATE_SIZE(CPermanentShadow, 0x40);
VALIDATE_OFFSET(CPermanentShadow, ForwardX, 0xC);
VALIDATE_OFFSET(CPermanentShadow, StartTime, 0x24);
VALIDATE_OFFSET(CPermanentShadow, pTex, 0x30);
VALIDATE_OFFSET(CPermanentShadow, Type, 0x3A);

class CShadows {
public:
    static uint16 ShadowsStoredToBeRendered;        // 0xCEB220
    static CStoredShadow asShadowsStored[48];       // 0xCEB228
    static CPolyBunch aPolyBunches[360];            // 0xCEBE28
    static CStaticShadow aStaticShadows[48];        // 0xCF5BA8
    static CPolyBunch* pEmptyBunchList;             // 0xCF6AA8
    static CPermanentShadow aPermanentShadows[48];  // 0xCF6AB0

    static void Init();
    static void Shutdown();
    static void AddPermanentShadow(uint8 type, RwTexture* tex,
                                   CVector* pos, float forwardX,
                                   float forwardY, float sideX,
                                   float sideY, int16 brightness,
                                   uint8 red, uint8 green,
                                   uint8 blue, float depth,
                                   uint32 duration, float scale);
    static bool StoreStaticShadow(unsigned long long id, uint8 type,
                                  RwTexture* tex, CVector* pos,
                                  float forwardX, float forwardY,
                                  float sideX, float sideY,
                                  int16 brightness, uint8 red,
                                  uint8 green, uint8 blue,
                                  float depth, float scale,
                                  float drawDist, bool bFromTree,
                                  float upDist);
    static void GeneratePolysForStaticShadow(int16 index);
    static void StoreShadowToBeRendered(uint8 type, CVector* pos,
                                        float forwardX,
                                        float forwardY, float sideX,
                                        float sideY, int16 brightness,
                                        uint8 red, uint8 green,
                                        uint8 blue);
    static void StoreShadowToBeRendered(
        uint8 type, RwTexture* tex, CVector* pos, float forwardX,
        float forwardY, float sideX, float sideY, int16 brightness,
        uint8 red, uint8 green, uint8 blue, float depth,
        bool onWater, float scale, CRealTimeShadow* pRealTimeShadow,
        bool bIsPlayer);
    static void StoreShadowForVehicle(CVehicle* vehicle,
                                      VEH_SHD_TYPE type);
    static void StoreCarLightShadow(CVehicle* vehicle, int32 idOffset,
                                    RwTexture* tex, CVector* pos,
                                    float forwardX, float forwardY,
                                    float sideX, float sideY,
                                    uint8 red, uint8 green,
                                    uint8 blue, float dist);
    static void StoreShadowForPedObject(CEntity* entity, float x,
                                        float y, float forwardX,
                                        float forwardY, float sideX,
                                        float sideY);
    static bool StoreRealTimeShadow(CPhysical* physical, float a,
                                    float b, float c, float d,
                                    float e, float f);
    static void CalcPedShadowValues(CVector vec, float* forwardX,
                                    float* forwardY, float* sideX,
                                    float* sideY, float* x, float* y);
    static void StoreShadowForTree(CEntity* entity);
    static void StoreShadowForPole(CEntity* entity, float x, float y,
                                   float z, float length, float width,
                                   uint32 idOffset);
    static void SetRenderModeForShadowType(uint8 type);
    static void RenderStoredShadows(bool special);
    static void CastRealTimeShadowSectorList(
        CPtrList& list, float minX, float minY, float maxX,
        float maxY, CVector* pos, float forwardX, float forwardY,
        float sideX, float sideY, int16 brightness, uint8 red,
        uint8 green, uint8 blue, float depth, float scale,
        CPolyBunch** ppBunch, CRealTimeShadow* pRealTimeShadow,
        uint8* pLighting);
    static void CastPlayerShadowSectorList(
        CPtrList& list, float minX, float minY, float maxX,
        float maxY, CVector* pos, float forwardX, float forwardY,
        float sideX, float sideY, int16 brightness, uint8 red,
        uint8 green, uint8 blue, float depth, float scale,
        CPolyBunch** ppBunch, uint8* pLighting, int32 type);
    static void CastShadowSectorList(
        CPtrList& list, float minX, float minY, float maxX,
        float maxY, CVector* pos, float forwardX, float forwardY,
        float sideX, float sideY, int16 brightness, uint8 red,
        uint8 green, uint8 blue, float depth, float scale,
        CPolyBunch** ppBunch, uint8* pLighting, int32 type);
    static void RenderStaticShadows(bool special);
    static void AffectColourWithLighting(uint8 type, uint8 lighting,
                                         uint8 red, uint8 green,
                                         uint8 blue, uint8* outRed,
                                         uint8* outGreen,
                                         uint8* outBlue);
    static void CastShadowEntityXY(CEntity* entity, float minX,
                                   float minY, float maxX, float maxY,
                                   CVector* pos, float forwardX,
                                   float forwardY, float sideX,
                                   float sideY, int16 brightness,
                                   uint8 red, uint8 green, uint8 blue,
                                   float depth, float scale,
                                   CPolyBunch** ppBunch,
                                   uint8* pLighting, int32 type);
    static void UpdateStaticShadows();
    static void UpdatePermanentShadows();
    static void RemoveOilInArea(float minX, float maxX, float minY,
                                float maxY);
    static void GunShotSetsOilOnFire(const CVector* from,
                                     const CVector* to);
    static void PrintDebugPoly(CVector* a, CVector* b, CVector* c);
    static void RenderExtraPlayerShadows();
    static void TidyUpShadows();
    static void RenderIndicatorShadow(unsigned long long id, uint8 type,
                                      RwTexture* tex, CVector* pos,
                                      float forwardX, float forwardY,
                                      float sideX, float sideY,
                                      int16 brightness);
    static void CastShadowEntityXYZ(CEntity* entity, CVector* pos,
                                    float forwardX, float forwardY,
                                    float sideX, float sideY,
                                    int16 brightness, uint8 red,
                                    uint8 green, uint8 blue,
                                    float depth, float scale,
                                    CPolyBunch** ppBunch,
                                    CRealTimeShadow* pRealTimeShadow,
                                    uint8* pLighting);
};
VALIDATE_SIZE(CShadows, 0x1);
