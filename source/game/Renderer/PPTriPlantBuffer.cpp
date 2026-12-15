#include "PPTriPlantBuffer.h"

#include <cstdlib>

// CPPTriPlantBuffer bodies; see PPTriPlantBuffer.h for the
// symbol map, quirks and the GrassRenderer.h integration
// conflict. The only external dependency is
// CGrassRenderer::DrawTriPlants (0x38EF20, already reversed in
// Renderer/GrassRenderer.cpp), declared minimally here because
// including GrassRenderer.h would redefine PPTriPlant /
// CPPTriPlantBuffer. rand/srand are the libc PLT calls
// (TERAMATI relocations: rand GOT 0x845AE0, srand 0x83F640).

using RwBool = int32; // RenderWare boolean

struct RwMatrixTag; // RenderWare, incomplete here

class CGrassRenderer {
public:
    static RwBool DrawTriPlants(PPTriPlant* plants, int32 num,
                                RpAtomic** plantModelsTab,
                                RwMatrixTag* matrix); // 0x38EF20
};

// The flush body the original inlines into Flush /
// ChangeCurrentPlantModelsSet / GetPPTriPlantPtr /
// IncreaseBufferIndex (TERAMATI, identical instruction
// sequence in all four): table for setValue (nullptr when
// (uint32)setValue > 3), seed = rand(), draw, count = 0,
// srand(seed). Callers supply their own count guard, exactly
// as emitted (IncreaseBufferIndex has none beyond >= 32).
// The original leaves DrawTriPlants' matrix register unset;
// it is ignored by the callee, so nullptr is passed.
static void FlushBuffer(CPPTriPlantBuffer& buffer, int32 setValue) {
    RpAtomic** tab = static_cast<uint32>(setValue) > 3
                         ? nullptr
                         : buffer.m_pPlantModelsTab[setValue];
    int32 seed = rand();
    CGrassRenderer::DrawTriPlants(buffer.m_Buffer,
                                  buffer.m_currentIndex, tab,
                                  nullptr);
    buffer.m_currentIndex = 0;
    srand(static_cast<uint32>(seed));
}

// 0x38F308: zeroes count, set and the four tables only;
// m_Buffer (anonymous-union storage) is left untouched.
CPPTriPlantBuffer::CPPTriPlantBuffer()
    : m_currentIndex(0), m_plantModelsSet(0),
      m_pPlantModelsTab{} {}

// 0x38F320: single ret.
CPPTriPlantBuffer::~CPPTriPlantBuffer() {}

// 0x38EBA8
void CPPTriPlantBuffer::ChangeCurrentPlantModelsSet(
    int32 plantModelsSet) {
    if (m_plantModelsSet == plantModelsSet)
        return;
    if (m_currentIndex >= 1)
        FlushBuffer(*this, m_plantModelsSet);
    m_plantModelsSet = plantModelsSet;
}

// 0x38EC2C
PPTriPlant* CPPTriPlantBuffer::GetPPTriPlantPtr(int32 num) {
    // Signed count + num >= 33; computed via uint32 so the
    // original's wrapping add is kept without signed-overflow
    // UB for extreme arguments.
    int32 sum = static_cast<int32>(
        static_cast<uint32>(m_currentIndex) +
        static_cast<uint32>(num));
    if (m_currentIndex >= 1 && sum >= 33)
        FlushBuffer(*this, m_plantModelsSet);
    return &m_Buffer[m_currentIndex];
}

// 0x38ECBC
void CPPTriPlantBuffer::IncreaseBufferIndex(int32 plantModelsSet,
                                            int32 inc) {
    if (m_plantModelsSet != plantModelsSet)
        return;
    // Stored before the check, wrapping as emitted.
    m_currentIndex = static_cast<int32>(
        static_cast<uint32>(m_currentIndex) +
        static_cast<uint32>(inc));
    if (m_currentIndex < 32)
        return;
    FlushBuffer(*this, plantModelsSet);
}

// 0x38EDD0
void CPPTriPlantBuffer::Flush() {
    if (m_currentIndex < 1)
        return;
    FlushBuffer(*this, m_plantModelsSet);
}

// 0x38EE78
bool8 CPPTriPlantBuffer::SetPlantModelsTab(uint32 plantModelsSet,
                                           RpAtomic** tab) {
    if (plantModelsSet > 3)
        return 0;
    m_pPlantModelsTab[plantModelsSet] = tab;
    return 1;
}

// 0x38EEBC
RpAtomic** CPPTriPlantBuffer::GetPlantModelsTab(
    uint32 plantModelsSet) {
    if (plantModelsSet > 3)
        return nullptr;
    return m_pPlantModelsTab[plantModelsSet];
}
