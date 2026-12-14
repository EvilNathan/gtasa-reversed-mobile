// CAEPoliceScannerAudioEntity — see AEPoliceScannerAudioEntity.h
// for layout, provenance and integration conflicts.
// Reimplemented from the arm64 disassembly of the locked target
// build; address of each function is noted at its definition.
// Status: reversed, NOT yet verified on device.
//
// Quirks kept (TERAMATI): Reset runs FinishedPlayingScanner
// Dialogue twice when playback was active; StopScanner(0) /
// DisableScanner(a, 0) leave s_bStoppingScanner set;
// FinishedPlayingScannerDialogue does not clear s_pSound,
// s_nSectionPlaying or the playback times; StaticInitialise
// touches only six statics; AddAudioEvent computes the whole
// dialogue (random, zone, player) before checking whether the
// scanner is busy/disabled; PlayLoadedDialogue destroys a
// mostly-uninitialised local CAESound on the no-play paths;
// slot-state formulas differ per entry point (PrepSlots 0/1,
// PlayPoliceScannerDialogue 1/2, AddAudioEvent mixed).

#include "AEPoliceScannerAudioEntity.h"

#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds
#include "../Core/Zones.h" // CZone, CTheZones (reversed)

#include <cstring>

namespace {

// Raw-offset field access for classes whose headers conflict
// with this TU or are not reversed yet (offsets TERAMATI;
// names from the reversed Ped/Vehicle/Camera headers where
// noted, otherwise BELUM TERBUKTI).
template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// File-local lookup tables of the original TU (TERAMATI bytes
// at 0x74A8DC..0x74B2C0; sizes from the indexing gates in
// AddAudioEvent). Area names are 8-byte NUL-padded labels
// compared against CZone::TextLabel as uint64.
const int16 gnCrimeInstructions[3] = {
    0, 5, 8,
};
const int16 gnCrimeNumberLookup[23] = {
    -1, -1, 0, 7, 5, 8, 2, 1, 1, 1, 0, 8,
    10, 3, 8, 3, 10, 4, 5, 8, 9, 6, 6,
};
const char gszCrimeAreaNameLookup[194][8] = {
    "ALDEA", "ANGPI", "ARCO", "CUNTC", "BACKO", "BATTP",
    "SUNNN", "SUNMA", "BYTUN", "BEACO", "BFLD", "BFC",
    "BINT", "BLUAC", "BLUEB", "BONE", "CALI", "CALT",
    "CALT", "CITYS", "LOT", "COM", "CONF", "CRANB",
    "DILLI", "DOH", "SFDWT", "LDT", "ELS", "EBE",
    "EASB", "SFAIR", "EBAY", "ETUNN", "ELCA", "ELCO",
    "ELQUE", "ESPE", "ESPN", "HAUL", "FALLO", "FERN",
    "FINA", "FISH", "FLINTC", "FLINTI", "FLINTR", "FLINW",
    "CARSO", "SILLY", "FRED", "GAN", "GANTB", "GARC",
    "GARV", "GLN", "GGC", "PALMS", "HBARNS", "HANKY",
    "HGP", "HASH", "TOPFA", "QUARY", "IWD", "JTE",
    "JTN", "JTS", "JTW", "JUNIHI", "JUNIHO", "KACC",
    "KINC", "THEA", "BARRA", "BRUJA", "PAYAS", "LDM",
    "LEAFY", "PROBE", "LDS", "LINDEN", "LMEX", "CHC",
    "LFL", "LSINL", "LAIR", "???", "VAIR", "LVA",
    "MAR", "MKT", "MARKST", "MART", "HILLP", "MONT",
    "MONINT", "MTCHI", "MUL", "MULINT", "NROCK", "LDOC",
    "OCEAF", "OCTAN", "OVS", "OPEN", "BAYV", "PALO",
    "PARA", "PILG", "PINT", "PLS", "PRP", "????",
    "RIE", "RED", "REDE", "REDW", "TOM", "RIH",
    "ROCE", "RSE", "RSW", "ROD", "ROY", "SASO",
    "SANB", "CIVI", "SMB", "CREEK", "SHERR", "SRY",
    "SPIN", "STAR", "SUN", "SUN", "BIGE", "CAM",
    "RING", "ISLE", "FARM", "DRAG", "HIGH", "MAKO",
    "PANOP", "PINK", "PIRA", "DAM", "VISA", "ROBAD",
    "UNITY", "VALLE", "BLUF", "MEAD", "VERO", "VIN",
    "WHET", "WWE", "LIND", "YBELL", "YELLOW", "VE",
    "LA", "SF", "SAN_AND", "JEF", "PER1", "YBELL1",
    "YBELL2", "STRIP", "WESTP", "CUNTC1", "CUNTC2", "CUNTC3",
    "KINC1", "KINC2", "GARV1", "GARV2", "MONT1", "MTCHI1",
    "MTCHI2", "MTCHI3", "MTCHI4", "SHACA", "REST", "SANB2",
    "SFBAG1", "SFBAG2", "SFBAG3", "LVBAG", "LBAG1", "LBAG2",
    "LBAG3", "CONST1",
};
const int16 gnCrimeAreaSoundLookup[194] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
    36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,
    60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
    72, 73, 74, 75, 76, 77, 79, 80, 81, 82, 83, 84,
    85, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97,
    98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109,
    110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121,
    122, 123, 124, 125, 126, 127, 129, 130, 131, 132, 133, 134,
    135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146,
    147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158,
    159, 160, 161, 162, 163, 78, 86, 128, -1, -1, 86, 162,
    162, 78, -1, 3, 3, 3, 72, 72, 54, 54, 97, 99,
    99, 99, 99, -1, -1, 129, 31, 31, 31, 90, 88, 88,
    88, 78,
};
const uint8 gbCrimeAreaWithDirectionsLookup[194] = {
    1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0,
    1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1,
    0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0,
    0, 1, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1,
    1, 0, 0, 1, 0, 0, 1, 1, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0,
    0, 0,
};
const int16 gnPlayerVehicleTypeLookup[46] = {
    34, 0, 47, 44, 49, -1, 56, 17, 20, 30, 31, 57,
    2, 25, 52, 36, 27, 7, 39, 6, 11, 51, 14, 24,
    56, 32, 55, 22, 37, 33, 40, 15, 8, 18, 53, 12,
    23, 29, 38, 54, 26, 5, 43, 41, 10, 1,
};
const int16 gnPlayerVehicleColourLookup[127] = {
    0, 14, 1, 12, 1, 6, -1, 1, 1, 10, 1, 9,
    1, 9, 10, 9, 8, 12, 12, 10, 1, 12, 12, 9,
    9, 6, 9, 9, 1, 9, 6, 12, 1, 9, 10, 9,
    6, 8, 10, 1, 6, 6, 12, 12, 12, 12, 10, 8,
    10, 9, 9, 8, 8, 1, 1, 6, 1, 10, 12, 1,
    10, 10, 12, 9, 9, 10, 6, 1, 10, 10, 12, 1,
    9, 10, 12, 6, 9, 10, 12, 1, 12, 10, 12, 8,
    6, 12, 10, 1, 12, 10, 13, 1, 9, 10, 1, 1,
    13, 1, 1, 10, 1, 6, 10, 1, 10, 9, 1, 10,
    10, 9, 6, 9, 1, 6, 8, 12, 1, 12, 10, 6,
    10, 12, 9, 6, 12, 1, 11,
};

} // namespace

