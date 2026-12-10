#pragma once

#include "menu.h"

#define ROSALINA_TAB_COUNT 6
#define ROSALINA_TAB_BAR_HEIGHT 28

void RosalinaMenu_DrawTabBar(void);
void RosalinaTabs_Init(void);
Menu *RosalinaTabs_GetActiveMenu(void);
bool RosalinaTabs_IsTabMenu(const Menu *menu);
s32 RosalinaTabs_GetActiveIndex(void);
void RosalinaTabs_Move(s32 direction);
