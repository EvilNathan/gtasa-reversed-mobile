// CGridRef — see GridRef.h. Reimplemented from the arm64
// disassembly of the locked target at 0x6D27B8..0x6D2A10.
// Status: reversed, NOT yet verified on device.

#include "GridRef.h"

#include "../Core/FileLoader.h"
#include "../Core/FileMgr.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

sGridRefList GridRefList[10]; // 0xCE31E4

uint8 CGridRef::displayWalls;       // 0xCE3E64
uint8 CGridRef::displayAllTheWalls; // 0xCE3E65
uint8 CGridRef::displayCamCords;    // 0xCE3E66
uint8 CGridRef::displayGridRef;     // 0xCE3E67

// FindPlayerCoors(int32) @ 0x4EFEA8; canonical declaration is
// in Vehicles/Automobile.h, which cannot be included here
// without dragging in the vehicle/entity header set, so it
// is reached through an asm-label external (TERAMATI
// mangling _Z15FindPlayerCoorsi).
CVector FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");

// RwEngineInstance @ 0x89A358: function pointer at +0x230
// applied to the parsed name buffer, its return value is
// the strcpy source (TERAMATI call shape; INFERENSI:
// RenderWare string uppercase, cf. Animation/CutsceneMgr.cpp
// which reproduces the same +0x230 call).
extern void* RwEngineInstance asm("RwEngineInstance");

namespace {

char* RwNameTransform(char* name) {
    using Fn = char* (*)(char*);
    Fn fn = *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + 0x230);
    return fn(name);
}

} // namespace

// 0x6D27B8
void CGridRef::Init() {
    CFileMgr::SetDir("");
    unsigned long long file =
        CFileMgr::OpenFile("DATA\\GRIDREF.DAT", "rb");
    int32 number = 0;
    char letter = 0;
    char name[32];
    char* line;
    while ((line = CFileLoader::LoadLine(file)) != nullptr) {
        if (line[0] == '\0' || line[0] == '#')
            continue;
        std::sscanf(line, "%c%d %s", &letter, &number, name);
        // No bounds check on letter/number (TERAMATI quirk):
        // dest = GridRefList + letter*0x140 + number*0x20
        //        - 0x5160, i.e. [letter-'A'][number-1].
        std::strcpy(GridRefList[static_cast<uint8>(letter) - 'A'].name[number - 1],
                    RwNameTransform(name));
    }
    CFileMgr::CloseFile(file);
}

// 0x6D28D0. Constants TERAMATI from .rodata: 3000.0f @
// 0x73B3FC, 600.0f @ 0x73E764. fcvtzs truncation toward
// zero, no clamping (quirk).
void CGridRef::GetGridRefPositions(CVector pos, uint8* x,
                                   uint8* y) {
    *x = static_cast<uint8>(
        static_cast<int32>((pos.x + 3000.0f) / 600.0f));
    *y = static_cast<uint8>(
        9 - static_cast<int32>((pos.y + 3000.0f) / 600.0f));
}

// 0x6D290C. Quirk TERAMATI: FindPlayerCoors(-1) is called
// twice; the first result is discarded.
void CGridRef::GetGridRefPositions(uint8* x, uint8* y) {
    FindPlayerCoors(-1);
    CVector pos = FindPlayerCoors(-1);
    *x = static_cast<uint8>(
        static_cast<int32>((pos.x + 3000.0f) / 600.0f));
    *y = static_cast<uint8>(
        9 - static_cast<int32>((pos.y + 3000.0f) / 600.0f));
}

// 0x6D2974. Quirk TERAMATI: never returns a stored name;
// in-range returns "", out-of-range nullptr, and the
// 0xFF tests are dead code after the >9 check.
char* CGridRef::GetAreaName(uint8 x, uint8 y) {
    if (x > 9 || y > 9)
        return nullptr;
    if (x == 0xFF || y == 0xFF)
        return nullptr;
    return const_cast<char*>("");
}

// 0x6D29B8. Same dead 0xFF tests (TERAMATI).
int32 CGridRef::GetArtistBugstarID(uint8 x, uint8 y) {
    if (x > 9 || y > 9)
        return 0;
    if (x == 0xFF || y == 0xFF)
        return 0;
    return std::atoi(GridRefList[x].name[y]);
}
