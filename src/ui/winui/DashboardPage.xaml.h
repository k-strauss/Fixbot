#pragma once

#include "DashboardPage.g.h"

namespace winrt::FixBot::UI::implementation
{
    struct DashboardPage : DashboardPageT<DashboardPage>
    {
        DashboardPage() = default;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct DashboardPage : DashboardPageT<DashboardPage, implementation::DashboardPage>
    {
    };
}
