// CObjectSaveStructure::Construct/Extract — reversed from the
// arm64 disassembly of the locked target build (Construct
// 0x576540, Extract 0x57663C). See ObjectSaveStructure.h for
// the layout, quirks and claim labels. Status: reversed, NOT
// yet verified on device.
#include "ObjectSaveStructure.h"

#include <cstring>

// 0x576540. No null checks in the original: object and
// object->m_pMat are dereferenced unconditionally.
void CObjectSaveStructure::Construct(CObject* object) {
    m_compressedMatrix.CompressFromFullMatrix(*object->m_pMat);

    ObjectMessage = object->ObjectMessage;
    ObjectMessageAmount = object->ObjectMessageAmount;
    m_nEndOfLifeTime = object->m_nEndOfLifeTime;
    field28 = 0;
    std::memcpy(&m_nEntityFlags, &object->m_nFlags,
                sizeof(m_nEntityFlags));
    uint32 objectFlags;
    std::memcpy(&objectFlags, &object->m_nObjectFlags,
                sizeof(objectFlags));
    m_nObjectFlags = objectFlags;
    ObjectCreatedBy = object->ObjectCreatedBy;
    m_nCollisionDamageEffect = object->m_nCollisionDamageEffect;
    m_nStoredCollisionDamageEffect =
        object->m_nStoredCollisionDamageEffect;
    StreamedScriptBrainToLoad = object->StreamedScriptBrainToLoad;

    const CPhysicalFlags& phys = object->m_nPhysicalFlags;
    m_nPhysicalFlagsPacked =
        static_cast<uint8>((phys.bInfiniteMass ? 0x01 : 0) |
                           (phys.bCoorsFrozenByScript ? 0x02 : 0) |
                           (phys.bNotDamagedByBullets ? 0x04 : 0) |
                           (phys.bNotDamagedByFlames ? 0x08 : 0) |
                           (phys.bNotDamagedByCollisions ? 0x10 : 0) |
                           (phys.bNotDamagedByMelee ? 0x20 : 0) |
                           (phys.bIgnoresExplosions ? 0x40 : 0));
}

// 0x57663C. Quirk TERAMATI: the saved ObjectCreatedBy (0x2E)
// and field28 are not read back; ObjectCreatedBy is forced
// to 2. Only the seven packed CPhysicalFlags bits are
// set/cleared, every other physical flag is preserved.
void CObjectSaveStructure::Extract(CObject* object) {
    m_compressedMatrix.DecompressIntoFullMatrix(*object->m_pMat);

    object->ObjectMessage = ObjectMessage;
    object->ObjectMessageAmount = ObjectMessageAmount;
    object->m_nEndOfLifeTime = m_nEndOfLifeTime;
    std::memcpy(&object->m_nFlags, &m_nEntityFlags,
                sizeof(m_nEntityFlags));
    const uint32 objectFlags = m_nObjectFlags;
    std::memcpy(&object->m_nObjectFlags, &objectFlags,
                sizeof(objectFlags));
    object->ObjectCreatedBy = 2;
    object->m_nCollisionDamageEffect = m_nCollisionDamageEffect;
    object->m_nStoredCollisionDamageEffect =
        m_nStoredCollisionDamageEffect;
    object->StreamedScriptBrainToLoad = StreamedScriptBrainToLoad;

    CPhysicalFlags& phys = object->m_nPhysicalFlags;
    phys.bInfiniteMass = (m_nPhysicalFlagsPacked & 0x01) != 0;
    phys.bCoorsFrozenByScript = (m_nPhysicalFlagsPacked & 0x02) != 0;
    phys.bNotDamagedByBullets = (m_nPhysicalFlagsPacked & 0x04) != 0;
    phys.bNotDamagedByFlames = (m_nPhysicalFlagsPacked & 0x08) != 0;
    phys.bNotDamagedByCollisions = (m_nPhysicalFlagsPacked & 0x10) != 0;
    phys.bNotDamagedByMelee = (m_nPhysicalFlagsPacked & 0x20) != 0;
    phys.bIgnoresExplosions = (m_nPhysicalFlagsPacked & 0x40) != 0;
}
