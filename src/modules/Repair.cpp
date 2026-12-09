#include "Repair.h"

#include <windows.h>
#include <shellapi.h>

#include <cwchar>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <utility>

namespace
{

    const wchar_t* const kStartupRunKeys[] = {
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        L"Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"
    };
    const REGSAM kStartupViews[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };

    std::wstring EncodeRegistryName(const std::wstring& value)
    {
        static const wchar_t digits[] = L"0123456789ABCDEF";
        std::wstring result;
        for (wchar_t ch : value)
        {
            const unsigned int code = static_cast<unsigned int>(ch);
            result.push_back(digits[(code >> 12) & 15]);
            result.push_back(digits[(code >> 8) & 15]);
            result.push_back(digits[(code >> 4) & 15]);
            result.push_back(digits[code & 15]);
        }
        return result;
    }

    struct StartupMatch
    {
        std::wstring subKey;
        REGSAM view = 0;
        DWORD type = 0;
        std::vector<BYTE> data;
    };

    unsigned int FindStartupMatches(const std::wstring& name, StartupMatch& found)
    {
        unsigned int count = 0;
        for (REGSAM view : kStartupViews)
        {
            for (const wchar_t* subKey : kStartupRunKeys)
            {
                HKEY key = nullptr;
                if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey, 0,
                        KEY_QUERY_VALUE | view, &key) != ERROR_SUCCESS)
                    continue;
                DWORD type = 0, bytes = 0;
                if (RegQueryValueExW(key, name.c_str(), nullptr, &type,
                        nullptr, &bytes) == ERROR_SUCCESS &&
                    (type == REG_SZ || type == REG_EXPAND_SZ) &&
                    bytes >= sizeof(wchar_t) && bytes <= 64 * 1024 &&
                    (bytes % sizeof(wchar_t)) == 0)
                {
                    std::vector<BYTE> raw(bytes, 0);
                    DWORD actual = bytes, actualType = 0;
                    if (RegQueryValueExW(key, name.c_str(), nullptr, &actualType,
                            raw.data(), &actual) == ERROR_SUCCESS &&
                        actualType == type && actual >= sizeof(wchar_t) &&
                        actual <= bytes && (actual % sizeof(wchar_t)) == 0)
                    {
                        const wchar_t* text = reinterpret_cast<const wchar_t*>(raw.data());
                        const std::size_t charCount = actual / sizeof(wchar_t);
                        bool terminated = false;
                        for (std::size_t i = 0; i < charCount; ++i)
                            if (text[i] == L'\0') { terminated = true; break; }
                        if (terminated)
                        {
                            ++count;
                            found.subKey = subKey;
                            found.view = view;
                            found.type = actualType;
                            raw.resize(actual);
                            found.data = std::move(raw);
                        }
                    }
                }
                RegCloseKey(key);
            }
        }
        return count;
    }

    std::wstring StartupBackupPath(const std::wstring& name)
    {
        return L"Software\\FixBot\\DisabledStartup\\" + EncodeRegistryName(name);
    }

    bool ReadRegistryString(HKEY key, const wchar_t* field, std::wstring& value)
    {
        DWORD type = 0, bytes = 0;
        if (RegQueryValueExW(key, field, nullptr, &type, nullptr, &bytes) != ERROR_SUCCESS ||
            type != REG_SZ || bytes < sizeof(wchar_t) ||
            bytes > 64 * 1024 || (bytes % sizeof(wchar_t)) != 0)
            return false;
        std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 1, L'\0');
        if (RegQueryValueExW(key, field, nullptr, &type,
                reinterpret_cast<BYTE*>(buffer.data()), &bytes) != ERROR_SUCCESS)
            return false;
        value.assign(buffer.data());
        return true;
    }

    bool ReadRegistryDword(HKEY key, const wchar_t* field, DWORD& value)
    {
        DWORD type = 0;
        DWORD bytes = sizeof(value);
        return RegQueryValueExW(key, field, nullptr, &type,
            reinterpret_cast<BYTE*>(&value), &bytes) == ERROR_SUCCESS &&
            type == REG_DWORD && bytes == sizeof(value);
    }

    bool IsAllowedStartupKey(const std::wstring& path)
    {
        return path == kStartupRunKeys[0] || path == kStartupRunKeys[1];
    }

    bool IsSameRegistryValue(HKEY key, const std::wstring& name,
        DWORD expectedType, const std::vector<BYTE>& expectedData)
    {
        DWORD type = 0, bytes = 0;
        if (RegQueryValueExW(key, name.c_str(), nullptr, &type, nullptr, &bytes) != ERROR_SUCCESS ||
            type != expectedType || bytes != expectedData.size())
            return false;
        std::vector<BYTE> current(bytes);
        return RegQueryValueExW(key, name.c_str(), nullptr, &type,
            current.data(), &bytes) == ERROR_SUCCESS &&
            type == expectedType && current == expectedData;
    }

    struct CleanupTotals
    {
        unsigned long long deletedFiles = 0;
        unsigned long long deletedBytes = 0;
        unsigned long long failedFiles = 0;
        unsigned long long skippedFiles = 0;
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
        CleanupTotals& totals)
    {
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
                ++totals.skippedFiles;
                continue;
            }

            std::wstring path = directory;
            if (!path.empty() && path.back() != L'\\')
            {
                path += L'\\';
            }
            path += data.cFileName;

            // V10 : ne pas descendre dans les sous-dossiers. Cela evite
            // de parcourir un chemin qui pourrait avoir ete remplace par une jonction.
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            {
                continue;
            }

            if ((data.dwFileAttributes &
                (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY |
                 FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0)
            {
                ++totals.skippedFiles;
                continue;
            }

            // Ouvre l'objet lui-meme sans suivre un eventuel lien symbolique.
            HANDLE candidate = CreateFileW(
                path.c_str(), DELETE | FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (candidate == INVALID_HANDLE_VALUE)
            {
                ++totals.failedFiles;
                continue;
            }

            BY_HANDLE_FILE_INFORMATION info = {};
            const bool infoOk = GetFileInformationByHandle(candidate, &info) != FALSE;
            const DWORD attributes = info.dwFileAttributes;
            FILETIME handleModified = info.ftLastWriteTime;
            const bool safeAttributes = infoOk &&
                (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT |
                    FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) == 0;

            if (!safeAttributes || !IsOlderThan(handleModified, cutoff))
            {
                if (infoOk && (attributes & (FILE_ATTRIBUTE_DIRECTORY |
                    FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY |
                    FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0)
                    ++totals.skippedFiles;
                CloseHandle(candidate);
                continue;
            }

            const unsigned long long size =
                (static_cast<unsigned long long>(info.nFileSizeHigh) << 32) |
                info.nFileSizeLow;
            FILE_DISPOSITION_INFO disposition = {};
            disposition.DeleteFile = TRUE;
            if (SetFileInformationByHandle(candidate, FileDispositionInfo,
                    &disposition, sizeof(disposition)))
            {
                ++totals.deletedFiles;
                totals.deletedBytes += size;
            }
            else
            {
                ++totals.failedFiles;
            }
            CloseHandle(candidate);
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
        cutoff.dwLowDateTime = cutoffValue.LowPart;
        cutoff.dwHighDateTime = cutoffValue.HighPart;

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
                ++totals.failedFiles;
                continue;
            }
            CleanDirectory(root, cutoff, totals);
        }

        std::wostringstream output;
        output << L"NETTOYAGE DES FICHIERS TEMPORAIRES\n\n"
               << L"Fichiers supprimes (derniere modification >= 7 jours) : "
               << totals.deletedFiles << L"\n"
               << L"Espace correspondant : " << FormatCleanupSize(totals.deletedBytes) << L"\n"
               << L"Fichiers ignores car verrouilles ou inaccessibles : "
               << totals.failedFiles << L"\n"
               << L"Fichiers proteges, masques, systeme ou liens ignores : "
               << totals.skippedFiles << L"\n\n"
               << L"Seuls les fichiers directement dans les deux dossiers temporaires "
               << L"sont examines. Les sous-dossiers ne sont pas parcourus.";
        return output.str();
    }

    std::wstring DisableCurrentUserStartupEntry(const std::wstring& valueName)
    {
        if (valueName.empty())
            return L"Indique le nom exact de l'entree.";
        StartupMatch match;
        const unsigned int matches = FindStartupMatches(valueName, match);
        if (matches == 0)
            return L"Entree introuvable ou type non pris en charge. Aucune modification.";
        if (matches > 1)
            return L"Plusieurs entrees correspondent a ce nom. Aucune modification pour eviter de desactiver la mauvaise entree.";

        const std::wstring backupPath = StartupBackupPath(valueName);
        HKEY backup = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, backupPath.c_str(), 0, nullptr,
                REG_OPTION_NON_VOLATILE, KEY_QUERY_VALUE | KEY_SET_VALUE,
                nullptr, &backup, nullptr) != ERROR_SUCCESS)
            return L"Impossible de creer la sauvegarde. L'entree originale est conservee.";
        if (RegQueryValueExW(backup, L"SourceSubKey", nullptr, nullptr,
                nullptr, nullptr) == ERROR_SUCCESS)
        {
            RegCloseKey(backup);
            return L"Une sauvegarde existe deja pour ce nom. Aucune modification.";
        }

        const DWORD savedType = match.type;
        const DWORD nameBytes = static_cast<DWORD>((valueName.size() + 1) * sizeof(wchar_t));
        const DWORD pathBytes = static_cast<DWORD>((match.subKey.size() + 1) * sizeof(wchar_t));
        const bool saved =
            RegSetValueExW(backup, L"ValueName", 0, REG_SZ,
                reinterpret_cast<const BYTE*>(valueName.c_str()), nameBytes) == ERROR_SUCCESS &&
            RegSetValueExW(backup, L"SourceSubKey", 0, REG_SZ,
                reinterpret_cast<const BYTE*>(match.subKey.c_str()), pathBytes) == ERROR_SUCCESS &&
            RegSetValueExW(backup, L"ValueType", 0, REG_DWORD,
                reinterpret_cast<const BYTE*>(&savedType), sizeof(savedType)) == ERROR_SUCCESS &&
            RegSetValueExW(backup, L"ValueData", 0, REG_BINARY,
                match.data.data(), static_cast<DWORD>(match.data.size())) == ERROR_SUCCESS &&
            RegSetValueExW(backup, L"SourceView", 0, REG_DWORD,
                reinterpret_cast<const BYTE*>(&match.view), sizeof(match.view)) == ERROR_SUCCESS;
        if (!saved)
        {
            RegCloseKey(backup);
            RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
            return L"Echec de sauvegarde. L'entree originale n'a pas ete modifiee.";
        }
        const LSTATUS flushResult = RegFlushKey(backup);
        RegCloseKey(backup);
        if (flushResult != ERROR_SUCCESS)
        {
            RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
            return L"Impossible de confirmer l'ecriture de la sauvegarde. L'entree originale est conservee.";
        }

        HKEY original = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, match.subKey.c_str(), 0,
                KEY_SET_VALUE | match.view, &original) != ERROR_SUCCESS)
        {
            RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
            return L"Impossible d'ouvrir l'entree originale. Elle est conservee.";
        }
        // Evite de supprimer une valeur qui aurait change entre sa lecture et
        // la sauvegarde : on compare a nouveau type et contenu juste avant retrait.
        if (!IsSameRegistryValue(original, valueName, match.type, match.data))
        {
            RegCloseKey(original);
            RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
            return L"L'entree a change pendant l'operation. Aucune suppression effectuee.";
        }
        const LSTATUS deleted = RegDeleteValueW(original, valueName.c_str());
        RegCloseKey(original);
        if (deleted != ERROR_SUCCESS)
        {
            RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
            return L"Echec de desactivation. L'entree originale est conservee.";
        }
        return L"Entree desactivee pour le profil Windows actuel. Sauvegarde FixBot conservee pour restauration.";
    }

    std::wstring RestoreCurrentUserStartupEntry(const std::wstring& valueName)
    {
        if (valueName.empty())
            return L"Indique le nom exact de l'entree a restaurer.";
        const std::wstring backupPath = StartupBackupPath(valueName);
        HKEY backup = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, backupPath.c_str(), 0,
                KEY_QUERY_VALUE, &backup) != ERROR_SUCCESS)
            return L"Aucune sauvegarde FixBot trouvee pour ce nom.";

        std::wstring savedName, sourcePath;
        DWORD type = 0, dataBytes = 0, sourceView = 0, dataType = 0;
        const bool metadataOk =
            ReadRegistryString(backup, L"ValueName", savedName) &&
            ReadRegistryString(backup, L"SourceSubKey", sourcePath) &&
            ReadRegistryDword(backup, L"ValueType", type) &&
            ReadRegistryDword(backup, L"SourceView", sourceView) &&
            RegQueryValueExW(backup, L"ValueData", nullptr, &dataType,
                nullptr, &dataBytes) == ERROR_SUCCESS &&
            dataType == REG_BINARY &&
            savedName == valueName &&
            IsAllowedStartupKey(sourcePath) &&
            (sourceView == KEY_WOW64_32KEY || sourceView == KEY_WOW64_64KEY) &&
            (type == REG_SZ || type == REG_EXPAND_SZ) &&
            dataBytes >= sizeof(wchar_t) &&
            (dataBytes % sizeof(wchar_t)) == 0 &&
            dataBytes <= 1024 * 1024;
        if (!metadataOk)
        {
            RegCloseKey(backup);
            return L"Sauvegarde incomplete ou invalide. Elle est conservee.";
        }
        std::vector<BYTE> data(dataBytes);
        if (RegQueryValueExW(backup, L"ValueData", nullptr, nullptr,
                data.data(), &dataBytes) != ERROR_SUCCESS)
        {
            RegCloseKey(backup);
            return L"Impossible de lire la sauvegarde.";
        }
        RegCloseKey(backup);

        HKEY destination = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, sourcePath.c_str(), 0, nullptr,
                REG_OPTION_NON_VOLATILE, KEY_QUERY_VALUE | KEY_SET_VALUE | sourceView,
                nullptr, &destination, nullptr) != ERROR_SUCCESS)
            return L"Impossible d'ouvrir l'emplacement d'origine.";
        if (RegQueryValueExW(destination, savedName.c_str(), nullptr,
                nullptr, nullptr, nullptr) == ERROR_SUCCESS)
        {
            RegCloseKey(destination);
            return L"Une entree de ce nom existe deja. Elle n'a pas ete ecrasee; la sauvegarde est conservee.";
        }
        const LSTATUS restored = RegSetValueExW(destination, savedName.c_str(),
            0, type, data.data(), dataBytes);
        RegCloseKey(destination);
        if (restored != ERROR_SUCCESS)
            return L"Echec de restauration. La sauvegarde est conservee.";
        if (RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str()) != ERROR_SUCCESS)
            return L"Entree restauree, mais la sauvegarde FixBot n'a pas pu etre nettoyee.";
        return L"Entree restauree dans son emplacement de demarrage d'origine.";
    }

}
