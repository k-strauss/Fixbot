#pragma once

#include "AdviceHistoryPage.g.h"

namespace winrt::FixBot::UI::implementation
{
    struct AdviceHistoryPage : AdviceHistoryPageT<AdviceHistoryPage>
    {
        AdviceHistoryPage() = default;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct AdviceHistoryPage : AdviceHistoryPageT<AdviceHistoryPage, implementation::AdviceHistoryPage>
    {
    };
}
