// CEvent bodies — see Event.h. Addresses are the locked arm64
// build (SHA-256 12527bfd...c6af11); status reversed, not verified.

#include "Event.h"

#include "../Core/Pools.h"  // CPools::ms_pEventPool, CEventPool
#include "../Core/Vector.h" // CVector

#include <cmath>
#include <cstdint>

// 0x441304
CEvent::CEvent() : m_iAccumulatedTime(0), m_bIsPersistent(false) {}

// D1/D2 0x44C380 (empty); D0 0x441320 is the pure-virtual
// deleting-destructor trap the compiler emits for this.
CEvent::~CEvent() = default;

// 0x441324 — inlined CPool::New on ms_pEventPool. Scan forward
// from m_nFreeIndex for a flag byte with bit 7 set (free),
// wrapping once; a second wrap returns nullptr. Taking a slot
// clears bit 7 and bumps the low-7-bit generation. The size
// argument is ignored (quirk TERAMATI).
void* CEvent::operator new(std::size_t /*size*/) noexcept {
    CEventPool* pool = CPools::ms_pEventPool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        pool->m_nFreeIndex = index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        const int8 flag = static_cast<int8>(pool->m_aFlags[index]);
        if (flag < 0) { // bit 7 set: free slot
            pool->m_aFlags[index] = static_cast<uint8>(flag & 0x7F);
            const int32 freeIndex = pool->m_nFreeIndex;
            const uint8 taken = pool->m_aFlags[freeIndex];
            pool->m_aFlags[freeIndex] = static_cast<uint8>(
                (taken & 0x80) | ((taken + 1) & 0x7F));
            return reinterpret_cast<char*>(pool->m_aStorage) +
                   freeIndex * 0x58;
        }
    }
}

// 0x4413A8 — inlined CPool::Delete. No null/bounds check
// (quirk TERAMATI): the index is (ptr - storage) / 0x58.
void CEvent::operator delete(void* ptr) {
    CEventPool* pool = CPools::ms_pEventPool;
    const int32 index = static_cast<int32>(
        (reinterpret_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->m_aStorage)) /
        0x58);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

// 0x44C700
bool CEvent::AffectsPed(CPed* /*ped*/) const { return true; }

// 0x44C540
bool CEvent::AffectsPedGroup(CPedGroup* /*group*/) const {
    return true;
}

// 0x3C119C
bool CEvent::IsCriminalEvent() const { return false; }

// 0x3C11A4
void CEvent::ReportCriminalEvent(CPed* /*ped*/) const {}

// 0x44C550
bool CEvent::HasEditableResponse() const { return false; }

// 0x424794
CEntity* CEvent::GetSourceEntity() const { return nullptr; }

// 0x44C384 — >=, so equal priority takes priority (quirk).
bool CEvent::TakesPriorityOver(const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}

// 0x3C11B8
float CEvent::GetLocalSoundLevel() const { return 0.0f; }

// 0x3C11C0
bool CEvent::DoInformVehicleOccupants(CPed* /*ped*/) const {
    return false;
}

// 0x4413F8 — ped argument unused (quirk TERAMATI).
bool CEvent::IsValid(CPed* /*ped*/) const {
    if (m_bIsPersistent)
        return true;
    return m_iAccumulatedTime <= GetLifeTime();
}

// 0x44C548
bool CEvent::CanBeInterruptedBySameEvent() const { return false; }

// 0x441438
float CEvent::GetSoundLevel(const CEntity* entity,
                            const CVector& pos) const {
    // TERAMATI 0x441438: cmp source,entity; b.ne -> 0.  A non-null
    // entity that is NOT the source hears nothing; the source
    // itself (and a null entity) falls through to the distance.
    if (entity && GetSourceEntity() != entity)
        return 0.0f;
    if (GetLocalSoundLevel() == 0.0f)
        return 0.0f;

    float dist;
    if (GetEventType() == 62) {
        // Position stored at this+0x28 in the derived event,
        // past the 0x10 base (quirk TERAMATI).
        const CVector& eventPos = *reinterpret_cast<const CVector*>(
            reinterpret_cast<const char*>(this) + 0x28);
        const float dx = pos.x - eventPos.x;
        const float dy = pos.y - eventPos.y;
        const float dz = pos.z - eventPos.z;
        dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    } else if (const CEntity* source = GetSourceEntity()) {
        // CPlaceable layout (TERAMATI, Core/Placeable.h):
        // m_pMat at +0x18 with translation at matrix+0x30, else
        // m_transform.m_translate at +0x08. Read by raw offset
        // so this TU does not pull in Entity.h.
        const char* base = reinterpret_cast<const char*>(source);
        const char* matrix =
            *reinterpret_cast<const char* const*>(base + 0x18);
        const CVector& sourcePos = *reinterpret_cast<const CVector*>(
            matrix ? matrix + 0x30 : base + 0x08);
        const float dx = pos.x - sourcePos.x;
        const float dy = pos.y - sourcePos.y;
        const float dz = pos.z - sourcePos.z;
        dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    } else {
        // TERAMATI: no-source constant at 0x7338EC is 1000.0f, so
        // local 42 gives 42-60-10=-28 (r4 orig), not the clamp.
        dist = 1000.0f;
    }
    dist = std::fmax(dist, 1.0f); // fmaxnm: NaN dist yields 1.0f

    // GetLocalSoundLevel is called a second time (quirk).
    return GetLocalSoundLevel() - 10.0f * std::log10(dist * dist) +
           dist / -100.0f;
}

// 0x44158C
float CEvent::CalcSoundLevelIncrement(float soundLevel,
                                      float increment) {
    if (increment == 0.0f)
        return 0.0f;
    if (soundLevel == 0.0f)
        return increment;
    const float base = std::pow(10.0f, soundLevel * 0.1f);
    const float added = std::pow(10.0f, increment * 0.1f);
    return 10.0f * std::log10((base + added) / base);
}
