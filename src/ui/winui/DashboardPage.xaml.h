#pragma once

#include "DashboardPage.xaml.g.h"
#include "DashboardController.h"

namespace winrt::FixBot::UI::implementation
{
    struct DashboardPage : DashboardPageT<DashboardPage>
    {
        DashboardPage() = default;

        void RefreshButton_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);

    private:
        FixBot::UI::DashboardController m_controller;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct DashboardPage : DashboardPageT<DashboardPage, implementation::DashboardPage>
    {
    };
}
