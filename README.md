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
