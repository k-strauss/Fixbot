# Première structure WinUI 3

Ce dossier contient le début de la migration de l'interface FixBot vers WinUI 3
avec XAML et C++/WinRT.

## Fichiers présents

- `App.xaml` : ressources et couleurs de base.
- `App.xaml.h/.cpp` : déclaration C++/WinRT de l'application et création de la fenêtre.
- `MainWindow.xaml` : fenêtre et navigation de premier niveau.
- `MainWindow.xaml.h/.cpp` : gestion C++ de la navigation et affichage de pages provisoires.
- `pch.h` : inclusions WinRT partagées.
- `README.md` : état et limites de cette tranche.

## Etat actuel

La navigation possède quatre destinations : Tableau de bord, Diagnostic,
Réparations et Conseils/Historique. Le code C++ affiche actuellement un texte
de présentation pour chaque destination. Ce sont des écrans provisoires :
ils ne lancent pas encore les scanners et ne réalisent aucune réparation.

Cette tranche fournit le premier code-behind C++/WinRT, mais **ne constitue pas
encore une application WinUI 3 compilable**. Le projet hôte MSBuild/Visual
Studio, la configuration Windows App SDK, les fichiers générés par l'outil
XAML et le packaging ne sont pas encore présents. Le dossier n'est donc pas
ajouté à la cible CMake Win32 et le workflow CI actuel ne compile que
l'application Win32 historique.

## Prochaines tâches de la phase 4

1. Choisir et documenter une version du Windows App SDK compatible avec la
   version minimale de Windows 10 retenue.
2. Ajouter un véritable projet hôte C++/WinRT WinUI 3 (MSBuild) et sa
   configuration de packaging/deploiement.
3. Générer et compiler les fichiers XAML, corriger les éventuelles différences
   d'API et ajouter une CI qui compile explicitement cette cible.
4. Ajouter de vraies pages WinUI, puis connecter les services de `src/core/`
   au moyen de contrats C++.
5. Conserver l'application Win32 comme solution de repli jusqu'à validation
   des parcours sur Windows 10 et 11.

Aucune fonctionnalité existante n'a été supprimée. Le fonctionnement reste
local : cette interface provisoire n'ajoute aucune communication réseau.
