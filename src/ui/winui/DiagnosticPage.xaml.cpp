#include "pch.h"
#include "DiagnosticPage.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::FixBot::UI::implementation
{
    void DiagnosticPage::StartDiagnostic_Click(
        Windows::Foundation::IInspectable const&,
        RoutedEventArgs const&)
    {
        if (m_controller.IsRunning())
        {
            return;
        }

        StartButton().IsEnabled(false);
        CancelButton().IsEnabled(true);
        ProgressIndicator().IsIndeterminate(true);
        ProgressIndicator().Visibility(Visibility::Visible);
        StatusText().Text(L"Préparation du diagnostic...");
        ReportText().Text(L"");

        try
        {
            auto weakThis = get_weak();
            const bool started = m_controller.Start(
                [weakThis](hstring const& message)
                {
                    if (auto self = weakThis.get())
                    {
                        self->StatusText().Text(message);
                    }
                },
                [weakThis](FixBot::DiagnosticReport const& report)
                {
                    if (auto self = weakThis.get())
                    {
                        self->StartButton().IsEnabled(true);
                        self->CancelButton().IsEnabled(false);
                        self->ProgressIndicator().IsIndeterminate(false);
                        self->ProgressIndicator().Visibility(Visibility::Collapsed);

                        if (!report.error.empty())
                        {
                            self->StatusText().Text(L"Le diagnostic a rencontré une erreur.");
                        }
                        else if (report.cancelled)
                        {
                            self->StatusText().Text(L"Diagnostic annulé.");
                        }
                        else
                        {
                            self->StatusText().Text(
                                report.historySaved
                                    ? L"Diagnostic terminé. Historique enregistré localement."
                                    : L"Diagnostic terminé. L'historique n'a pas pu être enregistré.");
                        }

                        auto text = report.ToDisplayText();
                        if (!report.advice.empty())
                        {
                            text += L"\r\n\r\n===== CONSEILS =====\r\n";
                            text += report.advice;
                        }
                        if (!report.error.empty())
                        {
                            text += L"\r\n\r\n===== ERREUR =====\r\n";
                            text += report.error;
                        }
                        self->ReportText().Text(text);
                    }
                });
            if (!started)
            {
                StartButton().IsEnabled(true);
                CancelButton().IsEnabled(false);
                ProgressIndicator().IsIndeterminate(false);
                ProgressIndicator().Visibility(Visibility::Collapsed);
                StatusText().Text(L"Un diagnostic est déjà en cours.");
            }
        }
        catch (hresult_error const& error)
        {
            StartButton().IsEnabled(true);
            CancelButton().IsEnabled(false);
            ProgressIndicator().IsIndeterminate(false);
            ProgressIndicator().Visibility(Visibility::Collapsed);
            hstring message{ L"Impossible de démarrer le diagnostic : " };
            message += error.message();
            StatusText().Text(message);
        }
        catch (...)
        {
            StartButton().IsEnabled(true);
            CancelButton().IsEnabled(false);
            ProgressIndicator().IsIndeterminate(false);
            ProgressIndicator().Visibility(Visibility::Collapsed);
            StatusText().Text(L"Impossible de démarrer le diagnostic à cause d'une erreur inattendue.");
        }
    }

    void DiagnosticPage::CancelDiagnostic_Click(
        Windows::Foundation::IInspectable const&,
        RoutedEventArgs const&)
    {
        if (m_controller.IsRunning())
        {
            m_controller.Cancel();
            StatusText().Text(L"Annulation demandée. Fin de l'étape en cours...");
            CancelButton().IsEnabled(false);
        }
    }
}
