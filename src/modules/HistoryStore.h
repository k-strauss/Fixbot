#pragma once

#include <cstddef>
#include <string>

namespace FixBot
{
    // Ajoute un evenement dans un fichier local UTF-16 sous %LOCALAPPDATA%.
    // Retourne false si le dossier ou le fichier ne peut pas etre ecrit.
    bool SaveHistoryEntry(
        const std::wstring& category,
        const std::wstring& summary);

    // Lit les evenements les plus recents du journal local.
    std::wstring GetHistoryInformation(std::size_t maxEntries = 25);
}
