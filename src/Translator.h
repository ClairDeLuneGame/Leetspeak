#pragma once

#include "Leet.h"

namespace Translator
{
    // Menus in skipMenus are left untouched while they are open, for the ones
    // that read back the text they display.
    void Install(Leet::Level level, std::vector<std::string> skipMenus);
}
