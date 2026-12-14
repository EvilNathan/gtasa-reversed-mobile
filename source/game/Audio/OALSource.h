#pragma once

#include "../../core/Types.h"

#include <cstdlib>
#include <cstring>

// OALSource -- original Audio/OALManagement.cpp (class decl
// Audio/OALManagement.h:132, size 0x40). All 17 ledger
// symbols are reimplemented in OALSource.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...): Update 0x339D6C, ctor 0x33A0F0,
// dtor 0x33A13C/0x33A354, UnqueueBuffers 0x33A274,
// ObtainSource 0x33A378, SetData 0x33A47C, SetBuffer
// 0x33A57C, SetZero 0x33A5E4, SetStream 0x33A650,
// QueueBuffer 0x33A65C, Pause 0x33A72C, Play 0x33A750,
// GetVolume 0x33A874, SetVolume 0x33A8A0. Status: reversed,
// NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical owner of OALBase / OALBuffer /
// OALSource / OSArray<T> layout for this TU. Integration
// conflicts (do not edit those files from here; dedupe when
// integrating): Audio/AEStreamingChannel.h defines its own
// layout-true stand-ins of OALBase, OALSource (type as
// int32, queuedBuffers as pad) and OALBuffer, and
// Audio/AEAudioHardware.h forward-declares OALSource /
// OALBuffer. Do not include this header together with
// AEStreamingChannel.h until its stand-ins are replaced by
// an include of this file; tests/test_ae_streaming_channel
// .cpp also defines OALSource/OALBase/OALBuffer stub bodies
// that would duplicate OALSource.cpp if linked together.
// HUD/HID.h and HUD/MobileMenu.h define their own minimal
// OSArray<T> (layout only); same dedupe applies.
//
// Access is widened to public throughout (DWARF: refCount
// and ~OALSource/~OALBase protected, the members before
// line 178 presumably private, INFERENSI). Access does not
// affect layout or mangling, and the existing stand-in
// users access the members directly.
//
// Declared in DWARF but with no out-of-line symbol in the
// locked build (presumably inline/absent, BELUM TERBUKTI),
// so not declared here: IsValid, IsStreaming, GetState,
// SetPitch, Stop, SetPosition, GetPlaybackPosition,
// SetPlaybackPosition, SetLooping, WasStopped.

// OSArray<T> (LIBArray.h:19, size 0x10). Only the members
// and the inlined operations this class uses are defined;
// growth TERAMATI in ObtainSource/QueueBuffer:
// newCap = 4 * (numEntries + 1) / 3 + 3, malloc + memcpy +
// free of the old buffer (not realloc).
template <typename T>
struct OSArray {
    uint32 numAlloced; // 0x00
    uint32 numEntries; // 0x04
    T* dataPtr;        // 0x08

    OSArray() : numAlloced(0), numEntries(0), dataPtr(nullptr) {}

    // Inlined ~OSArray (cf. weak _ZN7OSArrayIP9OALSourceED2Ev
    // 0x33A940): frees the storage only, elements are not
    // released (quirk when queuedBuffers still holds refs).
    ~OSArray() {
        numEntries = 0;
        if (dataPtr)
            std::free(dataPtr);
        dataPtr = nullptr;
        numAlloced = 0;
    }

    void Add(const T& item) {
        if (numAlloced < numEntries + 1) {
            const uint32 newCap = 4 * (numEntries + 1) / 3 + 3;
            T* newData = static_cast<T*>(
                std::malloc(newCap * sizeof(T)));
            if (dataPtr) {
                std::memcpy(newData, dataPtr,
                            numEntries * sizeof(T));
                std::free(dataPtr);
            }
            numAlloced = newCap;
            dataPtr = newData;
        }
        dataPtr[numEntries++] = item;
    }

    // No bounds check in the original: removing a missing
    // index (Find == -1, converted to uint32) memmoves from
    // far out of bounds. Preserved as-is.
    void Remove(uint32 index) {
        std::memmove(dataPtr + index, dataPtr + index + 1,
                     (numEntries - index - 1) * sizeof(T));
        --numEntries;
    }

    int32 Find(const T& item) const {
        for (uint32 i = 0; i < numEntries; ++i)
            if (dataPtr[i] == item)
                return static_cast<int32>(i);
        return -1;
    }
};
VALIDATE_SIZE(OSArray<void*>, 0x10);
VALIDATE_OFFSET(OSArray<void*>, numAlloced, 0x0);
VALIDATE_OFFSET(OSArray<void*>, numEntries, 0x4);
VALIDATE_OFFSET(OSArray<void*>, dataPtr, 0x8);

