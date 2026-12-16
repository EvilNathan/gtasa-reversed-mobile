// CSaveGarage — reimplemented from the arm64 disassembly of
// the locked target (CopyGarageIntoSaveGarage 0x57CCA0,
// CopyGarageOutOfSaveGarage 0x57CD6C). Reversed, NOT
// verified. Layout/quirks/conflicts in SaveGarage.h.
// Only external: strcpy@LIBC (PLT 0x22B850, TERAMATI).

#include "SaveGarage.h"

#include <cstring>

void CSaveGarage::CopyGarageIntoSaveGarage(CGarage* garage) {
    Type = garage->Type;
    State = garage->State;
    Flags = garage->Flags;
    // m_pad (0x03) deliberately untouched (quirk).
    BaseX = garage->BaseX;
    BaseY = garage->BaseY;
    BaseZ = garage->BaseZ;
    Delta1X = garage->Delta1X;
    Delta1Y = garage->Delta1Y;
    Delta2X = garage->Delta2X;
    Delta2Y = garage->Delta2Y;
    CeilingZ = garage->CeilingZ;
    Delta1Length = garage->Delta1Length;
    Delta2Length = garage->Delta2Length;
    MinX = garage->MinX;
    MaxX = garage->MaxX;
    MinY = garage->MinY;
    MaxY = garage->MaxY;
    Openness = garage->Openness;
    TimeOfNextEvent = garage->TimeOfNextEvent;
    std::strcpy(Name, garage->Name); // unbounded (quirk)
    OriginalType = garage->OriginalType;
}

void CSaveGarage::CopyGarageOutOfSaveGarage(CGarage* garage) {
    garage->Type = Type;
    garage->State = State;
    garage->Flags = Flags;
    garage->BaseX = BaseX;
    garage->BaseY = BaseY;
    garage->BaseZ = BaseZ;
    garage->Delta1X = Delta1X;
    garage->Delta1Y = Delta1Y;
    garage->Delta2X = Delta2X;
    garage->Delta2Y = Delta2Y;
    garage->CeilingZ = CeilingZ;
    garage->Delta1Length = Delta1Length;
    garage->Delta2Length = Delta2Length;
    garage->MinX = MinX;
    garage->MaxX = MaxX;
    garage->MinY = MinY;
    garage->MaxY = MaxY;
    garage->Openness = Openness;
    garage->TimeOfNextEvent = TimeOfNextEvent;
    garage->pCarToCollect = nullptr;
    std::strcpy(garage->Name, Name); // unbounded (quirk)
    garage->OriginalType = OriginalType;
}
