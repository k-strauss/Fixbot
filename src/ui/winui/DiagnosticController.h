#pragma once

#include "../../core/DiagnosticReport.h"

#include <winrt/base.h>

#include <functional>
#include <memory>

namespace FixBot::UI
{
    // Pont entre l'interface WinUI et le service C++ de diagnostic.
    // Les rappels sont renvoyes sur le thread UI via DispatcherQueue.
    class DiagnosticController
    {
    public:
        using ProgressCallback = std::function<void(winrt::hstring const&)>;
        using CompletedCallback = std::function<void(FixBot::DiagnosticReport const&)>;

        DiagnosticController();
        ~DiagnosticController();

        DiagnosticController(DiagnosticController const&) = delete;
        DiagnosticController& operator=(DiagnosticController const&) = delete;

        // Retourne false si un diagnostic est deja en cours.
        bool Start(ProgressCallback progress, CompletedCallback completed);
        void Cancel();
        bool IsRunning() const;

    private:
        struct State;
        std::shared_ptr<State> m_state;
    };
}
