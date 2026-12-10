#include <3ds.h>
#include <3ds/services/fs.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "draw.h"
#include "ifile.h"
#include "menu.h"
#include "lz11.h"
#include "theme_inspector.h"
#include "utils.h"

#define BODY_CACHE_READ_SIZE        0x800u
#define THEME_HEADER_DUMP_SIZE      0x100u
#define THEME_BODY_PREFIX_SIZE      0x700u
#define THEME_DEFAULT_ACCENT        RGB565(0x1D, 0x11, 0x0C)
#define THEME_DEFAULT_BACKGROUND    RGB565(0x00, 0x00, 0x00)
#define THEME_DEFAULT_TAB_BACKGROUND RGB565(0x08, 0x10, 0x18)
#define THEME_DEFAULT_FONT          RGB565(0x1F, 0x1F, 0x1F)
#define FS_DIRECTORY_EXISTS         0xC82044BEu
#define THEME_COLOR_FILE_MAGIC      0x52434D54u
#define THEME_COLOR_FILE_VERSION    1u

static u8 themeCompressedBuffer[BODY_CACHE_READ_SIZE];
static u8 themeDecompressedBuffer[THEME_BODY_PREFIX_SIZE];

u32 rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;
u32 rosalinaMenuBgColor = THEME_DEFAULT_BACKGROUND;
u32 rosalinaMenuTabBgColor = THEME_DEFAULT_TAB_BACKGROUND;
u32 rosalinaMenuFontColor = THEME_DEFAULT_FONT;

typedef struct ThemeColors
{
    u8 top[4];
    u8 bottom[4];
} ThemeColors;

typedef struct ThemeColorFile
{
    u32 magic;
    u32 version;
    u32 colors[4];
} ThemeColorFile;

typedef struct ThemeReadResult
{
    Result archiveResult;
    Result openResult;
    Result sizeResult;
    Result readResult;
    u8 *compressed;
    u32 compressedSize;
    u8 *decompressed;
    u32 decompressedSize;
    u64 totalRead;
    const char *usedPath;
    u8 header[THEME_HEADER_DUMP_SIZE];
    bool headerValid;
    ThemeColors colors;
} ThemeReadResult;

static void ThemeInspector_DrawHeader(const char *message, u32 messageColor)
{
    Draw_Lock();
    Draw_ClearFramebuffer();
    Draw_DrawString(10, 10, COLOR_TITLE, "Theme Inspector");
    Draw_DrawString(10, 30, messageColor, message);
    Draw_FlushFramebuffer();
    Draw_Unlock();
}

static void ThemeInspector_WaitForBack(void)
{
    while (!menuShouldExit)
        if (waitInput() & KEY_B)
            break;
}

static bool ThemeInspector_ReadU32(const u8 *data, u32 dataSize, u32 offset, u32 *value)
{
    if (data == NULL || value == NULL || offset > dataSize || dataSize - offset < sizeof(u32))
        return false;

    *value = (u32)data[offset]
           | ((u32)data[offset + 1] << 8)
           | ((u32)data[offset + 2] << 16)
           | ((u32)data[offset + 3] << 24);
    return true;
}

static bool ThemeInspector_ReadRgb888(const u8 *data, u32 dataSize, u32 offset, u32 *color)
{
    if (data == NULL || color == NULL || offset > dataSize || dataSize - offset < 3)
        return false;

    *color = RGB565(data[offset] >> 3, data[offset + 1] >> 2, data[offset + 2] >> 3);
    return true;
}

static bool ThemeInspector_ReadBlockColor(const u8 *body, u32 bodySize, u32 flagOffset,
                                          u32 pointerOffset, u32 blockSize, u32 colorOffset,
                                          u32 *color)
{
    u32 enabled;
    u32 pointer;
    if (!ThemeInspector_ReadU32(body, bodySize, flagOffset, &enabled) || enabled != 1
        || !ThemeInspector_ReadU32(body, bodySize, pointerOffset, &pointer)
        || pointer == 0 || pointer > bodySize || blockSize > bodySize - pointer
        || colorOffset > blockSize || blockSize - colorOffset < 3)
        return false;

    return ThemeInspector_ReadRgb888(body, bodySize, pointer + colorOffset, color);
}

