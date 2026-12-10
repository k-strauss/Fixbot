#pragma once

#include <winrt/base.h>

#include <functional>
#include <memory>

namespace FixBot::UI
{
    // Pont UI vers le service de diagnostic. La page WinUI pourra fournir
    // un rappel de progression sans dependre des controles XAML.
    class DiagnosticController
    {
    public:
        using ProgressCallback = std::function<void(winrt::hstring const&)>;

        DiagnosticController();
        ~DiagnosticController();

        DiagnosticController(DiagnosticController const&) = delete;
        DiagnosticController& operator=(DiagnosticController const&) = delete;

        void Start(ProgressCallback progress);
        void Cancel();
        bool IsRunning() const;

    private:
        struct State;
        std::shared_ptr<State> m_state;
    };
}
