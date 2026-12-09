#define UNICODE
#define _UNICODE

#include <windows.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>

#include "modules/RamScanner.h"
#include "modules/StartupScanner.h"
#include "modules/DriverScanner.h"
#include "modules/TempScanner.h"
#include "modules/Repair.h"
#include "modules/AdviceEngine.h"
#include "modules/HistoryStore.h"

namespace
{
    constexpr int ID_SCAN_BUTTON = 1001;
    constexpr int ID_EMPTY_RECYCLE_BIN_BUTTON = 1002;
    constexpr int ID_CLEAN_TEMP_BUTTON = 1003;
    constexpr int ID_DISABLE_STARTUP_BUTTON = 1004;
    constexpr int ID_RESTORE_STARTUP_BUTTON = 1005;
    constexpr int ID_HISTORY_BUTTON = 1006;
    HWND g_startupNameEdit = nullptr;

    HWND g_diskText = nullptr;
    HWND g_ramText = nullptr;
    HWND g_statusText = nullptr;
    HWND g_processText = nullptr;
    HWND g_startupText = nullptr;
    HWND g_driverText = nullptr;
    HWND g_tempText = nullptr;
    HWND g_adviceText = nullptr;
    HWND g_historyText = nullptr;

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
        const std::wstring ramInformation = FixBot::GetRamInformation();
        const std::wstring processInformation =
            FixBot::GetTopMemoryProcesses(8);
        const std::wstring startupInformation =
            FixBot::GetStartupPrograms();
        const std::wstring driverInformation =
            FixBot::GetDriverInformation();
        const std::wstring tempInformation =
            FixBot::GetTemporaryFilesInformation();

        SetWindowTextW(g_diskText, diskInformation.c_str());
        SetWindowTextW(g_ramText, ramInformation.c_str());
        SetWindowTextW(g_processText, processInformation.c_str());
        SetWindowTextW(g_startupText, startupInformation.c_str());
        SetWindowTextW(g_driverText, driverInformation.c_str());
        SetWindowTextW(g_tempText, tempInformation.c_str());

        const std::wstring localAdvice = FixBot::GetLocalAdvice(
            diskInformation,
            ramInformation,
            processInformation,
            startupInformation,
            driverInformation,
            tempInformation);
        SetWindowTextW(g_adviceText, localAdvice.c_str());