static u32 ThemeInspector_GetBrightness(u32 color)
{
    u32 red = (color >> 11) & 0x1F;
    u32 green = ((color >> 5) & 0x3F) >> 1;
    u32 blue = color & 0x1F;
    return (red * 299 + green * 587 + blue * 114) / 1000;
}

static u32 ThemeInspector_GetContrastColor(u32 color)
{
    u32 brightness = ThemeInspector_GetBrightness(color);
    return brightness > 15 ? RGB565(0, 0, 0) : RGB565(0x1F, 0x3F, 0x1F);
}

void ThemeInspector_LoadColors(void)
{
    IFile file = {0};
    FS_Archive archive;
    if (R_FAILED(FSUSER_OpenArchive(&archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, "")))) return;

    if (R_SUCCEEDED(IFile_OpenFromArchive(&file, archive, fsMakePath(PATH_ASCII, "/luma/rosalina/theme.bin"), FS_OPEN_READ))) {
        ThemeColorFile saved;
        u64 total;
        if (R_SUCCEEDED(IFile_Read(&file, &total, &saved, sizeof(saved)))
            && total == sizeof(saved) && saved.magic == THEME_COLOR_FILE_MAGIC
            && saved.version == THEME_COLOR_FILE_VERSION) {
            rosalinaMenuAccentColor = saved.colors[0];
            rosalinaMenuBgColor = saved.colors[1];
            rosalinaMenuFontColor = saved.colors[2];
            rosalinaMenuTabBgColor = saved.colors[3];
        }
        IFile_Close(&file);
    }
    FSUSER_CloseArchive(archive);
}

void ThemeInspector_SaveColors(void)
{
    IFile file = {0};
    FS_Archive archive;
    u64 written;
    if (R_FAILED(FSUSER_OpenArchive(&archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, "")))) return;

    Result res = FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, "/luma"), 0);
    if ((u32)res != FS_DIRECTORY_EXISTS && R_FAILED(res)) {
        FSUSER_CloseArchive(archive);
        return;
    }
    res = FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, "/luma/rosalina"), 0);
    if ((u32)res != FS_DIRECTORY_EXISTS && R_FAILED(res)) {
        FSUSER_CloseArchive(archive);
        return;
    }
    if (R_SUCCEEDED(IFile_OpenFromArchive(&file, archive, fsMakePath(PATH_ASCII, "/luma/rosalina/theme.bin"), FS_OPEN_CREATE | FS_OPEN_WRITE))) {
        ThemeColorFile saved = {
            .magic = THEME_COLOR_FILE_MAGIC,
            .version = THEME_COLOR_FILE_VERSION,
            .colors = { rosalinaMenuAccentColor, rosalinaMenuBgColor, rosalinaMenuFontColor, rosalinaMenuTabBgColor },
        };
        if (R_SUCCEEDED(IFile_Write(&file, &written, &saved, sizeof(saved), 0)))
            IFile_SetSize(&file, sizeof(saved));
        IFile_Close(&file);
    }
    FSUSER_CloseArchive(archive);
}

static void ThemeInspector_DrawHexRow(u32 y, const u8 *data, u32 offset)
{
    Draw_DrawFormattedString(
        10, y, COLOR_WHITE,
        "%02X: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
        (unsigned int)offset,
        (unsigned int)data[offset + 0], (unsigned int)data[offset + 1],
        (unsigned int)data[offset + 2], (unsigned int)data[offset + 3],
        (unsigned int)data[offset + 4], (unsigned int)data[offset + 5],
        (unsigned int)data[offset + 6], (unsigned int)data[offset + 7],
        (unsigned int)data[offset + 8], (unsigned int)data[offset + 9],
        (unsigned int)data[offset + 10], (unsigned int)data[offset + 11],
        (unsigned int)data[offset + 12], (unsigned int)data[offset + 13],
        (unsigned int)data[offset + 14], (unsigned int)data[offset + 15]
    );
}

