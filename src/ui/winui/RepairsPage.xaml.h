#pragma once

#include "RepairsPage.g.h"
#include "RepairController.h"

namespace winrt::FixBot::UI::implementation
{
    struct RepairsPage : RepairsPageT<RepairsPage>
    {
        RepairsPage() = default;

        winrt::fire_and_forget EmptyRecycleBin_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        winrt::fire_and_forget CleanTemporaryFiles_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        winrt::fire_and_forget DisableStartup_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        winrt::fire_and_forget RestoreStartup_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);

    private:
        winrt::fire_and_forget ConfirmAndRun(
            FixBot::UI::RepairAction action,
            std::wstring valueName,
            std::wstring title,
            std::wstring description);
        void SetBusy(bool busy);
        FixBot::UI::RepairController m_controller;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct RepairsPage : RepairsPageT<RepairsPage, implementation::RepairsPage>
    {
    };
}