// --- Externals (original mangled names via asm labels) --------
// Globals whose owning headers conflict with this TU (see .h).
extern uint8 AudioEngine[] asm("AudioEngine");         // 0xBB65F8
extern uint8 AEAudioHardware[] asm("AEAudioHardware"); // 0xBA9640
extern uint8 AESoundManager[] asm("AESoundManager");   // 0xBAC900
extern uint8 TheCamera[] asm("TheCamera");             // 0xBBA8D0

void ReportFrontendAudioEvent(void* self, int32 event, float a,
                              float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff"); // 0x49AADC, reversed
int32 GetRandomNumberInRange(int32 min, int32 max)
    asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii"); // 0x46DBD0
void* FindPlayerWanted(int32 player) asm("_Z16FindPlayerWantedi");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* GetTaskSwim(const void* self)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv"); // reversed
void* GetTaskJetPack(const void* self)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv"); // reversed
int32 GetRemapIndex(void* self)
    asm("_ZN8CVehicle13GetRemapIndexEv"); // reversed
uint8 IsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv"); // reversed
void LoadSound(void* self, uint16 bank, uint16 sound, int16 slot)
    asm("_ZN16CAEAudioHardware9LoadSoundEtts"); // reversed
uint8 IsSoundLoaded(void* self, uint16 bank, uint16 sound,
                    int16 slot)
    asm("_ZN16CAEAudioHardware13IsSoundLoadedEtts"); // reversed
CAESound* RequestNewSound(void* self, CAESound* sound)
    asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound"); // 0x484A2C

namespace {

uint32 Now() { return CTimer::m_snTimeInMilliseconds; }
// CCamera::m_WideScreenOn (Camera.h, +0x43).
bool WideScreenOn() { return TheCamera[0x43] != 0; }

void StopCurrentSound() {
    if (CAEPoliceScannerAudioEntity::s_pSound) {
        CAEPoliceScannerAudioEntity::s_pSound->StopSoundAndForget();
        CAEPoliceScannerAudioEntity::s_pSound = nullptr;
    }
}

// Slot-state formulas (TERAMATI, differ per entry point).
int16 PrepState(const tScannerSlot& slot) {
    return (slot.BankID < 0 || slot.SoundID < 0) ? 1 : 0;
}
int16 PlayState(const tScannerSlot& slot) {
    if (slot.BankID < 0)
        return 1;
    return slot.SoundID < 0 ? 2 : 1;
}

} // namespace

// --- Static storage (original addresses in the header) --------
uint32 CAEPoliceScannerAudioEntity::s_NextNewScannerDialogueTime = 0;
uint8 CAEPoliceScannerAudioEntity::s_bScannerDisabled = 0;
int16 CAEPoliceScannerAudioEntity::s_nScannerPlaybackState = 0;
CAEPoliceScannerAudioEntity*
    CAEPoliceScannerAudioEntity::s_pPSControlling = nullptr;
tScannerSlot CAEPoliceScannerAudioEntity::s_ScannerSlotFirst[5] = {};
tScannerSlot CAEPoliceScannerAudioEntity::s_ScannerSlotSecond[5] = {};
int16 CAEPoliceScannerAudioEntity::s_SlotState[5] = {};
tScannerSlot* CAEPoliceScannerAudioEntity::s_pCurrentSlots = nullptr;
uint32 CAEPoliceScannerAudioEntity::s_nPlaybackStartTime = 0;
uint32 CAEPoliceScannerAudioEntity::s_nAbortPlaybackTime = 0;
int16 CAEPoliceScannerAudioEntity::s_nSectionPlaying = 0;
CAESound* CAEPoliceScannerAudioEntity::s_pSound = nullptr;
uint8 CAEPoliceScannerAudioEntity::s_bStoppingScanner = 0;
float CAEPoliceScannerAudioEntity::s_fVolumeOffset = 0.0f;

// 0x559548. Only these six statics are touched (quirk).
void CAEPoliceScannerAudioEntity::StaticInitialise() {
    s_NextNewScannerDialogueTime = 0;
    s_bScannerDisabled = 0;
    s_nScannerPlaybackState = 0;
    s_pPSControlling = nullptr;
    s_pCurrentSlots = nullptr;
    s_fVolumeOffset = 0.0f;
}

// 0x479DA4
void CAEPoliceScannerAudioEntity::FinishedPlayingScannerDialogue() {
    ReportFrontendAudioEvent(AudioEngine, 48, 0.0f, 1.0f);
    for (auto& slot : s_ScannerSlotFirst)
        slot = {-1, -1};
    for (auto& slot : s_ScannerSlotSecond)
        slot = {-1, -1};
    s_NextNewScannerDialogueTime = Now() + 10000;
    s_nScannerPlaybackState = 0;
    s_pPSControlling = nullptr;
    s_pCurrentSlots = nullptr;
    s_bStoppingScanner = 0;
    s_fVolumeOffset = 0.0f;
    for (auto& state : s_SlotState)
        state = 1;
}

// 0x4799C8 (D1/D2 alias). The base destructor then destroys
// ScratchSound, as in the original tail call to ~CAESound.
CAEPoliceScannerAudioEntity::~CAEPoliceScannerAudioEntity() {
    if (s_pPSControlling == this && s_nScannerPlaybackState != 0) {
        s_bStoppingScanner = 1;
        StopCurrentSound();
        FinishedPlayingScannerDialogue();
    }
}

// 0x479AFC
void CAEPoliceScannerAudioEntity::StopScanner(uint8 a) {
    if (s_nScannerPlaybackState == 0)
        return;
    s_bStoppingScanner = 1;
    if (a == 0)
        return;
    StopCurrentSound();
    FinishedPlayingScannerDialogue();
}

// 0x479C00. Finished runs twice when playback was active.
void CAEPoliceScannerAudioEntity::Reset() {
    if (s_nScannerPlaybackState != 0) {
        s_bStoppingScanner = 1;
        StopCurrentSound();
        FinishedPlayingScannerDialogue();
    }
    FinishedPlayingScannerDialogue();
}

// 0x47AFB8
void CAEPoliceScannerAudioEntity::DisableScanner(uint8 a, uint8 b) {
    s_bScannerDisabled = 1;
    if (a == 0 || s_nScannerPlaybackState == 0 || !s_pPSControlling)
        return;
    s_bStoppingScanner = 1;
    if (b == 0)
        return;
    StopCurrentSound();
    FinishedPlayingScannerDialogue();
}

// 0x47B0DC
void CAEPoliceScannerAudioEntity::EnableScanner() {
    s_bScannerDisabled = 0;
}

// 0x47AE34
uint8 CAEPoliceScannerAudioEntity::CanWePlayNewScannerDialogue() {
    if (s_nScannerPlaybackState != 0)
        return 0;
    if (Now() < s_NextNewScannerDialogueTime)
        return 0;
    if (WideScreenOn())
        return 0;
    return s_bScannerDisabled == 0 ? 1 : 0;
}

// 0x47AE98
void CAEPoliceScannerAudioEntity::PopulateScannerDialogueLists(
    tScannerSlot* first, tScannerSlot* second) {
    if (s_nScannerPlaybackState != 0)
        return;
    std::memcpy(s_ScannerSlotFirst, first, sizeof(s_ScannerSlotFirst));
    std::memcpy(s_ScannerSlotSecond, second,
                sizeof(s_ScannerSlotSecond));
}

// 0x47AF10. Instance function; `this` is unused (TERAMATI).
void CAEPoliceScannerAudioEntity::PrepSlots() {
    if (!s_pCurrentSlots)
        return;
    for (int32 i = 0; i < 5; ++i)
        s_SlotState[i] = PrepState(s_pCurrentSlots[i]);
}

// 0x47AD0C
void CAEPoliceScannerAudioEntity::LoadSlots() {
    if (!s_pCurrentSlots)
        return;
    bool allLoaded = true;
    for (int32 i = 0; i < 5; ++i) {
        const tScannerSlot& slot = s_pCurrentSlots[i];
        if (s_SlotState[i] == 2) {
            if (IsSoundLoaded(AEAudioHardware,
                              static_cast<uint16>(slot.BankID),
                              static_cast<uint16>(slot.SoundID),
                              static_cast<int16>(33 + i)) != 0)
                s_SlotState[i] = 3;
            else
                allLoaded = false;
        } else if (s_SlotState[i] == 0) {
            if (slot.BankID < 0 || slot.SoundID < 0) {
                s_SlotState[i] = 1;
            } else if ((IsVeryBusy() & 1) != 0) {
                allLoaded = false;
            } else {
                LoadSound(AEAudioHardware,
                          static_cast<uint16>(slot.BankID),
                          static_cast<uint16>(slot.SoundID),
                          static_cast<int16>(33 + i));
                s_SlotState[i] = 2;
                allLoaded = false;
            }
        }
    }
    if (allLoaded)
        s_nScannerPlaybackState = 4;
}

// 0x47A31C
void CAEPoliceScannerAudioEntity::PlayPoliceScannerDialogue(
    tScannerSlot* first, tScannerSlot* second) {
    if (s_nScannerPlaybackState != 0)
        return;
    if (WideScreenOn() || s_bScannerDisabled != 0)
        return;
    const uint32 now = Now();
    if (now < s_NextNewScannerDialogueTime)
        return;
    std::memcpy(s_ScannerSlotFirst, first, sizeof(s_ScannerSlotFirst));
    std::memcpy(s_ScannerSlotSecond, second,
                sizeof(s_ScannerSlotSecond));
    s_pPSControlling = this;
    s_pCurrentSlots = s_ScannerSlotFirst;
    s_nSectionPlaying = 0;
    s_nScannerPlaybackState = 2;
    s_nPlaybackStartTime = now + 2000;
    s_nAbortPlaybackTime = now + 5000;
    for (int32 i = 0; i < 5; ++i)
        s_SlotState[i] = PlayState(s_ScannerSlotFirst[i]);
}

// 0x47A618. The local CAESound is constructed (and destroyed)
// on every path; only m_pPhysicalEntity is zeroed up front, as
// in the original (quirk).
void CAEPoliceScannerAudioEntity::PlayLoadedDialogue() {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;

    int32 index = 0;
    for (int32 i = 0; i < 5; ++i) {
        if (s_SlotState[i] == 5) {
            index = i;
            break;
        }
        if (i == 4)
            index = 0;
    }
    for (; index < 5; ++index) {
        if (s_SlotState[index] != 3)
            continue;
        const float volume =
            s_fVolumeOffset +
            static_cast<float>(m_pAudioEventVolumes[164]);
        sound.Initialise(static_cast<int16>(33 + index),
                         s_pCurrentSlots[index].SoundID, this,
                         CVector(0.0f, 1.0f, 0.0f), volume, 1.0f,
                         1.0f, 1.0f, 0, 0, 0.0f, 0);
        sound.m_Environment = 0x107;
        sound.m_AudioEvent = 164;
        sound.m_ClientVariable = static_cast<float>(index);
        s_pSound = RequestNewSound(AESoundManager, &sound);
        if (s_pSound) {
            s_SlotState[index] = 5;
            s_nScannerPlaybackState = 7;
        }
        return;
    }

    ReportFrontendAudioEvent(AudioEngine, 49, s_fVolumeOffset, 1.0f);
    ReportFrontendAudioEvent(AudioEngine, 48, 0.0f, 1.0f);
    if (s_nSectionPlaying != 0) {
        FinishedPlayingScannerDialogue();
        return;
    }
    s_nSectionPlaying = 1;
    s_pCurrentSlots = s_ScannerSlotSecond;
    s_nPlaybackStartTime = 0;
    s_nAbortPlaybackTime = Now() + 5000;
    for (int32 i = 0; i < 5; ++i)
        s_SlotState[i] = PlayState(s_ScannerSlotSecond[i]);
    s_nScannerPlaybackState = 2;
}

// 0x47A490
void CAEPoliceScannerAudioEntity::UpdateParameters(
    CAESound* sound, int16 playPosition) {
    if (playPosition != -1) {
        if (s_bStoppingScanner != 0) {
            sound->m_EmittedVolume -= 6.0f;
            return;
        }
        if (sound->m_nLength < 1)
            return;
        if (playPosition <= sound->m_nLength - 40)
            return;
        if (static_cast<uint16>(sound->m_BankSlotID) == 0x25)
            return;
        sound->SetIndividualEnvironment(4, 0);
        s_pSound = nullptr;
        PlayLoadedDialogue();
        return;
    }
    s_pSound = nullptr;
    if (s_bStoppingScanner != 0) {
        if (s_nScannerPlaybackState != 0) {
            s_bStoppingScanner = 1;
            FinishedPlayingScannerDialogue();
        }
        return;
    }
    PlayLoadedDialogue();
}

// 0x47A974
void CAEPoliceScannerAudioEntity::Service() {
    if (WideScreenOn() && s_nScannerPlaybackState != 0)
        s_bStoppingScanner = 1;
    switch (s_nScannerPlaybackState) {
    case 5:
        if (s_bStoppingScanner != 0) {
            FinishedPlayingScannerDialogue();
            return;
        }
        if (Now() < s_nPlaybackStartTime)
            return;
        if (!s_pPSControlling)
            return;
        s_nScannerPlaybackState = 7;
        s_pPSControlling->PlayLoadedDialogue();
        return;
    case 4: {
        if (s_bStoppingScanner != 0) {
            FinishedPlayingScannerDialogue();
            return;
        }
        const uint32 now = Now();
        if (now < s_nPlaybackStartTime)
            return;
        s_fVolumeOffset =
            CAEVehicleAudioEntity::s_pPlayerAttachedForRadio ? 0.0f
                                                             : -8.0f;
        ReportFrontendAudioEvent(AudioEngine, 49, s_fVolumeOffset,
                                 1.0f);
        ReportFrontendAudioEvent(AudioEngine, 47,
                                 s_fVolumeOffset - 6.0f, 1.0f);
        s_nScannerPlaybackState = 5;
        s_nPlaybackStartTime = now + 300;
        return;
    }
    case 2:
        if (Now() > s_nAbortPlaybackTime) {
            FinishedPlayingScannerDialogue();
            return;
        }
        if (s_bStoppingScanner != 0) {
            FinishedPlayingScannerDialogue();
            return;
        }
        LoadSlots();
        return;
    default:
        return;
    }
}

// 0x479E68. The dialogue is fully computed before the
// busy/disabled gate at the end (quirk, TERAMATI).
void CAEPoliceScannerAudioEntity::AddAudioEvent(
    int32 event, eCrimeType crime, const CVector& position) {
    if (event != 164)
        return;
    if (static_cast<uint32>(crime - 2) > 20)
        return;
    const int32 instruction =
        gnCrimeInstructions[GetRandomNumberInRange(0, 2)];
    const int32 crimeNumber = gnCrimeNumberLookup[crime];
    CZone* zone =
        CTheZones::FindSmallestZoneForPosition(&position, 1);
    if (!zone)
        return;
    int32 areaIndex = -1;
    int32 areaSound = -1;
    for (int32 i = 0; i <= 193; ++i) {
        uint64 label;
        std::memcpy(&label, gszCrimeAreaNameLookup[i], sizeof(label));
        if (label != zone->TextLabel)
            continue;
        if (gnCrimeAreaSoundLookup[i] < 0)
            continue;
        areaIndex = i;
        areaSound = gnCrimeAreaSoundLookup[i];
        break;
    }
    if (areaIndex < 0)
        return;

    tScannerSlot first[5] = {{0x96, static_cast<int16>(instruction)},
                             {0x97, static_cast<int16>(crimeNumber)},
                             {-1, -1},
                             {-1, -1},
                             {0x93, static_cast<int16>(areaSound)}};
    if (gbCrimeAreaWithDirectionsLookup[areaIndex] != 0) {
        const float centerY =
            zone->y1 + (zone->y2 - zone->y1) * 0.5f;
        const float quarterY = (zone->y2 - zone->y1) * 0.25f;
        bool yDirection = true;
        if (position.y > centerY + quarterY) {
            first[2] = {0x95, 2};
        } else if (!(position.y >= centerY - quarterY)) {
            first[2] = {0x95, 3};
        } else {
            yDirection = false;
        }
        const float centerX =
            zone->x1 + (zone->x2 - zone->x1) * 0.5f;
        const float quarterX = (zone->x2 - zone->x1) * 0.25f;
        if (position.x > centerX + quarterX)
            first[3] = {0x95, 1};
        else if (!(position.x >= centerX - quarterX))
            first[3] = {0x95, 4};
        else if (yDirection)
            first[3] = {0x95, 0};
    }

    void* playerPed = nullptr;
    for (int32 player = 0; player < 2; ++player) {
        void* wanted = FindPlayerWanted(player);
        if (static_cast<uint8*>(wanted) + 0x308 ==
            reinterpret_cast<uint8*>(this))
            playerPed = FindPlayerPed(player);
    }

    tScannerSlot second[5] = {{-1, -1}, {-1, -1}, {-1, -1},
                              {-1, -1}, {-1, -1}};
    if (playerPed) {
        // CPed::m_nPedFlags byte at +0x585, bit 0: in vehicle
        // (INFERENSI name, TERAMATI offset/bit).
        if ((Field<uint8>(playerPed, 0x585) & 1) != 0) {
            void* vehicle = Field<void*>(playerPed, 0x708);
            const int32 type =
                vehicle ? Field<int8>(vehicle, 0x248) : -1;
            if (vehicle && static_cast<uint32>(type) <= 0x2D &&
                type != 5) {
                second[0] = {0x96, 7};
                const bool slowVehicle =
                    (type | 4) == 0x1D || type == 0x1E ||
                    type == 0x25 || type == 0x29 || type == 0x22;
                second[1] = {0x96,
                             static_cast<int16>(slowVehicle ? 3 : 1)};
                second[4] = {0x98, gnPlayerVehicleTypeLookup[type]};
                if (((0x373EFB5BBE7FULL >> type) & 1) != 0) {
                    if (GetRemapIndex(vehicle) != -1) {
                        second[3] = {0x94, 4};
                    } else {
                        const uint32 colour =
                            Field<uint8>(vehicle, 0x574);
                        if (colour != 6 && colour >= 1 &&
                            colour <= 126)
                            second[3] = {
                                0x94,
                                gnPlayerVehicleColourLookup[colour]};
                    }
                }
            }
        } else {
            void* intelligence = Field<void*>(playerPed, 0x538);
            if (GetTaskSwim(intelligence)) {
                second[0] = {0x96, 7};
                second[4] = {0x96, 2};
            } else if (GetTaskJetPack(intelligence)) {
                second[0] = {0x96, 7};
                second[4] = {0x96, 4};
            }
        }
    }

    if (s_nScannerPlaybackState != 0)
        return;
    const uint32 now = Now();
    if (now < s_NextNewScannerDialogueTime)
        return;
    if (WideScreenOn() || s_bScannerDisabled != 0)
        return;
    std::memcpy(s_ScannerSlotFirst, first, sizeof(first));
    std::memcpy(s_ScannerSlotSecond, second, sizeof(second));
    s_pPSControlling = this;
    s_pCurrentSlots = s_ScannerSlotFirst;
    s_nSectionPlaying = 0;
    s_nScannerPlaybackState = 2;
    s_nPlaybackStartTime = now + 2000;
    s_nAbortPlaybackTime = now + 5000;
    s_SlotState[0] = instruction < 0 ? 1 : 0;
    s_SlotState[1] = crimeNumber < 0 ? 1 : 0;
    s_SlotState[2] = PlayState(first[2]);
    s_SlotState[3] = PlayState(first[3]);
    s_SlotState[4] = areaSound < 0 ? 1 : 0;
}
