#include <3ds.h>
#include <string.h>
#include "draw.h"
#include "menus/tabbar.h"
#include "theme_inspector.h"

#define ROSALINA_SECTION_COUNT 5

#define TAB_INACTIVE_COLOR RGB565(0x0A, 0x15, 0x0E) // #555577 quantized to RGB565
#define TAB_TEXT_COLOR     RGB565(0x1F, 0x3F, 0x1F)

static void Draw_DrawRect(u32 x, u32 y, u32 width, u32 height, u32 color)
{
    u16 *const framebuffer = (u16 *)FB_BOTTOM_VRAM_ADDR;

    for (u32 px = x; px < x + width && px < SCREEN_BOT_WIDTH; px++)
        for (u32 py = y; py < y + height && py < SCREEN_BOT_HEIGHT; py++)
            framebuffer[px * SCREEN_BOT_HEIGHT + (SCREEN_BOT_HEIGHT - py - 1)] = (u16)color;
}

static void Draw_TabLabel(u32 x, u32 y, const char *label, u32 textColor, u32 backgroundColor)
{
    Draw_DrawStringWithBackground(x, y, textColor, backgroundColor, label);
}

void RosalinaMenu_DrawTabBar(void)
{
    static const char *const labels[ROSALINA_SECTION_COUNT] = {
        "HOME", "GAME", "SYS", "DISP", "MISC",
    };

    const s32 activeTab = RosalinaTabs_GetActiveIndex();
    for (u32 i = 0; i < ROSALINA_SECTION_COUNT; i++)
    {
        u32 left = i * SCREEN_BOT_WIDTH / ROSALINA_SECTION_COUNT;
        u32 right = (i + 1) * SCREEN_BOT_WIDTH / ROSALINA_SECTION_COUNT;
        u32 width = right - left;
        u32 backgroundColor = ((s32)i == activeTab) ? rosalinaMenuAccentColor : TAB_INACTIVE_COLOR;
        u32 labelWidth = (u32)strlen(labels[i]) * SPACING_X;
        u32 labelX = left + (width - labelWidth) / 2;

        Draw_DrawRect(left, 0, width, ROSALINA_TAB_BAR_HEIGHT, backgroundColor);
        Draw_TabLabel(labelX, 9, labels[i], TAB_TEXT_COLOR, backgroundColor);
    }
}
