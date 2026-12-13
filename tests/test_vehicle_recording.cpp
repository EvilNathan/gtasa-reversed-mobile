// Host tests for CVehicleRecording. No device, no game process.
// Already-reversed externals are stubbed weak (attribute in
// front); unmapped/wrapper-known externals get strong stubs.
// libc/libm/std::/new/delete/vtable/typeinfo are never stubbed.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Control/Record.h"
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Core/Streaming.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/Vehicles/Vehicle.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// --- recorded stub state ---
static int g_requestModelCalls = 0, g_lastRequestModel = -1;
static int g_lastRequestFlags = -1, g_loadAllCalls = 0;
static int g_removeModelCalls = 0, g_lastRemoveModel = -1;
static int g_freeCalls = 0, g_mallocCalls = 0;
static int g_registerRefCalls = 0;
static CEntity** g_lastRegisterRef = nullptr;
static int g_updateRwFrameCalls = 0, g_removeAndAddCalls = 0;
static int g_markSurroundingCalls = 0, g_trainFindCalls = 0;
static int g_collisionCheckCalls = 0;
static bool g_lastCollisionCheckArg = true;
static uint32 g_lastStreamReadLength = 0;
static int g_streamCloseCalls = 0;
static int g_im3dTransformCalls = 0, g_im3dRenderCalls = 0;
static int g_im3dEndCalls = 0, g_lastIm3dCount = -1;
static void* g_im3dTransformResult = reinterpret_cast<void*>(1);

// --- weak stubs for already-reversed symbols ---
__attribute__((weak)) void CStreaming::RequestModel(int32 model,
                                                    int32 flags) {
    ++g_requestModelCalls;
    g_lastRequestModel = model;
    g_lastRequestFlags = flags;
}
__attribute__((weak)) void CStreaming::RemoveModel(int32 model) {
    ++g_removeModelCalls;
    g_lastRemoveModel = model;
}
__attribute__((weak)) void CStreaming::LoadAllRequestedModels(bool) {
    ++g_loadAllCalls;
}
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;
__attribute__((weak)) uint32
    CTimer::m_snPPPPreviousTimeInMilliseconds;
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) CMatrix::CMatrix(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
    return *this;
}
__attribute__((weak)) void CMatrix::UpdateRwMatrix(
    RwMatrixTag*) const {}
__attribute__((weak)) void CSimpleTransform::UpdateRwMatrix(
    RwMatrixTag*) const {}
__attribute__((weak)) void CEntity::RegisterReference(CEntity** ref) {
    ++g_registerRefCalls;
    g_lastRegisterRef = ref;
}
__attribute__((weak)) void CEntity::UpdateRwFrame() {
    ++g_updateRwFrameCalls;
}
class CTrain : public CVehicle {
public:
    void FindPositionOnTrackFromCoors();
};
__attribute__((weak)) void CTrain::FindPositionOnTrackFromCoors() {
    ++g_trainFindCalls;
}
void MarkSurroundingEntitiesForCollisionWithTrain(CVector, float,
                                                  CEntity*, bool);
__attribute__((weak)) void
MarkSurroundingEntitiesForCollisionWithTrain(CVector, float, CEntity*,
                                             bool) {
    ++g_markSurroundingCalls;
}
__attribute__((weak)) void CPhysical_RemoveAndAdd(CPhysical*)
    asm("_ZN9CPhysical12RemoveAndAddEv");
__attribute__((weak)) void CPhysical_RemoveAndAdd(CPhysical*) {
    ++g_removeAndAddCalls;
}

// --- strong stubs for unmapped / wrapper-known symbols ---
void* CMemoryMgr::Malloc(unsigned long size) {
    ++g_mallocCalls;
    return std::malloc(size);
}
void CMemoryMgr::Free(void* ptr) {
    ++g_freeCalls;
    std::free(ptr);
}
CMatrix operator+(const CMatrix& a, const CMatrix& b);
CMatrix operator+(const CMatrix& a, const CMatrix& b) {
    CMatrix result;
    const float* af = reinterpret_cast<const float*>(&a);
    const float* bf = reinterpret_cast<const float*>(&b);
    float* rf = reinterpret_cast<float*>(&result);
    for (int i = 0; i < 16; ++i)
        rf[i] = af[i] + bf[i];
    result.m_pRwMat = nullptr;
    result.m_owner = 0;
    return result;
}
struct FakeStream {
    const uint8* data;
    uint32 size;
};
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length);
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length) {
    g_lastStreamReadLength = length;
    auto* fake = reinterpret_cast<FakeStream*>(stream);
    const uint32 count = fake->size < length ? fake->size : length;
    std::memcpy(data, fake->data, count);
    return count;
}
bool RwStreamClose(RwStream*, void*);
bool RwStreamClose(RwStream*, void*) {
    ++g_streamCloseCalls;
    return true;
}
struct RxObjSpace3DVertex {
    float x, y, z;
};
enum RwPrimitiveType : int32;
void* RwIm3DTransform(RxObjSpace3DVertex*, uint32, RwMatrixTag*,
                      uint32);
