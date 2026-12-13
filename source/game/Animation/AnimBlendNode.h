#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "../Maths/Quaternion.h"

// Owned by parallel batches; only pointers are held here. Their
// layouts are mirrored privately in AnimBlendNode.cpp from DWARF
// (CAnimBlendSequence 0x10: m_bitsFlag@4, m_iNumKeyFrames@6,
// m_pKeyFrames@8; CAnimBlendAssociation 0x60: m_fBlendAmount@0x30,
// m_fTimeStep@0x40, m_bitsFlag@0x46) until their headers land.
class CAnimBlendSequence;
class CAnimBlendAssociation;

// CAnimBlendNode — Animation/AnimBlendNode.cpp in the original
// (DWARF decl AnimBlendNode.h:16, size 0x20). All 15 ledger symbols
// reimplemented in AnimBlendNode.cpp from the arm64 disassembly at
// 0x462D6C..0x463E30. Status: reversed, NOT yet verified on device.
//
// Sequence m_bitsFlag bits used here (TERAMATI): 0x01 rotation
// keyframes, 0x02 translation keyframes (frame stride 32/16 bytes
// with translation, 20/10 without; compressed variants halve it).
// Association m_bitsFlag bits used here (TERAMATI): 0x01 playing
// (time advances), 0x02 repeat/wrap, 0x10 blend amount ignores the
// caller's factor. Bit names are INFERENSI.
class CAnimBlendNode {
public:
    float m_fTheta = 0.0f;        // 0x00
    float m_fOOSinTheta = 0.0f;   // 0x04
    int16 m_iCurrentFrame = 0;    // 0x08
    int16 m_iPreviousFrame = 0;   // 0x0A
    float m_fTimeRemaining = 0.0f; // 0x0C
    CAnimBlendSequence* m_pSequence = nullptr;       // 0x10
    CAnimBlendAssociation* m_pAssociation = nullptr; // 0x18

    void Init();                    // 0x462D6C
    bool UpdateTime();              // 0x462D84
    bool NextKeyFrameNoCalc();      // 0x462E90
    bool Update(CVector& translation, CQuaternion& rotation,
                float blendFactor); // 0x462F74
    bool NextKeyFrame();            // 0x463114
    void CalcDeltas();              // 0x46329C
    void GetCurrentTranslation(CVector& translation,
                               float blendFactor); // 0x463350
    void GetEndTranslation(CVector& translation,
                           float blendFactor);     // 0x463420
    bool FindKeyFrame(float time);                 // 0x463480
    bool UpdateCompressed(CVector& translation, CQuaternion& rotation,
                          float blendFactor);      // 0x4636D0
    bool NextKeyFrameCompressed();                 // 0x463954
    void CalcDeltasCompressed();                   // 0x463A58
    bool SetupKeyFrameCompressed();                // 0x463BE4
    void GetCurrentTranslationCompressed(CVector& translation,
                                         float blendFactor); // 0x463C70
    void GetEndTranslationCompressed(CVector& translation,
                                     float blendFactor);     // 0x463D98

    // Header-only in the original (DWARF decls, no symbols);
    // bodies INFERENSI from the member names.
    void SetSequence(CAnimBlendSequence* sequence) {
        m_pSequence = sequence;
    }
    CAnimBlendSequence* GetSequence() const { return m_pSequence; }
    void SetAssociation(CAnimBlendAssociation* association) {
        m_pAssociation = association;
    }
    CAnimBlendAssociation* GetAssociation() const {
        return m_pAssociation;
    }
    float GetTimeRemaining() { return m_fTimeRemaining; }
};

VALIDATE_SIZE(CAnimBlendNode, 0x20);
VALIDATE_OFFSET(CAnimBlendNode, m_fTheta, 0x0);
VALIDATE_OFFSET(CAnimBlendNode, m_fOOSinTheta, 0x4);
VALIDATE_OFFSET(CAnimBlendNode, m_iCurrentFrame, 0x8);
VALIDATE_OFFSET(CAnimBlendNode, m_iPreviousFrame, 0xA);
VALIDATE_OFFSET(CAnimBlendNode, m_fTimeRemaining, 0xC);
VALIDATE_OFFSET(CAnimBlendNode, m_pSequence, 0x10);
VALIDATE_OFFSET(CAnimBlendNode, m_pAssociation, 0x18);
