#pragma once

#include <atomic>
#include <functional>
#include <string>
#include "DiagnosticReport.h"

namespace FixBot
{
    enum class DiagnosticStage
    {
        Disk,
        Memory,
        Processes,
        Startup,
        Drivers,
        TemporaryFiles,
        Advice,
        History
    };

    using DiagnosticProgress = std::function<void(DiagnosticStage)>;

    // Les scanners historiques ne sont pas interruptibles pendant leur appel.
    // L'annulation est prise en compte entre deux etapes.
    DiagnosticReport RunDiagnostics(
        const std::atomic_bool& cancellationRequested,
        const DiagnosticProgress& progress = {});
}
