#pragma once

#include "AdviceHistoryPage.xaml.g.h"
#include "AdviceHistoryController.h"

namespace winrt::FixBot::UI::implementation
{
    struct AdviceHistoryPage : AdviceHistoryPageT<AdviceHistoryPage>
    {
        AdviceHistoryPage() = default;

        void RefreshAdvice_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void LoadHistory_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);

    private:
        void StartOperation(bool refreshAdvice);
        void SetBusy(bool busy);
        FixBot::UI::AdviceHistoryController m_controller;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct AdviceHistoryPage : AdviceHistoryPageT<AdviceHistoryPage, implementation::AdviceHistoryPage>
    {
    };
}
