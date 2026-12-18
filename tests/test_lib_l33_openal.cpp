// Tes host L33_openal (alSource.c, 47 fungsi). Stub externals
// HANYA di file ini. Status: reversed, bukan verified.
#include "../source/library/openal/L33AlSource.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

using namespace gtasa_lib_l33;

static int g_fail = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-5)

// ---- stub externals ------------------------------------------------
static ALCdevice g_device;
static ALCcontext g_context;
static ALCdeviceFuncs g_funcs;
static bool g_hasContext = true;
static ALuint g_nextId = 1;
static std::map<UIntMap*, std::map<ALuint, void*>> g_maps;
static std::map<UIntMap*, std::vector<UIntMapEntry>> g_storage;

static void SyncMap(UIntMap* m) {
    auto& vec = g_storage[m];
    vec.clear();
    for (auto& kv : g_maps[m])
        vec.push_back({kv.first, {}, kv.second});
    m->array = vec.empty() ? nullptr : vec.data();
    m->size = static_cast<ALint>(vec.size());
    m->maxsize = m->size;
}

extern "C" {
ALboolean TrapALError = 0;
int LogLevel = 0;
int DefaultResampler = 0;
RWLock ThunkLock = {};
ALuint ThunkArraySize = 0;
ALuint* ThunkArray = nullptr;

ALCcontext* GetContextRef() {
    return g_hasContext ? &g_context : nullptr;
}
void ALCcontext_DecRef(ALCcontext*) {}
void* LookupUIntMapKey(UIntMap* m, ALuint k) {
    // Baca array seperti aslinya (ReleaseALSources men-null-kan value).
    for (ALint i = 0; i < m->size; i++)
        if (m->array[i].key == k)
            return m->array[i].value;
    return nullptr;
}
ALenum InsertUIntMapEntry(UIntMap* m, ALuint k, void* v) {
    g_maps[m][k] = v;
    SyncMap(m);
    return 0;
}
void* RemoveUIntMapKey(UIntMap* m, ALuint k) {
    auto it = g_maps[m].find(k);
    if (it == g_maps[m].end())
        return nullptr;
    void* v = it->second;
    g_maps[m].erase(it);
    SyncMap(m);
    return v;
}
ALenum NewThunkEntry(ALuint* id) {
    *id = g_nextId++;
    if (*id > gtasa_lib_l33::ThunkArraySize) {
        gtasa_lib_l33::ThunkArraySize = *id + 16;
        gtasa_lib_l33::ThunkArray = static_cast<ALuint*>(std::realloc(
            gtasa_lib_l33::ThunkArray, gtasa_lib_l33::ThunkArraySize * sizeof(ALuint)));
    }
    gtasa_lib_l33::ThunkArray[*id - 1] = *id;
    return 0;
}
void FreeThunkEntry(ALuint id) {
    // Mirrors the single L38 definition (0x2ec6f8): clear the
    // entry only when id-1 is in range.
    if (id - 1 < gtasa_lib_l33::ThunkArraySize)
        gtasa_lib_l33::ThunkArray[id - 1] = 0;
}
void al_print(const char*, const char*, const char*, ...) {}
void CalcSourceParams(ALsource*, const ALCcontext*) {}
void CalcNonAttnSourceParams(ALsource*, const ALCcontext*) {}
} // extern "C"

static void LockStub(void*) {}
static void UnlockStub(void*) {}
static ALint64 ClockStub(void*) { return 2000000000LL; }

static void ResetError() { g_context.LastError = 0; }
static ALenum Error() { return g_context.LastError; }
static ALsource* SourcePtr(ALuint id) {
    return static_cast<ALsource*>(
        LookupUIntMapKey(&g_context.SourceMap, id));
}

static ALbuffer g_buf1, g_buf2, g_bufBad;
static void MakeBuffer(ALbuffer* b, ALuint id, ALint freq,
                       ALint sampleLen) {
    std::memset(b, 0, sizeof(*b));
    b->Frequency = freq;
    b->SampleLen = sampleLen;
    b->FmtChannels = 0x1500;      // mono
    b->FmtType = 0x1402;          // short
    b->OriginalChannels = 0x1500;
    b->OriginalType = 0x1402;
    b->id = id;
    InsertUIntMapEntry(&g_device.BufferMap, id, b);
}

