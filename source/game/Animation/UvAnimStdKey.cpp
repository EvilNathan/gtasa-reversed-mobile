// UvAnimStdKey — see UvAnimStdKey.h. Reimplemented from the
// arm64 disassembly of the locked target at 0x25FB28..0x25FD50
// (RWMBR/SDK/plugin/uvanim/stdkey.cpp, 4 ledger symbols).
// Status: reversed, NOT yet verified on device.

#include "UvAnimStdKey.h"

#include <cstdint>

// Not-yet-reversed RenderWare stream externals (TERAMATI PLT
// calls; also declared in Renderer/RwBinary.h, same mangling).
RwStream* RwStreamReadReal(RwStream* stream, float* data,
                           uint32 length);   // 0x27CC74
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);  // 0x27CCBC
RwStream* RwStreamWriteReal(RwStream* stream, const float* data,
                            uint32 length);  // 0x27CB34
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length); // 0x27CBE4

RpUVAnimKeyFrame* RpUVAnimKeyFrameInit(
    const RtAnimAnimation* animation, RpUVAnimKeyFrame* keyFrame,
    RpUVAnimKeyFrame* prevFrame, float time,
    const RwMatrixTag* matrix) {
    keyFrame->prevFrame = prevFrame;
    keyFrame->time = time;
    const int32 typeID =
        static_cast<const RtAnimInterpolatorInfo*>(
            animation->interpInfo)
            ->typeID;
    if (typeID == _rpUVAnimLinearInterpolatorInfo.typeID &&
        RpUVAnimLinearKeyFrameDataInitFromMatrix(
            &keyFrame->data.linear, matrix))
        return nullptr; // quirk: always nullptr (TERAMATI)
    if (typeID == _rpUVAnimParamInterpolatorInfo.typeID)
        RpUVAnimParamKeyFrameDataInitFromMatrix(
            &keyFrame->data.param, matrix);
    return nullptr;
}

RtAnimAnimation* RpUVAnimKeyFrameStreamRead(
    RwStream* stream, RtAnimAnimation* animation) {
    int32 header; // read and discarded (TERAMATI)
    if (!RwStreamReadInt32(stream, &header, 4))
        return nullptr;
    _rpUVAnimCustomData* customData =
        _rpUVAnimCustomDataStreamRead(stream);
    if (!customData)
        return nullptr;
    animation->customData = customData; // before frames (quirk)
    auto* frames =
        static_cast<RpUVAnimKeyFrame*>(animation->pFrames);
    for (int32 i = 0; i < animation->numFrames; ++i) {
        RpUVAnimKeyFrame& frame = frames[i];
        // time + data, 0x1C bytes; pad24 untouched.
        if (!RwStreamReadReal(stream, &frame.time, 0x1C))
            return nullptr;
        int32 prevIndex;
        if (!RwStreamReadInt32(stream, &prevIndex, 4))
            return nullptr;
        frame.prevFrame = reinterpret_cast<RpUVAnimKeyFrame*>(
            reinterpret_cast<char*>(frames) +
            static_cast<int64>(prevIndex) *
                static_cast<int64>(sizeof(RpUVAnimKeyFrame)));
    }
    return animation;
}

RwBool RpUVAnimKeyFrameStreamWrite(const RtAnimAnimation* animation,
                                   RwStream* stream) {
    const int32 header = 0;
    if (!RwStreamWriteInt32(stream, &header, 4))
        return 0;
    if (!_rpUVAnimCustomDataStreamWrite(
            static_cast<const _rpUVAnimCustomData*>(
                animation->customData),
            stream))
        return 0;
    const auto* frames =
        static_cast<const RpUVAnimKeyFrame*>(animation->pFrames);
    for (int32 i = 0; i < animation->numFrames; ++i) {
        const RpUVAnimKeyFrame& frame = frames[i];
        if (!RwStreamWriteReal(stream, &frame.time, 0x1C))
            return 0;
        // Original index recovery (TERAMATI): logical shift,
        // so a null prevFrame yields garbage, not a negative.
        const uint64 diff =
            reinterpret_cast<uintptr_t>(frame.prevFrame) -
            reinterpret_cast<uintptr_t>(frames);
        const int32 prevIndex = static_cast<int32>(
            static_cast<uint32>(diff >> 3) * 0xCCCCCCCDu);
        if (!RwStreamWriteInt32(stream, &prevIndex, 4))
            return 0;
    }
    return 1;
}

int32 RpUVAnimKeyFrameStreamGetSize(
    const RtAnimAnimation* animation) {
    const int32 customSize = _rpUVAnimCustomDataStreamGetSize(
        static_cast<const _rpUVAnimCustomData*>(
            animation->customData));
    return static_cast<int32>(
        static_cast<uint32>(customSize) +
        static_cast<uint32>(animation->numFrames) * 32u + 4u);
}
