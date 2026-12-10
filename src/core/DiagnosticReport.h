#pragma once

#include <string>

namespace FixBot
{
    // Donnees de diagnostic independantes de l'UI.
    struct DiagnosticReport
    {
        std::wstring disk;
        std::wstring diskWarning;
        std::wstring ram;
        std::wstring processes;
        std::wstring startup;
        std::wstring drivers;
        std::wstring temporaryFiles;
        std::wstring advice;
        std::wstring error;
        bool historySaved = false;
        bool cancelled = false;

        std::wstring ToDisplayText() const;
    };
}
