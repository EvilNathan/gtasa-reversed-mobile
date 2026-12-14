// CPhoneInfo reimplementation from the arm64 disassembly of the
// locked target build (0x3E372C..0x3E4114). Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Quirks are kept and noted inline.
//
// Externals are asm-labelled declarations carrying the original
// mangled name, so placeholder classes in other repo headers
// cannot collide. Entity/ped/pad/assoc fields are reached by raw
// offset (TERAMATI in the disassembly; ped offsets also match
// Peds/Ped.h).

#include "PhoneInfo.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

class CPed;

// File statics of phones.cpp (TERAMATI symbols 0x990AE0..0x990AF8;
// _ZL mangling kept via asm labels, same practice as Core/Cam.cpp).
uint32 PhoneEnableControlsTimer asm("_ZL24PhoneEnableControlsTimer");
bool bDisplayingPhoneMessage asm("_ZL23bDisplayingPhoneMessage");
CPhone* pPhoneDisplayingMessages asm("_ZL24pPhoneDisplayingMessages");
bool bPickingUpPhone asm("_ZL15bPickingUpPhone");
CPed* pCallBackPed asm("_ZL12pCallBackPed");

// ---- external variables ----
EXTV(void*, ext_BuildingPool, "_ZN6CPools16ms_pBuildingPoolE");
EXTV(uint16, ext_MI_PHONEBOOTH1, "MI_PHONEBOOTH1");
EXTV(CPhoneInfo, ext_gPhoneInfo, "gPhoneInfo");
EXTV(uint8, ext_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
EXTV(char, ext_Players[], "_ZN6CWorld7PlayersE"); // CPlayerInfo[2], 0x1D8
EXTV(uint32, ext_TimeInMilliseconds,
     "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(uint32, ext_FrameCounter, "_ZN6CTimer14m_FrameCounterE");
EXTV(char, ext_TheCamera[], "TheCamera");

// ---- external functions ----
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(void*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool));
EXT(void, ext_MakePlayerSafe, "_ZN11CPlayerInfo14MakePlayerSafeEbf",
    (void*, bool, float));
EXT(void, ext_SetWideScreenOff, "_ZN7CCamera16SetWideScreenOffEv",
    (void*));
EXT(void, ext_SetWideScreenOn, "_ZN7CCamera15SetWideScreenOnEv",
    (void*));
EXT(void*, ext_RpAnimBlendClumpGetAssociation,
    "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj", (void*, uint32));
EXT(void*, ext_BlendAnimation,
    "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
    "11AnimationIdf",
    (void*, int32, int32, float));
EXT(void, ext_SetFinishCallback,
    "_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_",
    (void*, void*, void*));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(void, ext_SetPedState, "_ZN4CPed11SetPedStateE9ePedState",
    (void*, int32));
EXT(bool, ext_IsPedInControl, "_ZN4CPed14IsPedInControlEv", (void*));
EXT(void, ext_AllocateMatrix, "_ZN10CPlaceable14AllocateMatrixEv",
    (void*));
EXT(void, ext_TransformUpdateMatrix,
    "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
    (const void*, void*));
EXT(float, ext_GetATanOfXY, "_ZN8CGeneral11GetATanOfXYEff",
    (float, float));
EXT(void, ext_SetRotateZOnly, "_ZN7CMatrix14SetRotateZOnlyEf",
    (void*, float));
EXT(void, ext_MatrixUpdateRwMatrix,
    "_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
    (const void*, void*));
EXT(void, ext_TransformUpdateRwMatrix,
    "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
    (const void*, void*));
EXT(void, ext_UpdateRwFrame, "_ZN7CEntity13UpdateRwFrameEv", (void*));
EXT(void, ext_PhonePickUpCB, "_Z13PhonePickUpCBP21CAnimBlendAssociationPv",
    (void*, void*));
EXT(void, ext_PhonePutDownCB,
    "_Z14PhonePutDownCBP21CAnimBlendAssociationPv", (void*, void*));

namespace {

// Raw field access by byte offset.
template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<std::uintptr_t>(base) + offset);
}