static void ThemeInspector_DrawPrefix(const u8 *data, u32 size, u32 y)
{
    u8 prefix[16] = { 0 };
    u32 count = size < sizeof(prefix) ? size : sizeof(prefix);
    if (data != NULL)
        memcpy(prefix, data, count);

    Draw_DrawFormattedString(
        10, y, COLOR_WHITE,
        "Prefix: %02X %02X %02X %02X %02X %02X %02X %02X",
        prefix[0], prefix[1], prefix[2], prefix[3], prefix[4], prefix[5], prefix[6], prefix[7]
    );
    Draw_DrawFormattedString(
        10, y + 14, COLOR_WHITE,
        "        %02X %02X %02X %02X %02X %02X %02X %02X",
        prefix[8], prefix[9], prefix[10], prefix[11], prefix[12], prefix[13], prefix[14], prefix[15]
    );
}

static void ThemeInspector_DrawDiagnostic(const char *source, const ThemeReadResult *result, const char *extraLine)
{
    bool archiveOk = R_SUCCEEDED(result->archiveResult);
    bool openOk = archiveOk && R_SUCCEEDED(result->openResult) && result->compressedSize > 0;
    bool readOk = openOk && R_SUCCEEDED(result->readResult) && result->totalRead == result->compressedSize;
    u32 y;

    Draw_Lock();
    Draw_ClearFramebuffer();
    Draw_DrawString(10, 10, COLOR_TITLE, "Theme Inspector - DIAGNOSTIC");
    Draw_DrawFormattedString(10, 28, COLOR_WHITE, "Source: %s", source);
    Draw_DrawFormattedString(10, 42, COLOR_WHITE, "Path: %s", result->usedPath ? result->usedPath : "(none)");

    Draw_DrawString(10, 56, archiveOk ? COLOR_GREEN : COLOR_RED, archiveOk ? "[OK] Archive opened" : "[!!] Archive open failed");
    if (!archiveOk)
        Draw_DrawFormattedString(10, 70, COLOR_RED, "Archive open failed: 0x%08lx", (u32)result->archiveResult);

    y = archiveOk ? 70 : 84;
    if (openOk)
        Draw_DrawFormattedString(10, y, COLOR_GREEN, "[OK] File opened (%lu b)", (unsigned long)result->compressedSize);
    else if (!archiveOk)
        Draw_DrawString(10, y, COLOR_WHITE, "[--] File open (skipped)");
    else
        Draw_DrawString(10, y, COLOR_RED, "[!!] File open failed");
    if (!openOk && archiveOk)
        Draw_DrawFormattedString(10, y + 14, COLOR_RED, "Open: 0x%08lx Size: 0x%08lx", (u32)result->openResult, (u32)result->sizeResult);

    y += openOk ? 14 : 28;
    if (readOk)
        Draw_DrawString(10, y, COLOR_GREEN, "[OK] File read");
    else if (!openOk)
        Draw_DrawString(10, y, COLOR_WHITE, "[--] File read (skipped)");
    else
        Draw_DrawString(10, y, COLOR_RED, "[!!] File read failed");
    if (!readOk && openOk)
    {
        Draw_DrawFormattedString(10, y + 14, COLOR_RED, "File read failed: 0x%08lx", (u32)result->readResult);
        y += 28;
    }
    else
        y += 14;

    ThemeInspector_DrawPrefix(result->compressed, result->compressedSize, 112);
    y = 140;
    if (result->compressed == NULL || result->compressedSize == 0 || result->compressed[0] != 0x11)
    {
        Draw_DrawFormattedString(10, y, COLOR_RED, "Expected LZ11 magic 0x11, got 0x%02X", result->compressed ? result->compressed[0] : 0);
    }
    else if (result->headerValid)
    {
        Draw_DrawString(10, y, COLOR_GREEN, "[OK] LZ11 decompressed");
    }
    else
    {
        Draw_DrawString(10, y, COLOR_RED, "[!!] LZ11 decompression failed");
    }
    y += 14;
    if (extraLine != NULL)
    {
        Draw_DrawString(10, y, COLOR_WHITE, extraLine);
        y += 14;
    }
    if (result->headerValid)
    {
        ThemeInspector_DrawHexRow(y, result->header, 0x00); y += 12;
        ThemeInspector_DrawHexRow(y, result->header, 0x10); y += 12;
        ThemeInspector_DrawHexRow(y, result->header, 0x20); y += 14;
        Draw_DrawFormattedString(10, y, COLOR_WHITE, "Accent: #%02X%02X%02X", result->colors.top[0], result->colors.top[1], result->colors.top[2]);
    }
    else
    {
        Draw_DrawString(10, y, COLOR_WHITE, "[--] Header unavailable");
    }
    Draw_DrawString(10, 226, COLOR_WHITE, "Press B to return.");
    Draw_FlushFramebuffer();
    Draw_Unlock();
}

