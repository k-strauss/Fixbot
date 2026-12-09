#include "AdviceEngine.h"

#include <cwctype>
#include <sstream>
#include <string>

namespace
{
    bool ContainsInsensitive(const std::wstring& text, const std::wstring& phrase)
    {
        if (phrase.empty() || text.size() < phrase.size())
            return false;

        for (std::size_t i = 0; i + phrase.size() <= text.size(); ++i)
        {
            bool equal = true;
            for (std::size_t j = 0; j < phrase.size(); ++j)
            {
                if (std::towlower(text[i + j]) != std::towlower(phrase[j]))
                {
                    equal = false;
                    break;
                }
            }
            if (equal)
                return true;
        }
        return false;
    }

    bool ReadPercentage(const std::wstring& report, double& value)
    {
        const std::wstring label = L"Occupation :";
        const std::size_t position = report.find(label);
        if (position == std::wstring::npos)
            return false;

        std::size_t cursor = position + label.size();
        while (cursor < report.size() && iswspace(report[cursor]))
            ++cursor;

        std::wstring number;
        while (cursor < report.size() &&
               ((report[cursor] >= L'0' && report[cursor] <= L'9') ||
                report[cursor] == L'.' || report[cursor] == L','))
        {
            number.push_back(report[cursor] == L',' ? L'.' : report[cursor]);
            ++cursor;
        }

        if (number.empty())
            return false;

        try
        {
            std::size_t consumed = 0;
            value = std::stod(number, &consumed);
            return consumed == number.size() && value >= 0.0 && value <= 100.0;
        }
        catch (...)
        {
            return false;
        }
    }

    bool ReadOldTemporaryCount(const std::wstring& report, unsigned long long& count)
    {
        const std::wstring label = L"Fichiers non modifies depuis 7 jours ou plus :";
        const std::size_t position = report.find(label);
        if (position == std::wstring::npos)
            return false;

        std::size_t cursor = position + label.size();
        while (cursor < report.size() && iswspace(report[cursor]))
            ++cursor;

        if (cursor >= report.size() || report[cursor] < L'0' || report[cursor] > L'9')
            return false;

        count = 0;
        while (cursor < report.size() && report[cursor] >= L'0' && report[cursor] <= L'9')
        {
            const unsigned int digit = static_cast<unsigned int>(report[cursor] - L'0');
            if (count > (ULLONG_MAX - digit) / 10ULL)
                return false;
            count = count * 10ULL + digit;
            ++cursor;
        }
        return true;
    }
}

namespace FixBot
{
    std::wstring GetLocalAdvice(
        const std::wstring& diskReport,
        const std::wstring& ramReport,
        const std::wstring& processReport,
        const std::wstring& startupReport,
        const std::wstring& driverReport,
        const std::wstring& temporaryReport)
    {
        std::wostringstream advice;
        unsigned int findings = 0;
        advice << L"CONSEILS DE FIXBOT - ANALYSE LOCALE\\n\\n";

        double diskPercent = 0.0;
        if (ReadPercentage(diskReport, diskPercent))
        {
            if (diskPercent >= 95.0)
            {
                ++findings;
                advice << L"[PRIORITE] Disque presque plein (" << diskPercent
                       << L" %). Verifie tes gros fichiers personnels et sauvegarde "
                       << L"ceux que tu souhaites conserver. N'efface pas les fichiers "
                       << L"systeme manuellement.\\n\\n";
            }
            else if (diskPercent >= 85.0)
            {
                ++findings;
                advice << L"[A SURVEILLER] Le disque commence a se remplir ("
                       << diskPercent << L" %). Fais le tri de tes fichiers personnels "
                       << L"et garde une marge d'espace libre.\\n\\n";
            }
        }

        double ramPercent = 0.0;
        if (ReadPercentage(ramReport, ramPercent))
        {
            if (ramPercent >= 90.0)
            {
                ++findings;
                advice << L"[PRIORITE] La RAM est tres utilisee (" << ramPercent
                       << L" %). Ferme uniquement les applications que tu reconnais "
                       << L"et que tu n'utilises pas. Ne termine pas les processus "
                       << L"Windows inconnus.\\n\\n";
            }
            else if (ramPercent >= 75.0)
            {
                ++findings;
                advice << L"[A SURVEILLER] La RAM est assez utilisee (" << ramPercent
                       << L" %). Consulte la liste des applications gourmandes et "
                       << L"ferme celles dont tu n'as pas besoin.\\n\\n";
            }
        }

        if (ContainsInsensitive(processReport, L"Programmes qui utilisent le plus de RAM"))
        {
            advice << L"[RAM] Le classement indique les processus les plus consommateurs. "
                   << L"Une consommation elevee n'est pas forcement anormale : verifie "
                   << L"le nom et l'utilisation du programme avant de le fermer.\\n\\n";
        }

        if (ContainsInsensitive(startupReport, L"Entrees trouvees :"))
        {
            advice << L"[DEMARRAGE] Examine les programmes lances automatiquement. "
                   << L"Desactive seulement ceux que tu identifies et dont tu n'as pas "
                   << L"besoin au demarrage. FixBot ne peut restaurer que les entrees "
                   << L"qu'il a lui-meme sauvegardees.\\n\\n";
        }

        if (ContainsInsensitive(driverReport, L"INVENTAIRE DES PILOTES WINDOWS"))
        {
            advice << L"[PILOTES] Compare les versions signalees avec le site officiel "
                   << L"du fabricant uniquement si tu rencontres un probleme. "
                   << L"Ne mets pas a jour un pilote au hasard.\\n\\n";
        }

        unsigned long long oldTemporaryFiles = 0;
        if (ReadOldTemporaryCount(temporaryReport, oldTemporaryFiles) &&
            oldTemporaryFiles > 0)
        {
            advice << L"[FICHIERS TEMPORAIRES] " << oldTemporaryFiles
                   << L" fichiers n'ont pas ete modifies depuis au moins sept jours. "
                   << L"Leur age ne garantit pas qu'ils sont inutiles. Ferme tes "
                   << L"applications et examine les consequences avant d'utiliser "
                   << L"le nettoyage.\\n\\n";
        }

        if (findings == 0)
        {
            advice << L"Aucun seuil de disque ou de RAM necessitant une alerte n'a "
                   << L"ete detecte dans les rapports disponibles. Cela ne garantit "
                   << L"pas que le PC est exempt de problemes.\\n\\n";
        }

        advice << L"IMPORTANT : ces conseils sont generes par des regles locales "
               << L"simples, pas par une intelligence artificielle qui comprend "
               << L"tous les problemes. Ils ne remplacent pas un diagnostic "
               << L"professionnel. Aucune donnee n'est envoyee sur Internet.";
        return advice.str();
    }
}
