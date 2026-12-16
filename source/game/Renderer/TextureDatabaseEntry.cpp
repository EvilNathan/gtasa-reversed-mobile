// TextureDatabaseEntry — see TextureDatabaseEntry.h. All 4
// ledger symbols reimplemented from the arm64 disassembly of
// the locked target (sha256 12527bfd...). Status: reversed,
// NOT verified. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.

#include "TextureDatabaseEntry.h"

#include "RQTexture.h" // ext->tex, SetAniso / width / height

#include <cstring>

// ---- External symbols (mangled names TERAMATI via PLT/GOT) --
struct RwImage; // RenderWare, incomplete here

// TextureListingContainer::CreateRaster — 0x2851DC, not
// declared on the canonical class, hence the asm label.
RwRaster* TextureListingContainer_CreateRaster(
    const TextureListingContainer* container,
    const TextureDatabaseEntry& entry)
    asm("_ZNK23TextureListingContainer12CreateRasterERK20"
        "TextureDatabaseEntry");

int32 RwRasterDestroy(RwRaster* raster);            // 0x272B24
RwTexture* RwTextureCreate(RwRaster* raster);       // 0x273F74
RwTexture* RwTextureSetName(RwTexture* texture,
                            const char* name);      // 0x274000
RwTexture* RwTextureSetRaster(RwTexture* texture,
                              RwRaster* raster);    // 0x273C28
RwImage* RtPNGImageRead(const char* filename);      // 0x2AD8C8
int32 RwImageFindRasterFormat(RwImage* image, int32 type,
                              int32* width, int32* height,
                              int32* depth, int32* flags); // 0x2725E0
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags);              // 0x272E34
RwRaster* RwRasterSetFromImage(RwRaster* raster,
                               RwImage* image);     // 0x2725A4
void RwImageDestroy(RwImage* image);                // 0x270A50
void TextureAnnihilate(RwTexture* texture);         // 0x273A1C

extern int32 RasterExtOffset asm("RasterExtOffset"); // 0x890108

namespace {

// RwRaster::privateFlags at +0x40 (DWARF; inside Sprite2d.h's
// pad28, same reach-by-offset as TextureDatabaseRuntime.cpp).
uint16& PrivateFlags(RwRaster* raster) {
    return *(uint16*)((uint8*)raster + 0x40);
}

// The _rwGlRasterExt block sits inline at raster +
// RasterExtOffset; its first field is tex (RQTexture*,
// baintogl.h:31 DWARF). TERAMATI: both LoadInstance (virtual
// call through tex) and Delete (tex width/height at +8/+0xC)
// load the pointer at raster + RasterExtOffset.
RQTexture* RasterTex(RwRaster* raster) {
    return *(RQTexture**)((uint8*)raster + RasterExtOffset);
}

// Shared tail of LoadInstance / LoadPNG (duplicated inline in
// the original, TERAMATI in both): swap the raster into the
// existing instance, or create + name a fresh one. Quirks
// kept: the old raster is destroyed and instance->raster is
// nulled BEFORE RwTextureSetRaster, and the name is only set
// on the create path (never refreshed on reuse).
RwTexture* InstallRaster(TextureDatabaseEntry* entry,
                         RwRaster* raster) {
    if (entry->instance) {
        RwRasterDestroy(entry->instance->raster);
        entry->instance->raster = nullptr;
        RwTextureSetRaster(entry->instance, raster);
    } else {
        entry->instance = RwTextureCreate(raster);
        RwTextureSetName(entry->instance, entry->name);
    }
    return entry->instance;
}

} // namespace

// 0x2831B8 (batexdb.cpp:141). Name, format, alphaFormat,
// streamMode, flags, width and height must match; affiliate
// entries (flags & 4) must also share matchingName. Quirks
// kept: status is masked out of the packed word comparison
// (only the low 12 bits are compared), and nameHash, category,
// detailTexture, detailTiling and a non-affiliate instance
// are never compared. Null names crash in strcmp, unchecked.
bool TextureDatabaseEntry_Equal(const TextureDatabaseEntry* self,
                                const TextureDatabaseEntry& other) {
    if (std::strcmp(self->name, other.name) != 0)
        return false;
    if (self->format != other.format ||
        self->alphaFormat != other.alphaFormat ||
        self->streamMode != other.streamMode)
        return false;
    if (self->flags != other.flags)
        return false;
    if (self->width != other.width ||
        self->height != other.height)
        return false;
    if (self->flags & 4)
        return std::strcmp(self->matchingName,
                           other.matchingName) == 0;
    return true;
}

// 0x2853F0 (batexdb_runtime.cpp:234). Create the raster from
// the listing (before the old one is destroyed), install it,
// then OR the entry flags into the raster privateFlags.
// Quirks kept: existing privateFlags bits are never cleared,
// bit 0x20 needs detailTexture (not detailTiling) nonzero,
// and a null raster from CreateRaster is dereferenced
// unchecked once any mapped flag is set.
RwTexture* TextureDatabaseEntry::LoadInstance(
    const TextureListingContainer& container) {
    RwRaster* raster =
        TextureListingContainer_CreateRaster(&container, *this);
    RwTexture* texture = InstallRaster(this, raster);
    if (flags & 0x008) {
        PrivateFlags(raster) |= 0x80;
        RasterTex(raster)->SetAniso(AM_High); // vtable +0x10, arg 1
    }
    if ((flags & 0x020) && detailTexture)
        PrivateFlags(raster) |= 0x40;
    if (flags & 0x040)
        PrivateFlags(raster) |= 0x20;
    if (flags & 0x080)
        PrivateFlags(raster) |= 0x10;
    if (flags & 0x100)
        PrivateFlags(raster) |= 0x200;
    if (flags & 0x200)
        PrivateFlags(raster) |= 0x400;
    return texture;
}

// 0x285514 (batexdb_runtime.cpp:284). Read a PNG, create a
// raster in its native format (type 4), fill it, back-link
// this entry at raster +0x38 (TERAMATI store; the field name
// is BELUM TERBUKTI, it sits inside Sprite2d.h's pad28),
// install, destroy the image. Quirks kept: no null checks on
// image/raster, RwRasterSetFromImage's result is ignored, and
// unlike LoadInstance no privateFlags mapping happens here.
RwTexture* TextureDatabaseEntry::LoadPNG(const char* filename) {
    RwImage* image = RtPNGImageRead(filename);
    int32 format[4];
    RwImageFindRasterFormat(image, 4, &format[0], &format[1],
                            &format[2], &format[3]);
    RwRaster* raster = RwRasterCreate(format[0], format[1],
                                      format[2], format[3]);
    RwRasterSetFromImage(raster, image);
    *(TextureDatabaseEntry**)((uint8*)raster + 0x38) = this;
    RwTexture* texture = InstallRaster(this, raster);
    RwImageDestroy(image);
    return texture;
}

// 0x2855CC (batexdb_runtime.cpp:318). Only a sole-owned
// instance (refCount == 1) is annihilated; returns its texel
// count (ext tex width * height, uint32 wrap kept). Quirks
// kept: any other refCount returns 0 and leaves instance in
// place, refCount is zeroed BEFORE TextureAnnihilate, and a
// null instance is dereferenced unchecked.
uint32 TextureDatabaseEntry_Delete(TextureDatabaseEntry* self) {
    if (self->instance->refCount != 1)
        return 0;
    RQTexture* tex = RasterTex(self->instance->raster);
    uint32 amt = tex->GetWidth() * tex->GetHeight();
    self->instance->refCount = 0;
    TextureAnnihilate(self->instance);
    self->instance = nullptr;
    return amt;
}
