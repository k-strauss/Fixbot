#pragma once

#include <string>
#include "OperationResult.h"

namespace FixBot
{
    struct SystemInfoResult
    {
        OperationResult operation;
        std::wstring report;
        unsigned long long totalBytes = 0;
        unsigned long long usedBytes = 0;
        unsigned long long freeBytes = 0;
        double usagePercent = 0.0;
    };

    // Lit l'espace du volume contenant le dossier Windows.
    // Ne modifie aucun fichier ni parametre systeme.
    SystemInfoResult GetDiskInformation();
}
