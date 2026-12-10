#pragma once

#include "MainWindow.g.h"

namespace winrt::FixBot::UI::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        void MainNavigation_SelectionChanged(
            Microsoft::UI::Xaml::Controls::NavigationView const& sender,
            Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const& args);

    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}
