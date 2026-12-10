#include <3ds.h>
#include <stddef.h>
#include <stdlib.h>
#include "draw.h"
#include "ifile.h"
#include "menu.h"
#include "lz11.h"
#include "theme_inspector.h"

#define THEME_EXTDATA_ID 0x00000004u
#define BODY_CACHE_READ_SIZE 0x1000u
#define THEME_COLOR_PREFIX_SIZE 0x28u
#define TOP_SOLID_COLOR_OFFSET 0x14u
#define BOTTOM_SOLID_COLOR_OFFSET 0x24u
#define THEME_DEFAULT_ACCENT RGB565(0x1D, 0x11, 0x0C)

u32 rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;

typedef struct ThemeColors
{
    u8 top[4];
    u8 bottom[4];
} ThemeColors;

static void ThemeInspector_DrawHeader(const char *message, u32 messageColor)
{
    Draw_Lock();
    Draw_ClearFramebuffer();
    Draw_DrawString(10, 10, COLOR_TITLE, "Theme Inspector");
    Draw_DrawString(10, 30, messageColor, message);
    Draw_FlushFramebuffer();
    Draw_Unlock();
}

static void ThemeInspector_DrawSuccess(const ThemeColors *colors)
{
    Draw_Lock();
    Draw_ClearFramebuffer();
    Draw_DrawString(10, 10, COLOR_TITLE, "Theme Inspector");
    Draw_DrawString(10, 30, COLOR_GREEN, "Theme applied!");
    Draw_DrawFormattedString(
        10, 50, COLOR_WHITE, "Top: #%02X%02X%02X",
        (unsigned int)colors->top[0], (unsigned int)colors->top[1], (unsigned int)colors->top[2]
    );
    Draw_DrawFormattedString(
        10, 70, COLOR_WHITE, "Bottom: #%02X%02X%02X",
        (unsigned int)colors->bottom[0], (unsigned int)colors->bottom[1], (unsigned int)colors->bottom[2]
    );
    Draw_DrawString(10, 100, COLOR_WHITE, "Press B to return.");
    Draw_FlushFramebuffer();
    Draw_Unlock();
}

static void ThemeInspector_DrawFailure(const char *reason)
{
    Draw_Lock();
    Draw_ClearFramebuffer();
    Draw_DrawString(10, 10, COLOR_TITLE, "Theme Inspector");
    Draw_DrawString(10, 30, COLOR_RED, "Theme could not be applied.");
    Draw_DrawString(10, 50, COLOR_WHITE, reason);
    Draw_DrawString(10, 70, COLOR_WHITE, "Using the default accent.");
    Draw_DrawString(10, 100, COLOR_WHITE, "Press B to return.");
    Draw_FlushFramebuffer();
    Draw_Unlock();
}

static bool ThemeInspector_ReadBodyCache(u8 **bufferOut, u32 *sizeOut, const char **failureReason)
{
    FS_Archive archive = 0;
    IFile file = { 0 };
    u8 *buffer = NULL;
    bool success = false;
    u64 fileSize = 0;
    u64 totalRead = 0;
    u32 themeExtdataId = THEME_EXTDATA_ID;
    FS_Path extdataPath = {
        .type = PATH_BINARY,
        .data = &themeExtdataId,
        .size = sizeof(themeExtdataId),
    };

    Result res = FSUSER_OpenArchive(&archive, ARCHIVE_SHARED_EXTDATA, extdataPath);
    if (R_FAILED(res))
    {
        *failureReason = "Could not open Home Menu theme data.";
        goto cleanup;
    }

    res = IFile_OpenFromArchive(&file, archive, fsMakePath(PATH_ASCII, "/BodyCache.bin"), FS_OPEN_READ);
    if (R_FAILED(res))
    {
        *failureReason = "Could not open /BodyCache.bin.";
        goto cleanup;
    }

    res = IFile_GetSize(&file, &fileSize);
    if (R_FAILED(res) || fileSize < 4)
    {
        *failureReason = "BodyCache.bin is missing or too small.";
        goto cleanup;
    }

    // Only the first 0x28 decompressed bytes contain the requested color fields.
    u32 bytesToRead = fileSize < BODY_CACHE_READ_SIZE ? (u32)fileSize : BODY_CACHE_READ_SIZE;
    buffer = malloc(bytesToRead);
    if (buffer == NULL)
    {
        *failureReason = "Not enough memory to read theme data.";
        goto cleanup;
    }

    res = IFile_Read(&file, &totalRead, buffer, bytesToRead);
    if (R_FAILED(res) || totalRead != bytesToRead)
    {
        *failureReason = "Could not read /BodyCache.bin.";
        goto cleanup;
    }

    *bufferOut = buffer;
    *sizeOut = bytesToRead;
    buffer = NULL;
    success = true;

cleanup:
    IFile_Close(&file);
    if (archive != 0)
        FSUSER_CloseArchive(archive);
    free(buffer);
    return success;
}

static u32 ThemeInspector_ToRgb565(const u8 *rgb)
{
    return RGB565(rgb[0] >> 3, rgb[1] >> 2, rgb[2] >> 3);
}

static void ThemeInspector_WaitForBack(void)
{
    while (!menuShouldExit)
        if (waitInput() & KEY_B)
            break;
}

void RosalinaThemeInspector_DetectAndApply(void)
{
    u8 *compressed = NULL;
    u32 compressedSize = 0;
    u8 colorHeader[THEME_COLOR_PREFIX_SIZE];
    ThemeColors colors;
    const char *failureReason = "BodyCache.bin is not a valid LZ11 theme cache.";

    rosalinaMenuAccentColor = THEME_DEFAULT_ACCENT;
    ThemeInspector_DrawHeader("Reading theme...", COLOR_WHITE);

    bool readOk = ThemeInspector_ReadBodyCache(&compressed, &compressedSize, &failureReason);
    bool decodeOk = readOk && LZ11_DecompressPrefix(compressed, compressedSize, colorHeader, sizeof(colorHeader));
    free(compressed);

    if (!decodeOk)
    {
        ThemeInspector_DrawFailure(failureReason);
        ThemeInspector_WaitForBack();
        return;
    }

    for (u32 i = 0; i < 4; i++)
    {
        colors.top[i] = colorHeader[TOP_SOLID_COLOR_OFFSET + i];
        colors.bottom[i] = colorHeader[BOTTOM_SOLID_COLOR_OFFSET + i];
    }

    rosalinaMenuAccentColor = ThemeInspector_ToRgb565(colors.top);
    ThemeInspector_DrawSuccess(&colors);
    ThemeInspector_WaitForBack();
}
