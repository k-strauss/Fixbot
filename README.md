# FixBot

FixBot est un assistant Windows en C++ qui aide les utilisateurs a comprendre
les problemes de leur ordinateur et, a terme, a effectuer des reparations
locales avec leur accord.

## Objectifs du projet

- Analyser l'espace disque.
- Analyser l'utilisation de la memoire RAM.
- Identifier les programmes lances au demarrage de Windows.
- Examiner les pilotes installes.
- Rechercher les fichiers temporaires pouvant etre nettoyes sans risque.
- Proposer des reparations controlees par l'utilisateur.
- Expliquer les resultats en francais simple.
- Conserver un historique local des operations.

## Technologies

- C++17
- API Win32
- CMake

## Compatibilite visee

- Windows 10
- Windows 11

## Confidentialite

FixBot est concu pour fonctionner localement. Le projet ne doit pas envoyer
de donnees personnelles vers un serveur et les fonctions principales doivent
rester utilisables sans connexion Internet.

## Etat du projet

### Version 1 - Premiere interface et scan de base

- Fenetre Windows native.
- Bouton « Scanner mon PC ».
- Lecture de l'espace total, utilise et libre du disque qui contient Windows.
- Lecture de la RAM totale, utilisee et disponible.
- Messages simples en francais selon le niveau d'occupation.

### Version 2 - Analyse avancee de la RAM

- Liste les processus Windows avec l'API Tool Help.
- Mesure la memoire residente de chaque processus accessible avec PSAPI.
- Classe les programmes du plus gourmand au moins gourmand.
- Affiche les huit premiers programmes, leur nom, leur PID et leur consommation.
- Signale les processus proteges ou inaccessibles au lieu de pretendre les avoir mesures.
- Affiche une note expliquant que la memoire residente des processus ne s'additionne pas necessairement a la RAM totale.

Cette version est une base de developpement. Elle n'a pas encore ete
compilee ni testee sur Windows.

### Version 3 - Analyse des programmes au demarrage

- Lecture des entrees Run et RunOnce du Registre Windows.
- Analyse des emplacements de l'utilisateur actuel et de tous les utilisateurs.
- Lecture des vues 32 bits et 64 bits du Registre.
- Affichage du nom de l'entree, de sa commande et de son emplacement.
- Expansion des variables d'environnement pour rendre les commandes plus lisibles.
- Fonctionnement en lecture seule : aucune entree n'est desactivee, supprimee ou modifiee.
- Avertissement indiquant qu'une entree de demarrage n'est pas automatiquement inutile.

Le scanner ne couvre pas encore les dossiers de demarrage Windows ni les taches
planifiees. Cette version n'a pas encore ete compilee ni testee sur Windows.

### Version 4 - Inventaire des pilotes et peripheriques

- Enumeration des peripheriques actuellement presents avec Windows SetupAPI.
- Affichage prioritaire des cartes graphiques (classe Display).
- Affichage du nom du peripherique, de sa classe et de son fabricant.
- Lecture du fournisseur et de la version du pilote lorsqu'ils sont disponibles.
- Limitation de l'affichage aux 35 premiers peripheriques pour garder une sortie lisible.
- Fonctionnement en lecture seule : aucun pilote n'est telecharge, installe ou modifie.

Cet inventaire ne garantit pas qu'un pilote est a jour ou optimal. Il ne remplace
pas la verification des versions sur le site du fabricant. Cette version n'a pas
encore ete compilee ni testee sur Windows.

### Version 5 - Analyse des fichiers temporaires

- Analyse le dossier temporaire de l'utilisateur et le dossier temporaire Windows.
- Parcourt les sous-dossiers sans suivre les points de jonction ou autres reparse points.
- Compte les fichiers et calcule leur taille totale.
- Identifie separement les fichiers dont la derniere modification remonte a au moins sept jours.
- Signale les emplacements inaccessibles.
- Fonctionnement en lecture seule : aucun fichier n'est supprime, deplace ou modifie.

L'anciennete d'un fichier ne prouve pas qu'il est inutile. Le total affiche est
une estimation des donnees examinees, pas une promesse d'espace recuperable.
Cette version n'a pas encore ete compilee ni testee sur Windows.

## Compilation

La compilation sera faite uniquement lorsque les fonctionnalites prevues
seront implementees et que le depot sera pret pour la phase finale.

### Version 6 - Premiere action de reparation controlee

- Ajout d'un bouton distinct « Vider la Corbeille ».
- Affichage d'une confirmation explicite avant toute action.
- Avertissement clair : le vidage retire les elements de la Corbeille et ils ne pourront plus etre restaures depuis celle-ci.
- Utilisation de l'API Windows Shell ; aucun appel n'est effectue automatiquement pendant l'analyse.
- Affichage du resultat ou du code d'erreur renvoye par Windows.

