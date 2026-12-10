#pragma once

#include <functional>
#include <memory>
#include <string>

namespace FixBot::UI
{
    enum class RepairAction
    {
        EmptyRecycleBin,
        CleanTemporaryFiles,
        DisableStartupEntry,
        RestoreStartupEntry
    };

    struct RepairOutcome
    {
        std::wstring message;
        bool historySaved = false;
    };

    class RepairController
    {
    public:
        using CompletedCallback = std::function<void(RepairOutcome const&)>;

        RepairController();
        ~RepairController();

        RepairController(RepairController const&) = delete;
        RepairController& operator=(RepairController const&) = delete;

        bool Start(RepairAction action, std::wstring valueName, CompletedCallback completed);
        bool IsRunning() const;

    private:
        struct State;
        std::shared_ptr<State> m_state;
    };
}
