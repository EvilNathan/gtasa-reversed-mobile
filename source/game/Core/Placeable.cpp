// CSimpleTransform + CPlaceable + matrix pool, reimplemented from
// the arm64 disassembly of the locked target build (see
// Placeable.h). Status: reversed, NOT yet verified on device.
#include "Placeable.h"

#include <cmath>

CMatrix gDummyMatrix;
CMatrixLinkList gMatrixList;
int32 numMatrices = 0;

// ----------------------------------------------------------------
// CSimpleTransform

// 0x4EBCE0. fnmadd/fnmsub sign check with heading = 0 (c=1, s=0),
// t = (tx, ty): x = -(s*ty) - c*tx = -tx, y = s*tx - c*ty = -ty,
// as an inverse must. (ARM FNMADD d,n,m,a = -(n*m) - a and
// FNMSUB d,n,m,a = n*m - a; cf. CrossProduct note in Maths.cpp.)
void CSimpleTransform::Invert(const CSimpleTransform& other) {
    const float c = std::cos(other.m_heading);
    const float s = std::sin(other.m_heading);
    // Store order matches the original, including the aliasing
    // quirk: m_translate.x is written before other.m_translate.x
    // is read again for y.
    m_translate.x = -s * other.m_translate.y - c * other.m_translate.x;
    m_translate.y = s * other.m_translate.x - c * other.m_translate.y;
    m_translate.z = -other.m_translate.z;
    m_heading = -other.m_heading;
}

// 0x4EBCA8: SetTranslate (identity 3x3 + t), then rotate Z only
// (keeps t). Pads/m_pRwMat/m_owner end as SetTranslate leaves them.
void CSimpleTransform::UpdateMatrix(CMatrix* matrix) const {
    matrix->SetTranslate(m_translate.x, m_translate.y, m_translate.z);
    matrix->SetRotateZOnly(m_heading);
}

// 0x4EBC2C: right = (cos, sin, 0), up = (-sin, cos, 0),
// at = (0, 0, 1), pos = m_translate; flags/pads untouched, then
// RwMatrixUpdate (RenderWare, declared in Maths/Matrix.h).
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag* matrix) const {
    const float c = std::cos(m_heading);
    const float s = std::sin(m_heading);
    matrix->right = RwV3d{c, s, 0.0f};
    matrix->up = RwV3d{-s, c, 0.0f};
    matrix->at = RwV3d{0.0f, 0.0f, 1.0f};
    matrix->pos = RwV3d{m_translate.x, m_translate.y, m_translate.z};
    RwMatrixUpdate(matrix);
}

// ----------------------------------------------------------------
// CMatrixLink / CMatrixLinkList

// 0x4EB370: insert link after this.
void CMatrixLink::Insert(CMatrixLink* link) {
    link->m_pNext = m_pNext;
    m_pNext->m_pPrev = link;
    link->m_pPrev = this;
    m_pNext = link;
}

// 0x4EB38C: unlink; own prev/next left stale, as in the original.
void CMatrixLink::Remove() {
    m_pNext->m_pPrev = m_pPrev;
    m_pPrev->m_pNext = m_pNext;
}

// 0x4EB3A0. Only the sentinel links facing the list interior are
// set; the outward prev/next stay as constructed (zero for the
// global gMatrixList). Elements are pushed onto the free head in
// reverse order, so the free list runs m_pStore[0] first.
void CMatrixLinkList::Init(int32 count) {
    m_pStore = new CMatrixLink[count];
    m_firstLink1.m_pNext = &m_lastLink1;
    m_lastLink1.m_pPrev = &m_firstLink1;
    m_firstLink2.m_pNext = &m_lastLink2;
    m_lastLink2.m_pPrev = &m_firstLink2;
    m_firstFreeLink.m_pNext = &m_lastFreeLink;
    m_lastFreeLink.m_pPrev = &m_firstFreeLink;
    for (int32 i = count - 1; i >= 0; --i)
        m_firstFreeLink.Insert(&m_pStore[i]);
}