void* RwIm3DTransform(RxObjSpace3DVertex*, uint32, RwMatrixTag*,
                      uint32) {
    ++g_im3dTransformCalls;
    return g_im3dTransformResult;
}
void RwIm3DRenderIndexedPrimitive(RwPrimitiveType, uint16*, int32);
void RwIm3DRenderIndexedPrimitive(RwPrimitiveType, uint16*, int32 count) {
    ++g_im3dRenderCalls;
    g_lastIm3dCount = count;
}
void RwIm3DEnd();
void RwIm3DEnd() { ++g_im3dEndCalls; }
RxObjSpace3DVertex TempVertexBuffer[64] asm("TempVertexBuffer");
uint16 TempBufferRenderIndexList[256]
    asm("TempBufferRenderIndexList");

// --- fake vehicle (raw storage, fake vtable slot 24) ---
static void FakeProcessControlCollisionCheck(CVehicle*, bool arg) {
    ++g_collisionCheckCalls;
    g_lastCollisionCheckArg = arg;
}
alignas(16) static uint8 g_carStorage[0x900];
alignas(16) static uint8 g_car2Storage[0x900];
static void* g_vtable[32];
static CMatrix g_matrix;
static CMatrix g_matrix2;

static CVehicle* MakeCar(uint8* storage, CMatrix* matrix) {
    std::memset(storage, 0, 0x900);
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[24] =
        reinterpret_cast<void*>(&FakeProcessControlCollisionCheck);
    auto* car = reinterpret_cast<CVehicle*>(storage);
    *reinterpret_cast<void**>(car) = g_vtable;
    *matrix = CMatrix();
    car->m_pMat = matrix;
    car->AutoPilot.RecordingNumber = -1;
    return car;
}

static CVehicleStateEachFrame MakeFrame(uint32 time, float x, float y,
                                        float z) {
    CVehicleStateEachFrame frame{};
    frame.TimeInRecording = time;
    frame.Matrix_xx = 127;
    frame.Matrix_yy = 127;
    frame.CoorsX = x;
    frame.CoorsY = y;
    frame.CoorsZ = z;
    return frame;
}

static void ResetAll() {
    CVehicleRecording::Init();
    CVehicleRecording::NumPlayBackFiles = 0;
    for (auto& entry : CVehicleRecording::StreamingArray) {
        entry.FileNameNumber = 0;
        entry.RecordingDataSize = 0;
    }
    g_requestModelCalls = g_loadAllCalls = g_removeModelCalls = 0;
    g_freeCalls = g_mallocCalls = g_registerRefCalls = 0;
    g_updateRwFrameCalls = g_removeAndAddCalls = 0;
    g_markSurroundingCalls = g_trainFindCalls = 0;
    g_collisionCheckCalls = 0;
    g_streamCloseCalls = 0;
    g_im3dTransformCalls = g_im3dRenderCalls = g_im3dEndCalls = 0;
    CTimer::m_snTimeInMilliseconds = 0;
    CTimer::m_snPPPPreviousTimeInMilliseconds = 0;
}