static void ThemeInspector_CloseArchive(FS_Archive archive)
{
    if (archive != 0)
        FSUSER_CloseArchive(archive);
}

static void ThemeInspector_DumpFile(const char *path, const void *data, u32 size)
{
    if (data == NULL || size == 0)
        return;

    FS_Archive archive = 0;
    IFile file = { 0 };
    u64 written = 0;
    Result res;

    res = FSUSER_OpenArchive(&archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""));
    if (R_FAILED(res))
        return;

    res = FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, "/luma"), 0);
    if ((u32)res != FS_DIRECTORY_EXISTS && R_FAILED(res))
        goto cleanup;
    res = FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, "/luma/rosalina"), 0);
    if ((u32)res != FS_DIRECTORY_EXISTS && R_FAILED(res))
        goto cleanup;

    if (R_SUCCEEDED(IFile_OpenFromArchive(&file, archive, fsMakePath(PATH_ASCII, path), FS_OPEN_CREATE | FS_OPEN_WRITE)))
    {
        IFile_Write(&file, &written, data, size, 0);
        IFile_SetSize(&file, size);
    }

cleanup:
    IFile_Close(&file);
    ThemeInspector_CloseArchive(archive);
}

static bool ThemeInspector_Decode(ThemeReadResult *result)
{
    result->headerValid = false;
    result->decompressed = NULL;
    result->decompressedSize = 0;
    rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;
    rosalinaMenuBgColor = THEME_DEFAULT_BACKGROUND;
    rosalinaMenuTabBgColor = THEME_DEFAULT_TAB_BACKGROUND;
    rosalinaMenuFontColor = THEME_DEFAULT_FONT;

    if (result->compressed == NULL || result->compressedSize == 0)
        return false;

    if (result->compressedSize < 4 || result->compressed[0] != 0x11)
        return false;

    u32 outputSize = ((u32)result->compressed[1] << 16)
                   | ((u32)result->compressed[2] << 8)
                   | (u32)result->compressed[3];
    u32 headerSize = 4;
    if (outputSize == 0)
    {
        if (result->compressedSize < 8)
            return false;
        outputSize = ((u32)result->compressed[4] << 24)
                   | ((u32)result->compressed[5] << 16)
                   | ((u32)result->compressed[6] << 8)
                   | (u32)result->compressed[7];
        headerSize = 8;
    }

    if (outputSize < 0x90u)
        return false;
    if (outputSize > THEME_BODY_PREFIX_SIZE)
        outputSize = THEME_BODY_PREFIX_SIZE;
    if (result->compressedSize <= headerSize
        || !LZ11_DecompressPrefix(result->compressed, result->compressedSize,
                                 themeDecompressedBuffer, outputSize))
        return false;

    result->decompressed = themeDecompressedBuffer;
    result->decompressedSize = outputSize;
    memset(result->header, 0, sizeof(result->header));
    memcpy(result->header, result->decompressed,
           outputSize < sizeof(result->header) ? outputSize : sizeof(result->header));
    result->headerValid = true;

    u32 cursorMainColor = 0;
    u32 bottomBackground = 0;
    u32 bottomIconBackground = 0;
    u32 topSolidBackground = 0;
    u32 zoomedTextColor = 0;
    bool hasCursor = ThemeInspector_ReadBlockColor(result->decompressed, outputSize,
        0x2C, 0x30, 0x0C, 3, &cursorMainColor);
    u32 bottomDrawType;
    bool hasBottomSolidBackground = ThemeInspector_ReadU32(result->decompressed, outputSize,
        0x20, &bottomDrawType) && bottomDrawType == 1;
    bool hasBottomBackground = hasBottomSolidBackground
        && ThemeInspector_ReadBlockColor(result->decompressed, outputSize,
            0x88, 0x8C, 0x09, 3, &bottomBackground);
    bool hasBottomIconBackground = hasBottomSolidBackground
        && ThemeInspector_ReadBlockColor(result->decompressed, outputSize,
            0x80, 0x84, 0x0D, 3, &bottomIconBackground);
    bool hasTopSolidBackground = false;
    u32 topDrawType;
    if (ThemeInspector_ReadU32(result->decompressed, outputSize, 0x0C, &topDrawType)
        && topDrawType == 1)
    {
        u32 topColorPointer;
        if (ThemeInspector_ReadU32(result->decompressed, outputSize, 0x14, &topColorPointer)
            && topColorPointer != 0)
            hasTopSolidBackground = ThemeInspector_ReadRgb888(result->decompressed, outputSize,
                topColorPointer, &topSolidBackground);
    }
    bool hasZoomedText = ThemeInspector_ReadBlockColor(result->decompressed, outputSize,
        0x78, 0x7C, 0x0D, 10, &zoomedTextColor);

    if (hasCursor)
        rosalinaMenuAccentColor = cursorMainColor;
    if (hasBottomBackground)
        rosalinaMenuBgColor = bottomBackground;
    else if (hasTopSolidBackground)
        rosalinaMenuBgColor = topSolidBackground;
    if (hasBottomIconBackground)
        rosalinaMenuTabBgColor = bottomIconBackground;
    else if (hasTopSolidBackground)
        rosalinaMenuTabBgColor = topSolidBackground;
    if (hasZoomedText)
    {
        u32 textBrightness = ThemeInspector_GetBrightness(zoomedTextColor);
        u32 backgroundBrightness = ThemeInspector_GetBrightness(rosalinaMenuBgColor);
        u32 brightnessDifference = textBrightness > backgroundBrightness
            ? textBrightness - backgroundBrightness : backgroundBrightness - textBrightness;
        rosalinaMenuFontColor = brightnessDifference > 10
            ? zoomedTextColor : ThemeInspector_GetContrastColor(rosalinaMenuBgColor);
    }
    else
        rosalinaMenuFontColor = ThemeInspector_GetContrastColor(rosalinaMenuBgColor);

    // Keep the old color array for the diagnostic screen
    result->colors.top[0] = ((rosalinaMenuAccentColor >> 11) & 0x1F) << 3;
    result->colors.top[1] = ((rosalinaMenuAccentColor >> 5) & 0x3F) << 2;
    result->colors.top[2] = (rosalinaMenuAccentColor & 0x1F) << 3;
    return true;
}

