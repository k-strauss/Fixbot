#include "Repair.h"

#include <windows.h>
#include <shellapi.h>

#include <cwchar>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    struct CleanupTotals
    {
        unsigned long long deletedFiles = 0;
        unsigned long long deletedBytes = 0;
        unsigned long long failedFiles = 0;
    };

    bool IsOlderThan(const FILETIME& modified, const FILETIME& cutoff)
    {
        ULARGE_INTEGER file = {};
        ULARGE_INTEGER limit = {};
        file.LowPart = modified.dwLowDateTime;
        file.HighPart = modified.dwHighDateTime;
        limit.LowPart = cutoff.dwLowDateTime;
        limit.HighPart = cutoff.dwHighDateTime;
        return file.QuadPart < limit.QuadPart;
    }

    void CleanDirectory(
        const std::wstring& directory,
        const FILETIME& cutoff,
        CleanupTotals& totals,
        unsigned int depth)
    {
        if (depth > 32)
        {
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
            return;
        }

        do
        {
            if (wcscmp(data.cFileName, L".") == 0 ||
                wcscmp(data.cFileName, L"..") == 0)
            {
                continue;
            }

            // Ne jamais suivre les liens/jonctions hors des dossiers temporaires.
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            {
                continue;
            }

            std::wstring path = directory;
            if (!path.empty() && path.back() != L'\\')
            {
                path += L'\\';
            }
            path += data.cFileName;

            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            {
                CleanDirectory(path, cutoff, totals, depth + 1);
                continue; // Les dossiers ne sont jamais supprimes.
            }

            if (!IsOlderThan(data.ftLastWriteTime, cutoff))
            {
                continue;
            }

            const unsigned long long size =
                (static_cast<unsigned long long>(data.nFileSizeHigh) << 32) |
                data.nFileSizeLow;

            if (DeleteFileW(path.c_str()))
            {
                ++totals.deletedFiles;
                totals.deletedBytes += size;
            }
            else
            {
                // Fichier verrouille, inaccessible ou protege : on le laisse.
                ++totals.failedFiles;
            }
        }
        while (FindNextFileW(search, &data));

        FindClose(search);
    }

    std::wstring FormatCleanupSize(unsigned long long bytes)
    {
        const wchar_t* units[] = { L"o", L"Ko", L"Mo", L"Go", L"To" };
        double value = static_cast<double>(bytes);
        unsigned int unit = 0;
        while (value >= 1024.0 && unit < 4)
        {
            value /= 1024.0;
            ++unit;
        }
        std::wostringstream out;
        out << std::fixed << std::setprecision(2) << value << L" " << units[unit];
        return out.str();
    }
}

namespace FixBot
{
    std::wstring EmptyRecycleBin()
    {
        const HRESULT result = SHEmptyRecycleBinW(
            nullptr,
            nullptr,
            SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND
        );

        if (SUCCEEDED(result))
        {
            return L"La Corbeille Windows a ete videe.";
        }

        std::wostringstream message;
        message << L"Impossible de vider la Corbeille. Code d'erreur : 0x"
                << std::hex << static_cast<unsigned long>(result) << L".";
        return message.str();
    }

    std::wstring CleanOldTemporaryFiles()
    {
        FILETIME now = {};
        GetSystemTimeAsFileTime(&now);

        ULARGE_INTEGER cutoffValue = {};
        cutoffValue.LowPart = now.dwLowDateTime;
        cutoffValue.HighPart = now.dwHighDateTime;

        constexpr unsigned long long sevenDays =
            7ULL * 24ULL * 60ULL * 60ULL * 10000000ULL;

        cutoffValue.QuadPart = cutoffValue.QuadPart > sevenDays
            ? cutoffValue.QuadPart - sevenDays
            : 0;

        FILETIME cutoff = {};
        cutoff.LowPart = cutoffValue.LowPart;
        cutoff.HighPart = cutoffValue.HighPart;

        std::vector<std::wstring> roots;
        wchar_t userTemp[MAX_PATH] = {};
        const DWORD userLength = GetTempPathW(MAX_PATH, userTemp);
        if (userLength > 0 && userLength < MAX_PATH)
        {
            roots.emplace_back(userTemp);
        }

        wchar_t windowsDirectory[MAX_PATH] = {};
        const UINT windowsLength = GetWindowsDirectoryW(windowsDirectory, MAX_PATH);
        if (windowsLength > 0 && windowsLength < MAX_PATH)
        {
            std::wstring windowsTemp(windowsDirectory, windowsLength);
            if (!windowsTemp.empty() && windowsTemp.back() != L'\\')
            {
                windowsTemp += L'\\';
            }
            windowsTemp += L"Temp";
            roots.push_back(windowsTemp);
        }

        CleanupTotals totals;
        for (const std::wstring& root : roots)
        {
            const DWORD attributes = GetFileAttributesW(root.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
                (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            {
                continue;
            }
            CleanDirectory(root, cutoff, totals, 0);
        }

        std::wostringstream output;
        output << L"NETTOYAGE DES FICHIERS TEMPORAIRES\n\n"
               << L"Fichiers supprimes (derniere modification >= 7 jours) : "
               << totals.deletedFiles << L"\n"
               << L"Espace correspondant : " << FormatCleanupSize(totals.deletedBytes) << L"\n"
               << L"Fichiers ignores car verrouilles ou inaccessibles : "
               << totals.failedFiles << L"\n\n"
               << L"Les dossiers ne sont pas supprimes. Les fichiers recents et "
               << L"les liens/jonctions sont ignores.";
        return output.str();
    }
}
