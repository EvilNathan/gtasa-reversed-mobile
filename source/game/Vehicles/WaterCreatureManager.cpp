// WaterCreatureManager_c — see WaterCreatureManager.h for layout,
// quirks and claim labels. Addresses are the locked arm64 target.

#include "WaterCreatureManager.h"

#include <cstdlib> // rand (rand@LIBC in the original)

#include "../Core/Camera.h"     // CCamera, TheCamera, CEntity
#include "../Core/PlayerInfo.h" // CPlayerPedData::m_waterCoverPerc
#include "../Core/Timer.h"      // CTimer::m_snTimeInMilliseconds
#include "../Core/WaterLevel.h" // CWaterLevel::GetWaterDepth

// Minimal shadows (see header conflict note): only the members
// this TU touches, with the original mangled names. CObject's
// deleting destructor is vtable slot 1, as in the original
// delete sequence (ldr x8,[obj]; ldr x8,[x8,#8]; blr x8).
class CObject : public CEntity {
public:
    ~CObject() override;                    // D1/D2 0x53BDA0
    static uint16 nNoTempObjects;           // 0xC32714
};

class CWorld {
public:
    static void Remove(CEntity* entity);    // 0x5073A0
};

// CPed is only reached for m_pPlayerData (+0x540, TERAMATI);
// a layout shadow avoids Ped.h. FindPlayerPed 0x4EFAE0.
struct PlayerPedShadow {
    uint8 m_pad[0x540];
    CPlayerPedData* m_pPlayerData;          // 0x540
};
PlayerPedShadow* FindPlayerPedShadow(int32 player)
    asm("_Z13FindPlayerPedi");

// Model-index globals the info table points at (TERAMATI from
// the table's relocations at 0x88DE20).
extern uint16 MI_FISH1SINGLE;   // 0x88627C
extern uint16 MI_FISH2SINGLE;   // 0x886280
extern uint16 MI_FISH3SINGLE;   // 0x886284
extern uint16 MI_JELLYFISH;     // 0x886278
extern uint16 MI_JELLYFISH01;   // 0x88627A
extern uint16 MI_TURTLE;        // 0x886288
extern uint16 MI_DOLPHIN;       // 0x88628A

// Table contents read from the locked binary's .data at
// 0x88DE20 (TERAMATI): {pModelIndex, minNum, maxNum, minDepth,
// minSpacing, minGrouping, maxGrouping, minSpeed, maxSpeed,
// maxTurnAngle, turnFreq, collCheckDist}.
WaterCreatureInfo_t
    WaterCreatureManager_c::ms_waterCreatureInfos[7] = {
        {&MI_FISH1SINGLE, 1, 20, 4.0f, 10.0f, 0.5f, 3.0f, 1.0f,
         3.5f, 0.1f, 0.005f, 8.0f},
        {&MI_FISH2SINGLE, 1, 20, 4.0f, 10.0f, 0.5f, 3.0f, 1.0f,
         3.5f, 0.1f, 0.005f, 8.0f},
        {&MI_FISH3SINGLE, 1, 20, 4.0f, 10.0f, 0.5f, 3.0f, 1.0f,
         3.5f, 0.1f, 0.005f, 8.0f},
        {&MI_JELLYFISH, 10, 25, 0.0f, 20.0f, 0.5f, 5.0f, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f},
        {&MI_JELLYFISH01, 10, 25, 0.0f, 20.0f, 0.5f, 5.0f, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f},
        {&MI_TURTLE, 1, 2, 6.0f, 20.0f, 3.0f, 6.0f, 2.0f, 5.0f,
         0.07f, 0.005f, 12.0f},
        {&MI_DOLPHIN, 1, 1, 8.0f, 30.0f, 8.0f, 10.0f, 4.0f, 7.0f,
         0.05f, 0.005f, 20.0f},
    };