// OALBase (OALManagement.h:41, size 0x10). Not reversed yet:
// only the layout, the inlined ctor/AddRef (TERAMATI in the
// OALSource/OALBuffer ctors and SetBuffer/QueueBuffer) and
// the external symbols are declared. Vtable TERAMATI
// (_ZTV7OALBase 0x824E80): destructor only.
class OALBase {
public:
    static OSArray<OALBase*> trashCan; // 0x8BE378
    static uint32 livingCount;         // 0x8BE388

    OALBase() : refCount(1) { ++livingCount; }
    virtual ~OALBase(); // 0x33AA64 (weak in original)
    void AddRef() { ++refCount; }
    void Release(); // 0x33A974 (weak in original)

    uint32 refCount; // 0x08
    // 0x0C..0x0F tail padding, reused by derived members.
};
VALIDATE_SIZE(OALBase, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(OALBase, refCount, 0x8);
#pragma GCC diagnostic pop

// OALBuffer (OALManagement.h:95, size 0x18). Not reversed
// yet; layout and ctor/dtor declarations only. Vtable
// TERAMATI (_ZTV9OALBuffer 0x824E40): destructor only.
class OALBuffer : public OALBase {
public:
    OALBuffer(void* data, uint32 size, uint32 frequency,
              uint32 channels); // 0x339DE8
    OALBuffer(void* data, uint32 size, void* preloopData,
              uint32 preloopSize, uint32 frequency,
              uint32 channels); // 0x339E88
    ~OALBuffer() override;      // 0x339FEC

    uint32 bufferId;        // 0x0C (ALuint)
    uint32 preloopBufferId; // 0x10 (ALuint)
    uint32 bufferSize;      // 0x14
};
VALIDATE_SIZE(OALBuffer, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(OALBuffer, bufferId, 0xC);
VALIDATE_OFFSET(OALBuffer, preloopBufferId, 0x10);
VALIDATE_OFFSET(OALBuffer, bufferSize, 0x14);
#pragma GCC diagnostic pop

// OALSourceType (OALManagement.h:124, TERAMATI enumerators).
enum OALSourceType : int32 {
    OST_Uninitialized = 0,
    OST_Static = 1,
    OST_Preloop = 2,
    OST_Streaming = 3,
};

class OALSource : public OALBase {
public:
    static OSArray<OALSource*> activeSources; // 0x8BE398

    OALSource();            // 0x33A0F0
    ~OALSource() override;  // 0x33A13C, deleting 0x33A354

    void Update();          // 0x339D6C
    void UnqueueBuffers();  // 0x33A274
    void ObtainSource();    // 0x33A378
    void SetData(void* data, uint32 size, uint32 frequency,
                 uint32 channels); // 0x33A47C
    void SetBuffer(OALBuffer* buffer); // 0x33A57C
    void SetZero(uint32 size, uint32 frequency); // 0x33A5E4
    void SetStream();       // 0x33A650
    void QueueBuffer(OALBuffer* buffer); // 0x33A65C
    void Pause();           // 0x33A72C
    void Play();            // 0x33A750
    float GetVolume();      // 0x33A874
    void SetVolume(float volume); // 0x33A8A0

    uint32 sourceId;    // 0x0C (ALuint)
    OALSourceType type; // 0x10
    // 0x14..0x17 padding
    OALBuffer* oalBuffer; // 0x18
    OSArray<OALBuffer*> queuedBuffers; // 0x20
    uint32 posOffset;   // 0x30
    float curVolume;    // 0x34
    int32 curState;     // 0x38 (ALint)
    bool wasStopped;    // 0x3C
    // 0x3D..0x3F padding
};
VALIDATE_SIZE(OALSource, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(OALSource, sourceId, 0xC);
VALIDATE_OFFSET(OALSource, type, 0x10);
VALIDATE_OFFSET(OALSource, oalBuffer, 0x18);
VALIDATE_OFFSET(OALSource, queuedBuffers, 0x20);
VALIDATE_OFFSET(OALSource, posOffset, 0x30);
VALIDATE_OFFSET(OALSource, curVolume, 0x34);
VALIDATE_OFFSET(OALSource, curState, 0x38);
VALIDATE_OFFSET(OALSource, wasStopped, 0x3C);
#pragma GCC diagnostic pop