static void ThemeInspector_FreeReadResult(ThemeReadResult *result)
{
    result->compressed = NULL;
    result->compressedSize = 0;
    result->decompressed = NULL;
    result->decompressedSize = 0;
    result->openResult = -1;
    result->readResult = -1;
    result->totalRead = 0;
}

static bool ThemeInspector_ReadFromArchive(FS_Archive archive, const char *path, ThemeReadResult *result)
{
    IFile file = { 0 };
    u64 fileSize = 0;
    u32 readSize;
    u32 bytesToRead;

    result->readResult = -1;
    result->compressedSize = 0;
    result->totalRead = 0;
    result->openResult = IFile_OpenFromArchive(&file, archive, fsMakePath(PATH_ASCII, path), FS_OPEN_READ);
    if (R_FAILED(result->openResult))
        return false;

    result->sizeResult = IFile_GetSize(&file, &fileSize);
    if (R_FAILED(result->sizeResult) || fileSize == 0 || fileSize > 0xFFFFFFFFu)
    {
        IFile_Close(&file);
        return false;
    }

    bytesToRead = fileSize < BODY_CACHE_READ_SIZE ? (u32)fileSize : BODY_CACHE_READ_SIZE;
    readSize = bytesToRead;
    result->compressed = themeCompressedBuffer;
    result->compressedSize = readSize;
    if (result->compressed == NULL)
    {
        IFile_Close(&file);
        result->readResult = -1;
        return false;
    }

    result->totalRead = 0;
    result->readResult = IFile_Read(&file, &result->totalRead, result->compressed, readSize);
    IFile_Close(&file);
    return R_SUCCEEDED(result->readResult) && result->totalRead == readSize;
}

