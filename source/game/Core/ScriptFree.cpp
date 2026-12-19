// ScriptFree — see ScriptFree.h for scope/status. Bodies follow
// the arm64 disassembly of the locked target build (SHA-256
// 12527bfd...c6af11) function by function; addresses in comments
// are the original entry points. Status: reversed, NOT verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Canonical headers are used for every external
// class; the only local declarations are the two unmapped
// OS_ScreenGet* platform functions.
#include "ScriptFree.h"

#include <cmath> // sinf/cosf/sqrtf/fminf/fmaxf/fmaf (real libm)

#include "FileMgr.h"   // CFileMgr
#include "Game.h"      // CGame::bMissionPackGame
#include "GameLogic.h" // CGameLogic::ClearSkip
#include "General.h"   // CGeneral::GetRadianAngleBetweenPoints
#include "Skeleton.h"  // RsGlobal / RsGlobalType
#include "Timer.h"     // CTimer::Suspend/Resume
#include "../Renderer/Sprite2d.h" // CSprite2d (canonical, size 0x8)
#include "../Scripts/TheScripts.h" // CTheScripts statics

// Platform layer, ledger unmapped (0x31E0B8 / 0x31E0C8). Return
// type spelling differs across the tree (int32 in MainFree.h,
// uint32 in HUD/Widget.cpp; mangling is the same); the original
// converts the result with ucvtf, i.e. as unsigned (TERAMATI),
// so the casts below are explicit.
int32 OS_ScreenGetWidth();  // 0x31E0B8
int32 OS_ScreenGetHeight(); // 0x31E0C8

// ScriptSprites is CSprite2d[128] in DWARF (script.h:1068);
// TheScripts.h spells the storage as uint8[1024].
static_assert(sizeof(CTheScripts::ScriptSprites) ==
                  128 * sizeof(CSprite2d),
              "ScriptSprites must hold 128 CSprite2d");

// 0x233650 / 0x233654: bare ret (TERAMATI, see header).
extern "C" void ScriptFreeGlobalArrayDtor() {}
extern "C" void ScriptFreeGlobalArrayDtor10() {}

// 0x233658: ~CSprite2d on ScriptSprites[127] down to [0].
extern "C" void ScriptFreeGlobalArrayDtor12() {
    CSprite2d* sprites =
        reinterpret_cast<CSprite2d*>(CTheScripts::ScriptSprites);
    for (int32 i = 127; i >= 0; i--)
        sprites[i].~CSprite2d();
}

// 0x3F891C. Constants TERAMATI from .rodata: 1.3333334f
// (0x74155C, 4/3), 640.0f (0x739140), 448.0f (0x739148).
// Call order and the discarded first width/height pair are
// TERAMATI; see header for the unsigned-offset quirk. The
// 4*height/3 term is the original's magic-number division
// (umull by 0xAAAAAAAB, lsr 33) on the 32-bit wrapped 4*height.
void CorrectAspect(float& x, float& y, float& sizeX, float& sizeY) {
    (void)OS_ScreenGetWidth();
    (void)OS_ScreenGetHeight();
    const float screenWidth =
        static_cast<float>(static_cast<uint32>(OS_ScreenGetWidth()));
    const float screenHeight =
        static_cast<float>(static_cast<uint32>(OS_ScreenGetHeight()));
    const float aspect = 1.3333334f / (screenWidth / screenHeight);

    // RsGlobal is re-read for each use in the original
    // (TERAMATI), including after the third OS size pair.
    sizeX = sizeX * ((static_cast<float>(RsGlobal.maximumWidth) /
                      640.0f) *
                     aspect);
    sizeY = sizeY * (static_cast<float>(RsGlobal.maximumHeight) /
                     448.0f);

    const float xScaled = aspect * x;
    const float scaleX =
        static_cast<float>(RsGlobal.maximumWidth) / 640.0f;
    const uint32 width = static_cast<uint32>(OS_ScreenGetWidth());
    const uint32 height = static_cast<uint32>(OS_ScreenGetHeight());
    const uint32 fourThirdsHeight = static_cast<uint32>(
        (static_cast<uint64>(height << 2) * 0xAAAAAAABu) >> 33);
    const float offset =
        static_cast<float>(width - fourThirdsHeight) * 0.5f;
    x = std::fmaf(xScaled, scaleX, offset);
    y = y * (static_cast<float>(RsGlobal.maximumHeight) / 448.0f);
}

// 0x409DD8 IsVecIn2dAngledArea: sole definition lives in
// Script12Free.cpp (ledger attribution, batch30 dedupe). The
// copy that used to be here spelled t2 as fmaf(vx, ex, vy*ey),
// but the original fmadd at 0x409F0C-0x409F10 is
// fmaf(vy, ey, vx*ex); its t1 spelling fmaf(vx, dx, vy*dy)
// (fmadd 0x409EB4-0x409EB8) was the correct one and was folded
// into the Script12Free body. Declaration stays in ScriptFree.h
// for IsVecIn3dAngledArea below.

// 0x409F74: inclusive z-range gate, then the 2d test.
bool IsVecIn3dAngledArea(CVector& vec, float x1, float y1,
                         float z1, float x2, float y2, float z2,
                         float depth) {
    if (vec.z < std::fmin(z1, z2) || vec.z > std::fmax(z1, z2))
        return false;
    return IsVecIn2dAngledArea(vec, x1, y1, x2, y2, depth);
}

// 0x41A5BC. String literals TERAMATI from .rodata: "\\"
// (0x7371F0), "" (0x756FFD), "data\\script\\mainV1.scm"
// (0x74330C), "rb" (0x73E378). CRunningScript field offsets
// +0x18/+0x116/+0x12C are the canonical RunningScript.h layout
// (BaseAddressOfThisScript / IsThisAMissionScript /
// ThisMustBeTheOnlyMissionRunning); that header cannot be
// included next to TheScripts.h's placeholder CRunningScript
// yet, so the fields are reached by offset here (dedupe is the
// coordinator's). NumberOfExclusiveMissionScripts is read as
// int16 in the original (ldrsh) although TheScripts.h spells
// it uint16 — the cast keeps the signed comparison.
void LoadMissionScript(int32 index) {
    if (static_cast<int16>(
            CTheScripts::NumberOfExclusiveMissionScripts) >= 1) {
        if (index < -3)
            return;
        index = 0xFFFF - index;
    }
    CTimer::Suspend();
    const int32 offset = CTheScripts::MultiScriptArray[index];
    CFileMgr::ChangeDir("\\");
    CFileMgr::SetDir("");
    if (!CGame::bMissionPackGame) {
        const unsigned long long file =
            CFileMgr::OpenFile("data\\script\\mainV1.scm", "rb");
        CFileMgr::Seek(file, offset, 0);
        uint8* missionSpace = CTheScripts::ScriptSpace + 0x41EB0;
        CFileMgr::ReadBytes(file,
                            reinterpret_cast<char*>(missionSpace),
                            0x1D88);
        CFileMgr::CloseFile(file);
        CTheScripts::WipeLocalVariableMemoryForMissionScript();
        char* script = reinterpret_cast<char*>(
            CTheScripts::StartNewScript(missionSpace));
        *reinterpret_cast<uint8**>(script + 0x18) = missionSpace;
        script[0x116] = 1;
        script[0x12C] = 1;
        CGameLogic::ClearSkip(false);
        CTheScripts::bAlreadyRunningAMissionScript = 1;
    }
    CTimer::Resume();
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_scriptfree_anchor = 1; }
