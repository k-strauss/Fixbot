#include "DashboardSnapshot.h"

#include "SystemInfo.h"
#include "../modules/RamScanner.h"

#include <windows.h>

namespace FixBot
{
    DashboardSnapshot GetDashboardSnapshot()
    {
        DashboardSnapshot snapshot;

        const SystemInfoResult disk = GetDiskInformation();
        if (disk.operation.Succeeded())
        {
            snapshot.diskAvailable = true;
            snapshot.diskTotalBytes = disk.totalBytes;
            snapshot.diskUsedBytes = disk.usedBytes;
            snapshot.diskFreeBytes = disk.freeBytes;
            snapshot.diskUsagePercent = disk.usagePercent;
        }
        else
        {
            snapshot.warning = disk.operation.message;
        }

        MEMORYSTATUSEX memory = {};
        memory.dwLength = sizeof(memory);
        if (GlobalMemoryStatusEx(&memory))
        {
            snapshot.memoryAvailable = true;
            snapshot.memoryTotalBytes = memory.ullTotalPhys;
            snapshot.memoryAvailableBytes = memory.ullAvailPhys;
            snapshot.memoryUsedBytes =
                memory.ullTotalPhys - memory.ullAvailPhys;
            snapshot.memoryUsagePercent = memory.dwMemoryLoad;
        }
        else
        {
            if (!snapshot.warning.empty())
            {
                snapshot.warning += L"\r\n";
            }
            snapshot.warning += L"Impossible de lire les informations de RAM.";
        }

        snapshot.topProcesses = GetTopMemoryProcesses(5);
        return snapshot;
    }
}
