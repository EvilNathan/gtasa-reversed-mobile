#include "TextureDatabase.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// TextureDatabase bodies from the arm64 disassembly of the
// locked target (0x2839E0..0x285128; the destructor at
// 0x283808 already lives inline in TextureDatabaseRuntime.h).
// Reversed, NOT verified. Quirks are kept and marked.
// LoadEntry/LoadDataFile use asm-label free functions because
// the canonical class does not declare them yet (see header).

// ---- External symbols (mangled names TERAMATI via PLT/GOT) --
enum OSFileDataArea : int32 { OSFileDataArea_0 = 0 };
enum OSFileAccessType : int32 {
    OSFileAccessRead = 0,
    OSFileAccessWrite = 1,
};
int32 OS_FileOpen(OSFileDataArea area, OSFile* file,
                  const char* filename, OSFileAccessType access);
int32 OS_FileSize(OSFile file);
int32 OS_FileRead(OSFile file, void* dst, int32 size);
void OS_FileClose(OSFile file);
void OS_FileSetPosition(OSFile file, int32 position);
void OS_FileWrite(OSFile file, const void* src, int32 size);
void RLEDecompress(uint8* dst, uint32 dstSize, const uint8* src,
                   uint32 segSize, uint32 segCount);

namespace {

// Inlined HashString body (TERAMATI at 0x283D18 and 0x284478):
// h = h*33 + c for each byte, result h + (h >> 5).
uint32 HashName(const char* name) {
    uint32 hash = 0;
    while (*name)
        hash = hash * 33 + (uint8)*name++;
    return hash + (hash >> 5);
}

bool StartsWith(const char* token, const char* prefix) {
    return std::strncmp(token, prefix, std::strlen(prefix)) == 0;
}

} // namespace

