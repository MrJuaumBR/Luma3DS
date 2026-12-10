#pragma once

#include "menu.h"

#define ROSALINA_TAB_COUNT 5
#define ROSALINA_TAB_BAR_HEIGHT 28

void RosalinaMenu_DrawTabBar(void);
void Draw_DrawRect(u32 x, u32 y, u32 width, u32 height, u32 color);
void RosalinaTabs_Init(void);
Menu *RosalinaTabs_GetActiveMenu(void);
bool RosalinaTabs_IsTabMenu(const Menu *menu);
s32 RosalinaTabs_GetActiveIndex(void);
void RosalinaTabs_Move(s32 direction);
