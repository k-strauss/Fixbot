#pragma once

#include <string>

namespace FixBot
{
    enum class OperationStatus
    {
        Success,
        PartialSuccess,
        Failure
    };

    // Contrat commun pour remonter un resultat sans dependance a l'interface.
    struct OperationResult
    {
        OperationStatus status = OperationStatus::Failure;
        unsigned long nativeError = 0;
        std::wstring message;

        bool Succeeded() const
        {
            return status == OperationStatus::Success ||
                   status == OperationStatus::PartialSuccess;
        }
    };
}
