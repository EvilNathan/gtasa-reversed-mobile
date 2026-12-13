// CVehicleRecording — Control/record.cpp in the original.
// Reimplemented from the arm64 disassembly at 0x3EA880..0x3EC8B4
// of the locked target build. Status: reversed, NOT yet verified
// on device. Quirks of the original are preserved and marked;
// in particular several lookups fall back to index 0 or run one
// past the 16 playback slots when nothing matches (TERAMATI).

#include "Record.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../Core/MemoryMgr.h" // CMemoryMgr::Malloc/Free (unmapped)
#include "../Core/Streaming.h" // CStreaming (reversed)
#include "../Core/Timer.h"     // CTimer (reversed)
#include "../Maths/Maths.h"    // CrossProduct (reversed), CMatrix
#include "../Vehicles/Vehicle.h" // CVehicle layout (reversed)

// --- External declarations (dedupe when integrating) ---
// CTrain (Vehicles/Train.h) cannot be included here: it pulls in
// Automobile.h, whose minimal CVehicleRecording redefines this
// class. Only the one method called below is declared; the
// mangled name matches _ZN6CTrain28FindPositionOnTrackFromCoorsEv.
class CTrain : public CVehicle {
public:
    void FindPositionOnTrackFromCoors(); // 0x6A3400, reversed
};
// 0x6A26DC, reversed (Vehicles/Train.cpp).
void MarkSurroundingEntitiesForCollisionWithTrain(CVector coors,
                                                  float radius,
                                                  CEntity* entity,
                                                  bool flag);
// CPhysical::RemoveAndAdd (0x4E08D0, reversed) is declared in
// Core/Physical.h, but Vehicle.h carries a stand-in CPhysical
// without it and the two headers cannot be included together.
void CPhysical_RemoveAndAdd(CPhysical* self)
    asm("_ZN9CPhysical12RemoveAndAddEv");
// operator+(CMatrix, CMatrix) at 0x5383C8 is unmapped in the
// ledger (Maths batch); declared here until it lands there.
CMatrix operator+(const CMatrix& a, const CMatrix& b);
// RenderWare stream/immediate-mode functions (wrapper-known).
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length);
bool RwStreamClose(RwStream* stream, void* data);
struct RxObjSpace3DVertex;
enum RwPrimitiveType : int32;
void* RwIm3DTransform(RxObjSpace3DVertex* vertices, uint32 count,
                      RwMatrixTag* matrix, uint32 flags);
void RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                  uint16* indices, int32 count);
void RwIm3DEnd();
// Shared temp render buffers (unmangled BSS globals; same
// declaration pattern as Core/WaterLevel.cpp).
extern RxObjSpace3DVertex TempVertexBuffer[] asm("TempVertexBuffer");
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList");

CVehicle* CVehicleRecording::pVehicleForPlayback[16];
uint8* CVehicleRecording::pPlaybackBuffer[16];
int32 CVehicleRecording::PlaybackIndex[16];
int32 CVehicleRecording::PlaybackBufferSize[16];
float CVehicleRecording::PlaybackRunningTime[16];
float CVehicleRecording::PlaybackSpeed[16];
bool CVehicleRecording::bPlaybackGoingOn[16];
bool CVehicleRecording::bPlaybackLooped[16];
bool CVehicleRecording::bPlaybackPaused[16];
bool CVehicleRecording::bUseCarAI[16];
uint8 CVehicleRecording::DisplayMode[16];
int32 CVehicleRecording::PlayBackStreamingIndex[16];
CVehicleRecordingStreaming CVehicleRecording::StreamingArray[475];
int32 CVehicleRecording::NumPlayBackFiles;

