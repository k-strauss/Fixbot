#include "DiagnosticService.h"

#include "../modules/AdviceEngine.h"
#include "../modules/DriverScanner.h"
#include "../modules/HistoryStore.h"
#include "../modules/RamScanner.h"
#include "../modules/StartupScanner.h"
#include "../modules/TempScanner.h"
#include "SystemInfo.h"

namespace FixBot
{
    std::wstring DiagnosticReport::ToDisplayText() const
    {
        return L"===== DISQUE =====\r\n" + disk +
            L"\r\n\r\n===== MEMOIRE RAM =====\r\n" + ram +
            L"\r\n\r\n===== PROCESSUS LES PLUS GOURMANDS =====\r\n" + processes +
            L"\r\n\r\n===== PROGRAMMES AU DEMARRAGE =====\r\n" + startup +
            L"\r\n\r\n===== PERIPHERIQUES ET PILOTES =====\r\n" + drivers +
            L"\r\n\r\n===== FICHIERS TEMPORAIRES =====\r\n" + temporaryFiles;
    }

    DiagnosticReport RunDiagnostics()
    {
        DiagnosticReport report;
        const SystemInfoResult disk = GetDiskInformation();
        report.disk = disk.report;
        report.ram = GetRamInformation();
        report.processes = GetTopMemoryProcesses(8);
        report.startup = GetStartupPrograms();
        report.drivers = GetDriverInformation();
        report.temporaryFiles = GetTemporaryFilesInformation();

        report.advice = GetLocalAdvice(
            report.disk,
            report.ram,
            report.processes,
            report.startup,
            report.drivers,
            report.temporaryFiles);

        const std::wstring summary =
            report.ToDisplayText() +
            L"\r\n\r\n===== CONSEILS =====\r\n" + report.advice;

        report.historySaved = SaveHistoryEntry(L"Analyse", summary);
        return report;
    }
}
