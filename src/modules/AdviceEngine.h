#pragma once

#include <string>

namespace FixBot
{
    // Produit des explications locales a partir des rapports deja generes.
    // Aucun modele distant, acces reseau ou collecte de donnees n'est utilise.
    std::wstring GetLocalAdvice(
        const std::wstring& diskReport,
        const std::wstring& ramReport,
        const std::wstring& processReport,
        const std::wstring& startupReport,
        const std::wstring& driverReport,
        const std::wstring& temporaryReport);
}
