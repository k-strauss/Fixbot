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
        std::wstring text =
            L"===== DISQUE =====\r\n" + disk;
        if (!diskWarning.empty())
        {
            text += L"\r\n\r\n===== AVERTISSEMENT DISQUE =====\r\n";
            text += diskWarning;
        }

        text +=
            L"\r\n\r\n===== MEMOIRE RAM =====\r\n" + ram +
            L"\r\n\r\n===== PROCESSUS LES PLUS GOURMANDS =====\r\n" + processes +
            L"\r\n\r\n===== PROGRAMMES AU DEMARRAGE =====\r\n" + startup +
            L"\r\n\r\n===== PERIPHERIQUES ET PILOTES =====\r\n" + drivers +
            L"\r\n\r\n===== FICHIERS TEMPORAIRES =====\r\n" + temporaryFiles;
        return text;
    }

    DiagnosticReport RunDiagnostics(
        const std::atomic_bool& cancellationRequested,
        const DiagnosticProgress& progress)
    {
        DiagnosticReport report;
        const auto cancelled = [&]()
        {
            report.cancelled = cancellationRequested.load();
            return report.cancelled;
        };
        const auto notify = [&](DiagnosticStage stage)
        {
            if (progress)
                progress(stage);
        };

        notify(DiagnosticStage::Disk);
        if (cancelled()) return report;
        const auto disk = GetDiskInformation();
        report.disk = disk.report;
        if (!disk.operation.Succeeded())
        {
            report.diskWarning = disk.operation.message;
        }

        notify(DiagnosticStage::Memory);
        if (cancelled()) return report;
        report.ram = GetRamInformation();

        notify(DiagnosticStage::Processes);
        if (cancelled()) return report;
        report.processes = GetTopMemoryProcesses(8);

        notify(DiagnosticStage::Startup);
        if (cancelled()) return report;
        report.startup = GetStartupPrograms();

        notify(DiagnosticStage::Drivers);
        if (cancelled()) return report;
        report.drivers = GetDriverInformation();

        notify(DiagnosticStage::TemporaryFiles);
        if (cancelled()) return report;
        report.temporaryFiles = GetTemporaryFilesInformation();

        notify(DiagnosticStage::Advice);
        if (cancelled()) return report;
        report.advice = GetLocalAdvice(
            report.disk, report.ram, report.processes,
            report.startup, report.drivers, report.temporaryFiles);

        notify(DiagnosticStage::History);
        if (cancelled()) return report;
        const std::wstring summary =
            report.ToDisplayText() +
            L"\r\n\r\n===== CONSEILS =====\r\n" + report.advice;
        report.historySaved = SaveHistoryEntry(L"Analyse", summary);
        return report;
    }
}
