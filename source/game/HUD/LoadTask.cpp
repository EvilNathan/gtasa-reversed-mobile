// LoadTask — see LoadTask.h. Reimplemented from the arm64
// disassembly of the locked target build (0x3388E0 and
// 0x338A7C). Status: reversed, NOT verified on device.
// Quirks of the original are preserved and marked.
//
// Externals (TERAMATI via PLT/GOT relocations):
// - ZIPFile::Find(const char*) 0x326A30, virtual slot 0
//   (DWARF vtable_elem_location 0, _ZTV7ZIPFile+0x10);
//   not reversed yet (ledger unmapped).
// - ZIPFile::ReadExisting(void*, int, void*, uint32)
//   0x326C1C, void (DWARF); not reversed yet.
// - OS_FileOpen 0x31B7CC / OS_FileClose 0x31C04C (ledger
//   unmapped), OS_FileRead 0x31C190 (hooked-in-samptest);
//   none reversed yet.
// - CFileMgr::Seek 0x4D2CDC, CAEMP3Decoder::
//   DecodeEntireFile 0x3390DC and both OALBuffer ctors
//   0x339DE8/0x339E88 are already reversed and reached
//   through their canonical declarations (Seek/OALBuffer)
//   or an asm label (DecodeEntireFile, because
//   AEMP3Decoder.h cannot be included together with
//   AEMP3BankLoader.h — conflicting OALBase/OALBuffer
//   stand-ins in AEStreamingChannel.h).
// - Globals bankInfo 0x8BE308, soundInfoFile 0x8BE318,
//   killLoaderThread 0x8BE330, LoadTask::lastZIP
//   0x8BE338 and lastHandle 0x8BE340 are defined in
//   Audio/AEMP3BankLoader.cpp (reversed TU).

#include "LoadTask.h"

#include <cstdio>
#include <cstdlib>

// --- Externals (original mangled names) ---

enum OSFileAccessType : int32;

int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name,
                  OSFileAccessType access); // 0x31B7CC
int32 OS_FileClose(void* handle);           // 0x31C04C
int32 OS_FileRead(void* handle, void* buffer,
                  int32 size); // 0x31C190

void ZipReadExisting(ZIPFile* zip, void* handle, int32 entry,
                     void* data, uint32 size)
    asm("_ZN7ZIPFile12ReadExistingEPviS0_j"); // 0x326C1C

uint8* DecodeEntireFile(uint8* data, uint32 size,
                        uint32* decodedSize, uint32* channels,
                        uint32* sampleRate, uint32* lengthMs)
    asm("_ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_");