int main() {
    using VR = CVehicleRecording;

    // Register / find / has-loaded, incl. not-found -> entry 0.
    ResetAll();
    CHECK(VR::RegisterRecordingFile("carrec123") == 0);
    CHECK(VR::RegisterRecordingFile("CARREC45") == 1);
    CHECK(VR::RegisterRecordingFile("junk") == 2);
    CHECK(VR::StreamingArray[0].FileNameNumber == 123);
    CHECK(VR::StreamingArray[1].FileNameNumber == 45);
    CHECK(VR::StreamingArray[2].FileNameNumber == 850);
    CHECK(VR::NumPlayBackFiles == 3);
    CHECK(VR::FindIndexWithFileNameNumber(45) == 1);
    CHECK(VR::FindIndexWithFileNameNumber(999) == 0); // quirk
    CHECK(!VR::HasRecordingFileBeenLoaded(45));
    uint8 dummy = 0;
    VR::StreamingArray[1].pRecordingData = &dummy;
    CHECK(VR::HasRecordingFileBeenLoaded(45));
    CHECK(!VR::HasRecordingFileBeenLoaded(999)); // checks entry 0
    VR::RequestRecordingFile(45);
    CHECK(g_requestModelCalls == 1);
    CHECK(g_lastRequestModel == 1 + 0x649B);
    CHECK(g_lastRequestFlags == 12);

    // Init clears slots/streaming pointers but not file numbers,
    // sizes or NumPlayBackFiles (TERAMATI).
    VR::StreamingArray[1].RecordingDataSize = 777;
    VR::StreamingArray[1].NumTimesUsed = 3;
    VR::bPlaybackGoingOn[0] = true;
    VR::bPlaybackPaused[0] = true;
    VR::Init();
    CHECK(VR::StreamingArray[1].pRecordingData == nullptr);
    CHECK(VR::StreamingArray[1].NumTimesUsed == 0);
    CHECK(VR::StreamingArray[1].FileNameNumber == 45);
    CHECK(VR::StreamingArray[1].RecordingDataSize == 777);
    CHECK(VR::NumPlayBackFiles == 3);
    CHECK(!VR::bPlaybackGoingOn[0] && !VR::bPlaybackPaused[0]);

    // Start playback (non-AI), pause/speed/going-on queries.
    ResetAll();
    CVehicleStateEachFrame frames[4] = {
        MakeFrame(0, 0, 0, 0), MakeFrame(100, 10, 0, 0),
        MakeFrame(200, 20, 0, 0), MakeFrame(300, 30, 0, 0)};
    VR::RegisterRecordingFile("carrec7");
    VR::StreamingArray[0].pRecordingData =
        reinterpret_cast<uint8*>(frames);
    VR::StreamingArray[0].RecordingDataSize = sizeof(frames);
    CVehicle* car = MakeCar(g_carStorage, &g_matrix);
    car->m_nPhysicalFlags.bInfiniteMassFixed = true;
    VR::StartPlaybackRecordedCar(car, 7, false, false);
    CHECK(VR::bPlaybackGoingOn[0]);
    CHECK(VR::pVehicleForPlayback[0] == car);
    CHECK(VR::PlaybackSpeed[0] == 1.0f);
    CHECK(VR::PlaybackIndex[0] == 0);
    CHECK(VR::StreamingArray[0].NumTimesUsed == 1);
    CHECK(car->AutoPilot.RecordingNumber == 0);
    CHECK(car->m_nPhysicalFlags.bInfiniteMass);
    CHECK(!car->m_nPhysicalFlags.bInfiniteMassFixed);
    CHECK(g_registerRefCalls == 1);
    CHECK(g_lastRegisterRef ==
          reinterpret_cast<CEntity**>(&VR::pVehicleForPlayback[0]));
    CHECK(VR::IsPlaybackGoingOnForCar(car));
    CHECK(!VR::IsPlaybackPausedForCar(car)); // stub: always false
    VR::PausePlaybackRecordedCar(car);
    CHECK(VR::bPlaybackPaused[0]);
    CHECK(!VR::IsPlaybackPausedForCar(car)); // still false (quirk)
    VR::UnpausePlaybackRecordedCar(car);
    CHECK(!VR::bPlaybackPaused[0]);
    VR::SetPlaybackSpeed(car, 2.5f);
    CHECK(VR::PlaybackSpeed[0] == 2.5f);
    VR::SetPlaybackSpeed(nullptr, 9.0f); // no match: no-op
    CHECK(VR::PlaybackSpeed[0] == 2.5f);
    VR::PlaybackSpeed[0] = 1.0f;

    // Closest-frame seek + SkipForward (XY distance only).
    VR::SetRecordingToPointClosestToCoors(0, CVector(19, 0, 500));
    CHECK(VR::PlaybackIndex[0] == 0x40);
    VR::PlaybackIndex[0] = 0;
    VR::SkipForwardInRecording(car, 15.0f);
    CHECK(VR::PlaybackIndex[0] == 0x40);
    CHECK(VR::PlaybackRunningTime[0] == 200.0f);
    VR::SkipForwardInRecording(car, -5.0f);
    CHECK(VR::PlaybackIndex[0] == 0x20);
    CHECK(VR::PlaybackRunningTime[0] == 100.0f);

    // SaveOrRetrieve: dt 400ms * 0.25 * speed 1 = +100 time.
    VR::PlaybackIndex[0] = 0;
    VR::PlaybackRunningTime[0] = 0.0f;
    CTimer::m_snPPPPreviousTimeInMilliseconds = 1000;
    CTimer::m_snTimeInMilliseconds = 1400;
    VR::SaveOrRetrieveDataForThisFrame();
    CHECK(VR::PlaybackRunningTime[0] == 100.0f);
    CHECK(Near(g_matrix.tx, 10.0f)); // interpolated to frame 1
    CHECK(g_collisionCheckCalls == 1 && !g_lastCollisionCheckArg);
    CHECK(g_removeAndAddCalls == 1);
    CHECK(g_updateRwFrameCalls == 1);
    CHECK(g_markSurroundingCalls == 1);
    // Paused: time does not advance.
    VR::PausePlaybackRecordedCar(car);
    CTimer::m_snTimeInMilliseconds = 9999;
    VR::SaveOrRetrieveDataForThisFrame();
    CHECK(VR::PlaybackRunningTime[0] == 100.0f);
    VR::UnpausePlaybackRecordedCar(car);

    // ChangeCarPlaybackToUseAI.
    car->m_pMat->tx = 29.0f;
    VR::ChangeCarPlaybackToUseAI(car);
    CHECK(VR::bUseCarAI[0]);
    CHECK(car->AutoPilot.Mission == 0x22);
    CHECK(VR::PlaybackIndex[0] == 0x60); // closest: x=30 frame
    CHECK(!car->m_nPhysicalFlags.bInfiniteMass);
    CHECK(car->m_info.nStatus == 3);
    // bUseCarAI slots are skipped by SaveOrRetrieve.
    const int markBefore = g_markSurroundingCalls;
    VR::SaveOrRetrieveDataForThisFrame();
    CHECK(g_markSurroundingCalls == markBefore);

    // SkipToEnd restores last frame and stops, releasing data.
    // (Buffer is stack frames here; swap in malloc'd copy so
    // the release Free is valid.)
    auto* heapFrames = static_cast<CVehicleStateEachFrame*>(
        std::malloc(sizeof(frames)));
    std::memcpy(heapFrames, frames, sizeof(frames));
    VR::StreamingArray[0].pRecordingData =
        reinterpret_cast<uint8*>(heapFrames);
    VR::pPlaybackBuffer[0] = reinterpret_cast<uint8*>(heapFrames);
    VR::SkipToEndAndStopPlaybackRecordedCar(car);
    CHECK(Near(g_matrix.tx, 30.0f));
    CHECK(!VR::bPlaybackGoingOn[0]);
    CHECK(car->AutoPilot.RecordingNumber == -1);
    CHECK(VR::StreamingArray[0].pRecordingData == nullptr);
    CHECK(g_freeCalls == 1);
    CHECK(g_lastRemoveModel == 0x649B);

    // RestoreInfoForCar / ForMatrix / Interpolate.
    ResetAll();
    car = MakeCar(g_carStorage, &g_matrix);
    CVehicleStateEachFrame frame = MakeFrame(0, 1, 2, 3);
    frame.Matrix_yx = 127; // right = (1,1,0), up = (0,1,0)
    frame.SpeedX = 16383;
    frame.SpeedY = -16383;
    frame.SteerAngle = 10;
    frame.Gas = 50;
    frame.Brake = 25;
    frame.HandBrake = 1;
    VR::RestoreInfoForCar(car, &frame, false);
    CHECK(Near(g_matrix.xx, 1.0f) && Near(g_matrix.yx, 1.0f));
    CHECK(Near(g_matrix.zz, 1.0f)); // cross(right, up).z
    CHECK(Near(g_matrix.tx, 1.0f) && Near(g_matrix.tz, 3.0f));
    CHECK(Near(car->m_vecMoveSpeed.x, 16383 / 16383.5f));
    CHECK(Near(car->m_vecMoveSpeed.y, -16383 / 16383.5f));
    CHECK(Near(car->m_fSteerAngle, 0.5f));
    CHECK(Near(car->m_fGasPedal, 0.5f));
    CHECK(Near(car->m_fBrakePedal, 0.25f));
    CHECK(car->m_nVehicleFlags.bIsHandbrakeOn);
    VR::RestoreInfoForCar(car, &frame, true); // stop variant
    CHECK(!car->m_nVehicleFlags.bIsHandbrakeOn);
    CHECK(car->m_fGasPedal == 0.0f && car->m_fBrakePedal == 0.0f);
    CHECK(car->m_vecMoveSpeed.x == 0.0f);
    // Bike flag byte cleared for base type 9.
    car->m_baseVehicleType = 9;
    g_carStorage[0x800] = 0xFF;
    VR::RestoreInfoForCar(car, &frame, false);
    CHECK(g_carStorage[0x800] == 0xE7);
    car->m_baseVehicleType = 0;
    // Interpolate halfway to a frame at x=11 from x=1.
    g_matrix.tx = 1.0f;
    car->m_vecMoveSpeed.x = 0.0f;
    CVehicleStateEachFrame next = MakeFrame(100, 11, 2, 3);
    next.SpeedX = 16383;
    VR::InterpolateInfoForCar(car, &next, 0.5f);
    CHECK(Near(g_matrix.tx, 6.0f));
    CHECK(Near(car->m_vecMoveSpeed.x, 0.5f * (16383 / 16383.5f)));

    // Start with unloaded data requests + loads; AI start seeks.
    ResetAll();
    VR::RegisterRecordingFile("carrec9");
    car = MakeCar(g_carStorage, &g_matrix);
    car->m_pMat->tx = 0.0f;
    VR::StartPlaybackRecordedCar(car, 9, true, true);
    CHECK(g_requestModelCalls == 1);
    CHECK(g_lastRequestModel == 0x649B);
    CHECK(g_loadAllCalls == 1);
    CHECK(VR::bUseCarAI[0] && VR::bPlaybackLooped[0]);
    CHECK(car->AutoPilot.Mission == 0x22);
    VR::StopPlaybackWithIndex(0);
    CHECK(!VR::bPlaybackGoingOn[0]);
    CHECK(car->AutoPilot.RecordingNumber == -1);

    // Two slots sharing one recording: free only at zero uses.
    ResetAll();
    VR::RegisterRecordingFile("carrec3");
    heapFrames = static_cast<CVehicleStateEachFrame*>(
        std::malloc(sizeof(frames)));
    std::memcpy(heapFrames, frames, sizeof(frames));
    VR::StreamingArray[0].pRecordingData =
        reinterpret_cast<uint8*>(heapFrames);
    VR::StreamingArray[0].RecordingDataSize = sizeof(frames);
    car = MakeCar(g_carStorage, &g_matrix);
    CVehicle* car2 = MakeCar(g_car2Storage, &g_matrix2);
    VR::StartPlaybackRecordedCar(car, 3, false, false);
    VR::StartPlaybackRecordedCar(car2, 3, false, false);
    CHECK(VR::StreamingArray[0].NumTimesUsed == 2);
    CHECK(car2->AutoPilot.RecordingNumber == 1);
    VR::StopPlaybackRecordedCar(car);
    CHECK(g_freeCalls == 0);
    CHECK(VR::StreamingArray[0].NumTimesUsed == 1);
    VR::StopPlaybackRecordedCar(car2);
    CHECK(g_freeCalls == 1);
    CHECK(VR::StreamingArray[0].pRecordingData == nullptr);

    // End of non-looped playback stops; looped resets.
    ResetAll();
    VR::RegisterRecordingFile("carrec4");
    heapFrames = static_cast<CVehicleStateEachFrame*>(
        std::malloc(sizeof(frames)));
    std::memcpy(heapFrames, frames, sizeof(frames));
    VR::StreamingArray[0].pRecordingData =
        reinterpret_cast<uint8*>(heapFrames);
    VR::StreamingArray[0].RecordingDataSize = sizeof(frames);
    car = MakeCar(g_carStorage, &g_matrix);
    VR::StartPlaybackRecordedCar(car, 4, false, true);
    VR::PlaybackIndex[0] = 0x60;
    VR::PlaybackRunningTime[0] = 10000.0f;
    VR::SaveOrRetrieveDataForThisFrame();
    CHECK(VR::bPlaybackGoingOn[0]); // looped: still going
    CHECK(VR::PlaybackIndex[0] == 0);
    CHECK(VR::PlaybackRunningTime[0] == 0.0f);
    VR::bPlaybackLooped[0] = false;
    VR::PlaybackIndex[0] = 0x60;
    VR::PlaybackRunningTime[0] = 10000.0f;
    VR::SaveOrRetrieveDataForThisFrame();
    CHECK(!VR::bPlaybackGoingOn[0]);
    CHECK(car->AutoPilot.RecordingNumber == -1);
    CHECK(g_freeCalls == 1);

    // Load: fixed read length, zero-time truncation, smoothing.
    ResetAll();
    CVehicleStateEachFrame loadFrames[5] = {
        MakeFrame(0, 0, 0, 0), MakeFrame(100, 0, 0, 0),
        MakeFrame(999, 0, 0, 0), MakeFrame(300, 0, 0, 0),
        MakeFrame(0, 0, 0, 0)};
    FakeStream stream{reinterpret_cast<uint8*>(loadFrames),
                      sizeof(loadFrames)};
    VR::Load(reinterpret_cast<RwStream*>(&stream), 2,
             sizeof(loadFrames));
    CHECK(g_lastStreamReadLength == 9999999); // quirk
    CHECK(g_streamCloseCalls == 1);
    CHECK(VR::StreamingArray[2].RecordingDataSize ==
          4 * static_cast<int32>(sizeof(CVehicleStateEachFrame)));
    auto* loaded = reinterpret_cast<CVehicleStateEachFrame*>(
        VR::StreamingArray[2].pRecordingData);
    CHECK(loaded[1].TimeInRecording == 499); // (0+999)/2 trunc
    // Sequential: frame 2 averages the already-smoothed frame 1.
    CHECK(loaded[2].TimeInRecording == 399); // (499+300)/2 trunc
    // SmoothRecording direct + RemoveRecordingFile guards.
    VR::StreamingArray[2].FileNameNumber = 55;
    VR::StreamingArray[2].NumTimesUsed = 1;
    VR::RemoveRecordingFile(55); // in use: kept
    CHECK(VR::StreamingArray[2].pRecordingData != nullptr);
    VR::StreamingArray[2].NumTimesUsed = 0;
    VR::RemoveRecordingFile(55);
    CHECK(VR::StreamingArray[2].pRecordingData == nullptr);
    CHECK(g_lastRemoveModel == 2 + 0x649B);

    // RemoveAll / ShutDown / InitAtStartOfGame.
    ResetAll();
    VR::StreamingArray[0].pRecordingData =
        static_cast<uint8*>(std::malloc(0x20));
    VR::StreamingArray[1].pRecordingData =
        static_cast<uint8*>(std::malloc(0x20));
    VR::StreamingArray[1].NumTimesUsed = 2;
    VR::RemoveAllRecordingsThatArentUsed();
    CHECK(VR::StreamingArray[0].pRecordingData == nullptr);
    CHECK(VR::StreamingArray[1].pRecordingData != nullptr);
    VR::ShutDown(); // frees regardless of use count
    CHECK(VR::StreamingArray[1].pRecordingData == nullptr);
    VR::StreamingArray[3].pRecordingData = &dummy;
    VR::InitAtStartOfGame();
    CHECK(VR::StreamingArray[3].pRecordingData == nullptr);

    // RenderLineSegment indices + calls; Render is empty.
    ResetAll();
    int32 count = 4;
    VR::RenderLineSegment(count);
    CHECK(count == 0);
    CHECK(TempBufferRenderIndexList[0] == 0 &&
          TempBufferRenderIndexList[1] == 1 &&
          TempBufferRenderIndexList[2] == 1 &&
          TempBufferRenderIndexList[3] == 2 &&
          TempBufferRenderIndexList[4] == 2 &&
          TempBufferRenderIndexList[5] == 3);
    CHECK(g_im3dTransformCalls == 1 && g_im3dRenderCalls == 1);
    CHECK(g_lastIm3dCount == 6 && g_im3dEndCalls == 1);
    g_im3dTransformResult = nullptr;
    count = 3;
    VR::RenderLineSegment(count);
    CHECK(count == 0 && g_im3dRenderCalls == 1); // no render
    g_im3dTransformResult = reinterpret_cast<void*>(1);
    count = 1;
    VR::RenderLineSegment(count);
    CHECK(count == 0 && g_im3dTransformCalls == 2); // skipped
    VR::Render();

    if (failures == 0)
        std::printf("all vehicle recording tests passed\n");
    return failures ? 1 : 0;
}