static bool ThemeInspector_ReadBodyCache(ThemeReadResult *result)
{
    static const u32 extdataIds[] = { 0x000002cc, 0x000002cd, 0x000002ce, 0x000002cf };
    static const char *candidatePaths[] = {
        "/BodyCache.bin", "/00000004", "/00000000/00000004"
    };
    s32 preferredIndex = -1;
    u8 region = 0xFF;
    result->usedPath = candidatePaths[0];
    if (R_SUCCEEDED(cfguInit()))
    {
        if (R_SUCCEEDED(CFGU_SecureInfoGetRegion(&region)))
        {
            switch (region)
            {
                case 0: preferredIndex = 0; break;
                case 1: preferredIndex = 1; break;
                case 2: preferredIndex = 2; break;
                case 5: preferredIndex = 3; break;
                default: break;
            }
        }
        cfguExit();
    }

    for (u32 attempt = 0; attempt < sizeof(extdataIds) / sizeof(extdataIds[0]); attempt++)
    {
        u32 idIndex = preferredIndex < 0 ? attempt
                      : ((u32)preferredIndex + attempt) % (sizeof(extdataIds) / sizeof(extdataIds[0]));
        u32 extdataPath[3] = { MEDIATYPE_SD, extdataIds[idIndex], 0 };
        FS_Path pathData = {
            .type = PATH_BINARY,
            .data = extdataPath,
            .size = sizeof(extdataPath),
        };
        FS_Archive archive = 0;
        result->archiveResult = FSUSER_OpenArchive(&archive, ARCHIVE_EXTDATA, pathData);
        if (R_FAILED(result->archiveResult))
            continue;

        for (u32 pathIndex = 0; pathIndex < sizeof(candidatePaths) / sizeof(candidatePaths[0]); pathIndex++)
        {
            if (ThemeInspector_ReadFromArchive(archive, candidatePaths[pathIndex], result)
                && result->compressedSize != 0)
            {
                result->usedPath = candidatePaths[pathIndex];
                ThemeInspector_CloseArchive(archive);
                return true;
            }

            ThemeInspector_FreeReadResult(result);
        }

        ThemeInspector_CloseArchive(archive);
    }

    return false;
}

static bool ThemeInspector_NameEndsWith(const char *name, const char *suffix)
{
    size_t nameLen = strlen(name);
    size_t suffixLen = strlen(suffix);
    return nameLen >= suffixLen && strcmp(name + nameLen - suffixLen, suffix) == 0;
}

static void ThemeInspector_SetZipMessage(char *output, u32 outputSize, const char *name)
{
    static const char prefix[] = "[--] extract to /themes/";
    static const char suffix[] = "/ first";
    size_t prefixSize = sizeof(prefix) - 1;
    size_t suffixSize = sizeof(suffix) - 1;
    size_t nameSize = strlen(name);
    if (nameSize > 16) nameSize = 16; // Truncate long names so it fits on screen
    size_t available;
    size_t copied = 0;

    if (outputSize == 0)
        return;

    available = outputSize - 1;
    if (available < prefixSize)
        prefixSize = available;
    memcpy(output + copied, prefix, prefixSize);
    copied += prefixSize;

    available = outputSize - 1 - copied;
    if (available > suffixSize)
        available -= suffixSize;
    else
        available = 0;
    if (nameSize > available)
        nameSize = available;
    memcpy(output + copied, name, nameSize);
    copied += nameSize;

    available = outputSize - 1 - copied;
    if (suffixSize > available)
        suffixSize = available;
    memcpy(output + copied, suffix, suffixSize);
    copied += suffixSize;
    output[copied] = 0;
}