namespace {

// Streaming model id offset (TERAMATI at every call site).
constexpr int32 kStreamingModelBase = 0x649B;

CVehicleStateEachFrame* FrameAt(uint8* buffer, int32 offset) {
    return reinterpret_cast<CVehicleStateEachFrame*>(buffer + offset);
}

// First slot playing back this vehicle, or 16 when none. Some
// original callers check for 16, others index with it anyway
// (one past the arrays — quirk preserved at those call sites).
int32 FindPlaybackSlot(CVehicle* vehicle) {
    for (int32 i = 0; i < 16; ++i) {
        if (CVehicleRecording::bPlaybackGoingOn[i] &&
            CVehicleRecording::pVehicleForPlayback[i] == vehicle)
            return i;
    }
    return 16;
}

// Drop one use of a streaming entry; free it at zero uses.
void ReleaseStreaming(int32 index) {
    CVehicleRecordingStreaming& entry =
        CVehicleRecording::StreamingArray[index];
    entry.NumTimesUsed = static_cast<uint8>(entry.NumTimesUsed - 1);
    if (entry.NumTimesUsed == 0) {
        CMemoryMgr::Free(entry.pRecordingData);
        entry.pRecordingData = nullptr;
        CStreaming::RemoveModel(index + kStreamingModelBase);
    }
}

// Common tail of the stop paths: detach the vehicle, clear the
// slot, release the recording. (Store order differs slightly
// between the original copies; the observable result is this.)
void StopSlot(int32 i) {
    CVehicle* vehicle = CVehicleRecording::pVehicleForPlayback[i];
    if (vehicle) {
        vehicle->AutoPilot.RecordingNumber = -1;
        vehicle->m_nPhysicalFlags.bInfiniteMass = false;
    }
    CVehicleRecording::pVehicleForPlayback[i] = nullptr;
    CVehicleRecording::pPlaybackBuffer[i] = nullptr;
    CVehicleRecording::PlaybackBufferSize[i] = 0;
    CVehicleRecording::bPlaybackGoingOn[i] = false;
    ReleaseStreaming(CVehicleRecording::PlayBackStreamingIndex[i]);
}

// Seek PlaybackIndex to the frame closest to coors. The inlined
// copies in StartPlaybackRecordedCar/ChangeCarPlaybackToUseAI
// sum dy*dy+dz*dz before dx*dx; SetRecordingToPointClosestToCoors
// sums dx first (TERAMATI) — yzFirst selects the order.
void SeekClosestFrame(int32 i, CVector coors, bool yzFirst) {
    if (CVehicleRecording::PlaybackBufferSize[i] < 1)
        return;
    float best = 999999.9f;
    uint8* buffer = CVehicleRecording::pPlaybackBuffer[i];
    for (int32 offset = 0;
         offset < CVehicleRecording::PlaybackBufferSize[i];
         offset += 0x20) {
        const CVehicleStateEachFrame* frame = FrameAt(buffer, offset);
        const float dx = coors.x - frame->CoorsX;
        const float dy = coors.y - frame->CoorsY;
        const float dz = coors.z - frame->CoorsZ;
        const float dist = yzFirst
            ? std::sqrt(dx * dx + (dy * dy + dz * dz))
            : std::sqrt((dx * dx + dy * dy) + dz * dz);
        if (dist < best) {
            best = dist;
            CVehicleRecording::PlaybackIndex[i] = offset;
        }
    }
}

} // namespace

void CVehicleRecording::InitAtStartOfGame() {
    // The original clears every pRecordingData, then runs Init()
    // inlined (which clears them again). FileNameNumber and
    // RecordingDataSize are NOT cleared (TERAMATI).
    for (auto& entry : StreamingArray)
        entry.pRecordingData = nullptr;
    Init();
}

void CVehicleRecording::Init() {
    std::memset(pVehicleForPlayback, 0, sizeof(pVehicleForPlayback));
    std::memset(pPlaybackBuffer, 0, sizeof(pPlaybackBuffer));
    std::memset(bPlaybackGoingOn, 0, sizeof(bPlaybackGoingOn));
    std::memset(bPlaybackPaused, 0, sizeof(bPlaybackPaused));
    for (auto& entry : StreamingArray) {
        entry.pRecordingData = nullptr;
        entry.NumTimesUsed = 0;
    }
}

void CVehicleRecording::ShutDown() {
    for (int32 i = 0; i < 475; ++i) {
        if (StreamingArray[i].pRecordingData) {
            CMemoryMgr::Free(StreamingArray[i].pRecordingData);
            StreamingArray[i].pRecordingData = nullptr;
            CStreaming::RemoveModel(i + kStreamingModelBase);
        }
    }
}