        std::wstring historySummary =
            L"Disque : " + diskInformation +
            L" | RAM : " + ramInformation +
            L" | Processus : " + processInformation +
            L" | Demarrage : " + startupInformation +
            L" | Pilotes : " + driverInformation +
            L" | Temporaires : " + tempInformation +
            L" | Conseils : " + localAdvice;
        if (!FixBot::SaveHistoryEntry(L"Analyse", historySummary))
        {
            SetWindowTextW(g_statusText,
                L"Analyse terminee, mais impossible d'enregistrer l'historique.");
        }
        else
        {
            SetWindowTextW(g_statusText, L"Analyse terminee !");
        }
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
                25, 215, 550, 95,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_ramText, font);

            g_processText = CreateWindowW(
                L"STATIC",
                L"Les programmes les plus gourmands apparaitront ici.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 320, 700, 175,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_processText, font);

            g_startupText = CreateWindowW(
                L"STATIC",
                L"Les programmes configures au demarrage apparaitront ici.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 505, 700, 230,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_startupText, font);

            g_driverText = CreateWindowW(
                L"STATIC",
                L"Les informations des pilotes apparaitront ici.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 750, 700, 330,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_driverText, font);

            g_tempText = CreateWindowW(
                L"STATIC",
                L"L'analyse des fichiers temporaires apparaitra ici.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 1090, 700, 300,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_tempText, font);

            HWND scanButton = CreateWindowW(
                L"BUTTON",
                L"Scanner mon PC",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                25, 1410, 200, 45,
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
                245, 1420, 450, 30,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_statusText, font);

            HWND repairButton = CreateWindowW(
                L"BUTTON", L"Vider la Corbeille",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                25, 1470, 200, 45, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EMPTY_RECYCLE_BIN_BUTTON)),
                nullptr, nullptr
            );
            SetControlFont(repairButton, font);

            HWND cleanTempButton = CreateWindowW(
                L"BUTTON", L"Nettoyer les anciens fichiers temporaires",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                245, 1470, 330, 45, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CLEAN_TEMP_BUTTON)),
                nullptr, nullptr
            );
            SetControlFont(cleanTempButton, font);

            HWND startupNameLabel = CreateWindowW(
                L"STATIC", L"Nom exact du programme (profil Windows actuel) :",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 1530, 420, 22, hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(startupNameLabel, font);

            g_startupNameEdit = CreateWindowW(
                L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                25, 1555, 300, 28, hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_startupNameEdit, font);

            HWND disableStartupButton = CreateWindowW(
                L"BUTTON", L"Desactiver",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                340, 1552, 125, 34, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DISABLE_STARTUP_BUTTON)),
                nullptr, nullptr
            );
            SetControlFont(disableStartupButton, font);

            HWND restoreStartupButton = CreateWindowW(
                L"BUTTON", L"Restaurer",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                475, 1552, 125, 34, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESTORE_STARTUP_BUTTON)),
                nullptr, nullptr
            );
            SetControlFont(restoreStartupButton, font);

            g_adviceText = CreateWindowW(
                L"STATIC",
                L"Les conseils locaux apparaitront apres le scan.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 1610, 700, 260,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_adviceText, font);

            HWND historyButton = CreateWindowW(
                L"BUTTON", L"Afficher l'historique local",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                25, 1880, 230, 42, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_HISTORY_BUTTON)),
                nullptr, nullptr
            );
            SetControlFont(historyButton, font);

            g_historyText = CreateWindowW(
                L"STATIC",
                L"L'historique des analyses et des actions apparaitra ici.",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                25, 1935, 700, 260,
                hwnd, nullptr, nullptr, nullptr
            );
            SetControlFont(g_historyText, font);

            return 0;
        }

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_SCAN_BUTTON)
            {
                ScanComputer();
                return 0;
            }

            if (LOWORD(wParam) == ID_HISTORY_BUTTON)
            {
                const std::wstring history = FixBot::GetHistoryInformation(25);
                SetWindowTextW(g_historyText, history.c_str());
                return 0;
            }



            if (LOWORD(wParam) == ID_DISABLE_STARTUP_BUTTON ||
                LOWORD(wParam) == ID_RESTORE_STARTUP_BUTTON)
            {
                const int length = GetWindowTextLengthW(g_startupNameEdit);
                if (length <= 0)
                {
                    MessageBoxW(hwnd, L"Saisis le nom exact de l'entree comme affiche dans le scan.",
                        L"FixBot", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                std::vector<wchar_t> nameBuffer(static_cast<std::size_t>(length) + 1);
                GetWindowTextW(g_startupNameEdit, nameBuffer.data(), length + 1);
                const std::wstring valueName(nameBuffer.data());

                const bool disable = LOWORD(wParam) == ID_DISABLE_STARTUP_BUTTON;
                const int answer = MessageBoxW(
                    hwnd,
                    disable
                        ? L"FixBot va sauvegarder puis retirer cette entree du demarrage automatique du profil Windows actuel. Les entrees des autres utilisateurs ne seront pas touchees. Continuer ?"
                        : L"FixBot va restaurer cette entree depuis sa sauvegarde dans son emplacement d'origine. Continuer ?",
                    disable ? L"Confirmer la desactivation" : L"Confirmer la restauration",
                    MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2
                );
                if (answer == IDYES)
                {
                    const std::wstring result = disable
                        ? FixBot::DisableCurrentUserStartupEntry(valueName)
                        : FixBot::RestoreCurrentUserStartupEntry(valueName);
                    FixBot::SaveHistoryEntry(
                        disable ? L"Desactivation demarrage" : L"Restauration demarrage",
                        valueName + L" : " + result);
                    MessageBoxW(hwnd, result.c_str(), L"FixBot",
                        MB_OK | MB_ICONINFORMATION);
                    SetWindowTextW(g_startupText, FixBot::GetStartupPrograms().c_str());
                }
                return 0;
            }

            if (LOWORD(wParam) == ID_CLEAN_TEMP_BUTTON)
            {
                const int answer = MessageBoxW(
                    hwnd,
                    L"FixBot va supprimer les fichiers des dossiers temporaires "
                    L"de l'utilisateur et de Windows dont la derniere modification "
                    L"remonte a au moins sept jours. Les dossiers, fichiers recents "
                    L"et liens/jonctions seront conserves. Certains fichiers peuvent "
                    L"etre necessaires a une application.\n\nContinuer ?",
                    L"Confirmer le nettoyage temporaire",
                    MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2
                );
                if (answer == IDYES)
                {
                    const std::wstring result = FixBot::CleanOldTemporaryFiles();
                    FixBot::SaveHistoryEntry(L"Nettoyage temporaire", result);
                    MessageBoxW(hwnd, result.c_str(), L"Resultat du nettoyage",
                        MB_OK | MB_ICONINFORMATION);
                }
                return 0;
            }

            if (LOWORD(wParam) == ID_EMPTY_RECYCLE_BIN_BUTTON)
            {
                const int answer = MessageBoxW(
                    hwnd,
                    L"Cette action va vider la Corbeille Windows. "
                    L"Les elements qu'elle contient ne pourront plus etre "
                    L"restaures depuis la Corbeille.\n\nContinuer ?",
                    L"Confirmer le vidage de la Corbeille",
                    MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2
                );
                if (answer == IDYES)
                {
                    const std::wstring result = FixBot::EmptyRecycleBin();
                    const bool failed = result.find(L"Impossible") == 0;
                    FixBot::SaveHistoryEntry(L"Corbeille", result);
                    MessageBoxW(hwnd, result.c_str(), L"FixBot",
                        MB_OK | (failed ? MB_ICONERROR : MB_ICONINFORMATION));
                }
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
        780,
        2300,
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
