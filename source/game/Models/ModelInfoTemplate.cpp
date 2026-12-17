#include "ModelInfoTemplate.h"

// See ModelInfoTemplate.h for provenance, layout and quirks.

// 0x460DCC: ms_lastPositionSearched = 0 (inlined
// ResetModelInfoSearch, ModelInfo.h:59), then tail-call
// CModelInfo::GetModelInfo(name, nullptr).
CBaseModelInfo* GetModelFromName(const char* name) {
    CModelInfo::ms_lastPositionSearched = 0;
    return CModelInfo::GetModelInfo(name, nullptr);
}

// 0x5572BC: inlined GetModelInfo(int) (ModelInfo.h:113) is a
// bare ms_modelInfoPtrs[modelId] load — no bounds check. Null
// slot: return. Else m_lodDistance (+0x38) *=
// TheCamera.LODDistMultiplier (+0xF4), then *= 1.5f, stored
// back in place.
void ScaleLODDistance(uint16 modelId) {
    CBaseModelInfo* model = CModelInfo::ms_modelInfoPtrs[modelId];
    if (!model)
        return;
    model->m_lodDistance *= TheCamera.LODDistMultiplier;
    model->m_lodDistance *= 1.5f;
}
