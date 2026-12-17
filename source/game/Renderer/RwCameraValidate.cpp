#include "RwCameraValidate.h"

#include <cstdint>

// bacamval.cpp — see RwCameraValidate.h for status, labels
// and quirks. All constants, call order and offsets TERAMATI
// from the disassembly/DWARF (decl lines Open 2783, Close
// 2885, Render 2899; LogoRaster :44, LogoData :48).

// 0x89A350 (_ZL10LogoRaster), .bss, starts null.
static RwRaster* LogoRaster;
// 0x852508 (_ZL8LogoData), RwUInt8[32768] = 128 * 64 * 4.
// Contents are a game asset and are not reproduced (see the
// header); zero-filled here, so the logo is transparent.
static uint8 LogoData[32768];

// RwCamera fields by byte offset (layout in RwWorldObj.h;
// that header cannot be included next to RwTexture.h).
static RwRaster* CameraFrameBuffer(RwCamera* camera) {
    return *reinterpret_cast<RwRaster**>(
        reinterpret_cast<char*>(camera) + 0x80);
}
static float CameraFloat(RwCamera* camera, int32 offset) {
    return *reinterpret_cast<float*>(
        reinterpret_cast<char*>(camera) + offset);
}

// :2783, 0x26E2C0.
void _rwCameraValOpen() {
    if (LogoRaster)
        return;
    RwImage* image = RwImageCreate(128, 64, 32); // :2795
    // Not null-checked, as in the original.
    image->stride = 512;
    image->cpPixels = LogoData;
    // Zeroes stand in for the original's uninitialised read
    // when RwImageFindRasterFormat fails (result ignored).
    int32 width = 0, height = 0, depth = 0, flags = 0;
    RwImageFindRasterFormat(image, 4, &width, &height, &depth,
                            &flags); // :2799, type 4 = texture
    if (image->width != width || image->height != height) {
        RwImage* src;
        if (image->depth == 8) { // :2808
            src = RwImageCreate(image->width, image->height,
                                32); // :2812
            if (src && RwImageAllocatePixels(src)) { // :2816
                RwImageCopy(src, image);             // :2818
            } else {
                if (src)
                    RwImageDestroy(src);
                src = nullptr;
            }
            RwImageDestroy(image);
        } else {
            src = image;
        }
        image = RwImageCreate(width, height, 32); // :2840
        const bool allocated =
            image && RwImageAllocatePixels(image); // :2843
        if (allocated)
            RwImageResample(image, src); // :2846
        RwImageDestroy(src);
        if (!allocated)
            // Destination (if any) is leaked, never
            // destroyed; nullptr continues onward (quirk).
            image = nullptr;
    }
    RwImageGammaCorrect(image); // :2865
    LogoRaster = RwRasterCreate(width, height, depth,
                                flags); // :2868
    if (LogoRaster)
        RwRasterSetFromImage(LogoRaster, image); // :2872
    RwImageDestroy(image);
}

// :2885, 0x26E42C.
void _rwCameraValClose() {
    if (LogoRaster) {
        RwRasterDestroy(LogoRaster); // :2891
        LogoRaster = nullptr;
    }
}

// :2899, 0x26E458. Render-state values pass through the
// void* slot as integers, exactly as the original does.
static void* StateValue(int32 value) { // sign-extended
    return reinterpret_cast<void*>(
        static_cast<intptr_t>(value));
}
static void* StateValueUnsigned(int32 value) { // zero-ext.
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(static_cast<uint32>(value)));
}

void _rwCameraValRender(RwCamera* camera) {
    RwRaster* frameBuffer = CameraFrameBuffer(camera);
    const float viewWindowX = CameraFloat(camera, 0x90);
    const float viewWindowY = CameraFloat(camera, 0x94);
    const int32 fbWidth = frameBuffer->width;
    const int32 fbHeight = frameBuffer->height;
    // 0.1f is the .rodata constant at 0x713514.
    int32 logoWidth = static_cast<int32>(
        static_cast<float>(fbWidth) * 0.1f);
    const float ratio =
        (viewWindowX * static_cast<float>(fbHeight)) /
        ((static_cast<float>(fbWidth) +
          static_cast<float>(fbWidth)) *
         viewWindowY);
    int32 logoHeight = static_cast<int32>(
        ratio * static_cast<float>(logoWidth));
    if (fbHeight - 48 < logoHeight) {
        logoWidth = static_cast<int32>(
            static_cast<float>(fbHeight - 48) / ratio);
        logoHeight = fbHeight - 48;
    }
    int16 xOffset = 0, yOffset = 0;
    RwRasterGetOffset(frameBuffer, &xOffset, &yOffset); // :2933
    if (logoHeight < 1 || logoWidth < 1 || xOffset < -15 ||
        fbHeight - logoHeight + yOffset < 25)
        return;
    const float nearPlane = CameraFloat(camera, 0xA8);
    const int32 x = xOffset + 16;
    const int32 y = fbHeight - logoHeight + yOffset - 24;

    const float nearZ = RwIm2DGetNearScreenZ(); // :2956
    int32 zTest = 0, zWrite = 0, vertexAlpha = 0;
    int32 srcBlend = 0, destBlend = 0, textureFilter = 0;
    int32 cullMode = 0, textureAddress = 0;
    RwRaster* textureRaster = nullptr;
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE,
                     &vertexAlpha);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &destBlend);
    RwRenderStateGet(rwRENDERSTATETEXTURERASTER,
                     &textureRaster);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER,
                     &textureFilter);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS,
                     &textureAddress);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, StateValue(0));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, StateValue(0));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     StateValue(0));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     StateValue(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                     StateValue(rwBLENDINVSRCALPHA));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, LogoRaster);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     StateValue(rwFILTERLINEAR));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     StateValue(rwCULLMODECULLNONE));
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,
                     StateValue(rwTEXTUREADDRESSWRAP));

    // Uninitialised on purpose: vertex 3's t is never
    // written in the original (stack garbage, quirk).
    RwOpenGLVertex verts[4];
    const float rhw = 1.0f / nearPlane;
    const float xs[4] = {static_cast<float>(x),
                         static_cast<float>(x),
                         static_cast<float>(x + logoWidth),
                         static_cast<float>(x + logoWidth)};
    const float ys[4] = {static_cast<float>(y),
                         static_cast<float>(y + logoHeight),
                         static_cast<float>(y + logoHeight),
                         static_cast<float>(y)};
    const float ss[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const float ts[3] = {0.0f, 1.0f, 1.0f}; // no ts[3]
    for (int32 i = 0; i < 4; ++i) {
        verts[i].x = xs[i];
        verts[i].y = ys[i];
        verts[i].z = nearZ;
        verts[i].rhw = rhw;
        verts[i].r = verts[i].g = verts[i].b = verts[i].a =
            0xFF;
        verts[i].s = ss[i];
        if (i < 3)
            verts[i].t = ts[i];
    }
    // 5 = rwPRIMTYPETRIFAN (enumerators in RwIm3D.h, which
    // cannot be included here; see RwImmediate.h).
    RwIm2DRenderPrimitive(static_cast<RwPrimitiveType>(5),
                          verts, 4); // :3039

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                     StateValue(zTest));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                     StateValue(zWrite));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     StateValue(vertexAlpha));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     StateValue(srcBlend));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                     StateValue(destBlend));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,
                     textureRaster);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     StateValue(textureFilter));
    // Cull mode alone is zero-extended on restore, and
    // texture address is saved but never restored (quirks).
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     StateValueUnsigned(cullMode));
    (void)textureAddress;
}
