#include "ES2TextureContainer.h"

// ES2TextureContainer, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. External call TERAMATI via the PLT
// relocation at GOT 0x845970: glDeleteTextures (same
// declaration shape as ES2Texture.cpp).

extern "C" void glDeleteTextures(int32 n,
                                 const uint32* textures);

// 0x266ADC (40 bytes). The whole body: store id to a stack
// slot, glDeleteTextures(1, &slot), return. `this` (x0) is
// never read, id == 0 is passed through unchecked, and no
// ES2Texture bound/active state is cleared -- a pooled id
// that is still recorded as bound stays recorded (quirk,
// preserved). The pointer handed to GL addresses the local
// copy, so a GL-side write through it could not reach the
// caller anyway.
void ES2TextureContainer::DeleteResource(uint32 id) {
    glDeleteTextures(1, &id);
}