void CVehicleRecording::StartPlaybackRecordedCar(CVehicle* vehicle,
                                                 uint32 fileNumber,
                                                 bool useAI,
                                                 bool looped) {
    const int32 streamingIndex =
        FindIndexWithFileNameNumber(static_cast<int32>(fileNumber));
    // First free slot; 16 (one past the arrays) when all busy —
    // the original then writes out of bounds (quirk, TERAMATI).
    int32 slot = 0;
    while (slot < 16 && bPlaybackGoingOn[slot])
        ++slot;
    CVehicleRecordingStreaming& entry = StreamingArray[streamingIndex];
    if (!entry.pRecordingData) {
        CStreaming::RequestModel(
            FindIndexWithFileNameNumber(
                static_cast<int32>(fileNumber)) +
                kStreamingModelBase,
            12);
        CStreaming::LoadAllRequestedModels(false);
    }
    pVehicleForPlayback[slot] = vehicle;
    vehicle->RegisterReference(
        reinterpret_cast<CEntity**>(&pVehicleForPlayback[slot]));
    PlaybackSpeed[slot] = 1.0f;
    bPlaybackLooped[slot] = looped;
    PlayBackStreamingIndex[slot] = streamingIndex;
    pPlaybackBuffer[slot] = entry.pRecordingData;
    PlaybackBufferSize[slot] = entry.RecordingDataSize;
    entry.NumTimesUsed = static_cast<uint8>(entry.NumTimesUsed + 1);
    bPlaybackGoingOn[slot] = true;
    PlaybackRunningTime[slot] = 0.0f;
    bPlaybackPaused[slot] = false;
    PlaybackIndex[slot] = 0;
    bUseCarAI[slot] = useAI;
    if (useAI) {
        vehicle->AutoPilot.Mission = 0x22;
        SeekClosestFrame(slot, vehicle->GetPosition(), true);
    } else {
        vehicle->m_nPhysicalFlags.bInfiniteMass = true;
        vehicle->m_nPhysicalFlags.bInfiniteMassFixed = false;
    }
    vehicle->AutoPilot.RecordingNumber = static_cast<int8>(slot);
}

int32 CVehicleRecording::FindIndexWithFileNameNumber(int32 fileNumber) {
    for (int32 i = 0; i < NumPlayBackFiles; ++i) {
        if (StreamingArray[i].FileNameNumber == fileNumber)
            return i;
    }
    return 0; // quirk: not-found falls back to entry 0
}

void CVehicleRecording::RequestRecordingFile(int32 fileNumber) {
    CStreaming::RequestModel(FindIndexWithFileNameNumber(fileNumber) +
                                 kStreamingModelBase,
                             12);
}

void CVehicleRecording::SetRecordingToPointClosestToCoors(
    int32 index, CVector coors) {
    SeekClosestFrame(index, coors, false);
}

void CVehicleRecording::StopPlaybackRecordedCar(CVehicle* vehicle) {
    const int32 slot = FindPlaybackSlot(vehicle);
    if (slot < 16)
        StopSlot(slot);
}

void CVehicleRecording::StopPlaybackWithIndex(int32 index) {
    StopSlot(index);
}

bool CVehicleRecording::IsPlaybackGoingOnForCar(CVehicle* vehicle) {
    return FindPlaybackSlot(vehicle) < 16;
}

bool CVehicleRecording::IsPlaybackPausedForCar(CVehicle*) {
    return false; // stub in this build (TERAMATI)
}

void CVehicleRecording::SetPlaybackSpeed(CVehicle* vehicle,
                                         float speed) {
    const int32 slot = FindPlaybackSlot(vehicle);
    if (slot < 16)
        PlaybackSpeed[slot] = speed;
}

void CVehicleRecording::PausePlaybackRecordedCar(CVehicle* vehicle) {
    // Quirk: no match writes bPlaybackPaused[16] (TERAMATI).
    bPlaybackPaused[FindPlaybackSlot(vehicle)] = true;
}

