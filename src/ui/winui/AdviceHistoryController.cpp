#include "pch.h"
#include "AdviceHistoryController.h"

#include "../../core/DiagnosticService.h"
#include "../../modules/HistoryStore.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <utility>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace FixBot::UI
{
    struct AdviceHistoryController::State
    {
        std::atomic_bool running{ false };
        std::atomic_bool cancellationRequested{ false };
        std::mutex workerMutex;
        std::thread worker;
    };

    AdviceHistoryController::AdviceHistoryController()
        : m_state(std::make_shared<State>())
    {
    }

    AdviceHistoryController::~AdviceHistoryController()
    {
        m_state->cancellationRequested.store(true);
        std::lock_guard<std::mutex> lock(m_state->workerMutex);
        if (m_state->worker.joinable())
            m_state->worker.join();
    }

    bool AdviceHistoryController::LoadHistory(CompletedCallback completed)
    {
        return Start(false, std::move(completed));
    }

    bool AdviceHistoryController::RefreshAdvice(CompletedCallback completed)
    {
        return Start(true, std::move(completed));
    }

    bool AdviceHistoryController::Start(
        bool refreshAdvice, CompletedCallback completed)
    {
        auto state = m_state;
        std::lock_guard<std::mutex> lock(state->workerMutex);
        if (state->running.load())
            return false;

        if (state->worker.joinable())
            state->worker.join();

        auto dispatcher =
            winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        if (!dispatcher)
            throw winrt::hresult_error(E_FAIL, L"Dispatcher UI indisponible.");

        state->cancellationRequested.store(false);
        state->running.store(true);
        try
        {
            state->worker = std::thread(
                [state, dispatcher, refreshAdvice, completed = std::move(completed)]() mutable
                {
                    AdviceHistorySnapshot snapshot;
                    try
                    {
                        if (refreshAdvice)
                        {
                            const auto report = FixBot::RunDiagnostics(
                                state->cancellationRequested);
                            snapshot.advice = report.advice;
                            snapshot.adviceAvailable = !report.advice.empty();
                            snapshot.historySaved = report.historySaved;
                            snapshot.status = report.cancelled
                                ? L"Actualisation des conseils annulee."
                                : (report.error.empty()
                                    ? L"Conseils actualises a partir d'une nouvelle analyse locale."
                                    : report.error);
                        }
                        snapshot.history = FixBot::GetHistoryInformation(25);
                    }
                    catch (...)
                    {
                        snapshot.status =
                            L"Une erreur inattendue est survenue pendant le chargement.";
                    }

                    state->running.store(false);
                    if (completed)
                    {
                        dispatcher.TryEnqueue([completed, snapshot]()
                        {
                            completed(snapshot);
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

    bool AdviceHistoryController::IsRunning() const
    {
        return m_state->running.load();
    }
}
