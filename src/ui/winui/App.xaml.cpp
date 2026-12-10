#include "pch.h"
#include "App.xaml.h"
#include "MainWindow.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::FixBot::UI::implementation
{
    void App::OnLaunched(LaunchActivatedEventArgs const&)
    {
        m_window = MainWindow();
        m_window.Activate();
    }
}
