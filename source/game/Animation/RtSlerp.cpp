// RtSlerp.cpp — see RtSlerp.h. Bodies from the arm64
// disassembly of RWMBR/SDK/tool/slerp/rtslerp.cpp in the
// locked target (0x2B7060..0x2B7990). Status: reversed,
// NOT verified.

#include "RtSlerp.h"

#include <cmath>

// RwOpCombineType (bamatrix.h); own copy, see header note.
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

// --- externals (exact original mangling) ---
struct RwError { // baerr.h, size 0x08
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);

int32 _rwerror(int32 code, ...);   // 0x27D308
void RwErrorSet(RwError* error);   // 0x27D274
float _rwSqrt(float value);        // 0x282094
float RwV3dNormalize(RwV3d* out, const RwV3d* in); // 0x281F68
RwMatrixTag* RwMatrixCreate();                     // 0x27F260
RwBool RwMatrixDestroy(RwMatrixTag* matrix);       // 0x27F220
RwMatrixTag* RwMatrixInvert(RwMatrixTag* matrixOut,
                            const RwMatrixTag* matrixIn);
                                                   // 0x27E7C8
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp);
                                                   // 0x27EDE0
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix,
                            const RwV3d* axis, float angle,
                            RwOpCombineType combineOp);
                                                   // 0x27E710
RwMatrixTag* RwMatrixQueryRotate(const RwMatrixTag* matrix,
                                 RwV3d* axis, float* angle,
                                 RwV3d* centre);   // 0x27EF00

extern "C" void* RwEngineInstance; // 0x89A358

namespace {

template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// Engine alloc/free (TERAMATI offsets into the block pointed
// to by RwEngineInstance, same as RtAnim/RpHAnim).
void* EngineAlloc(int64 size) {
    using Fn = void* (*)(int64);
    return At<Fn>(RwEngineInstance, 0x248)(size);
}
RwBool EngineFree(void* ptr) {
    using Fn = RwBool (*)(void*);
    return At<Fn>(RwEngineInstance, 0x250)(ptr);
}

float Dot(const RtQuat& a, const RtQuat& b) {
    // Sum order TERAMATI: y first, then x, z, w (fused).
    return a.y * b.y + a.x * b.x + a.z * b.z + a.w * b.w;
}

// log(q) for the Argand cache: imag * atan2(|imag|, w)/|imag|,
// w = 0; factor 0 when |imag| <= 0 (TERAMATI fcsel).
RtQuat QuatLog(const RtQuat& q) {
    const float sinB = _rwSqrt(q.y * q.y + q.x * q.x +
                               q.z * q.z);
    const float radians = atan2f(sinB, q.w);
    const float factor = sinB > 0.0f ? radians / sinB : 0.0f;
    return {q.x * factor, q.y * factor, q.z * factor, 0.0f};
}

} // namespace

// 0x2B7060
RtSlerp* RtSlerpCreate(int32 nMatRefMask) {
    RtSlerp* spSlerp =
        static_cast<RtSlerp*>(EngineAlloc(0x30));
    if (spSlerp == nullptr) {
        RwError error;
        error.pluginID = 0;
        error.errorCode =
            _rwerror(static_cast<int32>(0x80000013u), 0x30);
        RwErrorSet(&error);
        return spSlerp;
    }
    spSlerp->matRefMask = nMatRefMask;
    // Mask re-read from the struct between the two creates
    // (TERAMATI); reference bits leave the pointer null for
    // RtSlerpInitialize to fill.
    spSlerp->startMat = (spSlerp->matRefMask & 1)
                            ? nullptr
                            : RwMatrixCreate();
    spSlerp->endMat = (spSlerp->matRefMask & 2)
                          ? nullptr
                          : RwMatrixCreate();
    return spSlerp;
}

// 0x2B7100
RtSlerp* RtSlerpInitialize(RtSlerp* spSlerp, RwMatrixTag* mpMat1,
                           RwMatrixTag* mpMat2) {
    RwMatrixTag mScratch{};
    mScratch.right = {1.0f, 0.0f, 0.0f};
    mScratch.flags = 0xFFFFFFFFu;
    mScratch.up = {0.0f, 1.0f, 0.0f};
    mScratch.at = {0.0f, 0.0f, 1.0f};
    mScratch.pos = {0.0f, 0.0f, 0.0f};
    RwV3d vCentre;

    if (spSlerp->matRefMask & 1) {
        spSlerp->startMat = mpMat1;
    } else {
        *spSlerp->startMat = *mpMat1;
    }
    if (spSlerp->matRefMask & 2) {
        spSlerp->endMat = mpMat2;
    } else {
        *spSlerp->endMat = *mpMat2;
    }

    RwMatrixInvert(&mScratch, spSlerp->startMat);
    RwMatrixTransform(&mScratch, spSlerp->endMat,
                      rwCOMBINEPOSTCONCAT);
    RwMatrixQueryRotate(&mScratch, &spSlerp->axis,
                        &spSlerp->angle, &vCentre);
    spSlerp->useLerp = spSlerp->angle < 2.0f ? 1 : 0;
    return spSlerp;
}