// 0x2839E0. Parses one .txt line: either a category definition
// (first token "cat=..." before any entry name, then name= /
// onfoot= / slow= / fast= / defaultformat= / defaultstream=)
// or an entry (bare name token plus key=value tokens). The
// bool argument is never read (quirk). A quoted token with no
// closing quote dereferences the null strchr result (quirk,
// kept by construction). Repeated name=/affiliate= leak the
// previous strdup (quirk).
void TextureDatabase_LoadEntry(TextureDatabase* self, char* line,
                               bool /*hashName*/) {
    const char* entryName = nullptr;
    uint32 nameHash = 0;
    uint32 category = 0;
    uint16 flags = 1;  // mipmode defaults on
    uint16 packed = 2; // format defaults to 2
    bool isCategory = false;
    bool formatSet = false;
    bool streamModeSet = false;
    const char* matchingName = nullptr;
    int32 detailTexture = 0;
    int32 detailTiling = 80;
    int32 width = 0;
    int32 height = 0;
    // Category fields; onFootPriority has no initialiser in the
    // original (TERAMATI: sp+0x44 is never stored before use),
    // so a category line without onfoot= keeps stack garbage.
    const char* categoryName = nullptr;
    int32 onFootPriority;
    int32 slowCarPriority = 0;
    int32 fastCarPriority = 0;
    int32 defaultFormat = 2;
    int32 defaultStreamMode = 0;

    char* token = line;
    for (;;) {
        char* space;
        if (*token == '"') {
            token++;
            char* quote = std::strchr(token, '"');
            space = std::strchr(token, ' ');
            *quote = '\0';
            if (space)
                *space = '\0';
        } else {
            space = std::strchr(token, ' ');
            if (space)
                *space = '\0';
        }

        if (isCategory) {
            if (StartsWith(token, "name=")) {
                categoryName = strdup(token + 5);
            } else if (StartsWith(token, "onfoot=")) {
                onFootPriority = std::atoi(token + 7);
            } else if (StartsWith(token, "slow=")) {
                slowCarPriority = std::atoi(token + 5);
            } else if (StartsWith(token, "fast=")) {
                fastCarPriority = std::atoi(token + 5);
            } else if (StartsWith(token, "defaultformat=")) {
                defaultFormat = std::atoi(token + 14);
            } else if (StartsWith(token, "defaultstream=")) {
                defaultStreamMode = std::atoi(token + 14);
            }
            // Unknown tokens keep category mode (TERAMATI).
        } else if (!std::strchr(token, '=')) {
            entryName = strdup(token);
            nameHash = HashName(token);
        } else if (StartsWith(token, "cat=")) {
            // cat= before any entry name starts a category
            // definition and its value is discarded (quirk);
            // after a name it selects the entry's category.
            if (!entryName)
                isCategory = true;
            else
                category = (uint32)std::atoi(token + 4);
        } else if (StartsWith(token, "format=")) {
            int32 value = std::atoi(token + 7);
            packed = (uint16)((packed & ~0xFu) | (value & 0xF));
            if ((value & 0xF) == 7)
                packed = (uint16)((packed & ~0xF00u) | 0x100u);
            formatSet = true;
        } else if (StartsWith(token, "mipmode=")) {
            flags = std::atoi(token + 8)
                        ? (uint16)(flags | 1)
                        : (uint16)(flags & ~1u);
        } else if (StartsWith(token, "hassibling=")) {
            flags = std::atoi(token + 11)
                        ? (uint16)(flags | 2)
                        : (uint16)(flags & ~2u);
        } else if (StartsWith(token, "hasbias=")) {
            flags = std::atoi(token + 8)
                        ? (uint16)(flags | 8)
                        : (uint16)(flags & ~8u);
        } else if (StartsWith(token, "camnorm=")) {
            flags = std::atoi(token + 8)
                        ? (uint16)(flags | 0x40)
                        : (uint16)(flags & ~0x40u);
        } else if (StartsWith(token, "forcez=")) {
            flags = std::atoi(token + 7)
                        ? (uint16)(flags | 0x80)
                        : (uint16)(flags & ~0x80u);
        } else if (StartsWith(token, "decalz=")) {
            flags = std::atoi(token + 7)
                        ? (uint16)(flags | 0x100)
                        : (uint16)(flags & ~0x100u);
        } else if (StartsWith(token, "noalphatest=")) {
            flags = std::atoi(token + 12)
                        ? (uint16)(flags | 0x200)
                        : (uint16)(flags & ~0x200u);
        } else if (StartsWith(token, "hasdetail=")) {
            int32 value = std::atoi(token + 10);
            if (value) {
                flags = (uint16)(flags | 0x20);
                detailTexture = value;
            } else {
                flags = (uint16)(flags & ~0x20u);
            }
        } else if (StartsWith(token, "isdetail=")) {
            int32 value = std::atoi(token + 9);
            if (value) {
                flags = (uint16)(flags | 0x10);
                detailTexture = value;
            } else {
                flags = (uint16)(flags & ~0x10u);
            }
        } else if (StartsWith(token, "detailtile=")) {
            int32 value = std::atoi(token + 11);
            if (value)
                detailTiling = value;
        } else if (StartsWith(token, "alphamode=")) {
            packed = (uint16)((packed & ~0xF0u) |
                              ((std::atoi(token + 10) & 0xF) << 4));
        } else if (StartsWith(token, "streammode=")) {
            packed = (uint16)((packed & ~0xF00u) |
                              ((std::atoi(token + 11) & 0xF) << 8));
            streamModeSet = true;
        } else if (StartsWith(token, "width=")) {
            width = std::atoi(token + 6);
        } else if (StartsWith(token, "height=")) {
            height = std::atoi(token + 7);
        } else if (StartsWith(token, "affiliate=")) {
            flags = (uint16)(flags | 4);
            matchingName = strdup(token + 10);
        }
        // Unknown key=value tokens are ignored (TERAMATI).

        if (!space)
            break;
        token = space + 1;
    }

    if (isCategory) {
        TextureCategory cat;
        cat.name = categoryName;
        cat.onFootPriority = (uint32)onFootPriority;
        cat.slowCarPriority = (uint32)slowCarPriority;
        cat.fastCarPriority = (uint32)fastCarPriority;
        cat.defaultFormat = (uint16)defaultFormat;
        cat.defaultStreamMode = (uint16)defaultStreamMode;
        self->categories.Add(cat);
        return;
    }

    if (!formatSet)
        packed = (uint16)((packed & ~0xFu) |
                          (self->categories[category & 0xFF]
                               .defaultFormat &
                           0xF));
    if (!streamModeSet)
        packed = (uint16)((packed & ~0xF00u) |
                          ((self->categories[category & 0xFF]
                                .defaultStreamMode &
                            0xF)
                           << 8));
    // Detail entries (flags&0x10) are forced to streamMode 1:
    // orig 0x284114-24 csel picks the forced value on ne
    // (tst flags,0x10), the unforced packed on eq.
    if (flags & 0x10)
        packed = (uint16)((packed & ~0xF00u) | 0x100u);

    TextureDatabaseEntry entry{};
    entry.name = entryName;
    entry.nameHash = nameHash;
    entry.format = (uint16)(packed & 0xF);
    entry.alphaFormat = (uint16)((packed >> 4) & 0xF);
    entry.streamMode = (uint16)((packed >> 8) & 0xF);
    entry.status = (uint16)((packed >> 12) & 0xF);
    entry.flags = flags;
    entry.category = (uint8)category;
    entry.detailTexture = (uint8)detailTexture;
    entry.detailTiling = (uint8)detailTiling;
    entry.width = (uint16)width;
    entry.height = (uint16)height;
    entry.matchingName = matchingName;
    self->entries.Add(entry);
}

