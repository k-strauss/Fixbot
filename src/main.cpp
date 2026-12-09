#define UNICODE
#define _UNICODE

#include <windows.h>
#include <string>
#include <sstream>
#include <iomanip>

namespace
{
    constexpr int ID_SCAN_BUTTON = 1001;

    HWND g_diskText = nullptr;
    HWND g_ramText = nullptr;
    HWND g_statusText = nullptr;

    std::wstring FormatGB(unsigned long long bytes)
    {
        const double gigabytes =
            static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);

        std::wostringstream stream;
        stream << std::fixed << std::setprecision(2)
               << gigabytes << L" Go";

        return stream.str();
    }

    std::wstring GetDiskInformation()
    {
        wchar_t windowsPath[MAX_PATH] = {};

        const UINT length = GetWindowsDirectoryW(
            windowsPath,
            MAX_PATH
        );

        if (length == 0 || length >= MAX_PATH)
        {
            return L"Impossible de trouver le disque Windows.";
        }

        // GetWindowsDirectoryW renvoie par exemple C:\\Windows.
        // Les trois premiers caracteres donnent la racine C:\\.
        const std::wstring root(windowsPath, 3);

        ULARGE_INTEGER freeAvailable = {};
        ULARGE_INTEGER totalBytes = {};
        ULARGE_INTEGER totalFreeBytes = {};

        if (!GetDiskFreeSpaceExW(
                root.c_str(),
                &freeAvailable,
                &totalBytes,
                &totalFreeBytes))
        {
            return L"Impossible de lire les informations du disque.";
        }

        const unsigned long long total = totalBytes.QuadPart;
        const unsigned long long free = totalFreeBytes.QuadPart;
        const unsigned long long used = total - free;

        const double percentage = total > 0
            ? (static_cast<double>(used) / static_cast<double>(total)) * 100.0
            : 0.0;

        std::wostringstream result;
        result << L"Disque Windows : " << root << L"\n\n"
               << L"Espace total : " << FormatGB(total) << L"\n"
               << L"Espace utilise : " << FormatGB(used) << L"\n"
               << L"Espace libre : " << FormatGB(free) << L"\n"
               << L"Occupation : " << std::fixed << std::setprecision(1)
               << percentage << L" %\n\n";

        if (percentage >= 95.0)
        {
            result << L"Attention : ton disque est presque plein !";
        }
        else if (percentage >= 85.0)
        {
            result << L"Ton disque commence a manquer de place.";
        }
        else
        {
            result << L"Ton espace disque semble correct.";
        }

        return result.str();
    }

    std::wstring GetRamInformation()
    {
        MEMORYSTATUSEX memory = {};
        memory.dwLength = sizeof(memory);

        if (!GlobalMemoryStatusEx(&memory))
        {
            return L"Impossible de lire les informations de la RAM.";
        }

        const unsigned long long total = memory.ullTotalPhys;
        const unsigned long long available = memory.ullAvailPhys;
        const unsigned long long used = total - available;

        std::wostringstream result;
        result << L"Memoire RAM totale : " << FormatGB(total) << L"\n"
               << L"RAM utilisee : " << FormatGB(used) << L"\n"
               << L"RAM disponible : " << FormatGB(available) << L"\n"
               << L"Occupation : " << memory.dwMemoryLoad << L" %\n\n";

        if (memory.dwMemoryLoad >= 90)
        {
            result << L"Attention : ta RAM est presque pleine !";
        }
        else if (memory.dwMemoryLoad >= 75)
        {
            result << L"Ta RAM est assez utilisee.";
        }
        else
        {
            result << L"Ta memoire RAM semble correcte.";
        }

        return result.str();
    }

    void SetControlFont(HWND control, HFONT font)
    {
        if (control != nullptr)
        {
            SendMessageW(
                control,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(font),
                TRUE
            );
        }
    }

    void ScanComputer()
    {
        SetWindowTextW(g_statusText, L"Analyse de ton ordinateur en cours...");

        const std::wstring diskInformation = GetDiskInformation();
        const std::wstring ramInformation = GetRamInformation();

        SetWindowTextW(g_diskText, diskInformation.c_str());
        SetWindowTextW(g_ramText, ramInformation.c_str());
        SetWindowTextW(g_statusText, L"Analyse terminee !");
    }

    LRESULT CALLBACK WindowProcedure(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    )
    {
        switch (message)
        {
        case WM_CREATE:
        {
            const HFONT font = static_cast<HFONT>(
                GetStockObject(DEFAULT_GUI_FONT)
            );

            HWND title = CreateWindowW(
                L"STATIC",
                L"FixBot - Ton assistant PC",
                WS_CHILD | WS_VISIBLE,
                25, 20, 550, 35,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(title, font);

            HWND description = CreateWindowW(
                L"STATIC",
                L"Decouvre pourquoi ton PC peut ralentir.",
                WS_CHILD | WS_VISIBLE,
                25, 58, 550, 25,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(description, font);

            g_diskText = CreateWindowW(
                L"STATIC",
                L"Espace disque : en attente du scan.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 100, 550, 105,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_diskText, font);

            g_ramText = CreateWindowW(
                L"STATIC",
                L"Memoire RAM : en attente du scan.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 215, 550, 105,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_ramText, font);

            HWND scanButton = CreateWindowW(
                L"BUTTON",
                L"Scanner mon PC",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                25, 340, 200, 45,
                hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SCAN_BUTTON)),
                nullptr,
                nullptr
            );
            SetControlFont(scanButton, font);

            g_statusText = CreateWindowW(
                L"STATIC",
                L"FixBot est pret.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                245, 350, 350, 30,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_statusText, font);

            return 0;
        }

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_SCAN_BUTTON)
            {
                ScanComputer();
                return 0;
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    PWSTR,
    int nCmdShow
)
{
    constexpr wchar_t CLASS_NAME[] = L"FixBotWindow";

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = CLASS_NAME;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassExW(&windowClass))
    {
        MessageBoxW(
            nullptr,
            L"Impossible de creer la fenetre FixBot.",
            L"Erreur",
            MB_OK | MB_ICONERROR
        );
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"FixBot - Assistant PC",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        640,
        460,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (hwnd == nullptr)
    {
        MessageBoxW(
            nullptr,
            L"Impossible de demarrer FixBot.",
            L"Erreur",
            MB_OK | MB_ICONERROR
        );
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG message = {};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}
