#pragma once

#include <string>
#include "OperationResult.h"

namespace FixBot
{
    struct SystemInfoResult
    {
        OperationResult operation;
        std::wstring report;
    };

    // Lit l'espace du volume contenant le dossier Windows.
    // Ne modifie aucun fichier ni parametre systeme.
    SystemInfoResult GetDiskInformation();
}