// 0x284204. Loads texdb/<name>/<name>.txt (or .txt.bak when
// the second bool is set), feeding each line of length >= 2 to
// LoadEntry. Short lines are not reset, so their characters
// carry into the next line (quirk). The line buffer is 512
// bytes with no bounds check (quirk). A read error frees the
// buffer and returns false without closing the file (quirk).
// Afterwards a "Default" category (priorities 5/5/5, format
// and stream mode left uninitialised, quirk) is added if there
// are no categories, and when the first bool is set every
// entry name of 32+ chars gains an affiliate entry with the
// name truncated to 31 chars (new entries are visited too).
bool TextureDatabase::LoadEntries(bool addLongNameAffiliates,
                                  bool useBackup) {
    char filename[256];
    std::snprintf(filename, sizeof(filename),
                  useBackup ? "texdb/%s/%s.txt.bak"
                            : "texdb/%s/%s.txt",
                  name, name);
    OSFile file;
    if (OS_FileOpen(OSFileDataArea_0, &file, filename,
                    OSFileAccessRead))
        return false;
    uint32 size = (uint32)OS_FileSize(file);
    char* buffer = (char*)std::malloc(size);
    if (OS_FileRead(file, buffer, (int32)size)) {
        std::free(buffer);
        return false; // file deliberately not closed (quirk)
    }
    OS_FileClose(file);

    char line[512];
    uint32 length = 0;
    for (uint32 i = 0; i < size; i++) {
        char c = buffer[i];
        if (c == '\n') {
            line[length] = '\0';
            if (length >= 2) {
                TextureDatabase_LoadEntry(this, line, false);
                length = 0;
            }
            // length < 2: not reset, carries over (quirk)
        } else if (c != '\r') {
            line[length++] = c;
        }
    }
    if (length >= 2) {
        line[length] = '\0';
        TextureDatabase_LoadEntry(this, line, false);
    }
    std::free(buffer);

    if (!categories.numEntries) {
        TextureCategory category;
        category.name = strdup("Default");
        category.onFootPriority = 5;
        category.slowCarPriority = 5;
        category.fastCarPriority = 5;
        // defaultFormat/defaultStreamMode uninitialised (quirk)
        categories.Add(category);
    }

    if (addLongNameAffiliates) {
        for (uint32 i = 0; i < entries.numEntries; i++) {
            if (std::strlen(entries[i].name) < 0x20)
                continue;
            char* truncated = strdup(entries[i].name);
            truncated[31] = '\0';
            const char* target = (entries[i].flags & 4)
                                     ? entries[i].matchingName
                                     : entries[i].name;
            TextureDatabaseEntry entry{};
            entry.name = truncated;
            entry.nameHash = HashName(truncated);
            entry.flags = 4;
            entry.matchingName = strdup(target);
            entries.Add(entry);
        }
    }
    return true;
}

