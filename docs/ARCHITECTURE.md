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

Le rapport disque est encore fourni par l'appelant car sa fonction est
actuellement privee a `main.cpp`. Son extraction dans un service systeme
dedie est planifiee pour une etape suivante.

## Choix UI a confirmer avant migration

La cible recommandee est WinUI 3 avec XAML et C++/WinRT pour une interface
Windows moderne. XAML decrit la presentation ; le C++ conserve les traitements.
Avant de basculer la fenetre existante, il faudra confirmer la strategie de
compatibilite Windows 10 visee, la version du Windows App SDK, le packaging
et les dependances de deploiement.

La migration sera incrementale : une interface de transition restera
disponible tant que la nouvelle interface n'aura pas passe les tests.

## Erreurs, journalisation et operations longues

Les prochains travaux devront introduire des resultats d'operation structures,
une gestion uniforme des erreurs et une execution asynchrone des analyses
longues. L'historique utilisateur existant ne doit pas etre confondu avec les
journaux techniques internes.

## Regles de migration

1. Ajouter une couche ou une abstraction avant de deplacer une fonctionnalite.
2. Ne supprimer un ancien chemin qu'apres equivalence fonctionnelle verifiee.
3. Garder les actions sensibles derriere une confirmation explicite.
4. Compiler sur Windows apres chaque changement de configuration important.
5. Tester sur Windows 10 et 11 ; un build CI seul ne valide pas l'interface.


## Phase 2 - couche systeme et contrats

- `SystemInfo` extrait la lecture du volume Windows de `main.cpp`.
- `OperationResult` fournit un statut commun (succes, succes partiel,
  echec), un code d'erreur Win32 natif et un message explicatif.
- `SystemInfoResult` associe ce contrat au rapport texte du disque.
- `DiagnosticService::RunDiagnostics()` orchestre maintenant la lecture du
  disque et les scanners existants sans recevoir de donnees de l'interface.
- `main.cpp` appelle le service central et ne connait plus directement les
  scanners de diagnostic.

Les modules historiques et les actions de reparation restent conserves.
Le contrat OperationResult est une fondation ; les fonctions historiques qui
retournent encore du texte seront migrees progressivement vers ce contrat.


## Phase 3 - premiere integration asynchrone

- `DiagnosticService` accepte un indicateur atomique d'annulation et un rappel
  de progression entre ses etapes.
- La fenetre demarre l'analyse sur un `std::thread` et recoit des messages
  `WM_APP` pour actualiser le statut et recuperer le rapport.
- Le thread de travail ne manipule aucun controle Win32 ; seul le thread UI
  met a jour les controles.
- La fermeture de la fenetre demande l'annulation puis rejoint le thread.

Cette premiere tranche ne rend pas les scanners interruptibles au milieu
d'un appel : l'annulation est observee entre les modules. Les actions de
reparation restent synchrones et doivent encore etre migrees. La phase 3
sera complete lorsque les operations longues de reparation suivront elles
aussi ce modele, avec des regles d'annulation adaptees a chaque operation.


## Phase 3 - asynchronisme des diagnostics et reparations

- Les diagnostics sont executes sur un thread de travail avec progression et annulation cooperative entre modules.
- Les actions de reparation exposees par l'interface sont executees sur un thread distinct apres confirmation : Corbeille, nettoyage temporaire, desactivation et restauration du demarrage.
- Les resultats sont transmis au thread UI via des messages Windows ; le thread de travail ne modifie aucun controle Win32.
- Les diagnostics et reparations sont exclusifs pour eviter les operations concurrentes.
- L'historique des reparations est enregistre depuis le thread de travail.
- Les reparations ne proposent pas d'annulation en cours d'execution : une interruption arbitraire d'une operation destructive ou du Registre n'est pas sure. La fermeture attend la fin du travail en cours.

L'annulation du diagnostic reste cooperative entre scanners ; les scanners existants ne sont pas interrompus au milieu d'un appel. La compilation CI et les tests interactifs Windows 10/11 doivent encore valider le comportement.


### Retour d'etat de l'historique pour les reparations

Le thread de reparation conserve separement le resultat de l'action et le statut de sauvegarde de l'historique. Une panne d'ecriture ne masque donc pas le resultat de l'action ; l'interface affiche un avertissement distinct. L'appel d'historique est protege contre les exceptions inattendues.


## Phase 3 - etat de validation

Les diagnostics et les actions de reparation sont executes hors du thread UI.
L'annulation des diagnostics est cooperative entre modules ; les reparations
ne sont pas interrompues a mi-operation. Le statut de sauvegarde de l'historique
est distinct du resultat de reparation. La compilation CI de cette tranche
est validee ; les tests manuels Windows 10/11 restent a effectuer.

## Phase 4 - coque WinUI 3 initiale

Le dossier `src/ui/winui/` contient maintenant une premiere presentation
XAML :
- `App.xaml` definit les ressources et les couleurs de base.
- `MainWindow.xaml` definit la navigation de premier niveau.

Cette coque n'est pas encore un executable WinUI : le projet hote Windows App
SDK, le code-behind C++/WinRT, les pages et la configuration de packaging
restent a creer. Elle n'est pas incluse dans la cible CMake Win32 actuelle.
La fenetre historique reste l'application compilee et utilisable pendant
cette transition.

La migration devra connecter les services de `src/core/` aux pages via des
interfaces C++ ; aucune regle metier ni operation systeme ne doit etre placee
dans le XAML.
