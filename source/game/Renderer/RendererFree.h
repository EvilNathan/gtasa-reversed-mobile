#pragma once

#include "../Core/Vector.h" // CVector (canonical, VALIDATE there)
#include "RwVector.h"       // RwV2d (canonical, VALIDATE there)

class CEntity; // Core/Entity.h (m_pRwObject at +0x20)

// RendererFree — the 4 remaining Core/Renderer.cpp symbols
// that were still unmapped in the ledger (the CRenderer
// methods are already reversed in Core/Renderer.cpp; the
// _GLOBAL__sub_I_Renderer.cpp library row is not a game
// function). Reimplemented from the arm64 disassembly/DWARF
// of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4
// edc6af11). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. DWARF decl lines: GetBufferID Renderer.cpp:509,
// sortLODs :531, CalcNewDelta :1250, LimitFrustumVector
// :1260; DWARF carries no parameter names for these four,
// so the names below are INFERENSI.
//
// Layouts (TERAMATI, canonical headers): CEntity::
// m_pRwObject +0x20 (Core/Entity.h), RwObject::type +0x00,
// RpAtomic::geometry +0x30 and RpGeometry::repEntry +0x98
// (Peds/ClothesBuilder.h — not included here, its RwV3d
// duplicates Maths/Quaternion.h's, so those two fields are
// reached by offset in the .cpp), RwResEntry size 0x30 with
// RxOpenGLResEntryHeader (0x04) right after it
// (Renderer/OpenGLPipe.h, same RwV3d conflict), then the
// first RxOpenGLMeshInstanceData at repEntry+0x34 whose
// vertexBufferRef (+0x28, Renderer/
// RxOpenGLMeshInstanceData.h) lands at repEntry+0x5C,
// unaligned — exactly the ldur in the original.
//
// Quirks preserved (TERAMATI, details in RendererFree.cpp):
// - GetBufferID does not null-check GetFirstAtomic's result
//   (a clump with no atomic faults at atomic+0x30), does
//   not check the mesh count, and reads only the first
//   mesh's vertexBufferRef.
// - sortLODs never returns a positive value: -2 when
//   idA < idB, -1 when equal, 0 when idA > idB (unsigned
//   comparison), so as a qsort comparator it claims
//   "a first" even for equal ids.
// - CalcNewDelta / LimitFrustumVector have no zero-divide
//   guard; inf/NaN propagate as in the original.

// 0x4F50C0, size 68. u_native (DWARF; spelled
// `unsigned long long`, mangling `y`) GPU buffer id of the
// entity's first atomic's first mesh, 0 when there is no
// RwObject / geometry / repEntry.
unsigned long long GetBufferID(CEntity* entity);

// 0x4F5104, size 168. qsort comparator over CEntity*
// elements (GetBufferID inlined twice, DWARF call lines
// 535/536); return values are the quirk above.
int sortLODs(const void* a, const void* b);

// 0x4F5DFC, size 24. (b->x - a->x) / (b->y - a->y).
float CalcNewDelta(RwV2d* a, RwV2d* b);

// 0x4F5E14, size 60. Moves vec along the base->vec ray to
// the plane z == limit:
//   t = (limit - base.z) / (vec.z - base.z)
//   vec = base + t * (vec - base)   (fused multiply-add,
//   z recomputed too, not just stored as limit)
void LimitFrustumVector(CVector& vec, const CVector& base,
                        float limit);