// 0x2845B4. Reads a whole .tmb-style data file and appends one
// container per entry (affiliates get a zeroed container and
// consume no record). Records are listing(8) + storedSize(4) +
// segCount(4) + payload(storedSize-4); segCount 0 points the
// container into the file buffer, otherwise the payload is
// RLE-decompressed into a fresh allocation of
// alignUp(dataSize, segSize) + 64 (segSize values TERAMATI;
// that it is TextureListing::GetRLESegSize inlined is
// INFERENSI). The file buffer is kept in toFree on success.
// On a truncated record every container in intoArray —
// including ones present before the call — is destroyed, the
// array deallocated and the buffer freed (quirk).
bool TextureDatabase_LoadDataFile(
    TextureDatabase* self, const char* filename,
    TDBArray<TextureListingContainer>& intoArray) {
    OSFile file;
    if (OS_FileOpen(OSFileDataArea_0, &file, filename,
                    OSFileAccessRead))
        return false;
    uint32 remaining = (uint32)OS_FileSize(file);
    uint8* buffer = (uint8*)std::malloc(remaining);
    uint8* cursor = buffer;
    OS_FileRead(file, buffer, (int32)remaining);
    OS_FileClose(file);

    for (uint32 i = 0; i < self->entries.numEntries; i++) {
        uint32 index = intoArray.AddZeroed(1);
        if (self->entries[i].flags & 4)
            continue; // affiliate: zeroed container, no record
        bool truncated = remaining <= 7;
        uint32 payloadSize = 0;
        uint32 segCount = 0;
        if (!truncated) {
            std::memcpy(&intoArray[index].listing, cursor, 8);
            intoArray[index].dataSize =
                intoArray[index].listing.GetTotalSize();
            payloadSize = *(const uint32*)(cursor + 8) - 4;
            // Unsigned wrap when remaining < 16 is kept
            // (quirk): the check then passes.
            truncated = remaining - 16 < payloadSize;
            segCount = *(const uint32*)(cursor + 12);
        }
        if (truncated) {
            for (uint32 j = 0; j < intoArray.numEntries; j++)
                intoArray[j].~TextureListingContainer();
            intoArray.Dealloc();
            std::free(buffer);
            return false;
        }
        uint8* payload = cursor + 16;
        if (!segCount) {
            intoArray[index].data = payload;
            intoArray[index].ownsData = false;
        } else {
            uint32 segSize =
                intoArray[index].listing.GetRLESegSize();
            uint32 allocSize =
                ((intoArray[index].dataSize + segSize - 1) &
                 (0u - segSize)) +
                64;
            void* data = std::malloc(allocSize);
            intoArray[index].data = data;
            intoArray[index].ownsData = true;
            if (intoArray[index].dataSize)
                RLEDecompress((uint8*)data,
                              intoArray[index].dataSize, payload,
                              segSize, segCount);
        }
        cursor = payload + payloadSize;
        remaining -= 16 + payloadSize;
    }

    self->toFree.Add(buffer);
    return true;
}

// 0x284A9C. The bool is never read (quirk). Formats above
// DF_ETC leave the filename buffer uninitialised and index
// thumbs[] out of bounds (quirk, kept by construction).
bool TextureDatabase::LoadThumbs(TextureDatabaseFormat format,
                                 bool /*unused*/) {
    char filename[256];
    switch (format) {
    case DF_UNC:
        std::snprintf(filename, sizeof(filename),
                      "texdb/%s/%s.unc.tmb", name, name);
        break;
    case DF_DXT:
        std::snprintf(filename, sizeof(filename),
                      "texdb/%s/%s.dxt.tmb", name, name);
        break;
    case DF_360:
        std::snprintf(filename, sizeof(filename),
                      "texdb/%s/%s.360.tmb", name, name);
        break;
    case DF_PS3:
        std::snprintf(filename, sizeof(filename),
                      "texdb/%s/%s.ps3.tmb", name, name);
        break;
    case DF_PVR:
        std::snprintf(filename, sizeof(filename),
                      "texdb/%s/%s.pvr.tmb", name, name);
        break;
    case DF_ETC:
        std::snprintf(filename, sizeof(filename),
                      "texdb/%s/%s.etc.tmb", name, name);
        break;
    default:
        break; // filename uninitialised (quirk)
    }
    return TextureDatabase_LoadDataFile(this, filename,
                                        thumbs[format]);
}

// 0x284B90.
void TextureDatabase::GetPNGFilename(char* out,
                                     const char* entryName) {
    std::snprintf(out, 256, "texdb/%s/src/%s.png", name,
                  entryName);
}

