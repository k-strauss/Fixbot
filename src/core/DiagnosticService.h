#pragma once

#include <string>
#include "DiagnosticReport.h"

namespace FixBot
{
    // Orchestre les scanners existants sans dependre de Win32 UI.
    DiagnosticReport RunDiagnostics();
}