// CPlaceable/CEntity offsets (TERAMATI).
constexpr std::size_t kTransform = 0x08;   // CSimpleTransform, pos first
constexpr std::size_t kMatrix = 0x18;      // CMatrix*
constexpr std::size_t kRwObject = 0x20;    // RwObject*
constexpr std::size_t kRandomSeed = 0x30;  // uint16 (INFERENSI name)
constexpr std::size_t kModelIndex = 0x32;  // int16
// CPed offsets (TERAMATI, cf. Peds/Ped.h).
constexpr std::size_t kPedClump = 0x20;    // RpClump*
constexpr std::size_t kPedState = 0x54C;   // ePedState
constexpr std::size_t kPedHeading = 0x6C4; // float, +4 aiming heading
// CAnimBlendAssociation / CPad offsets (TERAMATI).
constexpr std::size_t kAssocBlend = 0x30;  // float
constexpr std::size_t kAssocFlags = 0x46;  // uint16
constexpr std::size_t kPadFlags = 0x110;   // uint16

// GetPosition() as inlined in the original: matrix translation
// (matrix+0x30) when a matrix exists, else the simple transform.
float* PositionOf(const void* placeable) {
    void* matrix = At<void*>(placeable, kMatrix);
    return matrix ? &At<float>(matrix, 0x30)
                  : &At<float>(placeable, kTransform);
}

// The original inlines this ensure twice around the pickup dot
// product; one ensure is observably the same (the second check
// re-reads the matrix the first one allocated).
void* EnsureMatrix(void* entity) {
    if (!At<void*>(entity, kMatrix)) {
        ext_AllocateMatrix(entity);
        ext_TransformUpdateMatrix(
            static_cast<char*>(entity) + kTransform,
            At<void*>(entity, kMatrix));
    }
    return At<void*>(entity, kMatrix);
}

// Push the entity matrix/transform into its Rw frame, then
// UpdateRwFrame. Shared by both ringing branches (TERAMATI).
void UpdateEntityRw(void* entity) {
    if (void* rwObject = At<void*>(entity, kRwObject)) {
        void* rwMatrix = At<void*>(rwObject, 0x08);
        void* dst = static_cast<char*>(rwMatrix) + 0x20;
        if (void* matrix = At<void*>(entity, kMatrix))
            ext_MatrixUpdateRwMatrix(matrix, dst);
        else
            ext_TransformUpdateRwMatrix(
                static_cast<char*>(entity) + kTransform, dst);
    }
    ext_UpdateRwFrame(entity);
}

// Ringing pulse scale: 1.0, occasionally 1 + (rand&0x3FF)/16000.
// The gate is the original's exact arithmetic on the millisecond
// timer (TERAMATI 0x3E3C58..0x3E3C8C): bit 37 of
// (time>>3) * 0x22DCD13. Its source-level form is BELUM TERBUKTI.
float RingScale() {
    uint64 gate = static_cast<uint64>(ext_TimeInMilliseconds >> 3) *
                  0x22DCD13ULL;
    if ((gate >> 37) & 1)
        return 1.0f + static_cast<float>(std::rand() & 0x3FF) / 16000.0f;
    return 1.0f;
}

} // namespace

CPhoneInfo::CPhoneInfo() {}
CPhoneInfo::~CPhoneInfo() {}

void CPhoneInfo::Initialise() {
    bDisplayingPhoneMessage = false;
    pPhoneDisplayingMessages = nullptr;
    bPickingUpPhone = false;
    pCallBackPed = nullptr;
    nNumPhones = 0;
    nNumScriptPhones = 0;

    // CBuilding pool: objects / flags / count at 0x00/0x08/0x10,
    // element stride 0x60 (TERAMATI). Walked back to front, so
    // ms_aPhone ends up in reverse pool order. No 50-phone bound
    // check and messages/TimeStuffHappened/bNearBy are not
    // cleared (quirks kept).
    void* pool = ext_BuildingPool;
    int32 count = At<int32>(pool, 0x10);
    for (int32 i = count - 1; i >= 0; i--) {
        if (At<int8*>(pool, 0x08)[i] < 0)
            continue;
        char* entity = At<char*>(pool, 0x00) + i * 0x60;
        if (!entity)
            continue;
        if (At<int16>(entity, kModelIndex) !=
            static_cast<int16>(ext_MI_PHONEBOOTH1))
            continue;
        CPhone& phone = ms_aPhone[nNumPhones];
        phone.nState = VACANT;
        float* pos = PositionOf(entity);
        phone.vecPosition.z = pos[2];
        phone.vecPosition.x = pos[0];
        phone.vecPosition.y = pos[1];
        phone.pEntity = reinterpret_cast<CEntity*>(entity);
        nNumPhones++;
    }
}

