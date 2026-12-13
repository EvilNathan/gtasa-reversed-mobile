#pragma once

#include "Matrix.h"

// CMaths — Maths/Maths.h:29 in the original (DWARF, byte_size 1: no
// instance members). Sin/Cos/Tan/... are declared there too but have
// no symbols in the binary (inlined in the original); only the table
// and its initialiser exist as ledger rows, so only those are here.
// Status: reversed, NOT yet verified on device (see ledger).
class CMaths {
public:
    // Original: .bss 0xC318CC, 1024 bytes, zero-initialised until
    // InitMathsTables runs (TERAMATI: symbol size + section).
    static float ms_SinTable[256];

    static void InitMathsTables();  // 0x537104
};

// Free functions from Maths/Vector.cpp in the original. Declared here
// because Vector.h belongs to the already-reversed CVector batch.
// Status: reversed, NOT yet verified on device (see ledger).
CVector CrossProduct(const CVector& a, const CVector& b);            // 0x538EC4
CVector Multiply3x3(const CMatrix& matrix, const CVector& vec);      // 0x538EF0
CVector Multiply3x3(const CVector& vec, const CMatrix& matrix);      // 0x538F38
CVector operator*(const CMatrix& matrix, const CVector& vec);        // 0x53906C
