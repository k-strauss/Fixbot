#include "pch.h"
#include "App.xaml.h"

#include <Windows.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    try
    {
        init_apartment(apartment_type::single_threaded);

        Application::Start([](auto&&)
        {
            make<winrt::FixBot::UI::implementation::App>();
        });

        return 0;
    }
    catch (hresult_error const& error)
    {
        MessageBoxW(
            nullptr,
            error.message().c_str(),
            L"FixBot - Erreur de démarrage",
            MB_OK | MB_ICONERROR);
        return static_cast<int>(error.code());
    }
    catch (...)
    {
        MessageBoxW(
            nullptr,
            L"Une erreur inattendue a empêché le démarrage de FixBot.",
            L"FixBot - Erreur de démarrage",
            MB_OK | MB_ICONERROR);
        return 1;
    }
}