int main() {
    std::memset(&g_device, 0, sizeof(g_device));
    std::memset(&g_context, 0, sizeof(g_context));
    g_funcs.Lock = LockStub;
    g_funcs.Unlock = UnlockStub;
    g_funcs.GetClockTime = ClockStub;
    g_device.Funcs = &g_funcs;
    g_device.Connected = 1;
    g_device.Frequency = 44100;
    g_device.UpdateSize = 1024;
    g_device.NumAuxSends = 2;
    g_context.Device = &g_device;
    g_context.MaxActiveSources = 4;
    g_context.ActiveSources = static_cast<ALsource**>(
        std::calloc(4, sizeof(ALsource*)));
    MakeBuffer(&g_buf1, 100, 8000, 800);
    MakeBuffer(&g_buf2, 101, 8000, 400);
    MakeBuffer(&g_bufBad, 102, 44100, 100); // freq beda

    // Gen/Is/Delete + error
    ALuint src[2] = {0, 0};
    alGenSources(2, src);
    CHECK(src[0] && src[1] && src[0] != src[1]);
    CHECK(alIsSource(src[0]) == 1 && alIsSource(99999) == 0);
    ResetError();
    alGenSources(-1, src);
    CHECK(Error() == AL_INVALID_VALUE);
    ResetError();
    ALuint bad = 99999;
    alDeleteSources(1, &bad);
    CHECK(Error() == AL_INVALID_NAME && alIsSource(src[0]) == 1);
    ALuint extra = 0;
    alGenSources(1, &extra);
    alDeleteSources(1, &extra);
    CHECK(alIsSource(extra) == 0);
    g_hasContext = false;
    CHECK(alIsSource(src[0]) == 0);
    alGenSources(1, &extra); // tanpa context: diam
    g_hasContext = true;

    ALuint s = src[0];
    // Set/get f/fv/d
    ResetError();
    alSourcef(s, AL_GAIN, 0.5f);
    ALfloat fv = 0;
    alGetSourcef(s, AL_GAIN, &fv);
    CHECK(Error() == 0 && fv == 0.5f);
    alSourcef(s, AL_PITCH, 2.0f);
    ALdouble dv = 0;
    alGetSourcedSOFT(s, AL_PITCH, &dv);
    CHECK(dv == 2.0);
    alSourcedSOFT(s, AL_PITCH, 1.5);
    alGetSourcef(s, AL_PITCH, &fv);
    CHECK(fv == 1.5f);
    ResetError();
    alSourcef(s, AL_GAIN, -1.0f);
    CHECK(Error() == AL_INVALID_VALUE);
    ResetError();
    alSourcef(s, AL_POSITION, 1.0f); // vec3 bukan skalar
    CHECK(Error() == AL_INVALID_ENUM);
    ResetError();
    alSourcef(99999, AL_GAIN, 1.0f);
    CHECK(Error() == AL_INVALID_NAME);
    alSource3f(s, AL_POSITION, 1.0f, 2.0f, 3.0f);
    ALfloat pos[3] = {};
    alGetSourcefv(s, AL_POSITION, pos);
    CHECK(pos[0] == 1 && pos[1] == 2 && pos[2] == 3);
    ALfloat p1, p2, p3;
    alGetSource3f(s, AL_POSITION, &p1, &p2, &p3);
    CHECK(p1 == 1 && p2 == 2 && p3 == 3);
    ALdouble dpos[3] = {4, 5, 6};
    alSourcedvSOFT(s, AL_VELOCITY, dpos);
    ALdouble dvel[3] = {};
    alGetSourcedvSOFT(s, AL_VELOCITY, dvel);
    CHECK(dvel[0] == 4 && dvel[2] == 6);
    ALdouble dx, dy, dz;
    alSource3dSOFT(s, AL_DIRECTION, 0.0, 1.0, 0.0);
    alGetSource3dSOFT(s, AL_DIRECTION, &dx, &dy, &dz);
    CHECK(dy == 1.0);
    ResetError();
    alSourcefv(s, AL_GAIN, nullptr);
    CHECK(Error() == AL_INVALID_VALUE);
    ResetError();
    alGetSourcef(s, AL_GAIN, nullptr);
    CHECK(Error() == AL_INVALID_VALUE);
    // NaN lolos cek dua sisi (quirk TERAMATI), gagal satu sisi
    alSourcef(s, AL_CONE_INNER_ANGLE, std::nanf(""));
    alGetSourcef(s, AL_CONE_INNER_ANGLE, &fv);
    CHECK(std::isnan(fv));
    ResetError();
    alSourcef(s, AL_PITCH, std::nanf(""));
    CHECK(Error() == AL_INVALID_VALUE);
    alSourcef(s, AL_CONE_INNER_ANGLE, 360.0f);

    // Set/get i/iv/i64
    alSourcei(s, AL_LOOPING, 1);
    ALint iv = 0;
    alGetSourcei(s, AL_LOOPING, &iv);
    CHECK(iv == 1);
    ResetError();
    alSourcei(s, AL_LOOPING, 2);
    CHECK(Error() == AL_INVALID_VALUE);
    alSourcei(s, AL_LOOPING, 0);
    ALint ipos[3] = {7, 8, 9};
    alSourceiv(s, AL_POSITION, ipos);
    ALint iout[3] = {};
    alGetSourceiv(s, AL_POSITION, iout);
    CHECK(iout[0] == 7 && iout[2] == 9);
    ALint ix, iy, iz;
    alSource3i(s, AL_VELOCITY, 1, 2, 3);
    alGetSource3i(s, AL_VELOCITY, &ix, &iy, &iz);
    CHECK(ix == 1 && iz == 3);
    alSourcei64SOFT(s, AL_SOURCE_RELATIVE, 1);
    ALint64 i64 = 0;
    alGetSourcei64SOFT(s, AL_SOURCE_RELATIVE, &i64);
    CHECK(i64 == 1);
    ALint64 i64pos[3] = {10, 11, 12};
    alSourcei64vSOFT(s, AL_POSITION, i64pos);
    ALint64 i64out[3] = {};
    alGetSourcei64vSOFT(s, AL_POSITION, i64out);
    CHECK(i64out[0] == 10 && i64out[2] == 12);
    ALint64 ax, ay, az;
    alSource3i64SOFT(s, AL_VELOCITY, 1, 2, 3);
    alGetSource3i64SOFT(s, AL_VELOCITY, &ax, &ay, &az);
    CHECK(ax == 1 && az == 3);
    ResetError();
    alSourcei64SOFT(s, AL_LOOPING, 0x100000000LL); // tak muat int
    CHECK(Error() == AL_INVALID_VALUE);
    ResetError();
    alSourcei(s, AL_SOURCE_STATE, AL_PLAYING); // read-only
    CHECK(Error() == AL_INVALID_OPERATION);
    alGetSourcei(s, AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_INITIAL);
    alGetSourcei(s, AL_SOURCE_TYPE, &iv);
    CHECK(iv == AL_UNDETERMINED);

    // Buffer statis via AL_BUFFER
    ResetError();
    alSourcei(s, AL_BUFFER, 100);
    CHECK(Error() == 0 && g_buf1.ref == 1);
    alGetSourcei(s, AL_SOURCE_TYPE, &iv);
    CHECK(iv == AL_STATIC);
    alGetSourcei(s, AL_BUFFER, &iv);
    CHECK(iv == 100);
    alGetSourcei(s, AL_BUFFERS_QUEUED, &iv);
    CHECK(iv == 1);
    ResetError();
    ALuint qb[1] = {101};
    alSourceQueueBuffers(s, 1, qb); // statis: tolak
    CHECK(Error() == AL_INVALID_OPERATION);
    alSourcei(s, AL_BUFFER, 0);
    CHECK(g_buf1.ref == 0);
    alGetSourcei(s, AL_SOURCE_TYPE, &iv);
    CHECK(iv == AL_UNDETERMINED);
    ResetError();
    alSourcei(s, AL_BUFFER, 99999);
    CHECK(Error() == AL_INVALID_VALUE);

    // Queue streaming + error format/invalid (queue utuh)
    ALuint q2[2] = {100, 101};
    ResetError();
    alSourceQueueBuffers(s, 2, q2);
    CHECK(Error() == 0 && g_buf1.ref == 1 && g_buf2.ref == 1);
    alGetSourcei(s, AL_SOURCE_TYPE, &iv);
    CHECK(iv == AL_STREAMING);
    alGetSourcei(s, AL_BUFFERS_QUEUED, &iv);
    CHECK(iv == 2);
    ResetError();
    ALuint qbad[1] = {102};
    alSourceQueueBuffers(s, 1, qbad);
    CHECK(Error() == AL_INVALID_OPERATION && g_bufBad.ref == 0);
    alGetSourcei(s, AL_BUFFERS_QUEUED, &iv);
    CHECK(iv == 2);
    ResetError();
    ALuint qinv[1] = {99999};
    alSourceQueueBuffers(s, 1, qinv);
    CHECK(Error() == AL_INVALID_NAME);
    ResetError();
    alSourceQueueBuffers(s, -1, q2);
    CHECK(Error() == AL_INVALID_VALUE);
    alSourceQueueBuffers(s, 0, q2); // no-op
    // Unqueue sebelum processed: tolak
    ALuint unq[2] = {0, 0};
    ResetError();
    alSourceUnqueueBuffers(s, 1, unq);
    CHECK(Error() == AL_INVALID_VALUE);

    // Play/Pause/Stop/Rewind (+v)
    ResetError();
    alSourcePlay(s);
    CHECK(Error() == 0);
    alGetSourcei(s, AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_PLAYING);
    CHECK(g_context.ActiveSourceCount == 1);
    // Offset saat playing: 0.05 dtk * 8000 = 400 sampel
    alSourcef(s, AL_SEC_OFFSET, 0.05f);
    alGetSourcei(s, AL_SAMPLE_OFFSET, &iv);
    CHECK(iv == 400);
    ALdouble offs[2] = {};
    GetSourceOffsets(SourcePtr(s), AL_SAMPLE_OFFSET, offs, 0.0);
    CHECK(offs[0] == 400 && offs[1] == 400);
    alGetSourcefv(s, AL_SAMPLE_OFFSET_LATENCY_SOFT_1032,
                  reinterpret_cast<ALfloat*>(offs));
    ALfloat lat[2] = {};
    alGetSourcefv(s, AL_SAMPLE_OFFSET_LATENCY_SOFT_1032, lat);
    CHECK(lat[0] == 400);
    ALdouble seclat[2] = {};
    alGetSourcedvSOFT(s, AL_SEC_OFFSET_LATENCY_SOFT, seclat);
    CHECK_NEAR(seclat[0], 0.05);
    CHECK_NEAR(seclat[1], 2.0); // clock stub 2e9 ns
    ALint64 samplat[2] = {};
    alGetSourcei64vSOFT(s, AL_SAMPLE_OFFSET_LATENCY_SOFT, samplat);
    CHECK(samplat[0] == (400LL << 32));
    CHECK(samplat[1] == 2000000000LL);
    alSourcePause(s);
    alGetSourcei(s, AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_PAUSED);
    ALuint both[2] = {s, src[1]};
    alSourcePlayv(2, both); // src[1] tanpa buffer -> STOPPED
    alGetSourcei(s, AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_PLAYING);
    alGetSourcei(src[1], AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_STOPPED);
    alSourcePausev(1, &s);
    alSourceStop(s);
    alGetSourcei(s, AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_STOPPED);
    alGetSourcei(s, AL_BUFFERS_PROCESSED, &iv);
    CHECK(iv == 2);
    // Unqueue sesudah stop
    ResetError();
    alSourceUnqueueBuffers(s, 2, unq);
    CHECK(Error() == 0 && unq[0] == 100 && unq[1] == 101);
    CHECK(g_buf1.ref == 0 && g_buf2.ref == 0);
    alGetSourcei(s, AL_BUFFERS_QUEUED, &iv);
    CHECK(iv == 0);
    ResetError();
    alSourcePlayv(-1, both);
    CHECK(Error() == AL_INVALID_VALUE);
    ResetError();
    ALuint badsrc[1] = {99999};
    alSourceStopv(1, badsrc);
    CHECK(Error() == AL_INVALID_NAME);
    alSourceRewindv(1, &s);
    alGetSourcei(s, AL_SOURCE_STATE, &iv);
    CHECK(iv == AL_INITIAL);
    alSourceRewind(s);

    // ApplyOffset langsung: byte offset mono16 = 2 byte/sampel
    alSourceQueueBuffers(s, 2, q2);
    ALsource* sp = SourcePtr(s);
    sp->OffsetType = AL_BYTE_OFFSET;
    sp->Offset = 2000.0; // 1000 sampel -> buffer2 posisi 200
    CHECK(ApplyOffset(sp) == 1);
    CHECK(sp->BuffersPlayed == 1 && sp->position == 200);
    CHECK(sp->Offset == -1.0);
    sp->OffsetType = AL_SAMPLE_OFFSET;
    sp->Offset = 99999.0; // di luar queue
    CHECK(ApplyOffset(sp) == 0);
    sp->OffsetType = 0x9999;
    sp->Offset = 0.0;
    CHECK(ApplyOffset(sp) == 0 && sp->Offset == -1.0);
    // Looping menghalangi unqueue
    alSourcePlay(s);
    alSourceStop(s);
    alSourcei(s, AL_LOOPING, 1);
    ResetError();
    alSourceUnqueueBuffers(s, 1, unq);
    CHECK(Error() == AL_INVALID_VALUE);
    alSourcei(s, AL_LOOPING, 0);
    alGetSourcei(s, AL_BUFFERS_PROCESSED, &iv);
    CHECK(iv == 2);

    // Aux send + direct filter (slot/filter stub manual)
    static ALeffectslot slot;
    static ALfilter filter;
    std::memset(&slot, 0, sizeof(slot));
    slot.id = 200;
    InsertUIntMapEntry(&g_context.EffectSlotMap, 200, &slot);
    std::memset(&filter, 0, sizeof(filter));
    filter.Gain = 0.25f;
    filter.GainHF = 0.75f;
    filter.id = 201;
    InsertUIntMapEntry(&g_device.FilterMap, 201, &filter);
    ALint aux[3] = {200, 1, 201};
    ResetError();
    alSourceiv(s, AL_AUXILIARY_SEND_FILTER, aux);
    CHECK(Error() == 0 && slot.ref == 1);
    CHECK(sp->Send[1].Gain == 0.25f && sp->Send[1].GainHF == 0.75f);
    ALint auxBad[3] = {200, 9, 201}; // send di luar NumAuxSends
    ResetError();
    alSourceiv(s, AL_AUXILIARY_SEND_FILTER, auxBad);
    CHECK(Error() == AL_INVALID_VALUE);
    alSourcei(s, AL_DIRECT_FILTER, 201);
    CHECK(sp->DirectGain == 0.25f);
    alSourcei(s, AL_DIRECT_FILTER, 0);
    CHECK(sp->DirectGain == 1.0f);

    // ReleaseALSources: semua source bebas, map kosong
    ReleaseALSources(&g_context);
    CHECK(alIsSource(s) == 0 && alIsSource(src[1]) == 0);
    CHECK(g_buf1.ref == 0 && g_buf2.ref == 0 && slot.ref == 0);

    if (g_fail == 0)
        std::printf("OK test_lib_l33_openal\n");
    return g_fail ? 1 : 0;
}