static bool ThemeInspector_FindSdTheme(ThemeReadResult *result, char *sourcePath, u32 sourcePathSize, char *extraLine, u32 extraLineSize)
{
    FS_Archive archive = 0;
    Handle directory = 0;
    FS_DirectoryEntry entries[8];
    u32 entriesRead;
    Result res;
    bool found = false;

    result->archiveResult = FSUSER_OpenArchive(&archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""));
    if (R_FAILED(result->archiveResult))
        return false;

    res = FSUSER_OpenDirectory(&directory, archive, fsMakePath(PATH_ASCII, "/themes"));
    if (R_FAILED(res))
    {
        result->openResult = res;
        ThemeInspector_CloseArchive(archive);
        return false;
    }

    while (!found && R_SUCCEEDED(FSDIR_Read(directory, &entriesRead, 8, entries)) && entriesRead != 0)
    {
        for (u32 i = 0; i < entriesRead && !found; i++)
        {
            char name[128];
            char bodyPath[192];
            int nameLength;

            if ((entries[i].attributes & 1) == 0)
            {
                nameLength = utf16_to_utf8((u8 *)name, entries[i].name, sizeof(name) - 1);
                if (nameLength > 0)
                {
                    name[nameLength] = 0;
                    if (ThemeInspector_NameEndsWith(name, ".zip"))
                        ThemeInspector_SetZipMessage(extraLine, extraLineSize, name);
                }
                continue;
            }

            nameLength = utf16_to_utf8((u8 *)name, entries[i].name, sizeof(name) - 1);
            if (nameLength <= 0)
                continue;
            name[nameLength] = 0;
            snprintf(bodyPath, sizeof(bodyPath), "/themes/%s/body_LZ.bin", name);

            result->openResult = 0;
            result->readResult = -1;
            result->totalRead = 0;
            if (ThemeInspector_ReadFromArchive(archive, bodyPath, result))
            {
                snprintf(sourcePath, sourcePathSize, "/themes/%s/body_LZ.bin", name);
                result->usedPath = sourcePath;
                extraLine[0] = 0;
                found = true;
            }
            else
                ThemeInspector_FreeReadResult(result);
        }
    }

    FSDIR_Close(directory);
    ThemeInspector_CloseArchive(archive);
    return found;
}

static void ThemeInspector_ShowResult(const char *source, ThemeReadResult *result, const char *extraLine, const char *dumpPath)
{
    ThemeInspector_DumpFile(dumpPath, result->compressed, result->compressedSize);
    if (result->headerValid)
    {
        ThemeInspector_DumpFile("/luma/rosalina/theme_header.bin", result->header, sizeof(result->header));
    }
    else
        rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;

    ThemeInspector_DrawDiagnostic(source, result, extraLine);
    ThemeInspector_WaitForBack();
    ThemeInspector_SaveColors();
}

void RosalinaThemeInspector_DetectAndApply(void)
{
    ThemeReadResult result = { 0 };
    bool readOk;

    rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;
    ThemeInspector_DrawHeader("Reading theme...", COLOR_WHITE);
    readOk = ThemeInspector_ReadBodyCache(&result);
    ThemeInspector_Decode(&result);
    (void)readOk;
    ThemeInspector_ShowResult("BodyCache.bin (extdata)", &result, NULL, "/luma/rosalina/theme_dump.bin");
    ThemeInspector_FreeReadResult(&result);
}

void RosalinaThemeInspector_TestDecompression(void)
{
    ThemeReadResult result = { 0 };
    char sourcePath[192] = "";
    char extraLine[128] = "";
    bool found;

    rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;
    ThemeInspector_DrawHeader("Searching /themes/...", COLOR_WHITE);
    found = ThemeInspector_FindSdTheme(&result, sourcePath, sizeof(sourcePath), extraLine, sizeof(extraLine));
    if (!found && result.compressed == NULL)
        result.readResult = -1;
    ThemeInspector_Decode(&result);
    ThemeInspector_ShowResult("/themes/ (SD)", &result, extraLine[0] != 0 ? extraLine : NULL, "/luma/rosalina/theme_test_dump.bin");
    ThemeInspector_FreeReadResult(&result);
}
