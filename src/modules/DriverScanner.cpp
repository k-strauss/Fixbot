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
    std::wstring ReadDeviceProperty(
        HDEVINFO deviceSet,
        SP_DEVINFO_DATA& deviceInfo,
        DWORD property)
    {
        DWORD dataType = 0;
        DWORD requiredSize = 0;

        SetupDiGetDeviceRegistryPropertyW(
            deviceSet,
            &deviceInfo,
            property,
            &dataType,
            nullptr,
            0,
            &requiredSize);

        if (requiredSize == 0)
        {
            return L"";
        }

        std::vector<BYTE> buffer(requiredSize + sizeof(wchar_t));
        if (!SetupDiGetDeviceRegistryPropertyW(
                deviceSet,
                &deviceInfo,
                property,
                &dataType,
                buffer.data(),
                requiredSize,
                nullptr))
        {
            return L"";
        }

        if (dataType == REG_SZ || dataType == REG_EXPAND_SZ)
        {
            return std::wstring(
                reinterpret_cast<const wchar_t*>(buffer.data()));
        }

        return L"";
    }

    std::wstring ReadDriverRegistryString(HKEY key, const wchar_t* valueName)
    {
        DWORD type = 0;
        DWORD size = 0;

        if (RegQueryValueExW(
                key, valueName, nullptr, &type, nullptr, &size) != ERROR_SUCCESS ||
            (type != REG_SZ && type != REG_EXPAND_SZ) ||
            size < sizeof(wchar_t))
        {
            return L"";
        }

        std::vector<wchar_t> buffer(
            static_cast<std::size_t>(size / sizeof(wchar_t)) + 1, L'\0');

        if (RegQueryValueExW(
                key,
                valueName,
                nullptr,
                &type,
                reinterpret_cast<BYTE*>(buffer.data()),
                &size) != ERROR_SUCCESS)
        {
            return L"";
        }

        return std::wstring(buffer.data());
    }

    struct DriverEntry
    {
        std::wstring description;
        std::wstring deviceClass;
        std::wstring manufacturer;
        std::wstring provider;
        std::wstring version;
        bool isDisplay = false;
    };

    DriverEntry ReadDriverEntry(
        HDEVINFO deviceSet,
        SP_DEVINFO_DATA& deviceInfo)
    {
        DriverEntry entry;
        entry.description = ReadDeviceProperty(
            deviceSet, deviceInfo, SPDRP_DEVICEDESC);
        entry.deviceClass = ReadDeviceProperty(
            deviceSet, deviceInfo, SPDRP_CLASS);
        entry.manufacturer = ReadDeviceProperty(
            deviceSet, deviceInfo, SPDRP_MFG);

        entry.isDisplay = entry.deviceClass == L"Display";

        HKEY driverKey = SetupDiOpenDevRegKey(
            deviceSet,
            &deviceInfo,
            DICS_FLAG_GLOBAL,
            0,
            DIREG_DRV,
            KEY_QUERY_VALUE);

        if (driverKey != INVALID_HANDLE_VALUE)
        {
            entry.provider = ReadDriverRegistryString(
                driverKey, L"ProviderName");
            entry.version = ReadDriverRegistryString(
                driverKey, L"DriverVersion");
            RegCloseKey(driverKey);
        }

        if (entry.description.empty())
        {
            entry.description = L"Peripherique sans nom descriptif";
        }

        if (entry.deviceClass.empty())
        {
            entry.deviceClass = L"Classe inconnue";
        }

        if (entry.manufacturer.empty())
        {
            entry.manufacturer = L"Fabricant non indique";
        }

        if (entry.provider.empty())
        {
            entry.provider = L"Non disponible";
        }

        if (entry.version.empty())
        {
            entry.version = L"Non disponible";
        }

        return entry;
    }
}

namespace FixBot
{
    std::wstring GetDriverInformation()
    {
        HDEVINFO deviceSet = SetupDiGetClassDevsW(
            nullptr,
            nullptr,
            nullptr,
            DIGCF_ALLCLASSES | DIGCF_PRESENT);

        if (deviceSet == INVALID_HANDLE_VALUE)
        {
            return L"Impossible d'interroger la liste des peripheriques Windows.";
        }

        std::vector<DriverEntry> entries;
        DWORD index = 0;

        for (;; ++index)
        {
            SP_DEVINFO_DATA deviceInfo = {};
            deviceInfo.cbSize = sizeof(deviceInfo);

            if (!SetupDiEnumDeviceInfo(deviceSet, index, &deviceInfo))
            {
                if (GetLastError() == ERROR_NO_MORE_ITEMS)
                {
                    break;
                }
                continue;
            }

            entries.push_back(ReadDriverEntry(deviceSet, deviceInfo));
        }

        SetupDiDestroyDeviceInfoList(deviceSet);

        std::stable_sort(
            entries.begin(),
            entries.end(),
            [](const DriverEntry& left, const DriverEntry& right)
            {
                if (left.isDisplay != right.isDisplay)
                {
                    return left.isDisplay;
                }
                return left.description < right.description;
            });

        std::wostringstream output;
        const std::size_t displayCount = static_cast<std::size_t>(
            std::count_if(
                entries.begin(),
                entries.end(),
                [](const DriverEntry& entry) { return entry.isDisplay; }));

        output << L"INVENTAIRE DES PILOTES WINDOWS\n\n"
               << L"Peripheriques presents : " << entries.size() << L"\n"
               << L"Cartes graphiques detectees : " << displayCount << L"\n"
               << L"Les cartes graphiques sont affichees en premier.\n"
               << L"Aucun pilote n'a ete modifie.\n\n";

        if (entries.empty())
        {
            output << L"Aucun peripherique present n'a ete trouve.";
            return output.str();
        }

        constexpr std::size_t maxDisplayed = 35;
        const std::size_t displayed = (std::min)(entries.size(), maxDisplayed);

        for (std::size_t i = 0; i < displayed; ++i)
        {
            const DriverEntry& entry = entries[i];

            output << (entry.isDisplay ? L"[CARTE GRAPHIQUE] " : L"[PERIPHERIQUE] ")
                   << entry.description << L"\n"
                   << L"  Classe : " << entry.deviceClass << L"\n"
                   << L"  Fabricant : " << entry.manufacturer << L"\n"
                   << L"  Fournisseur du pilote : " << entry.provider << L"\n"
                   << L"  Version du pilote : " << entry.version << L"\n\n";
        }

        if (entries.size() > displayed)
        {
            output << L"Affichage limite aux " << displayed
                   << L" premiers peripheriques sur " << entries.size()
                   << L".\n";
        }

        output << L"Note : cet inventaire ne certifie pas qu'un pilote est "
               << L"a jour ou optimal. Compare les versions avec le fabricant "
               << L'avant toute mise a jour.";
        return output.str();
    }
}
