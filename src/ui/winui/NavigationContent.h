#pragma once

#include "NavigationSection.h"

#include <string>

namespace FixBot::UI
{
    // Contenu de presentation minimal, independant des controles XAML.
    // Les pages seront reliees aux services metier dans les phases suivantes.
    struct NavigationContent
    {
        std::wstring title;
        std::wstring description;
    };

    inline NavigationContent GetNavigationContent(NavigationSection section)
    {
        switch (section)
        {
        case NavigationSection::Dashboard:
            return {
                L"Tableau de bord",
                L"Les indicateurs disque, RAM et processus seront ajoutes a la phase 5."
            };

        case NavigationSection::Diagnostics:
            return {
                L"Diagnostic",
                L"Les pages de diagnostic detaillees seront connectees aux services C++ a la phase 6."
            };

        case NavigationSection::Repairs:
            return {
                L"Reparations",
                L"Les actions securisees existantes seront presentees ici a la phase 7."
            };

        case NavigationSection::AdviceAndHistory:
            return {
                L"Conseils et historique",
                L"Les conseils locaux et l'historique seront migres a la phase 8."
            };
        }

        return {
            L"Section indisponible",
            L"La destination selectionnee n'est pas reconnue."
        };
    }
}