namespace {

// CPlaceable position pattern inlined in the original
// (TERAMATI): matrix translation when allocated, else the
// simple transform. CCamera is a CPlaceable, not a CEntity,
// so it has no GetPosition().
CVector GetPlaceablePosition(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? CVector(placeable.m_pMat->tx, placeable.m_pMat->ty,
                         placeable.m_pMat->tz)
               : placeable.m_transform.m_translate;
}

// The delete sequence inlined in Exit / Update /
// TryToFreeUpWaterCreatures (TERAMATI, identical in all three):
// unlink from the GLOBAL active list, return to the GLOBAL pool,
// remove + delete the object, drop the temp-object count. The
// caller has already saved the next creature.
void DestroyCreature(WaterCreature_c* creature) {
    g_waterCreatureMan.m_waterCreatureList.RemoveItem(creature);
    g_waterCreatureMan.m_waterCreaturePool.AddItem(creature);
    CWorld::Remove(creature->m_pObject);
    if (creature->m_pObject)
        delete creature->m_pObject;
    creature->m_pObject = nullptr;
    CObject::nNoTempObjects--;
}

} // namespace

// 0x6B7EE8: 128 items (ListItem_c + m_pObject = nullptr each,
// inlined WaterCreature_c ctor), then pool and list. Note
// m_lastUpdateTime is NOT initialised here (TERAMATI).
WaterCreatureManager_c::WaterCreatureManager_c() {}

// 0x6B7F44: ~List_c list, ~List_c pool, then the 128 items in
// reverse order (compiler-generated member destruction matches:
// array elements are destroyed last-to-first).
WaterCreatureManager_c::~WaterCreatureManager_c() {}

// 0x6B7F98
uint8 WaterCreatureManager_c::Init() {
    for (int32 i = 0; i < 128; ++i)
        m_waterCreaturePool.AddItem(&m_waterCreatureItems[i]);
    m_lastUpdateTime = 0;
    return 1;
}

// 0x6B7FEC
void WaterCreatureManager_c::Exit() {
    WaterCreature_c* creature =
        static_cast<WaterCreature_c*>(m_waterCreatureList.m_head);
    while (creature) {
        WaterCreature_c* next =
            static_cast<WaterCreature_c*>(creature->m_next);
        DestroyCreature(creature);
        creature = next;
    }
    m_waterCreaturePool.RemoveAll();
}

// 0x6B8480: roll 0..99; <= 79 -> 0..2, <= 89 -> 3..4,
// 90..96 -> 5, >= 97 -> 6. The 2^-16 / 100.0f scaling and
// truncation are TERAMATI.
int32 WaterCreatureManager_c::GetRandomWaterCreatureId() {
    const int32 roll = static_cast<int32>(
        (std::rand() & 0xFFFF) * (1.0f / 65536.0f) * 100.0f);
    if (roll <= 79) {
        return static_cast<int32>(
            (std::rand() & 0xFFFF) * (1.0f / 65536.0f) * 3.0f);
    }
    if (roll <= 89) {
        return static_cast<int32>(
                   (std::rand() & 0xFFFF) * (1.0f / 65536.0f) * 2.0f) +
               3;
    }
    return roll >= 97 ? 6 : 5;
}

// 0x6B851C
uint8 WaterCreatureManager_c::CanAddWaterCreatureAtPos(int32 id,
                                                      CVector pos) {
    const float minSpacing = ms_waterCreatureInfos[id].minSpacing;
    for (WaterCreature_c* creature = static_cast<WaterCreature_c*>(
             m_waterCreatureList.m_head);
         creature;
         creature = static_cast<WaterCreature_c*>(creature->m_next)) {
        if (creature->m_id != id || creature->m_pLeader)
            continue;
        const CVector other = creature->m_pObject->GetPosition();
        const float dx = pos.x - other.x;
        const float dy = pos.y - other.y;
        // 2D only, + 0.0f as in the original (TERAMATI).
        if (dx * dx + dy * dy + 0.0f < minSpacing * minSpacing)
            return 0;
    }
    return 1;
}

// 0x6B7D74
void WaterCreatureManager_c::TryToExitGroup(WaterCreature_c* creature) {
    WaterCreature_c* leader =
        creature->m_pLeader ? creature->m_pLeader : creature;
    // Fixed 32-entry stack array, no bounds check (quirk).
    WaterCreature_c* group[32];
    int32 num = 0;
    for (WaterCreature_c* cur = static_cast<WaterCreature_c*>(
             m_waterCreatureList.m_head);
         cur; cur = static_cast<WaterCreature_c*>(cur->m_next)) {
        if (cur == leader || cur->m_pLeader == leader)
            group[num++] = cur;
    }
    if (num < 2)
        return;
    const CVector camPos = GetPlaceablePosition(TheCamera);
    for (int32 i = 0; i < num; ++i) {
        const CVector pos = group[i]->m_pObject->GetPosition();
        const float dx = pos.x - camPos.x;
        const float dy = pos.y - camPos.y;
        const float dz = pos.z - camPos.z;
        if (dx * dx + dy * dy + dz * dz <= 3600.0f)
            return;
    }
    for (int32 i = 0; i < num; ++i)
        group[i]->m_delete = 1;
}

