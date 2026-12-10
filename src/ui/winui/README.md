# Interface WinUI 3 - phase 4

Ce dossier contient maintenant un premier projet hote C++/WinRT WinUI 3.

## Fichiers

- `App.xaml`, `App.xaml.h/.cpp` : ressources et cycle de vie de l'application.
- `MainWindow.xaml`, `MainWindow.xaml.h/.cpp` : navigation et pages provisoires.
- `main.cpp` : point d'entree Windows de l'application WinUI.
- `pch.h` : inclusions WinRT partagees.
- `FixBot.WinUI.vcxproj` : projet MSBuild C++/WinRT, configuration x64.
- `README.md` : etat de cette tranche.

## Configuration retenue pour le premier essai CI

- Windows App SDK / WinUI 3 : NuGet `Microsoft.WindowsAppSDK 2.7.0`.
- Projections C++/WinRT : NuGet `Microsoft.Windows.CppWinRT 2.0.250303.1`.
- SDK Windows de compilation : `10.0.26100.0`.
- Version minimale cible declaree : Windows 10 `10.0.19041.0` (Windows 10 version 2004).
- Projet non empaquete pour cette premiere tranche (`WindowsPackageType=None`).

Ces versions sont epinglees pour rendre les restaurations reproductibles. Le
workflow Windows compile maintenant les deux cibles : l'application Win32
historique et le nouvel executable WinUI 3. La compatibilite declaree dans le
projet doit encore etre verifiee en execution sur Windows 10 et 11.

## Etat fonctionnel

La fenetre propose quatre destinations : Tableau de bord, Diagnostic,
Reparations et Conseils/Historique. Elles affichent encore des contenus
provisoires. Aucune destination n'appelle pour le moment les scanners ou les
actions de reparation du coeur. L'application Win32 reste independante et
disponible comme solution de repli.

## Suite de la phase 4

1. Obtenir un build CI WinUI reussi et corriger les erreurs de compilation.
2. Verifier le lancement non empaquete et la presence des dependances runtime.
3. Creer les pages WinUI reelles.
4. Definir des contrats C++ propres pour connecter `src/core/` aux pages.
5. Conserver les protections, confirmations, fonctionnement hors ligne et
   modules existants pendant toute la migration.

Cette tranche ne modifie pas les fonctionnalites systeme de l'application
Win32 et n'ajoute aucune communication reseau.
