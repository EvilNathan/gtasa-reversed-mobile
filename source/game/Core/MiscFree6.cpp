#include "MiscFree6.h"

#include <cmath>

// See header. Reversed, NOT verified.

extern char TheCamera[] asm("TheCamera"); // 0xBBA8D0

bool TaskIsFighting(int32 type) {
    const uint32 rel = static_cast<uint32>(type - 0x3FC);
    if (rel <= 9 && ((1u << rel) & 0x35Du) != 0)
        return true;
    return type == 0x44D || type == 0x5DE;
}

namespace {
RwObject* AtomicObjectCB(RwObject* object, void* data) {
    if ((reinterpret_cast<const uint8*>(object)[2] & 4) != 0)
        *static_cast<RwObject**>(data) = object;
    return object;
}
} // namespace

RwObject* GetBikeAtomicObjectCB(RwObject* object, void* data) {
    return AtomicObjectCB(object, data);
}

RwObject* GetBoatAtomicObjectCB(RwObject* object, void* data) {
    return AtomicObjectCB(object, data);
}

void CranesLoad(uint8*, uint32) {}

float FadeVectorLocation(CVector pos, float range) {
    const CPlaceable& camera =
        *reinterpret_cast<const CPlaceable*>(TheCamera);
    const float camX = camera.m_pMat != nullptr
                           ? camera.m_pMat->tx
                           : camera.m_transform.m_translate.x;
    const float camY = camera.m_pMat != nullptr
                           ? camera.m_pMat->ty
                           : camera.m_transform.m_translate.y;
    const float dx = camX - pos.x;
    const float dy = camY - pos.y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist >= range + 100.0f)
        return 1.0f;
    if (dist <= range)
        return 0.0f;
    return (dist - range) / 100.0f;
}

float GetDayNightBalance() {
    const float t =
        static_cast<float>(CClock::ms_nGameClockSeconds) / 60.0f +
        static_cast<float>(CClock::ms_nGameClockHours * 60 +
                           CClock::ms_nGameClockMinutes);
    if (t < 360.0f)
        return 1.0f;
    if (t < 420.0f)
        return (420.0f - t) / 60.0f;
    if (t < 1200.0f)
        return 0.0f;
    if (t < 1260.0f)
        return (1260.0f - t) / -60.0f + 1.0f;
    return 1.0f;
}
