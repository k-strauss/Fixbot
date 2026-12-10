# FixBot

FixBot est un assistant Windows en C++ qui aide les utilisateurs a comprendre
les problemes de leur ordinateur et a effectuer des reparations locales avec leur accord.

## Technologies et compatibilite
- C++17, API Win32, controles communs Windows et CMake.
- Compatibilite visee : Windows 10 et Windows 11.
- Fonctionnement local et hors ligne ; aucune transmission de rapports.

## Fonctionnalites implementees

### V1 a V5 - Diagnostic
- Analyse de l'espace disque et de la RAM.
- Classement des huit processus accessibles les plus consommateurs de memoire residente.
- Inventaire des entrees Run/RunOnce du Registre.
- Enumeration des peripheriques presents et informations de pilotes disponibles.
- Analyse en lecture seule des dossiers temporaires utilisateur et Windows.

### V6 - Actions controlees
- Vidage de la Corbeille apres confirmation.
- Nettoyage des fichiers temporaires modifies depuis au moins sept jours apres confirmation. Les dossiers et reparse points sont conserves ; un fichier ancien n'est pas forcement inutile.
- Desactivation/restauration d'une entree Run/RunOnce du profil actuel avec sauvegarde locale prealable. Les entrees machine, dossiers de demarrage et taches planifiees ne sont pas gerees.

### V7 - Conseils locaux
- Moteur de regles C++ hors ligne fonde sur les rapports des scanners.
- Conseils simples ; ce module n'est pas un modele de langage et ne remplace pas un diagnostic complet.

### V8 - Historique local
- Enregistrement des analyses et resultats d'actions dans %LOCALAPPDATA%\FixBot\history.log.
- Format UTF-16 ; affichage des 25 evenements les plus recents.
- Aucune synchronisation ou transmission reseau. Le journal peut contenir des informations de diagnostic et reste sur le profil Windows courant.

### V9 - Refonte de l'interface
- Fenetre native plus compacte, au lieu de l'ancienne fenetre tres haute.
- Trois onglets : Diagnostic, Reparations, Conseils et historique.
- Rapports dans des champs multilignes en lecture seule avec barres de defilement.
- Actions regroupees dans l'onglet Reparations ; les confirmations avant suppression sont conservees.
- Conseils et historique regroupes dans un onglet dedie.
- Initialisation des controles communs Windows et ajout de la dependance comctl32.

## Limites connues
- Les scanners ne couvrent pas toutes les sources possibles de demarrage Windows.
- Les informations de pilotes ne garantissent pas qu'un pilote est a jour.
- L'anciennete des fichiers temporaires ne garantit pas qu'ils peuvent etre supprimes sans consequence.
- Les actions de reparation restent limitees aux cas decrits ci-dessus.

## Compilation et tests
La compilation est volontairement reportee jusqu'a la fin des fonctionnalites et
des audits. A ce stade, le code n'a pas encore ete compile ni teste sur Windows.
Les etapes suivantes sont l'audit de securite/confidentialite puis l'audit
complet du code, avant la phase finale de compilation et de tests sur Windows 10 et 11.


### V11 - Audit complet du code C++

- Revue statique de tous les modules, de l'interface Win32 et de la configuration CMake.
- Lecture des entrees Run/RunOnce bornee en taille, avec controle de l'alignement et du terminateur des chaines du Registre.
- Lecture des informations de pilotes durcie : types, tailles, alignement et terminaison des chaines controles avant utilisation.
- Recherche des risques de ressources, erreurs Win32, operations fichier/Registre et coherence entre modules.
- Les limites non resolues et les tests necessaires sont consignes dans SECURITY.md.

Cette etape reste une revue de code : aucune compilation ni execution n'a ete effectuee.

### V10 - Audit de securite et de confidentialite

