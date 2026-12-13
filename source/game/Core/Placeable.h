#pragma once

#include "../../core/Types.h"
#include "../Maths/Matrix.h"
#include "Vector.h"

// CSimpleTransform + CPlaceable — original in Core/Placeable.cpp
// (DWARF decl Placeable.h:16 / :63). All 3 CSimpleTransform and 14
// CPlaceable ledger rows (incl. C1/C2, D1/D2 aliases) reimplemented
// in Placeable.cpp from the arm64 disassembly at
// 0x4EBC2C..0x4EC504 of the locked target build. The matrix pool
// they depend on (CMatrixLink / CMatrixLinkList, same TU,
// Placeable.h:282 / :305) is implemented there too. Status:
// reversed, NOT yet verified on device (see ledger).
// Claims below are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// A placeable either carries a full matrix from the pool
// (m_pMat != nullptr, pointing into a CMatrixLink) or a simple
// transform (position + heading around Z). Removing the matrix
// folds it back into the simple transform, keeping only the
// translation and heading = atan2(-xy, yy).

class CSimpleTransform {
public:
    CVector m_translate;  // 0x00
    float m_heading = 0.0f;  // 0x0C, radians around Z

    CSimpleTransform() = default;

    // *this = inverse of other. Aliasing *this with other is NOT
    // safe in the original: x is stored before y is computed from
    // other.m_translate.x (0x4EBCE0); reproduced as-is.
    void Invert(const CSimpleTransform& other);          // 0x4EBCE0
    void UpdateMatrix(CMatrix* matrix) const;            // 0x4EBCA8
    void UpdateRwMatrix(RwMatrixTag* matrix) const;      // 0x4EBC2C
};

VALIDATE_SIZE(CSimpleTransform, 0x10);
VALIDATE_OFFSET(CSimpleTransform, m_translate, 0x0);
VALIDATE_OFFSET(CSimpleTransform, m_heading, 0xC);

class CPlaceable {
public:
    // vptr at 0x00 (virtual dtor, DWARF Placeable.h:67)
    CSimpleTransform m_transform;  // 0x08
    CMatrix* m_pMat = nullptr;     // 0x18, into a CMatrixLink

    CPlaceable();            // 0x4EBD58, zeroes transform + m_pMat
    virtual ~CPlaceable();   // 0x4EBD70 (D0 deleting at 0x4EBEAC)

    // If no matrix yet and matrix.zz == 1.0f exactly, only the
    // simple transform is extracted and no pool matrix is taken
    // (0x4EBF5C); otherwise AllocateMatrix + copy.
    void SetMatrix(const CMatrix& matrix);  // 0x4EBF5C

    // Position from m_pMat->t when allocated, else m_transform.
    // Bounds may be given in any order, edges inclusive. DWARF
    // return type is Bool8; bool has the same ABI here.
    bool IsWithinArea(float x1, float y1, float x2, float y2) const;
    // 0x4EC0FC
    bool IsWithinArea(float x1, float y1, float z1, float x2, float y2,
                      float z2) const;  // 0x4EC158

    static void InitMatrixArray();      // 0x4EC1D4, pool of 900
    static void ShutdownMatrixArray();  // 0x4EC2F0

    // Take a pool matrix (list1), stealing the tail of list1 when
    // the free list is empty, then SetUnity — also when a matrix
    // was already allocated (0x4EBFD8).
    void AllocateMatrix();  // 0x4EBFD8
    // Fold the matrix back into m_transform and return it to the
    // free list. No null check: crashes without a matrix, as in
    // the original (0x4EBE28). Does not touch numMatrices.
    void RemoveMatrix();  // 0x4EBE28

    // Like AllocateMatrix but into list2 (static objects); when a
    // matrix already exists it is only moved to list2, WITHOUT
    // SetUnity (0x4EC354, asymmetry TERAMATI).
    void AllocateStaticMatrix();  // 0x4EC354
    // Move the matrix to list1. Quirk: m_pMat is NOT cleared and
    // there is no null check (0x4EC4CC).
    void FreeStaticMatrix();  // 0x4EC4CC
};

