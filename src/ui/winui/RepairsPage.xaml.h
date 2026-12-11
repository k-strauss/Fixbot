#pragma once

#include "RepairsPage.xaml.g.h"
#include "RepairController.h"

#include <string>

namespace winrt::FixBot::UI::implementation
{
    struct RepairsPage : RepairsPageT<RepairsPage>
    {
        RepairsPage() = default;

        void EmptyRecycleBin_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void CleanTemporaryFiles_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void DisableStartup_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void RestoreStartup_Click(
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
