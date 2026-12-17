#pragma once

#include "Entity.h" // canonical CEntity / CEntityInfo (reused)

// EntityFree — the 4 free functions of the original
// Core/Entity.cpp not yet reversed (ledger
// source_file_dwarf='Core/Entity.cpp', scope=game,
// status != reversed), reimplemented in EntityFree.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11
// per docs/TARGET.md; the local copy read here hashes to
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// but all 4 symbols match the ledger address/size exactly —
// byte-identity of the code with the locked build is BELUM
// TERBUKTI, coordinator to confirm). Status: reversed, NOT
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Parameter names are INFERENSI
// (DWARF carries no formal parameters for these); signatures,
// return types and decl lines are TERAMATI (DWARF).
//
// Integration conflicts (coordinator's call, not done here):
// - Entity.cpp declares MaterialUpdateUVAnimCB locally with
//   identical mangling (links against the definition here)
//   and carries anonymous-namespace copies of SetCompAlphaCB /
//   SetAtomicAlpha for CEntity::SetRwObjectAlpha; drop those
//   copies / include this header there. The anonymous copies
//   and the asm-labelled definitions here do not collide at
//   link time.
// - Task/TaskComplexStareAtPed.cpp reaches
//   IsEntityPointerValid through an asm alias; the real
//   declaration below supersedes it.
// - PoolsTemplate.h already declares IsObjectPointerValid /
//   IsVehiclePointerValid; EntityFree.cpp redeclares all five
//   Is*PointerValid helpers locally (identical mangling).

struct RpMaterial; // RenderWare, incomplete here (size 0x28)
struct RpAtomic;   // RenderWare, incomplete here (size 0xA8)

// 0x4CBD70, size 80, decl Entity.cpp:1010 (DWARF). If the
// material has a UV animation, advances it by
// CTimer::ms_fTimeStep / 50.0f (constant TERAMATI at
// 0x73ABB0; global TERAMATI via GOT relocation
// _ZN6CTimer12ms_fTimeStepE) and applies the update, in that
// order. `data` is never read (TERAMATI). Always returns
// `material`, whatever the callees return; no null check.
RpMaterial* MaterialUpdateUVAnimCB(RpMaterial* material, void* data);

// 0x4CE0E4, size 80, decl Entity.cpp:2161 (DWARF). Dispatches
// on m_info.nType (byte +0x5A & 7, Entity.h layout) through a
// 6-entry jump table (TERAMATI at 0x74FFE8): 1 building,
// 2 vehicle, 3 ped, 4 object, 5 dummy tail-call the matching
// Is*PointerValid with the same pointer and pass its result
// through untouched. Quirks kept (TERAMATI): type 6 returns
// true with no check at all; type 0 and type 7 return false;
// nullptr returns false without touching m_info; the status
// bits of m_info are ignored.
bool IsEntityPointerValid(CEntity* entity);

// The other two are file-static in the original and defined
// in EntityFree.cpp only, with asm labels carrying the _ZL
// mangling but global binding (repo convention) so the host
// test can extern them:
//
// SetCompAlphaCB, 0x4CEF04, size 8, decl Entity.cpp:2034
// (DWARF): material->color.a (+0x0B, RpMaterial layout
// TERAMATI) = low byte of `data`; returns `material`. Two
// instructions, no null check. (A second, external copy
// _Z14SetCompAlphaCBP10RpMaterialPv at 0x6ADB20 belongs to
// Vehicles/Vehicle.cpp, not this TU.)
//
// SetAtomicAlpha, 0x4CE0A4, size 64, decl Entity.cpp:2046
// (DWARF; also inlined into CEntity::SetRwObjectAlpha at
// 0x4CE070..0x4CE090): sets flag 0x40 in
// atomic->geometry->flags (+0x30 then +0x10, TERAMATI)
// BEFORE RpGeometryForAllMaterials(geometry, SetCompAlphaCB,
// data), ignores its result and returns `atomic`. Quirk
// kept (TERAMATI): `data` is truncated to int32 and
// sign-extended (sxtw) before being passed on, so only its
// low 32 bits survive.