VALIDATE_SIZE(CPlaceable, 0x20);
// offsetof on a polymorphic type: conditionally-supported, warns
// under g++ -Wall like AnimBlendAssociation.h; clang is silent.
VALIDATE_OFFSET(CPlaceable, m_transform, 0x8);
VALIDATE_OFFSET(CPlaceable, m_pMat, 0x18);

// One pool slot: the matrix itself plus list linkage. m_pMat of
// the owning placeable points at &matrix (offset 0).
class CMatrixLink {
public:
    CMatrix matrix;                    // 0x00
    CPlaceable* pPlaceable = nullptr;  // 0x50
    CMatrixLink* m_pPrev = nullptr;    // 0x58 (private in original)
    CMatrixLink* m_pNext = nullptr;    // 0x60 (private in original)

    void Insert(CMatrixLink* link);  // 0x4EB370, insert after this
    void Remove();                   // 0x4EB38C, unlink
};

VALIDATE_SIZE(CMatrixLink, 0x68);
VALIDATE_OFFSET(CMatrixLink, matrix, 0x0);
VALIDATE_OFFSET(CMatrixLink, pPlaceable, 0x50);
VALIDATE_OFFSET(CMatrixLink, m_pPrev, 0x58);
VALIDATE_OFFSET(CMatrixLink, m_pNext, 0x60);

// Pool with three intrusive lists between sentinel pairs: list1
// (dynamic), list2 (static), free. Allocation pops the free head
// and pushes onto the target list head, so list1's tail is the
// least recently allocated (the steal victim).
class CMatrixLinkList {
public:
    CMatrixLink m_firstLink1;     // 0x000
    CMatrixLink m_lastLink1;      // 0x068
    CMatrixLink m_firstLink2;     // 0x0D0
    CMatrixLink m_lastLink2;      // 0x138
    CMatrixLink m_firstFreeLink;  // 0x1A0
    CMatrixLink m_lastFreeLink;   // 0x208
    CMatrixLink* m_pStore = nullptr;  // 0x270

    CMatrixLinkList() = default;
    ~CMatrixLinkList() = default;  // 0x4ED504, sentinel dtors only

    void Init(int32 count);  // 0x4EB3A0
    void Shutdown();         // 0x4EB4C4

    // Pop free head onto list1/list2 head; nullptr when free list
    // is empty (the steal fallback lives in CPlaceable).
    CMatrixLink* AddToList1();  // 0x4EB524
    CMatrixLink* AddToList2();  // 0x4EB56C
    void MoveToList1(CMatrixLink* link);     // 0x4EB5B8
    void MoveToList2(CMatrixLink* link);     // 0x4EB5E4
    void MoveToFreeList(CMatrixLink* link);  // 0x4EB614

    int32 GetNumFree();   // 0x4EB644
    int32 GetNumUsed1();  // 0x4EB674
    int32 GetNumUsed2();  // 0x4EB6A4
};

VALIDATE_SIZE(CMatrixLinkList, 0x278);
VALIDATE_OFFSET(CMatrixLinkList, m_firstLink1, 0x0);
VALIDATE_OFFSET(CMatrixLinkList, m_lastLink1, 0x68);
VALIDATE_OFFSET(CMatrixLinkList, m_firstLink2, 0xD0);
VALIDATE_OFFSET(CMatrixLinkList, m_lastLink2, 0x138);
VALIDATE_OFFSET(CMatrixLinkList, m_firstFreeLink, 0x1A0);
VALIDATE_OFFSET(CMatrixLinkList, m_lastFreeLink, 0x208);
VALIDATE_OFFSET(CMatrixLinkList, m_pStore, 0x270);

// Globals from Core/Placeable.cpp (addresses TERAMATI from nm).
// After ~CPlaceable (non-deleting) m_pMat points at gDummyMatrix,
// so a dangling placeable still reads a valid matrix.
extern CMatrix gDummyMatrix;        // 0xBC3808
extern CMatrixLinkList gMatrixList; // 0xBC3858
// Decremented by ~CPlaceable when it held a matrix; nothing in
// this TU increments it (TERAMATI) — who does is BELUM TERBUKTI.
extern int32 numMatrices;           // 0xBC3AD0
