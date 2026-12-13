#pragma once

#include "IKChain.h"       // IKChain_c, List_c, ListItem_c, bool8
#include "../Core/Vector.h" // CVector

// IKChainManager_c — original in Ragdoll/IKChain.cpp (DWARF
// decl Ragdoll/IKChain.h:160, size 0xF30, no vtable). All 21
// ledger symbols reimplemented in IKChainManager.cpp from the
// arm64 disassembly at 0x5D2FAC..0x5D3EA8 of the locked
// target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device (see ledger). Claims
// are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - List_c in IKChain.h declares no methods, so
//   IKChainManager.cpp reaches List_c ctor/dtor/AddItem/
//   RemoveItem/RemoveHead/RemoveAll through asm-label
//   externals instead of member calls. The manager ctor/dtor
//   therefore construct/destruct the two lists explicitly in
//   their bodies, in the original order (32 chains, list,
//   pool / pool, list, chains reversed).
// - World.cpp, Vehicle.cpp and others declare their own
//   minimal IKChainManager_c + g_ikChainMan; including this
//   header in those TUs will collide until deduped.
// - CPed/CEntity stay forward-declared (via IKChain.h); the
//   .cpp reaches their fields by DWARF offset and their
//   methods through asm labels. Parameter names below are
//   INFERENSI from callers; types/order are TERAMATI (DWARF).

class IKChainManager_c {
public:
    IKChain_c m_ikChains[32]; // 0x000
    List_c m_ikChainList;     // 0xF00
    List_c m_ikChainPool;     // 0xF18

    IKChainManager_c();  // 0x5D2FAC
    ~IKChainManager_c(); // 0x5D30D0

    // Adds all 32 chains to the pool; always returns 1.
    bool8 Init();  // 0x5D31F8
    // Exits every active chain (inlined IKChain_c::Exit),
    // then RemoveAll on list and pool.
    void Exit();   // 0x5D3240
    // Exit() plus re-pooling all 32 chains.
    void Reset();  // 0x5D32D4
    // timeStep is forwarded to each chain (which ignores
    // it). Chains update slot by slot 0..3; per slot the
    // world scan code advances once (wrapping 0xFFFF -> 1
    // via CWorld::ClearScanCodes) and each chain's ped gets
    // UpdateRpHAnim at most once per slot (TERAMATI).
    void Update(float timeStep); // 0x5D338C

    // Pops a chain from the pool and Inits it; on Init
    // failure the chain goes back to the pool and null is
    // returned. name is not forwarded by the original
    // (IKChain_c::Init ignores it; same TU, TERAMATI).
    IKChain_c* AddIKChain(char* name, int32 slotId, CPed* ped,
                          int32 effectorBoneTag,
                          RwV3d effectorVec, int32 pivotBoneTag,
                          CEntity* entity, int32 offsetBoneTag,
                          RwV3d offsetPos, float speed,
                          int32 priority); // 0x5D3440
    // Exits the chain, unlinks it, returns it to the pool.
    void RemoveIKChain(IKChain_c* chain); // 0x5D355C

    // Ped must have a clump, be alive and on screen, and be
    // within dist of the camera (dist >= 999 or camera
    // PlayerWeaponMode == 7 skips the distance test).
    bool8 CanAccept(CPed* ped, float dist); // 0x5D35E4
    // CanAccept with a fixed 20-unit range, plus: ped flag
    // bDontAcceptIKLookAts blends out any existing look-at
    // task (250 ms) and still returns 0; CPedIK flag bit 4
    // or a playing anim association 0x12B..0x12E rejects.
    bool8 CanAcceptLookAt(CPed* ped); // 0x5D36B8

    // The look-at/arm state lives in the ped's secondary
    // task slot 5 (CTaskSimpleIKManager, created on demand
    // by LookAt/PointArm); slot 0 = look, arm+1 = arms.
    // force skips CanAcceptLookAt. An existing look task
    // with higher priority (int8 at +0x6D) wins; a
    // keepHeadStill mismatch against the existing task
    // (byte +0x6C) blends it out instead of updating.
    void LookAt(char* name, CPed* ped, CEntity* entity,
                int32 duration, int32 boneTag, RwV3d* offset,
                bool8 keepHeadStill, float speed,
                int32 blendTime, int32 priority,
                bool8 force); // 0x5D3884
    bool8 IsLooking(CPed* ped); // 0x5D3808
    // Quirk: no null check on the IK manager task here
    // (unlike IsLooking); a ped without one forwards a
    // null this to GetTaskAtSlot (TERAMATI, kept).
    void AbortLookAt(CPed* ped, int32 blendTime); // 0x5D383C
    CEntity* GetLookAtEntity(CPed* ped);          // 0x5D3B04
    void GetLookAtOffset(CPed* ped,
                         CVector* offset); // 0x5D3B40

    // CanAccept(ped, dist) is inlined at the head; an
    // existing arm task is updated in place (no priority
    // check, unlike LookAt).
    void PointArm(char* name, int32 arm, CPed* ped,
                  CEntity* entity, int32 boneTag,
                  RwV3d* offset, float speed, int32 blendTime,
                  float dist); // 0x5D3B94
    bool8 IsArmPointing(int32 arm, CPed* ped); // 0x5D3DCC
    // Same missing manager null check as AbortLookAt.
    void AbortPointArm(int32 arm, CPed* ped,
                       int32 blendTime); // 0x5D3E0C
    // slot is the raw IK-manager slot (0 look, 1/2 arms);
    // a task whose chain is null forwards the null this
    // to IKChain_c::IsFacingTarget (TERAMATI quirk).
    bool8 IsFacingTarget(CPed* ped, int32 slot); // 0x5D3E58
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(IKChainManager_c, 0xF30);
VALIDATE_OFFSET(IKChainManager_c, m_ikChains, 0x0);
VALIDATE_OFFSET(IKChainManager_c, m_ikChainList, 0xF00);
VALIDATE_OFFSET(IKChainManager_c, m_ikChainPool, 0xF18);
#pragma GCC diagnostic pop

extern IKChainManager_c g_ikChainMan; // 0xC98340
