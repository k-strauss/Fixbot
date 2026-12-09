#include "DriverScanner.h"

#include <windows.h>
#include <setupapi.h>

#include <algorithm>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr DWORD kMaxPropertyBytes = 1024 * 1024;

    std::wstring ReadDeviceProperty(HDEVINFO deviceSet, SP_DEVINFO_DATA& deviceInfo, DWORD property)
    {
        DWORD dataType = 0, requiredSize = 0;
        SetupDiGetDeviceRegistryPropertyW(deviceSet, &deviceInfo, property,
            &dataType, nullptr, 0, &requiredSize);

        if (requiredSize < sizeof(wchar_t) || requiredSize > kMaxPropertyBytes ||
            (requiredSize % sizeof(wchar_t)) != 0 ||
            (dataType != REG_SZ && dataType != REG_EXPAND_SZ))
            return L"";

        std::vector<wchar_t> buffer(requiredSize / sizeof(wchar_t) + 1, L'\0');
        DWORD actualSize = requiredSize;
        if (!SetupDiGetDeviceRegistryPropertyW(deviceSet, &deviceInfo, property,
                &dataType, reinterpret_cast<BYTE*>(buffer.data()), requiredSize, &actualSize) ||
            actualSize < sizeof(wchar_t) || actualSize > requiredSize ||
            (actualSize % sizeof(wchar_t)) != 0)
            return L"";

        const std::size_t count = actualSize / sizeof(wchar_t);
        std::size_t end = 0;
        while (end < count && buffer[end] != L'\0') ++end;
        if (end == count) return L"";
        return std::wstring(buffer.data(), end);
    }

    std::wstring ReadDriverRegistryString(HKEY key, const wchar_t* valueName)
    {
        DWORD type = 0, size = 0;
        if (RegQueryValueExW(key, valueName, nullptr, &type, nullptr, &size) != ERROR_SUCCESS ||
            (type != REG_SZ && type != REG_EXPAND_SZ) ||
            size < sizeof(wchar_t) || size > kMaxPropertyBytes ||
            (size % sizeof(wchar_t)) != 0)
            return L"";

        std::vector<wchar_t> buffer(size / sizeof(wchar_t) + 1, L'\0');
        DWORD actualSize = size;
        if (RegQueryValueExW(key, valueName, nullptr, &type,
                reinterpret_cast<BYTE*>(buffer.data()), &actualSize) != ERROR_SUCCESS ||
            (type != REG_SZ && type != REG_EXPAND_SZ) ||
            actualSize < sizeof(wchar_t) || actualSize > size ||
            (actualSize % sizeof(wchar_t)) != 0)
            return L"";

        const std::size_t count = actualSize / sizeof(wchar_t);
        std::size_t end = 0;
        while (end < count && buffer[end] != L'\0') ++end;
        if (end == count) return L"";
        return std::wstring(buffer.data(), end);
    }

    struct DriverEntry
    {
        std::wstring description, deviceClass, manufacturer, provider, version;
        bool isDisplay = false;
    };

    DriverEntry ReadDriverEntry(HDEVINFO deviceSet, SP_DEVINFO_DATA& deviceInfo)
    {
        DriverEntry entry;
        entry.description = ReadDeviceProperty(deviceSet, deviceInfo, SPDRP_DEVICEDESC);
        entry.deviceClass = ReadDeviceProperty(deviceSet, deviceInfo, SPDRP_CLASS);
        entry.manufacturer = ReadDeviceProperty(deviceSet, deviceInfo, SPDRP_MFG);
        entry.isDisplay = entry.deviceClass == L"Display";

        HKEY driverKey = SetupDiOpenDevRegKey(deviceSet, &deviceInfo,
            DICS_FLAG_GLOBAL, 0, DIREG_DRV, KEY_QUERY_VALUE);
        if (driverKey != INVALID_HANDLE_VALUE)
        {
            entry.provider = ReadDriverRegistryString(driverKey, L"ProviderName");
            entry.version = ReadDriverRegistryString(driverKey, L"DriverVersion");
            RegCloseKey(driverKey);
        }

        if (entry.description.empty()) entry.description = L"Peripherique sans nom descriptif";
        if (entry.deviceClass.empty()) entry.deviceClass = L"Classe inconnue";
        if (entry.manufacturer.empty()) entry.manufacturer = L"Fabricant non indique";
        if (entry.provider.empty()) entry.provider = L"Non disponible";
        if (entry.version.empty()) entry.version = L"Non disponible";
        return entry;
    }
}

namespace FixBot
{
    std::wstring GetDriverInformation()
    {
        HDEVINFO deviceSet = SetupDiGetClassDevsW(nullptr, nullptr, nullptr,
            DIGCF_ALLCLASSES | DIGCF_PRESENT);
        if (deviceSet == INVALID_HANDLE_VALUE)
            return L"Impossible d'interroger la liste des peripheriques Windows.";

        std::vector<DriverEntry> entries;
        DWORD index = 0;
        for (;; ++index)
        {
            SP_DEVINFO_DATA deviceInfo = {};
            deviceInfo.cbSize = sizeof(deviceInfo);
            if (!SetupDiEnumDeviceInfo(deviceSet, index, &deviceInfo))
            {
                if (GetLastError() == ERROR_NO_MORE_ITEMS) break;
                continue;
            }
            entries.push_back(ReadDriverEntry(deviceSet, deviceInfo));
        }
        SetupDiDestroyDeviceInfoList(deviceSet);

        std::stable_sort(entries.begin(), entries.end(),
            [](const DriverEntry& left, const DriverEntry& right)
            {
                if (left.isDisplay != right.isDisplay) return left.isDisplay;
                return left.description < right.description;
            });

        const std::size_t displayCount = static_cast<std::size_t>(std::count_if(
            entries.begin(), entries.end(),
            [](const DriverEntry& entry) { return entry.isDisplay; }));
        std::wostringstream output;
        output << L"INVENTAIRE DES PILOTES WINDOWS\n\n"
               << L"Peripheriques presents : " << entries.size() << L"\n"
               << L"Cartes graphiques detectees : " << displayCount << L"\n"
               << L"Les cartes graphiques sont affichees en premier.\n"
               << L"Aucun pilote n'a ete modifie.\n\n";
        if (entries.empty())
            return output.str() + L"Aucun peripherique present n'a ete trouve.";

        constexpr std::size_t maxDisplayed = 35;
        const std::size_t displayed = (std::min)(entries.size(), maxDisplayed);
        for (std::size_t i = 0; i < displayed; ++i)
        {
            const DriverEntry& entry = entries[i];
            output << (entry.isDisplay ? L"[CARTE GRAPHIQUE] " : L"[PERIPHERIQUE] ")
                   << entry.description << L"\n  Classe : " << entry.deviceClass
                   << L"\n  Fabricant : " << entry.manufacturer
                   << L"\n  Fournisseur du pilote : " << entry.provider
                   << L"\n  Version du pilote : " << entry.version << L"\n\n";
        }
        if (entries.size() > displayed)
            output << L"Affichage limite aux " << displayed << L" premiers peripheriques sur "
                   << entries.size() << L".\n";
        output << L"Note : cet inventaire ne certifie pas qu'un pilote est a jour ou optimal. "
               << L"Compare les versions avec le fabricant avant toute mise a jour.";
        return output.str();
    }
}
