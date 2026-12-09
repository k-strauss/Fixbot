#include "TempScanner.h"

#include <windows.h>

#include <cwchar>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    struct ScanTotals
    {
        unsigned long long bytes = 0;
        unsigned long long files = 0;
        unsigned long long oldFiles = 0;
        unsigned long long oldBytes = 0;
        unsigned long long inaccessible = 0;
    };

    std::wstring FormatSize(unsigned long long bytes)
    {
        const wchar_t* units[] = { L"o", L"Ko", L"Mo", L"Go", L"To" };
        double value = static_cast<double>(bytes);
        unsigned int unit = 0;

        while (value >= 1024.0 && unit < 4)
        {
            value /= 1024.0;
            ++unit;
        }

        std::wostringstream output;
        output << std::fixed << std::setprecision(2) << value
               << L" " << units[unit];
        return output.str();
    }

    bool IsOlderThanSevenDays(const FILETIME& modified, const FILETIME& threshold)
    {
        ULARGE_INTEGER fileTime = {};
        ULARGE_INTEGER thresholdTime = {};
        fileTime.LowPart = modified.dwLowDateTime;
        fileTime.HighPart = modified.dwHighDateTime;
        thresholdTime.LowPart = threshold.dwLowDateTime;
        thresholdTime.HighPart = threshold.dwHighDateTime;
        return fileTime.QuadPart < thresholdTime.QuadPart;
    }

    void ScanDirectory(
        const std::wstring& directory,
        const FILETIME& threshold,
        ScanTotals& totals,
        unsigned int depth = 0)
    {
        if (depth > 32)
        {
            ++totals.inaccessible;
            return;
        }

        std::wstring pattern = directory;
        if (!pattern.empty() && pattern.back() != L'\\')
        {
            pattern += L'\\';
        }
        pattern += L'*';

        WIN32_FIND_DATAW data = {};
        HANDLE search = FindFirstFileW(pattern.c_str(), &data);

        if (search == INVALID_HANDLE_VALUE)
        {
            const DWORD error = GetLastError();
            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_NO_MORE_FILES)
            {
                ++totals.inaccessible;
            }
            return;
        }

        do
        {
            const wchar_t* name = data.cFileName;
            if (wcscmp(name, L".") == 0 || wcscmp(name, L"..") == 0)
            {
                continue;
            }

            std::wstring fullPath = directory;
            if (!fullPath.empty() && fullPath.back() != L'\\')
            {
                fullPath += L'\\';
            }
            fullPath += name;

            if ((data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            {
                continue;
            }

            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            {
                ScanDirectory(fullPath, threshold, totals, depth + 1);
                continue;
            }

            const unsigned long long size =
                (static_cast<unsigned long long>(data.nFileSizeHigh) << 32) |
                data.nFileSizeLow;

            ++totals.files;
            totals.bytes += size;

            if (IsOlderThanSevenDays(data.ftLastWriteTime, threshold))
            {
                ++totals.oldFiles;
                totals.oldBytes += size;
            }
        }
        while (FindNextFileW(search, &data));

        FindClose(search);
    }

    std::wstring GetWindowsTempPath()
    {
        wchar_t windowsDirectory[MAX_PATH] = {};
        const UINT length = GetWindowsDirectoryW(
            windowsDirectory, MAX_PATH);

        if (length == 0 || length >= MAX_PATH)
        {
            return L"";
        }

        std::wstring path(windowsDirectory, length);
        if (!path.empty() && path.back() != L'\\')
        {
            path += L'\\';
        }
        path += L"Temp";
        return path;
    }
}

namespace FixBot
{
    std::wstring GetTemporaryFilesInformation()
    {
        wchar_t userTemp[MAX_PATH] = {};
        const DWORD tempLength = GetTempPathW(MAX_PATH, userTemp);

        if (tempLength == 0 || tempLength >= MAX_PATH)
        {
            return L"Impossible de trouver le dossier temporaire de l'utilisateur.";
        }

        FILETIME now = {};
        GetSystemTimeAsFileTime(&now);

        ULARGE_INTEGER thresholdValue = {};
        thresholdValue.LowPart = now.dwLowDateTime;
        thresholdValue.HighPart = now.dwHighDateTime;

        constexpr unsigned long long sevenDays =
            7ULL * 24ULL * 60ULL * 60ULL * 10000000ULL;

        thresholdValue.QuadPart =
            thresholdValue.QuadPart > sevenDays
                ? thresholdValue.QuadPart - sevenDays
                : 0;

        FILETIME threshold = {};
        threshold.dwLowDateTime = thresholdValue.LowPart;
        threshold.dwHighDateTime = thresholdValue.HighPart;

        ScanTotals totals;
        std::vector<std::wstring> roots;
        roots.emplace_back(userTemp);

        const std::wstring windowsTemp = GetWindowsTempPath();
        if (!windowsTemp.empty())
        {
            roots.push_back(windowsTemp);
        }

        std::wostringstream output;
        output << L"ANALYSE DES FICHIERS TEMPORAIRES\n\n";

        for (const std::wstring& root : roots)
        {
            const DWORD attributes = GetFileAttributesW(root.c_str());
            output << L"Dossier : " << root << L"\n";

            if (attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
            {
                output << L"  Dossier indisponible.\n\n";
                ++totals.inaccessible;
                continue;
            }

            ScanDirectory(root, threshold, totals);
            output << L"  Analyse terminee.\n\n";
        }

        output << L"Fichiers examines : " << totals.files << L"\n"
               << L"Taille totale : " << FormatSize(totals.bytes) << L"\n"
               << L"Fichiers non modifies depuis 7 jours ou plus : "
               << totals.oldFiles << L"\n"
               << L"Taille de ces anciens fichiers : "
               << FormatSize(totals.oldBytes) << L"\n"
               << L"Emplacements ou acces indisponible : "
               << totals.inaccessible << L"\n\n"
               << L"Attention : l'anciennete ne signifie pas qu'un fichier "
               << L"peut etre supprime sans risque. Aucun fichier n'a ete "
               << L"supprime, deplace ou modifie.";

        return output.str();
    }
}
