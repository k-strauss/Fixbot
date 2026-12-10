#include "pch.h"
#include "RepairsPage.xaml.h"

#include <winrt/Microsoft.UI.Xaml.Controls.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::FixBot::UI::implementation
{
    void RepairsPage::SetBusy(bool busy)
    {
        EmptyRecycleBinButton().IsEnabled(!busy);
        CleanTemporaryFilesButton().IsEnabled(!busy);
        DisableStartupButton().IsEnabled(!busy);
        RestoreStartupButton().IsEnabled(!busy);
        StartupEntryName().IsEnabled(!busy);
        RepairProgress().Visibility(busy
            ? Microsoft::UI::Xaml::Visibility::Visible
            : Microsoft::UI::Xaml::Visibility::Collapsed);
    }

    fire_and_forget RepairsPage::ConfirmAndRun(
        FixBot::UI::RepairAction action,
        std::wstring valueName,
        std::wstring title,
        std::wstring description)
    {
        auto lifetime = get_strong();
        if (m_controller.IsRunning())
            co_return;

        ContentDialog dialog;
        dialog.XamlRoot(Content().XamlRoot());
        dialog.Title(box_value(title));
        dialog.Content(box_value(description));
        dialog.PrimaryButtonText(L"Confirmer");
        dialog.CloseButtonText(L"Annuler");
        dialog.DefaultButton(ContentDialogButton::Close);

        ContentDialogResult choice = ContentDialogResult::None;
        try
        {
            choice = co_await dialog.ShowAsync();
        }
        catch (...)
        {
            RepairStatus().Text(L"Impossible d'afficher la confirmation.");
            co_return;
        }

        if (choice != ContentDialogResult::Primary)
            co_return;

        SetBusy(true);
        RepairStatus().Text(L"Opération en cours...");
        RepairResult().Text(L"");
        try
        {
            auto weakThis = get_weak();
            const bool started = m_controller.Start(
                action, std::move(valueName),
                [weakThis](FixBot::UI::RepairOutcome const& outcome)
                {
                    if (auto self = weakThis.get())
                    {
                        self->SetBusy(false);
                        self->RepairStatus().Text(L"Opération terminée.");
                        self->RepairResult().Text(outcome.message +
                            (outcome.historySaved
                                ? L"\n\nRésultat enregistré dans l'historique local."
                                : L"\n\nAttention : impossible d'enregistrer le résultat dans l'historique local."));
                    }
                });
            if (!started)
            {
                SetBusy(false);
                RepairStatus().Text(L"Une autre opération est déjà en cours.");
            }
        }
        catch (hresult_error const& error)
        {
            SetBusy(false);
            RepairStatus().Text(L"Impossible de démarrer : " + error.message());
        }
        catch (...)
        {
            SetBusy(false);
            RepairStatus().Text(L"Erreur inattendue au démarrage de l'opération.");
        }
    }

    fire_and_forget RepairsPage::EmptyRecycleBin_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        co_await ConfirmAndRun(
            FixBot::UI::RepairAction::EmptyRecycleBin, L"",
            L"Vider la Corbeille ?",
            L"Les éléments de la Corbeille seront supprimés définitivement. Continuer ?");
    }

    fire_and_forget RepairsPage::CleanTemporaryFiles_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        co_await ConfirmAndRun(
            FixBot::UI::RepairAction::CleanTemporaryFiles, L"",
            L"Nettoyer les fichiers temporaires ?",
            L"FixBot supprimera uniquement les fichiers admissibles âgés d'au moins sept jours dans les dossiers temporaires prévus. Continuer ?");
    }

    fire_and_forget RepairsPage::DisableStartup_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        const std::wstring name = StartupEntryName().Text().c_str();
        if (name.empty())
        {
            RepairStatus().Text(L"Saisis d'abord le nom exact de l'entrée.");
            co_return;
        }
        co_await ConfirmAndRun(
            FixBot::UI::RepairAction::DisableStartupEntry, name,
            L"Désactiver cette entrée ?",
            L"L'entrée exacte sera retirée du démarrage du profil actuel après sauvegarde. Tu pourras demander sa restauration.");
    }

    fire_and_forget RepairsPage::RestoreStartup_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        const std::wstring name = StartupEntryName().Text().c_str();
        if (name.empty())
        {
            RepairStatus().Text(L"Saisis d'abord le nom exact de l'entrée à restaurer.");
            co_return;
        }
        co_await ConfirmAndRun(
            FixBot::UI::RepairAction::RestoreStartupEntry, name,
            L"Restaurer cette entrée ?",
            L"La sauvegarde FixBot sera restaurée à son emplacement d'origine si aucune entrée du même nom n'existe déjà.");
    }
}
