#pragma once

#include <string>

namespace FixBot
{
    // Lit les entrees Run et RunOnce du Registre Windows sans les modifier.
    std::wstring GetStartupPrograms();
}
