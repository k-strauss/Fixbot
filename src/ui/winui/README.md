# Première structure WinUI 3

Ce dossier commence la phase 4 de la migration de l'interface.

## Contenu

- `App.xaml` : ressources et couleurs de base de l'application WinUI.
- `MainWindow.xaml` : fenêtre moderne avec navigation vers Tableau de bord,
  Diagnostic, Réparations et Conseils/Historique.

## Etat actuel et précautions

Cette structure XAML est un prototype de présentation. Elle n'est pas encore
incluse dans la cible CMake Win32 actuelle et ne remplace pas `src/main.cpp`.
Aucune fonctionnalité existante n'a été supprimée.

La prochaine tranche devra :
1. valider la version du Windows App SDK et les outils C++/WinRT disponibles ;
2. ajouter le projet d'hôte WinUI 3 et ses fichiers C++/WinRT générés ;
3. connecter les pages aux services `src/core` sans déplacer la logique métier
   dans XAML ;
4. conserver une solution de repli Win32 jusqu'à validation des parcours.

La compilation CI actuelle vérifie toujours uniquement l'application Win32.
