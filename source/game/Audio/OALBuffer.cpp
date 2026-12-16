// OALBuffer -- see OALBuffer.h. Reimplemented from the
// arm64 disassembly of the locked target build
// (0x339DE8..0x33A0EC). Status: reversed, NOT yet verified
// on device. Quirks of the original are preserved and
// marked as such.

#include "OALBuffer.h"

#include <cstdlib>
#include <cstring>

// --- Externals (original names; not reversed here) ---
// OpenAL entry points are defined in the original binary
// itself (alGenBuffers 0x2EE240, alDeleteBuffers 0x2EE554,
// alBufferData 0x2EE86C); ~OALBase and the OALBase statics
// belong to the not-yet-reversed OALBase (declared in
// OALSource.h, reused via OALBuffer.h).
extern "C" {
void alGenBuffers(int n, uint32* buffers);
void alDeleteBuffers(int n, const uint32* buffers);
void alBufferData(uint32 buffer, int format, const void* data,
                  uint32 size, uint32 frequency);
}

namespace {
constexpr int AL_FORMAT_MONO16 = 0x1101;
constexpr int AL_FORMAT_STEREO16 = 0x1103;
} // namespace

// 0x339DE8. Base ctor (inlined) sets refCount = 1 and
// increments OALBase::livingCount. Quirks: bufferId is not
// initialised before alGenBuffers writes it; any channel
// count other than exactly 1 (including 0) selects stereo.
OALBuffer::OALBuffer(void* data, uint32 size, uint32 frequency,
                     uint32 channels)
    : preloopBufferId(0) {
    alGenBuffers(1, &bufferId);
    alBufferData(bufferId,
                 channels == 1 ? AL_FORMAT_MONO16
                               : AL_FORMAT_STEREO16,
                 data, size, frequency);
    bufferSize = size;
}

// 0x339E88. One alGenBuffers(2) fills bufferId and
// preloopBufferId (contiguous at 0x0C/0x10). Note the
// assignment TERAMATI in the disassembly: the main data
// goes into preloopBufferId and the preloop data into
// bufferId. Quirks: a preloopSize of at most 399 is tiled
// four times into a malloc'd copy (4 * preloopSize, 32-bit
// wrap, no malloc-failure check) and uploaded at that
// size, while 400+ uploads the preloop data as-is;
// bufferSize is preloopSize + size (not the tiled size),
// wrapping in 32 bits.
OALBuffer::OALBuffer(void* data, uint32 size, void* preloopData,
                     uint32 preloopSize, uint32 frequency,
                     uint32 channels) {
    const int format = channels == 1 ? AL_FORMAT_MONO16
                                     : AL_FORMAT_STEREO16;
    alGenBuffers(2, &bufferId);
    alBufferData(preloopBufferId, format, data, size, frequency);
    if (preloopSize > 399) {
        alBufferData(bufferId, format, preloopData, preloopSize,
                     frequency);
    } else {
        const uint32 tiledSize = 4 * preloopSize;
        char* tiled = static_cast<char*>(std::malloc(tiledSize));
        for (uint32 i = 0; i < 4; ++i)
            std::memcpy(tiled + i * preloopSize, preloopData,
                        preloopSize);
        alBufferData(bufferId, format, tiled, tiledSize,
                     frequency);
        std::free(tiled);
    }
    bufferSize = preloopSize + size;
}

// 0x339FEC (deleting dtor 0x33A06C). Quirks: bufferId is
// deleted unconditionally (even when 0), preloopBufferId
// only when nonzero; both are zeroed afterwards, while
// bufferSize is left untouched. The base destructor
// (decrementing OALBase::livingCount) is compiler-generated,
// as in the original.
OALBuffer::~OALBuffer() {
    alDeleteBuffers(1, &bufferId);
    bufferId = 0;
    if (preloopBufferId) {
        alDeleteBuffers(1, &preloopBufferId);
        preloopBufferId = 0;
    }
}