void CVehicleRecording::UnpausePlaybackRecordedCar(CVehicle* vehicle) {
    bPlaybackPaused[FindPlaybackSlot(vehicle)] = false;
}

void CVehicleRecording::ChangeCarPlaybackToUseAI(CVehicle* vehicle) {
    // Quirk: no match uses slot 16 throughout (TERAMATI).
    const int32 slot = FindPlaybackSlot(vehicle);
    bUseCarAI[slot] = true;
    vehicle->AutoPilot.Mission = 0x22;
    SeekClosestFrame(slot, vehicle->GetPosition(), true);
    vehicle->m_nPhysicalFlags.bInfiniteMass = false;
    vehicle->ProcessControlCollisionCheck(false);
    vehicle->m_info.nStatus = 3;
}

void CVehicleRecording::SkipToEndAndStopPlaybackRecordedCar(
    CVehicle* vehicle) {
    const int32 slot = FindPlaybackSlot(vehicle);
    if (slot >= 16)
        return;
    vehicle->m_nPhysicalFlags.bInfiniteMass = false;
    RestoreInfoForCar(
        pVehicleForPlayback[slot],
        FrameAt(pPlaybackBuffer[slot], PlaybackBufferSize[slot] - 0x20),
        false);
    pVehicleForPlayback[slot]->ProcessControlCollisionCheck(false);
    StopSlot(slot);
}

void CVehicleRecording::RestoreInfoForMatrix(
    CMatrix& matrix, CVehicleStateEachFrame* frame) {
    matrix.xx = frame->Matrix_xx / 127.0f;
    matrix.yx = frame->Matrix_yx / 127.0f;
    matrix.zx = frame->Matrix_zx / 127.0f;
    matrix.xy = frame->Matrix_xy / 127.0f;
    matrix.yy = frame->Matrix_yy / 127.0f;
    matrix.zy = frame->Matrix_zy / 127.0f;
    // Third basis column is recomputed, not stored (TERAMATI).
    const CVector right(matrix.xx, matrix.yx, matrix.zx);
    const CVector up(matrix.xy, matrix.yy, matrix.zy);
    const CVector at = CrossProduct(right, up);
    matrix.xz = at.x;
    matrix.yz = at.y;
    matrix.zz = at.z;
    matrix.tx = frame->CoorsX;
    matrix.ty = frame->CoorsY;
    matrix.tz = frame->CoorsZ;
}

void CVehicleRecording::RestoreInfoForCar(
    CVehicle* vehicle, CVehicleStateEachFrame* frame, bool stop) {
    // m_pMat is dereferenced without a null check (TERAMATI).
    RestoreInfoForMatrix(*vehicle->m_pMat, frame);
    vehicle->m_vecMoveSpeed.x = frame->SpeedX / 16383.5f;
    vehicle->m_vecMoveSpeed.y = frame->SpeedY / 16383.5f;
    vehicle->m_vecMoveSpeed.z = frame->SpeedZ / 16383.5f;
    vehicle->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    vehicle->m_fSteerAngle = frame->SteerAngle / 20.0f;
    vehicle->m_fGasPedal = frame->Gas / 100.0f;
    vehicle->m_fBrakePedal = frame->Brake / 100.0f;
    vehicle->m_nVehicleFlags.bIsHandbrakeOn = frame->HandBrake != 0;
    if (stop) {
        vehicle->m_nVehicleFlags.bIsHandbrakeOn = false;
        vehicle->m_fGasPedal = 0.0f;
        vehicle->m_fBrakePedal = 0.0f;
        vehicle->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    }
    if (vehicle->m_baseVehicleType == 9) {
        // CBike::m_nBikeFlags at +0x800 (Bike.h cannot be
        // included, see header note): clear bGettingPickedUp
        // (bit 3) and bOnSideStand (bit 4).
        uint8& bikeFlags =
            reinterpret_cast<uint8*>(vehicle)[0x800];
        bikeFlags = static_cast<uint8>(bikeFlags & 0xE7);
    }
}

