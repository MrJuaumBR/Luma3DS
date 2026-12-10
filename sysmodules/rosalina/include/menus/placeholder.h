#pragma once

#include "menu.h"

static inline void RosalinaPlaceholder_Build(Menu *menu, const char *title)
{
    *menu = (Menu){
        .title = title,
        .items = {
            { .title = "Coming in a later phase", .action_type = MENU_DISABLED },
            { .action_type = MENU_END },
        },
    };
}
