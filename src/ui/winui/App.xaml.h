#pragma once

#include "App.xaml.g.h"

namespace winrt::FixBot::UI::implementation
{
    struct App : AppT<App>
    {
        App() = default;

        void OnLaunched(
            Microsoft::UI::Xaml::LaunchActivatedEventArgs const& args);
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct App : AppT<App, implementation::App>
    {
    };
}