// 0x284BB8. DF_UNC returns true immediately, touching neither
// offsets nor file (quirk). Otherwise opens
// texdb/<name>/<name>.<ext>.dat into file and fills offsets:
// from the .toc when it exists and its stored size matches
// the .dat size, else by scanning records (affiliates get
// 0xFFFFFFFF). 360/PS3 sizes are byte-reversed. When the bool
// is set the .toc is (re)written after scanning; the open
// result is ignored there (quirk). Formats above DF_ETC leave
// the path buffer uninitialised (quirk). A scan read error
// deallocates offsets, closes the file and returns false,
// leaving the file reference dangling (quirk).
bool TextureDatabase::LoadDataOffsets(
    TextureDatabaseFormat format, TDBArray<uint32>& offsets,
    OSFile& file, bool writeToc) {
    if (format == DF_UNC)
        return true;
    char dataPath[256];
    switch (format) {
    case DF_DXT:
        std::snprintf(dataPath, sizeof(dataPath),
                      "texdb/%s/%s.dxt", name, name);
        break;
    case DF_360:
        std::snprintf(dataPath, sizeof(dataPath),
                      "texdb/%s/%s.360", name, name);
        break;
    case DF_PS3:
        std::snprintf(dataPath, sizeof(dataPath),
                      "texdb/%s/%s.ps3", name, name);
        break;
    case DF_PVR:
        std::snprintf(dataPath, sizeof(dataPath),
                      "texdb/%s/%s.pvr", name, name);
        break;
    case DF_ETC:
        std::snprintf(dataPath, sizeof(dataPath),
                      "texdb/%s/%s.etc", name, name);
        break;
    default:
        break; // dataPath uninitialised (quirk)
    }
    char datPath[256];
    char tocPath[256];
    std::snprintf(datPath, sizeof(datPath), "%s.dat", dataPath);
    std::snprintf(tocPath, sizeof(tocPath), "%s.toc", dataPath);

    if (OS_FileOpen(OSFileDataArea_0, &file, datPath,
                    OSFileAccessRead))
        return false;
    uint32 fileSize = (uint32)OS_FileSize(file);
    offsets.numEntries = 0;

    if (!writeToc) {
        OSFile tocFile;
        if (!OS_FileOpen(OSFileDataArea_0, &tocFile, tocPath,
                         OSFileAccessRead)) {
            uint32 tocSize;
            OS_FileRead(tocFile, &tocSize, 4);
            if (tocSize == fileSize) {
                offsets.AddZeroed(entries.numEntries);
                OS_FileRead(tocFile, offsets.dataPtr,
                            (int32)(entries.numEntries * 4));
                OS_FileClose(tocFile);
                offsets.Shrink();
                return true;
            }
            OS_FileClose(tocFile);
        }
    }

    uint32 offset = 0;
    for (uint32 i = 0; i < entries.numEntries; i++) {
        if (entries[i].flags & 4) {
            offsets.Add(0xFFFFFFFFu);
            continue;
        }
        offsets.Add(offset);
        OS_FileSetPosition(file, (int32)offset);
        uint8 listing[8];
        bool failed = OS_FileRead(file, listing, 8) != 0;
        uint32 storedSize = 0;
        if (!failed) {
            failed = OS_FileRead(file, &storedSize, 4) != 0;
            if ((format | 1) == 3) // 360 / PS3: big-endian
                storedSize = __builtin_bswap32(storedSize);
        }
        if (failed) {
            offsets.Dealloc();
            OS_FileClose(file);
            return false;
        }
        offset += storedSize + 12;
    }

    if (writeToc) {
        OSFile tocFile;
        OS_FileOpen(OSFileDataArea_0, &tocFile, tocPath,
                    OSFileAccessWrite); // result ignored (quirk)
        if ((format | 1) == 3) {
            const uint8* sizeBytes = (const uint8*)&fileSize;
            for (int32 b = 3; b >= 0; b--)
                OS_FileWrite(tocFile, sizeBytes + b, 1);
            for (uint32 i = 0; i < entries.numEntries; i++) {
                const uint8* bytes =
                    (const uint8*)&offsets.dataPtr[i];
                for (int32 b = 3; b >= 0; b--)
                    OS_FileWrite(tocFile, bytes + b, 1);
            }
        } else {
            OS_FileWrite(tocFile, &fileSize, 4);
            OS_FileWrite(tocFile, offsets.dataPtr,
                         (int32)(entries.numEntries * 4));
        }
        OS_FileClose(tocFile);
    }

    offsets.Shrink();
    return true;
}