void CVehicleRecording::SaveOrRetrieveDataForThisFrame() {
    for (int32 i = 0; i < 16; ++i) {
        if (!bPlaybackGoingOn[i])
            continue;
        CVehicle* vehicle = pVehicleForPlayback[i];
        // Dead vehicle (null, or physical flag bit 29 set —
        // bRenderScorched in Vehicle.h naming, INFERENSI):
        // stop the slot without restoring anything.
        if (!vehicle ||
            vehicle->m_nPhysicalFlags.bRenderScorched) {
            StopSlot(i);
            continue;
        }
        if (bUseCarAI[i])
            continue;
        float runningTime;
        if (!bPlaybackPaused[i]) {
            const uint32 dt = CTimer::m_snTimeInMilliseconds -
                CTimer::m_snPPPPreviousTimeInMilliseconds;
            runningTime = PlaybackRunningTime[i] +
                PlaybackSpeed[i] * static_cast<float>(dt) * 0.25f;
            PlaybackRunningTime[i] = runningTime;
        } else {
            runningTime = PlaybackRunningTime[i];
        }
        uint8* buffer = pPlaybackBuffer[i];
        int32 index = PlaybackIndex[i];
        uint8* current = buffer + index;
        uint8* next = current + 0x20;
        // Advance while the next frame's time has passed. The
        // bounds/PlaybackIndex bookkeeping mirrors the original
        // loop, including PlaybackIndex lagging one frame behind
        // `current` on the forward-exit path (TERAMATI).
        if (runningTime >
            static_cast<float>(FrameAt(next, 0)->TimeInRecording)) {
            int32 offset = 0;
            for (;;) {
                uint8* candidate = current + offset;
                if (candidate + 0x20 >=
                    buffer + PlaybackBufferSize[i]) {
                    index += offset;
                    current = candidate;
                    next = candidate + 0x20;
                    break;
                }
                PlaybackIndex[i] = index + offset + 0x20;
                offset += 0x20;
                if (runningTime <=
                    static_cast<float>(
                        FrameAt(current + offset, 0x20)
                            ->TimeInRecording)) {
                    current += offset;
                    index += offset;
                    next = current + 0x20;
                    break;
                }
            }
        }
        // Step back while the current frame is still ahead.
        if (runningTime <
            static_cast<float>(FrameAt(current, 0)->TimeInRecording)) {
            for (;;) {
                index -= 0x20;
                if (current <= buffer)
                    break;
                PlaybackIndex[i] = index;
                current -= 0x20;
                next -= 0x20;
                index -= 0x20;
                if (runningTime >=
                    static_cast<float>(
                        FrameAt(current, 0)->TimeInRecording))
                    break;
            }
        }
        if (next >= buffer + PlaybackBufferSize[i]) {
            if (bPlaybackLooped[i]) {
                PlaybackIndex[i] = 0;
                PlaybackRunningTime[i] = 0.0f;
            } else {
                StopPlaybackRecordedCar(vehicle);
            }
            continue;
        }
        auto* currentFrame = FrameAt(current, 0);
        auto* nextFrame = FrameAt(next, 0);
        RestoreInfoForCar(vehicle, currentFrame, false);
        InterpolateInfoForCar(
            vehicle, nextFrame,
            (runningTime -
             static_cast<float>(currentFrame->TimeInRecording)) /
                static_cast<float>(nextFrame->TimeInRecording -
                                   currentFrame->TimeInRecording));
        if (vehicle->m_vehicleType == 6)
            static_cast<CTrain*>(vehicle)
                ->FindPositionOnTrackFromCoors();
        vehicle->ProcessControlCollisionCheck(false);
        CPhysical_RemoveAndAdd(vehicle);
        if (vehicle->m_pRwObject) {
            // RwObject parent frame + 0x20 (its matrix); field
            // names BELUM TERBUKTI, offsets TERAMATI.
            void* parent =
                reinterpret_cast<void**>(vehicle->m_pRwObject)[1];
            auto* rwMatrix = reinterpret_cast<RwMatrixTag*>(
                static_cast<uint8*>(parent) + 0x20);
            if (vehicle->m_pMat)
                vehicle->m_pMat->UpdateRwMatrix(rwMatrix);
            else
                vehicle->m_transform.UpdateRwMatrix(rwMatrix);
        }
        vehicle->UpdateRwFrame();
        MarkSurroundingEntitiesForCollisionWithTrain(
            vehicle->GetPosition(), 5.0f, vehicle, true);
    }
}

