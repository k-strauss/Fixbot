#pragma once

#include <string>
#include "DiagnosticReport.h"

namespace FixBot
{
    // Orchestre les scanners existants sans dependre de Win32 UI.
    // Le rapport disque est fourni par l'appelant jusqu'a son extraction
    // dans un service systeme dedie lors d'une etape ulterieure.
    DiagnosticReport RunDiagnostics(const std::wstring& diskReport);
}
