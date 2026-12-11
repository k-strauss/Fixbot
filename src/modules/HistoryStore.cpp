#include "HistoryStore.h"

#include <windows.h>

#include <algorithm>
#include <cwchar>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr LONGLONG kMaxHistoryBytes = 8LL * 1024LL * 1024LL;

    bool IsSafeRegularFile(HANDLE file)
    {
        BY_HANDLE_FILE_INFORMATION info = {};
        if (!GetFileInformationByHandle(file, &info))
            return false;
        return (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == 0;
    }

    std::wstring GetHistoryFilePath()
    {
        wchar_t localAppData[MAX_PATH] = {};
        const DWORD length = GetEnvironmentVariableW(
            L"LOCALAPPDATA", localAppData, MAX_PATH);

        if (length == 0 || length >= MAX_PATH)
            return L"";

        std::wstring directory(localAppData, length);
        directory += L"\\FixBot";

        if (!CreateDirectoryW(directory.c_str(), nullptr))
        {
            const DWORD error = GetLastError();
            if (error != ERROR_ALREADY_EXISTS)
                return L"";
        }

        const DWORD attributes = GetFileAttributesW(directory.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES ||
            (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
            (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            return L"";

        return directory + L"\\history.log";
    }

    std::wstring CleanField(const std::wstring& value, std::size_t limit)
    {
        std::wstring cleaned;
        cleaned.reserve((std::min)(value.size(), limit));

        for (wchar_t character : value)
        {
            if (cleaned.size() >= limit)
                break;

            if (character == L'\r' || character == L'\n' ||
                character == L'\t' || character == L'|')
                cleaned.push_back(L' ');
            else if (character >= 0x20 || character == L'\t')
                cleaned.push_back(character);
        }
        return cleaned;
    }

    std::wstring MakeTimestamp()
    {
        SYSTEMTIME now = {};
        GetLocalTime(&now);

        wchar_t buffer[32] = {};
        if (swprintf_s(
                buffer, _countof(buffer),
                L"%04u-%02u-%02u %02u:%02u:%02u",
                now.wYear, now.wMonth, now.wDay,
                now.wHour, now.wMinute, now.wSecond) <= 0)
            return L"Date inconnue";

        return buffer;
    }

    bool WriteAll(HANDLE file, const void* data, DWORD size)
    {
        const BYTE* current = static_cast<const BYTE*>(data);
        DWORD remaining = size;

        while (remaining > 0)
        {
            DWORD written = 0;
            if (!WriteFile(file, current, remaining, &written, nullptr) ||
                written == 0)
                return false;

            current += written;
            remaining -= written;
        }
        return true;
    }
}

namespace FixBot
{
    bool SaveHistoryEntry(
        const std::wstring& category,
        const std::wstring& summary)
    {
        const std::wstring path = GetHistoryFilePath();
        if (path.empty())
            return false;

        HANDLE file = CreateFileW(
            path.c_str(),
            FILE_APPEND_DATA | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ,
            nullptr,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
            nullptr);

        if (file == INVALID_HANDLE_VALUE)
            return false;

        LARGE_INTEGER size = {};
        const bool safeFile = IsSafeRegularFile(file);
        const bool gotSize = GetFileSizeEx(file, &size) != FALSE;
        bool success = safeFile && gotSize && size.QuadPart >= 0 && size.QuadPart <= kMaxHistoryBytes;

        LONGLONG effectiveSize = size.QuadPart;
        if (success && size.QuadPart == 0)
        {
            const wchar_t bom = static_cast<wchar_t>(0xFEFF);
            success = WriteAll(file, &bom, sizeof(bom));
            if (success)
                effectiveSize = sizeof(bom);
        }

        std::wstring line =
            MakeTimestamp() + L" | " +
            CleanField(category, 80) + L" | " +
            CleanField(summary, 12000) + L"\r\n";

        if (success)
        {
            const unsigned long long byteCount =
                static_cast<unsigned long long>(line.size()) * sizeof(wchar_t);
            success = byteCount <= static_cast<unsigned long long>(kMaxHistoryBytes - effectiveSize);
            if (success)
                success = WriteAll(file, line.data(), static_cast<DWORD>(byteCount));
        }

        if (success)
            success = FlushFileBuffers(file) != FALSE;

        CloseHandle(file);
        return success;
    }

    std::wstring GetHistoryInformation(std::size_t maxEntries)
    {
        if (maxEntries == 0)
            return L"Aucun evenement demande.";

        const std::wstring path = GetHistoryFilePath();
        if (path.empty())
            return L"Le dossier d'historique local est indisponible.";

        HANDLE file = CreateFileW(
            path.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
            nullptr);

        if (file == INVALID_HANDLE_VALUE)
        {
            if (GetLastError() == ERROR_FILE_NOT_FOUND)
                return L"Aucun historique pour le moment. Lance une analyse ou une action pour creer le journal.";
            return L"Impossible de lire l'historique local.";
        }

        LARGE_INTEGER size = {};
        if (!IsSafeRegularFile(file) || !GetFileSizeEx(file, &size) || size.QuadPart <= 0 ||
            size.QuadPart > kMaxHistoryBytes ||
            (size.QuadPart % sizeof(wchar_t)) != 0)
        {
            CloseHandle(file);
            return L"Le fichier d'historique est vide, trop volumineux ou invalide.";
        }

        std::vector<wchar_t> buffer(
            static_cast<std::size_t>(size.QuadPart / sizeof(wchar_t)));
        DWORD bytesRead = 0;
        const BOOL readOk = ReadFile(
            file, buffer.data(), static_cast<DWORD>(size.QuadPart),
            &bytesRead, nullptr);
        CloseHandle(file);

        if (!readOk || bytesRead != static_cast<DWORD>(size.QuadPart))
            return L"Impossible de lire le contenu de l'historique.";

        std::wstring content(
            buffer.data(), bytesRead / sizeof(wchar_t));
        if (!content.empty() && content[0] == static_cast<wchar_t>(0xFEFF))
            content.erase(0, 1);

        std::vector<std::wstring> lines;
        std::size_t start = 0;
        while (start < content.size())
        {
            const std::size_t end = content.find(L'\n', start);
            const std::size_t stop =
                end == std::wstring::npos ? content.size() : end;
            std::wstring line = content.substr(start, stop - start);
            if (!line.empty() && line.back() == L'\r')
                line.pop_back();
            if (!line.empty())
                lines.push_back(std::move(line));
            if (end == std::wstring::npos)
                break;
            start = end + 1;
        }

        if (lines.empty())
            return L"L'historique local ne contient aucun evenement.";

        const std::size_t first =
            lines.size() > maxEntries ? lines.size() - maxEntries : 0;

        std::wstring output =
            L"HISTORIQUE LOCAL (les evenements les plus recents en bas)\r\n\r\n";
        for (std::size_t index = first; index < lines.size(); ++index)
        {
            output += lines[index];
            output += L"\r\n";
        }

        output += L"\r\nFichier local : ";
        output += path;
        output += L"\r\nAucune donnee n'est envoyee sur Internet.";
        return output;
    }
}
