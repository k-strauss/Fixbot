# Architecture FixBot

Etat : phases 1 a 3 implementees ; phase 4 amorcee (migration progressive de l'interface).

## Principes non negociables

- Le coeur applicatif et les fonctionnalites systeme restent en C++.
- L'interface ne doit pas contenir les regles metier ni appeler directement les scanners a terme.
- Les modules existants sont conserves pendant la migration.
- Le fonctionnement reste local et hors ligne.
- Les actions destructives restent explicites et confirmees.
- Le depot et la branche de travail restent `k-strauss/Fixbot` et `main`.

## Architecture cible

```text
src/
  app/          Demarrage de l'application et fenetre principale
  ui/           Pages, navigation, composants et themes WinUI 3/XAML
  core/         Services applicatifs, rapports et orchestration
  modules/      Scanners, reparations, conseils et historique existants
resources/      Icones, ressources et themes
docs/           Decisions et documentation technique
```

## Frontiere entre interface et coeur

La couche UI devra demander une operation a un service du coeur, puis presenter
le resultat. Elle ne devra pas connaitre les details du Registre, SetupAPI,
des dossiers temporaires ou du stockage de l'historique.

La premiere fondation ajoutee est :

- `DiagnosticReport` : structure de donnees de diagnostic independante de l'UI.
- `DiagnosticService` : orchestration des scanners, du moteur de conseils et
  de l'enregistrement de l'historique.
- Les modules historiques de `src/modules/` restent la source des operations
  et sont appeles par le service, sans copie de leur logique.

## Phase 2 - couche systeme et contrats

- `SystemInfo` extrait la lecture du volume Windows de `main.cpp`.
- `OperationResult` fournit un statut commun, un code d'erreur Win32 et un message.
- `DiagnosticService::RunDiagnostics()` orchestre la lecture du disque et les scanners.

## Phase 3 - asynchronisme

- Les diagnostics sont executes sur un thread de travail avec progression et annulation cooperative entre modules.
- Les actions de reparation exposees sont executees sur un thread distinct apres confirmation.
- Les resultats sont transmis au thread UI par messages Windows.
- Les diagnostics et reparations sont exclusifs.
- Le statut de sauvegarde de l'historique est distinct du resultat de reparation.
- Les reparations ne sont pas interrompues a mi-operation ; la fermeture attend leur fin.

La compilation CI Windows a valide cette tranche. Les tests manuels sur Windows
10 et 11 restent a effectuer.

## Phase 4 - debut de l'interface WinUI 3

Le dossier `src/ui/winui/` contient maintenant :

- `App.xaml` : ressources et couleurs.
- `App.xaml.h/.cpp` : classe d'application C++/WinRT et lancement de la fenetre.
- `MainWindow.xaml` : coque de navigation.
- `MainWindow.xaml.h/.cpp` : gestion C++ de la navigation et contenu provisoire pour les quatre destinations.
- `pch.h` : inclusions WinRT partagees.
- `README.md` : limites et prochaines taches.

Les quatre destinations sont Tableau de bord, Diagnostic, Reparations et
Conseils/Historique. Elles affichent pour l'instant des textes provisoires :
aucune page n'est encore connectee aux services du coeur.

**Limite importante :** aucun projet hote WinUI 3/MSBuild ni configuration
Windows App SDK/packaging n'est encore present. Les fichiers XAML et C++/WinRT
ne sont donc pas compiles par le workflow actuel. Le build CI ne valide que
l'application Win32 historique. Il faut creer le projet hote et une CI WinUI
avant de considerer cette interface compilable.

La migration devra connecter les services de `src/core/` aux pages via des
interfaces C++ ; aucune regle metier ni operation systeme ne doit etre placee
dans le XAML. L'application Win32 reste disponible pendant la transition.

## Etapes restantes avant la phase finale

1. **Phase 3 - validation fonctionnelle** : essais Windows 10/11 des scans,
   annulation cooperative, reparations asynchrones, fermeture et erreurs.
2. **Phase 4 - integration WinUI 3** : projet hote Windows App SDK/C++/WinRT,
   compilation XAML et packaging, pages reelles, connexion aux services C++.
3. **Phase 5 - tableau de bord** : cartes disque, RAM, processus et etat general.
4. **Phase 6 - diagnostics detailles** : pages demarrage, pilotes et fichiers temporaires.
5. **Phase 7 - centre de reparations** : actions existantes, confirmations et resultats.
6. **Phase 8 - conseils et historique** : conseils locaux, recherche et details.
7. **Phase 9 - style et accessibilite** : themes clair/sombre, icones, clavier,
   adaptation de fenetre et animations discretes.
8. **Phase 10 - validation de compatibilite** : tests Windows 10/11,
   permissions standard/admin, erreurs et confidentialite.
9. **Phase finale - stabilisation et livraison** : corrections, build Release,
   verification de l'artefact, documentation d'installation et livraison.
