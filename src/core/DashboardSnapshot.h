#pragma once

#include <string>

namespace FixBot
{
    // Mesures instantanees destinees au tableau de bord.
    struct DashboardSnapshot
    {
        bool diskAvailable = false;
        unsigned long long diskTotalBytes = 0;
        unsigned long long diskUsedBytes = 0;
        unsigned long long diskFreeBytes = 0;
        double diskUsagePercent = 0.0;

        bool memoryAvailable = false;
        unsigned long long memoryTotalBytes = 0;
        unsigned long long memoryUsedBytes = 0;
        unsigned long long memoryAvailableBytes = 0;
        unsigned long memoryUsagePercent = 0;

        std::wstring topProcesses;
        std::wstring warning;
    };

    DashboardSnapshot GetDashboardSnapshot();
}
