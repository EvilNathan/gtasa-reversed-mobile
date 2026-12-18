// Tes host L34_openal. Stub externals HANYA di file ini.
#include "../source/library/openal/L34AlBufferFilter.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++g_fail; } } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// ---- Stub externals ----
static ALCdevice g_device;
static ALCcontext g_context;
static bool g_hasContext = true;
static ALuint g_nextId = 1;
static std::map<ALuint, void *> g_thunks;
extern "C" {
ALCcontext *GetContextRef() { return g_hasContext ? &g_context : nullptr; }
void ALCcontext_DecRef(ALCcontext *) {}
ALenum NewThunkEntry(ALuint *id) { *id = g_nextId++; g_thunks[*id] = nullptr; return 0; }
void FreeThunkEntry(ALuint id) { g_thunks.erase(id); } // 0x2ec6f8; no DeleteThunkEntry symbol in the original
static std::map<L34UIntMap *, std::map<ALuint, void *>> g_maps;
static void SyncMap(L34UIntMap *m) {
    static std::map<L34UIntMap *, std::vector<L34UIntMapEntry>> storage;
    auto &vec = storage[m];
    vec.clear();
    for (auto &kv : g_maps[m]) vec.push_back({kv.first, 0, kv.second});
    m->Entries = vec.empty() ? nullptr : vec.data();
    m->Size = (ALint)vec.size();
}
ALenum InsertUIntMapEntry(L34UIntMap *m, ALuint k, void *v) {
    g_maps[m][k] = v; SyncMap(m); return 0;
}
void *LookupUIntMapKey(L34UIntMap *m, ALuint k) {
    auto it = g_maps[m].find(k);
    return it == g_maps[m].end() ? nullptr : it->second;
}
void *RemoveUIntMapKey(L34UIntMap *m, ALuint k) {
    auto it = g_maps[m].find(k);
    if (it == g_maps[m].end()) return nullptr;
    void *v = it->second; g_maps[m].erase(it); SyncMap(m); return v;
}
}
static void ResetError() { g_context.LastError.store(0); }
static int Error() { return g_context.LastError.load(); }

