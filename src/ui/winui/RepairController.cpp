#include "pch.h"
#include "RepairController.h"

#include "../../modules/Repair.h"
#include "../../modules/HistoryStore.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <utility>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace FixBot::UI
{
    struct RepairController::State
    {
        std::atomic_bool running{ false };
        std::mutex workerMutex;
        std::thread worker;
    };

    RepairController::RepairController()
        : m_state(std::make_shared<State>())
    {
    }

    RepairController::~RepairController()
    {
        std::lock_guard<std::mutex> lock(m_state->workerMutex);
        if (m_state->worker.joinable())
            m_state->worker.join();
    }

    bool RepairController::Start(
        RepairAction action, std::wstring valueName, CompletedCallback completed)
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

        state->running.store(true);
        try
        {
            state->worker = std::thread(
                [state, dispatcher, action, valueName = std::move(valueName),
                    completed = std::move(completed)]() mutable
                {
                    RepairOutcome outcome;
                    std::wstring historyCategory;
                    try
                    {
                        switch (action)
                        {
                        case RepairAction::EmptyRecycleBin:
                            historyCategory = L"Reparation - Corbeille";
                            outcome.message = FixBot::EmptyRecycleBin();
                            break;
                        case RepairAction::CleanTemporaryFiles:
                            historyCategory = L"Reparation - Fichiers temporaires";
                            outcome.message = FixBot::CleanOldTemporaryFiles();
                            break;
                        case RepairAction::DisableStartupEntry:
                            historyCategory = L"Reparation - Demarrage";
                            outcome.message = FixBot::DisableCurrentUserStartupEntry(valueName);
                            break;
                        case RepairAction::RestoreStartupEntry:
                            historyCategory = L"Restauration - Demarrage";
                            outcome.message = FixBot::RestoreCurrentUserStartupEntry(valueName);
                            break;
                        }
                    }
                    catch (...)
                    {
                        outcome.message = L"Une erreur inattendue est survenue pendant la reparation.";
                    }

                    try
                    {
                        outcome.historySaved =
                            FixBot::SaveHistoryEntry(historyCategory, outcome.message);
                    }
                    catch (...)
                    {
                        outcome.historySaved = false;
                    }

                    state->running.store(false);
                    if (completed)
                    {
                        dispatcher.TryEnqueue([completed, outcome]()
                        {
                            completed(outcome);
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

    bool RepairController::IsRunning() const
    {
        return m_state->running.load();
    }
}