void CVehicleRecording::InterpolateInfoForCar(
    CVehicle* vehicle, CVehicleStateEachFrame* frame, float ratio) {
    CMatrix oldMatrix(*vehicle->m_pMat);
    CMatrix nextMatrix;
    nextMatrix.m_pRwMat = nullptr;
    nextMatrix.m_owner = 0;
    RestoreInfoForMatrix(nextMatrix, frame);
    // All 16 floats (pads included) are scaled: old by
    // (1 - ratio), next by ratio, then added (TERAMATI). The
    // next matrix's pad floats are uninitialised stack in the
    // original; here they are the CMatrix defaults (0).
    float* oldFloats = reinterpret_cast<float*>(&oldMatrix);
    float* nextFloats = reinterpret_cast<float*>(&nextMatrix);
    for (int32 k = 0; k < 16; ++k) {
        oldFloats[k] *= 1.0f - ratio;
        nextFloats[k] *= ratio;
    }
    *vehicle->m_pMat = nextMatrix + oldMatrix;
    vehicle->m_vecMoveSpeed.x =
        (1.0f - ratio) * vehicle->m_vecMoveSpeed.x +
        frame->SpeedX / 16383.5f * ratio;
    vehicle->m_vecMoveSpeed.y =
        (1.0f - ratio) * vehicle->m_vecMoveSpeed.y +
        frame->SpeedY / 16383.5f * ratio;
    vehicle->m_vecMoveSpeed.z =
        (1.0f - ratio) * vehicle->m_vecMoveSpeed.z +
        frame->SpeedZ / 16383.5f * ratio;
}

void CVehicleRecording::SkipForwardInRecording(CVehicle* vehicle,
                                               float distance) {
    // Quirk: no match uses slot 16 throughout (TERAMATI).
    const int32 slot = FindPlaybackSlot(vehicle);
    uint8* buffer = pPlaybackBuffer[slot];
    int32 index = PlaybackIndex[slot];
    // Distance is measured in the XY plane only (TERAMATI).
    auto frameDistance = [](const CVehicleStateEachFrame* a,
                            const CVehicleStateEachFrame* b) {
        const float dx = a->CoorsX - b->CoorsX;
        const float dy = a->CoorsY - b->CoorsY;
        return std::sqrt(dx * dx + dy * dy);
    };
    if (distance > 0.0f) {
        while (static_cast<uint32>(PlaybackBufferSize[slot] - 0x20) >
               static_cast<uint32>(index)) {
            const auto* previous = FrameAt(buffer, index);
            index += 0x20;
            PlaybackIndex[slot] = index;
            distance -= frameDistance(previous,
                                      FrameAt(buffer, index));
            if (distance <= 0.0f)
                break;
        }
    } else {
        while (static_cast<uint32>(index) >= 0x21) {
            const auto* previous = FrameAt(buffer, index);
            index -= 0x20;
            PlaybackIndex[slot] = index;
            distance += frameDistance(previous,
                                      FrameAt(buffer, index));
            if (distance >= 0.0f)
                break;
        }
    }
    PlaybackRunningTime[slot] = static_cast<float>(
        FrameAt(buffer, index)->TimeInRecording);
    if (bUseCarAI[slot]) {
        RestoreInfoForCar(pVehicleForPlayback[slot],
                          FrameAt(buffer, index), false);
        pVehicleForPlayback[slot]->ProcessControlCollisionCheck(false);
    }
}

void CVehicleRecording::RenderLineSegment(int32& numVertices) {
    if (numVertices >= 2) {
        for (int32 i = 0; i < numVertices - 1; ++i) {
            TempBufferRenderIndexList[i * 2] =
                static_cast<uint16>(i);
            TempBufferRenderIndexList[i * 2 + 1] =
                static_cast<uint16>(i + 1);
        }
        if (RwIm3DTransform(TempVertexBuffer,
                            static_cast<uint32>(numVertices),
                            nullptr, 0)) {
            RwIm3DRenderIndexedPrimitive(
                static_cast<RwPrimitiveType>(1),
                TempBufferRenderIndexList, numVertices * 2 - 2);
            RwIm3DEnd();
        }
    }
    numVertices = 0;
}

