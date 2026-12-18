#include "2dEffect.h"

// C2dEffect bodies; see 2dEffect.h. Externals below are not
// yet reversed (ledger unmapped): the two RpGeometry plugin
// registrars (0x2BCF24 / 0x2BCF5C, RenderWare) and the six
// file-static geometry callbacks PluginAttach registers
// (0x6C0CE4..0x6C134C, Renderer/2dEffect.cpp in the original;
// only their addresses are taken here, TERAMATI). Declared
// with their original mangled names for dedupe when those
// land; the callbacks' local (_ZL...) names mean they must
// eventually be defined in this TU.
struct RwStream;

int32 RpGeometryRegisterPlugin(
    int32 size, uint32 id, void* (*constructor)(void*, int32, int32),
    void* (*destructor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32))
    asm("_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 RpGeometryRegisterPluginStream(
    uint32 id,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32))
    asm("_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");

void* RpGeometry2dEffectConstructor(void*, int32, int32)
    asm("_ZL29RpGeometry2dEffectConstructorPvii"); // 0x6C0CE4
void* RpGeometry2dEffectDestructor(void*, int32, int32)
    asm("_ZL28RpGeometry2dEffectDestructorPvii"); // 0x6C0CF8
void* RpGeometry2dEffectCopy(void*, const void*, int32, int32)
    asm("_ZL22RpGeometry2dEffectCopyPvPKvii"); // 0x6C0E04
RwStream* RpGeometry2dEffectStreamRead(RwStream*, int32, void*,
                                       int32, int32)
    asm("_ZL28RpGeometry2dEffectStreamReadP8RwStreamiPvii"); // 0x6C0E18
RwStream* RpGeometry2dEffectStreamWrite(RwStream*, int32,
                                        const void*, int32, int32)
    asm("_ZL29RpGeometry2dEffectStreamWriteP8RwStreamiPKvii"); // 0x6C1348
int32 RpGeometry2dEffectStreamGetSize(const void*, int32, int32)
    asm("_ZL31RpGeometry2dEffectStreamGetSizePKvii"); // 0x6C134C

// Plugin byte offset inside RpGeometry; written only here,
// read by BaseModelInfo/ClumpModelInfo (TERAMATI GOT
// 0x84BE90 -> 0xCC0A00).
extern int32 g2dEffectPluginOffset asm("g2dEffectPluginOffset");
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
int32 g2dEffectPluginOffset asm("g2dEffectPluginOffset"); // 0xCC0A00 .bss

// 0x6C0C68. Quirks kept (TERAMATI): no pre-reset of the
// offset to -1, the stream registration runs even when the
// plugin registration failed (-1), its return value is
// discarded, and the result re-reads the global after the
// stream call instead of testing the register return value.
bool C2dEffect::PluginAttach() {
    g2dEffectPluginOffset = RpGeometryRegisterPlugin(
        8, 0x253F2F8, RpGeometry2dEffectConstructor,
        RpGeometry2dEffectDestructor, RpGeometry2dEffectCopy);
    RpGeometryRegisterPluginStream(
        0x253F2F8, RpGeometry2dEffectStreamRead,
        RpGeometry2dEffectStreamWrite,
        RpGeometry2dEffectStreamGetSize);
    return g2dEffectPluginOffset != -1;
}

// 0x6C1354. Mapping TERAMATI (exhaustive): 0->4, 1->1, 2->2,
// 3->3; code 0 wraps to the maximum line count.
uint16 C2dEffect::Roadsign_GetNumLinesFromFlags(
    CRoadsignAttrFlags flags) {
    return flags.nNumLines == 0 ? 4 : flags.nNumLines;
}

// 0x6C1374. Mapping TERAMATI (exhaustive): 0->16, 1->2, 2->4,
// 3->8; code 0 wraps to the maximum letter count.
uint16 C2dEffect::Roadsign_GetNumLettersFromFlags(
    CRoadsignAttrFlags flags) {
    return flags.nNumLetters == 0
               ? 16
               : static_cast<uint16>(1 << flags.nNumLetters);
}

// 0x6C1398. Mapping TERAMATI (exhaustive): identity 0..3.
uint16 C2dEffect::Roadsign_GetPaletteIDFromFlags(
    CRoadsignAttrFlags flags) {
    return flags.nPaletteID;
}
