#include <3ds.h>
#include <string.h>
#include "draw.h"
#include "menus/tabbar.h"
#include "theme_inspector.h"

#define ROSALINA_SECTION_COUNT 5

// Automatically picks black or white text depending on the background brightness
u32 GetContrastColor(u32 bg)
{
    u32 r = (bg >> 11) & 0x1F;
    u32 g = (bg >> 5) & 0x3F;
    u32 b = bg & 0x1F;
    u32 y = (r * 299 + g * 587 + b * 114) / 1000;
    return (y > 18) ? RGB565(0, 0, 0) : RGB565(31, 31, 31);
}

void Draw_DrawRect(u32 x, u32 y, u32 width, u32 height, u32 color)
{
    // The cache holds the framebuffer that must be restored when Rosalina exits.
    // Draw into the active VRAM framebuffer, just like draw.c's text renderer.
    u16 *fb = (u16 *)FB_BOTTOM_VRAM_ADDR;

    for (u32 i = 0; i < height; i++) {
        for (u32 j = 0; j < width; j++) {
            u32 px = x + j;
            u32 py = y + i;
            if (px < SCREEN_BOT_WIDTH && py < SCREEN_BOT_HEIGHT) {
                fb[px * SCREEN_BOT_HEIGHT + (SCREEN_BOT_HEIGHT - py - 1)] = (u16)color;
            }
        }
    }
}

void RosalinaMenu_DrawTabBar(void)
{
    static const char *const labels[ROSALINA_SECTION_COUNT] = {
        "HOME", "GAME", "SYS", "DISP", "MISC",
    };

    // This will now correctly call the function from main.c
    const s32 activeTab = RosalinaTabs_GetActiveIndex(); 
    
    for (u32 i = 0; i < ROSALINA_SECTION_COUNT; i++)
    {
        u32 left = i * SCREEN_BOT_WIDTH / ROSALINA_SECTION_COUNT;
        u32 right = (i + 1) * SCREEN_BOT_WIDTH / ROSALINA_SECTION_COUNT;
        u32 width = right - left;
        
        u32 backgroundColor = ((s32)i == activeTab) ? rosalinaMenuAccentColor : rosalinaMenuTabBgColor;
        u32 textColor = GetContrastColor(backgroundColor);

        u32 labelWidth = (u32)strlen(labels[i]) * SPACING_X;
        u32 labelX = left + (width - labelWidth) / 2;

        Draw_DrawRect(left, 0, width, ROSALINA_TAB_BAR_HEIGHT, backgroundColor);
        Draw_DrawStringWithBackground(labelX, 9, textColor, backgroundColor, labels[i]);
    }
}
