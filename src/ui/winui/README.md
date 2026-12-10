# Interface WinUI 3 - phase 4

Ce dossier contient le projet hote C++/WinRT WinUI 3 et sa premiere fenetre
de navigation.

## Fichiers

- `App.xaml`, `App.xaml.h/.cpp` : ressources et cycle de vie de l'application.
- `MainWindow.xaml`, `MainWindow.xaml.h/.cpp` : fenetre et navigation provisoire.
- `main.cpp` : point d'entree Windows de l'application WinUI.
- `pch.h` : inclusions WinRT partagees.
- `FixBot.WinUI.vcxproj` : projet MSBuild C++/WinRT, configuration x64.
- `README.md` : etat de cette tranche.

## Configuration du projet

- Windows App SDK / WinUI 3 : NuGet `Microsoft.WindowsAppSDK 2.7.0`.
- Projections C++/WinRT : NuGet `Microsoft.Windows.CppWinRT 2.0.250303.1`.
- SDK Windows de compilation : `10.0.26100.0`.
- Version minimale cible declaree : Windows 10 `10.0.19041.0`.
- Projet non empaquete pour cette premiere tranche (`WindowsPackageType=None`).

Les versions NuGet sont epinglees pour rendre les restaurations reproductibles.
La compatibilite declaree doit encore etre verifiee en execution sur Windows 10
et 11.

## Etat fonctionnel

La fenetre propose quatre destinations : Tableau de bord, Diagnostic,
Reparations et Conseils/Historique. Elles affichent encore des contenus
provisoires. Aucune destination n'appelle pour le moment les scanners ou les
actions de reparation du coeur. L'application Win32 reste independante et
disponible comme solution de repli.

## Regle de compilation du projet

Conformement au calendrier de developpement, aucune compilation n'est lancee
pendant les phases de construction. Le workflow
`.github/workflows/windows-build.yml` est declenche manuellement uniquement.
La compilation complete Win32 + WinUI 3 et la verification des executables
seront lancees une seule fois apres la realisation de toutes les phases, lors
de la phase finale. Les erreurs connues de l'essai CI precedent restent donc
a corriger avant cette validation finale.

## Suite de la phase 4

1. Finaliser la structure des pages et les contrats entre interface et coeur C++.
2. Connecter les services existants sans bloquer le thread de l'interface.
3. Reprendre les confirmations et protections existantes pour les reparations.
4. Verifier le lancement non empaquete et les dependances runtime lors de la
   validation finale.
5. Conserver le fonctionnement hors ligne, l'historique local et les modules
   existants pendant toute la migration.

Cette tranche ne modifie pas les fonctionnalites systeme de l'application
Win32 et n'ajoute aucune communication reseau.