namespace {

// ZIPFile layout as used here (DWARF LIBZipFile.h:10,
// size 0x128; AEMP3BankLoader.h's ZIPFile is opaque, so
// access goes through this cast, same as
// AEMP3TrackLoader.cpp): vptr +0x00 with Find at slot 0,
// entries OSArray +0x08 (dataPtr +0x10), filename +0x18
// (the OS_FileOpen name argument, TERAMATI; its declared
// type/bounds are BELUM TERBUKTI).
struct ZipEntryLayout {
    uint32 offset;  // 0x00
    uint32 length;  // 0x04
    char* filename; // 0x08
};
VALIDATE_SIZE(ZipEntryLayout, 0x10);
VALIDATE_OFFSET(ZipEntryLayout, length, 0x4);

struct ZIPFileLayout {
    void* vptr;                       // 0x00
    OSArray<ZipEntryLayout> entries;  // 0x08
    char filename[1];                 // 0x18
};
VALIDATE_OFFSET(ZIPFileLayout, entries, 0x8);
VALIDATE_OFFSET(ZIPFileLayout, filename, 0x18);

ZIPFileLayout* Layout(ZIPFile* zip) {
    return reinterpret_cast<ZIPFileLayout*>(zip);
}

int ZipFind(ZIPFile* zip, const char* path) {
    using FindFn = int (*)(ZIPFile*, const char*);
    void** vtbl = *reinterpret_cast<void***>(zip);
    return reinterpret_cast<FindFn>(vtbl[0])(zip, path);
}

// Bank number within its pack file (name INFERENSI; the
// thresholds/subtractions are TERAMATI and identical in
// the .mp3 and .wav attempts). Signed comparisons, so a
// negative bankId passes through unchanged.
int32 BankInPack(int32 bankId) {
    if (bankId > 0x2B1)
        return bankId - 0x2B2;
    if (bankId > 0x27D)
        return bankId - 0x27E;
    if (bankId > 0x1AC)
        return bankId - 0x1AD;
    if (bankId > 0x19A)
        return bankId - 0x19B;
    if (bankId > 0x16C)
        return bankId - 0x16D;
    if (bankId > 0x92)
        return bankId - 0x93;
    if (bankId > 0x8F)
        return bankId - 0x90;
    if (bankId > 6)
        return bankId - 7;
    return bankId;
}

// arm64 udiv by zero yields 0 (TERAMATI semantics); the
// original divides by values it never checks (WAV sample
// rate, frequency, info.Frequency), so keep that instead
// of trapping/UB on the host.
uint32 UDiv(uint32 a, uint32 b) { return b ? a / b : 0; }

// MP3 silence trim, transcribed literally (TERAMATI):
// samples are int16, `size` is the remaining byte count.
// Leading samples in [-2047, 2047] are skipped while at
// least 1025 bytes remain, then the cursor steps back
// while consecutive samples share a sign (this can walk
// before the first sample if every sample back to the
// start is same-signed — quirk, preserved), then
// trailing quiet samples are cut from `size` under the
// same 1025-byte floor. Reads past the logical end
// (samples[1], the step-back) happen exactly as in the
// original when the data is short/quiet.
void TrimSilence(int16*& samples, uint32& size) {
    int32 sample = samples[0];
    if (sample >= -0x7FF) {
        for (;;) {
            if (size < 0x401)
                break;
            if (static_cast<int16>(sample) >= 0x800)
                break;
            ++samples;
            sample = *samples;
            size -= 2;
            if (sample <= -0x800)
                break;
        }
    }
    if (samples[1] * static_cast<int16>(sample) >= 1) {
        for (;;) {
            const int32 prev = *--samples;
            size += 2;
            const int32 product =
                static_cast<int16>(sample) * prev;
            sample = prev;
            if (product <= 0)
                break;
        }
    }
    if (size >= 0x401) {
        const uint32 last = size / 2 - 1;
        const uint32 v =
            (static_cast<uint16>(samples[last]) + 0x7FF) &
            0xFFFF;
        if (v <= 0xFFE) {
            const int16* cursor = samples + last - 1;
            for (;;) {
                const uint32 s =
                    static_cast<uint16>(*cursor--);
                size -= 2;
                if (size < 0x401)
                    break;
                if (((s + 0x7FF) & 0xFFFF) >= 0xFFF)
                    break;
            }
        }
    }
}

} // namespace

// 0x3388E0. Single sound (soundId != -1): TryLoadSound's
// result is ignored and the SoundData is appended either
// way (quirk). Whole bank: appends from index 0 until
// TryLoadSound fails, checking killLoaderThread only
// after each append, so a kill request still lets the
// in-flight sound land (quirk). result.Add is the
// inlined OSArray growth from OALSource.h (TERAMATI).
void LoadTask_Load(LoadTask* self) {
    if (self->soundId != -1) {
        SoundData sound;
        LoadTask_TryLoadSound(self, self->soundId, sound);
        self->result.Add(sound);
        return;
    }
    for (int32 i = 0;; ++i) {
        SoundData sound;
        if (!LoadTask_TryLoadSound(self, i, sound))
            break;
        self->result.Add(sound);
        if (killLoaderThread)
            break;
    }
}

