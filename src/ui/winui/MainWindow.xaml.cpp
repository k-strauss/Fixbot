#include "pch.h"
#include "MainWindow.xaml.h"
#include "NavigationSection.h"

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

        switch (section)
        {
        case FixBot::UI::NavigationSection::Dashboard:
            ShowSection(
                L"Tableau de bord",
                L"Les indicateurs disque, RAM et processus seront ajoutes a la phase 5.");
            break;

        case FixBot::UI::NavigationSection::Diagnostics:
            ShowSection(
                L"Diagnostic",
                L"Les pages de diagnostic detaillees seront connectees aux services C++ a la phase 6.");
            break;

        case FixBot::UI::NavigationSection::Repairs:
            ShowSection(
                L"Reparations",
                L"Les actions securisees existantes seront presentees ici a la phase 7.");
            break;

        case FixBot::UI::NavigationSection::AdviceAndHistory:
            ShowSection(
                L"Conseils et historique",
                L"Les conseils locaux et l'historique seront migres a la phase 8.");
            break;
        }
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
