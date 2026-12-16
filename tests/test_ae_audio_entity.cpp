// Host tests for CAEAudioEntity (reversed, not verified).
// Weak stub for the symbol already reversed elsewhere in the
// repo comes first; no not-yet-reversed externals are needed.
#undef NDEBUG
#include "../source/game/Audio/AEAudioEntity.h"

#include <cstdint>
#include <cstdio>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %d: %s\n", __LINE__, #cond);              \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// --- Controllable stub state ---
static int g_soundDtorCount = 0;
static const CAESound* g_lastSoundDtor = nullptr;

// --- Weak stub: symbol already reversed elsewhere ---
// CAESound::~CAESound (Audio/AESound.cpp)
__attribute__((weak)) CAESound::~CAESound() {
    ++g_soundDtorCount;
    g_lastSoundDtor = this;
}

int main() {
    // Layout (also pinned by VALIDATE_* in the reused header).
    CHECK(sizeof(CAEAudioEntity) == 0x90);

    // Static starts null (BSS in the original), then round-trips.
    CHECK(CAEAudioEntity::m_pAudioEventVolumes == nullptr);
    static int8 volumes[4] = {-1, 0, 42, 100};
    CAEAudioEntity::m_pAudioEventVolumes = volumes;
    CHECK(CAEAudioEntity::m_pAudioEventVolumes[2] == 42);
    CAEAudioEntity::m_pAudioEventVolumes = nullptr;

    const CAESound* scratchAddr = nullptr;
    {
        CAEAudioEntity entity;
        scratchAddr = &entity.ScratchSound;
        CHECK(reinterpret_cast<const char*>(&entity.m_pGameEntity) -
                  reinterpret_cast<const char*>(&entity) ==
              0x08);
        CHECK(reinterpret_cast<const char*>(&entity.ScratchSound) -
                  reinterpret_cast<const char*>(&entity) ==
              0x10);

        // Sentinels the no-op UpdateParameters must not touch.
        entity.m_pGameEntity =
            reinterpret_cast<CEntity*>(static_cast<uintptr_t>(0x1234));
        entity.ScratchSound.m_BankSlotID = 7;
        entity.ScratchSound.m_SoundID = 9;
        entity.ScratchSound.m_EmittedVolume = -3.5f;

        // 0x46C204 is a bare ret: null sound, -1, anything.
        entity.UpdateParameters(nullptr, -1);
        entity.UpdateParameters(&entity.ScratchSound, 123);
        CAEAudioEntity* base = &entity;
        base->UpdateParameters(nullptr, 0); // virtual dispatch
        CHECK(entity.ScratchSound.m_BankSlotID == 7);
        CHECK(entity.ScratchSound.m_SoundID == 9);
        CHECK(entity.ScratchSound.m_EmittedVolume == -3.5f);
        CHECK(entity.m_pGameEntity ==
              reinterpret_cast<CEntity*>(static_cast<uintptr_t>(0x1234)));
        CHECK(g_soundDtorCount == 0);
    }
    // ~CAEAudioEntity destroys ScratchSound exactly once.
    CHECK(g_soundDtorCount == 1);
    CHECK(g_lastSoundDtor == scratchAddr);

    if (g_failures == 0)
        std::printf("test_ae_audio_entity: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
