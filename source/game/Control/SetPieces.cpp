#include "SetPieces.h"

#include "../Core/GenericGameStorage.h"
#include "../Core/Timer.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// CSetPieces — see SetPieces.h. All 5 ledger symbols from the
// arm64 disassembly (locked SHA-256 12527bfd...c6af11):
//   Init   0x42CC80   AddOne 0x42CC9C   Update 0x42CD30
//   Save   0x580934   Load   0x5809AC
// Status: reversed, NOT verified on device.
//
// Externals (TERAMATI via PLT/GOT relocations):
//   CSetPiece::Update (0x42CDDC, class CSetPiece, not yet reversed)
//   CTimer::m_FrameCounter (0xBDC590)
//   CGenericGameStorage::_SaveDataToWorkBuffer (0x575490)
//   CGenericGameStorage::_LoadDataFromWorkBuffer (0x575588)
//   malloc / memcpy / free (libc)

int32 CSetPieces::NumSetPieces;
bool CSetPieces::bDebug;
CSetPiece CSetPieces::aSetPieces[CSetPieces::MAXNUMSETPIECES];

namespace {

// fcvtzs with 2 fraction bits + xtn (TERAMATI): trunc(value * 4)
// saturated to int32 (NaN -> 0), then only the low 16 bits are
// kept, so out-of-range coordinates wrap instead of clamping to
// the int16 range. Preserved as-is.
int16 ToFixed(float value) {
    double scaled = static_cast<double>(value) * 4.0;
    int32 fixed;
    if (std::isnan(scaled)) {
        fixed = 0;
    } else if (scaled >= 2147483648.0) {
        fixed = INT32_MAX;
    } else if (scaled <= -2147483649.0) {
        fixed = INT32_MIN;
    } else {
        fixed = static_cast<int32>(scaled); // truncates toward zero
    }
    return static_cast<int16>(static_cast<uint16>(fixed));
}

} // namespace

// 0x42CC80. aSetPieces itself is NOT cleared (TERAMATI quirk);
// only the count and the debug flag are reset.
void CSetPieces::Init() {
    NumSetPieces = 0;
    bDebug = false;
}

// 0x42CC9C. Guard is `NumSetPieces > 209` (cmp #0xd1, b.gt), so
// index 209 is the last slot written and the count can reach 210;
// a negative count is not rejected and writes before the array
// (TERAMATI quirk, preserved). LastActivationTime and the pad at
// 0x1D..0x1F are never written here, so a reused slot keeps its
// old activation time.
void CSetPieces::AddOne(uint8 Type, CVector2D ActivationAreaCorner1,
                        CVector2D ActivationAreaCorner2,
                        CVector2D GenerationCoors1,
                        CVector2D HelperPoint1,
                        CVector2D GenerationCoors2,
                        CVector2D HelperPoint2) {
    if (NumSetPieces > MAXNUMSETPIECES - 1)
        return;

    CSetPiece& piece = aSetPieces[NumSetPieces];
    // fminnm/fmaxnm: the two corners may be given in any order.
    piece.iActivationAreaMinX =
        ToFixed(std::fmin(ActivationAreaCorner1.x, ActivationAreaCorner2.x));
    piece.iActivationAreaMinY =
        ToFixed(std::fmin(ActivationAreaCorner1.y, ActivationAreaCorner2.y));
    piece.iActivationAreaMaxX =
        ToFixed(std::fmax(ActivationAreaCorner1.x, ActivationAreaCorner2.x));
    piece.iActivationAreaMaxY =
        ToFixed(std::fmax(ActivationAreaCorner1.y, ActivationAreaCorner2.y));
    piece.iGenerationCoors1X = ToFixed(GenerationCoors1.x);
    piece.iGenerationCoors1Y = ToFixed(GenerationCoors1.y);
    piece.iGenerationCoors2X = ToFixed(GenerationCoors2.x);
    piece.iGenerationCoors2Y = ToFixed(GenerationCoors2.y);
    piece.iHelperPoint1X = ToFixed(HelperPoint1.x);
    piece.iHelperPoint1Y = ToFixed(HelperPoint1.y);
    piece.iHelperPoint2X = ToFixed(HelperPoint2.x);
    piece.iHelperPoint2Y = ToFixed(HelperPoint2.y);
    piece.Type = Type;

    NumSetPieces++;
}

// 0x42CD30. One eighth of the set pieces per frame, sliced by
// (m_FrameCounter & 7): indices [frame*Num/8, (frame+1)*Num/8)
// with signed division. NumSetPieces is re-read after every
// CSetPiece::Update() when recomputing the end index, so a piece
// that changes the count mid-loop extends/shortens this frame's
// slice (TERAMATI quirk, preserved).
void CSetPieces::Update() {
    int32 frame = static_cast<int32>(CTimer::m_FrameCounter & 7);
    int32 start = frame * NumSetPieces / 8;
    int32 end = (frame + 1) * NumSetPieces / 8;
    if (start >= end)
        return;
    for (int32 i = start;;) {
        aSetPieces[i].Update();
        i++;
        end = (frame + 1) * NumSetPieces / 8;
        if (i >= end)
            break;
    }
}

// 0x580934. Always returns true; the work-buffer results and the
// malloc results are never checked (TERAMATI quirks, preserved).
// The whole 210-entry array (0x1A40 bytes) is saved regardless of
// NumSetPieces; bDebug is not saved.
bool CSetPieces::Save() {
    int32* pNum = static_cast<int32*>(std::malloc(4));
    *pNum = NumSetPieces;
    CGenericGameStorage::_SaveDataToWorkBuffer(pNum, 4);
    std::free(pNum);

    void* pPieces = std::malloc(sizeof(aSetPieces));
    std::memcpy(pPieces, aSetPieces, sizeof(aSetPieces));
    CGenericGameStorage::_SaveDataToWorkBuffer(
        pPieces, static_cast<int32>(sizeof(aSetPieces)));
    std::free(pPieces);

    return true;
}

// 0x5809AC. Always returns true; results unchecked, bDebug not
// restored (TERAMATI).
bool CSetPieces::Load() {
    CGenericGameStorage::_LoadDataFromWorkBuffer(&NumSetPieces, 4);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        aSetPieces, static_cast<int32>(sizeof(aSetPieces)));
    return true;
}
