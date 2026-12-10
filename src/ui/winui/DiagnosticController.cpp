#include "pch.h"
#include "DiagnosticController.h"

#include "../../core/DiagnosticService.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <utility>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace FixBot::UI
{
    namespace
    {
        winrt::hstring GetStageLabel(FixBot::DiagnosticStage stage)
        {
            using FixBot::DiagnosticStage;
            switch (stage)
            {
            case DiagnosticStage::Disk: return L"Analyse du disque...";
            case DiagnosticStage::Memory: return L"Analyse de la memoire...";
            case DiagnosticStage::Processes: return L"Analyse des processus...";
            case DiagnosticStage::Startup: return L"Analyse du demarrage...";
            case DiagnosticStage::Drivers: return L"Analyse des pilotes...";
            case DiagnosticStage::TemporaryFiles: return L"Analyse des fichiers temporaires...";
            case DiagnosticStage::Advice: return L"Preparation des conseils...";
            case DiagnosticStage::History: return L"Enregistrement de l'historique...";
            }
            return L"Diagnostic en cours...";
        }
    }

    struct DiagnosticController::State
    {
        std::atomic_bool cancellationRequested{ false };
        std::atomic_bool running{ false };
        std::mutex workerMutex;
        std::thread worker;
    };

    DiagnosticController::DiagnosticController()
        : m_state(std::make_shared<State>())
    {
    }

    DiagnosticController::~DiagnosticController()
    {
        Cancel();
        std::lock_guard<std::mutex> lock(m_state->workerMutex);
        if (m_state->worker.joinable())
        {
            m_state->worker.join();
        }
    }

    bool DiagnosticController::Start(
        ProgressCallback progress,
        CompletedCallback completed)
    {
        auto state = m_state;
        std::lock_guard<std::mutex> lock(state->workerMutex);
        if (state->running.load())
        {
            return false;
        }

        if (state->worker.joinable())
        {
            state->worker.join();
        }

        auto dispatcher =
            winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        if (!dispatcher)
        {
            throw winrt::hresult_error(E_FAIL, L"Dispatcher UI indisponible.");
        }

        state->cancellationRequested.store(false);
        state->running.store(true);

        try
        {
            state->worker = std::thread(
                [state, dispatcher, progress = std::move(progress),
                 completed = std::move(completed)]() mutable
                {
                    FixBot::DiagnosticReport report;
                    try
                    {
                        report = FixBot::RunDiagnostics(
                            state->cancellationRequested,
                            [dispatcher, progress](FixBot::DiagnosticStage stage)
                            {
                                if (progress)
                                {
                                    auto label = GetStageLabel(stage);
                                    dispatcher.TryEnqueue([progress, label]()
                                    {
                                        progress(label);
                                    });
                                }
                            });
                    }
                    catch (...)
                    {
                        report.cancelled = state->cancellationRequested.load();
                        report.advice = L"Une erreur inattendue a interrompu le diagnostic.";
                    }

                    state->running.store(false);
                    if (completed)
                    {
                        dispatcher.TryEnqueue([completed, report]()
                        {
                            completed(report);
                        });
                    }
                });
        }
        catch (...)
        {
            state->running.store(false);
            throw;
        }
        return true;
    }

    void DiagnosticController::Cancel()
    {
        m_state->cancellationRequested.store(true);
    }

    bool DiagnosticController::IsRunning() const
    {
        return m_state->running.load();
    }
}