void CPhoneInfo::Shutdown() {
    nNumPhones = 0;
    nNumScriptPhones = 0;
}

int32 CPhoneInfo::FindNearestFreePhone(CVector* pos) {
    // Quirk (TERAMATI): the free check reads the global
    // gPhoneInfo's states, not this->, while positions come from
    // this->. Distance is 2D (z ignored), strict < 60.0.
    int32 best = -1;
    float bestDist = 60.0f;
    for (int32 i = 0; i < nNumPhones; i++) {
        if (ext_gPhoneInfo.ms_aPhone[i].nState != VACANT)
            continue;
        float dx = ms_aPhone[i].vecPosition.x - pos->x;
        float dy = ms_aPhone[i].vecPosition.y - pos->y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

bool CPhoneInfo::PhoneAtThisPosition(CVector pos) {
    // Exact float equality on x/y only; z ignored (TERAMATI).
    for (int32 i = 0; i < nNumPhones; i++) {
        if (ms_aPhone[i].vecPosition.x == pos.x &&
            ms_aPhone[i].vecPosition.y == pos.y)
            return true;
    }
    return false;
}

int32 CPhoneInfo::GrabPhone(float x, float y) {
    // Nearest phone at index >= nNumScriptPhones within 100.0
    // (2D), swapped into the script slot. The swap copies only
    // 0x4D of the 0x50 bytes, so only the 3 tail pad bytes
    // stay put (bNearBy at 0x4C does swap), and
    // the found phone's state is set to SCRIPT_DISABLED before
    // the swap (so the script slot ends up disabled). When none
    // is in range best stays -1 and the original swaps with
    // ms_aPhone[-1] anyway (quirk kept, TERAMATI 0x3E3FBC).
    int32 best = -1;
    float bestDist = 100.0f;
    for (int32 i = nNumScriptPhones; i < nNumPhones; i++) {
        float dx = ms_aPhone[i].vecPosition.x - x;
        float dy = ms_aPhone[i].vecPosition.y - y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    CPhone& scriptPhone = ms_aPhone[nNumScriptPhones];
    CPhone& found = ms_aPhone[best];
    found.nState = SCRIPT_DISABLED;
    char tmp[0x4D];
    std::memcpy(tmp, static_cast<const void*>(&scriptPhone), 0x4D);
    std::memcpy(static_cast<void*>(&scriptPhone),
                static_cast<const void*>(&found), 0x4D);
    std::memcpy(static_cast<void*>(&found), tmp, 0x4D);
    return nNumScriptPhones++;
}

void CPhoneInfo::SetPhoneMessage_Repeatedly(int32 phone, GxtChar* msg1,
                                            GxtChar* msg2, GxtChar* msg3,
                                            GxtChar* msg4, GxtChar* msg5,
                                            GxtChar* msg6) {
    // A null first message only disables the phone; the stored
    // messages are left untouched (TERAMATI).
    if (msg1) {
        ms_aPhone[phone].apMessages[0] = msg1;
        ms_aPhone[phone].apMessages[1] = msg2;
        ms_aPhone[phone].apMessages[2] = msg3;
        ms_aPhone[phone].apMessages[3] = msg4;
        ms_aPhone[phone].apMessages[4] = msg5;
        ms_aPhone[phone].apMessages[5] = msg6;
        ms_aPhone[phone].nState = SCRIPT_RINGING_MESSAGEREPEATEDLY;
    } else {
        ms_aPhone[phone].nState = SCRIPT_DISABLED;
    }
}

void CPhoneInfo::SetPhoneMessage_JustOnce(int32 phone, GxtChar* msg1,
                                          GxtChar* msg2, GxtChar* msg3,
                                          GxtChar* msg4, GxtChar* msg5,
                                          GxtChar* msg6) {
    if (msg1) {
        ms_aPhone[phone].apMessages[0] = msg1;
        ms_aPhone[phone].apMessages[1] = msg2;
        ms_aPhone[phone].apMessages[2] = msg3;
        ms_aPhone[phone].apMessages[3] = msg4;
        ms_aPhone[phone].apMessages[4] = msg5;
        ms_aPhone[phone].apMessages[5] = msg6;
        ms_aPhone[phone].nState = SCRIPT_RINGING_MESSAGEONCE;
    } else {
        ms_aPhone[phone].nState = SCRIPT_DISABLED;
    }
}

bool CPhoneInfo::HasMessageBeenDisplayed(int32 phone) {
    if (bDisplayingPhoneMessage)
        return false;
    ePhoneState state = ms_aPhone[phone].nState;
    return state == SCRIPT_RINGING_MESSAGEREPEATEDLY_ALREADY ||
           state == SCRIPT_QUIET_MESSAGEONCE ||
           state == SCRIPT_QUIET_MESSAGEREPEATEDLY;
}

bool CPhoneInfo::IsMessageBeingDisplayed(int32 phone) {
    return pPhoneDisplayingMessages == &ms_aPhone[phone];
}

void CPhoneInfo::Update() {
    void* ped = ext_FindPlayerPed(-1);
    char* playerInfo =
        ext_Players + ext_PlayerInFocus * 0x1D8; // CPlayerInfo stride

    // Message finished displaying: hand control back.
    if (bDisplayingPhoneMessage &&
        ext_TimeInMilliseconds > PhoneEnableControlsTimer) {
        ext_MakePlayerSafe(playerInfo, false, 10000.0f);
        ext_SetWideScreenOff(ext_TheCamera);
        bDisplayingPhoneMessage = false;
        pPhoneDisplayingMessages = nullptr;
        void* assoc = ext_RpAnimBlendClumpGetAssociation(
            At<void*>(ped, kPedClump), 0x93);
        if (assoc && At<float>(assoc, kAssocBlend) > 0.5f) {
            void* putDown = ext_BlendAnimation(
                At<void*>(ped, kPedClump), 0, 0x92, 8.0f);
            At<uint16>(putDown, kAssocFlags) &=
                static_cast<uint16>(~4);
            ext_SetFinishCallback(
                putDown, reinterpret_cast<void*>(&ext_PhonePutDownCB),
                ped);
        } else {
            void* pad = ext_GetPad(0);
            At<uint16>(pad, kPadFlags) &= static_cast<uint16>(~0x40);
            if (At<int32>(ped, kPedState) == 0x13)
                ext_SetPedState(ped, 1);
        }
    }

    // Player position: from the vehicle when in one. The
    // original calls FindPlayerVehicle three times here
    // (TERAMATI 0x3E39FC/0x3E3A0C/0x3E3A30); kept.
    bool inVehicle = false;
    float playerX, playerY;
    if (ext_FindPlayerVehicle(-1, false)) {
        playerX = PositionOf(ext_FindPlayerVehicle(-1, false))[0];
        playerY = PositionOf(ext_FindPlayerVehicle(-1, false))[1];
        inVehicle = true;
    } else {
        playerX = PositionOf(ped)[0];
        playerY = PositionOf(ped)[1];
    }

    for (int32 i = 0; i < nNumScriptPhones; i++) {
        CPhone& phone = ms_aPhone[i];
        if (!phone.bNearBy) {
            // Staggered proximity check against the camera:
            // only when (frame + entity seed) % 16 == 0, and
            // within 80 units (6400 squared, 2D).
            void* entity = phone.pEntity;
            if (((ext_FrameCounter + At<uint16>(entity, kRandomSeed)) &
                 0xF) == 0) {
                float* cam = PositionOf(ext_TheCamera);
                float dx = cam[0] - phone.vecPosition.x;
                float dy = cam[1] - phone.vecPosition.y;
                if (dx * dx + dy * dy < 6400.0f)
                    phone.bNearBy = true;
            }
            continue;
        }

        if (phone.nState >= SCRIPT_RINGING_MESSAGEONCE &&
            phone.nState <= SCRIPT_RINGING_MESSAGEREPEATEDLY_ALREADY) {
            // Ringing with a message: pulse the booth scale
            // (matrix+0x28), unless a pickup is in progress.
            float scale = bPickingUpPhone ? 1.0f : RingScale();
            void* entity = phone.pEntity;
            void* matrix = EnsureMatrix(entity);
            At<float>(matrix, 0x28) = scale;
            UpdateEntityRw(entity);

            // Player standing at the booth facing it: pick up.
            if (!inVehicle && !bPickingUpPhone &&
                ext_IsPedInControl(ped)) {
                float dx = playerX - phone.vecPosition.x;
                float dy = playerY - phone.vecPosition.y;
                if (std::fabs(dx) < 1.0f && std::fabs(dy) < 1.0f) {
                    // Dot of (player-phone) with the booth
                    // matrix up vector (matrix+0x10/+0x14),
                    // normalised; pickup needs it < -0.85.
                    float dot = dx * At<float>(matrix, 0x10) +
                                dy * At<float>(matrix, 0x14);
                    float len = std::sqrt(dx * dx + dy * dy);
                    if (dot / len < -0.85f) {
                        float* entityPos = PositionOf(entity);
                        float heading =
                            ext_GetATanOfXY(playerX - entityPos[0],
                                            playerY - entityPos[1]) +
                            1.5707964f; // pi/2
                        if (heading > 6.2831855f) // 2pi
                            heading += -6.2831855f;
                        At<float>(ped, kPedHeading) = heading;
                        At<float>(ped, kPedHeading + 4) = heading;
                        if (void* pedMatrix = At<void*>(ped, kMatrix))
                            ext_SetRotateZOnly(pedMatrix, heading);
                        else
                            At<float>(ped, kTransform + 0xC) = heading;
                        ext_SetPedState(ped, 0x13);
                        void* pad = ext_GetPad(0);
                        At<uint16>(pad, kPadFlags) |= 0x40;
                        ext_SetWideScreenOn(ext_TheCamera);
                        ext_MakePlayerSafe(playerInfo, true, 10000.0f);
                        void* pickUp = ext_BlendAnimation(
                            At<void*>(ped, kPedClump), 0, 0x91, 4.0f);
                        ext_SetFinishCallback(
                            pickUp,
                            reinterpret_cast<void*>(&ext_PhonePickUpCB),
                            &phone);
                        pCallBackPed = static_cast<CPed*>(ped);
                        bPickingUpPhone = true;
                    }
                }
            }
        } else if (phone.nState == SCRIPT_QUIET_MESSAGEREPEATEDLY) {
            // Quiet repeatedly: ring again after 60001 ms
            // (TERAMATI constant 0xEA61).
            if (ext_TimeInMilliseconds - phone.TimeStuffHappened >=
                60001u)
                phone.nState = SCRIPT_RINGING_MESSAGEREPEATEDLY_ALREADY;
        } else if (phone.nState == SCRIPT_RINGING_NOMESSAGE) {
            // Ringing without a message: pulse only, and unlike
            // the message branch bPickingUpPhone does not
            // suppress the random scale (TERAMATI).
            void* entity = phone.pEntity;
            void* matrix = EnsureMatrix(entity);
            At<float>(matrix, 0x28) = RingScale();
            UpdateEntityRw(entity);
        }

        // Nearby phones clear bNearBy beyond 100 units from the
        // camera (10000 squared, 2D); the not-nearby branch
        // above skips this tail (TERAMATI).
        float* cam = PositionOf(ext_TheCamera);
        float dx = cam[0] - phone.vecPosition.x;
        float dy = cam[1] - phone.vecPosition.y;
        if (dx * dx + dy * dy > 10000.0f)
            phone.bNearBy = false;
    }
}
