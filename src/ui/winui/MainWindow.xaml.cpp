#include "pch.h"
#include "MainWindow.xaml.h"
#include "NavigationContent.h"
#include "DiagnosticPage.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::FixBot::UI::implementation
{
    MainWindow::MainWindow()
    {
        InitializeComponent();
        ShowSection(
            L"Bienvenue dans FixBot",
            L"La nouvelle interface est en cours de construction. "
            L"Les services C++ existants restent utilises par la version Win32.");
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
            ShowSection(
                L"Section indisponible",
                L"La destination selectionnee n'est pas reconnue.");
            return;
        }

        if (section == FixBot::UI::NavigationSection::Diagnostics)
        {
            ContentFrame().Navigate(xaml_typename<winrt::FixBot::UI::DiagnosticPage>());
            return;
        }

        const auto content = FixBot::UI::GetNavigationContent(section);
        ShowSection(content.title, content.description);
    }

    void MainWindow::ShowSection(hstring const& title, hstring const& description)
    {
        StackPanel panel;
        panel.Spacing(12);

        TextBlock heading;
        heading.Text(title);
        heading.FontSize(28);
        heading.FontWeight(Windows::UI::Text::FontWeights::SemiBold());

        TextBlock body;
        body.Text(description);
        body.TextWrapping(TextWrapping::Wrap);
        body.FontSize(16);

        panel.Children().Append(heading);
        panel.Children().Append(body);
        ContentFrame().Content(panel);
    }
}
