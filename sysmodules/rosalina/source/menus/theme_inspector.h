#pragma once

#include <3ds/types.h>

extern u32 rosalinaMenuAccentColor;
extern u32 rosalinaMenuBgColor;
extern u32 rosalinaMenuTabBgColor;
extern u32 rosalinaMenuFontColor;

void RosalinaThemeInspector_DetectAndApply(void);
void RosalinaThemeInspector_TestDecompression(void);
void ThemeInspector_LoadColors(void);
void ThemeInspector_SaveColors(void);
