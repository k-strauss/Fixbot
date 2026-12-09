#pragma once

#include <string>

namespace FixBot
{
    // Vide la Corbeille Windows apres confirmation explicite de l'utilisateur.
    // Retourne un message lisible en francais.
    std::wstring EmptyRecycleBin();

    // Supprime uniquement les fichiers temporaires vieux d’au moins sept jours.
    std::wstring CleanOldTemporaryFiles();
}
