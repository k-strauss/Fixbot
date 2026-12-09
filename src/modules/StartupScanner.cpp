#include "StartupScanner.h"

#include <windows.h>

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>
#include <utility>

namespace
{
    constexpr DWORD kMaxRegistryStringBytes = 1024 * 1024;

    struct StartupEntry
    {
        std::wstring name;
        std::wstring command;
        std::wstring location;
    };

    std::wstring ExpandCommand(const std::wstring& value, DWORD type)
    {
        if (type != REG_EXPAND_SZ)
            return value;

        const DWORD required = ExpandEnvironmentStringsW(value.c_str(), nullptr, 0);
        if (required == 0 || required > kMaxRegistryStringBytes / sizeof(wchar_t))
            return value;

        std::vector<wchar_t> buffer(required, L'\0');
        const DWORD written = ExpandEnvironmentStringsW(
            value.c_str(), buffer.data(), required);
        if (written == 0 || written > required)
            return value;

        return std::wstring(buffer.data());
    }

    void ReadRunKey(
        HKEY root,
        const wchar_t* rootName,
        const wchar_t* subKey,
        const wchar_t* viewName,
        REGSAM viewFlag,
        std::vector<StartupEntry>& entries)
    {
        HKEY key = nullptr;
        if (RegOpenKeyExW(root, subKey, 0, KEY_QUERY_VALUE | viewFlag, &key) != ERROR_SUCCESS)
            return;

        DWORD valueCount = 0, maxNameLength = 0, maxDataLength = 0;
        if (RegQueryInfoKeyW(key, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                &valueCount, &maxNameLength, &maxDataLength, nullptr, nullptr) != ERROR_SUCCESS)
        {
            RegCloseKey(key);
            return;
        }

        // Refuse les valeurs anormalement grandes avant toute allocation.
        if (maxNameLength > 32767 || maxDataLength > kMaxRegistryStringBytes)
        {
            RegCloseKey(key);
            return;
        }

        std::vector<wchar_t> nameBuffer(static_cast<std::size_t>(maxNameLength) + 2, L'\0');
        std::vector<BYTE> dataBuffer(static_cast<std::size_t>(maxDataLength) + sizeof(wchar_t), 0);

        for (DWORD index = 0; index < valueCount; ++index)
        {
            DWORD nameLength = static_cast<DWORD>(nameBuffer.size() - 1);
            DWORD dataLength = static_cast<DWORD>(dataBuffer.size() - sizeof(wchar_t));
            DWORD type = 0;
            const LSTATUS result = RegEnumValueW(key, index, nameBuffer.data(),
                &nameLength, nullptr, &type, dataBuffer.data(), &dataLength);

            if (result != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) ||
                dataLength < sizeof(wchar_t) || dataLength > kMaxRegistryStringBytes ||
                (dataLength % sizeof(wchar_t)) != 0)
                continue;

            // Une valeur REG_SZ doit contenir un terminateur dans les octets retournes.
            const std::size_t charCount = dataLength / sizeof(wchar_t);
            const wchar_t* rawCommand = reinterpret_cast<const wchar_t*>(dataBuffer.data());
            std::size_t terminator = 0;
            while (terminator < charCount && rawCommand[terminator] != L'\0')
                ++terminator;
            if (terminator == charCount || terminator == 0)
                continue;

            StartupEntry entry;
            entry.name.assign(nameBuffer.data(), nameLength);
            entry.command.assign(rawCommand, terminator);
            entry.command = ExpandCommand(entry.command, type);

            std::wostringstream source;
            source << rootName << L"\\" << subKey << L" (" << viewName << L")";
            entry.location = source.str();
            entries.push_back(std::move(entry));
        }

        RegCloseKey(key);
    }
}

namespace FixBot
{
    std::wstring GetStartupPrograms()
    {
        std::vector<StartupEntry> entries;
        const REGSAM views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
        const wchar_t* viewNames[] = { L"vue 64 bits", L"vue 32 bits" };

        struct RegistryRoot { HKEY handle; const wchar_t* name; };
        const RegistryRoot roots[] = {
            { HKEY_CURRENT_USER, L"Utilisateur actuel" },
            { HKEY_LOCAL_MACHINE, L"Tous les utilisateurs" }
        };
        const wchar_t* runKeys[] = {
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
            L"Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"
        };

        for (const RegistryRoot& root : roots)
            for (std::size_t view = 0; view < 2; ++view)
                for (const wchar_t* key : runKeys)
                    ReadRunKey(root.handle, root.name, key, viewNames[view], views[view], entries);

        std::sort(entries.begin(), entries.end(),
            [](const StartupEntry& left, const StartupEntry& right)
            {
                if (left.name != right.name) return left.name < right.name;
                return left.location < right.location;
            });

        std::wostringstream output;
        output << L"PROGRAMMES CONFIGURES AU DEMARRAGE\n\n"
               << L"Entrees trouvees : " << entries.size() << L"\n"
               << L"Sources : Run et RunOnce du Registre Windows.\n"
               << L"Aucune entree n'a ete modifiee.\n\n";
        if (entries.empty())
            return output.str() + L"Aucune entree accessible trouvee dans ces emplacements.";

        for (const StartupEntry& entry : entries)
            output << L"- " << entry.name << L"\n  Commande : " << entry.command
                   << L"\n  Emplacement : " << entry.location << L"\n\n";

        output << L"Remarque : une entree de demarrage n'est pas forcement inutile. "
               << L"Verifie son editeur et son role avant toute desactivation.";
        return output.str();
    }
}
