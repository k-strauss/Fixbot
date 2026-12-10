#include "SystemInfo.h"

#include <windows.h>
#include <iomanip>
#include <sstream>

namespace
{
    std::wstring FormatGigabytes(unsigned long long bytes)
    {
        std::wostringstream output;
        output << std::fixed << std::setprecision(2)
               << static_cast<double>(bytes) /
                  (1024.0 * 1024.0 * 1024.0)
               << L" Go";
        return output.str();
    }
}

namespace FixBot
{
    SystemInfoResult GetDiskInformation()
    {
        SystemInfoResult result;
        wchar_t windowsPath[MAX_PATH] = {};

        const UINT length = GetWindowsDirectoryW(windowsPath, MAX_PATH);
        if (length == 0 || length >= MAX_PATH || length < 3)
        {
            const DWORD error = GetLastError();
            result.operation.status = OperationStatus::Failure;
            result.operation.nativeError = error;
            result.operation.message =
                L"Impossible de determiner le volume Windows.";
            result.report = result.operation.message;
            return result;
        }

        const std::wstring volumeRoot(windowsPath, 3);
        ULARGE_INTEGER available = {};
        ULARGE_INTEGER total = {};
        ULARGE_INTEGER free = {};

        if (!GetDiskFreeSpaceExW(
                volumeRoot.c_str(), &available, &total, &free))
        {
            const DWORD error = GetLastError();
            result.operation.status = OperationStatus::Failure;
            result.operation.nativeError = error;
            result.operation.message =
                L"Impossible de lire l'espace du volume Windows.";
            result.report = result.operation.message;
            return result;
        }

        const unsigned long long used =
            total.QuadPart >= free.QuadPart
                ? total.QuadPart - free.QuadPart
                : 0ULL;

        const double percent = total.QuadPart == 0
            ? 0.0
            : static_cast<double>(used) /
              static_cast<double>(total.QuadPart) * 100.0;

        result.totalBytes = total.QuadPart;
        result.usedBytes = used;
        result.freeBytes = free.QuadPart;
        result.usagePercent = percent;

        std::wostringstream output;
        output << L"Disque Windows : " << volumeRoot
               << L"\r\nEspace total : " << FormatGigabytes(total.QuadPart)
               << L"\r\nEspace utilise : " << FormatGigabytes(used)
               << L"\r\nEspace libre : " << FormatGigabytes(free.QuadPart)
               << L"\r\nOccupation : " << std::fixed
               << std::setprecision(1) << percent << L" %\r\n";

        if (percent >= 95.0)
        {
            output << L"\r\nAttention : ton disque est presque plein.";
        }
        else if (percent >= 85.0)
        {
            output << L"\r\nTon disque commence a manquer de place.";
        }
        else
        {
            output << L"\r\nTon espace disque semble correct.";
        }

        result.operation.status = OperationStatus::Success;
        result.operation.nativeError = ERROR_SUCCESS;
        result.operation.message = L"Informations du disque recuperees.";
        result.report = output.str();
        return result;
    }
}
