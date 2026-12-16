#include "PlayerInfoSaveStructure.h"

// Both bodies are straight field copies in the order TERAMATI in
// the disassembly; no external calls. Bool/float fields are raw
// byte/word copies in the original (ldrb/strb, ldr/str w), so
// plain assignments here preserve the stored bytes, including
// padding left untouched by Construct.

// 0x576D38.
void CPlayerInfoSaveStructure::Construct(CPlayerInfo* info) {
    m_Score = info->Score;
    m_CarDensityForCurrentZone = info->CarDensityForCurrentZone;
    m_PlayerState = info->PlayerState;
    m_RoadDensityAroundPlayer = info->RoadDensityAroundPlayer;
    m_DisplayScore = info->DisplayScore;
    // Quirk: int16 -> low byte only (ldrb info+0x180).
    m_TimeLastEaten = static_cast<uint8>(info->TimeLastEaten);
    m_CollectablesPickedUp = info->CollectablesPickedUp;
    m_TotalNumCollectables = info->TotalNumCollectables;
    m_DoesNotGetTired = info->DoesNotGetTired;
    m_FastReload = info->FastReload;
    m_FireProof = info->FireProof;
    m_MaxHealth = info->MaxHealth;
    m_MaxArmour = info->MaxArmour;
    m_bGetOutOfJailFree = info->bGetOutOfJailFree;
    m_bFreeHealthCare = info->bFreeHealthCare;
    m_bCanDoDriveBy = info->bCanDoDriveBy;
    m_nBustedAudioStatus = info->m_nBustedAudioStatus;
    m_nLastBustMessageNumber = info->m_nLastBustMessageNumber;
}

// 0x576DCC.
void CPlayerInfoSaveStructure::Extract(CPlayerInfo* info) {
    info->Score = m_Score;
    info->CarDensityForCurrentZone = m_CarDensityForCurrentZone;
    info->PlayerState = m_PlayerState;
    // Quirk TERAMATI: CarDensity is stored a second time here
    // (0x576DE4..0x576DE8 repeats 0x576DD4..0x576DD8 verbatim);
    // a duplicated assignment in the original source is
    // INFERENSI, the double store itself is not.
    info->CarDensityForCurrentZone = m_CarDensityForCurrentZone;
    info->RoadDensityAroundPlayer = m_RoadDensityAroundPlayer;
    info->DisplayScore = m_DisplayScore;
    // Quirk: uint8 zero-extended into int16 (ldrb + strh), so a
    // saved byte >= 0x80 extracts as a positive value.
    info->TimeLastEaten = m_TimeLastEaten;
    info->CollectablesPickedUp = m_CollectablesPickedUp;
    info->TotalNumCollectables = m_TotalNumCollectables;
    info->DoesNotGetTired = m_DoesNotGetTired;
    info->FastReload = m_FastReload;
    info->FireProof = m_FireProof;
    info->MaxHealth = m_MaxHealth;
    info->MaxArmour = m_MaxArmour;
    info->bGetOutOfJailFree = m_bGetOutOfJailFree;
    info->bFreeHealthCare = m_bFreeHealthCare;
    info->bCanDoDriveBy = m_bCanDoDriveBy;
    info->m_nBustedAudioStatus = m_nBustedAudioStatus;
    info->m_nLastBustMessageNumber = m_nLastBustMessageNumber;
}