void CVehicleRecording::Render() {
    // Empty in this build (TERAMATI).
}

int32 CVehicleRecording::RegisterRecordingFile(const char* name) {
    int32 fileNumber = 850; // default when neither scan matches
    if (std::sscanf(name, "carrec%d", &fileNumber) == 0)
        std::sscanf(name, "CARREC%d", &fileNumber);
    StreamingArray[NumPlayBackFiles].FileNameNumber = fileNumber;
    StreamingArray[NumPlayBackFiles].pRecordingData = nullptr;
    return NumPlayBackFiles++;
}

bool CVehicleRecording::HasRecordingFileBeenLoaded(int32 fileNumber) {
    // Not-found checks entry 0 (FindIndex quirk, TERAMATI).
    return StreamingArray[FindIndexWithFileNameNumber(fileNumber)]
               .pRecordingData != nullptr;
}

void CVehicleRecording::RemoveRecordingFile(int32 fileNumber) {
    for (int32 i = 0; i < 475; ++i) {
        CVehicleRecordingStreaming& entry = StreamingArray[i];
        if (entry.FileNameNumber == fileNumber &&
            entry.pRecordingData && entry.NumTimesUsed == 0) {
            CMemoryMgr::Free(entry.pRecordingData);
            entry.pRecordingData = nullptr;
            CStreaming::RemoveModel(i + kStreamingModelBase);
        }
    }
}

void CVehicleRecording::Load(RwStream* stream, int32 index,
                             int32 size) {
    CVehicleRecordingStreaming& entry = StreamingArray[index];
    entry.pRecordingData = static_cast<uint8*>(
        CMemoryMgr::Malloc(static_cast<unsigned long>(
            static_cast<int64>(size))));
    // Quirk: the read length is a fixed 9999999, not `size`
    // (TERAMATI); RecordingDataSize becomes the bytes read.
    entry.RecordingDataSize = static_cast<int32>(
        RwStreamRead(stream, entry.pRecordingData, 9999999));
    RwStreamClose(stream, nullptr);
    if (entry.RecordingDataSize > 0) {
        // A zero TimeInRecording past the first frame truncates
        // the recording there (TERAMATI).
        for (int32 offset = 0; offset < entry.RecordingDataSize;
             offset += 0x20) {
            if (offset != 0 &&
                FrameAt(entry.pRecordingData, offset)
                        ->TimeInRecording == 0)
                entry.RecordingDataSize = offset;
        }
    }
    SmoothRecording(index);
}

void CVehicleRecording::SmoothRecording(int32 index) {
    CVehicleRecordingStreaming& entry = StreamingArray[index];
    // Interior frame times become the average of their
    // neighbours (unsigned, truncating; TERAMATI).
    for (int32 offset = 0x20;
         static_cast<uint32>(offset) <
             static_cast<uint32>(entry.RecordingDataSize - 0x20);
         offset += 0x20) {
        const uint32 sum =
            FrameAt(entry.pRecordingData, offset - 0x20)
                ->TimeInRecording +
            FrameAt(entry.pRecordingData, offset + 0x20)
                ->TimeInRecording;
        FrameAt(entry.pRecordingData, offset)->TimeInRecording =
            static_cast<uint32>(static_cast<float>(sum) * 0.5f);
    }
}

void CVehicleRecording::RemoveAllRecordingsThatArentUsed() {
    for (int32 i = 0; i < 475; ++i) {
        CVehicleRecordingStreaming& entry = StreamingArray[i];
        if (entry.pRecordingData && entry.NumTimesUsed == 0) {
            CMemoryMgr::Free(entry.pRecordingData);
            entry.pRecordingData = nullptr;
            CStreaming::RemoveModel(i + kStreamingModelBase);
        }
    }
}
