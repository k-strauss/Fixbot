#include "pch.h"
#include "DashboardPage.xaml.h"

#include <iomanip>
#include <sstream>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace
{
    std::wstring FormatGigabytes(unsigned long long bytes)
    {
        std::wostringstream text;
        text << std::fixed << std::setprecision(1)
             << (static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0))
             << L" Go";
        return text.str();
    }
}

namespace winrt::FixBot::UI::implementation
{
    void DashboardPage::RefreshButton_Click(
        Windows::Foundation::IInspectable const&,
        RoutedEventArgs const&)
    {
        if (m_controller.IsRunning())
        {
            return;
        }

        RefreshButton().IsEnabled(false);
        StatusText().Text(L"Actualisation des informations du PC...");
        WarningText().Text(L"");

        try
        {
            auto weakThis = get_weak();
            const bool started = m_controller.Refresh(
                [weakThis](FixBot::DashboardSnapshot const& snapshot)
                {
                    if (auto self = weakThis.get())
                    {
                        self->RefreshButton().IsEnabled(true);
                        self->StatusText().Text(L"Derniere actualisation terminee.");

                        if (snapshot.diskAvailable)
                        {
                            self->DiskValue().Text(
                                FormatGigabytes(snapshot.diskUsedBytes) +
                                L" utilises / " +
                                FormatGigabytes(snapshot.diskTotalBytes));
                            self->DiskDetail().Text(
                                L"Libre : " + FormatGigabytes(snapshot.diskFreeBytes) +
                                L"  |  " + std::to_wstring(
                                    static_cast<int>(snapshot.diskUsagePercent)) + L" %");
                        }
                        else
                        {
                            self->DiskValue().Text(L"Indisponible");
                            self->DiskDetail().Text(L"Lecture du disque impossible.");
                        }

                        if (snapshot.memoryAvailable)
                        {
                            self->MemoryValue().Text(
                                FormatGigabytes(snapshot.memoryUsedBytes) +
                                L" utilises / " +
                                FormatGigabytes(snapshot.memoryTotalBytes));
                            self->MemoryDetail().Text(
                                L"Disponible : " +
                                FormatGigabytes(snapshot.memoryAvailableBytes) +
                                L"  |  " + std::to_wstring(
                                    snapshot.memoryUsagePercent) + L" %");
                        }
                        else
                        {
                            self->MemoryValue().Text(L"Indisponible");
                            self->MemoryDetail().Text(L"Lecture de la RAM impossible.");
                        }

                        self->ProcessesText().Text(snapshot.topProcesses);
                        self->WarningText().Text(snapshot.warning);
                    }
                });

            if (!started)
            {
                RefreshButton().IsEnabled(true);
                StatusText().Text(L"Une actualisation est deja en cours.");
            }
        }
        catch (hresult_error const& error)
        {
            RefreshButton().IsEnabled(true);
            StatusText().Text(L"Impossible d'actualiser : " + error.message());
        }
        catch (...)
        {
            RefreshButton().IsEnabled(true);
            StatusText().Text(L"Erreur inattendue pendant l'actualisation.");
        }
    }
}
