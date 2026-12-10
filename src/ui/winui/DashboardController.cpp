#include "pch.h"
#include "DashboardController.h"

#include "../../core/DashboardSnapshot.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <utility>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace FixBot::UI
{
    struct DashboardController::State
    {
        std::atomic_bool running{ false };
        std::mutex workerMutex;
        std::thread worker;
    };

    DashboardController::DashboardController()
        : m_state(std::make_shared<State>())
    {
    }

    DashboardController::~DashboardController()
    {
        std::lock_guard<std::mutex> lock(m_state->workerMutex);
        if (m_state->worker.joinable())
        {
            m_state->worker.join();
        }
    }

    bool DashboardController::Refresh(CompletedCallback completed)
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

        state->running.store(true);
        try
        {
            state->worker = std::thread(
                [state, dispatcher, completed = std::move(completed)]() mutable
                {
                    FixBot::DashboardSnapshot snapshot;
                    try
                    {
                        snapshot = FixBot::GetDashboardSnapshot();
                    }
                    catch (...)
                    {
                        snapshot.warning =
                            L"Une erreur inattendue a empeche l'actualisation.";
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

    bool DashboardController::IsRunning() const
    {
        return m_state->running.load();
    }
}
