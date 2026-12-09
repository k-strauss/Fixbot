#pragma once

#include <string>

namespace FixBot
{
    // Donnees de diagnostic independantes de l'interface graphique.
    // Les rapports restent en texte pour conserver la compatibilite
    // avec les scanners existants pendant la migration progressive.
    struct DiagnosticReport
    {
        std::wstring disk;
        std::wstring ram;
        std::wstring processes;
        std::wstring startup;
        std::wstring drivers;
        std::wstring temporaryFiles;
        std::wstring advice;
        bool historySaved = false;

        std::wstring ToDisplayText() const;
    };
}