// 0x4EB4C4: delete[] destroys elements in reverse order; only
// their CMatrix part has a dtor, as in the original.
void CMatrixLinkList::Shutdown() {
    delete[] m_pStore;
    m_pStore = nullptr;
}

static CMatrixLink* AddToList(CMatrixLink& first, CMatrixLink& lastFree,
                              CMatrixLink& firstFree) {
    CMatrixLink* link = firstFree.m_pNext;
    if (link == &lastFree)
        return nullptr;
    link->Remove();
    first.Insert(link);
    return link;
}

// 0x4EB524 / 0x4EB56C.
CMatrixLink* CMatrixLinkList::AddToList1() {
    return AddToList(m_firstLink1, m_lastFreeLink, m_firstFreeLink);
}
CMatrixLink* CMatrixLinkList::AddToList2() {
    return AddToList(m_firstLink2, m_lastFreeLink, m_firstFreeLink);
}

// 0x4EB5B8 / 0x4EB5E4 / 0x4EB614: unlink, push onto list head.
void CMatrixLinkList::MoveToList1(CMatrixLink* link) {
    link->Remove();
    m_firstLink1.Insert(link);
}
void CMatrixLinkList::MoveToList2(CMatrixLink* link) {
    link->Remove();
    m_firstLink2.Insert(link);
}
void CMatrixLinkList::MoveToFreeList(CMatrixLink* link) {
    link->Remove();
    m_firstFreeLink.Insert(link);
}

static int32 CountList(const CMatrixLink& first, const CMatrixLink& last) {
    int32 num = 0;
    for (const CMatrixLink* link = first.m_pNext; link != &last;
         link = link->m_pNext)
        ++num;
    return num;
}

// 0x4EB644 / 0x4EB674 / 0x4EB6A4.
int32 CMatrixLinkList::GetNumFree() {
    return CountList(m_firstFreeLink, m_lastFreeLink);
}
int32 CMatrixLinkList::GetNumUsed1() {
    return CountList(m_firstLink1, m_lastLink1);
}
int32 CMatrixLinkList::GetNumUsed2() {
    return CountList(m_firstLink2, m_lastLink2);
}

// ----------------------------------------------------------------
// CPlaceable

// 0x4EBD58: vptr + zeroed m_transform/m_pMat (member inits).
CPlaceable::CPlaceable() = default;

// Fold a full matrix back into the simple transform: translation
// plus heading = atan2(-xy, yy) (TERAMATI in RemoveMatrix,
// ~CPlaceable and SetMatrix; consistent with SetRotateZOnly
// writing xy = -sin, yy = cos).
static void ExtractTransform(CPlaceable& placeable, const CMatrix& matrix) {
    placeable.m_transform.m_translate =
        CVector(matrix.tx, matrix.ty, matrix.tz);
    placeable.m_transform.m_heading = std::atan2(-matrix.xy, matrix.yy);
}

// 0x4EBD70. Quirk: m_pMat ends pointing at gDummyMatrix even when
// it was nullptr; the deleting dtor (0x4EBEAC, compiler-generated
// here) does the same work minus the dummy store, then frees.
// numMatrices is decremented only when a matrix was held.
CPlaceable::~CPlaceable() {
    if (m_pMat) {
        ExtractTransform(*this, *m_pMat);
        CMatrixLink* link = reinterpret_cast<CMatrixLink*>(m_pMat);
        m_pMat = nullptr;
        link->pPlaceable = nullptr;
        gMatrixList.MoveToFreeList(link);
        --numMatrices;
    }
    // Volatile: a plain store here is a dead store to a dying
    // object and host -O2+ deletes it; the original keeps it.
    *reinterpret_cast<CMatrix* volatile*>(&m_pMat) = &gDummyMatrix;
}

// 0x4EBE28. No null check, no numMatrices change (TERAMATI).
void CPlaceable::RemoveMatrix() {
    ExtractTransform(*this, *m_pMat);
    CMatrixLink* link = reinterpret_cast<CMatrixLink*>(m_pMat);
    m_pMat = nullptr;
    link->pPlaceable = nullptr;
    gMatrixList.MoveToFreeList(link);
}