Cette premiere section de V6 decrit l'ajout initial du bouton Corbeille.
Les fonctions de nettoyage temporaire et de desactivation/restauration du
demarrage sont documentees dans les sections V6 suivantes ci-dessous.

Cette version n'a pas encore ete compilee ni testee sur Windows.

### Suite de la version 6 - Nettoyage temporaire controle

- Ajout d'un bouton distinct pour nettoyer les anciens fichiers temporaires.
- Nouvelle confirmation avant le nettoyage.
- Cible les dossiers temporaires de l'utilisateur et de Windows.
- Ne traite que les fichiers dont la derniere modification remonte a au moins sept jours.
- Ne supprime jamais les dossiers et ignore les liens/jonctions (reparse points).
- Laisse en place les fichiers verrouilles ou inaccessibles et indique leur nombre.
- Affiche le nombre de fichiers supprimes et leur taille cumulee.

La desactivation reversible du demarrage est ajoutee dans la section V6
suivante. Les limites de couverture restent indiquees ci-dessous.

Cette extension n'a pas encore ete compilee ni testee sur Windows.

### Suite de la version 6 - Desactivation reversible du demarrage

- Ajout d'un champ pour saisir le nom exact d'une entree du scan.
- Ajout des boutons « Desactiver » et « Restaurer », avec confirmation distincte.
- La fonction agit uniquement sur les entrees Run/RunOnce du profil Windows actuel (HKCU), pas sur les autres utilisateurs ni sur les entrees machine (HKLM).
- Avant retrait, FixBot sauvegarde le nom, la commande brute, le type Registre, l'emplacement et la vue 32/64 bits sous HKCU\Software\FixBot\DisabledStartup.
- La restauration remet l'entree dans sa cle et sa vue d'origine, sans ecraser une entree qui existerait deja.
- Si plusieurs entrees correspondent au meme nom, si une sauvegarde existe deja ou si le type n'est pas pris en charge, FixBot refuse de modifier le Registre.

La liste des programmes au demarrage reste un inventaire informatif. Pour agir,
l'utilisateur doit recopier le nom exact de l'entree dans le champ prevu. Les
entrees HKLM, les dossiers de demarrage et les taches planifiees ne sont pas
desactivables par cette fonction.

Cette extension n'a pas encore ete compilee ni testee sur Windows.

### Version 7 - Assistant de conseils local hors ligne

- Ajout du module C++ `AdviceEngine.h/.cpp`.
- Produit des conseils a partir des rapports deja calcules par les scanners : disque, RAM, processus, demarrage, pilotes et fichiers temporaires.
- Analyse localement les pourcentages d'occupation du disque et de la RAM et applique des seuils simples d'alerte.
- Rappelle les precautions avant de fermer un processus, desactiver un programme ou nettoyer des fichiers temporaires.
- Affiche les conseils dans une nouvelle zone de l'interface apres chaque analyse.
- Aucun modele distant, aucune connexion reseau et aucun envoi de rapport ne sont necessaires.

Il s'agit volontairement d'un assistant a regles explicites, pas d'un grand modele
de langage. Il ne comprend pas toutes les pannes possibles et peut ne produire
aucune alerte si les rapports ne contiennent pas les informations attendues.
Ses conseils ne remplacent pas un diagnostic complet.

Cette version n'a pas encore ete compilee ni testee sur Windows.

### Version 8 - Historique local

- Ajout du module C++ `HistoryStore.h/.cpp`.
- Enregistre localement chaque analyse et les resultats des actions de reparation lancees depuis l'interface.
- Ajoute un bouton « Afficher l'historique local » qui affiche les 25 derniers evenements.
- Stocke le journal dans `%LOCALAPPDATA%\\FixBot\\history.log`, au format UTF-16.
- Cree le dossier de l'application si necessaire et verifie les erreurs d'ouverture/ecriture.
- Vide les champs de tabulations et retours a la ligne pour garder un evenement par ligne.
- Aucune synchronisation, connexion reseau ou transmission de donnees.

Le journal est conserve sur le profil Windows courant. Il peut contenir des
informations issues des rapports de diagnostic ; l'utilisateur doit donc
proteger son compte Windows et peut supprimer le fichier local s'il souhaite
effacer cet historique. La lecture refuse les fichiers invalides ou superieurs
a 8 Mio. La vue actuelle affiche les 25 derniers evenements et l'interface
sera amelioree lors de V9.

Cette version n'a pas encore ete compilee ni testee sur Windows.