// 0x2B71FC
void RtSlerpDestroy(RtSlerp* spSlerp) {
    if (!(spSlerp->matRefMask & 1)) {
        RwMatrixDestroy(spSlerp->startMat);
    }
    if (!(spSlerp->matRefMask & 2)) {
        RwMatrixDestroy(spSlerp->endMat);
    }
    EngineFree(spSlerp);
}

// 0x2B724C
RwMatrixTag* RtSlerpGetMatrix(RtSlerp* spSlerp,
                              RwMatrixTag* mpResultMat,
                              float nDelta) {
    if (nDelta <= 0.0f) {
        if (spSlerp->startMat != mpResultMat) {
            *mpResultMat = *spSlerp->startMat;
        }
        return mpResultMat;
    }
    if (nDelta >= 1.0f) {
        if (spSlerp->endMat != mpResultMat) {
            *mpResultMat = *spSlerp->endMat;
        }
        return mpResultMat;
    }
    if (spSlerp->useLerp != 0) {
        // 12 vector floats; flags/pads untouched. Components
        // preloaded, start addend re-read per element
        // (aliasing quirk, TERAMATI).
        const float* start =
            reinterpret_cast<const float*>(spSlerp->startMat);
        const float* end =
            reinterpret_cast<const float*>(spSlerp->endMat);
        float* result = reinterpret_cast<float*>(mpResultMat);
        float startValues[12];
        float endValues[12];
        for (int32 i = 0; i < 12; ++i) {
            const int32 index = i + i / 3; // skip pad words
            startValues[i] = start[index];
            endValues[i] = end[index];
        }
        for (int32 i = 0; i < 12; ++i) {
            const int32 index = i + i / 3;
            const float* startNow = reinterpret_cast<const float*>(
                spSlerp->startMat);
            result[index] =
                startNow[index] +
                (endValues[i] - startValues[i]) * nDelta;
        }
        RwV3dNormalize(&mpResultMat->right, &mpResultMat->right);
        RwV3dNormalize(&mpResultMat->up, &mpResultMat->up);
        RwV3dNormalize(&mpResultMat->at, &mpResultMat->at);
        return mpResultMat;
    }
    const RwV3d vStartPos = spSlerp->startMat->pos;
    const RwV3d vEndPos = spSlerp->endMat->pos;
    *mpResultMat = *spSlerp->startMat;
    mpResultMat->pos = {0.0f, 0.0f, 0.0f};
    RwMatrixRotate(mpResultMat, &spSlerp->axis,
                   spSlerp->angle * nDelta, rwCOMBINEPOSTCONCAT);
    mpResultMat->pos = {
        vStartPos.x + (vEndPos.x - vStartPos.x) * nDelta,
        vStartPos.y + (vEndPos.y - vStartPos.y) * nDelta,
        vStartPos.z + (vEndPos.z - vStartPos.z) * nDelta};
    return mpResultMat;
}

// 0x2B74C4
void RtSlerpSetLerp(RtSlerp* spSlerp, RwBool useLerp) {
    spSlerp->useLerp = useLerp;
}

// 0x2B74CC
void RtQuatSetupSlerpCache(RtQuat* qpFrom, RtQuat* qpTo,
                           RtQuatSlerpCache* sCache) {
    sCache->raFrom = *qpFrom;
    float cosOm = Dot(*qpFrom, *qpTo);
    if (cosOm < 0.0f) {
        sCache->raTo = {-qpTo->x, -qpTo->y, -qpTo->z, -qpTo->w};
        cosOm = cosOm < -1.0f ? 1.0f : -cosOm;
    } else {
        sCache->raTo = *qpTo;
        cosOm = cosOm < 1.0f ? cosOm : 1.0f;
    }
    // Original inlines acosf/sinf polynomials; libm is
    // mathematically equivalent, not bit-identical.
    sCache->omega = acosf(cosOm);
    sCache->nearlyZeroOm = cosOm >= 0.99999f ? 1 : 0;
    if (sCache->nearlyZeroOm == 0) {
        const float scale = 1.0f / sinf(sCache->omega);
        sCache->raFrom.x *= scale;
        sCache->raFrom.y *= scale;
        sCache->raFrom.z *= scale;
        sCache->raFrom.w *= scale;
        sCache->raTo.x *= scale;
        sCache->raTo.y *= scale;
        sCache->raTo.z *= scale;
        sCache->raTo.w *= scale;
    }
}

// 0x2B786C
void RtQuatSetupSlerpArgandCache(
    RtQuat* qpFrom, RtQuat* qpTo,
    RtQuatSlerpArgandCache* sArgandCache) {
    RtQuat raTo = *qpTo;
    if (Dot(*qpFrom, *qpTo) < 0.0f) {
        raTo = {-raTo.x, -raTo.y, -raTo.z, -raTo.w};
    }
    sArgandCache->logTo = QuatLog(raTo);
    const RtQuat logFrom = QuatLog(*qpFrom);
    sArgandCache->logBase = {
        sArgandCache->logTo.x - logFrom.x,
        sArgandCache->logTo.y - logFrom.y,
        sArgandCache->logTo.z - logFrom.z,
        sArgandCache->logTo.w};
}