int main() {
    memset(&g_device, 0, sizeof(g_device));
    g_context.LastError.store(0);
    g_context.Device = &g_device;

    // Tabel format
    CHECK(ChannelsFromFmt(0x1500) == 1 && ChannelsFromFmt(0x1506) == 8);
    CHECK(ChannelsFromUserFmt(0x1503) == 4 && ChannelsFromUserFmt(0x9999) == 0);
    CHECK(BytesFromFmt(0x1400) == 1 && BytesFromFmt(0x1402) == 2 &&
          BytesFromFmt(0x1406) == 4 && BytesFromFmt(0x1401) == 0);
    CHECK(BytesFromUserFmt(0x1407) == 8 && BytesFromUserFmt(0x1408) == 3 &&
          BytesFromUserFmt(0x140C) == 0);

    // Gen/Is/Delete buffer + error
    ALuint bufs[2] = {0, 0};
    alGenBuffers(2, bufs);
    CHECK(bufs[0] && bufs[1] && bufs[0] != bufs[1]);
    CHECK(alIsBuffer(bufs[0]) == 1 && alIsBuffer(0) == 1 && alIsBuffer(99999) == 0);
    ResetError(); alGenBuffers(-1, bufs); CHECK(Error() == 0xA003);
    ResetError(); ALuint bad = 99999; alDeleteBuffers(1, &bad);
    CHECK(Error() == 0xA001 && alIsBuffer(bufs[0]) == 1); // dua fase

    // alBufferData mono16 -> get param
    int16_t pcm[4] = {0, 16384, -16384, 32767};
    ResetError();
    alBufferData(bufs[0], 0x1101, pcm, sizeof(pcm), 8000);
    CHECK(Error() == 0);
    ALint iv = 0;
    alGetBufferi(bufs[0], 0x2001, &iv); CHECK(iv == 8000);
    alGetBufferi(bufs[0], 0x2002, &iv); CHECK(iv == 16);
    alGetBufferi(bufs[0], 0x2003, &iv); CHECK(iv == 1);
    alGetBufferi(bufs[0], 0x2004, &iv); CHECK(iv == 8);
    alGetBufferi(bufs[0], 0x200A, &iv); CHECK(iv == 4);
    ALfloat fv = 0;
    alGetBufferf(bufs[0], 0x200B, &fv); CHECK_NEAR(fv, 4.0f / 8000.0f);
    ResetError(); alGetBufferi(bufs[0], 0x2005, &iv); CHECK(Error() == 0xA002);
    ResetError(); alBufferData(bufs[0], 0x9999, pcm, 8, 8000); CHECK(Error() == 0xA002);
    ResetError(); alBufferData(bufs[0], 0x1101, pcm, 7, 8000); CHECK(Error() == 0xA003);

    // Loop points
    ALint loop[2] = {1, 3};
    ResetError(); alBufferiv(bufs[0], 0x2015, loop); CHECK(Error() == 0);
    ALint loopOut[2] = {0, 0};
    alGetBufferiv(bufs[0], 0x2015, loopOut);
    CHECK(loopOut[0] == 1 && loopOut[1] == 3);
    ALint badLoop[2] = {3, 99};
    ResetError(); alBufferiv(bufs[0], 0x2015, badLoop); CHECK(Error() == 0xA003);
    ResetError(); alBufferf(bufs[0], 0x2001, 1.0f); CHECK(Error() == 0xA002);
    ResetError(); alBufferfv(bufs[0], 0x2001, nullptr); CHECK(Error() == 0xA003);

    // SubData: ganti sampel ke-1
    int16_t sub = -32768;
    ResetError(); alBufferSubDataSOFT(bufs[0], 0x1101, &sub, 2, 2);
    CHECK(Error() == 0);
    ResetError(); alBufferSubDataSOFT(bufs[0], 0x1103, &sub, 0, 2);
    CHECK(Error() == 0xA002); // format tak sama dengan asli

    // SamplesSOFT round-trip float
    float fin[2] = {0.5f, -0.5f};
    ResetError();
    alBufferSamplesSOFT(bufs[1], 44100, 0x10010, 2, 0x1500, 0x1406, fin);
    CHECK(Error() == 0);
    float fout[2] = {0, 0};
    alGetBufferSamplesSOFT(bufs[1], 0, 2, 0x1500, 0x1406, fout);
    CHECK_NEAR(fout[0], 0.5f); CHECK_NEAR(fout[1], -0.5f);
    float one = 0.25f;
    alBufferSubSamplesSOFT(bufs[1], 1, 1, 0x1500, 0x1406, &one);
    alGetBufferSamplesSOFT(bufs[1], 0, 2, 0x1500, 0x1406, fout);
    CHECK_NEAR(fout[1], 0.25f);
    ResetError();
    alBufferSamplesSOFT(bufs[1], 44100, 0x10010, 2, 0x1500, 0x140A, fin);
    CHECK(Error() == 0xA002); // tipe mulaw ditolak di SamplesSOFT
    ResetError();
    alGetBufferSamplesSOFT(bufs[1], 1, 5, 0x1500, 0x1406, fout);
    CHECK(Error() == 0xA003);

    CHECK(alIsBufferFormatSupportedSOFT(0x1101) == 1);
    CHECK(alIsBufferFormatSupportedSOFT(0x1204) == 1);
    CHECK(alIsBufferFormatSupportedSOFT(0x10010) == 1);
    CHECK(alIsBufferFormatSupportedSOFT(0x10006) == 0);
    CHECK(alIsBufferFormatSupportedSOFT(0x1300) == 0);

    // ConvertData langsung
    int16_t s16[2]; uint8_t u8[2] = {255, 0};
    ConvertData(s16, 0x1402, u8, 0x1401, 1, 2);
    CHECK(s16[0] == 127 << 8 && s16[1] == -32768);
    float fl[1]; int16_t smax = 32767;
    ConvertData(fl, 0x1406, &smax, 0x1402, 1, 1); CHECK_NEAR(fl[0], 1.0f);
    float over = 2.0f;
    ConvertData(s16, 0x1402, &over, 0x1406, 1, 1); CHECK(s16[0] == 32767);
    uint8_t mu[1]; int16_t zero = 0;
    ConvertData(mu, 0x140A, &zero, 0x1402, 1, 1);
    int16_t muBack[1];
    ConvertData(muBack, 0x1402, mu, 0x140A, 1, 1);
    CHECK(std::abs(muBack[0]) < 200);
    uint8_t alaw[1];
    ConvertData(alaw, 0x140B, &zero, 0x1402, 1, 1);
    ConvertData(muBack, 0x1402, alaw, 0x140B, 1, 1);
    CHECK(std::abs(muBack[0]) < 200);

    // IMA4 encode->decode blok 65 sampel mono
    int16_t imaIn[65], imaOut[65];
    for (int i = 0; i < 65; ++i) imaIn[i] = (int16_t)(i * 100); // mulai 0: predictor awal 0 TERAMATI
    uint8_t imaBlock[36];
    ALint pred = 0, idx = 0;
    EncodeIMA4Block(imaBlock, imaIn, &pred, &idx, 1);
    DecodeIMA4Block(imaOut, imaBlock, 1);
    int maxErr = 0;
    for (int i = 0; i < 65; ++i)
        maxErr = std::max(maxErr, std::abs((int)imaIn[i] - imaOut[i]));
    CHECK(maxErr < 3000);
    // ConvertData IMA4
    uint8_t imaConv[36];
    ConvertData(imaConv, 0x140C, imaIn, 0x1402, 1, 65);
    int16_t imaConvOut[65];
    ConvertData(imaConvOut, 0x1402, imaConv, 0x140C, 1, 65);
    CHECK(std::abs((int)imaConvOut[64] - imaIn[64]) < 3000);

    // Filter
    ALuint flt = 0;
    alGenFilters(1, &flt);
    CHECK(flt && alIsFilter(flt) == 1 && alIsFilter(0) == 1);
    ALint type = -1;
    alGetFilteri(flt, 0x8001, &type); CHECK(type == 0);
    ResetError(); alFilterf(flt, 1, 0.5f); CHECK(Error() == 0xA002); // null
    alFilteri(flt, 0x8001, 1);
    alGetFilteri(flt, 0x8001, &type); CHECK(type == 1);
    ALfloat gain = 0;
    alGetFilterf(flt, 1, &gain); CHECK_NEAR(gain, 1.0f);
    alFilterf(flt, 1, 0.5f);
    alFilterf(flt, 2, 0.25f);
    alGetFilterf(flt, 2, &gain); CHECK_NEAR(gain, 0.25f);
    ResetError(); alFilterf(flt, 1, 1.5f); CHECK(Error() == 0xA003);
    ResetError(); alFilteri(flt, 0x8001, 2); CHECK(Error() == 0xA003);
    ALint typeVal = 0;
    alFilteriv(flt, 0x8001, &typeVal);
    alGetFilteriv(flt, 0x8001, &type); CHECK(type == 0);
    CHECK_NEAR(lpCoeffCalc(1.0f, 0.5f), 0.0f);
    CHECK(lpCoeffCalc(0.5f, 0.5f) > 0.0f && lpCoeffCalc(0.5f, 0.5f) < 1.0f);
    ResetError(); alDeleteFilters(1, &flt); CHECK(Error() == 0);
    CHECK(alIsFilter(flt) == 0);

    // Tanpa konteks: diam
    g_hasContext = false;
    CHECK(alIsBuffer(bufs[0]) == 0);
    alGenBuffers(1, bufs);
    g_hasContext = true;

    // Release (map langsung)
    ReleaseALBuffers(&g_device);
    alDeleteBuffers(0, bufs); // n=0 aman
    ReleaseALFilters(&g_device);

    if (g_fail) { printf("test_lib_l34_openal: %d FAIL\n", g_fail); return 1; }
    printf("test_lib_l34_openal: OK\n");
    return 0;
}