// Pop a free link onto the target list; when the free list is
// empty, steal the tail of list1 (least recently allocated) by
// folding its owner's matrix back to a simple transform, then
// retry. Inlined that way in both Allocate* functions; if list1
// is empty too the original dereferences the sentinel's
// pPlaceable (garbage/null) — no guard here either.
static CMatrixLink* AddOrSteal(bool toList2) {
    CMatrixLink* link =
        toList2 ? gMatrixList.AddToList2() : gMatrixList.AddToList1();
    if (!link) {
        CPlaceable* victim = gMatrixList.m_lastLink1.m_pPrev->pPlaceable;
        victim->RemoveMatrix();
        link = toList2 ? gMatrixList.AddToList2() : gMatrixList.AddToList1();
    }
    return link;
}

// 0x4EBFD8: SetUnity runs whether the matrix is new or existing.
void CPlaceable::AllocateMatrix() {
    if (!m_pMat) {
        CMatrixLink* link = AddOrSteal(false);
        link->pPlaceable = this;
        m_pMat = &link->matrix;
    }
    m_pMat->SetUnity();
}

// 0x4EC354: existing matrix is only moved to list2 (no SetUnity);
// a fresh one is SetUnity'd, like AllocateMatrix.
void CPlaceable::AllocateStaticMatrix() {
    if (m_pMat) {
        gMatrixList.MoveToList2(reinterpret_cast<CMatrixLink*>(m_pMat));
        return;
    }
    CMatrixLink* link = AddOrSteal(true);
    link->pPlaceable = this;
    m_pMat = &link->matrix;
    m_pMat->SetUnity();
}

// 0x4EC4CC: move to list1 head; m_pMat/pPlaceable NOT cleared.
void CPlaceable::FreeStaticMatrix() {
    gMatrixList.MoveToList1(reinterpret_cast<CMatrixLink*>(m_pMat));
}

// 0x4EBF5C. The zz == 1.0f test is exact (fcmp/b.ne): a matrix
// that is a pure Z rotation + translation (zz exactly 1) stays a
// simple transform; anything else forces a pool matrix.
void CPlaceable::SetMatrix(const CMatrix& matrix) {
    if (m_pMat) {
        *m_pMat = matrix;
    } else if (matrix.zz == 1.0f) {
        ExtractTransform(*this, matrix);
    } else {
        AllocateMatrix();
        *m_pMat = matrix;
    }
}

// 0x4EC0FC / 0x4EC158. fminnm/fmaxnm semantics: std::fmin/fmax
// also return the non-NaN operand; a NaN position fails every
// comparison and yields false, as in the original.
bool CPlaceable::IsWithinArea(float x1, float y1, float x2, float y2) const {
    const CVector& pos = m_pMat ? *reinterpret_cast<const CVector*>(
                                      &m_pMat->tx)
                                : m_transform.m_translate;
    return pos.x >= std::fmin(x1, x2) && pos.x <= std::fmax(x1, x2) &&
           pos.y >= std::fmin(y1, y2) && pos.y <= std::fmax(y1, y2);
}

bool CPlaceable::IsWithinArea(float x1, float y1, float z1, float x2,
                              float y2, float z2) const {
    const CVector& pos = m_pMat ? *reinterpret_cast<const CVector*>(
                                      &m_pMat->tx)
                                : m_transform.m_translate;
    return pos.x >= std::fmin(x1, x2) && pos.x <= std::fmax(x1, x2) &&
           pos.y >= std::fmin(y1, y2) && pos.y <= std::fmax(y1, y2) &&
           pos.z >= std::fmin(z1, z2) && pos.z <= std::fmax(z1, z2);
}

// 0x4EC1D4: gMatrixList.Init(900), inlined in the original.
// 0x4EC2F0: gMatrixList.Shutdown(), likewise.
void CPlaceable::InitMatrixArray() { gMatrixList.Init(900); }
void CPlaceable::ShutdownMatrixArray() { gMatrixList.Shutdown(); }
