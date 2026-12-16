// _rpGeometryStreamBuilder — reimplemented from the arm64
// disassembly of the locked target (WriteStreamInfo
// 0x2CB4F8, 220 bytes). Reversed, NOT verified on device.

#include "RpGeometryStreamBuilder.h"

namespace {

// One field as the original writes it: a local int32 copy
// passed by address, numBytes=4, null return = failure.
bool WriteInt(RwStream* stream, int32 value) {
    return RwStreamWriteInt32(stream, &value, 4) != nullptr;
}

} // namespace

// 0x2CB4F8. Order TERAMATI: type (+0x00), desc.format
// (+0x14), desc.normalized (ldrb +0x05, raw byte zero-
// extended, quirk kept via the uint8 read), desc.count
// (+0x08), desc.stride (+0x0C), desc.offset (+0x10).
// desc.enabled, buffer and ownsBuffer are never written.
// Short-circuits on the first null return (false); all six
// written returns true. uint32 fields are bit-copied into
// the int32 (ldr w / str w in the original).
bool _rpGeometryStreamBuilder::WriteStreamInfo(
    RwStream* stream) const {
    return WriteInt(stream, static_cast<int32>(type)) &&
           WriteInt(stream, static_cast<int32>(desc.format)) &&
           WriteInt(stream,
                    *reinterpret_cast<const uint8*>(
                        &desc.normalized)) &&
           WriteInt(stream, static_cast<int32>(desc.count)) &&
           WriteInt(stream, static_cast<int32>(desc.stride)) &&
           WriteInt(stream, static_cast<int32>(desc.offset));
}