- Revue statique des modules C++ et des actions qui touchent aux fichiers et au Registre.
- Nettoyage temporaire durci : seuls les fichiers directement dans les dossiers temporaires racine sont examines ; les sous-dossiers restent intacts.
- Les fichiers masques, systeme, en lecture seule et les points de reanalyse sont ignores ; les candidats sont verifies via un handle avant suppression.
- La desactivation du demarrage verifie que l'entree n'a pas change avant de la retirer.
- La restauration limite les emplacements aux cles Run/RunOnce attendues et valide les types et tailles de la sauvegarde.
- Correction du routage des evenements dans l'onglet Conseils et historique.
- Ajout de SECURITY.md pour documenter les controles, limites et risques restants.

Cette revue est statique : aucune compilation ni execution n'a ete effectuee.
Elle ne constitue pas une certification de securite. Les limites restantes,
notamment l'absence de rotation du journal et le travail synchrone de l'interface,
sont detaillees dans SECURITY.md.

## Etapes restantes avant la phase finale

1. Relecture finale des changements V11 sur GitHub et verification de l'arbre du depot.
2. Preparation de l'environnement Windows avec CMake et un compilateur C++ compatible.
3. Compilation du programme en un seul executable FixBot.exe.
4. Correction des erreurs de compilation et nouvelle compilation jusqu'a obtenir un binaire propre.
5. Tests fonctionnels sur Windows 10 : diagnostics, historique, onglets et actions confirmees.
6. Tests fonctionnels sur Windows 11 avec les memes controles.
7. Tests de securite pratiques : permissions standard/admin, fichiers verrouilles, entrees de Registre atypiques, erreurs d'acces et restauration.
8. Corrections finales, nouvelle compilation et validation du binaire.
9. Preparation de la livraison : executable, instructions d'utilisation et notes de version.

Aucune de ces operations de compilation ou de test n'a encore ete executee.

## Phase finale - compilation Windows

Le depot contient maintenant un workflow GitHub Actions dans
`.github/workflows/windows-build.yml`. A chaque push sur `main`, pull request vers
`main` ou lancement manuel, GitHub configure CMake, compile la cible Release x64
avec MSVC et publie `FixBot.exe` comme artefact `FixBot-Windows-x64` pendant 14 jours.

Pour recuperer le fichier, ouvrir l'onglet Actions du depot, choisir la derniere execution
reussie de **Build Windows**, puis telecharger l'artefact **FixBot-Windows-x64**.

Le runtime MSVC est configure en liaison statique afin de reduire les dependances runtime
a installer a cote de l'executable. Les DLL systeme Windows restent necessaires.

Important : le runner GitHub Windows compile le programme, mais ne remplace pas des essais
manuels sur des postes Windows 10 et Windows 11. Le projet ne contient pas encore de suite
de tests fonctionnels automatisee.


### Premier resultat de compilation (CI)

La premiere execution MSVC a confirme que CMake configure correctement le projet, puis a
revele deux erreurs dans la conversion de FILETIME (les membres corrects de FILETIME sont
dwLowDateTime et dwHighDateTime). Ces erreurs ont ete corrigees dans TempScanner.cpp et
Repair.cpp. Les definitions UNICODE redondantes ont egalement ete retirees de main.cpp.

Le premier build etait donc en echec et aucun FixBot.exe n'a ete publie. Le code corrige est
sur main, mais une nouvelle execution CI sur ce dernier commit reste necessaire pour confirmer
la compilation et produire l'artefact. Les essais interactifs sur Windows 10 et 11 restent aussi
a faire.


### Compilation validee

