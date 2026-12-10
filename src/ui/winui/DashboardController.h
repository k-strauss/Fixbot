#pragma once

#include "../../core/DashboardSnapshot.h"

#include <winrt/base.h>
#include <functional>
#include <memory>

namespace FixBot::UI
{
    class DashboardController
    {
    public:
        using CompletedCallback =
            std::function<void(FixBot::DashboardSnapshot const&)>;

        DashboardController();
        ~DashboardController();

        DashboardController(DashboardController const&) = delete;
        DashboardController& operator=(DashboardController const&) = delete;

        bool Refresh(CompletedCallback completed);
        bool IsRunning() const;

    private:
        struct State;
        std::shared_ptr<State> m_state;
    };
}
