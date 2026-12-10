#pragma once

#include "RepairsPage.g.h"

namespace winrt::FixBot::UI::implementation
{
    struct RepairsPage : RepairsPageT<RepairsPage>
    {
        RepairsPage() = default;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct RepairsPage : RepairsPageT<RepairsPage, implementation::RepairsPage>
    {
    };
}
