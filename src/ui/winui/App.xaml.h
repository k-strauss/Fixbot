#pragma once

#include "App.xaml.g.h"

namespace winrt::FixBot::UI::implementation
{
    struct App : AppT<App>
    {
        App() = default;

        // Keep the main window alive for the lifetime of the application.
        Microsoft::UI::Xaml::Window m_window{ nullptr };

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