// 0x6B85B0
int32 WaterCreatureManager_c::TryToFreeUpWaterCreatures(int32 num) {
    int32 freed = 0;
    WaterCreature_c* creature =
        static_cast<WaterCreature_c*>(m_waterCreatureList.m_head);
    while (creature) {
        WaterCreature_c* next =
            static_cast<WaterCreature_c*>(creature->m_next);
        // bOffscreen is flags byte +0x2A bit 1 (TERAMATI).
        if (creature->m_pObject->m_nFlags.bOffscreen &&
            creature->m_pLeader) {
            DestroyCreature(creature);
            ++freed;
            if (freed >= num)
                break;
        }
        creature = next;
    }
    return freed;
}

// 0x6B8098
void WaterCreatureManager_c::Update(float dt) {
    if (FindPlayerPedShadow(0)->m_pPlayerData->m_waterCoverPerc >=
        0x33) {
        const uint32 now = CTimer::m_snTimeInMilliseconds;
        if (static_cast<int32>(now - m_lastUpdateTime) >= 1001 &&
            m_waterCreaturePool.GetNumItems() >= 1) {
            m_lastUpdateTime = static_cast<int32>(now);
            // Random direction: full rand() scaled by 2^-31
            // (TERAMATI), z = 0, then normalised.
            CVector dir;
            dir.x = std::rand() * (1.0f / 2147483648.0f) * 2.0f - 1.0f;
            dir.y = std::rand() * (1.0f / 2147483648.0f) * 2.0f - 1.0f;
            dir.z = 0.0f;
            dir.Normalise();
            // batch67 disasm 0x6B8158: full rand() * 2^-31.
            const float dist = std::rand() *
                                   4.656612873077393e-10f * 15.0f +
                               25.0f;
            const CVector camPos = GetPlaceablePosition(TheCamera);
            CVector pos;
            pos.x = camPos.x + dir.x * dist;
            pos.y = camPos.y + dir.y * dist;
            pos.z = camPos.z + dir.z * dist;
            if (!TheCamera.IsSphereVisible(pos, 3.0f)) {
                float depth = 0.0f;
                float waterLevel = 0.0f;
                if (CWaterLevel::GetWaterDepth(pos, &depth, &waterLevel,
                                              nullptr) &&
                    depth > 4.5f) {
                    const int32 id = GetRandomWaterCreatureId();
                    if (CanAddWaterCreatureAtPos(id, pos)) {
                        const WaterCreatureInfo_t& info =
                            ms_waterCreatureInfos[id];
                        int32 num = info.minNum +
                            static_cast<int32>(
                                (std::rand() & 0xFFFF) *
                                (1.0f / 65536.0f) *
                                static_cast<float>(info.maxNum -
                                                   info.minNum));
                        if (m_waterCreaturePool.GetNumItems() < num)
                            num = m_waterCreaturePool.GetNumItems();
                        WaterCreature_c* leader = nullptr;
                        for (int32 i = 0; i < num; ++i) {
                            WaterCreature_c* creature =
                                static_cast<WaterCreature_c*>(
                                    m_waterCreaturePool.RemoveHead());
                            if (creature->Init(id, &pos, leader,
                                               waterLevel, depth)) {
                                m_waterCreatureList.AddItem(creature);
                            } else {
                                m_waterCreaturePool.AddItem(creature);
                                num = i; // failed Init ends group
                            }
                            if (!leader)
                                leader = creature;
                        }
                    }
                }
            }
        }
    }

    for (WaterCreature_c* creature = static_cast<WaterCreature_c*>(
             m_waterCreatureList.m_head);
         creature;) {
        WaterCreature_c* next =
            static_cast<WaterCreature_c*>(creature->m_next);
        creature->Update(dt);
        creature = next;
    }

    WaterCreature_c* creature =
        static_cast<WaterCreature_c*>(m_waterCreatureList.m_head);
    while (creature) {
        WaterCreature_c* next =
            static_cast<WaterCreature_c*>(creature->m_next);
        if (creature->m_delete)
            DestroyCreature(creature);
        creature = next;
    }
}
