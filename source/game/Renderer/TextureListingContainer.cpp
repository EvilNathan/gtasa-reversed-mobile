// TextureListingContainer — see TextureListingContainer.h.
// All 3 ledger symbols reimplemented from the arm64
// disassembly of the locked target (sha256 12527bfd...).
// Status: reversed, NOT verified. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.

#include "TextureListingContainer.h"

#include <cstdlib>

// ---- External symbols (mangled names TERAMATI via PLT/GOT) --
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags); // 0x272E34, unmapped

extern int32 RasterExtOffset asm("RasterExtOffset"); // 0x890108

// 0x2837D4 (batexdb.cpp:282), D1/D2 same address. Frees data
// only when ownsData, then nulls data and zeroes dataSize.
// Quirks kept: ownsData is NOT cleared (a second dtor call
// free()s the null data, harmless) and listing is untouched.
TextureListingContainer::~TextureListingContainer() {
    if (ownsData)
        std::free(data);
    // Volatile: plain stores here are dead stores to a dying
    // object and host -O2+ deletes them; the original keeps
    // them (callers destroy containers in raw TDBArray memory).
    *(void* volatile*)&data = nullptr;
    *(uint32 volatile*)&dataSize = 0;
}

// 0x2851DC (batexdb_runtime.cpp:153). Create a 32bpp raster
// at the ENTRY's size, attach a fresh RQTexture at the
// LISTING's size in the ext block, upload every mip level
// from data, back-link the entry at raster+0x38 (dbEntry,
// DWARF baraster.h) and return the raster. Quirks kept:
// - raster flags are 0x504 when entry.format == 7 (DF_ALL)
//   or alphaFormat is nonzero, else 0x604, with bit 15 taken
//   from entry.flags bit 0 (TERAMATI constants; the flag
//   names are BELUM TERBUKTI);
// - ext dxtFormat (baintogl.h:43) is 5 with alpha, else 1,
//   cube = 0, alpha = alphaFormat != 0;
// - wrap is Repeat only when both listing dimensions are
//   powers of two, and 0 counts as a power of two
//   ((v - 1) & v == 0);
// - format 7 additionally mallocs listing w*h*4 into
//   cpPixels, sets privateFlags (+0x40) bit 0x100 and
//   ConvertToRaw32s the raw data into it, yet the mips are
//   still uploaded from the original data pointer;
// - the upload pointer advances by GetMipSize(level) only
//   when that exceeds GetMipSize(level + 1) (recomputed, a
//   third call), so equal/growing levels re-upload the same
//   bytes;
// - mip mode is MM_None for exactly 1 level, else
//   MM_LinearLinear (including a hypothetical 0);
// - no null checks anywhere: a null raster / RQTexture is
//   dereferenced unchecked.
RwRaster* TextureListingContainer_CreateRaster(
    const TextureListingContainer* self,
    const TextureDatabaseEntry& entry) {
    const bool hasAlpha = entry.alphaFormat != 0;
    int32 rasterFlags =
        (entry.format == 7 || hasAlpha) ? 0x504 : 0x604;
    rasterFlags |= (entry.flags & 1) << 15;
    RwRaster* raster = RwRasterCreate(entry.width, entry.height,
                                      0x20, rasterFlags);

    // _rwGlRasterExt block inline at raster + RasterExtOffset
    // (baintogl.h:28, size 0x28): tex 0x00, dxtFormat 0x18,
    // cube 0x19, alpha 0x1A (DWARF).
    uint8* ext = (uint8*)raster + RasterExtOffset;
    ext[0x18] = hasAlpha ? 5 : 1;
    ext[0x19] = 0;
    ext[0x1A] = hasAlpha ? 1 : 0;

    const RQTextureFormat format =
        TextureListing_GetRQFormat(&self->listing);
    const uint32 mipCount =
        TextureListing_GetMipCount(&self->listing);
    RQTexture* tex = RQTexture::Create(format, self->listing.width,
                                       self->listing.height,
                                       mipCount > 1);
    *(RQTexture**)ext = tex;

    const uint32 w = self->listing.width;
    const uint32 h = self->listing.height;
    const bool powerOfTwo = ((w - 1) & w) == 0 && ((h - 1) & h) == 0;
    const RQWrapMode wrap = powerOfTwo ? WM_Repeat : WM_Clamp;
    tex->SetWrap(wrap, wrap); // vtable +0x18

    uint8* mipData = (uint8*)self->data;
    if (entry.format == 7) {
        raster->cpPixels =
            (uint8*)std::malloc(w * h * 4); // 32-bit wrap kept
        *(uint16*)((uint8*)raster + 0x40) |= 0x100;
        RQTexture::ConvertToRaw32(raster->cpPixels,
                                  (uint8*)self->data, w, h,
                                  format);
    }

    for (uint32 level = 0; level < mipCount; level++) {
        const uint32 size =
            TextureListing_GetMipSize(&self->listing, level);
        tex->UploadMip(level, mipData); // vtable +0x28
        if (size > TextureListing_GetMipSize(&self->listing,
                                             level + 1))
            mipData +=
                TextureListing_GetMipSize(&self->listing, level);
    }

    tex->SetMipMode(mipCount == 1 ? MM_None : MM_LinearLinear);
    *(const TextureDatabaseEntry**)((uint8*)raster + 0x38) = &entry;
    return raster;
}
