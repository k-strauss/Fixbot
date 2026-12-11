#pragma once

#include "DiagnosticPage.xaml.g.h"
#include "DiagnosticController.h"

namespace winrt::FixBot::UI::implementation
{
    struct DiagnosticPage : DiagnosticPageT<DiagnosticPage>
    {
        DiagnosticPage() = default;

        void StartDiagnostic_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);

        void CancelDiagnostic_Click(
            Windows::Foundation::IInspectable const& sender,
            Microsoft::UI::Xaml::RoutedEventArgs const& args);

    private:
        FixBot::UI::DiagnosticController m_controller;
    };
}

namespace winrt::FixBot::UI::factory_implementation
{
    struct DiagnosticPage : DiagnosticPageT<DiagnosticPage, implementation::DiagnosticPage>
    {
    };
}
