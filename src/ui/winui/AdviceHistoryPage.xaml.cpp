#include "pch.h"
#include "AdviceHistoryPage.xaml.h"

namespace winrt::FixBot::UI::implementation
{
    void AdviceHistoryPage::SetBusy(bool busy)
    {
        RefreshAdviceButton().IsEnabled(!busy);
        LoadHistoryButton().IsEnabled(!busy);
        PageProgress().Visibility(busy
            ? Microsoft::UI::Xaml::Visibility::Visible
            : Microsoft::UI::Xaml::Visibility::Collapsed);
    }

    void AdviceHistoryPage::StartOperation(bool refreshAdvice)
    {
        if (m_controller.IsRunning())
            return;

        SetBusy(true);
        PageStatus().Text(refreshAdvice
            ? L"Nouvelle analyse locale en cours..."
            : L"Lecture de l'historique local...");

        try
        {
            auto weakThis = get_weak();
            auto completed = [weakThis](FixBot::UI::AdviceHistorySnapshot const& snapshot)
            {
                if (auto self = weakThis.get())
                {
                    self->SetBusy(false);
                    self->PageStatus().Text(snapshot.status.empty()
                        ? L"Chargement termine."
                        : snapshot.status);
                    if (snapshot.adviceAvailable)
                        self->AdviceText().Text(snapshot.advice);
                    if (!snapshot.history.empty())
                        self->HistoryText().Text(snapshot.history);
                    if (snapshot.adviceAvailable && !snapshot.historySaved)
                    {
                        self->PageStatus().Text(
                            self->PageStatus().Text() +
                            L" Attention : l'analyse n'a pas pu etre ajoutee a l'historique.");
                    }
                }
            };

            const bool started = refreshAdvice
                ? m_controller.RefreshAdvice(completed)
                : m_controller.LoadHistory(completed);
            if (!started)
            {
                SetBusy(false);
                PageStatus().Text(L"Une operation est deja en cours.");
            }
        }
        catch (winrt::hresult_error const& error)
        {
            SetBusy(false);
            PageStatus().Text(L"Impossible de demarrer : " + error.message());
        }
        catch (...)
        {
            SetBusy(false);
            PageStatus().Text(L"Erreur inattendue au demarrage.");
        }
    }

    void AdviceHistoryPage::RefreshAdvice_Click(
        Windows::Foundation::IInspectable const&,
        Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        StartOperation(true);
    }

    void AdviceHistoryPage::LoadHistory_Click(
        Windows::Foundation::IInspectable const&,
        Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        StartOperation(false);
    }
}
