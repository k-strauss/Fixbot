#include "pch.h"
#include "MainWindow.xaml.h"
#include "DiagnosticPage.xaml.h"
#include "DashboardPage.xaml.h"
#include "RepairsPage.xaml.h"
#include "AdviceHistoryPage.xaml.h"
#include "NavigationSection.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::FixBot::UI::implementation
{
    MainWindow::MainWindow()
    {
        InitializeComponent();
        if (!ContentFrame().Content())
        {
            ContentFrame().Navigate(xaml_typename<winrt::FixBot::UI::DashboardPage>());
        }
    }

    void MainWindow::MainNavigation_SelectionChanged(
        NavigationView const&,
        NavigationViewSelectionChangedEventArgs const& args)
    {
        auto item = args.SelectedItem().try_as<NavigationViewItem>();
        if (!item)
        {
            return;
        }

        auto tag = unbox_value_or<hstring>(item.Tag(), L"");
        FixBot::UI::NavigationSection section{};
        if (!FixBot::UI::TryParseNavigationSection(tag, section))
        {
            return;
        }

        switch (section)
        {
        case FixBot::UI::NavigationSection::Dashboard:
            ContentFrame().Navigate(xaml_typename<winrt::FixBot::UI::DashboardPage>());
            return;
        case FixBot::UI::NavigationSection::Diagnostics:
            ContentFrame().Navigate(xaml_typename<winrt::FixBot::UI::DiagnosticPage>());
            return;
        case FixBot::UI::NavigationSection::Repairs:
            ContentFrame().Navigate(xaml_typename<winrt::FixBot::UI::RepairsPage>());
            return;
        case FixBot::UI::NavigationSection::AdviceAndHistory:
            ContentFrame().Navigate(xaml_typename<winrt::FixBot::UI::AdviceHistoryPage>());
            return;
        }
    }

    void MainWindow::ThemeSelection_SelectionChanged(
        IInspectable const&,
        SelectionChangedEventArgs const&)
    {
        const auto index = ThemeSelection().SelectedIndex();
        ElementTheme theme = ElementTheme::Default;

        if (index == 1)
        {
            theme = ElementTheme::Light;
        }
        else if (index == 2)
        {
            theme = ElementTheme::Dark;
        }

        RootLayout().RequestedTheme(theme);
    }
}