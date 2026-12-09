#include "Repair.h"

#include <windows.h>
#include <shellapi.h>

#include <sstream>

namespace FixBot
{
    std::wstring EmptyRecycleBin()
    {
        const HRESULT result = SHEmptyRecycleBinW(
            nullptr,
            nullptr,
            SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND
        );

        if (SUCCEEDED(result))
        {
            return L"La Corbeille Windows a ete videe.";
        }

        std::wostringstream message;
        message << L"Impossible de vider la Corbeille. Code d'erreur : 0x"
                << std::hex << static_cast<unsigned long>(result) << L".";
        return message.str();
    }
}
