#pragma once

#include <winrt/base.h>

namespace FixBot::UI
{
    enum class NavigationSection
    {
        Dashboard,
        Diagnostics,
        Repairs,
        AdviceAndHistory
    };

    inline bool TryParseNavigationSection(
        winrt::hstring const& tag,
        NavigationSection& section)
    {
        if (tag == L"Dashboard")
        {
            section = NavigationSection::Dashboard;
            return true;
        }

        if (tag == L"Diagnostics")
        {
            section = NavigationSection::Diagnostics;
            return true;
        }

        if (tag == L"Repairs")
        {
            section = NavigationSection::Repairs;
            return true;
        }

        if (tag == L"Assistant")
        {
            section = NavigationSection::AdviceAndHistory;
            return true;
        }

        return false;
    }
}
