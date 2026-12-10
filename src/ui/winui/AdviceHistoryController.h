#pragma once

#include "../../core/DiagnosticReport.h"

#include <functional>
#include <memory>
#include <string>

namespace FixBot::UI
{
    struct AdviceHistorySnapshot
    {
        std::wstring advice;
        std::wstring history;
        std::wstring status;
        bool historySaved = false;
        bool adviceAvailable = false;
    };

    class AdviceHistoryController
    {
    public:
        using CompletedCallback =
            std::function<void(AdviceHistorySnapshot const&)>;

        AdviceHistoryController();
        ~AdviceHistoryController();

        AdviceHistoryController(AdviceHistoryController const&) = delete;
        AdviceHistoryController& operator=(AdviceHistoryController const&) = delete;

        bool LoadHistory(CompletedCallback completed);
        bool RefreshAdvice(CompletedCallback completed);
        bool IsRunning() const;

    private:
        bool Start(bool refreshAdvice, CompletedCallback completed);
        struct State;
        std::shared_ptr<State> m_state;
    };
}
