#include "RamScanner.h"

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <vector>

namespace FixBot
{
    namespace
    {
        struct ProcessMemoryInfo
        {
            std::wstring name;
            DWORD processId = 0;
            SIZE_T workingSetBytes = 0;
        };

        std::wstring FormatGB(unsigned long long bytes)
        {
            const double gigabytes =
                static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);

            std::wostringstream stream;
            stream << std::fixed << std::setprecision(2)
                   << gigabytes << L" Go";

            return stream.str();
        }

        std::wstring FormatMemorySize(SIZE_T bytes)
        {
            const double megabytes =
                static_cast<double>(bytes) / (1024.0 * 1024.0);

            std::wostringstream stream;

            if (megabytes >= 1024.0)
            {
                stream << std::fixed << std::setprecision(2)
                       << (megabytes / 1024.0) << L" Go";
            }
            else
            {
                stream << std::fixed << std::setprecision(0)
                       << megabytes << L" Mo";
            }

            return stream.str();
        }
    }

    std::wstring GetRamInformation()
    {
        MEMORYSTATUSEX memory = {};
        memory.dwLength = sizeof(memory);

        if (!GlobalMemoryStatusEx(&memory))
        {
            return L"Impossible de lire les informations de la RAM.";
        }

        const unsigned long long total = memory.ullTotalPhys;
        const unsigned long long available = memory.ullAvailPhys;
        const unsigned long long used = total - available;

        std::wostringstream result;
        result << L"Memoire RAM totale : " << FormatGB(total) << L"\n"
               << L"RAM utilisee : " << FormatGB(used) << L"\n"
               << L"RAM disponible : " << FormatGB(available) << L"\n"
               << L"Occupation : " << memory.dwMemoryLoad << L" %\n\n";

        if (memory.dwMemoryLoad >= 90)
        {
            result << L"Attention : ta RAM est presque pleine !";
        }
        else if (memory.dwMemoryLoad >= 75)
        {
            result << L"Ta RAM est assez utilisee.";
        }
        else
        {
            result << L"Ta memoire RAM semble correcte.";
        }

        return result.str();
    }

    std::wstring GetTopMemoryProcesses(std::size_t maxProcesses)
    {
        if (maxProcesses == 0)
        {
            return L"Aucun programme a afficher.";
        }

        HANDLE snapshot = CreateToolhelp32Snapshot(
            TH32CS_SNAPPROCESS,
            0
        );

        if (snapshot == INVALID_HANDLE_VALUE)
        {
            return L"Impossible de lire la liste des programmes.";
        }

        std::vector<ProcessMemoryInfo> processes;
        std::size_t inaccessibleCount = 0;

        PROCESSENTRY32W entry = {};
        entry.dwSize = sizeof(entry);

        if (!Process32FirstW(snapshot, &entry))
        {
            CloseHandle(snapshot);
            return L"Impossible de parcourir la liste des programmes.";
        }

        do
        {
            // Le processus systeme avec l'identifiant 0 n'est pas un programme
            // utilisateur a presenter dans ce classement.
            if (entry.th32ProcessID == 0)
            {
                continue;
            }

            HANDLE process = OpenProcess(
                PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                FALSE,
                entry.th32ProcessID
            );

            if (process == nullptr)
            {
                ++inaccessibleCount;
                continue;
            }

            PROCESS_MEMORY_COUNTERS_EX counters = {};
            counters.cb = sizeof(counters);

            const BOOL readSucceeded = GetProcessMemoryInfo(
                process,
                reinterpret_cast<PPROCESS_MEMORY_COUNTERS>(&counters),
                sizeof(counters)
            );

            CloseHandle(process);

            if (!readSucceeded)
            {
                ++inaccessibleCount;
                continue;
            }

            ProcessMemoryInfo info;
            info.name = entry.szExeFile;
            info.processId = entry.th32ProcessID;
            info.workingSetBytes = counters.WorkingSetSize;

            processes.push_back(info);

        } while (Process32NextW(snapshot, &entry));

        CloseHandle(snapshot);

        if (processes.empty())
        {
            return L"Aucune consommation de programme n'a pu etre lue.";
        }

        std::sort(
            processes.begin(),
            processes.end(),
            [](const ProcessMemoryInfo& left,
               const ProcessMemoryInfo& right)
            {
                return left.workingSetBytes > right.workingSetBytes;
            }
        );

        std::wostringstream result;
        result << L"Programmes qui utilisent le plus de RAM :\n\n";

        const std::size_t displayedCount =
            (std::min)(maxProcesses, processes.size());

        for (std::size_t index = 0; index < displayedCount; ++index)
        {
            const ProcessMemoryInfo& process = processes[index];

            result << (index + 1) << L". "
                   << process.name
                   << L"  -  " << FormatMemorySize(process.workingSetBytes)
                   << L"  (PID " << process.processId << L")\n";
        }

        if (processes.size() > displayedCount)
        {
            result << L"\n"
                   << (processes.size() - displayedCount)
                   << L" autres processus ont ete mesures.";
        }

        if (inaccessibleCount > 0)
        {
            result << L"\n\n"
                   << inaccessibleCount
                   << L" processus proteges ou inaccessibles n'ont pas pu "
                   << L"etre mesures.";
        }

        result << L"\n\n"
               << L"Note : la memoire affichee est la memoire residente "
               << L"du programme. Les valeurs ne s'additionnent pas "
               << L"forcement a la RAM totale.";

        return result.str();
    }
}