// 0x338A7C. See LoadTask.h for the quirk list. `out` is
// partially initialised first (buffer/frequency/length/
// info.BankOffset zeroed, channels = 1; the rest of info
// is left as the caller had it until the SOUNDINF read).
bool LoadTask_TryLoadSound(LoadTask* self, int soundIndex,
                           SoundData& out) {
    out.buffer = nullptr;
    out.frequency = 0;
    out.channels = 1;
    out.length = 0;
    out.info.BankOffset = 0;

    if (!self->fromZIP) {
        // No pack file: existence is all that is reported.
        // bankId is not bounds-checked (quirk).
        return bankInfo.dataPtr[self->bankId].numSounds >
               soundIndex;
    }

    char path[0x100];
    std::snprintf(path, sizeof(path),
                  "Bank_%03d/sound_%03d.mp3",
                  BankInPack(self->bankId) + 1, soundIndex + 1);
    int32 entry = ZipFind(self->fromZIP, path);
    bool isMp3 = true;
    if (entry == -1) {
        std::snprintf(path, sizeof(path),
                      "Bank_%03d/sound_%03d.wav",
                      BankInPack(self->bankId) + 1,
                      soundIndex + 1);
        entry = ZipFind(self->fromZIP, path);
        isMp3 = false;
        if (entry == -1)
            return false;
    }

    // Cache the open pack file across tasks. The open
    // result is ignored and lastZIP is updated even if it
    // failed (quirk); a same-ZIP task never reopens, even
    // if lastHandle is null.
    if (LoadTask::lastZIP != self->fromZIP) {
        if (LoadTask::lastHandle)
            OS_FileClose(LoadTask::lastHandle);
        OS_FileOpen(static_cast<OSFileDataArea>(0),
                    &LoadTask::lastHandle,
                    Layout(self->fromZIP)->filename,
                    static_cast<OSFileAccessType>(0));
        LoadTask::lastZIP = self->fromZIP;
    }

    const uint32 entryLength =
        Layout(self->fromZIP)->entries.dataPtr[entry].length;
    if (entryLength == 0)
        return true; // success with a null buffer (quirk)

    LoadTask::lastZIP = self->fromZIP; // stored again
    uint8* data =
        static_cast<uint8*>(std::malloc(entryLength));
    ZipReadExisting(self->fromZIP, LoadTask::lastHandle,
                    entry, data, entryLength);

    uint32 decodedSize = 0;
    uint8* decoded;
    if (isMp3) {
        decoded = DecodeEntireFile(data, entryLength,
                                   &decodedSize,
                                   &out.channels,
                                   &out.frequency,
                                   &out.length);
    } else {
        // Raw WAV: 44-byte header assumed, sample rate at
        // +0x18, data chunk size at +0x28, no validation
        // (quirk). Length is chunkSize * 500 / rate (ms
        // at 16-bit mono byte rate, INFERENSI).
        out.channels = 1;
        out.frequency =
            *reinterpret_cast<const uint32*>(data + 0x18);
        decodedSize =
            *reinterpret_cast<const uint32*>(data + 0x28);
        out.length = UDiv(decodedSize * 500, out.frequency);
        decoded = data + 0x2C;
    }

    // tSound info from SOUNDINF.DAT; seek/read results
    // are ignored (quirk).
    CFileMgr::Seek(
        soundInfoFile,
        bankInfo.dataPtr[self->bankId].soundInfoOffset +
            soundIndex * 12,
        0);
    OS_FileRead(reinterpret_cast<void*>(soundInfoFile),
                &out.info, 12);

    uint8* samples = decoded;
    if (isMp3 &&
        (out.info.LoopStartOffset >= 0 || out.length <= 999)) {
        int16* pcm = reinterpret_cast<int16*>(decoded);
        TrimSilence(pcm, decodedSize);
        samples = reinterpret_cast<uint8*>(pcm);
        // Length is recomputed from the trimmed size even
        // if nothing was trimmed (quirk).
        out.length = UDiv(decodedSize * 500, out.frequency);
    }

    if (out.info.LoopStartOffset >= 1) {
        // Split at the loop point: the first segment is
        // passed as the ctor's data/size and the rest as
        // preloopData/preloopSize (argument order
        // TERAMATI; see OALBuffer.cpp for where each part
        // is uploaded). All arithmetic wraps in uint32.
        const uint32 loopBytes =
            UDiv(out.frequency *
                     static_cast<uint32>(
                         out.info.LoopStartOffset),
                 out.info.Frequency) *
            out.channels * 2;
        out.buffer = new OALBuffer(samples, loopBytes,
                                   samples + loopBytes,
                                   decodedSize - loopBytes,
                                   out.frequency,
                                   out.channels);
    } else {
        out.buffer = new OALBuffer(samples, decodedSize,
                                   out.frequency,
                                   out.channels);
    }

    if (isMp3)
        std::free(decoded); // original pointer, not trimmed
    std::free(data);
    return true;
}
