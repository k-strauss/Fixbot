#pragma once

#include <cstddef>
#include <string>

namespace FixBot
{
    // Renvoie un resume de la memoire physique utilisee par Windows.
    std::wstring GetRamInformation();

    // Renvoie les processus tries du plus gourmand au moins gourmand.
    // La consommation correspond a la memoire residentielle (working set).
    std::wstring GetTopMemoryProcesses(std::size_t maxProcesses = 8);
}