La deuxieme execution GitHub Actions (run #8, commit de code `ab670d9f632d07b78c4998236f09ca936a828bea`)
a reussi : configuration CMake, compilation Release x64 avec MSVC, verification de la presence
de `build/Release/FixBot.exe` et publication de l'artefact `FixBot-Windows-x64`.
Le journal MSBuild indique 0 avertissement et 0 erreur. L'artefact contient un seul fichier
`FixBot.exe` (389 632 octets) et expire apres 14 jours.

La compilation est donc validee dans le runner Windows Server 2025. Les tests fonctionnels
interactifs sur des machines Windows 10 et Windows 11 restent a effectuer avant une diffusion
publique definitive.


## Architecture - phase 1 : fondations du coeur applicatif

La premiere etape de modernisation de l'architecture est ajoutee sur la branche
`main`, sans retirer ni remplacer l'interface Win32 actuelle ni les modules
existants.

Nouveaux elements :
- `src/core/DiagnosticReport.h` : structure commune qui regroupe les rapports
  disque, RAM, processus, demarrage, pilotes, fichiers temporaires et conseils.
- `src/core/DiagnosticService.h/.cpp` : service central qui orchestre les
  scanners existants, produit les conseils locaux et enregistre le resume dans
  l'historique.
- `docs/ARCHITECTURE.md` : principes, architecture cible, frontieres UI/coeur
  et regles de migration.
- `CMakeLists.txt` : ajout de `DiagnosticService.cpp` a la compilation.

Cette couche est une fondation compilee avec le projet, mais elle n'est pas
encore branchee a la fenetre actuelle : `main.cpp` conserve son fonctionnement
historique pour eviter une migration UI prematuree. Le rapport disque est
encore fourni par l'appelant ; son extraction est planifiee.

La cible d'interface proposee est WinUI 3 + XAML + C++/WinRT. Le choix final de
version du Windows App SDK, de packaging et de compatibilite Windows 10 doit
etre valide avant de migrer la fenetre. XAML sert a la presentation ; les
traitements et modules restent en C++.

### Etapes restantes avant la phase finale de modernisation

1. **Phase 2 - couche systeme et contrats** : extraire les informations disque
   de `main.cpp`, definir des resultats d'operation structures et uniformiser
   les erreurs.
2. **Phase 3 - execution asynchrone** : sortir les scans et actions longues du
   thread UI, avec annulation et etat de progression sans perdre les confirmations.
3. **Phase 4 - integration progressive de l'interface WinUI 3** : ajouter le
   Windows App SDK, la fenetre et la navigation, tout en gardant l'ancienne UI
   comme solution de repli pendant la transition.
4. **Phase 5 - tableau de bord** : presenter disque, RAM, processus et etat
   general dans des cartes et indicateurs accessibles.
5. **Phase 6 - pages de diagnostic** : migrer demarrage, pilotes et fichiers
   temporaires avec details, filtres et etats de chargement.
6. **Phase 7 - centre de reparations** : migrer les actions existantes sans
   changer leurs protections, confirmations ni limites.
7. **Phase 8 - assistant et historique** : migrer les conseils et l'historique,
   avec recherche et details des evenements.
8. **Phase 9 - style et accessibilite** : themes clair/sombre, icones, adaptation
   aux tailles de fenetre, navigation clavier et animations discretes.
9. **Phase 10 - validation de compatibilite** : compiler et tester les parcours
   sur Windows 10 et 11, permissions standard/admin, erreurs d'acces et actions.
10. **Phase finale - stabilisation et livraison** : corriger les retours, refaire
    une compilation Release propre, valider l'artefact, documenter l'installation
    et preparer la version livrable.

Les phases 2 a 10 et la phase finale ne sont pas encore realisees. La compilation
CI precedente concerne le code anterieur a cette fondation ; le nouveau commit
doit passer le workflow Windows avant de considerer cette etape validee.


## Architecture - phase 2 : couche systeme et contrats

Ajouts :
- `src/core/OperationResult.h` : contrat commun avec statut, code d'erreur
  Win32 natif et message.
- `src/core/SystemInfo.h/.cpp` : extraction de la lecture du volume Windows
  hors de `main.cpp`, avec rapport et resultat structure.
- `DiagnosticService` ne demande plus le rapport disque a l'interface ; il
  le recupere lui-meme et orchestre les modules existants.
- `main.cpp` appelle maintenant `RunDiagnostics()` et ne depend plus
  directement des scanners, du moteur de conseils ou du module d'historique
  pour executer un diagnostic.
- `CMakeLists.txt` compile le nouveau service systeme.

La migration est progressive : les fonctions des modules historiques qui
retournent encore des textes et les actions de reparation seront adaptees au
contrat commun dans les etapes suivantes. Aucune fonctionnalite n'a ete retiree.

### Etapes restantes avant la phase finale

1. **Phase 3 - execution asynchrone** : analyses et operations longues hors du
   thread UI, progression, annulation et retour d'erreur sans bloquer la fenetre.
2. **Phase 4 - integration WinUI 3** : valider la version du Windows App SDK,
   le packaging et la compatibilite Windows 10, puis ajouter la nouvelle fenetre
   XAML/C++/WinRT avec solution de repli.
3. **Phase 5 - tableau de bord** : cartes et indicateurs disque, RAM, processus
   et etat general.
4. **Phase 6 - diagnostics detailles** : pages demarrage, pilotes et fichiers
   temporaires, filtres et details.
5. **Phase 7 - centre de reparations** : presentation moderne des actions,
   confirmations et resultats, en conservant les protections actuelles.
6. **Phase 8 - assistant et historique** : conseils locaux, historique,
   recherche et details.
7. **Phase 9 - style et accessibilite** : themes clair/sombre, icones, animations
   discretes, navigation clavier et adaptation aux fenetres.
8. **Phase 10 - validation** : compilation et tests sur Windows 10 et 11,
   permissions standard/admin, erreurs d'acces et parcours de reparation.
9. **Phase finale - stabilisation et livraison** : corrections, build Release
   propre, verification de l'artefact, documentation et livraison.

La compilation du nouveau commit doit encore etre confirmee par GitHub Actions.
Les essais interactifs sur Windows 10 et 11 restent a faire.


## Architecture - phase 3 : diagnostics asynchrones

La phase 3 commence par le passage des diagnostics sur un thread de travail,
afin que la fenetre Win32 reste interactive pendant l'analyse.

Ajouts :
- Le service de diagnostic accepte un indicateur d'annulation et un rappel
  de progression entre les etapes (disque, RAM, processus, demarrage, pilotes,
  fichiers temporaires, conseils et historique).
- L'interface lance le diagnostic dans un thread C++ distinct et recoit les
  mises a jour par messages Windows ; les controles graphiques restent modifies
  uniquement depuis le thread UI.
- Un bouton **Annuler** demande l'arret du diagnostic. Le resultat partiel
  n'est pas affiche comme une analyse complete et n'est pas ajoute a l'historique.
- Le thread est rejoint avant la fermeture de la fenetre pour eviter de laisser
  un thread de diagnostic orphelin.
- Les exceptions inattendues du travailleur sont interceptees pour eviter une
  terminaison brutale du processus.

Limites de cette premiere integration :
- Les scanners historiques ne savent pas encore s'interrompre au milieu de
  leur propre execution. L'annulation est donc prise en compte entre deux
  scanners ; une etape deja lancee doit se terminer.
- Les actions de reparation (nettoyage temporaire, Corbeille et Registre)
  restent synchrones dans cette version et doivent etre migrees vers le
  meme modele de travail avant de considerer toute la phase 3 achevee.
- La progression indique l'etape active, pas un pourcentage artificiel.

La compilation CI et les essais interactifs restent necessaires pour valider
cette integration sur Windows 10 et Windows 11.


## Phase 3 - operations de reparation asynchrones

Les actions de reparation longues sont maintenant executees dans un thread de travail distinct apres la confirmation explicite de l'utilisateur.

- Vidage de la Corbeille, nettoyage des fichiers temporaires et desactivation/restauration d'une entree de demarrage ne bloquent plus le thread de l'interface pendant leur execution.
- Le resultat est renvoye au thread UI par un message Windows, puis affiche dans l'onglet Reparations.
- Le resultat de chaque action est ajoute a l'historique local depuis le thread de travail.
- Les exceptions inattendues sont interceptees ; l'interface recoit un message d'erreur generique.
- Les diagnostics et reparations ne sont pas executes simultanement, afin d'eviter des operations concurrentes sur les memes ressources.
- Les confirmations et les protections existantes des modules de reparation sont conservees.

Pour les reparations, aucun bouton d'annulation n'est propose : interrompre une suppression de fichiers ou une modification du Registre au milieu de l'operation pourrait laisser un etat ambigu. La fermeture de l'application attend la fin de l'action en cours.

La phase 3 est maintenant integree au niveau de l'interface pour les diagnostics et les quatre actions exposees. Les scanners historiques restent annulables uniquement entre leurs etapes, et les reparations ne sont pas interrompues a mi-operation. Une validation fonctionnelle Windows reste requise.


### Fiabilite de l'historique des reparations

- L'interface verifie maintenant si l'enregistrement du resultat d'une reparation a reussi.
- Si l'ecriture locale echoue, le resultat de la reparation reste affiche et le statut avertit que l'historique n'a pas ete mis a jour.
- Une erreur inattendue pendant l'enregistrement est egalement interceptee ; elle ne fait pas terminer le thread de travail.


## Phase 3 - implementation terminee, validation restante

Les diagnostics et les quatre actions de reparation exposees sont maintenant
asynchrones. Le suivi de l'enregistrement de l'historique des reparations
distingue le resultat de l'action de la reussite de sa sauvegarde. La CI
Windows a valide la compilation des derniers changements de cette tranche.
Il reste les essais interactifs sur Windows 10 et 11, notamment annulation
entre scanners, fermeture pendant une operation, erreurs d'acces et echec
d'ecriture de l'historique.

## Phase 4 - debut de l'interface WinUI 3

Le dossier `src/ui/winui/` commence a accueillir la nouvelle interface,
sans remplacer la fenetre Win32 existante :

- `App.xaml` : ressources de base et couleurs de l'application.
- `MainWindow.xaml` : coque de fenetre WinUI 3 avec navigation vers Tableau
  de bord, Diagnostic, Reparations et Conseils/Historique.
- `README.md` : etat du prototype et prochaines etapes d'integration.

Cette premiere tranche est volontairement limitee a la presentation XAML.
Le projet WinUI 3 n'est pas encore connecte a CMake ni compile par le workflow
actuel. La version du Windows App SDK, l'hote C++/WinRT et le packaging
doivent encore etre configures. `src/main.cpp` et toutes les fonctionnalites
Win32 restent en place comme solution de repli.

### Etapes restantes avant la phase finale

1. **Phase 3 - validation fonctionnelle** : essais Windows 10/11 des scans,
   annulation cooperative, reparations asynchrones, fermeture et erreurs.
2. **Phase 4 - integration WinUI 3** : configurer Windows App SDK, hote
   C++/WinRT, compilation XAML et navigation reelle ; connecter les services
   C++ du coeur tout en gardant Win32 pendant la transition.
3. **Phase 5 - tableau de bord** : cartes disque, RAM, processus et etat general.
4. **Phase 6 - diagnostics detailles** : pages demarrage, pilotes et fichiers
   temporaires, avec filtres et details.
5. **Phase 7 - centre de reparations** : actions existantes, confirmations,
   etats de progression et resultats.
6. **Phase 8 - conseils et historique** : conseils locaux, recherche et details.
7. **Phase 9 - style et accessibilite** : themes clair/sombre, icones, clavier,
   adaptation de fenetre et animations discretes.
8. **Phase 10 - validation de compatibilite** : tests Windows 10/11,
   permissions standard/admin, erreurs et confidentialite.
9. **Phase finale - stabilisation et livraison** : corrections, build Release,
   verification de l'artefact, documentation d'installation et livraison.
