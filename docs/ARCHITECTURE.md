# Architecture FixBot

Etat : phase 1 - fondations de l'architecture (en cours).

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
